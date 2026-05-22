#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include "rhi/RHIResources.h"
#include "rhi/RHICommandList.h"

class D3D12RHI;

class RenderGraphBuilder;

class RenderPass
{
public:
    using SetupFunc = std::function<void(RenderGraphBuilder&)>;
    using ExecuteFunc = std::function<void(RHICommandList&)>;

    RenderPass(const std::string& name, SetupFunc setup, ExecuteFunc execute);

    void Setup(RenderGraphBuilder& builder);
    void Execute(RHICommandList& commandList);
    void SetResources(const std::vector<RHITexture*>& reads, const std::vector<RHITexture*>& writes);
    const std::string& GetName() const { return name_; }
    const std::vector<RHITexture*>& GetReads() const { return reads_; }
    const std::vector<RHITexture*>& GetWrites() const { return writes_; }

private:
    std::string name_;
    SetupFunc setup_;
    ExecuteFunc execute_;
    std::vector<RHITexture*> reads_;
    std::vector<RHITexture*> writes_;
};

class RenderGraphBuilder
{
public:
    RenderGraphBuilder(class D3D12RHI& rhi, std::vector<RHITexture*>& textures);

    RHITexture* CreateTexture(const RHITextureDesc& desc);
    void Read(RHITexture* texture);
    void Write(RHITexture* texture);

    const std::vector<RHITexture*>& GetReads() const { return reads_; }
    const std::vector<RHITexture*>& GetWrites() const { return writes_; }

private:
    D3D12RHI& rhi_;
    std::vector<RHITexture*>& ownedTextures_;
    uint32_t width_ = 0;
    uint32_t height_ = 0;
    std::vector<RHITexture*> reads_;
    std::vector<RHITexture*> writes_;
};

class RenderGraph
{
public:
    RenderPass& AddPass(const std::string& name, RenderPass::SetupFunc setup, RenderPass::ExecuteFunc execute);
    void Compile(class D3D12RHI& rhi);
    void Execute(RHICommandList& commandList);
    void Reset();

    const std::vector<RenderPass>& GetPasses() const { return passes_; }

private:
    std::vector<RenderPass> passes_;
    std::vector<RHITexture*> ownedTextures_;
    std::vector<size_t> executionOrder_;
};
