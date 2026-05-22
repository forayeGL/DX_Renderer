#pragma once

#include "renderer/RenderGraph.h"
#include "renderer/Scene.h"

class GBufferPass
{
public:
    void Setup(RenderGraphBuilder& builder, RHIRenderTarget& gbufferTargets);
    void Execute(RHICommandList& commandList, const RHIRenderTarget& gbufferTargets, const DrawList& drawList);
    void SetPipeline(class RHIPipelineState* pipelineState) { pipelineState_ = pipelineState; }

private:
    RHIPipelineState* pipelineState_ = nullptr;
};
