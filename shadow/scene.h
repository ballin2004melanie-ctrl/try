// scene.h
#pragma once
#include <string>
#include <vector>
#include "vec3.h"

struct Texture {
    int width  = 0;
    int height = 0;
    int channels = 0;
    unsigned char* data = nullptr;
};

struct Planet {
    std::string name;

    double radius = 1.0;

    double orbitRadius = 0.0;
    double orbitSpeed  = 0.0;  // 弧度/秒
    double orbitPhase  = 0.0;

    double rotationSpeed = 0.0;
    double rotationPhase = 0.0;
    double axialTilt     = 0.0; // 弧度

    Vec3 baseColor = Vec3(1,1,1);

    std::string texturePath;
    Texture texture;

    // 运行时更新
    Vec3 centerWorld;
    double rotationAngle = 0.0;
};

struct Scene {
    std::vector<Planet> planets;

    Vec3 sunPos;
    double sunRadius = 60.0;
    Texture sunTexture;

    Vec3 bgColor = Vec3(0,0,0); // 纯黑背景

    double exposure   = 1.3;
    double gamma      = 2.2;
    double saturation = 1.1;
};

Scene createDefaultScene();
void  updateScene(Scene& sc, double t);
void  freeScene(Scene& sc);