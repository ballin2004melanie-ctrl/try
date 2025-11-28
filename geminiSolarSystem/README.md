# Gemini Solar System — 光线追踪太阳系

一个使用 C++ 编写、在 Windows 下运行的简易太阳系光线追踪演示。包含行星自转与公转、土星环、行星轨道显示、贴图加载、后期曝光与饱和度调整，以及太阳光晕等效果。

## 功能特性
- 太阳、八大行星与土星环渲染
- 行星自转与公转动画、轨道线显示
- 贴图加载（`stb_image`），支持多种行星纹理
- 阴影与反射（包含排除太阳自遮挡的修正）
- 后期处理：曝光、伽马校正、饱和度增强
- 太阳光晕与星空背景点缀
- Win32 原生窗口、`StretchDIBits` 显示像素缓冲

## 目录结构（关键文件）
- `main.cpp`：Win32 窗口与消息循环、渲染驱动
- `renderer.cpp/.h`：射线求交、光照、材质、后期与光晕
- `scene.cpp/.h`：场景初始化与动画、纹理加载
- `geometry.h`：几何与材质结构体
- `vec3.h`：基础向量运算
- `stb_image.h`：图像加载库
- `textures/`：行星贴图资源（`.jpg/.png`）
- `Makefile`：一键编译运行脚本（MinGW）

> 注意：项目根目录下的源文件是主版本；请不要与子目录 `geminiSolarSystem/` 下的同名文件混编，否则可能出现全局符号冲突。

## 运行环境要求
- Windows 10/11
- C++17 编译器
  - MinGW-w64 `g++`（支持 `-fopenmp`）
  - 或 Visual Studio `cl`（带 `user32.lib`、`gdi32.lib`）
- 可选：`mingw32-make`（使用 `Makefile` 便捷编译）

## 快速开始（MinGW）
1. 进入项目根目录：
   ```bat
   cd /d d:\computercourse\computer_graph\final_novel_technology\2509-CG-Course-Project\geminiSolarSystem
   ```
2. 直接编译并运行：
   ```bat
   g++ -O2 -std=c++17 -fopenmp main.cpp renderer.cpp scene.cpp -o solar.exe -lgdi32 -luser32
   .\solar.exe
   ```

## 使用 Makefile（推荐）
- 编译：
  ```bat
  mingw32-make
  ```
- 运行：
  ```bat
  mingw32-make run
  ```
- 结束进程（重编译前若需关闭旧窗口）：
  ```bat
  mingw32-make kill
  ```
- 清理：
  ```bat
  mingw32-make clean
  ```

`Makefile` 核心选项：
- 编译：`g++ -O2 -std=c++17 -fopenmp`
- 链接：`-lgdi32 -luser32`
- 源文件：`main.cpp renderer.cpp scene.cpp`

## 使用 MSVC 编译（可选）
在 “Developer Command Prompt for VS” 中：
```bat
cd /d d:\computercourse\computer_graph\final_novel_technology\2509-CG-Course-Project\geminiSolarSystem
cl /std:c++17 /O2 /openmp main.cpp renderer.cpp scene.cpp user32.lib gdi32.lib /Fe:solar.exe
solar.exe
```

## 控制说明
- 鼠标拖拽：旋转相机视角
- 键盘 `W/S/A/D`：前进/后退/左移/右移

## 纹理资源
- 路径：`textures/`（程序运行时从项目根目录加载）
- 常见文件：`sun.jpg`、`earth.jpg`、`jupiter.jpg`、`saturn.jpg`、`mars.jpg`、`venus.jpg`、`uranus.jpg`、`neptune.jpg` 等
- 若某贴图缺失或读取失败，渲染会使用回退颜色（洋红）便于定位问题

## 常见问题
- 无法覆盖 `solar.exe`（Permission denied）：
  ```bat
  taskkill /IM solar.exe /F
  ```
  然后重新编译运行
- 纹理未加载：请确认运行目录为项目根，且 `textures/` 中存在对应文件名
- 性能：已启用 OpenMP 并行；如需进一步优化，可调整分辨率或优化采样逻辑

## 致谢
- `stb_image.h` 由 Sean Barrett 等贡献的单文件图像库

