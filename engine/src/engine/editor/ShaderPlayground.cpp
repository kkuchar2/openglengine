#include "engine/editor/ShaderPlayground.h"

#include "engine/core/Paths.h"
#include "engine/editor/Widgets.h"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

namespace engine::editor {

namespace {

constexpr float kCompileDelay = 0.3f; ///< Seconds after the last keystroke before recompiling.
constexpr const char* kCommonMarker = "// ==== Common ====";
constexpr const char* kMainMarker = "// ==== Main ====";

constexpr const char* kVertexSource = R"(#version 450 core
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)";

constexpr const char* kDefaultShader = R"(// Paste a shader from fragcoord.xyz (void main + fragColor + u_* uniforms)
// or Shadertoy (mainImage + iTime/iResolution/iMouse). It recompiles as you type.
//
// Uniforms with a trailing comment become controls in the Shader Params window:
//   //default, [min, max]            slider
//   //r, g, b, [0.0, 1.0] color       color picker
//   //x, y, [-1.0, 1.0] ring|disc|plot  2D pad

uniform float u_speed;   //1.0, [0.0, 4.0]
uniform float u_rings;   //6.0, [1.0, 20.0]
uniform vec3  u_tint;    //1.0, 0.55, 0.2, [0.0, 1.0] color
uniform vec2  u_dir;     //0.7, 0.7, [-1.0, 1.0] ring

void main() {
    vec2 p = (gl_FragCoord.xy * 2.0 - u_resolution.xy) / min(u_resolution.x, u_resolution.y);
    vec2 m = u_mouse.z > 0.0 ? (u_mouse.xy * 2.0 - u_resolution.xy) / min(u_resolution.x, u_resolution.y) : vec2(0.0);
    float t = u_time * u_speed;
    float d = length(p - m);
    float wave = 0.5 + 0.5 * sin(d * u_rings * 3.14159 - t * 3.0 + dot(p, u_dir) * 2.0);
    vec3 col = mix(vec3(0.05, 0.07, 0.12), u_tint, wave * smoothstep(1.6, 0.0, d));
    fragColor = vec4(col, 1.0);
}
)";

struct Builtin {
    const char* name;
    const char* declaration;
};

// Uniforms the playground provides. Declared for the shader only when it uses them and does
// not declare them itself, so pasted code that already declares them still compiles.
constexpr Builtin kBuiltins[] = {
    // fragcoord.xyz
    {"u_resolution", "uniform vec2 u_resolution;"},
    {"u_time", "uniform float u_time;"},
    {"u_time_delta", "uniform float u_time_delta;"},
    {"u_frame", "uniform int u_frame;"},
    {"u_mouse", "uniform vec4 u_mouse;"},
    {"u_drag", "uniform vec2 u_drag;"},
    {"u_scroll", "uniform float u_scroll;"},
    {"u_date", "uniform vec4 u_date;"},
    {"u_refresh_rate", "uniform float u_refresh_rate;"},
    {"u_camera_pos", "uniform vec3 u_camera_pos;"},
    {"u_camera_dir", "uniform vec3 u_camera_dir;"},
    {"u_camera_view", "uniform mat4 u_camera_view;"},
    {"u_main", "uniform sampler2D u_main;"},
    {"u_pass1", "uniform sampler2D u_pass1;"},
    {"u_pass2", "uniform sampler2D u_pass2;"},
    {"u_pass3", "uniform sampler2D u_pass3;"},
    {"u_pass4", "uniform sampler2D u_pass4;"},
    {"u_audio", "uniform sampler2D u_audio;"},
    {"u_keyboard", "uniform sampler2D u_keyboard;"},
    {"u_webcam", "uniform sampler2D u_webcam;"},
    // Shadertoy
    {"iResolution", "uniform vec3 iResolution;"},
    {"iTime", "uniform float iTime;"},
    {"iGlobalTime", "uniform float iGlobalTime;"},
    {"iTimeDelta", "uniform float iTimeDelta;"},
    {"iFrame", "uniform int iFrame;"},
    {"iFrameRate", "uniform float iFrameRate;"},
    {"iMouse", "uniform vec4 iMouse;"},
    {"iDate", "uniform vec4 iDate;"},
    {"iSampleRate", "uniform float iSampleRate;"},
    {"iChannelTime", "uniform float iChannelTime[4];"},
    {"iChannelResolution", "uniform vec3 iChannelResolution[4];"},
    {"iChannel0", "uniform sampler2D iChannel0;"},
    {"iChannel1", "uniform sampler2D iChannel1;"},
    {"iChannel2", "uniform sampler2D iChannel2;"},
    {"iChannel3", "uniform sampler2D iChannel3;"},
};

bool isBuiltin(const std::string& name) {
    return std::any_of(std::begin(kBuiltins), std::end(kBuiltins),
                       [&](const Builtin& builtin) { return name == builtin.name; });
}

std::unordered_set<std::string> identifiers(const std::string& source) {
    std::unordered_set<std::string> result;
    std::size_t i = 0;
    while (i < source.size()) {
        const char c = source[i];
        if (std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_') {
            const std::size_t start = i;
            while (i < source.size() && (std::isalnum(static_cast<unsigned char>(source[i])) != 0 || source[i] == '_')) {
                ++i;
            }
            result.emplace(source.substr(start, i - start));
        } else {
            ++i;
        }
    }
    return result;
}

/// Makes web GLSL (ES 3.00 / WebGL 1) acceptable to desktop GLSL 4.50: drops #version,
/// moves #extension lines to `extensions` (they must precede declarations) and renames
/// the removed ES 1.00 built-ins. Line count is kept so error line numbers still match.
std::string prepare(const std::string& source, std::string& extensions) {
    static const std::regex kFragColor(R"(\bgl_FragColor\b)");
    static const std::regex kTexture2D(R"(\b(texture2D|textureCube)\b)");

    std::istringstream input(source);
    std::ostringstream output;
    std::string line;
    while (std::getline(input, line)) {
        const auto first = line.find_first_not_of(" \t");
        const std::string_view trimmed = first == std::string::npos ? std::string_view{} : std::string_view(line).substr(first);
        if (trimmed.starts_with("#version")) {
            line.clear();
        } else if (trimmed.starts_with("#extension")) {
            extensions += line + "\n";
            line.clear();
        }
        output << line << '\n';
    }
    std::string result = std::regex_replace(output.str(), kFragColor, "fragColor");
    return std::regex_replace(result, kTexture2D, "texture");
}

/// Driver logs name source strings by number ("2:14(3): error" on Mesa, "2(14) : error" on
/// NVIDIA); the playground uses 1 for Common and 2 for Main.
std::string relabelLog(const std::string& log) {
    static const std::regex kPrefix(R"(^(\d+)([:(]\d+))");
    std::istringstream input(log);
    std::ostringstream output;
    std::string line;
    while (std::getline(input, line)) {
        std::smatch match;
        if (std::regex_search(line, match, kPrefix)) {
            const std::string source = match[1].str();
            const char* label = source == "1" ? "Common" : source == "2" ? "Main" : "Generated";
            line = label + match[2].str() + match.suffix().str();
        }
        output << line << '\n';
    }
    return output.str();
}

std::vector<float> parseNumbers(const std::string& text) {
    static const std::regex kNumber(R"([-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?)");
    std::vector<float> numbers;
    for (auto it = std::sregex_iterator(text.begin(), text.end(), kNumber); it != std::sregex_iterator(); ++it) {
        numbers.push_back(std::stof(it->str()));
    }
    return numbers;
}

int componentCount(const std::string& type) {
    if (type == "float" || type == "int" || type == "uint" || type == "bool") {
        return 1;
    }
    if (type.size() == 4 && type.starts_with("vec")) {
        return type[3] - '0';
    }
    if (type.size() == 5 && (type.starts_with("ivec") || type.starts_with("bvec") || type.starts_with("uvec"))) {
        return type[4] - '0';
    }
    return 0;
}

bool isIntegral(const std::string& type) {
    return type == "int" || type == "uint" || type.starts_with("ivec") || type.starts_with("uvec");
}

bool isBoolean(const std::string& type) {
    return type == "bool" || type.starts_with("bvec");
}

using Param = ShaderPlayground::Param;

/// Parses `uniform T name; //1.0, 0.5, [0.0, 1.0] mode` declarations that are not built-ins.
std::vector<Param> parseParams(const std::string& source) {
    static const std::regex kUniform(
        R"(uniform\s+(?:(?:lowp|mediump|highp)\s+)?(\w+)\s+(\w+)\s*(?:\[[^\]]*\])?\s*;[ \t]*(?://[ \t]*([^\r\n]*))?)");
    static const std::regex kOnlyNumbers(R"(^[-+0-9.eE,\s]*$)");

    std::vector<Param> params;
    for (auto it = std::sregex_iterator(source.begin(), source.end(), kUniform); it != std::sregex_iterator(); ++it) {
        const std::smatch& match = *it;
        Param param;
        param.type = match[1].str();
        param.name = match[2].str();
        param.comment = match[3].str();
        if (isBuiltin(param.name) ||
            std::any_of(params.begin(), params.end(), [&](const Param& p) { return p.name == param.name; })) {
            continue;
        }
        param.components = componentCount(param.type);

        // "defaults [min, max] mode": defaults before '[', range inside, mode keyword after ']'.
        std::string defaults = param.comment;
        std::string range;
        std::string mode;
        if (const auto open = param.comment.find('['); open != std::string::npos) {
            const auto close = param.comment.find(']', open);
            defaults = param.comment.substr(0, open);
            range = param.comment.substr(open + 1, close == std::string::npos ? std::string::npos : close - open - 1);
            if (close != std::string::npos) {
                std::istringstream rest(param.comment.substr(close + 1));
                rest >> mode;
            }
        }
        const bool numeric = std::regex_match(defaults, kOnlyNumbers);
        const std::vector<float> values = numeric ? parseNumbers(defaults) : std::vector<float>{};
        const std::vector<float> bounds = numeric ? parseNumbers(range) : std::vector<float>{};
        for (int i = 0; i < 4; ++i) {
            param.defaults[static_cast<std::size_t>(i)] =
                values.empty() ? 0.0f : values[std::min<std::size_t>(static_cast<std::size_t>(i), values.size() - 1)];
        }
        if (bounds.size() >= 2) {
            param.min = bounds[0];
            param.max = bounds[1];
            param.hasRange = true;
        } else {
            const float largest = *std::max_element(param.defaults.begin(), param.defaults.end());
            const float smallest = *std::min_element(param.defaults.begin(), param.defaults.end());
            param.min = std::min(0.0f, smallest);
            param.max = std::max(1.0f, largest * 2.0f);
        }
        if (mode == "color" || mode == "plot" || mode == "ring" || mode == "disc") {
            param.mode = mode;
        }
        param.value = param.defaults;
        params.push_back(std::move(param));
    }
    return params;
}

} // namespace

ShaderPlayground::ShaderPlayground() {
    GLuint vao = 0;
    glCreateVertexArrays(1, &vao);
    m_emptyVao.reset(vao);

    GLuint black = 0;
    glCreateTextures(GL_TEXTURE_2D, 1, &black);
    glTextureStorage2D(black, 1, GL_RGBA8, 1, 1);
    const std::uint32_t pixel = 0xff000000u;
    glTextureSubImage2D(black, 0, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, &pixel);
    m_black.reset(black);

    refreshExamples();
    const std::filesystem::path session = paths::executableDir() / "shader_playground.glsl";
    if (std::filesystem::exists(session)) {
        loadFile(session);
    } else {
        m_main = kDefaultShader;
    }
}

ShaderPlayground::~ShaderPlayground() {
    // Keep the last shader for the next run.
    try {
        saveFile(paths::executableDir() / "shader_playground.glsl");
    } catch (const std::exception& error) {
        spdlog::warn("Shader playground: {}", error.what());
    }
}

void ShaderPlayground::draw(bool* open, float dt) {
    if (!*open) {
        m_previewVisible = false;
        return;
    }
    if (m_dirty) {
        m_sinceEdit += dt;
        if (m_autoCompile && m_sinceEdit >= kCompileDelay) {
            compile();
        }
    }
    drawEditor(open);
    drawParams(open);
    drawPreview(open, dt);
}

// ---------------------------------------------------------------------------------------------
// Compilation

void ShaderPlayground::compile() {
    m_dirty = false;
    m_sinceEdit = 0.0f;
    const auto start = std::chrono::steady_clock::now();

    std::string extensions;
    const std::string common = prepare(m_common, extensions);
    const std::string main = prepare(m_main, extensions);
    const std::string user = common + "\n" + main;

    static const std::regex kDeclared(R"(uniform\s+(?:(?:lowp|mediump|highp)\s+)?\w+\s+(\w+))");
    std::unordered_set<std::string> declared;
    for (auto it = std::sregex_iterator(user.begin(), user.end(), kDeclared); it != std::sregex_iterator(); ++it) {
        declared.insert((*it)[1].str());
    }
    const std::unordered_set<std::string> used = identifiers(user);

    static const std::regex kMain(R"(\bvoid\s+main\s*\()");
    static const std::regex kMainImage(R"(\bvoid\s+mainImage\s*\()");
    static const std::regex kFragColorOut(R"(\bout\s+(?:(?:lowp|mediump|highp)\s+)?vec4\s+fragColor\b)");
    const bool shadertoy = std::regex_search(user, kMainImage) && !std::regex_search(user, kMain);

    std::string header = "#version 450 core\n" + extensions;
    for (const Builtin& builtin : kBuiltins) {
        if (used.contains(builtin.name) && !declared.contains(builtin.name)) {
            header += builtin.declaration;
            header += '\n';
        }
    }
    if (shadertoy) {
        header += "layout(location = 0) out vec4 playground_FragColor;\n";
    } else if (!std::regex_search(user, kFragColorOut)) {
        header += "layout(location = 0) out vec4 fragColor;\n";
    }

    std::string fragment = header;
    if (!m_common.empty()) {
        fragment += "#line 1 1\n" + common;
    }
    fragment += "#line 1 2\n" + main;
    if (shadertoy) {
        fragment += "\n#line 1 0\nvoid main() {\n"
                    "    vec4 color = vec4(0.0, 0.0, 0.0, 1.0);\n"
                    "    mainImage(color, gl_FragCoord.xy);\n"
                    "    playground_FragColor = color;\n"
                    "}\n";
    }

    // Compile errors are shown in the editor; keep them out of the GL debug log.
    const bool debugOutput = glIsEnabled(GL_DEBUG_OUTPUT) == GL_TRUE;
    if (debugOutput) {
        glDisable(GL_DEBUG_OUTPUT);
    }
    try {
        auto program = std::make_unique<gfx::ShaderProgram>(
            gfx::ShaderProgram::fromSource("playground", kVertexSource, fragment));
        m_program = std::move(program);
        m_error.clear();
    } catch (const std::exception& error) {
        std::string message = error.what();
        // Drop the "Failed to compile 'playground (fragment)':" line.
        if (const auto newline = message.find('\n'); newline != std::string::npos) {
            message = message.substr(newline + 1);
        }
        m_error = relabelLog(message);
    }
    if (debugOutput) {
        glEnable(GL_DEBUG_OUTPUT);
    }
    m_compileMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();

    if (!m_error.empty()) {
        return; // keep showing the last working program and its parameters
    }

    // Active uniforms, with types so values are only set where the declared type matches.
    m_uniforms.clear();
    const GLuint id = m_program->id();
    GLint count = 0;
    glGetProgramiv(id, GL_ACTIVE_UNIFORMS, &count);
    for (GLint i = 0; i < count; ++i) {
        char name[256];
        GLsizei length = 0;
        UniformInfo info;
        glGetActiveUniform(id, static_cast<GLuint>(i), sizeof(name), &length, &info.size, &info.type, name);
        std::string key(name, static_cast<std::size_t>(length));
        if (key.ends_with("[0]")) {
            key.resize(key.size() - 3);
        }
        info.location = glGetUniformLocation(id, key.c_str());
        m_uniforms.emplace(std::move(key), info);
    }

    // Parameters: keep values the user tuned while the declaration stays the same.
    std::vector<Param> params = parseParams(user);
    for (Param& param : params) {
        const auto old = std::find_if(m_params.begin(), m_params.end(), [&](const Param& p) {
            return p.name == param.name && p.type == param.type && p.defaults == param.defaults;
        });
        if (old != m_params.end()) {
            param.value = old->value;
        }
    }
    m_params = std::move(params);
}

// ---------------------------------------------------------------------------------------------
// Rendering

void ShaderPlayground::resizeTargets(glm::ivec2 size) {
    size = glm::max(size, glm::ivec2(1));
    if (size == m_size) {
        return;
    }
    m_size = size;
    for (Target& target : m_targets) {
        GLuint texture = 0;
        glCreateTextures(GL_TEXTURE_2D, 1, &texture);
        glTextureStorage2D(texture, 1, GL_RGBA32F, size.x, size.y);
        glTextureParameteri(texture, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(texture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTextureParameteri(texture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(texture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        target.texture.reset(texture);

        GLuint framebuffer = 0;
        glCreateFramebuffers(1, &framebuffer);
        glNamedFramebufferTexture(framebuffer, GL_COLOR_ATTACHMENT0, texture, 0);
        if (glCheckNamedFramebufferStatus(framebuffer, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            throw std::runtime_error("Shader playground framebuffer is incomplete");
        }
        target.framebuffer.reset(framebuffer);
    }
    clearTargets();
}

void ShaderPlayground::clearTargets() {
    for (Target& target : m_targets) {
        if (target.texture) {
            glClearTexImage(target.texture.get(), 0, GL_RGBA, GL_FLOAT, nullptr);
        }
    }
}

void ShaderPlayground::restart() {
    m_time = 0.0f;
    m_frame = 0;
    m_drag = glm::vec2(0.0f);
    m_scroll = 0.0f;
    clearTargets();
}

void ShaderPlayground::setUniforms() {
    const GLuint id = m_program->id();
    const auto find = [&](const char* name, GLenum type) -> GLint {
        const auto it = m_uniforms.find(name);
        return it != m_uniforms.end() && it->second.type == type ? it->second.location : -1;
    };
    const auto setFloat = [&](const char* name, float value) {
        if (const GLint loc = find(name, GL_FLOAT); loc >= 0) glProgramUniform1f(id, loc, value);
    };
    const auto setInt = [&](const char* name, int value) {
        if (const GLint loc = find(name, GL_INT); loc >= 0) glProgramUniform1i(id, loc, value);
    };
    const auto setVec2 = [&](const char* name, glm::vec2 value) {
        if (const GLint loc = find(name, GL_FLOAT_VEC2); loc >= 0) glProgramUniform2fv(id, loc, 1, glm::value_ptr(value));
    };
    const auto setVec3 = [&](const char* name, glm::vec3 value) {
        if (const GLint loc = find(name, GL_FLOAT_VEC3); loc >= 0) glProgramUniform3fv(id, loc, 1, glm::value_ptr(value));
    };
    const auto setVec4 = [&](const char* name, glm::vec4 value) {
        if (const GLint loc = find(name, GL_FLOAT_VEC4); loc >= 0) glProgramUniform4fv(id, loc, 1, glm::value_ptr(value));
    };

    const glm::vec2 resolution(m_size);
    const float frameRate = ImGui::GetIO().Framerate;

    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    const auto sinceEpoch = std::chrono::system_clock::now().time_since_epoch();
    const float fraction =
        static_cast<float>(std::chrono::duration_cast<std::chrono::milliseconds>(sinceEpoch).count() % 1000) / 1000.0f;
    const glm::vec4 date(static_cast<float>(local.tm_year + 1900), static_cast<float>(local.tm_mon),
                         static_cast<float>(local.tm_mday),
                         static_cast<float>(local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec) + fraction);

    // fragcoord.xyz: xy = pointer, zw = click position, negative while the button is up.
    const glm::vec2 click = m_mouseDown ? m_click : -glm::abs(m_click);
    setVec2("u_resolution", resolution);
    setFloat("u_time", m_time);
    setFloat("u_time_delta", m_timeDelta);
    setInt("u_frame", m_frame);
    setVec4("u_mouse", glm::vec4(m_mouse, click));
    setVec2("u_drag", m_drag);
    setFloat("u_scroll", m_scroll);
    setVec4("u_date", date);
    setFloat("u_refresh_rate", frameRate);
    const glm::vec3 cameraPos(0.0f, 0.0f, 3.0f);
    setVec3("u_camera_pos", cameraPos);
    setVec3("u_camera_dir", glm::vec3(0.0f, 0.0f, -1.0f));
    if (const GLint loc = find("u_camera_view", GL_FLOAT_MAT4); loc >= 0) {
        const glm::mat4 view = glm::lookAt(cameraPos, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glProgramUniformMatrix4fv(id, loc, 1, GL_FALSE, glm::value_ptr(view));
    }

    // Shadertoy: xy = position while held, z = click x (negative when up), w = click y on the click frame only.
    setVec3("iResolution", glm::vec3(resolution, 1.0f));
    setFloat("iTime", m_time);
    setFloat("iGlobalTime", m_time);
    setFloat("iTimeDelta", m_timeDelta);
    setInt("iFrame", m_frame);
    setFloat("iFrameRate", frameRate);
    setVec4("iMouse", glm::vec4(m_heldMouse, m_mouseDown ? m_click.x : -std::abs(m_click.x),
                                m_clickedThisFrame ? m_click.y : -std::abs(m_click.y)));
    setVec4("iDate", date);
    setFloat("iSampleRate", 44100.0f);
    if (const GLint loc = find("iChannelTime", GL_FLOAT); loc >= 0) {
        const std::array<float, 4> times{m_time, m_time, m_time, m_time};
        glProgramUniform1fv(id, loc, 4, times.data());
    }
    if (const GLint loc = find("iChannelResolution", GL_FLOAT_VEC3); loc >= 0) {
        const std::array<float, 12> sizes{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
        glProgramUniform3fv(id, loc, 4, sizes.data());
    }

    // Samplers: u_main reads the previous frame (unit 0); everything else reads black (unit 1).
    for (const auto& [name, info] : m_uniforms) {
        if (info.type == GL_SAMPLER_2D) {
            glProgramUniform1i(id, info.location, name == "u_main" ? 0 : 1);
        } else if (info.type == GL_SAMPLER_CUBE || info.type == GL_SAMPLER_3D) {
            glProgramUniform1i(id, info.location, 2);
        }
    }

    // Tuner parameters.
    for (const Param& param : m_params) {
        const auto it = m_uniforms.find(param.name);
        if (it == m_uniforms.end() || param.components == 0) {
            continue;
        }
        const GLint loc = it->second.location;
        const auto n = param.components;
        if (isIntegral(param.type) || isBoolean(param.type)) {
            std::array<GLint, 4> ints{};
            for (int i = 0; i < n; ++i) {
                ints[static_cast<std::size_t>(i)] = static_cast<GLint>(std::lround(param.value[static_cast<std::size_t>(i)]));
            }
            switch (n) {
                case 1: glProgramUniform1iv(id, loc, 1, ints.data()); break;
                case 2: glProgramUniform2iv(id, loc, 1, ints.data()); break;
                case 3: glProgramUniform3iv(id, loc, 1, ints.data()); break;
                default: glProgramUniform4iv(id, loc, 1, ints.data()); break;
            }
        } else {
            switch (n) {
                case 1: glProgramUniform1fv(id, loc, 1, param.value.data()); break;
                case 2: glProgramUniform2fv(id, loc, 1, param.value.data()); break;
                case 3: glProgramUniform3fv(id, loc, 1, param.value.data()); break;
                default: glProgramUniform4fv(id, loc, 1, param.value.data()); break;
            }
        }
    }
}

void ShaderPlayground::render() {
    const Target& previous = m_targets[static_cast<std::size_t>(m_current)];
    const int next = 1 - m_current;
    const Target& target = m_targets[static_cast<std::size_t>(next)];

    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer.get());
    glViewport(0, 0, m_size.x, m_size.y);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    if (m_program) {
        setUniforms();
        glBindTextureUnit(0, previous.texture.get());
        glBindTextureUnit(1, m_black.get());
        glBindTextureUnit(2, 0);
        m_program->use();
        glBindVertexArray(m_emptyVao.get());
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
        glUseProgram(0);
        glBindTextureUnit(0, 0);
        glBindTextureUnit(1, 0);
    } else {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    m_current = next;
}

// ---------------------------------------------------------------------------------------------
// Windows

void ShaderPlayground::drawEditor(bool* open) {
    if (m_dockTargets[1] != 0) {
        ImGui::SetNextWindowDockID(m_dockTargets[1], ImGuiCond_Always);
        m_dockTargets[1] = 0;
    }
    if (!ImGui::Begin(kEditorWindow, open)) {
        ImGui::End();
        return;
    }

    // Toolbar.
    if (ImGui::Button("Paste")) {
        if (const char* clipboard = ImGui::GetClipboardText(); clipboard != nullptr) {
            const std::string text = clipboard;
            if (text.find(kCommonMarker) != std::string::npos || text.find(kMainMarker) != std::string::npos) {
                std::istringstream stream(text);
                // Reuse the file parser through a temporary buffer.
                m_common.clear();
                m_main.clear();
                std::string line;
                std::string* section = &m_main;
                while (std::getline(stream, line)) {
                    if (line == kCommonMarker) {
                        section = &m_common;
                    } else if (line == kMainMarker) {
                        section = &m_main;
                    } else {
                        *section += line + "\n";
                    }
                }
            } else if (m_tab == 1) {
                m_common = text;
            } else {
                m_main = text;
            }
            m_dirty = true;
            m_sinceEdit = kCompileDelay; // compile right away
            restart();
        }
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Replace the current tab with the clipboard");
    }
    ImGui::SameLine();
    if (ImGui::Button("Copy")) {
        ImGui::SetClipboardText(m_tab == 1 ? m_common.c_str() : m_main.c_str());
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear")) {
        (m_tab == 1 ? m_common : m_main).clear();
        m_dirty = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Compile") || (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
                                     ImGui::IsKeyPressed(ImGuiKey_F5, false))) {
        compile();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("F5");
    }
    ImGui::SameLine();
    editor::toggle("Live", &m_autoCompile);

    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9.0f);
    if (ImGui::BeginCombo("##examples", "Load...")) {
        refreshExamples();
        for (const std::filesystem::path& path : m_examples) {
            if (ImGui::Selectable(path.stem().string().c_str())) {
                loadFile(path);
                m_saveName = path.stem().string();
                restart();
            }
        }
        if (m_examples.empty()) {
            ImGui::TextDisabled("No .glsl files in resources/shaders/playground");
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::Button("Save")) {
        ImGui::OpenPopup("##save");
    }
    if (ImGui::BeginPopup("##save")) {
        ImGui::TextUnformatted("Save to resources/shaders/playground/");
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
        const bool enter = ImGui::InputText("##name", &m_saveName, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if ((ImGui::Button("OK") || enter) && !m_saveName.empty()) {
            const auto path = paths::executableDir() / "resources" / "shaders" / "playground" / (m_saveName + ".glsl");
            try {
                saveFile(path);
                spdlog::info("Saved shader to {}", path.string());
            } catch (const std::exception& error) {
                spdlog::error("{}", error.what());
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // Status line.
    if (!m_error.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Compile error%s", m_program ? " (showing last working version)" : "");
    } else if (m_dirty) {
        ImGui::TextDisabled("Editing...");
    } else if (m_program) {
        ImGui::TextColored(ImVec4(0.4f, 0.85f, 0.5f, 1.0f), "Compiled in %.1f ms", m_compileMs);
    } else {
        ImGui::TextDisabled("Not compiled");
    }
    ImGui::SameLine();
    const std::string position = "Ln " + std::to_string(m_cursorLine) + ", Col " + std::to_string(m_cursorColumn);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x -
                         ImGui::CalcTextSize(position.c_str()).x);
    ImGui::TextDisabled("%s", position.c_str());

    // Error log takes the bottom, up to a third of the window.
    float errorHeight = 0.0f;
    if (!m_error.empty()) {
        const float lines = static_cast<float>(std::count(m_error.begin(), m_error.end(), '\n') + 1);
        errorHeight = std::min(lines * ImGui::GetTextLineHeightWithSpacing() + ImGui::GetStyle().WindowPadding.y * 2.0f,
                               ImGui::GetContentRegionAvail().y / 3.0f);
    }

    if (ImGui::BeginTabBar("##sources")) {
        const auto editorTab = [&](const char* label, std::string& text, int index) {
            if (!ImGui::BeginTabItem(label)) {
                return;
            }
            m_tab = index;
            ImVec2 size = ImGui::GetContentRegionAvail();
            size.y -= errorHeight + (errorHeight > 0.0f ? ImGui::GetStyle().ItemSpacing.y : 0.0f);
            const auto onEdit = [](ImGuiInputTextCallbackData* data) -> int {
                auto* self = static_cast<ShaderPlayground*>(data->UserData);
                int line = 1;
                int column = 1;
                for (int i = 0; i < data->CursorPos && i < data->BufTextLen; ++i) {
                    if (data->Buf[i] == '\n') {
                        ++line;
                        column = 1;
                    } else {
                        ++column;
                    }
                }
                self->m_cursorLine = line;
                self->m_cursorColumn = column;
                return 0;
            };
            if (ImGui::InputTextMultiline("##source", &text, size,
                                          ImGuiInputTextFlags_AllowTabInput | ImGuiInputTextFlags_CallbackAlways,
                                          onEdit, this)) {
                m_dirty = true;
                m_sinceEdit = 0.0f;
            }
            ImGui::EndTabItem();
        };
        editorTab("Main", m_main, 0);
        editorTab("Common", m_common, 1);
        ImGui::EndTabBar();
    }

    if (!m_error.empty()) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.22f, 0.1f, 0.1f, 1.0f));
        if (ImGui::BeginChild("##errors", ImVec2(0.0f, errorHeight), ImGuiChildFlags_None,
                              ImGuiWindowFlags_HorizontalScrollbar)) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.55f, 0.55f, 1.0f));
            ImGui::TextUnformatted(m_error.c_str());
            ImGui::PopStyleColor();
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
    ImGui::End();
}

void ShaderPlayground::drawPreview(bool* open, float dt) {
    m_previewVisible = false;
    m_clickedThisFrame = false;

    if (m_dockTargets[0] != 0) {
        ImGui::SetNextWindowDockID(m_dockTargets[0], ImGuiCond_Always);
        ImGui::SetNextWindowFocus();
        m_dockTargets[0] = 0;
    }
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    const bool expanded =
        ImGui::Begin(kPreviewWindow, open, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    const ImVec2 available = ImGui::GetContentRegionAvail();
    if (expanded && available.x >= 1.0f && available.y >= 1.0f) {
        m_previewVisible = true;
        const glm::vec2 displaySize(available.x, available.y);
        resizeTargets(glm::ivec2(glm::max(displaySize * m_resolutionScale, glm::vec2(1.0f))));

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + available.x, min.y + available.y);
        ImGui::InvisibleButton("##preview", available, ImGuiButtonFlags_MouseButtonLeft);
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        // Mouse in shader pixels, origin bottom-left.
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const glm::vec2 scale = glm::vec2(m_size) / displaySize;
        const glm::vec2 pixel((mouse.x - min.x) * scale.x, (max.y - mouse.y) * scale.y);
        if (hovered || active) {
            m_mouse = pixel;
        }
        if (ImGui::IsItemActivated()) {
            m_click = pixel;
            m_clickedThisFrame = true;
        }
        if (active) {
            const ImVec2 delta = ImGui::GetIO().MouseDelta;
            m_drag += glm::vec2(delta.x * scale.x, -delta.y * scale.y);
            m_heldMouse = pixel;
        }
        m_mouseDown = active;
        if (hovered) {
            m_scroll += ImGui::GetIO().MouseWheel;
        }

        m_timeDelta = m_paused ? 0.0f : dt * m_speed;
        m_time += m_timeDelta;
        render();
        if (!m_paused) {
            ++m_frame;
        }

        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(min, max, IM_COL32(0, 0, 0, 255));
        draw->AddImage(static_cast<ImTextureID>(m_targets[static_cast<std::size_t>(m_current)].texture.get()), min,
                       max, ImVec2(0, 1), ImVec2(1, 0));

        // Playback bar along the top.
        ImGui::SetCursorScreenPos(ImVec2(min.x + 6.0f, min.y + 6.0f));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.1f, 0.1f, 0.1f, 0.7f));
        if (ImGui::Button(m_paused ? "Play" : "Pause")) {
            m_paused = !m_paused;
        }
        ImGui::SameLine();
        if (ImGui::Button("Restart")) {
            restart();
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();
        char info[128];
        std::snprintf(info, sizeof(info), "%.2fs  %dx%d  %.0f FPS", static_cast<double>(m_time), m_size.x, m_size.y,
                      static_cast<double>(ImGui::GetIO().Framerate));
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.75f), "%s", info);
    }
    ImGui::End();
}

bool ShaderPlayground::drawParam(Param& param) {
    ImGui::PushID(param.name.c_str());
    bool changed = false;
    const char* label = param.name.c_str();
    float* v = param.value.data();
    const int n = param.components;

    if (n == 0) {
        ImGui::TextDisabled("%s (%s)", label, param.type.c_str());
        if (param.type.starts_with("sampler")) {
            ImGui::SameLine();
            ImGui::TextDisabled("- textures not supported, reads black");
        }
    } else if (isBoolean(param.type) && n == 1) {
        bool value = v[0] != 0.0f;
        if (ImGui::Checkbox(label, &value)) {
            v[0] = value ? 1.0f : 0.0f;
            changed = true;
        }
    } else if (isIntegral(param.type) || isBoolean(param.type)) {
        std::array<int, 4> ints{};
        for (int i = 0; i < n; ++i) {
            ints[static_cast<std::size_t>(i)] = static_cast<int>(std::lround(v[i]));
        }
        const int lo = static_cast<int>(std::floor(param.min));
        const int hi = std::max(lo + 1, static_cast<int>(std::ceil(param.max)));
        if (ImGui::SliderScalarN(label, ImGuiDataType_S32, ints.data(), n, &lo, &hi)) {
            for (int i = 0; i < n; ++i) {
                v[i] = static_cast<float>(ints[static_cast<std::size_t>(i)]);
            }
            changed = true;
        }
    } else if (n == 1) {
        changed = editor::sliderInput(label, v, param.min, param.max, -1e6f, 1e6f, "%.3f");
    } else if ((n == 3 || n == 4) &&
               (param.mode == "color" || (param.mode.empty() && param.hasRange && param.min == 0.0f && param.max == 1.0f))) {
        const ImGuiColorEditFlags flags = ImGuiColorEditFlags_Float;
        changed = n == 3 ? ImGui::ColorEdit3(label, v, flags) : ImGui::ColorEdit4(label, v, flags);
    } else if (n == 2 && (param.mode == "plot" || param.mode == "ring" || param.mode == "disc")) {
        // 2D pad: drag anywhere in the square to set x/y.
        ImGui::TextUnformatted(label);
        const float side = std::min(ImGui::GetContentRegionAvail().x, ImGui::GetFontSize() * 9.0f);
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##pad", ImVec2(side, side));
        const float range = param.max - param.min;
        const auto toScreen = [&](float x, float y) {
            return ImVec2(origin.x + (x - param.min) / range * side, origin.y + (1.0f - (y - param.min) / range) * side);
        };
        if (ImGui::IsItemActive() && range > 0.0f) {
            const ImVec2 mouse = ImGui::GetIO().MousePos;
            v[0] = std::clamp(param.min + (mouse.x - origin.x) / side * range, param.min, param.max);
            v[1] = std::clamp(param.min + (1.0f - (mouse.y - origin.y) / side) * range, param.min, param.max);
            changed = true;
        }
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(origin, ImVec2(origin.x + side, origin.y + side), IM_COL32(30, 30, 30, 255), 4.0f);
        const ImVec2 zero = toScreen(0.0f, 0.0f);
        draw->AddLine(ImVec2(origin.x, zero.y), ImVec2(origin.x + side, zero.y), IM_COL32(80, 80, 80, 255));
        draw->AddLine(ImVec2(zero.x, origin.y), ImVec2(zero.x, origin.y + side), IM_COL32(80, 80, 80, 255));
        if (param.mode != "plot" && range > 0.0f) {
            draw->AddCircle(zero, side / range, IM_COL32(110, 110, 110, 255), 48);
        }
        draw->AddCircleFilled(toScreen(v[0], v[1]), 5.0f, IM_COL32(10, 213, 96, 255));
        changed |= ImGui::SliderFloat2("##xy", v, param.min, param.max, "%.3f");
    } else {
        changed = ImGui::SliderScalarN(label, ImGuiDataType_Float, v, n, &param.min, &param.max, "%.3f");
    }

    if (n == 2 && param.mode == "ring") {
        const glm::vec2 value(v[0], v[1]);
        const float length = glm::length(value);
        const glm::vec2 unit = length > 1e-6f ? value / length : glm::vec2(1.0f, 0.0f);
        v[0] = unit.x;
        v[1] = unit.y;
    } else if (n == 2 && param.mode == "disc") {
        const glm::vec2 value(v[0], v[1]);
        if (const float length = glm::length(value); length > 1.0f) {
            v[0] = value.x / length;
            v[1] = value.y / length;
        }
    }

    if (n > 0 && ImGui::BeginPopupContextItem("##reset")) {
        if (ImGui::MenuItem("Reset to default")) {
            param.value = param.defaults;
            changed = true;
        }
        ImGui::EndPopup();
    }
    if (!param.comment.empty() && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s %s; //%s", param.type.c_str(), param.name.c_str(), param.comment.c_str());
    }
    ImGui::PopID();
    return changed;
}

void ShaderPlayground::drawParams(bool* open) {
    if (m_dockTargets[2] != 0) {
        ImGui::SetNextWindowDockID(m_dockTargets[2], ImGuiCond_Always);
        m_dockTargets[2] = 0;
    }
    if (!ImGui::Begin(kParamsWindow, open)) {
        ImGui::End();
        return;
    }

    ImGui::SeparatorText("Playback");
    editor::toggle("Paused", &m_paused);
    editor::sliderInput("Speed", &m_speed, 0.0f, 4.0f, -100.0f, 100.0f);
    if (editor::sliderInput("Resolution", &m_resolutionScale, 0.25f, 1.0f, 0.05f, 2.0f)) {
        m_size = glm::ivec2(0); // reallocate on the next preview frame
    }
    if (ImGui::Button("Restart", ImVec2(-1.0f, 0.0f))) {
        restart();
    }

    ImGui::SeparatorText("Parameters");
    if (m_params.empty()) {
        ImGui::TextDisabled("No tuner uniforms. Declare one, e.g.");
        ImGui::TextDisabled("uniform float u_speed; //1.0, [0.0, 4.0]");
    } else {
        for (Param& param : m_params) {
            drawParam(param);
        }
        ImGui::Spacing();
        if (ImGui::Button("Reset all", ImVec2(-1.0f, 0.0f))) {
            for (Param& param : m_params) {
                param.value = param.defaults;
            }
        }
    }

    ImGui::SeparatorText("Inputs");
    ImGui::TextDisabled("u_mouse  %.0f, %.0f, %.0f, %.0f", static_cast<double>(m_mouse.x), static_cast<double>(m_mouse.y),
                        static_cast<double>(m_mouseDown ? m_click.x : -std::abs(m_click.x)),
                        static_cast<double>(m_mouseDown ? m_click.y : -std::abs(m_click.y)));
    ImGui::TextDisabled("u_drag   %.0f, %.0f", static_cast<double>(m_drag.x), static_cast<double>(m_drag.y));
    ImGui::TextDisabled("u_scroll %.1f", static_cast<double>(m_scroll));
    ImGui::TextDisabled("u_frame  %d", m_frame);
    ImGui::End();
}

// ---------------------------------------------------------------------------------------------
// Files

void ShaderPlayground::loadFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        spdlog::error("Cannot open {}", path.string());
        return;
    }
    m_common.clear();
    m_main.clear();
    std::string line;
    std::string* section = &m_main;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line == kCommonMarker) {
            section = &m_common;
        } else if (line == kMainMarker) {
            section = &m_main;
        } else {
            *section += line + "\n";
        }
    }
    m_dirty = true;
    m_sinceEdit = kCompileDelay;
}

void ShaderPlayground::saveFile(const std::filesystem::path& path) const {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot write " + path.string());
    }
    if (!m_common.empty()) {
        file << kCommonMarker << '\n' << m_common;
        if (!m_common.ends_with('\n')) {
            file << '\n';
        }
        file << kMainMarker << '\n';
    }
    file << m_main;
}

void ShaderPlayground::refreshExamples() {
    m_examples.clear();
    const auto directory = paths::executableDir() / "resources" / "shaders" / "playground";
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(directory, error)) {
        if (entry.is_regular_file() && entry.path().extension() == ".glsl") {
            m_examples.push_back(entry.path());
        }
    }
    std::sort(m_examples.begin(), m_examples.end());
}

} // namespace engine::editor
