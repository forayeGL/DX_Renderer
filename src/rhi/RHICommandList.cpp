#include "rhi/RHICommandList.h"

void RHICommandList::Reset(ID3D12GraphicsCommandList* commandList)
{
    commandList_ = commandList;
    boundTextures_.clear();
}

void RHICommandList::SetRenderTargets(const RHIRenderTarget& targets)
{
    if (!commandList_)
    {
        return;
    }

    std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> rtvs;
    if (targets.color && targets.color->HasRenderTargetHandle())
    {
        rtvs.push_back(targets.color->GetRenderTargetHandle());
    }
    if (targets.normal && targets.normal->HasRenderTargetHandle())
    {
        rtvs.push_back(targets.normal->GetRenderTargetHandle());
    }
    if (targets.lighting && targets.lighting->HasRenderTargetHandle())
    {
        rtvs.push_back(targets.lighting->GetRenderTargetHandle());
    }

    if (targets.depth && targets.depth->HasDepthStencilHandle())
    {
        auto dsv = targets.depth->GetDepthStencilHandle();
        commandList_->OMSetRenderTargets(static_cast<UINT>(rtvs.size()), rtvs.data(), false, &dsv);
    }
    else if (!rtvs.empty())
    {
        commandList_->OMSetRenderTargets(static_cast<UINT>(rtvs.size()), rtvs.data(), false, nullptr);
    }
}

void RHICommandList::Transition(RHITexture* texture, RHIResourceState from, RHIResourceState to)
{
    if (!commandList_ || !texture || !texture->GetNativeResource())
    {
        return;
    }

    if (from == to)
    {
        return;
    }

    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = texture->GetNativeResource();
    barrier.Transition.StateBefore = from == RHIResourceState::RenderTarget ? D3D12_RESOURCE_STATE_RENDER_TARGET
        : from == RHIResourceState::DepthWrite ? D3D12_RESOURCE_STATE_DEPTH_WRITE
        : from == RHIResourceState::ShaderResource ? D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE
        : from == RHIResourceState::Present ? D3D12_RESOURCE_STATE_PRESENT
        : D3D12_RESOURCE_STATE_COMMON;
    barrier.Transition.StateAfter = to == RHIResourceState::RenderTarget ? D3D12_RESOURCE_STATE_RENDER_TARGET
        : to == RHIResourceState::DepthWrite ? D3D12_RESOURCE_STATE_DEPTH_WRITE
        : to == RHIResourceState::ShaderResource ? D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE
        : to == RHIResourceState::Present ? D3D12_RESOURCE_STATE_PRESENT
        : D3D12_RESOURCE_STATE_COMMON;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

    commandList_->ResourceBarrier(1, &barrier);
    texture->SetState(to);
}

void RHICommandList::ClearRenderTarget(RHITexture* texture, const float color[4])
{
    if (!commandList_ || !texture || !texture->HasRenderTargetHandle())
    {
        return;
    }

    commandList_->ClearRenderTargetView(texture->GetRenderTargetHandle(), color, 0, nullptr);
}

void RHICommandList::ClearDepthStencil(RHITexture* texture, float depth)
{
    if (!commandList_ || !texture || !texture->HasDepthStencilHandle())
    {
        return;
    }

    commandList_->ClearDepthStencilView(texture->GetDepthStencilHandle(), D3D12_CLEAR_FLAG_DEPTH, depth, 0, 0, nullptr);
}

void RHICommandList::SetViewport(float width, float height)
{
    if (!commandList_)
    {
        return;
    }

    D3D12_VIEWPORT viewport = {};
    viewport.Width = width;
    viewport.Height = height;
    viewport.MaxDepth = 1.0f;
    commandList_->RSSetViewports(1, &viewport);
}

void RHICommandList::SetScissor(int width, int height)
{
    if (!commandList_)
    {
        return;
    }

    D3D12_RECT rect = { 0, 0, width, height };
    commandList_->RSSetScissorRects(1, &rect);
}

void RHICommandList::SetPipelineState(RHIPipelineState* pipelineState)
{
    if (!commandList_)
    {
        return;
    }

    if (pipelineState && pipelineState->GetNative())
    {
        commandList_->SetPipelineState(pipelineState->GetNative());
    }
}

void RHICommandList::BindTexture(RHITexture* texture, uint32_t slot)
{
    if (!commandList_ || !device_ || !srvHeap_ || !texture || !texture->HasShaderResourceHandle())
    {
        return;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE dst = srvCpuStart_;
    dst.ptr += static_cast<SIZE_T>(slot) * srvDescriptorSize_;
    device_->CopyDescriptorsSimple(1, dst, texture->GetShaderResourceHandle(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    if (boundTextures_.size() <= slot)
    {
        boundTextures_.resize(slot + 1, nullptr);
    }

    boundTextures_[slot] = texture;
}

void RHICommandList::SetRootSignature(ID3D12RootSignature* rootSignature)
{
    if (!commandList_)
    {
        return;
    }

    commandList_->SetGraphicsRootSignature(rootSignature);
}

void RHICommandList::SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY topology)
{
    if (!commandList_)
    {
        return;
    }

    commandList_->IASetPrimitiveTopology(topology);
}

void RHICommandList::DrawFullscreenTriangle()
{
    if (!commandList_)
    {
        return;
    }

    if (srvGpuStart_.ptr != 0)
    {
        commandList_->SetGraphicsRootDescriptorTable(0, srvGpuStart_);
    }
    if (samplerHeap_)
    {
        auto samplerGpu = samplerHeap_->GetGPUDescriptorHandleForHeapStart();
        commandList_->SetGraphicsRootDescriptorTable(1, samplerGpu);
    }
    if (cbvGpuStart_.ptr != 0)
    {
        commandList_->SetGraphicsRootDescriptorTable(2, cbvGpuStart_);
    }

    commandList_->DrawInstanced(3, 1, 0, 0);
}

void RHICommandList::BindConstantBuffer(RHIConstantBuffer* buffer, uint32_t slot)
{
    if (!commandList_ || !device_ || !cbvHeap_ || !buffer || !buffer->HasCbvHandle())
    {
        return;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE dst = cbvCpuStart_;
    dst.ptr += static_cast<SIZE_T>(slot) * srvDescriptorSize_;
    device_->CopyDescriptorsSimple(1, dst, buffer->GetCbvHandle(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
}

void RHICommandList::SetDescriptorHeaps(ID3D12DescriptorHeap* srvHeap, ID3D12DescriptorHeap* samplerHeap, ID3D12DescriptorHeap* cbvHeap, ID3D12Device* device, UINT descriptorSize)
{
    srvHeap_ = srvHeap;
    samplerHeap_ = samplerHeap;
    cbvHeap_ = cbvHeap;
    device_ = device;
    srvDescriptorSize_ = descriptorSize;
    if (commandList_ && srvHeap_ && samplerHeap_ && cbvHeap_)
    {
        ID3D12DescriptorHeap* heaps[] = { srvHeap_, samplerHeap_, cbvHeap_ };
        commandList_->SetDescriptorHeaps(3, heaps);
        srvGpuStart_ = srvHeap_->GetGPUDescriptorHandleForHeapStart();
        srvCpuStart_ = srvHeap_->GetCPUDescriptorHandleForHeapStart();
        cbvGpuStart_ = cbvHeap_->GetGPUDescriptorHandleForHeapStart();
        cbvCpuStart_ = cbvHeap_->GetCPUDescriptorHandleForHeapStart();
    }
}

void RHICommandList::Close()
{
    commandList_ = nullptr;
}
