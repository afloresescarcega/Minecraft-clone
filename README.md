# Minecraft

[![Quality Gate Status](https://sonarcloud.io/api/project_badges/measure?project=afloresescarcega_Minecraft-clone&metric=alert_status)](https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone)

A C++14/OpenGL Minecraft clone with procedural terrain and clouds, a day/night cycle, first-person movement, and an orbit camera.

## Screenshots and video

Select the terrain screenshot to watch the [18-second gameplay video](docs/media/minecraft-demo.mp4?raw=true).

[![Flying above the procedural terrain](docs/media/flight.png)](docs/media/minecraft-demo.mp4?raw=true)

![The running game with the debug overlay enabled](docs/media/debug-overlay.png)

## Build and run

Requires CMake 3.14+, a C++14 compiler, OpenGL, GLM, libjpeg, GLEW, GLFW3, and `pkg-config`.
On Apple Silicon, use Apple Clang from Xcode Command Line Tools and the Homebrew dependencies below:

```sh
brew install cmake pkg-config glm jpeg glew glfw
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF -DCMAKE_PREFIX_PATH="$(brew --prefix)"
cmake --build build --parallel
./build/bin/minecraft
```

On other platforms, omit the Homebrew prefix option and install the corresponding dependencies. `BUILD_TESTS=OFF` skips the GoogleTest download. Run `./run_tests.sh` for unit tests.

Use the mouse to look, `WASD` to move, `Space` to jump, `C` to toggle the orbit camera, and `Up`/`Down` to rise or descend in orbit mode. `F3` toggles the debug overlay, `J` saves a screenshot, and `Esc` quits.

Screenshots default to the current directory; use `--screenshot-dir DIR` to choose another existing directory. Debug logs are written beside the executable; `--no-debug-log` disables them. Use `--free-cursor` to release the mouse.

## Dependencies for arm64 Mac

Here is a list of dependencies that need to be installed to run this project on an arm64 Mac:

1. GLM: A header only C++ mathematics library for graphics software based on the OpenGL Shading Language (GLSL) specifications.
2. JPEG: A widely used format for lossy compression of digital images.
3. Xcode Command Line Tools: Provides Apple Clang, the default macOS C++ compiler.
4. GLEW: The OpenGL Extension Wrangler Library (GLEW) is a cross-platform open-source C/C++ extension loading library.
5. GLFW3: A free, Open Source, multi-platform library for OpenGL, OpenGL ES and Vulkan application development. It provides a simple, platform-independent API for creating windows, contexts and surfaces, reading input, handling events, etc.

Please ensure the required dependencies are installed before building and running the project.
