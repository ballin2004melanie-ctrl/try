#include "renderer.h"
#include "scene.h"
#include <cmath>
#include <algorithm>
#include <tuple>

// --- 内部辅助函数 ---
float noise(float x, float y, float z) {
    return (std::sin(x) + std::sin(y) + std::sin(z)) / 3.0f;
}

vec3 get_texture_color(const vec3& p, const vec3& center, TextureType type, float rotation) {
    vec3 d = (p - center).normalized();
    float cr = cos(rotation), sr = sin(rotation);
    float nx = d.x * cr - d.z * sr;
    float nz = d.x * sr + d.z * cr;
    
    // float u = 0.5f + atan2(nz, nx) / (2 * 3.14159f); // 未使用，但保留逻辑
    // float v = 0.5f - asin(d.y) / 3.14159f;

    if (type == TEX_SUN) {
        float n = noise(nx*10 + current_time, d.y*10, nz*10);
        return {1.0f, 0.6f + 0.4f*n, 0.1f}; 
    }
    else if (type == TEX_EARTH) {
        float n = noise(nx*4, d.y*4, nz*4);
        if (n > 0.1) return {0.1f, 0.5f, 0.1f}; 
        return {0.1f, 0.2f, 0.8f};
    }
    else if (type == TEX_JUPITER) {
        float bands = sin(d.y * 20.0f + noise(nx*5, d.y*2, nz*5)*2.0f);
        return bands > 0 ? vec3{0.9f, 0.8f, 0.6f} : vec3{0.7f, 0.6f, 0.4f};
    }
    return {1,1,1};
}

vec3 reflect(const vec3 &I, const vec3 &N) {
    return I - N*2.f*(I*N);
}

// --- 求交逻辑 ---
std::tuple<bool, float> ray_sphere_intersect(const vec3 &orig, const vec3 &dir, const Sphere &s) {
    vec3 L = s.center - orig;
    float tca = L*dir;
    float d2 = L*L - tca*tca;
    if (d2 > s.radius*s.radius) return {false, 0};
    float thc = std::sqrt(s.radius*s.radius - d2);
    float t0 = tca-thc, t1 = tca+thc;
    if (t0>.001) return {true, t0};
    if (t1>.001) return {true, t1};
    return {false, 0};
}

std::tuple<bool, float> ray_ring_intersect(const vec3 &orig, const vec3 &dir, const Ring &r) {
    float denom = r.normal * dir;
    if (std::abs(denom) > 1e-4) {
        float t = (r.center - orig) * r.normal / denom;
        if (t > 0.001) {
            vec3 p = orig + dir * t;
            float dist = (p - r.center).norm();
            if (dist >= r.inner_r && dist <= r.outer_r) return {true, t};
        }
    }
    return {false, 0};
}

HitInfo scene_intersect(const vec3 &orig, const vec3 &dir) {
    HitInfo result = {false, {0,0,0}, {0,0,0}, {}, {0,0,0}, 0};
    float nearest_dist = 1e10;

    for (const auto &s : spheres) {
        auto [hit, d] = ray_sphere_intersect(orig, dir, s);
        if (hit && d < nearest_dist) {
            nearest_dist = d;
            result.hit = true;
            result.point = orig + dir * d;
            result.normal = (result.point - s.center).normalized();
            result.mat = s.material;
            result.obj_center = s.center;
            result.rotation = s.rotation_angle;
        }
    }

    for (const auto &r : rings) {
        auto [hit, d] = ray_ring_intersect(orig, dir, r);
        if (hit && d < nearest_dist) {
            nearest_dist = d;
            result.hit = true;
            result.point = orig + dir * d;
            result.normal = r.normal; 
            if (dir * result.normal > 0) result.normal = -result.normal;
            result.mat = r.material;
            float dist = (result.point - r.center).norm();
            float band = sin(dist * 10.0f);
            result.mat.diffuse_color = band > 0 ? vec3{0.6f, 0.5f, 0.4f} : vec3{0.5f, 0.4f, 0.3f};
        }
    }
    return result;
}

vec3 cast_ray(const vec3 &orig, const vec3 &dir, int depth) {
    auto hit = scene_intersect(orig, dir);
    if (depth > 3 || !hit.hit) {
        float stars = std::pow(std::max(0.f, noise(dir.x*100, dir.y*100, dir.z*100)), 20.f);
        return vec3{0.05, 0.05, 0.1} + vec3{1,1,1} * stars * 0.8; 
    }

    vec3 base_color = hit.mat.diffuse_color;
    if (hit.mat.texType != TEX_NONE) {
        base_color = get_texture_color(hit.point, hit.obj_center, hit.mat.texType, hit.rotation);
    }

    if (hit.mat.albedo[0] > 1.0f) return base_color; 

    vec3 reflect_dir = reflect(dir, hit.normal).normalized();
    vec3 reflect_color = {0,0,0};
    if (hit.mat.albedo[2] > 0) reflect_color = cast_ray(hit.point, reflect_dir, depth + 1);

    float diffuse = 0, specular = 0;
    for (const auto &light : lights) {
        vec3 light_dir = (light - hit.point).normalized();
        float dist_to_light = (light - hit.point).norm();

        vec3 shadow_orig = hit.point + hit.normal * 1e-3; 
        auto shadow_hit = scene_intersect(shadow_orig, light_dir);
        if (shadow_hit.hit && (shadow_hit.point - shadow_orig).norm() < dist_to_light) continue; 

        diffuse += std::max(0.f, light_dir * hit.normal);
        specular += std::pow(std::max(0.f, -reflect(-light_dir, hit.normal) * dir), hit.mat.specular_exponent);
    }

    return base_color * diffuse * hit.mat.albedo[0] + 
           vec3{1., 1., 1.} * specular * hit.mat.albedo[1] + 
           reflect_color * hit.mat.albedo[2];
}