#pragma once

#include "engine/gfx/GlHandle.h"
#include "engine/gfx/ShaderProgram.h"

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace engine::editor {

/// Live fragment-shader playground: paste a full-screen shader (fragcoord.xyz style
/// `void main()` + `fragColor` + `u_*` uniforms, or Shadertoy style `mainImage` + `i*`
/// uniforms), see it immediately, and tweak its tuner uniforms.
///
/// Draws three dockable windows: the code editor, the preview and the parameter toolbox.
class ShaderPlayground {
public:
    ShaderPlayground();
    ~ShaderPlayground();

    ShaderPlayground(const ShaderPlayground&) = delete;
    ShaderPlayground& operator=(const ShaderPlayground&) = delete;

    /// Draws the windows (when *open) and renders the preview. Call inside an ImGui frame.
    void draw(bool* open, float dt);

    /// Docks the windows into these dock nodes the next time they are drawn (0 = leave as is).
    void dockInto(unsigned int preview, unsigned int editor, unsigned int params) {
        m_dockTargets = {preview, editor, params};
    }

    static constexpr const char* kEditorWindow = "Shader Editor";
    static constexpr const char* kPreviewWindow = "Shader Preview";
    static constexpr const char* kParamsWindow = "Shader Params";

    /// A user uniform shown in the toolbox (parsed from `uniform T name; //defaults, [min, max] mode`).
    struct Param {
        std::string name;
        std::string type;   ///< GLSL type name: float, int, bool, vec2..4, ivec2..4, sampler2D ...
        int components = 1; ///< 1..4 for numeric types, 0 for unsupported types.
        std::array<float, 4> value{};
        std::array<float, 4> defaults{};
        float min = 0.0f;
        float max = 1.0f;
        bool hasRange = false;
        std::string mode; ///< "", "color", "plot", "ring", "disc"
        std::string comment;
    };

private:
    struct UniformInfo {
        GLint location = -1;
        GLenum type = 0;
        GLint size = 0;
    };

    struct Target {
        gfx::GlHandle<gfx::TextureDeleter> texture;
        gfx::GlHandle<gfx::FramebufferDeleter> framebuffer;
    };

    void drawEditor(bool* open);
    void drawPreview(bool* open, float dt);
    void drawParams(bool* open);
    bool drawParam(Param& param);

    void compile();
    void render();
    void resizeTargets(glm::ivec2 size);
    void clearTargets();
    void restart();
    void setUniforms();

    void loadFile(const std::filesystem::path& path);
    void saveFile(const std::filesystem::path& path) const;
    void refreshExamples();

    // Source text.
    std::string m_main;
    std::string m_common;
    bool m_dirty = true;
    float m_sinceEdit = 0.0f;
    bool m_autoCompile = true;
    std::string m_saveName = "my_shader";
    int m_cursorLine = 1;
    int m_cursorColumn = 1;
    int m_tab = 0; ///< 0 = Main, 1 = Common

    // Compile result.
    std::unique_ptr<gfx::ShaderProgram> m_program;
    std::unordered_map<std::string, UniformInfo> m_uniforms;
    std::vector<Param> m_params;
    std::string m_error;
    double m_compileMs = 0.0;

    // GPU targets: ping-pong so u_main can read the previous frame.
    gfx::GlHandle<gfx::VertexArrayDeleter> m_emptyVao;
    gfx::GlHandle<gfx::TextureDeleter> m_black;
    std::array<Target, 2> m_targets;
    int m_current = 0;
    glm::ivec2 m_size{0};
    float m_resolutionScale = 1.0f;

    // Playback.
    bool m_paused = false;
    float m_speed = 1.0f;
    float m_time = 0.0f;
    float m_timeDelta = 0.0f;
    int m_frame = 0;

    // Mouse in preview pixels (origin bottom-left).
    glm::vec2 m_mouse{0.0f};
    glm::vec2 m_click{0.0f};
    glm::vec2 m_heldMouse{0.0f}; ///< Last position while the button was down (Shadertoy iMouse.xy).
    glm::vec2 m_drag{0.0f};
    float m_scroll = 0.0f;
    bool m_mouseDown = false;
    bool m_clickedThisFrame = false;
    bool m_previewVisible = false;

    std::vector<std::filesystem::path> m_examples;
    std::array<unsigned int, 3> m_dockTargets{}; ///< preview, editor, params
};

} // namespace engine::editor
