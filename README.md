# Tac
This repository contains the full source code, game assets, and formal documentation for the Tac game engine.
Requires Visual Studio 2026 and CMake 4.0.

## Repository Structure
```
assets/                 Runtime loaded by the game (sound, textures, models...)
cmake/                  Engine dependencies for cmake's find_package command
run/                    Scripts and utilities
src/                    Game engine source code
include/                OpenGL
```

## Getting the source

```
git clone https://github.com/Kaminate/tac.git
```

## Install DXC Shader Compiler (optional)

Download the latest dxc zip file from https://github.com/microsoft/DirectXShaderCompiler/releases and unzip it to `C:/Program Files (x86)/DXC/bin/` (see [tac-dx/CMakeLists.txt](./src/tac-desktop-app/tac-win32/tac-dx/CMakeLists.txt)).
You should have these two files.
- `C:/Program Files (x86)/DXC/bin/x64/dxil.dll`
- `C:/Program Files (x86)/DXC/bin/x64/dxcompiler.dll`
(D:/ also works)
If you don't install dxc, then it will fallback to a (possibly) older version in the windows sdk.

## Building and running the tests

```
cmake --preset vs2026
cmake --build --preset vs2026-debug
ctest --preset vs2026-debug
```

## Building your game with Tac (requires Python)

```
py run/add_game_to_tac.py <path_to_my_game>
cmake --preset vs2026-local
```

where `<path_to_my_game>` contains a valid cmake project.
This creates (or updates) `CMakeUserPresets.json` (gitignored).
Then open the solution at `build_vs2026\Tac.slnx`.

## License
(c) 2026 Nate Park  
This work is licensed under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License.  
You should have received a copy of the license along with this work.  
If not, see <http://creativecommons.org/licenses/by-nc-sa/4.0/>.  
[![Creative Commons License](assets/byncsa.png)](http://creativecommons.org/licenses/by-nc-sa/4.0/)

