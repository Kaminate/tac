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

## Building ( Linux Fedora 32 Visual Studio Code )

(untested)

```
su
yum check-update
yum install code // install the vs code ide
yum install gdb // install a debugger
yum install cmake-fedora // install build tools
```
(in vs code)
```
install C/C++ extension 
install cmake tools extension
open command palette (ctrl + shift + p)
>CMake: Select a Kit (selected kit will appear on status bar)
>CMake: Select Variant (Debug)
>CMake: Configure (Generates build files using kit and variant)
>CMake: Build

in .vscode/launch.json set
    "program": "${workspaceFolder}/build_unix_makefiles/src/creation/Creation",
in .vscode/settings.json set
    "cmake.buildDirectory": "${workspaceFolder}/build_unix_makefiles"
this is for run/run_unix_makefiles.h
```

## Building ( MacOS, Visual Studio Code )

```
TODO:
create a tac environment repo?
- that automatically creates a ~/.vimrc that sources the github vimrc?
- that downloads ~/.bash_profile
  which contains an alias for gvim
  which adds cmake to the path
- that sets terminal.app to
  preferences --> profile --> shell --> run command --> source ~/.bash_profile
```

install homebrew package manager
```
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

install cmake using brew
``` 
brew install cmake
```

install sdl2 using brew. sdl2 is used as the window manager
```
brew install sdl2
```

install gdb
```
brew install gdb
nevermind, the x64 architecture is reqyired
```

install visual studio code 
https://code.visualstudio.com/download


(alternatively?)
```
brew install --cask visual-studio-code
```

```
cd run
sh ./run_unix_makefiles.sh
```

in vscode
```
install extension C/C++ 
install extension C/C++ Extension Pack
install extension CMake
install extension CMake Tools
open command palette (ctrl + shift + p)

>Cmake: Configure (Generates build files using kit and variant)

```

note: if the cmake configure fails with error no cmake at ""
```
>Preference: Open User Settings (JSON)
```
ensure that settings.json contains 
"cmake.cmakePath": "/Applications/CMAKE.app/Contents/bin/cmake"
or wherever your cmake is installed to


in vscode
```
>Tasks: Configure Task
+-> Create tasks.json file from template
+-> Others

this generates task.json
modify it 
```


## License
(c) 2026 Nathan Park  
This work is liscensed under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License.  
You should have received a copy of the license along with this work.  
If not, see <http://creativecommons.org/licenses/by-nc-sa/4.0/>.  
[![Creative Commons License](assets/byncsa.png)](http://creativecommons.org/licenses/by-nc-sa/4.0/)

