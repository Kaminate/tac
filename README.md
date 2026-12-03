# Tac
This repository contains the full source code, game assets, and formal documentation for the Tac game engine.

## Repository Structure
```
assets/                 Runtime loaded by the game (sound, textures, models...)
cmake/                  The directory CMAKE_MODULE_PATH is set to for find_package to find Find<package>.cmake files
run/                    Scripts and utilities
src/                    C++ source code
include/                Currently only used for OpenGL stuff
```

## Getting the source


```
git clone https://github.com/Kaminate/tac.git
cd tac
git submodule init
git submodule update
```

or

```
git clone --recurse-submodules https://github.com/Kaminate/tac.git
```

## Install DXC Shader Compiler (optional)

Download the latest dxc zip file from https://github.com/microsoft/DirectXShaderCompiler/releases and unzip it to `C:/Program Files (x86)/DXC/bin/" (see [tac-dx/CMakeLists.txt](./src/tac-desktop-app/tac-win32/tac-dx/CMakeLists.txt)).
You should have these two files.
- C:/Program Files (x86)/DXC/bin/x64/dxil.dll
- C:/Program Files (x86)/DXC/bin/x64/dxcompiler.dll
(D:/ also works)
If you don't install dxc, then it will fallback to a (possibly) older version in the windows sdk.


## Building ( Windows Visual Studio 2026 )

Configure with `run\run_vs2026.bat`, then open `build_vs2026\Tac.slnx`.

Or from the command line, using [CMakePresets.json](./CMakePresets.json):

```
cmake --preset vs2026
cmake --build --preset vs2026-debug
```

## License
(c) 2026 Nathan Park  
This work is liscensed under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License.  
You should have received a copy of the license along with this work.  
If not, see <http://creativecommons.org/licenses/by-nc-sa/4.0/>.  
[![Creative Commons License](assets/byncsa.png)](http://creativecommons.org/licenses/by-nc-sa/4.0/)

