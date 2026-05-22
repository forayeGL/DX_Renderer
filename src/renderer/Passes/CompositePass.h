#pragma once

#include "renderer/RenderGraph.h"

class CompositePass
{
public:
    void Setup(RenderGraphBuilder& builder, RHITexture* backBuffer, const RHIRenderTarget& lightingTargets);
    void Execute(RHICommandList& commandList, RHITexture* backBuffer, const RHIRenderTarget& lightingTargets);
    void SetPipeline(class RHIPipelineState* pipelineState) { pipelineState_ = pipelineState; }
    void SetConstants(RHIConstantBuffer* constants) { compositeConstants_ = constants; }

private:
    RHIPipelineState* pipelineState_ = nullptr;
    RHIConstantBuffer* compositeConstants_ = nullptr;
};
