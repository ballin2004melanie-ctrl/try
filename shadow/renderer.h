#pragma once
#include <windows.h>
#include "scene.h"

// 定义 PI
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Ray {
    Vec3 o, d;
    Ray() {}
    Ray(const Vec3& oo, const Vec3& dd) : o(oo), d(dd) {}
};

class Renderer {
public:
    Renderer(int w, int h);

    void setScene(Scene* s) { scene = s; }
    void setCamera(const Vec3& eye, const Vec3& target, const Vec3& up);
    void render(double timeSec);

    const std::vector<unsigned int>& getFrame() const { return frame; }
    int  getWidth()  const { return width; }
    int  getHeight() const { return height; }

private:
    int width, height;
    Scene* scene = nullptr;

    Vec3 eye, camDir, camRight, camUp;
    double fovRad = 45.0 * M_PI / 180.0;

    std::vector<unsigned int> frame;

    Vec3 traceRay(const Ray& r) const;
};