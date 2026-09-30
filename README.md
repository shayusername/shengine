# shengine
a game engine/framework using openGL by me for personal use



## Creating a new game, step by step

1. **Create the project.** File > New > Project > **Empty Project** (C++). Choose a new name and let it create a new solution.

2. **Set the platform to x64.** In the toolbar, change the platform dropdown from x86 to **x64**. If x64 isn't listed, use Build > Configuration Manager > Active solution platform > New > x64.

3. **Add the engine.** Right-click the **solution** > Add > **Existing Project** > pick `C:\Users\shay\source\repos\shengine\shengine\shengine.vcxproj`. The engine isn't copied, so every game shares the same source and any engine improvement shows up in all of them.

4. **Check the engine's platform.** In Build > Configuration Manager, make sure `shengine` is x64 and ticked to build for Debug and Release.

5. **Reference the engine.** Right-click the game project > Add > Reference > **Projects** > tick `shengine`.

6. **Import the property sheet.** View > **Property Manager** > right-click the game project > **Add Existing Property Sheet** > select `shengine-game.props`. This handles the include paths, C++20, and all linker libraries. If you prefer to do it manually, these are the settings it replaces:
   - C/C++ > General > Additional Include Directories: the engine folder and `C:\OpenGL\include`
   - C/C++ > Language > C++ Language Standard: ISO C++20
   - Linker > General > Additional Library Directories: your GLFW lib folder
   - Linker > Input > Additional Dependencies: `glfw3.lib;opengl32.lib;user32.lib;gdi32.lib;shell32.lib;%(AdditionalDependencies)`

7. **Set the working directory.** Game properties > Debugging > **Working Directory** > `$(ProjectDir)`, so `"assets/..."` paths resolve to the game's own folder. This one isn't in the props file because it's a debugger setting.

8. **Add `main.cpp`.** Right-click the game's Source Files > Add > New Item, and start from:
   ```cpp
   #include "engine.h"
   #include <iostream>

   int main()
   {
       try
       {
           sh::Window window(800, 800, "My Game");
           sh::Renderer renderer;
           // ...
       }
       catch (const std::exception& e)
       {
           std::cerr << "fatal error: " << e.what() << std::endl;
           return 1;
       }
   }
   ```
   Use whatever namespace you settled on (`sh::` per your error messages).

9. **Set it as the startup project and build.** Right-click the game > Set as Startup Project, then press F5. Building the game rebuilds the engine first if it changed.
