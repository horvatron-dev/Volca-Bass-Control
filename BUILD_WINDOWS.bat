@echo off
setlocal

where cmake >nul 2>nul
if errorlevel 1 (
  echo ERROR: CMake 3.22 or newer is required.
  exit /b 1
)

cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 exit /b 1

cmake --build build --config Release --parallel
if errorlevel 1 exit /b 1

echo.
echo Build complete. Look for the Standalone EXE in:
echo   build\VolcaBassControlStandalone_artefacts\Release\
echo And the VST3 plugin in:
echo   build\VolcaBassControl_artefacts\Release\
echo.
pause
