#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

class Window
{
public:
    bool Initialize(int width, int height, const wchar_t* title);
    bool PumpMessages();
    void Shutdown();
    HWND GetHWND() const { return hwnd_; }
    bool ConsumeResize(uint32_t& outWidth, uint32_t& outHeight);

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

    HWND hwnd_ = nullptr;
    bool running_ = true;
    bool resized_ = false;
    uint32_t width_ = 0;
    uint32_t height_ = 0;
};
