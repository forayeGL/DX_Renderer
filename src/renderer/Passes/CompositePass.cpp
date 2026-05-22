#include "renderer/Passes/CompositePass.h"

void CompositePass::Setup(RenderGraphBuilder& builder, RHITexture* backBuffer, const RHIRenderTarget& lightingTargets)
{
    builder.Read(lightingTargets.lighting);
    builder.Write(backBuffer);
}

void CompositePass::Execute(RHICommandList& commandList, RHITexture* backBuffer, const RHIRenderTarget& lightingTargets)
{
    RHIRenderTarget target;
    target.lighting = backBuffer;
    commandList.SetRenderTargets(target);
    commandList.SetPipelineState(pipelineState_);
    if (lightingTargets.lighting)
    {
        commandList.BindTexture(lightingTargets.lighting, 0);
    }
    commandList.BindConstantBuffer(compositeConstants_, 3);
    commandList.SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList.DrawFullscreenTriangle();
}
