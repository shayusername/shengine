# shengine
a game engine/framework using openGL by me for personal use



## creating a new game, step by step

1. **create the project.** file > new > project > **empty project** (C++). choose a new name and let it create a new solution.

2. **set the platform to x64.** in the toolbar, change the platform dropdown from x86 to **x64**. if x64 isn't listed, use build > configuration manager > active solution platform > new > x64.

3. **add the engine.** right-click the **solution** > add > **existing project** > pick `shengine.vcxproj`.

4. **check the engine's platform.** in build > configuration manager, make sure `shengine` is x64 and ticked to build for debug and release.

5. **reference the engine.** right-click the game project > add > reference > **projects** > tick `shengine`.

6. **import the property sheet.** view > **property manager** (in other windows) > right-click the game project > **add existing property sheet** > select `shengine.props`.
   
7. **add `main.cpp`.** right-click the game's source files > add > new item, and start from:
   ```cpp
   #include "../shengine.h"
   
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

9. **set it as the startup project and build.** right-click the game > set as startup project, then press f5. building the game rebuilds the engine first if it changed.
