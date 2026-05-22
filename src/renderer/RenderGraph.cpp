#include "renderer/RenderGraph.h"

RenderPass::RenderPass(const std::string& name, SetupFunc setup, ExecuteFunc execute)
    : name_(name)
    , setup_(std::move(setup))
    , execute_(std::move(execute))
{
}

void RenderPass::Setup(RenderGraphBuilder& builder)
{
    if (setup_)
    {
        setup_(builder);
    }
}

void RenderPass::Execute(RHICommandList& commandList)
{
    if (execute_)
    {
        execute_(commandList);
    }
}

void RenderPass::SetResources(const std::vector<RHITexture*>& reads, const std::vector<RHITexture*>& writes)
{
    reads_ = reads;
    writes_ = writes;
}

RenderGraphBuilder::RenderGraphBuilder(D3D12RHI& rhi, std::vector<RHITexture*>& textures)
    : rhi_(rhi)
    , ownedTextures_(textures)
{
    width_ = rhi_.GetWidth();
    height_ = rhi_.GetHeight();
}

RHITexture* RenderGraphBuilder::CreateTexture(const RHITextureDesc& desc)
{
    RHITextureDesc resolved = desc;
    if (resolved.width == 0)
    {
        resolved.width = width_;
    }
    if (resolved.height == 0)
    {
        resolved.height = height_;
    }

    auto* texture = rhi_.CreateTexture(resolved);
    ownedTextures_.push_back(texture);
    return texture;
}

void RenderGraphBuilder::Read(RHITexture* texture)
{
    reads_.push_back(texture);
}

void RenderGraphBuilder::Write(RHITexture* texture)
{
    writes_.push_back(texture);
}

RenderPass& RenderGraph::AddPass(const std::string& name, RenderPass::SetupFunc setup, RenderPass::ExecuteFunc execute)
{
    passes_.emplace_back(name, std::move(setup), std::move(execute));
    return passes_.back();
}

void RenderGraph::Compile(D3D12RHI& rhi)
{
    ownedTextures_.clear();
    executionOrder_.clear();
    for (auto& pass : passes_)
    {
        RenderGraphBuilder builder(rhi, ownedTextures_);
        pass.Setup(builder);
        pass.SetResources(builder.GetReads(), builder.GetWrites());
    }

    const size_t passCount = passes_.size();
    executionOrder_.reserve(passCount);
    std::vector<size_t> indegree(passCount, 0);
    std::vector<std::vector<size_t>> edges(passCount);

    for (size_t i = 0; i < passCount; ++i)
    {
        for (size_t j = 0; j < passCount; ++j)
        {
            if (i == j)
            {
                continue;
            }

            bool depends = false;
            for (auto* write : passes_[i].GetWrites())
            {
                if (!write)
                {
                    continue;
                }

                for (auto* read : passes_[j].GetReads())
                {
                    if (read == write)
                    {
                        depends = true;
                        break;
                    }
                }

                if (depends)
                {
                    break;
                }
            }

            if (depends)
            {
                edges[i].push_back(j);
                indegree[j] += 1;
            }
        }
    }

    std::vector<size_t> queue;
    for (size_t i = 0; i < passCount; ++i)
    {
        if (indegree[i] == 0)
        {
            queue.push_back(i);
        }
    }

    while (!queue.empty())
    {
        size_t node = queue.back();
        queue.pop_back();
        executionOrder_.push_back(node);
        for (auto next : edges[node])
        {
            if (--indegree[next] == 0)
            {
                queue.push_back(next);
            }
        }
    }

    if (executionOrder_.size() != passCount)
    {
        executionOrder_.clear();
        for (size_t i = 0; i < passCount; ++i)
        {
            executionOrder_.push_back(i);
        }
    }
}

void RenderGraph::Execute(RHICommandList& commandList)
{
    for (auto index : executionOrder_)
    {
        auto& pass = passes_[index];
        for (auto* texture : pass.GetWrites())
        {
            if (!texture)
            {
                continue;
            }

            RHIResourceState targetState = texture->GetDesc().depthStencil ? RHIResourceState::DepthWrite : RHIResourceState::RenderTarget;
            commandList.Transition(texture, texture->GetState(), targetState);
            auto width = texture->GetDesc().width;
            auto height = texture->GetDesc().height;
            if (width > 0 && height > 0)
            {
                commandList.SetViewport(static_cast<float>(width), static_cast<float>(height));
                commandList.SetScissor(static_cast<int>(width), static_cast<int>(height));
            }
        }

        for (auto* texture : pass.GetReads())
        {
            if (!texture)
            {
                continue;
            }

            commandList.Transition(texture, texture->GetState(), RHIResourceState::ShaderResource);
        }

        pass.Execute(commandList);
    }
}

void RenderGraph::Reset()
{
    for (auto* texture : ownedTextures_)
    {
        delete texture;
    }
    ownedTextures_.clear();
    passes_.clear();
    executionOrder_.clear();
}
