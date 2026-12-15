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
    Project as integration of OpenGL rendering system into graphical user interface. Used for testing, learning and experimentation.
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
* [Project Layout](#project-layout)
* [Contributing](#contributing)
* [Screenshots](#screenshots)
* [License](#license)

## Features

* OpenGL 4.6 renderer with instanced rendering and frustum culling
* Two side-by-side scene views rendered to framebuffers inside a docking [Dear ImGui](https://github.com/ocornut/imgui) editor
* Phong / ambient / textured / grid / Mandelbrot shaders, skybox, OBJ model loading
* [Bullet](https://github.com/bulletphysics/bullet3) physics integration

<!-- GETTING STARTED -->
## Getting Started

### Requirements

* CMake 3.25+
* A C++20 compiler (GCC 11+, Clang 14+, MSVC 2022)
* A GPU/driver with OpenGL 4.6 support
* On Linux, X11/Wayland development headers for GLFW:

  ```sh
  sudo apt install build-essential cmake libgl-dev \
      libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxfixes-dev \
      libwayland-dev libxkbcommon-dev wayland-protocols
  ```

All third-party libraries (GLFW, GLM, Bullet, Dear ImGui, stb_image, tinyobjloader, Rose)
are downloaded automatically by CMake at configure time, pinned to exact versions in
[`cmake/Dependencies.cmake`](cmake/Dependencies.cmake). The first configure needs network
access and takes a while (Bullet is large).

### Build

```sh
git clone https://github.com/kkuchar2/openglengine
cd openglengine

cmake --preset release
cmake --build --preset release -j
```

Use the `debug` preset for a debug build. Without presets:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### Run

Resources are copied next to the executable, run it from its directory:

```sh
cd build/release
./opengl
```

You should see a split view of rotating, colorful instanced cubes.

## Controls

* Hold **right mouse button** and move the mouse to look around
* **W A S D** to move the camera
* Hold **left Shift** to move faster

## Project Layout

```
src/Engine/            engine core: window, input, rendering, scene graph, physics, editor
src/Scenes/            example scenes
resources/             shaders, models and textures (copied to the build dir)
external/glad/         generated OpenGL loader
cmake/                 dependency definitions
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
