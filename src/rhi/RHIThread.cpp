#include "rhi/RHIThread.h"

void RHIThread::Initialize(HWND hwnd)
{
    rhi_.Initialize(hwnd);
    running_ = true;
    thread_ = std::thread(&RHIThread::ThreadMain, this);
}

void RHIThread::Shutdown()
{
    if (!running_)
    {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        running_ = false;
    }
    cv_.notify_all();
    thread_.join();
    rhi_.Shutdown();
}

void RHIThread::Enqueue(const std::function<void(D3D12RHI&)>& command)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        commands_.push(command);
    }
    cv_.notify_one();
}

void RHIThread::Flush()
{
    std::unique_lock<std::mutex> lock(mutex_);
    flushing_ = true;
    cv_.wait(lock, [this]() { return commands_.empty(); });
    flushing_ = false;
}

void RHIThread::ThreadMain()
{
    while (true)
    {
        std::function<void(D3D12RHI&)> command;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this]() { return !commands_.empty() || !running_; });
            if (!running_ && commands_.empty())
            {
                break;
            }
            command = std::move(commands_.front());
            commands_.pop();
        }

        if (command)
        {
            command(rhi_);
        }

        if (flushing_)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (commands_.empty())
            {
                cv_.notify_all();
            }
        }
    }
}
