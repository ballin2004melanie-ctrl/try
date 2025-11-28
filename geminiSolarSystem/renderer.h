#pragma once
#include "vec3.h"

// 主渲染函数：发射光线并返回颜色
vec3 cast_ray(const vec3 &orig, const vec3 &dir, int depth=0);