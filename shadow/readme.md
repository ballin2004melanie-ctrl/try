#  Planetary RayTracing  - 行星光线追踪

一个基于 纯 C++ 实现，无需任何第三方库,用于计算机图形学教学的光线追踪项目。

##  项目功能
- 行星 公转
- 行星 自转
- 基于经纬度的 程序纹理
- 动态光照
- 实时正确的昼夜分界线
- 阴影检测

##  目录结构
- vec3.h : 基础向量数学
- scene.h : 行星定义、场景定义
- renderer.cpp : 光线追踪：求交、光照、阴影、纹理
- main.cpp : 建行星系统，更新自转/公转，写出PPM文件

##  运行编译
-  项目依赖 C++17，无第三方库，可在任意系统使用 g++ 编译。
 git clone https://github.com/YourRepoName/planet-raytracer.git
 cd planet-raytracer
 g++ -O2 -std=c++17 main.cpp renderer.cpp -o solar
