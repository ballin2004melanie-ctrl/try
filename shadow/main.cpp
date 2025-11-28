// main.cpp
// main.cpp
#include <windows.h>
#include "renderer.h"
#include "scene.h"

static Renderer*  gRenderer = nullptr;
static Scene      gScene;
static BITMAPINFO gBmi;
static double     gTime = 0.0;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        int w = gRenderer->getWidth();
        int h = gRenderer->getHeight();
        const auto& frame = gRenderer->getFrame();

        StretchDIBits(
            hdc,
            0, 0, w, h,
            0, 0, w, h,
            frame.data(),
            &gBmi,
            DIB_RGB_COLORS,
            SRCCOPY
        );

        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_TIMER: {
        gTime += 0.03;
        updateScene(gScene, gTime);
        gRenderer->render(gTime);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_DESTROY:
        freeScene(gScene);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    int width  = 900;
    int height = 600;

    gScene = createDefaultScene();
    gRenderer = new Renderer(width, height);
    gRenderer->setScene(&gScene);

    ZeroMemory(&gBmi, sizeof(gBmi));
    gBmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    gBmi.bmiHeader.biWidth       = width;
    gBmi.bmiHeader.biHeight      = -height; // top-down
    gBmi.bmiHeader.biPlanes      = 1;
    gBmi.bmiHeader.biBitCount    = 32;
    gBmi.bmiHeader.biCompression = BI_RGB;

    WNDCLASS wc = {};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.lpszClassName = "GeminiSolarWinClass";
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    RegisterClass(&wc);

    HWND hwnd = CreateWindow(
        "GeminiSolarWinClass",
        "Gemini Solar System (Raytraced)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        width + 16, height + 39,
        nullptr, nullptr, hInst, nullptr
    );

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    gRenderer->render(0.0);
    SetTimer(hwnd, 1, 33, nullptr); // ~30 FPS

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    delete gRenderer;
    return 0;
}