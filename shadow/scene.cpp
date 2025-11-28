#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "scene.h"
#include <cmath>
#include <iostream>

static void loadTexture(Texture& tex, const std::string& path) {
    tex.data = stbi_load(path.c_str(), &tex.width, &tex.height, &tex.channels, 3);
    if (!tex.data) {
        std::cerr << "Failed to load texture: " << path << "\n";
    }
}

Scene createDefaultScene() {
    Scene sc;

    sc.sunPos    = Vec3(0,0,0);
    sc.sunRadius = 65.0;
    sc.bgColor   = Vec3(0,0,0); // 黑背景

    auto addPlanet = [&](const std::string& name,
                         double radius,
                         double orbitR, double orbitS, double orbitP,
                         double rotS,   double rotP,
                         double tiltDeg,
                         const Vec3& color,
                         const std::string& texPath)
    {
        Planet p;
        p.name          = name;
        p.radius        = radius;
        p.orbitRadius   = orbitR;
        p.orbitSpeed    = orbitS;
        p.orbitPhase    = orbitP;
        p.rotationSpeed = rotS;
        p.rotationPhase = rotP;
        p.axialTilt     = tiltDeg * M_PI / 180.0;
        p.baseColor     = color;
        p.texturePath   = texPath;

        loadTexture(p.texture, texPath);
        sc.planets.push_back(p);
    };

    addPlanet("Mercury", 12, 120, 1.6, 0.0,  3.0, 0.0, 0.0,
              Vec3(1,0.9,0.7), "../geminiSolarSystem/textures/mercury.jpg");

    addPlanet("Venus",   17, 160, 1.2, 0.5, -1.0, 0.0, 3.0,
              Vec3(0.9,0.8,0.6), "../geminiSolarSystem/textures/venus.jpg");

    addPlanet("Earth",   18, 210, 1.0, 1.0,  2.0, 0.0, 23.4,
              Vec3(0.2,0.5,1.0), "../geminiSolarSystem/textures/earth.jpg");

    addPlanet("Mars",    14, 260, 0.8, 2.0,  2.1, 0.0, 25.0,
              Vec3(0.9,0.4,0.2), "../geminiSolarSystem/textures/mars.jpg");

    addPlanet("Jupiter", 40, 320, 0.4, 2.4,  1.4, 0.0, 3.0,
              Vec3(1.0,0.9,0.7), "../geminiSolarSystem/textures/jupiter.jpg");

    loadTexture(sc.sunTexture, "../geminiSolarSystem/textures/sun.jpg");

    return sc;
}

void updateScene(Scene& sc, double t) {
    for (auto& p : sc.planets) {
        double a = t * p.orbitSpeed + p.orbitPhase;
        p.centerWorld = sc.sunPos + Vec3(std::cos(a) * p.orbitRadius,
                                         0.0,
                                         std::sin(a) * p.orbitRadius);
        p.rotationAngle = t * p.rotationSpeed + p.rotationPhase;
    }
}

void freeScene(Scene& sc) {
    for (auto& p : sc.planets) {
        if (p.texture.data) {
            stbi_image_free(p.texture.data);
            p.texture.data = nullptr;
        }
    }
    if (sc.sunTexture.data) {
        stbi_image_free(sc.sunTexture.data);
        sc.sunTexture.data = nullptr;
    }
}