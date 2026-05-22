#include "renderer/Passes/LightPass.h"

void LightPass::Setup(RenderGraphBuilder& builder, RHIRenderTarget& lightingTargets, const RHIRenderTarget& gbufferTargets)
{
    RHITextureDesc lightingDesc;
    lightingDesc.name = "Lighting";
    lightingDesc.renderTarget = true;

    lightingTargets.lighting = builder.CreateTexture(lightingDesc);

    builder.Read(gbufferTargets.color);
    builder.Read(gbufferTargets.normal);
    builder.Read(gbufferTargets.depth);
    builder.Write(lightingTargets.lighting);
}

void LightPass::Execute(RHICommandList& commandList, const RHIRenderTarget& lightingTargets, const RHIRenderTarget& gbufferTargets)
{
    (void)gbufferTargets;
    commandList.SetRenderTargets(lightingTargets);
    commandList.SetPipelineState(pipelineState_);
    if (gbufferTargets.color)
    {
        commandList.BindTexture(gbufferTargets.color, 0);
    }
    if (gbufferTargets.normal)
    {
        commandList.BindTexture(gbufferTargets.normal, 1);
    }
    if (gbufferTargets.depth)
    {
        commandList.BindTexture(gbufferTargets.depth, 2);
    }
    commandList.BindConstantBuffer(lightingConstants_, 2);
    if (lightingTargets.lighting)
    {
        const float clearLighting[4] = { 0.8f, 0.8f, 0.8f, 1.0f };
        commandList.ClearRenderTarget(lightingTargets.lighting, clearLighting);
    }
    commandList.SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList.DrawFullscreenTriangle();
}

