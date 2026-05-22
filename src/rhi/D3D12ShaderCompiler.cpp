#include "rhi/D3D12ShaderCompiler.h"
#include "renderer/Shaders.h"

CompiledShader D3D12ShaderCompiler::CompileFromSource(const std::string& source, const std::string& entryPoint, const std::string& target)
{
    CompiledShader result;
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#if defined(_DEBUG)
    flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

    Microsoft::WRL::ComPtr<ID3DBlob> error;
    D3DCompile(source.data(), source.size(), nullptr, nullptr, nullptr, entryPoint.c_str(), target.c_str(), flags, 0, &result.bytecode, &error);
    return result;
}

CompiledShader D3D12ShaderCompiler::CompileFullScreenVS()
{
    return CompileFromSource(kFullscreenTriangleVS, "main", "vs_5_0");
}

CompiledShader D3D12ShaderCompiler::CompileGBufferPS()
{
    return CompileFromSource(kGBufferPS, "main", "ps_5_0");
}

CompiledShader D3D12ShaderCompiler::CompileLightingPS()
{
    return CompileFromSource(kLightingPS, "main", "ps_5_0");
}

CompiledShader D3D12ShaderCompiler::CompileCompositePS()
{
    return CompileFromSource(kCompositePS, "main", "ps_5_0");
}
