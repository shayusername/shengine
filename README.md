# shengine
A game framework/engine built on OpenGL for personal use.

**Contents:** [About](#about) · [Features](#features) · [How it works](#how-it-works) · [Requirements](#requirements) · [Download](#download) · [Creating a new game, step by step](#creating-a-new-game-step-by-step) · [Packaging the game](#packaging-the-game) · [Screenshots](#screenshots) · [Examples](#examples) · [Project layout](#project-layout) · [Known limitations](#known-limitations) · [Built with](#built-with)



## About

shengine is a small game engine built on OpenGL 3.3. It is a static library that a game links against, so a game is just its own Visual Studio project that references the engine. Everything lives in the `sh` namespace and one include, `<shengine.h>`, brings in the whole engine.

It was built to make small games quickly without needing to touch OpenGL directly. It handles the window, input, camera, lighting, models, text, physics and particles, and a game only has to describe what is in its world and what happens each frame. Pong and Tetris (see [Examples](#examples)) were both made with it.

A complete game, with a lit scene, a camera and a cube falling onto the ground, is short enough to read in one go:

```cpp
#include <shengine.h>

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
    sh::Plane ground;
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
- Window creation, delta time, resize handling and mouse capture (GLFW).
- Keyboard and mouse polling with three states: held (`isKeyPressed`), pressed this frame (`isKeyClicked`) and released this frame (`isKeyReleased`). A held key never counts as a fresh click.
- A free-fly camera that works from keyboard, mouse and scroll wheel.

**Rendering**
- Phong lighting (ambient, diffuse and specular) with up to 2 directional lights, 8 point lights and 4 spot lights per frame.
- Materials from a single colour or from diffuse and specular texture maps.
- Textures loaded from image files, or created from a solid colour.
- Model loading through Assimp, so it reads any format Assimp supports.
- Wireframe mode, and lamp markers for drawing point and spot lights.

**Shapes**
- `Cube`, `Quad`, `Tri` and `Sphere`.
- `Plane`, a grid that can be given height from a function, a heightmap image or an array, which makes it usable as terrain. It can report the height and the surface normal at any point.
- `PerlinNoise` with layered noise (`fbm`), for generating terrain and other random-looking data.

**Text**
- Fonts loaded from TrueType files (FreeType) into a texture atlas.
- `Text` that sits in the world, can be anchored by any corner, edge or centre, and can turn to always face the camera (billboard).
- `UIText` that is pinned to the screen, with an anchor, a pixel offset and a scale.

**Physics**
- Gravity, forces, impulses, mass, bounciness, friction and drag on any shape.
- Box, sphere and terrain colliders, with static objects, trigger zones, and layers and masks to choose what collides with what.
- Collision and trigger events (enter, stay and exit) that you hook up with your own lambdas.
- A fixed timestep, so the simulation behaves the same at any frame rate.

**Particles**
- `sh::Particle`, a simple particle emitter. Set a position, a direction, a radius, a particle size, a colour range and a density, and each particle gets a random start position, velocity and colour. Optional gravity, lifetime and spread.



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

**Physics.** A `PhysicsWorld` keeps a list of objects. You either hand it objects you own with `add()`, or ask it to build and own them with `create<T>()`. Each call to `step(dt)` adds the frame's time to an accumulator and advances the simulation in fixed steps of 1/120 of a second (at most 10 per frame, so a very slow frame slows the game down instead of snowballing). Objects removed from inside a collision callback are held back until the step has finished, so callbacks are safe to use for things like picking up or destroying objects.

**Rendering.** `begin()` sets the camera and the lights, and `draw()` applies the object's material and transform and issues the draw call. The lighting runs in a fragment shader, and the shaders live in `shengine/include/engine/shaders`. A game needs a `shaders/` folder next to its exe when it runs (the post-build step copies them there, and the example games include one).

**Text.** A `Font` is loaded once, and any number of `Text` and `UIText` objects can share it. Each piece of text keeps its own cached mesh, which is only rebuilt when its string changes, so text that stays the same costs almost nothing per frame.

**Resources.** The window, shaders, textures, meshes and fonts are move-only and clean up after themselves when they go out of scope, so there is no manual freeing. Anything that touches OpenGL needs the window to exist first, because the window creates the OpenGL context.



## Requirements

- Windows (the bundled libraries are built for MSVC).
- Visual Studio 2022 (the v143 toolset) with the **Desktop development with C++** workload.
- Building for **x64**.

Everything else the engine needs (GLFW, glad, GLM, Assimp, FreeType and stb) is already in the repository.



## Download

Clone the repository with git:

```
git clone https://github.com/shayusername/shengine.git
```

or use **Code > Download ZIP** on the GitHub page and extract it. The solution file is `shengine.sln`, and the property sheet that games import is `shengine.props`.



## Creating a new game, step by step

1. **Create the project.** File > New > Project > **Empty Project** (C++). Choose a new name and let it create a new solution.

2. **Add the engine.** Right-click the **solution** > Add > **Existing Project** > pick `shengine.vcxproj`.

3. **Reference the engine.** Right-click the game project > Add > Reference > **Projects** > tick `shengine`.

4. **Import the property sheet.** View > **Property Manager** (in Other Windows) > right-click the game project > **Add Existing Property Sheet** > select `shengine.props`.
   
5. **Add `main.cpp`.** Right-click the game's source files > Add > New Item. To check everything worked, use the following test program which displays a black screen:
   ```cpp
   #include <shengine.h>
   
   int main()
   {
       sh::Window window(800, 800, "test game");
       while (window.isOpen())
       {
           window.beginFrame();
   
           // ...
   
           window.endFrame();
       }
   }
   ```

6. **Set it as the startup project and build.** Right-click the game > Set as Startup Project, then press F5. Building the game rebuilds the engine first if it changed.



## Packaging the game

1. **Switch to Release mode.** In the Visual Studio toolbar, change the configuration to **Release**, the platform should be set to **x64**.

2. **Build the game.** Go to Build > **Build Solution**. Wait for the build to finish and check that there are no errors.

3. **Find the exe.** Right-click the game project > Properties > Configuration Properties > General and check **Output Directory**.

4. **Create a folder for the game.** Make a new folder somewhere outside the Visual Studio project and copy `game.exe` into this folder.

5. **Copy the assets.** If the game uses external assets such as fonts, media, models, etc. then put them into the new folder.

6. **Run the game.** Double click the `game.exe` file and the game should open without any issues.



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



## Examples

The `examples/` folder has two finished games made with the engine. Each zip contains the exe along with its `fonts/` and `shaders/` folders, so extract one and run it.

- `examples/pong.zip`
- `examples/tetris.zip`

They are also a good reference for how a finished game is laid out when it is packaged.



## Project layout

```
shengine.sln                solution
shengine.props              property sheet that games import
shengine.h                  the one header a game includes
shengine-documentation.pdf  extra documentation
shengine/
    include/engine/         engine headers (and the shaders)
    src/                    engine source
    shaders/                shaders
    external/               glad and stb
include/                    third-party headers (GLFW, glm, assimp, FreeType)
lib/                        third-party libraries
examples/                   pong and tetris
```



## Built with

[GLFW](https://www.glfw.org/) (windowing and input) · [glad](https://glad.dav1d.de/) (OpenGL loader) · [GLM](https://github.com/g-truc/glm) (maths) · [Assimp](https://github.com/assimp/assimp) (model loading) · [FreeType](https://freetype.org/) (fonts) · [stb_image](https://github.com/nothings/stb) (image loading)