// main.cpp
#include "framework.h"
#include <d3d11.h>
#include <d3dcompiler.h>

#pragma comment (lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

#include "Camera.h"
#include "Renderer.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Globals
HWND g_hWnd;
Camera camera;

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

bool InitWindow(HINSTANCE hInstance, int nCmdShow, int graphicsAPI);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    auto graphicsAPI = Rendering::Renderer::GRAPHICS_API::DX12;
    if (!InitWindow(hInstance, nCmdShow, graphicsAPI)) return 0;

    auto rdr = Rendering::Renderer();

    RECT rect;
    GetClientRect(g_hWnd, &rect);

    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;

    if (!rdr.InitD3D(g_hWnd, graphicsAPI, width, height)) return 0;

    camera.SetAspectRatio(width, height);

    // Main loop
    MSG msg = {};
    while (msg.message != WM_QUIT)
    {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else
        {
            camera.UpdatePosition();
            rdr.Render(camera);
        }
    }

    rdr.CleanD3D();
    return 0;
}

bool InitWindow(HINSTANCE hInstance, int nCmdShow, int graphicsAPI)
{
    const wchar_t CLASS_NAME[] = L"DX11WindowClass";

    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    RegisterClass(&wc);

    const wchar_t* windowTitle;
    switch (graphicsAPI)
    {
    case Rendering::Renderer::GRAPHICS_API::DX11:
        windowTitle = L"DirectX Renderer (DX11)";
        break;
    case Rendering::Renderer::GRAPHICS_API::DX12:
        windowTitle = L"DirectX Renderer (DX12)";
        break;
    default:
        MessageBoxA(nullptr, "Invalid Graphics API", "Error", MB_OK);
        return false;
    }
    

    g_hWnd = CreateWindowEx(
        0, CLASS_NAME, windowTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!g_hWnd) return false;
    ShowWindow(g_hWnd, nCmdShow);
    return true;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_DESTROY)
    {
        PostQuitMessage(0);
        return 0;
    }

    switch (msg)
    {
    case WM_MOUSEMOVE:
        {
            static POINT lastPos = {-1, -1};
            POINT currentPos;
            currentPos.x = GET_X_LPARAM(lParam);
            currentPos.y = GET_Y_LPARAM(lParam);

            if (lastPos.x >= 0)
            {
                const float sensitivity = 0.2f;

                int deltaX = currentPos.x - lastPos.x;
                int deltaY = currentPos.y - lastPos.y;

                camera.yaw += deltaX * sensitivity;
                camera.pitch += deltaY * sensitivity;

                // Clamp pitch here as above
            }
            lastPos = currentPos;
        }
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}
