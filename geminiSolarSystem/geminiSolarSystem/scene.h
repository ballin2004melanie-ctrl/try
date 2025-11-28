#pragma once
#include <vector>
#include "geometry.h"

// 全局场景数据声明
extern std::vector<Sphere> spheres;
extern std::vector<Ring> rings;
extern std::vector<vec3> lights;

// 全局状态声明
extern vec3 camera_pos;
extern float camera_yaw;
extern float camera_pitch;
extern float current_time;

// 函数声明
void init_scene();
void update_scene(float dt);