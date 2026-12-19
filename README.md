[![Build][build-shield]][build-url]
[![Contributors][contributors-shield]][contributors-url]
[![Forks][forks-shield]][forks-url]
[![Stargazers][stars-shield]][stars-url]
[![Issues][issues-shield]][issues-url]
[![MIT License][license-shield]][license-url]
[![LinkedIn][linkedin-shield]][linkedin-url]


<!-- PROJECT LOGO -->
<br />
<p align="center">
  <a href="https://github.com/kkuchar2/openglengine">
    	🎉
  </a>

  <h3 align="center">openglengine</h3>

  <p align="center">
    A small OpenGL engine: ECS scene, instanced renderer, Jolt physics and an ImGui editor. A starting point for experiments.
    <br />
    <br />
    <a href="https://github.com/kkuchar2/openglengine/issues">Report Bug</a>
        ·
    <a href="https://github.com/kkuchar2/openglengine/issues">Request Feature</a>
  </p>
</p>



<!-- TABLE OF CONTENTS -->
## Table of Contents

* [Features](#features)
* [Getting Started](#getting-started)
* [Controls](#controls)
* [Using the Engine](#using-the-engine)
* [Architecture](#architecture)
* [Project Layout](#project-layout)
* [Contributing](#contributing)
* [Screenshots](#screenshots)
* [License](#license)

## Features

* **ECS scene** built on [EnTT](https://github.com/skypjack/entt): entities are IDs, components are plain structs
* **Instanced renderer** (OpenGL 4.5 core, DSA): everything sharing a mesh + material is drawn in one call;
  per-view frustum culling, skybox, infinite grid, wireframe / normals / bounding-box debug views
* **Physics** with [Jolt](https://github.com/jrouwe/JoltPhysics), stepped at a fixed 60 Hz
* **Editor** using docking [Dear ImGui](https://github.com/ocornut/imgui): two scene viewports with editor-style
  navigation and an orientation gizmo (axis snapping, perspective/orthographic switch), hierarchy, inspector,
  render settings, stats, scene switcher
* **Assets**: OBJ models, textures, cubemaps and shaders loaded once and cached; paths resolved next to the executable
* RAII wrappers for every OpenGL object, GL debug output in Debug builds, [spdlog](https://github.com/gabime/spdlog) logging
* Unit tests ([doctest](https://github.com/doctest/doctest)) and CI on Linux and Windows

<!-- GETTING STARTED -->
## Getting Started

### Requirements

* CMake 3.25+
* A C++20 compiler (GCC 11+, Clang 14+, MSVC 2022)
* A GPU/driver with OpenGL 4.5 support
* On Linux, X11/Wayland development headers for GLFW:

  ```sh
  sudo apt install build-essential cmake libgl-dev \
      libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxfixes-dev \
      libwayland-dev libxkbcommon-dev wayland-protocols
  ```

All third-party libraries are downloaded by CMake at configure time and pinned to exact versions in
[`cmake/Dependencies.cmake`](cmake/Dependencies.cmake). The first configure needs network access.

### Build, test, run

```sh
git clone https://github.com/kkuchar2/openglengine
cd openglengine

cmake --preset release
cmake --build --preset release -j
ctest --preset release

./build/release/sandbox/sandbox
```

Or use the helper script, which builds incrementally and launches the sandbox:

```sh
./run.sh        # build if needed, then run
./run.sh -n     # run the last build without building
./run.sh -d -t  # debug build, run tests first
./run.sh -h     # all options
```

Use the `debug` presets for a debug build (enables the OpenGL debug context). CMake options:

| Option | Default | Description |
|---|---|---|
| `ENGINE_BUILD_TESTS` | `ON` (top level) | Build the unit tests |
| `ENGINE_WARNINGS_AS_ERRORS` | `OFF` | Treat compiler warnings as errors (CI turns it on for Linux) |

## Controls

Scene-view navigation works like Unity / Godot. Over a viewport:

| Input | Action |
|---|---|
| Right mouse drag | Look around; while held, **W A S D** fly, **Q / E** down / up, wheel changes fly speed |
| **W A S D** / arrows, **Q / E** | Move (the last viewport under the mouse gets the keys) |
| Shift / Ctrl | Move faster / slower |
| Middle mouse drag | Pan |
| Alt + left drag | Orbit around the pivot |
| Alt + right drag, mouse wheel | Zoom towards the pivot |
| **F**, or double-click in Hierarchy | Frame the selected entity |

The gizmo in each viewport's top-right corner shows the camera orientation. Click an axis to look along it
(green **Y** = top view, red **X** = right, blue **Z** = front, grey = opposite side). Click the centre square
or the label under it to switch between **perspective** and **orthographic**; the framing is kept.

Pick demo scenes from **Settings → Scene**. Select an entity in **Hierarchy** to edit it in **Inspector**.

## Using the Engine

An application registers scenes; each scene is built from entities with components:

```cpp
#include <engine/assets/AssetManager.h>
#include <engine/core/Application.h>
#include <engine/core/Log.h>
#include <engine/render/Material.h>

void myScene(engine::Scene& scene, engine::AssetManager& assets) {
    auto material = std::make_shared<engine::Material>();
    material->shader = assets.shader("lit");

    engine::Transform transform;
    transform.position = {0.0f, 2.0f, 0.0f};

    const auto cube = scene.create("Cube", transform);
    scene.registry().emplace<engine::MeshRenderer>(cube, assets.cube(), material);
    scene.registry().emplace<engine::Spin>(cube);
    scene.registry().emplace<engine::RigidBody>(cube);   // falls under gravity
}

int main() {
    engine::log::init();
    engine::Application app;
    app.addScene("My scene", myScene);
    app.run();
}
```

See [`sandbox/src/Demos.cpp`](sandbox/src/Demos.cpp) for more.

## Architecture

The engine is a frame loop, so state is **pulled, not pushed**: nothing subscribes to anything.

```
poll input → editor UI → camera controllers → physics (fixed step) → systems → render views → present
```

* **Input** is a polled snapshot (`isKeyDown`, `mouseDelta`, ...) queried by whoever needs it.
* **Settings** are plain structs (`RenderSettings`); ImGui edits them in place and the renderer reads them every frame.
* **Scene** is an EnTT registry. Systems are free functions over component views (`systems::updateSpin`).
* **Renderer** gathers `Transform + MeshRenderer` once per frame into batches keyed by (mesh, material),
  then for each view culls against the frustum and issues one instanced draw per batch.
  Per-entity color goes through an instance attribute, so different colors still batch together.
* **PhysicsWorld** mirrors `RigidBody` components: `sync()` creates/removes Jolt bodies, `step()` simulates,
  `writeBack()` copies dynamic poses into `Transform`. Jolt is hidden behind a pimpl.
* **Viewport** = camera + controller + framebuffer. The editor shows each framebuffer as a docked panel.

## Project Layout

```
engine/src/engine/
  core/       Application (main loop), logging, paths
  platform/   Window (GLFW + GL context), polled Input
  gfx/        RAII OpenGL objects: Buffer, Texture, Framebuffer, ShaderProgram, debug output
  math/       Aabb, Frustum
  render/     MeshData, primitives, Mesh, Material, Camera, CameraController, Renderer, Viewport
  assets/     AssetManager (cached loading), OBJ loader
  scene/      Scene, components, systems
  physics/    PhysicsWorld (Jolt)
  editor/     ImGui editor, style, widgets
sandbox/      demo application and scenes
tests/        unit tests
resources/    shaders, models, textures (copied next to the executable)
external/     generated OpenGL loader (glad)
cmake/        dependency pins and warning flags
```

## Contributing

Any contributions you make are **greatly appreciated**.

1. Fork the Project
2. Create your Feature Branch (`git checkout -b feature/AmazingFeature`)
3. Commit your Changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the Branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

## Screenshots

![pic1](https://github.com/kkuchar2/openglengine/assets/23500051/b7634833-dac1-41de-b198-40da4d482870)
![pic2](https://github.com/kkuchar2/openglengine/assets/23500051/ce589fb2-a8dd-4f2e-9a74-0600cf86c82e)
![pic3](https://github.com/kkuchar2/openglengine/assets/23500051/0921c2af-16da-48bd-878b-4d5919ee4c13)
![pic4](https://github.com/kkuchar2/openglengine/assets/23500051/7cfa9877-283f-43c1-8744-3ef8c40d3c33)


<!-- LICENSE -->
## License

Distributed under the MIT License. See `LICENSE` for more information.


<!-- MARKDOWN LINKS & IMAGES -->
<!-- https://www.markdownguide.org/basic-syntax/#reference-style-links -->

[build-shield]: https://img.shields.io/github/actions/workflow/status/kkuchar2/openglengine/build.yml?branch=main&style=flat-square
[build-url]: https://github.com/kkuchar2/openglengine/actions/workflows/build.yml
[contributors-shield]: https://img.shields.io/github/contributors/kkuchar2/openglengine.svg?style=flat-square
[contributors-url]: https://github.com/kkuchar2/openglengine/graphs/contributors
[forks-shield]: https://img.shields.io/github/forks/kkuchar2/openglengine.svg?style=flat-square
[forks-url]: https://github.com/kkuchar2/openglengine/network/members
[stars-shield]: https://img.shields.io/github/stars/kkuchar2/openglengine.svg?style=flat-square
[stars-url]: https://github.com/kkuchar2/openglengine/stargazers
[issues-shield]: https://img.shields.io/github/issues/kkuchar2/openglengine.svg?style=flat-square
[issues-url]: https://github.com/kkuchar2/openglengine/issues
[license-shield]: https://img.shields.io/github/license/kkuchar2/openglengine?style=flat-square
[license-url]: https://github.com/kkuchar2/openglengine/blob/main/LICENSE
[linkedin-shield]: https://img.shields.io/badge/-LinkedIn-black.svg?style=flat-square&logo=linkedin&colorB=555
[linkedin-url]: https://www.linkedin.com/in/kkuchar/
