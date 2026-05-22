#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <memory>
#include <vector>
#include "rhi/RHICommandList.h"
#include "rhi/RHIResources.h"

class D3D12RHI
{
public:
    void Initialize(HWND hwnd);
    void Shutdown();

    RHICommandList& BeginFrame();
    void EndFrame();

    RHITexture* CreateTexture(const RHITextureDesc& desc);
    RHIConstantBuffer* CreateConstantBuffer(const RHIConstantBufferDesc& desc);
    void CreateRenderTargetViews(RHITexture& texture);
    void CreateDepthStencilView(RHITexture& texture);
    void CreateShaderResourceView(RHITexture& texture);
    RHITexture* GetCurrentBackBuffer();
    uint32_t GetWidth() const { return width_; }
    uint32_t GetHeight() const { return height_; }
    void Resize(uint32_t width, uint32_t height);
    ID3D12DescriptorHeap* GetSrvHeap() const { return srvHeap_.Get(); }
    ID3D12RootSignature* GetRootSignature() const { return rootSignature_.Get(); }
    ID3D12DescriptorHeap* GetSamplerHeap() const { return samplerHeap_.Get(); }
    ID3D12DescriptorHeap* GetCbvHeap() const { return cbvHeap_.Get(); }
    ID3D12Device* GetDevice() const { return device_.Get(); }
    UINT GetSrvDescriptorSize() const { return srvDescriptorSize_; }
    Microsoft::WRL::ComPtr<ID3D12PipelineState> CreateGraphicsPipelineState(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc);

private:
    void CreateDevice();
    void CreateSwapChain(HWND hwnd);
    void CreateCommandObjects();
    void CreateDescriptorHeaps();
    D3D12_CPU_DESCRIPTOR_HANDLE AllocateSrv();
    void CreateSwapChainBuffers();
    void CreateFence();
    void WaitForGpu();
    D3D12_CPU_DESCRIPTOR_HANDLE AllocateRtv();
    D3D12_CPU_DESCRIPTOR_HANDLE AllocateDsv();

    Microsoft::WRL::ComPtr<IDXGIFactory4> factory_;
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
    Microsoft::WRL::ComPtr<IDXGISwapChain3> swapChain_;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator_;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;
    RHICommandList rhiCommandList_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> samplerHeap_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> cbvHeap_;
    UINT cbvDescriptorSize_ = 0;
    UINT cbvAllocated_ = 0;
    UINT rtvDescriptorSize_ = 0;
    UINT dsvDescriptorSize_ = 0;
    UINT srvDescriptorSize_ = 0;
    UINT rtvAllocated_ = 0;
    UINT dsvAllocated_ = 0;
    UINT srvAllocated_ = 0;
    std::vector<std::unique_ptr<RHITexture>> backBuffers_;
    UINT backBufferCount_ = 2;
    uint32_t width_ = 1280;
    uint32_t height_ = 720;
    uint32_t lastResizeWidth_ = 0;
    uint32_t lastResizeHeight_ = 0;
    Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
    UINT64 fenceValue_ = 0;
    HANDLE fenceEvent_ = nullptr;
};
