#pragma once
#include <vector>
#include "geometry.h"

extern std::vector<ImageTexture> loaded_textures;

extern std::vector<Sphere> spheres;
extern std::vector<Ring> rings;  // 用于土星环
extern std::vector<Ring> orbits; // NEW: 用于行星轨道
extern std::vector<vec3> lights;

extern vec3 camera_pos;
extern float camera_yaw;
extern float camera_pitch;
extern float current_time;

void init_scene();
void update_scene(float dt);
void toggle_scale_mode();
