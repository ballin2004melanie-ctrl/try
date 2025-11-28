#pragma once
#include "vec3.h"
#include <vector>
#include <cmath>

struct ImageTexture {
    int width = 0;
    int height = 0;
    std::vector<float> pixel_data; 
};

enum TextureType { TEX_NONE, TEX_SUN, TEX_EARTH, TEX_JUPITER, TEX_MARS, TEX_ICE, TEX_ROCK };

struct Material {
    float refractive_index = 1;
    float albedo[4] = {1,0,0,0}; // Diffuse, Specular, Reflect, Refract
    vec3 diffuse_color = {0,0,0}; // 用于材质颜色，对于贴图物体，通常设为 {1,1,1}
    float specular_exponent = 0;
    TextureType texType = TEX_NONE;
    int texture_id = -1; // 指向 loaded_textures 数组的索引
};

struct Sphere {
    vec3 center;
    float radius;
    Material material;
    
    // 动画参数
    float orbit_radius = 0; // 行星轨道半径
    float orbit_speed = 0;  // 轨道速度
    float orbit_angle = 0;  // 当前轨道角度
    float rotation_speed = 0; // 自转速度
    float rotation_angle = 0; // 当前自转角度
};

struct Ring {
    vec3 center;
    vec3 normal;
    float inner_r, outer_r;
    Material material;
};

// NEW: Orbit 结构体（简化为 Ring，但材质不同）
// 为了方便管理，我们直接在 scene.cpp 中创建 Ring 类型的轨道

// 射线求交结果
struct HitInfo {
    bool hit;
    vec3 point, normal;
    Material mat;
    vec3 obj_center;
    float rotation;
};