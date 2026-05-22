#pragma once

#include <string>
#include <vector>
#include <wrl.h>
#include <d3d12.h>
#include <dxgi1_6.h>

enum class RHIResourceState
{
    Undefined,
    Present,
    RenderTarget,
    DepthWrite,
    ShaderResource
};

struct RHITextureDesc
{
    std::string name;
    uint32_t width = 0;
    uint32_t height = 0;
    DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;
    bool renderTarget = false;
    bool depthStencil = false;
};

struct RHIConstantBufferDesc
{
    std::string name;
    uint32_t size = 0;
};

class RHITexture
{
public:
    explicit RHITexture(const RHITextureDesc& desc);
    const RHITextureDesc& GetDesc() const { return desc_; }
    RHIResourceState GetState() const { return state_; }
    void SetState(RHIResourceState state) { state_ = state; }
    uint32_t GetSrvIndex() const { return srvIndex_; }
    void SetSrvIndex(uint32_t index) { srvIndex_ = index; }

    void SetNativeResource(Microsoft::WRL::ComPtr<ID3D12Resource> resource) { resource_ = resource; }
    ID3D12Resource* GetNativeResource() const { return resource_.Get(); }

    void SetRenderTargetHandle(D3D12_CPU_DESCRIPTOR_HANDLE handle) { rtvHandle_ = handle; hasRtv_ = true; }
    void SetDepthStencilHandle(D3D12_CPU_DESCRIPTOR_HANDLE handle) { dsvHandle_ = handle; hasDsv_ = true; }
    void SetShaderResourceHandle(D3D12_CPU_DESCRIPTOR_HANDLE handle) { srvHandle_ = handle; hasSrv_ = true; }
    bool HasRenderTargetHandle() const { return hasRtv_; }
    bool HasDepthStencilHandle() const { return hasDsv_; }
    bool HasShaderResourceHandle() const { return hasSrv_; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetRenderTargetHandle() const { return rtvHandle_; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetDepthStencilHandle() const { return dsvHandle_; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetShaderResourceHandle() const { return srvHandle_; }

private:
    RHITextureDesc desc_;
    RHIResourceState state_ = RHIResourceState::Undefined;
    Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_{};
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_{};
    D3D12_CPU_DESCRIPTOR_HANDLE srvHandle_{};
    bool hasRtv_ = false;
    bool hasDsv_ = false;
    bool hasSrv_ = false;
    uint32_t srvIndex_ = 0;
};

class RHIConstantBuffer
{
public:
    explicit RHIConstantBuffer(const RHIConstantBufferDesc& desc);
    const RHIConstantBufferDesc& GetDesc() const { return desc_; }
    ID3D12Resource* GetNativeResource() const { return resource_.Get(); }
    D3D12_GPU_VIRTUAL_ADDRESS GetGpuAddress() const { return gpuAddress_; }
    void Update(const void* data, size_t size);

    void SetNativeResource(Microsoft::WRL::ComPtr<ID3D12Resource> resource);
    void SetCbvHandle(D3D12_CPU_DESCRIPTOR_HANDLE handle) { cbvHandle_ = handle; hasCbv_ = true; }
    bool HasCbvHandle() const { return hasCbv_; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetCbvHandle() const { return cbvHandle_; }

private:
    RHIConstantBufferDesc desc_;
    Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
    void* mappedPtr_ = nullptr;
    D3D12_GPU_VIRTUAL_ADDRESS gpuAddress_ = 0;
    D3D12_CPU_DESCRIPTOR_HANDLE cbvHandle_{};
    bool hasCbv_ = false;
};

struct RHIRenderTarget
{
    RHITexture* color = nullptr;
    RHITexture* normal = nullptr;
    RHITexture* depth = nullptr;
    RHITexture* lighting = nullptr;
};
