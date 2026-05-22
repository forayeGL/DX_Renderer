#pragma once

#include "renderer/RenderGraph.h"
#include "rhi/RHIResources.h"

class LightPass
{
public:
    void Setup(RenderGraphBuilder& builder, RHIRenderTarget& lightingTargets, const RHIRenderTarget& gbufferTargets);
    void Execute(RHICommandList& commandList, const RHIRenderTarget& lightingTargets, const RHIRenderTarget& gbufferTargets);
    void SetPipeline(class RHIPipelineState* pipelineState) { pipelineState_ = pipelineState; }
    void SetConstants(RHIConstantBuffer* constants) { lightingConstants_ = constants; }

private:
    RHIPipelineState* pipelineState_ = nullptr;
    RHIConstantBuffer* lightingConstants_ = nullptr;
};
