#include "scene.h"
#include <cmath>
#include <algorithm>
#include <fstream>
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define M_PI 3.14159265358979323846f

std::vector<Sphere> spheres;
std::vector<Ring> rings;
std::vector<Ring> orbits; // NEW: 轨道数组
std::vector<vec3> lights;
std::vector<ImageTexture> loaded_textures;
static std::vector<float> base_radii;
static std::vector<float> base_orbit_radii;
static std::vector<float> scale_amp;
static std::vector<float> scale_freq;
enum ScaleMode
{
    SCALE_REAL,
    SCALE_VIEW
};
static ScaleMode scale_mode = SCALE_VIEW;
static bool use_scale_curve = false;
static int moon_idx = -1;
static int moon_orbit_idx = -1;
static float moon_orbit_base = 3.0f;
static float moon_orbit_ratio = 60.0f;
static float orbit_real_scale = 3.0f;

vec3 camera_pos = {0, 40, 60};
float camera_yaw = 0.0f;
float camera_pitch = -0.6f;
float current_time = 0.0f;

int load_texture_from_file(const char *filename)
{
    int w, h, n;
    unsigned char *data = stbi_load(filename, &w, &h, &n, 3);

    if (!data)
    {
        std::cerr << "Error: Could not load texture file: " << filename << std::endl;
        return -1;
    }

    ImageTexture tex;
    tex.width = w;
    tex.height = h;
    tex.pixel_data.resize(w * h * 3);

    for (int i = 0; i < w * h * 3; ++i)
    {
        tex.pixel_data[i] = (float)data[i] / 255.0f;
    }

    stbi_image_free(data);
    loaded_textures.push_back(tex);
    std::cout << "Loaded texture: " << filename << " (" << w << "x" << h << ")" << std::endl;
    return loaded_textures.size() - 1;
}

void init_scene()
{
    spheres.clear();
    rings.clear();
    orbits.clear(); // NEW: 清空轨道
    lights.clear();
    loaded_textures.clear();
    base_radii.clear();
    scale_amp.clear();
    scale_freq.clear();

    // --- 纹理加载 ---
    int sun_tex_id = load_texture_from_file("textures/sun.jpg");
    int mercury_tex_id = load_texture_from_file("textures/mercury.jpg");
    int venus_tex_id = load_texture_from_file("textures/venus.jpg");
    int earth_tex_id = load_texture_from_file("textures/earth.jpg");
    int mars_tex_id = load_texture_from_file("textures/mars.jpg");
    int jupiter_tex_id = load_texture_from_file("textures/jupiter.jpg");
    int saturn_tex_id = load_texture_from_file("textures/saturn.jpg");
    int uranus_tex_id = load_texture_from_file("textures/uranus.jpg");
    int neptune_tex_id = load_texture_from_file("textures/neptune.jpg");

    // --- 材质定义 ---
    Material mat_sun = {1.0, {2.0, 0.0, 0.0, 0.0}, {1, 1, 1}, 0, TEX_SUN, sun_tex_id};
    Material mat_mercury = {1.0, {0.9, 0.1, 0.0, 0.0}, {1, 1, 1}, 20, TEX_ROCK, mercury_tex_id};
    Material mat_venus = {1.0, {0.9, 0.1, 0.0, 0.0}, {1, 1, 1}, 20, TEX_NONE, venus_tex_id};
    Material mat_earth = {1.0, {0.6, 0.3, 0.1, 0.0}, {1, 1, 1}, 80, TEX_EARTH, earth_tex_id};
    Material mat_mars = {1.0, {0.9, 0.1, 0.0, 0.0}, {1, 1, 1}, 10, TEX_NONE, mars_tex_id};
    Material mat_jupiter = {1.0, {0.7, 0.2, 0.0, 0.0}, {1, 1, 1}, 100, TEX_JUPITER, jupiter_tex_id};
    Material mat_saturn = {1.0, {0.7, 0.2, 0.0, 0.0}, {1, 1, 1}, 100, TEX_ICE, saturn_tex_id};
    Material mat_uranus = {1.0, {0.7, 0.2, 0.0, 0.0}, {1, 1, 1}, 100, TEX_ICE, uranus_tex_id};
    Material mat_neptune = {1.0, {0.7, 0.2, 0.0, 0.0}, {1, 1, 1}, 100, TEX_ICE, neptune_tex_id};

    Material mat_saturn_ring = {1.0, {0.9, 0.0, 0.0, 0.0}, {1.0, 0.9, 0.8}, 10, TEX_NONE, -1};

    // NEW: 轨道材质 - 纯白色，发光（albedo[0] = 1.0f 漫反射, 但我们想要它发光）
    // 为了让轨道独立发光，我们把 albedo[0] 设置为一个很小的值，并把 diffuse_color 设置为纯白。
    // 在 renderer.cpp 中，我们会把轨道渲染成不受光照影响的纯白色。
    Material mat_orbit = {1.0, {0.0, 0.0, 0.0, 0.0}, {1.0, 1.0, 1.0}, 0, TEX_NONE, -1};
    // 实际上，我们可以在 renderer.cpp 中直接判断 orbit 材质，然后输出固定颜色。

    // --- 天体实例化 ---
    // 1. 太阳 (索引 0)
    spheres.push_back({{0, 0, 0}, 4.0f, mat_sun, 0, 0, 0, 0.05f, 0});
    lights.push_back({0, 0, 0});

    // 2. 水星
    spheres.push_back({{8, 0, 0}, 0.8f, mat_mercury, 8.0f, 1.5f, 0.0f, 3.0f, 0.0f});
    orbits.push_back({{0, 0, 0}, {0, 1, 0}, spheres.back().orbit_radius - 0.05f, spheres.back().orbit_radius + 0.05f, mat_orbit}); // 添加轨道

    // 3. 金星
    spheres.push_back({{13, 0, 0}, 1.2f, mat_venus, 13.0f, 0.7f, 4.0f, 2.5f, 0.0f});
    orbits.push_back({{0, 0, 0}, {0, 1, 0}, spheres.back().orbit_radius - 0.05f, spheres.back().orbit_radius + 0.05f, mat_orbit});

    // 4. 地球
    spheres.push_back({{18, 0, 0}, 1.5f, mat_earth, 18.0f, 0.5f, 5.5f, 4.0f, 0.0f});
    orbits.push_back({{0, 0, 0}, {0, 1, 0}, spheres.back().orbit_radius - 0.05f, spheres.back().orbit_radius + 0.05f, mat_orbit});

    // 5. 火星
    spheres.push_back({{23, 0, 0}, 1.0f, mat_mars, 23.0f, 0.4f, 1.0f, 0.9f, 0.0f});
    orbits.push_back({{0, 0, 0}, {0, 1, 0}, spheres.back().orbit_radius - 0.05f, spheres.back().orbit_radius + 0.05f, mat_orbit});

    // 6. 木星
    spheres.push_back({{30, 0, 0}, 2.8f, mat_jupiter, 30.0f, 0.3f, 1.0f, 5.0f, 0.0f});
    orbits.push_back({{0, 0, 0}, {0, 1, 0}, spheres.back().orbit_radius - 0.05f, spheres.back().orbit_radius + 0.05f, mat_orbit});

    // 7. 土星
    spheres.push_back({{40, 0, 0}, 2.4f, mat_saturn, 40.0f, 0.2f, 3.5f, 4.5f, 0.0f});
    rings.push_back({{0, 0, 0}, {0, 1, 0}, 3.0f, 5.0f, mat_saturn_ring}); // 土星环
    orbits.push_back({{0, 0, 0}, {0, 1, 0}, spheres.back().orbit_radius - 0.05f, spheres.back().orbit_radius + 0.05f, mat_orbit});

    // 8. 天王星
    spheres.push_back({{50, 0, 0}, 1.6f, mat_uranus, 50.0f, 0.15f, 0.5f, 1.2f, 0.0f});
    orbits.push_back({{0, 0, 0}, {0, 1, 0}, spheres.back().orbit_radius - 0.05f, spheres.back().orbit_radius + 0.05f, mat_orbit});

    // 9. 海王星
    spheres.push_back({{60, 0, 0}, 1.5f, mat_neptune, 60.0f, 0.1f, 0.5f, 1.1f, 0.0f});
    Material mat_moon = {1.0, {0.9, 0.1, 0.0, 0.0}, {1, 1, 1}, 20, TEX_ROCK, mercury_tex_id};
    float moon_orbit_r = moon_orbit_base;
    spheres.push_back({{spheres[3].center.x + moon_orbit_r, 0, spheres[3].center.z}, 0.4f, mat_moon, moon_orbit_r, 1.2f, 0.0f, 0.8f, 0.0f});
    moon_idx = (int)spheres.size() - 1;
    orbits.push_back({spheres[3].center, {0, 1, 0}, moon_orbit_r - 0.03f, moon_orbit_r + 0.03f, mat_orbit});
    moon_orbit_idx = (int)orbits.size() - 1;

    base_radii.resize(spheres.size());
    base_orbit_radii.resize(spheres.size());
    for (size_t i = 0; i < spheres.size(); ++i)
    {
        base_radii[i] = spheres[i].radius;
        base_orbit_radii[i] = spheres[i].orbit_radius;
    }
    scale_amp.resize(spheres.size(), 0.0f);
    scale_freq.resize(spheres.size(), 0.0f);
    if (scale_amp.size() >= 9)
    {
        scale_amp[0] = 0.0f;
        scale_freq[0] = 0.0f;
        scale_amp[1] = 0.08f;
        scale_freq[1] = 0.6f;
        scale_amp[2] = 0.06f;
        scale_freq[2] = 0.5f;
        scale_amp[3] = 0.10f;
        scale_freq[3] = 0.7f;
        scale_amp[4] = 0.08f;
        scale_freq[4] = 0.65f;
        scale_amp[5] = 0.12f;
        scale_freq[5] = 0.55f;
        scale_amp[6] = 0.12f;
        scale_freq[6] = 0.5f;
        scale_amp[7] = 0.10f;
        scale_freq[7] = 0.45f;
        scale_amp[8] = 0.10f;
        scale_freq[8] = 0.4f;
    }
    orbits.push_back({{0, 0, 0}, {0, 1, 0}, spheres.back().orbit_radius - 0.05f, spheres.back().orbit_radius + 0.05f, mat_orbit});
}

void update_scene(float dt)
{
    current_time += dt;
    for (size_t i = 0; i < spheres.size(); ++i)
    {
        auto &s = spheres[i];
        if (s.orbit_radius > 0)
        {
            s.orbit_angle += s.orbit_speed * dt;
            if ((int)i == moon_idx)
            {
                vec3 ec = spheres[3].center;
                if (scale_mode == SCALE_REAL)
                {
                    float earth_r = spheres[3].radius;
                    s.orbit_radius = moon_orbit_ratio * earth_r;
                }
                else
                {
                    s.orbit_radius = moon_orbit_base;
                }
                s.center.x = ec.x + s.orbit_radius * cosf(s.orbit_angle);
                s.center.z = ec.z + s.orbit_radius * sinf(s.orbit_angle);
                if (moon_orbit_idx >= 0 && moon_orbit_idx < (int)orbits.size())
                {
                    float thickness = (scale_mode == SCALE_REAL) ? std::max(0.05f, 0.1f * spheres[3].radius) : 0.03f;
                    orbits[moon_orbit_idx].center = ec;
                    orbits[moon_orbit_idx].inner_r = s.orbit_radius - thickness;
                    orbits[moon_orbit_idx].outer_r = s.orbit_radius + thickness;
                }
            }
            else
            {
                float orbit_r = base_orbit_radii[i];
                if (scale_mode == SCALE_REAL)
                    orbit_r *= orbit_real_scale;
                s.center.x = orbit_r * cosf(s.orbit_angle);
                s.center.z = orbit_r * sinf(s.orbit_angle);
                if (i > 0 && i - 1 < orbits.size())
                {
                    float thickness = (scale_mode == SCALE_REAL) ? std::max(0.05f, 0.02f * spheres[i].radius) : 0.05f;
                    orbits[i - 1].center = {0, 0, 0};
                    orbits[i - 1].inner_r = orbit_r - thickness;
                    orbits[i - 1].outer_r = orbit_r + thickness;
                }
            }
        }
        s.rotation_angle += s.rotation_speed * dt;
        float r = base_radii.empty() ? s.radius : base_radii[i];
        if (scale_mode == SCALE_REAL)
        {
            static const float ratios[] = {109.0f, 0.383f, 0.949f, 1.0f, 0.532f, 10.97f, 9.14f, 3.98f, 3.86f};
            float k = 3.0f / 10.97f;
            if ((int)i == moon_idx)
                r = k * 0.273f;
            else if (i < sizeof(ratios) / sizeof(ratios[0]))
                r = k * ratios[i];
        }
        if (use_scale_curve)
        {
            float a = (scale_amp.empty() ? 0.0f : scale_amp[i]);
            float f = (scale_freq.empty() ? 0.0f : scale_freq[i]);
            r = r * (1.0f + a * sinf(f * current_time));
        }
        s.radius = r;
    }
    // 更新土星环中心（假设土星是 spheres[6]）
    if (!rings.empty() && spheres.size() > 6)
    {
        rings[0].center = spheres[6].center;
    }
}

void toggle_scale_mode()
{
    scale_mode = (scale_mode == SCALE_REAL) ? SCALE_VIEW : SCALE_REAL;
}
