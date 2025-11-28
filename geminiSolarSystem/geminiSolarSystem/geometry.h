#pragma once
#include "vec3.h"

enum TextureType { TEX_NONE, TEX_SUN, TEX_EARTH, TEX_JUPITER };

struct Material {
    float refractive_index = 1;
    float albedo[4] = {1,0,0,0}; // Diffuse, Specular, Reflect, Refract
    vec3 diffuse_color = {0,0,0};
    float specular_exponent = 0;
    TextureType texType = TEX_NONE;
};

struct Sphere {
    vec3 center;
    float radius;
    Material material;
    
    // 动画参数
    float orbit_radius = 0;
    float orbit_speed = 0;
    float orbit_angle = 0;
    float rotation_speed = 0;
    float rotation_angle = 0; 
};

struct Ring {
    vec3 center;
    vec3 normal;
    float inner_r, outer_r;
    Material material;
};

// 射线求交结果
struct HitInfo {
    bool hit;
    vec3 point, normal;
    Material mat;
    vec3 obj_center;
    float rotation;
};