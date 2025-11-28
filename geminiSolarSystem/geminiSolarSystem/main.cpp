#include <windows.h>
#include <vector>
#include <cmath>
#include <string>
#include <algorithm>
#include <omp.h>
#include "scene.h"
#include "renderer.h"

// 屏幕配置
const int width = 640;
const int height = 480;
std::vector<uint32_t> buffer(width * height);
BITMAPINFO bmi;

// 交互状态
POINT last_mouse_pos;
bool is_dragging = false;

// 窗口过程回调
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_LBUTTONDOWN:
        is_dragging = true;
        GetCursorPos(&last_mouse_pos);
        SetCapture(hwnd);
        return 0;
    case WM_LBUTTONUP:
        is_dragging = false;
        ReleaseCapture();
        return 0;
    case WM_MOUSEMOVE:
        if (is_dragging) {
            POINT curr;
            GetCursorPos(&curr);
            int dx = curr.x - last_mouse_pos.x;
            int dy = curr.y - last_mouse_pos.y;
            camera_yaw -= dx * 0.005f;
            camera_pitch -= dy * 0.005f;
            if(camera_pitch > 1.5f) camera_pitch = 1.5f;
            if(camera_pitch < -1.5f) camera_pitch = -1.5f;
            last_mouse_pos = curr;
        }
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) PostQuitMessage(0);
        {
            vec3 forward = {sinf(camera_yaw), 0.0f, -cosf(camera_yaw)};
            vec3 right = {cosf(camera_yaw), 0.0f, sinf(camera_yaw)};
            float speed = 1.0f;
            if (wParam == 'W') camera_pos = camera_pos + forward * speed;
            if (wParam == 'S') camera_pos = camera_pos - forward * speed;
            if (wParam == 'A') camera_pos = camera_pos - right * speed;
            if (wParam == 'D') camera_pos = camera_pos + right * speed;
            if (wParam == VK_SPACE) camera_pos.y += speed;
            if (wParam == VK_SHIFT) camera_pos.y -= speed;
        }
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int main() {
    const char* CLASS_NAME = "SolarRayTracer";
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = CLASS_NAME;
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0, CLASS_NAME, "Solar System Raytracer (Multi-file)",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, width + 20, height + 40,
        NULL, NULL, GetModuleHandle(NULL), NULL
    );

    bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height; 
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    init_scene();

    HDC hdc = GetDC(hwnd);
    MSG msg = {};
    
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            update_scene(0.05f);

            float fov = 1.05f;
            vec3 cam_dir = {sinf(camera_yaw)*cosf(camera_pitch), sinf(camera_pitch), -cosf(camera_yaw)*cosf(camera_pitch)};
            vec3 cam_right = {cosf(camera_yaw), 0, sinf(camera_yaw)};
            vec3 cam_up = cross(cam_right, cam_dir).normalized();
            cam_right = cross(cam_dir, cam_up).normalized();

            #pragma omp parallel for schedule(dynamic)
            for (int j = 0; j < height; j++) {
                for (int i = 0; i < width; i++) {
                    float x =  (2 * (i + 0.5f) / (float)width  - 1) * tanf(fov * 0.5f) * width / (float)height;
                    float y = -(2 * (j + 0.5f) / (float)height - 1) * tanf(fov * 0.5f);
                    vec3 dir = (cam_dir + cam_right * x + cam_up * y).normalized();
                    
                    vec3 color = cast_ray(camera_pos, dir);
                    
                    float max_c = std::max(1.0f, std::max(std::max(color.x, color.y), color.z));
                    vec3 mapped = color * (1.0f/max_c); 
                    
                    int r = (int)(255 * std::pow(mapped.x, 0.45f));
                    int g = (int)(255 * std::pow(mapped.y, 0.45f));
                    int b = (int)(255 * std::pow(mapped.z, 0.45f));
                    
                    buffer[j*width + i] = (r << 16) | (g << 8) | b;
                }
            }
            StretchDIBits(hdc, 0, 0, width, height, 0, 0, width, height, buffer.data(), &bmi, DIB_RGB_COLORS, SRCCOPY);
            Sleep(10);
        }
    }
    return 0;
}
