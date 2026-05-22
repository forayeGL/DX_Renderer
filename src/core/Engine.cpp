#include "core/Engine.h"

bool Engine::Initialize()
{
    if (!window_.Initialize(1280, 720, L"DeferredRHI"))
    {
        return false;
    }

    rhiThread_.Initialize(window_.GetHWND());
    renderThread_.Initialize(&rhiThread_);
    return true;
}

void Engine::Run()
{
    bool running = true;
    while (running)
    {
        running = window_.PumpMessages();
        uint32_t width = 0;
        uint32_t height = 0;
        if (window_.ConsumeResize(width, height))
        {
            rhiThread_.Enqueue([width, height](D3D12RHI& rhi)
            {
                rhi.Resize(width, height);
            });
            rhiThread_.Flush();
        }
        renderThread_.Tick();
    }
}

void Engine::Shutdown()
{
    renderThread_.Shutdown();
    rhiThread_.Shutdown();
    window_.Shutdown();
}
