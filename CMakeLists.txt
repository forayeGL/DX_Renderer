cmake_minimum_required(VERSION 3.20)
project(DeferredRHI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(DeferredRHI
    src/main.cpp
    src/core/Engine.cpp
    src/core/Window.cpp
    src/renderer/RenderGraph.cpp
    src/renderer/Scene.cpp
    src/rhi/RHIThread.cpp
    src/rhi/D3D12RHI.cpp
    src/rhi/RHICommandList.cpp
    src/rhi/RHIResources.cpp
    src/rhi/RHIPipelineState.cpp
    src/rhi/RHIShader.cpp
    src/rhi/D3D12ShaderCompiler.cpp
    src/renderer/RenderThread.cpp
    src/renderer/DeferredRenderer.cpp
    src/renderer/Shaders.cpp
    src/renderer/Passes/GBufferPass.cpp
    src/renderer/Passes/LightPass.cpp
    src/renderer/Passes/CompositePass.cpp
)

target_include_directories(DeferredRHI PRIVATE src)

target_link_libraries(DeferredRHI PRIVATE d3d12 dxgi dxguid d3dcompiler)
