# Лабораторна №3 з комп'ютерної графіки: модель системи Альфа Центавра

OpenGL 3.3 Core, C++17, GLFW, GLAD, GLM, stb_image.

## Збірка (Windows, MSYS2 UCRT64)

Потрібен лише GLFW (`pacman -S mingw-w64-ucrt-x86_64-glfw`); GLAD, GLM і stb_image уже лежать у `include/` та `src/glad.c`.

```
build.bat
lab3.exe
```

Або вручну:

```
g++ -std=c++17 -O2 -Iinclude src/main.cpp src/Camera.cpp src/Mesh.cpp src/Shader.cpp src/ShadowMap.cpp src/SolarSystem.cpp src/Texture.cpp src/glad.c -o lab3.exe -lglfw3 -lopengl32 -lgdi32
```

Запускати з кореня проєкту: шляхи до `shaders/`, `models/`, `textures/` відносні.

Linux: `g++ -std=c++17 -O2 -Iinclude src/*.cpp src/glad.c -o lab3 -lglfw -lGL -ldl`

## Керування

| Клавіша | Дія |
|---|---|
| W/A/S/D, Q/E | політ камери (Shift - швидше) |
| ПКМ + миша або стрілки | поворот камери, коліщатко - зум |
| Tab | вибрати наступне тіло (контур через стенсіл) |
| F | камера стежить за вибраним тілом (W/S - ближче/далі) |
| X | зняти виділення |
| 1 / 2 / 3 | увімк./вимк. зорю A / зорю B / прожектор корабля |
| T | тіні, G - сяйво зір, N - нормалі (геометричний шейдер) |
| P | пауза, +/- - швидкість часу, R - скинути камеру, Esc - вихід |

## Ресурси

`tools/gen_assets.py` процедурно генерує всі OBJ-моделі, текстури планет і грані скайбокса (`python tools/gen_assets.py`, потрібні numpy і pillow). Готові файли вже лежать у `models/` і `textures/`.
