#pragma once

#include <memory>
#include "rhi/RHIThread.h"
#include "renderer/DeferredRenderer.h"

class RenderThread
{
public:
    void Initialize(RHIThread* rhiThread);
    void Tick();
    void Shutdown();

private:
    RHIThread* rhiThread_ = nullptr;
    DeferredRenderer renderer_;
    bool initialized_ = false;
};
