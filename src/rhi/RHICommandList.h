#pragma once

#include <vector>
#include <d3d12.h>
#include "rhi/RHIResources.h"

class RHICommandList
{
public:
    void Reset(ID3D12GraphicsCommandList* commandList);
    void SetRenderTargets(const RHIRenderTarget& targets);
    void Transition(RHITexture* texture, RHIResourceState from, RHIResourceState to);
    void ClearRenderTarget(RHITexture* texture, const float color[4]);
    void ClearDepthStencil(RHITexture* texture, float depth);
    void SetViewport(float width, float height);
    void SetScissor(int width, int height);
    void SetPipelineState(class RHIPipelineState* pipelineState);
    void BindTexture(RHITexture* texture, uint32_t slot);
    void SetRootSignature(ID3D12RootSignature* rootSignature);
    void SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY topology);
    void DrawFullscreenTriangle();
    void Close();
    void SetDescriptorHeaps(ID3D12DescriptorHeap* srvHeap, ID3D12DescriptorHeap* samplerHeap, ID3D12Device* device, UINT descriptorSize);

    ID3D12GraphicsCommandList* GetNative() const { return commandList_; }

private:
    ID3D12GraphicsCommandList* commandList_ = nullptr;
    ID3D12DescriptorHeap* srvHeap_ = nullptr;
    ID3D12DescriptorHeap* samplerHeap_ = nullptr;
    ID3D12DescriptorHeap* cbvHeap_ = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE srvGpuStart_{};
    D3D12_CPU_DESCRIPTOR_HANDLE srvCpuStart_{};
    D3D12_GPU_DESCRIPTOR_HANDLE cbvGpuStart_{};
    D3D12_CPU_DESCRIPTOR_HANDLE cbvCpuStart_{};
    ID3D12Device* device_ = nullptr;
    UINT srvDescriptorSize_ = 0;
    std::vector<RHITexture*> boundTextures_;
};
