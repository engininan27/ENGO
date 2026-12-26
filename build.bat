@echo off
cd /d "%~dp0"
cmake -B build -A x64 || goto :fail
cmake --build build --config Release --parallel || goto :fail
ctest --test-dir build -C Release --output-on-failure || goto :fail
echo.
echo Done: build\EngoMelody_artefacts\Release\VST3
pause
exit /b 0
:fail
echo BUILD FAILED - copy the first "error" line above.
pause
exit /b 1
