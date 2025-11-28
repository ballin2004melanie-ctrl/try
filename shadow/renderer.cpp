// renderer.cpp
#include "renderer.h"
#include <cmath>
#include <algorithm>

// 将颜色写入 0x00BBGGRR（DIB 32bit）
static unsigned int packBGR(const Vec3& c) {
    unsigned char r = (unsigned char)(clamp01(c.x) * 255.0 + 0.5);
    unsigned char g = (unsigned char)(clamp01(c.y) * 255.0 + 0.5);
    unsigned char b = (unsigned char)(clamp01(c.z) * 255.0 + 0.5);
    return (unsigned int)(b | (g << 8) | (r << 16));
}

// 球面坐标 → UV
static void sphereUV(const Vec3& n, double& u, double& v) {
    u = 0.5 + std::atan2(n.z, n.x) / (2.0 * M_PI);
    v = 0.5 - std::asin(n.y) / M_PI;
}

// 通用贴图采样
static Vec3 sampleTexture(const Texture& tex, double u, double v) {
    if (!tex.data) return Vec3(1,1,1);

    int x = int(u * tex.width)  % tex.width;
    int y = int(v * tex.height) % tex.height;
    if (x < 0) x += tex.width;
    if (y < 0) y += tex.height;

    int idx = (y * tex.width + x) * 3;
    return Vec3(
        tex.data[idx]     / 255.0,
        tex.data[idx + 1] / 255.0,
        tex.data[idx + 2] / 255.0
    );
}

// 行星贴图采样（考虑轴倾角 + 自转）
static Vec3 samplePlanetTex(const Planet& p, const Vec3& dirLocal) {
    Vec3 n = dirLocal.normalized();

    // 轴倾角：绕 X
    double ct = std::cos(p.axialTilt);
    double st = std::sin(p.axialTilt);
    Vec3 t(
        n.x,
        ct * n.y - st * n.z,
        st * n.y + ct * n.z
    );

    // 自转：绕 Y
    double cr = std::cos(p.rotationAngle);
    double sr = std::sin(p.rotationAngle);
    Vec3 r(
        cr * t.x + sr * t.z,
        t.y,
        -sr * t.x + cr * t.z
    );

    double u, v;
    sphereUV(r, u, v);
    return sampleTexture(p.texture, u, v);
}

Renderer::Renderer(int w, int h)
    : width(w), height(h) {
    frame.resize(w*h, 0);

    eye = Vec3(0, 120, 420);
    Vec3 target(0, 0, 0);
    Vec3 up(0, 1, 0);

    camDir   = (target - eye).normalized();
    camRight = camDir.cross(up).normalized();
    camUp    = camRight.cross(camDir).normalized();
}

void Renderer::setCamera(const Vec3& e, const Vec3& target, const Vec3& up) {
    eye      = e;
    camDir   = (target - e).normalized();
    camRight = camDir.cross(up).normalized();
    camUp    = camRight.cross(camDir).normalized();
}

static bool intersectSphere(const Ray& r, const Vec3& c, double rad, double& tHit) {
    Vec3 oc = r.o - c;
    double a = r.d.dot(r.d);
    double b = 2.0 * oc.dot(r.d);
    double c2 = oc.dot(oc) - rad*rad;
    double disc = b*b - 4*a*c2;
    if (disc < 0) return false;
    double sq = std::sqrt(disc);
    double t0 = (-b - sq) / (2*a);
    double t1 = (-b + sq) / (2*a);
    double t  = 1e30;
    if (t0 > 1e-4) t = t0;
    else if (t1 > 1e-4) t = t1;
    else return false;
    tHit = t;
    return true;
}

static bool isShadowed(const Scene& sc, const Vec3& point, const Planet* self) {
    Vec3 toSun = sc.sunPos - point;
    double distSun = toSun.length();
    Vec3 L = toSun / distSun;

    Ray r(point + L * 1e-3, L);
    double tHit;

    for (const auto& p : sc.planets) {
        if (&p == self) continue;
        if (intersectSphere(r, p.centerWorld, p.radius, tHit) && tHit < distSun)
            return true;
    }
    return false;
}

Vec3 Renderer::traceRay(const Ray& r) const {
    if (!scene) return Vec3(0,0,0);

    double tClosest = 1e30;
    bool   hitSun   = false;
    const Planet* hitPlanet = nullptr;

    // 太阳
    double tSun;
    if (intersectSphere(r, scene->sunPos, scene->sunRadius, tSun)) {
        tClosest = tSun;
        hitSun = true;
    }

    // 行星
    for (const auto& p : scene->planets) {
        double t;
        if (intersectSphere(r, p.centerWorld, p.radius, t) && t < tClosest) {
            tClosest  = t;
            hitSun    = false;
            hitPlanet = &p;
        }
    }

    if (tClosest == 1e30) {
        return scene->bgColor;  // 纯黑背景
    }

    Vec3 hitPos = r.o + r.d * tClosest;

    // 命中太阳
    if (hitSun) {
        Vec3 local = (hitPos - scene->sunPos) / scene->sunRadius;
        Vec3 c = sampleTexture(scene->sunTexture, 
                               0.5 + std::atan2(local.z, local.x)/(2*M_PI),
                               0.5 - std::asin(local.y)/M_PI);
        // 防止偏绿：轻微增强红色并限制亮度
        c.x = clamp01(c.x * 1.2);
        c.y = clamp01(c.y * 1.05);
        c.z = clamp01(c.z * 0.95);
        return c;
    }

    // 行星着色
    const Planet& p = *hitPlanet;
    Vec3 N = (hitPos - p.centerWorld).normalized();
    Vec3 L = (scene->sunPos - hitPos).normalized();
    Vec3 V = (eye - hitPos).normalized();

    Vec3 albedo = samplePlanetTex(p, N);

    bool shadow = isShadowed(*scene, hitPos, &p);

    double ndotl = std::max(0.0, N.dot(L));
    double ambient = 0.06;
    double diff = shadow ? 0.0 : ndotl;

    Vec3 H = (L + V).normalized();
    double ndoth = std::max(0.0, N.dot(H));
    double spec = shadow ? 0.0 : std::pow(ndoth, 50.0) * 0.25;

    Vec3 col = albedo * (ambient + diff) + Vec3(spec,spec,spec);

    // 简单曝光 + gamma + 饱和度
    double expv = scene->exposure;
    col.x = 1.0 - std::exp(-col.x * expv);
    col.y = 1.0 - std::exp(-col.y * expv);
    col.z = 1.0 - std::exp(-col.z * expv);

    double invGamma = 1.0 / scene->gamma;
    col.x = std::pow(clamp01(col.x), invGamma);
    col.y = std::pow(clamp01(col.y), invGamma);
    col.z = std::pow(clamp01(col.z), invGamma);

    double sat = scene->saturation;
    double luma = col.x*0.299 + col.y*0.587 + col.z*0.114;
    col.x = luma + (col.x - luma)*sat;
    col.y = luma + (col.y - luma)*sat;
    col.z = luma + (col.z - luma)*sat;

    col.x = clamp01(col.x);
    col.y = clamp01(col.y);
    col.z = clamp01(col.z);

    return col;
}

void Renderer::render(double /*timeSec*/) {
    if (!scene) return;

    double aspect = double(width) / double(height);
    double scale  = std::tan(fovRad * 0.5);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {

            double nx = (2.0 * (x + 0.5) / double(width)  - 1.0) * aspect * scale;
            double ny = (1.0 - 2.0 * (y + 0.5) / double(height)) * scale;

            Vec3 dir = (camDir + camRight*nx + camUp*ny).normalized();
            Ray  r(eye, dir);

            Vec3 c = traceRay(r);
            frame[y * width + x] = packBGR(c);
        }
    }
}