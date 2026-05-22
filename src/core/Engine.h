#pragma once

#include "core/Window.h"
#include "renderer/RenderThread.h"
#include "rhi/RHIThread.h"

class Engine
{
public:
    bool Initialize();
    void Run();
    void Shutdown();

private:
    Window window_;
    RenderThread renderThread_;
    RHIThread rhiThread_;
};
