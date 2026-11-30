@echo off
rem Build lab 3 (Windows, MSYS2 UCRT64, package mingw-w64-ucrt-x86_64-glfw)
g++ -std=c++17 -O2 -Iinclude ^
    src/main.cpp src/Camera.cpp src/Mesh.cpp src/Shader.cpp src/ShadowMap.cpp ^
    src/SolarSystem.cpp src/Texture.cpp src/glad.c ^
    -o lab3.exe -lglfw3 -lopengl32 -lgdi32
if %errorlevel% neq 0 exit /b %errorlevel%
echo Build OK. Run: lab3.exe
