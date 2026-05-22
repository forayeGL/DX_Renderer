#include "renderer/Passes/GBufferPass.h"

void GBufferPass::Setup(RenderGraphBuilder& builder, RHIRenderTarget& gbufferTargets)
{
    RHITextureDesc baseColorDesc;
    baseColorDesc.name = "GBufferBaseColor";
    baseColorDesc.renderTarget = true;

    RHITextureDesc normalDesc = baseColorDesc;
    normalDesc.name = "GBufferNormal";

    RHITextureDesc depthDesc = baseColorDesc;
    depthDesc.name = "GBufferDepth";
    depthDesc.depthStencil = true;
    depthDesc.format = DXGI_FORMAT_D32_FLOAT;

    gbufferTargets.color = builder.CreateTexture(baseColorDesc);
    gbufferTargets.normal = builder.CreateTexture(normalDesc);
    gbufferTargets.depth = builder.CreateTexture(depthDesc);

    builder.Write(gbufferTargets.color);
    builder.Write(gbufferTargets.normal);
    builder.Write(gbufferTargets.depth);
}

void GBufferPass::Execute(RHICommandList& commandList, const RHIRenderTarget& gbufferTargets, const DrawList& drawList)
{
    (void)drawList;
    commandList.SetRenderTargets(gbufferTargets);
    commandList.SetPipelineState(pipelineState_);
    if (gbufferTargets.color)
    {
        commandList.BindTexture(gbufferTargets.color, 0);
    }
    if (gbufferTargets.normal)
    {
        commandList.BindTexture(gbufferTargets.normal, 1);
    }
    if (gbufferTargets.color)
    {
        const float clearColor[4] = { 0.1f, 0.1f, 0.3f, 1.0f };
        commandList.ClearRenderTarget(gbufferTargets.color, clearColor);
    }
    if (gbufferTargets.normal)
    {
        const float clearNormal[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
        commandList.ClearRenderTarget(gbufferTargets.normal, clearNormal);
    }
    if (gbufferTargets.depth)
    {
        commandList.ClearDepthStencil(gbufferTargets.depth, 1.0f);
    }
    commandList.SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList.DrawFullscreenTriangle();
}
