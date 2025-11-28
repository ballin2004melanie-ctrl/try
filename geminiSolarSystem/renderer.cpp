#include "renderer.h"
#include "scene.h"
#include <cmath>
#include <algorithm>
#include <tuple>
#include <iostream>

#define M_PI 3.14159265358979323846f

// --- 前置声明 (确保你的项目中已正确链接这些函数) ---
// ray_sphere_intersect, ray_ring_intersect, get_background 应该和之前版本一致

vec3 sample_texture(const vec3 &d, const ImageTexture &tex, float rotation_angle)
{
    if (tex.width == 0 || tex.height == 0 || tex.pixel_data.empty())
    {
        return {1.0f, 0.0f, 1.0f}; // 洋红色回退
    }

    float rot = -rotation_angle;
    float cr = cos(rot), sr = sin(rot);
    vec3 d_rot = {d.x * cr - d.z * sr, d.y, d.x * sr + d.z * cr};

    float u = 0.5f + std::atan2(d_rot.z, d_rot.x) / (2.0f * M_PI);
    float clamped_y = std::min(1.0f, std::max(-1.0f, d_rot.y));
    float v = 1.0f - (0.5f - std::asin(clamped_y) / M_PI);

    float xf = u * (tex.width - 1);
    float yf = v * (tex.height - 1);
    int i0 = std::max(0, std::min((int)std::floor(xf), tex.width - 1));
    int j0 = std::max(0, std::min((int)std::floor(yf), tex.height - 1));
    int i1 = std::min(i0 + 1, tex.width - 1);
    int j1 = std::min(j0 + 1, tex.height - 1);
    float sx = xf - i0;
    float sy = yf - j0;

    auto idx = [&](int ii, int jj)
    { return (jj * tex.width + ii) * 3; };
    int i00 = idx(i0, j0);
    int i10 = idx(i1, j0);
    int i01 = idx(i0, j1);
    int i11 = idx(i1, j1);

    vec3 c00 = {tex.pixel_data[i00 + 0], tex.pixel_data[i00 + 1], tex.pixel_data[i00 + 2]};
    vec3 c10 = {tex.pixel_data[i10 + 0], tex.pixel_data[i10 + 1], tex.pixel_data[i10 + 2]};
    vec3 c01 = {tex.pixel_data[i01 + 0], tex.pixel_data[i01 + 1], tex.pixel_data[i01 + 2]};
    vec3 c11 = {tex.pixel_data[i11 + 0], tex.pixel_data[i11 + 1], tex.pixel_data[i11 + 2]};

    vec3 c0 = c00 * (1.0f - sx) + c10 * sx;
    vec3 c1 = c01 * (1.0f - sx) + c11 * sx;
    vec3 c = c0 * (1.0f - sy) + c1 * sy;
    return c;
}

vec3 get_texture_color(const vec3 &p, const vec3 &center, TextureType type, int texture_id, float rotation)
{
    vec3 d = (p - center).normalized();

    if (texture_id >= 0 && texture_id < loaded_textures.size())
    {
        return sample_texture(d, loaded_textures[texture_id], rotation);
    }
    return {1.0, 0.0, 1.0};
}

vec3 reflect(const vec3 &I, const vec3 &N)
{
    return I - N * 2.f * (I * N);
}

// --- 射线求交函数 (来自您的代码) ---
std::tuple<bool, float> ray_sphere_intersect(const vec3 &orig, const vec3 &dir, const Sphere &s)
{
    vec3 L = s.center - orig;
    float tca = L * dir;
    float d2 = L * L - tca * tca;
    if (d2 > s.radius * s.radius)
        return {false, 0};
    float thc = std::sqrt(s.radius * s.radius - d2);
    float t0 = tca - thc, t1 = tca + thc;
    if (t0 > .001f)
        return {true, t0};
    if (t1 > .001f)
        return {true, t1};
    return {false, 0};
}

std::tuple<bool, float> ray_ring_intersect(const vec3 &orig, const vec3 &dir, const Ring &r)
{
    float denom = r.normal * dir;
    if (std::abs(denom) > 1e-4f)
    {
        float t = (r.center - orig) * r.normal / denom;
        if (t > 0.001f)
        {
            vec3 p = orig + dir * t;
            float dist = (p - r.center).norm();
            if (dist >= r.inner_r && dist <= r.outer_r)
                return {true, t};
        }
    }
    return {false, 0};
}

vec3 get_background(const vec3 &orig, const vec3 &dir)
{
    vec3 color = {0, 0, 0};
    float stars = std::pow(std::max(0.f, sinf(dir.x * 500.f) * sinf(dir.y * 500.f) * sinf(dir.z * 500.f)), 60.f);
    color = color + vec3{1.f, 1.f, 1.f} * stars;
    if (!spheres.empty())
    {
        vec3 to_sun = (spheres[0].center - orig).normalized();
        float a = std::max(0.f, to_sun * dir);
        float halo = std::pow(a, 40.f) * 0.03f;
        color = color + vec3{0.9f, 0.8f, 0.5f} * halo;
    }
    return color;
}

// MODIFIED: scene_intersect (现在包含轨道)
HitInfo scene_intersect(const vec3 &orig, const vec3 &dir, size_t &sph_idx, size_t &ring_idx)
{
    HitInfo result = {false, {0, 0, 0}, {0, 0, 0}, {}, {0, 0, 0}, 0};
    float nearest = 1e10f;
    sph_idx = (size_t)-1;
    ring_idx = (size_t)-1; // -1 表示没有击中环或轨道

    // 1. 求交球体
    for (size_t i = 0; i < spheres.size(); ++i)
    {
        const auto &s = spheres[i];
        auto [hit, d] = ray_sphere_intersect(orig, dir, s);
        if (hit && d < nearest)
        {
            nearest = d;
            result.hit = true;
            result.point = orig + dir * d;
            result.normal = (result.point - s.center).normalized();
            result.mat = s.material;
            result.obj_center = s.center;
            result.rotation = s.rotation_angle;
            sph_idx = i;
            ring_idx = (size_t)-1;
        }
    }

    // 2. 求交土星环
    for (size_t i = 0; i < rings.size(); ++i)
    {
        const auto &r = rings[i];
        auto [hit, d] = ray_ring_intersect(orig, dir, r);
        if (hit && d < nearest)
        {
            nearest = d;
            result.hit = true;
            result.point = orig + dir * d;
            result.normal = r.normal;
            if (dir * result.normal > 0)
                result.normal = -result.normal;
            result.mat = r.material;
            result.obj_center = r.center;
            result.rotation = 0;
            sph_idx = (size_t)-1;
            ring_idx = i;
        }
    }

    // NEW: 3. 求交行星轨道（仅在没有击中任何实体时显示，以免遮挡行星）
    if (!result.hit)
    {
        for (size_t i = 0; i < orbits.size(); ++i)
        {
            const auto &o = orbits[i];
            auto [hit, d] = ray_ring_intersect(orig, dir, o);
            if (hit && d < nearest)
            {
                nearest = d;
                result.hit = true;
                result.point = orig + dir * d;
                result.normal = o.normal;
                if (dir * result.normal > 0)
                    result.normal = -result.normal;
                result.mat = o.material;
                result.obj_center = o.center;
                result.rotation = 0;
                sph_idx = (size_t)-1;
                ring_idx = (size_t)-2;
            }
        }
    }
    return result;
}

// --- MODIFIED FUNCTION: cast_ray (渲染轨道，调整亮度和对比度) ---
vec3 cast_ray(const vec3 &orig, const vec3 &dir, int depth)
{
    size_t hit_sph_idx = (size_t)-1;
    size_t hit_ring_idx = (size_t)-1;
    auto hit = scene_intersect(orig, dir, hit_sph_idx, hit_ring_idx);

    if (!hit.hit || depth > 3)
    {
        if (depth == 0)
            return get_background(orig, dir);
        return {0, 0, 0};
    }

    vec3 base_color = hit.mat.diffuse_color;
    if (hit.mat.texType != TEX_NONE)
    {
        base_color = get_texture_color(hit.point, hit.obj_center, hit.mat.texType, hit.mat.texture_id, hit.rotation);
    }

    // 太阳自发光 (Emissive)
    if (hit.mat.albedo[0] > 1.0f)
    {
        // 修正：加入径向衰减，使太阳中心更亮
        float radial_fade = 1.0f / (1.0f + (hit.point - hit.obj_center).norm() * 0.1f);
        return base_color * hit.mat.albedo[0] * radial_fade;
    }

    // 渲染轨道（用 -2 标识）
    if (hit_ring_idx == (size_t)-2)
    {
        return hit.mat.diffuse_color;
    }

    // -------------------------------------------------------
    // 关键修正：调整亮度和对比度
    // -------------------------------------------------------
    float ambient_intensity = 0.10f;
    float diffuse_multiplier = 1.00f;
    float specular_multiplier = 0.60f;

    float diffuse = 0, specular = 0;

    for (const auto &light : lights)
    {
        vec3 light_dir = (light - hit.point).normalized();
        float dist_to_light = (light - hit.point).norm();

        vec3 shadow_orig = hit.point + hit.normal * 1e-3;

        size_t shadow_sph_idx = (size_t)-1;
        size_t shadow_ring_idx = (size_t)-1;
        auto shadow_hit = scene_intersect(shadow_orig, light_dir, shadow_sph_idx, shadow_ring_idx);

        // 阴影检测逻辑 (排除太阳和轨道)
        if (shadow_hit.hit && shadow_sph_idx != 0 && shadow_ring_idx != (size_t)-2 && (shadow_hit.point - shadow_orig).norm() < dist_to_light)
        {
            continue; // 处于阴影中
        }

        diffuse += std::max(0.f, light_dir * hit.normal);
        specular += std::pow(std::max(0.f, -reflect(-light_dir, hit.normal) * dir), hit.mat.specular_exponent);
    }

    // 3. 反射光线
    vec3 reflect_dir = reflect(dir, hit.normal).normalized();
    vec3 reflect_color = {0, 0, 0};
    if (hit.mat.albedo[2] > 0)
        reflect_color = cast_ray(hit.point + hit.normal * 1e-3, reflect_dir, depth + 1);

    // 4. 最终颜色组合
    vec3 final_color = base_color * ambient_intensity +
                       base_color * diffuse * hit.mat.albedo[0] * diffuse_multiplier +
                       vec3{1., 1., 1.} * specular * hit.mat.albedo[1] * specular_multiplier +
                       reflect_color * hit.mat.albedo[2];

    // -------------------------------------------------------
    // 后期处理 - 伽马校正和曝光
    // -------------------------------------------------------
    float gamma = 2.2f;
    float exposure = 0.75f;

    final_color = final_color * exposure;
    float gray = 0.299f * final_color.x + 0.587f * final_color.y + 0.114f * final_color.z;
    float sat = 2.50f;
    final_color = vec3{gray, gray, gray} * (1.0f - sat) + final_color * sat;
    final_color.x = std::pow(final_color.x, 1.0f / gamma);
    final_color.y = std::pow(final_color.y, 1.0f / gamma);
    final_color.z = std::pow(final_color.z, 1.0f / gamma);

    return final_color;
}
