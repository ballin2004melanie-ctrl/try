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
std::vector<uint32_t> buffer(width *height);
BITMAPINFO bmi;

// 交互状态
POINT last_mouse_pos;
bool is_dragging = false;

static HDC gMemDC = NULL;
static HBITMAP gMemBmp = NULL;
static HBITMAP gOldBmp = NULL;
static int gBBw = 0;
static int gBBh = 0;

static void setup_backbuffer(HWND hwnd)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0)
        return;
    HDC hdc = GetDC(hwnd);
    if (!gMemDC)
        gMemDC = CreateCompatibleDC(hdc);
    if (gMemBmp)
    {
        SelectObject(gMemDC, gOldBmp);
        DeleteObject(gMemBmp);
        gMemBmp = NULL;
    }
    gMemBmp = CreateCompatibleBitmap(hdc, w, h);
    gOldBmp = (HBITMAP)SelectObject(gMemDC, gMemBmp);
    gBBw = w;
    gBBh = h;
    ReleaseDC(hwnd, hdc);
}

// 窗口名称和类名
const wchar_t CLASS_NAME[] = L"RayTracerWindowClass";

// 渲染参数
constexpr float fov = 1.05f; // 60 degrees Field of View
#define M_PI 3.14159265358979323846f

// -----------------------------------------------------------------------------
// 渲染帧函数 (包含柔和 Gamma 校正)
// -----------------------------------------------------------------------------
void render_frame()
{
    // 1. 计算相机基向量
    vec3 cam_dir = {-sinf(camera_yaw) * cosf(camera_pitch), sinf(camera_pitch), -cosf(camera_yaw) * cosf(camera_pitch)};
    vec3 cam_right = {cosf(camera_yaw), 0, sinf(camera_yaw)};
    vec3 cam_up = cross(cam_right, cam_dir).normalized();
    cam_right = cross(cam_dir, cam_up).normalized();

// 2. 光线追踪循环
#pragma omp parallel for schedule(dynamic)
    for (int j = 0; j < height; j++)
    {
        for (int i = 0; i < width; i++)
        {
            vec3 acc = {0, 0, 0};
            float dxs[2] = {0.25f, 0.75f};
            float dys[2] = {0.25f, 0.75f};
            for (int sy = 0; sy < 2; ++sy)
            {
                for (int sx = 0; sx < 2; ++sx)
                {
                    float x = (2 * (i + dxs[sx]) / (float)width - 1) * tanf(fov * 0.5f) * width / (float)height;
                    float y = -(2 * (j + dys[sy]) / (float)height - 1) * tanf(fov * 0.5f);
                    vec3 dir = (cam_dir + cam_right * x + cam_up * y).normalized();
                    acc = acc + cast_ray(camera_pos, dir);
                }
            }
            vec3 color = acc * 0.25f;

            float max_c = std::max(1.0f, std::max(std::max(color.x, color.y), color.z));
            vec3 mapped = color * (1.0f / max_c);

            float gamma = 0.7f;
            int r = (int)(255 * std::pow(mapped.x, gamma));
            int g = (int)(255 * std::pow(mapped.y, gamma));
            int b = (int)(255 * std::pow(mapped.z, gamma));

            r = std::min(255, std::max(0, r));
            g = std::min(255, std::max(0, g));
            b = std::min(255, std::max(0, b));
            buffer[i + j * width] = (0xFF << 24) | (r << 16) | (g << 8) | b;
        }
    }
}

// -----------------------------------------------------------------------------
// 窗口过程回调函数
// -----------------------------------------------------------------------------
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_CREATE:
        setup_backbuffer(hwnd);
        SetTimer(hwnd, 1, 16, NULL);
        return 0;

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
        if (is_dragging)
        {
            POINT curr;
            GetCursorPos(&curr);
            int dx = curr.x - last_mouse_pos.x;
            int dy = curr.y - last_mouse_pos.y;

            camera_yaw -= dx * 0.005f;
            camera_pitch -= dy * 0.005f;

            camera_pitch = std::max(-M_PI / 2.0f + 0.01f, std::min(M_PI / 2.0f - 0.01f, camera_pitch));

            last_mouse_pos = curr;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_KEYDOWN:
    {
        float speed = 0.5f;
        vec3 cam_dir = {-sinf(camera_yaw) * cosf(camera_pitch), sinf(camera_pitch), -cosf(camera_yaw) * cosf(camera_pitch)};
        vec3 cam_right = {cosf(camera_yaw), 0, sinf(camera_yaw)};

        if (wParam == 'W')
            camera_pos = camera_pos + cam_dir * speed;
        if (wParam == 'S')
            camera_pos = camera_pos - cam_dir * speed;
        if (wParam == 'A')
            camera_pos = camera_pos - cam_right * speed;
        if (wParam == 'D')
            camera_pos = camera_pos + cam_right * speed;
        if (wParam == 'R')
            toggle_scale_mode();

        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_SIZE:
        setup_backbuffer(hwnd);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_TIMER:
    {
        update_scene(0.016f);
        current_time += 0.016f;

        render_frame();

        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        int winW = rc.right - rc.left;
        int winH = rc.bottom - rc.top;
        double srcAspect = (double)width / (double)height;
        double dstAspect = (double)winW / (double)winH;
        int drawW, drawH;
        if (dstAspect > srcAspect)
        {
            drawH = winH;
            drawW = (int)(drawH * srcAspect);
        }
        else
        {
            drawW = winW;
            drawH = (int)(drawW / srcAspect);
        }
        int offX = (winW - drawW) / 2;
        int offY = (winH - drawH) / 2;
        HBRUSH brush = CreateSolidBrush(RGB(0, 0, 0));
        FillRect(gMemDC, &rc, brush);
        DeleteObject(brush);
        StretchDIBits(gMemDC,
                      offX, offY, drawW, drawH,
                      0, 0, width, height,
                      buffer.data(),
                      &bmi,
                      DIB_RGB_COLORS,
                      SRCCOPY);
        BitBlt(hdc, 0, 0, gBBw, gBBh, gMemDC, 0, 0, SRCCOPY);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// -----------------------------------------------------------------------------
// WinMain 入口函数
// -----------------------------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    init_scene();

    bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Cartoon Solar System Animator",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,

        CW_USEDEFAULT, CW_USEDEFAULT, width + 16, height + 39,

        NULL,
        NULL,
        hInstance,
        NULL);

    if (hwnd == NULL)
        return 0;

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
