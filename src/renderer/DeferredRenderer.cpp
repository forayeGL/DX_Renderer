#include "renderer/DeferredRenderer.h"

void DeferredRenderer::Initialize(RHIThread* rhiThread)
{
    rhiThread_ = rhiThread;
    Primitive primitive;
    primitive.id = 0;
    primitive.position[0] = 0.0f;
    primitive.position[1] = 0.0f;
    primitive.position[2] = 2.0f;
    primitive.boundsRadius = 1.0f;
    scene_.AddPrimitive(primitive);

    view_.position[0] = 0.0f;
    view_.position[1] = 0.0f;
    view_.position[2] = 0.0f;
    view_.cullDistance = 500.0f;

    RHIShader gbufferVs("GBufferVS");
    RHIShader gbufferPs("GBufferPS");
    RHIPipelineStateDesc gbufferDesc;
    gbufferDesc.name = "GBufferPipeline";
    gbufferDesc.vertexShader = &gbufferVs;
    gbufferDesc.pixelShader = &gbufferPs;
    auto gbufferVsBytecode = shaderCompiler_.CompileFullScreenVS();
    auto gbufferPsBytecode = shaderCompiler_.CompileGBufferPS();
    gbufferDesc.vertexBytecode.blob = gbufferVsBytecode.bytecode;
    gbufferDesc.pixelBytecode.blob = gbufferPsBytecode.bytecode;
    gbufferDesc.renderTargetCount = 2;
    gbufferDesc.renderTargetFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    gbufferDesc.renderTargetFormats[1] = DXGI_FORMAT_R8G8B8A8_UNORM;
    gbufferDesc.depthFormat = DXGI_FORMAT_D32_FLOAT;
    gbufferDesc.depthEnabled = true;
    gbufferPipeline_ = pipelineCache_.GetOrCreate(gbufferDesc);
    gbufferPass_.SetPipeline(gbufferPipeline_);

    RHIShader lightVs("LightVS");
    RHIShader lightPs("LightPS");
    RHIPipelineStateDesc lightDesc;
    lightDesc.name = "LightPipeline";
    lightDesc.vertexShader = &lightVs;
    lightDesc.pixelShader = &lightPs;
    auto lightVsBytecode = shaderCompiler_.CompileFullScreenVS();
    auto lightPsBytecode = shaderCompiler_.CompileLightingPS();
    lightDesc.vertexBytecode.blob = lightVsBytecode.bytecode;
    lightDesc.pixelBytecode.blob = lightPsBytecode.bytecode;
    lightDesc.renderTargetCount = 1;
    lightDesc.renderTargetFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    lightDesc.depthEnabled = false;
    lightPipeline_ = pipelineCache_.GetOrCreate(lightDesc);
    lightPass_.SetPipeline(lightPipeline_);

    RHIShader compositeVs("CompositeVS");
    RHIShader compositePs("CompositePS");
    RHIPipelineStateDesc compositeDesc;
    compositeDesc.name = "CompositePipeline";
    compositeDesc.vertexShader = &compositeVs;
    compositeDesc.pixelShader = &compositePs;
    auto compositeVsBytecode = shaderCompiler_.CompileFullScreenVS();
    auto compositePsBytecode = shaderCompiler_.CompileCompositePS();
    compositeDesc.vertexBytecode.blob = compositeVsBytecode.bytecode;
    compositeDesc.pixelBytecode.blob = compositePsBytecode.bytecode;
    compositeDesc.renderTargetCount = 1;
    compositeDesc.renderTargetFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    compositeDesc.depthEnabled = false;
    compositePipeline_ = pipelineCache_.GetOrCreate(compositeDesc);
    compositePass_.SetPipeline(compositePipeline_);

    RHIConstantBufferDesc lightDescCBuffer;
    lightDescCBuffer.name = "LightConstants";
    lightDescCBuffer.size = sizeof(float) * 4;
    lightingConstants_ = rhiThread_->GetRHI().CreateConstantBuffer(lightDescCBuffer);
    lightPass_.SetConstants(lightingConstants_);

    RHIConstantBufferDesc compositeDescCBuffer;
    compositeDescCBuffer.name = "CompositeConstants";
    compositeDescCBuffer.size = sizeof(float) * 4;
    compositeConstants_ = rhiThread_->GetRHI().CreateConstantBuffer(compositeDescCBuffer);
    compositePass_.SetConstants(compositeConstants_);

    RHIConstantBufferDesc frameDesc;
    frameDesc.name = "FrameConstants";
    frameDesc.size = sizeof(FrameConstants);
    frameConstants_ = rhiThread_->GetRHI().CreateConstantBuffer(frameDesc);

    RHIConstantBufferDesc viewDesc;
    viewDesc.name = "ViewConstants";
    viewDesc.size = sizeof(ViewConstants);
    viewConstants_ = rhiThread_->GetRHI().CreateConstantBuffer(viewDesc);
}

void DeferredRenderer::RenderFrame()
{
    renderGraph_.Reset();
    renderGraph_.AddPass(
        "GBuffer",
        [this](RenderGraphBuilder& builder)
        {
            gbufferPass_.Setup(builder, gbufferTargets_);
        },
        [this](RHICommandList& commandList)
        {
            DrawList drawList = scene_.BuildDrawList(view_);
            gbufferPass_.Execute(commandList, gbufferTargets_, drawList);
        });

    renderGraph_.AddPass(
        "Lighting",
        [this](RenderGraphBuilder& builder)
        {
            lightPass_.Setup(builder, lightingTargets_, gbufferTargets_);
        },
        [this](RHICommandList& commandList)
        {
            lightPass_.Execute(commandList, lightingTargets_, gbufferTargets_);
        });

    renderGraph_.AddPass(
        "Composite",
        [this](RenderGraphBuilder& builder)
        {
            compositePass_.Setup(builder, backBuffer_, lightingTargets_);
        },
        [this](RHICommandList& commandList)
        {
            compositePass_.Execute(commandList, backBuffer_, lightingTargets_);
        });

    rhiThread_->Enqueue([this](D3D12RHI& rhi)
    {
        RHICommandList& commandList = rhi.BeginFrame();
        commandList.SetDescriptorHeaps(rhi.GetSrvHeap(), rhi.GetSamplerHeap(), rhi.GetDevice(), rhi.GetSrvDescriptorSize());
        commandList.SetRootSignature(rhi.GetRootSignature());
        pipelineCache_.BuildGraphicsPipeline(rhi, gbufferPipeline_);
        pipelineCache_.BuildGraphicsPipeline(rhi, lightPipeline_);
        pipelineCache_.BuildGraphicsPipeline(rhi, compositePipeline_);
        backBuffer_ = rhi.GetCurrentBackBuffer();
        if (backBuffer_)
        {
            commandList.Transition(backBuffer_, backBuffer_->GetState(), RHIResourceState::RenderTarget);
        }
        renderGraph_.Compile(rhi);
        renderGraph_.Execute(commandList);
        rhi.EndFrame();
    });
    if (lightingConstants_)
    {
        const float lightData[4] = { 0.0f, -1.0f, -1.0f, 2.0f };
        lightingConstants_->Update(lightData, sizeof(lightData));
    }
    if (compositeConstants_)
    {
        const float compositeData[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
        compositeConstants_->Update(compositeData, sizeof(compositeData));
    }
    rhiThread_->Flush();
}

void DeferredRenderer::Shutdown()
{
}
