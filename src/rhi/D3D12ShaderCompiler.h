#pragma once

#include <string>
#include <wrl.h>
#include <d3d12.h>
#include <d3dcompiler.h>

struct CompiledShader
{
    Microsoft::WRL::ComPtr<ID3DBlob> bytecode;
};

class D3D12ShaderCompiler
{
public:
    CompiledShader CompileFromSource(const std::string& source, const std::string& entryPoint, const std::string& target);
    CompiledShader CompileFullScreenVS();
    CompiledShader CompileGBufferPS();
    CompiledShader CompileLightingPS();
    CompiledShader CompileCompositePS();
};
