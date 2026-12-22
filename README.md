# shengine
A C++20 game engine built on OpenGL 3.3.

**Contents:** [About](#about) · [Features](#features) · [How it works](#how-it-works) · [Requirements](#requirements) · [Getting started](#getting-started) · [Screenshots](#screenshots) · [Project layout](#project-layout) · [Built with](#built-with)



## About

shengine is a small game engine written in C++20 on top of OpenGL 3.3. It is a static library that a game links against. A game includes one header, `<shengine/shengine.h>`, and everything lives in the `sh` namespace.

It handles the window, input, camera, lighting, models, text, physics and particles, so a game only has to describe what is in its world and what happens each frame, without touching OpenGL directly. The engine builds with CMake, which downloads and builds every dependency the first time it configures, so there is nothing to install by hand and a finished game is a single self-contained executable.

A complete game, with a lit scene, a camera and a cube falling onto the ground, is short enough to read in one go:

```cpp
#include <shengine/shengine.h>

int main()
{
    sh::Window window(1280, 720, "my game");
    sh::Input input(window);
    sh::Renderer renderer;
    sh::Camera camera(glm::vec3(0.f, 3.f, 8.f));

    // a sun, and the lights are handed to the renderer every frame
    sh::LightSet lights;
    lights.directional.push_back(sh::DirectionalLight{});

    // a static ground and a cube that falls onto it
    sh::Plane ground({}, sh::Transform{}, sh::Material::fromColour(glm::vec3(0.35f, 0.4f, 0.35f)));
    ground.makeStatic();

    sh::Cube cube(sh::Transform{ glm::vec3(0.f, 5.f, 0.f) }, sh::Material::fromColour(glm::vec3(0.9f, 0.3f, 0.2f)));
    cube.enablePhysics();
    cube.physics.bounciness = 0.4f;

    sh::PhysicsWorld world;
    world.add(ground);
    world.add(cube);

    while (window.isOpen())
    {
        window.beginFrame();

        if (input.isKeyPressed(sh::Key::Escape)) window.close();
        camera.processInput(input, window.deltaTime());
        world.step(window.deltaTime());

        renderer.clear(glm::vec4(0.1f, 0.1f, 0.15f, 1.f));
        renderer.begin(camera, window.aspectRatio(), lights);
        renderer.draw(ground);
        renderer.draw(cube);

        window.endFrame();
    }
}
```



## Features

**Window and input**
- Window creation, resize handling, vsync and mouse capture (GLFW).
- Delta time that is clamped (0.1 s by default), so dragging the window or a long stall never produces a huge jump in the game. `rawDeltaTime()` gives the unclamped value for things like an fps counter.
- Keyboard and mouse polling with three states: held (`isKeyPressed`), pressed this frame (`isKeyClicked`) and released this frame (`isKeyReleased`). A held key never counts as a fresh click.
- A free-fly camera that works from keyboard, mouse and scroll wheel.

**Rendering**
- Phong lighting (ambient, diffuse and specular) with up to 2 directional lights, 8 point lights and 4 spot lights per frame. If a game doesn't pass any lights, a basic default light is used.
- Materials from a single colour or from diffuse and specular texture maps.
- Textures loaded from image files, or created from a solid colour.
- Model loading through Assimp, so it reads any format Assimp supports.
- Instanced rendering for large numbers of identical objects.
- A render state cache that skips redundant shader and texture binds, and uniform lookups that are cached, so the cost of a draw call stays low.
- Wireframe mode, a depth-buffer view for debugging, and lamp markers for drawing point and spot lights.
- The shaders are plain GLSL files that the build compiles into the library, so a game needs no shaders folder. A folder can be passed to the renderer to edit shaders without rebuilding.

**Shapes**
- `Cube`, `Quad`, `Tri` and `Sphere`.
- `Plane`, a grid that can be given height from a function, a heightmap image or an array of heights, which makes it usable as terrain. It can report the height and the surface normal at any point.
- `PerlinNoise` with layered noise (`fbm`), for generating terrain and other random-looking data.

**Text**
- Fonts loaded from TrueType files (FreeType) into a texture atlas.
- `Text` that sits in the world, can be anchored by any corner, edge or centre, and can turn to always face the camera (billboard).
- `UIText` that is pinned to the screen, with an anchor, a pixel offset and a scale.
- Each piece of text caches its mesh and only rebuilds it when the string changes.

**Physics**
- Gravity, forces, impulses, mass, bounciness, friction and drag on any shape.
- Box, sphere and terrain colliders, with static objects, trigger zones, and layers and masks to choose what collides with what.
- Collision and trigger events (enter, stay and exit) that you hook up with your own lambdas. Objects can safely be removed or the whole world cleared from inside a callback.
- A fixed timestep, so the simulation behaves the same at any frame rate.
- A spatial-grid broadphase, so the number of collision checks follows the number of nearby objects instead of every possible pair.
- Interpolated rendering, so objects move smoothly between physics steps even when the frame rate and the physics rate don't match.

**Particles**
- `sh::Particle`, a particle emitter that is drawn in a single instanced draw call. Set a position, a direction, a radius, a particle size, a colour range and a density, with optional gravity, lifetime and spread.
- Particles can be flat quads or billboards that face the camera.

**Build and tooling**
- CMake build with presets for Windows (Visual Studio 2022) and Linux.
- Dependencies are fetched at pinned versions and built as static libraries, so a game has no DLLs to ship.
- A starter game in `templates/game`, a helper that copies a game's asset folders next to its executable, and install and zip packaging.



## How it works

**The frame.** A game is a loop, and every frame follows the same order:

```
window.beginFrame()                      poll events, work out delta time, update input
    your game logic                      read input, move things, step the physics world
renderer.clear(...)                      wipe the last frame
renderer.begin(camera, aspect, lights)   set the camera and the lights
renderer.draw(...)                       objects, models and world text
renderer.draw(uiText)                    screen text goes last so it sits on top
window.endFrame()                        show the frame
```

**Game objects.** Every shape (`Cube`, `Quad`, `Tri`, `Sphere`, `Plane`) is a `GameObject`. A game object holds a `Transform` (position, rotation in degrees and scale), a `Material`, a `visible` flag, a string `tag` for your own logic, and its `Physics` settings. Physics is off until you call `enablePhysics()`, `makeStatic()` or `makeTrigger()`, so a plain object costs nothing. You can derive your own classes from the shapes.

**Physics.** A `PhysicsWorld` keeps a list of objects. You either hand it objects you own with `add()`, or ask it to build and own them with `create<T>()`. Each call to `step(dt)` adds the frame's time to an accumulator and advances the simulation in fixed steps of 1/120 of a second (at most 10 per frame, so a very slow frame slows the game down instead of snowballing). If a camera or anything else follows a physics object, use the object's `renderPosition()`, which is the smoothed position that is actually drawn.

**Rendering.** `begin()` sets the camera and the lights, and `draw()` applies the object's material and transform and issues the draw call. The lighting runs in a fragment shader.

**Text.** A `Font` is loaded once, and any number of `Text` and `UIText` objects can share it.

**Resources.** The window, shaders, textures, meshes and fonts are move-only and clean up after themselves when they go out of scope, so there is no manual freeing. Anything that touches OpenGL needs the window to exist first, because the window creates the OpenGL context.



## Requirements

- A GPU and driver that support OpenGL 3.3.
- [CMake](https://cmake.org/download/) 3.21 or newer, and [git](https://git-scm.com/downloads).
- A C++20 compiler:
  - **Windows:** Visual Studio 2022 with the **Desktop development with C++** workload (it includes CMake).
  - **Linux:** GCC or Clang. On Ubuntu or Debian, install the build tools and the X11 development packages:
    ```
    sudo apt install build-essential cmake git libgl-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxext-dev
    ```

Tested on Windows with Visual Studio 2022 and on Linux with GCC 13. macOS has not been tested.

The first configure downloads GLFW, GLM, Assimp and FreeType, so it needs an internet connection. No libraries need installing by hand.



## Getting started

### Download and run the demo

1. Clone the repository:
   ```
   git clone https://github.com/shayusername/shengine.git
   ```

2. Open a terminal where `cmake` and `git` work (on Windows, **Developer PowerShell for VS 2022**) and go into the folder:
   ```
   cd shengine
   ```

3. Configure. On Windows:
   ```
   cmake --preset windows
   ```
   On Linux and macOS:
   ```
   cmake --preset default
   ```

4. Build. On Windows:
   ```
   cmake --build --preset windows-release
   ```
   On Linux and macOS:
   ```
   cmake --build --preset release
   ```
   The first build also compiles Assimp, which takes a few minutes. Later builds are quick.

5. Run the demo game. On Windows:
   ```
   build\templates\game\Release\game.exe
   ```
   On Linux and macOS:
   ```
   ./build/templates/game/Release/game
   ```
   A red cube falls onto a grey ground. Move with W, A, S, D, Space (up) and Left Shift (down), look with the mouse, and press Escape to quit.

### Create your own game

A game is a folder with a `CMakeLists.txt`, a `src` folder and, if it needs them, folders of assets:

```
my-game/
    CMakeLists.txt
    CMakePresets.json
    src/
        main.cpp
    fonts/              (optional, any asset folders you need)
    models/
```

1. Create a folder for the game, and a `src` folder inside it.

2. Copy `templates/game/CMakeLists.txt` and `templates/game/CMakePresets.json` from the engine into the game folder.

3. Copy `templates/game/src/main.cpp` from the engine into the game's `src` folder.

4. Configure the game from inside its folder. The engine is downloaded from GitHub automatically. On Windows:
   ```
   cmake --preset windows
   ```
   On Linux and macOS:
   ```
   cmake --preset default
   ```

5. Build it. On Windows:
   ```
   cmake --build --preset windows-debug
   ```
   On Linux and macOS:
   ```
   cmake --build --preset debug
   ```

6. Run it. On Windows, open `build\game.sln` in Visual Studio and press F5. `game` is already the startup project. The executable is `build\Debug\game.exe`. On Linux and macOS it is `build/Debug/game`.

**Adding code.** Put every `.cpp` file in `src`. After adding a new file, run the configure command again so it appears in the project.

**Adding assets.** Put fonts, models, textures and similar files in folders next to `CMakeLists.txt`, then list the folders in `CMakeLists.txt` by uncommenting the `shengine_game_assets` line:
```cmake
shengine_game_assets(game fonts models)
```
The folders are copied next to the executable on every build, so the game can load them with relative paths such as `"fonts/font.ttf"`, and they are included when the game is packaged.

**Naming the executable.** Add this line to the game's `CMakeLists.txt`, after `add_executable`:
```cmake
set_target_properties(game PROPERTIES OUTPUT_NAME "my-game")
```

**Working on the engine and a game together.** Make a file called `CMakeUserPresets.json` next to the game's `CMakeLists.txt` that points at your own copy of the engine, then configure with `cmake --preset dev`. Use forward slashes in the path. On Linux and macOS, replace `windows` with `default`.
```json
{
	"version": 3,
	"configurePresets": [
		{
			"name": "dev",
			"inherits": "windows",
			"cacheVariables": { "FETCHCONTENT_SOURCE_DIR_SHENGINE": "C:/path/to/shengine" }
		}
	],
	"buildPresets": [
		{ "name": "dev-debug", "configurePreset": "dev", "configuration": "Debug" },
		{ "name": "dev-release", "configurePreset": "dev", "configuration": "Release" }
	]
}
```
Build with `cmake --build --preset dev-debug` or `dev-release`. Changes to the engine's files are picked up on the next build.

### Package your game

1. Build the game in Release mode. On Windows:
   ```
   cmake --build --preset windows-release
   ```
   On Linux and macOS:
   ```
   cmake --build --preset release
   ```

2. Install it into a folder called `dist`:
   ```
   cmake --install build --config Release --prefix dist
   ```

3. Check the contents of `dist`. It holds the executable and your asset folders, and nothing else.

4. Zip the `dist` folder and share it. The game needs no DLLs, no shaders folder and no redistributable. To have CMake make the zip instead, run this from inside the `build` folder:
   ```
   cpack -C Release
   ```



## Screenshots


### Lighting
![Lighting](screenshots/lighting.png)
Lighting from the engine's lighting shader.

![Multiple Lights](screenshots/multiple-lights.png)
Multiple lights displayed in one scene.

### Tetris
![Tetris](screenshots/tetris.png)
Tetris, made with shengine.

### Pong
![Pong](screenshots/pong.png)
Pong, made with shengine.



## Project layout

```
CMakeLists.txt          the engine build
CMakePresets.json       build presets
cmake/                  dependency, shader-embedding and game-asset scripts
shengine/
    include/shengine/   public headers
    src/                engine source
    shaders/            GLSL shaders, compiled into the library at build time
    external/           glad and stb
templates/game/         starter game
screenshots/
```



## Built with

[GLFW](https://www.glfw.org/) 3.4 (windowing and input) · [glad](https://glad.dav1d.de/) (OpenGL loader) · [GLM](https://github.com/g-truc/glm) 1.0.3 (maths) · [Assimp](https://github.com/assimp/assimp) 6.0.6 (model loading) · [FreeType](https://freetype.org/) 2.14.3 (fonts) · [stb_image](https://github.com/nothings/stb) (image loading)
