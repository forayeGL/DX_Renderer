#pragma once

#include "rhi/RHIThread.h"
#include "renderer/RenderGraph.h"
#include "renderer/Scene.h"
#include "renderer/Passes/GBufferPass.h"
#include "renderer/Passes/LightPass.h"
#include "renderer/Passes/CompositePass.h"
#include "rhi/RHIPipelineState.h"
#include "rhi/D3D12ShaderCompiler.h"
#include "renderer/RenderConstants.h"

class DeferredRenderer
{
public:
    void Initialize(RHIThread* rhiThread);
    void RenderFrame();
    void Shutdown();

private:
    RHIThread* rhiThread_ = nullptr;
    RenderGraph renderGraph_;
    Scene scene_;
    ViewInfo view_{};
    GBufferPass gbufferPass_;
    LightPass lightPass_;
    CompositePass compositePass_;
    RHIRenderTarget gbufferTargets_{};
    RHIRenderTarget lightingTargets_{};
    RHITexture* backBuffer_ = nullptr;
    PipelineStateCache pipelineCache_;
    RHIPipelineState* gbufferPipeline_ = nullptr;
    RHIPipelineState* lightPipeline_ = nullptr;
    RHIPipelineState* compositePipeline_ = nullptr;
    D3D12ShaderCompiler shaderCompiler_;
    RHIConstantBuffer* lightingConstants_ = nullptr;
    RHIConstantBuffer* compositeConstants_ = nullptr;
    RHIConstantBuffer* frameConstants_ = nullptr;
    RHIConstantBuffer* viewConstants_ = nullptr;
    FrameConstants frameData_{};
    ViewConstants viewData_{};
    LightConstants lightData_{};
    CompositeConstants compositeData_{};
    float timeSeconds_ = 0.0f;
};
