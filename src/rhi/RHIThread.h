#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include "rhi/D3D12RHI.h"

class RHIThread
{
public:
    void Initialize(HWND hwnd);
    void Shutdown();

    void Enqueue(const std::function<void(D3D12RHI&)>& command);
    void Flush();

    D3D12RHI& GetRHI() { return rhi_; }

private:
    void ThreadMain();

    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::queue<std::function<void(D3D12RHI&)>> commands_;
    std::atomic<bool> running_{false};
    bool flushing_ = false;

    D3D12RHI rhi_;
};
