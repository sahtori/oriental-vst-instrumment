@echo off
setlocal
echo === Building Maqam VST3 for Windows (Release x64) ===
where cmake >nul 2>&1
if errorlevel 1 (
    echo ERROR: CMake not found. Install CMake from https://cmake.org/download/ and Visual Studio Build Tools with C++.
    pause
    exit /b 1
)

cmake -B build -DCMAKE_BUILD_TYPE=Release -A x64
if errorlevel 1 (
    echo ERROR: CMake configure failed.
    pause
    exit /b 1
)

cmake --build build --config Release --parallel
if errorlevel 1 (
    echo ERROR: Build failed.
    pause
    exit /b 1
)

echo.
echo Build complete! Your VST3 bundle is located in:
echo   build\Maqam_artefacts\Release\VST3\Maqam.vst3
echo.
echo Copy that .vst3 folder to:
echo   C:\Program Files\Common Files\VST3\
echo Then rescan plugins inside FL Studio, Ableton Live, Reaper, or Cubase.
pause
