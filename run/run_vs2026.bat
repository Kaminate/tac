cls

:: change directory to that of this file (in case this bat file was called from another path )
:: so the pushd and popd calls later refer to the root tac dir
pushd "%~dp0"

:: loop label for goto
:loop

:: change directory from tac/run to tac/ before running cmake
pushd ..
:: generate project files into build_vs2026 (see CMakePresets.json)
:: -WDev enables developer warnings
cmake --preset vs2026 --log-level=VERBOSE -Wdev

:: build the project
:: cmake --build --preset vs2026-debug

popd

:: user input triggers each loop iteration
pause

:: cls at end (instead of at beginning) to show vcvars
cls
goto :loop
