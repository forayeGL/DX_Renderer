#include "renderer/RenderThread.h"

void RenderThread::Initialize(RHIThread* rhiThread)
{
    rhiThread_ = rhiThread;
    renderer_.Initialize(rhiThread_);
    initialized_ = true;
}

void RenderThread::Tick()
{
    if (!initialized_)
    {
        return;
    }

    renderer_.RenderFrame();
}

void RenderThread::Shutdown()
{
    if (!initialized_)
    {
        return;
    }

    renderer_.Shutdown();
    initialized_ = false;
}
