#pragma once

#include <string>
#include <unordered_map>
#include <wrl.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include "rhi/RHIShader.h"

struct RHIShaderBytecode
{
    Microsoft::WRL::ComPtr<ID3DBlob> blob;

    D3D12_SHADER_BYTECODE GetBytecode() const
    {
        D3D12_SHADER_BYTECODE bytecode = {};
        if (blob)
        {
            bytecode.pShaderBytecode = blob->GetBufferPointer();
            bytecode.BytecodeLength = blob->GetBufferSize();
        }
        return bytecode;
    }
};

struct RHIPipelineStateDesc
{
    std::string name;
    RHIShader* vertexShader = nullptr;
    RHIShader* pixelShader = nullptr;
    RHIShaderBytecode vertexBytecode;
    RHIShaderBytecode pixelBytecode;
    UINT renderTargetCount = 1;
    DXGI_FORMAT renderTargetFormats[4] = { DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_UNKNOWN };
    DXGI_FORMAT depthFormat = DXGI_FORMAT_UNKNOWN;
    bool depthEnabled = false;
};

class RHIPipelineState
{
public:
    explicit RHIPipelineState(const RHIPipelineStateDesc& desc);
    const RHIPipelineStateDesc& GetDesc() const { return desc_; }
    ID3D12PipelineState* GetNative() const { return pipelineState_.Get(); }
    void SetNative(Microsoft::WRL::ComPtr<ID3D12PipelineState> state) { pipelineState_ = state; }

private:
    RHIPipelineStateDesc desc_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
};

class PipelineStateCache
{
public:
    RHIPipelineState* GetOrCreate(const RHIPipelineStateDesc& desc);
    void BuildGraphicsPipeline(class D3D12RHI& rhi, RHIPipelineState* pipelineState);

private:
    std::unordered_map<std::string, RHIPipelineState> cache_;
    std::unordered_map<std::string, RHIShader> shaders_;
    RHIShader* GetOrCreateShader(const std::string& name);
};
