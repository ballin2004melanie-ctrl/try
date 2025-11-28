#include "scene.h"
#include <cmath>

// 实例化全局变量
std::vector<Sphere> spheres;
std::vector<Ring> rings;
std::vector<vec3> lights;

vec3 camera_pos = {0, 5, 25};
float camera_yaw = 0.0f;
float camera_pitch = -0.2f;
float current_time = 0.0f;

void init_scene() {
    spheres.clear();
    rings.clear();
    lights.clear();

    // 材质定义
    Material mat_sun   = {1.0, {2.0, 0.0, 0.0, 0.0}, {1, 1, 0}, 0, TEX_SUN};
    Material mat_earth = {1.0, {0.6, 0.3, 0.1, 0.0}, {0, 0, 1}, 50, TEX_EARTH};
    Material mat_saturn= {1.0, {0.6, 0.3, 0.0, 0.0}, {0.8,0.7,0.5}, 50, TEX_JUPITER};
    Material mat_ring  = {1.0, {0.6, 0.5, 0.0, 0.0}, {0.6,0.5,0.4}, 10, TEX_NONE};

    // 1. 太阳
    spheres.push_back({{0,0,0}, 4.0f, mat_sun, 0, 0, 0, 0.05f, 0});
    lights.push_back({0,0,0}); 

    // 2. 地球
    spheres.push_back({{10,0,0}, 1.5f, mat_earth, 10.0f, 0.5f, 0.0f, 1.0f, 0.0f});

    // 3. 土星
    spheres.push_back({{18,0,0}, 2.5f, mat_saturn, 18.0f, 0.2f, 2.0f, 0.8f, 0.0f});

    // 土星环
    rings.push_back({{18,0,0}, {0.4, 1, 0.2}, 3.0f, 5.0f, mat_ring});
}

void update_scene(float dt) {
    current_time += dt;
    for (size_t i=0; i<spheres.size(); ++i) {
        if (spheres[i].orbit_radius > 0) {
            spheres[i].orbit_angle += spheres[i].orbit_speed * dt;
            spheres[i].center.x = cos(spheres[i].orbit_angle) * spheres[i].orbit_radius;
            spheres[i].center.z = sin(spheres[i].orbit_angle) * spheres[i].orbit_radius;
        }
        spheres[i].rotation_angle += spheres[i].rotation_speed * dt;
        
        // 更新土星环位置 (硬编码：索引2是土星)
        if (i == 2) {
            rings[0].center = spheres[i].center;
            rings[0].normal = vec3{0.2f, 1.0f, 0.0f}.normalized(); 
        }
    }
}