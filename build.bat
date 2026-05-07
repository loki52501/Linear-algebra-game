@echo off
echo Building Linear Algebra Visualizer...
g++ -O2 -std=c++17 -I. -Ilib\raylib-src\src main.cpp -Llib\raylib-src\src -lraylib -lopengl32 -lgdi32 -lwinmm -o linalg_vis.exe
if %ERRORLEVEL% == 0 (
    echo Build successful! Run linalg_vis.exe
) else (
    echo Build failed.
)
