#include "core/Window.h"

bool Window::Initialize(int width, int height, const wchar_t* title)
{
    HINSTANCE instance = GetModuleHandle(nullptr);
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"DeferredRHIWindow";
    RegisterClass(&wc);

    width_ = static_cast<uint32_t>(width);
    height_ = static_cast<uint32_t>(height);

    hwnd_ = CreateWindowEx(
        0,
        wc.lpszClassName,
        title,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        width,
        height,
        nullptr,
        nullptr,
        instance,
        nullptr);

    if (!hwnd_)
    {
        return false;
    }

    SetWindowLongPtr(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

bool Window::ConsumeResize(uint32_t& outWidth, uint32_t& outHeight)
{
    if (!resized_)
    {
        return false;
    }

    resized_ = false;
    outWidth = width_;
    outHeight = height_;
    return true;
}

    ShowWindow(hwnd_, SW_SHOW);
    return true;
}

bool Window::PumpMessages()
{
    MSG msg = {};
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);

        if (msg.message == WM_QUIT)
        {
            running_ = false;
        }
    }

    return running_;
}

void Window::Shutdown()
{
    if (hwnd_)
    {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
}

LRESULT CALLBACK Window::WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg)
    {
    case WM_SIZE:
    {
        auto* window = reinterpret_cast<Window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
        if (window)
        {
            window->width_ = static_cast<uint32_t>(LOWORD(lparam));
            window->height_ = static_cast<uint32_t>(HIWORD(lparam));
            window->resized_ = true;
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProc(hwnd, msg, wparam, lparam);
    }
}
