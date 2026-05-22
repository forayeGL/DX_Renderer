#include "rhi/RHIPipelineState.h"
#include "rhi/D3D12RHI.h"
#include <d3dx12.h>

RHIPipelineState::RHIPipelineState(const RHIPipelineStateDesc& desc)
    : desc_(desc)
{
    // Centralized pipeline state creation logic for later PSO building
}

RHIPipelineState* PipelineStateCache::GetOrCreate(const RHIPipelineStateDesc& desc)
{
    auto it = cache_.find(desc.name);
    if (it != cache_.end())
    {
        return &it->second;
    }

    RHIPipelineStateDesc resolvedDesc = desc;
    // Resolve shaders for the pipeline state
    if (desc.vertexShader)
    {
        resolvedDesc.vertexShader = GetOrCreateShader(desc.vertexShader->GetName());
    }
    if (desc.pixelShader)
    {
        resolvedDesc.pixelShader = GetOrCreateShader(desc.pixelShader->GetName());
    }

    auto inserted = cache_.emplace(desc.name, RHIPipelineState(resolvedDesc));
    return &inserted.first->second;
}

void PipelineStateCache::BuildGraphicsPipeline(D3D12RHI& rhi, RHIPipelineState* pipelineState)
{
    if (!pipelineState || pipelineState->GetNative())
    {
        return;
    }

    const auto& desc = pipelineState->GetDesc();
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.pRootSignature = rhi.GetRootSignature();
    psoDesc.VS = desc.vertexBytecode.GetBytecode();
    psoDesc.PS = desc.pixelBytecode.GetBytecode();
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.DepthStencilState = desc.depthEnabled ? CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT) : CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT, false);
    psoDesc.SampleMask = UINT_MAX;
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.NumRenderTargets = desc.renderTargetCount;
    for (UINT i = 0; i < desc.renderTargetCount; ++i)
    {
        psoDesc.RTVFormats[i] = desc.renderTargetFormats[i];
    }
    psoDesc.DSVFormat = desc.depthFormat;
    psoDesc.SampleDesc.Count = 1;

    pipelineState->SetNative(rhi.CreateGraphicsPipelineState(psoDesc));
}

RHIShader* PipelineStateCache::GetOrCreateShader(const std::string& name)
{
    auto it = shaders_.find(name);
    if (it != shaders_.end())
    {
        return &it->second;
    }

    auto inserted = shaders_.emplace(name, RHIShader(name));
    return &inserted.first->second;
}
