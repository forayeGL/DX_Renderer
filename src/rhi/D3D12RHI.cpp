#include "rhi/D3D12RHI.h"

void D3D12RHI::Initialize(HWND hwnd)
{
    CreateDevice();
    CreateCommandObjects();
    CreateDescriptorHeaps();
    CreateSamplerHeap();
    CreateRootSignature();
    CreateFence();
    CreateSwapChain(hwnd);
    CreateSwapChainBuffers();
}

void D3D12RHI::Shutdown()
{
    WaitForGpu();
    if (fenceEvent_)
    {
        CloseHandle(fenceEvent_);
        fenceEvent_ = nullptr;
    }
    backBuffers_.clear();
    swapChain_.Reset();
    commandList_.Reset();
    commandAllocator_.Reset();
    commandQueue_.Reset();
    device_.Reset();
    factory_.Reset();
}

RHICommandList& D3D12RHI::BeginFrame()
{
    commandAllocator_->Reset();
    commandList_->Reset(commandAllocator_.Get(), nullptr);
    rhiCommandList_.Reset(commandList_.Get());
    return rhiCommandList_;
}

void D3D12RHI::EndFrame()
{
    auto* backBuffer = GetCurrentBackBuffer();
    if (backBuffer)
    {
        rhiCommandList_.Transition(backBuffer, backBuffer->GetState(), RHIResourceState::Present);
    }
    rhiCommandList_.Close();
    commandList_->Close();
    ID3D12CommandList* lists[] = { commandList_.Get() };
    commandQueue_->ExecuteCommandLists(1, lists);
    swapChain_->Present(1, 0);
}

RHITexture* D3D12RHI::CreateTexture(const RHITextureDesc& desc)
{
    auto* texture = new RHITexture(desc);
    D3D12_RESOURCE_DESC resourceDesc = {};
    resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resourceDesc.Width = desc.width ? desc.width : 1;
    resourceDesc.Height = desc.height ? desc.height : 1;
    resourceDesc.DepthOrArraySize = 1;
    resourceDesc.MipLevels = 1;
    resourceDesc.Format = desc.format;
    resourceDesc.SampleDesc.Count = 1;
    resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resourceDesc.Flags = desc.renderTarget ? D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET : D3D12_RESOURCE_FLAG_NONE;
    if (desc.depthStencil)
    {
        resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    }

    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_CLEAR_VALUE clearValue = {};
    clearValue.Format = desc.format;
    if (desc.depthStencil)
    {
        clearValue.DepthStencil.Depth = 1.0f;
    }

    Microsoft::WRL::ComPtr<ID3D12Resource> resource;
    device_->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &resourceDesc,
        D3D12_RESOURCE_STATE_COMMON,
        desc.renderTarget || desc.depthStencil ? &clearValue : nullptr,
        IID_PPV_ARGS(&resource));

    texture->SetNativeResource(resource);
    texture->SetState(RHIResourceState::Undefined);

    if (desc.renderTarget)
    {
        CreateRenderTargetViews(*texture);
    }
    if (desc.depthStencil)
    {
        CreateDepthStencilView(*texture);
    }
    if (!desc.depthStencil)
    {
        CreateShaderResourceView(*texture);
    }

    return texture;
}

void D3D12RHI::CreateDevice()
{
    CreateDXGIFactory1(IID_PPV_ARGS(&factory_));
    D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device_));

    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    device_->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&commandQueue_));
}

void D3D12RHI::CreateSwapChain(HWND hwnd)
{
    RECT rect = {};
    GetClientRect(hwnd, &rect);
    width_ = static_cast<uint32_t>(rect.right - rect.left);
    height_ = static_cast<uint32_t>(rect.bottom - rect.top);

    DXGI_SWAP_CHAIN_DESC1 desc = {};
    desc.BufferCount = backBufferCount_;
    desc.Width = width_;
    desc.Height = height_;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    desc.SampleDesc.Count = 1;

    Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain1;
    factory_->CreateSwapChainForHwnd(commandQueue_.Get(), hwnd, &desc, nullptr, nullptr, &swapChain1);
    swapChain1.As(&swapChain_);
}

void D3D12RHI::CreateSwapChainBuffers()
{
    backBuffers_.clear();
    rtvAllocated_ = 0;
    srvAllocated_ = 0;
    cbvAllocated_ = 0;
    for (UINT i = 0; i < backBufferCount_; ++i)
    {
        Microsoft::WRL::ComPtr<ID3D12Resource> buffer;
        swapChain_->GetBuffer(i, IID_PPV_ARGS(&buffer));

        RHITextureDesc desc;
        desc.name = "BackBuffer";
        desc.renderTarget = true;
        desc.format = DXGI_FORMAT_R8G8B8A8_UNORM;

        auto texture = std::make_unique<RHITexture>(desc);
        texture->SetNativeResource(buffer);
        texture->SetState(RHIResourceState::Present);
        CreateRenderTargetViews(*texture);
        backBuffers_.push_back(std::move(texture));
    }
}

void D3D12RHI::Resize(uint32_t width, uint32_t height)
{
    if (!swapChain_ || width == 0 || height == 0)
    {
        return;
    }

    if (width == lastResizeWidth_ && height == lastResizeHeight_)
    {
        return;
    }

    lastResizeWidth_ = width;
    lastResizeHeight_ = height;
    width_ = width;
    height_ = height;

    WaitForGpu();
    backBuffers_.clear();
    swapChain_->ResizeBuffers(backBufferCount_, width_, height_, DXGI_FORMAT_R8G8B8A8_UNORM, 0);
    CreateSwapChainBuffers();
}

void D3D12RHI::CreateFence()
{
    device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_));
    fenceValue_ = 0;
    fenceEvent_ = CreateEvent(nullptr, false, false, nullptr);
}

void D3D12RHI::WaitForGpu()
{
    if (!fence_ || !commandQueue_)
    {
        return;
    }

    const UINT64 signalValue = ++fenceValue_;
    commandQueue_->Signal(fence_.Get(), signalValue);
    if (fence_->GetCompletedValue() < signalValue)
    {
        fence_->SetEventOnCompletion(signalValue, fenceEvent_);
        WaitForSingleObject(fenceEvent_, INFINITE);
    }
}

RHITexture* D3D12RHI::GetCurrentBackBuffer()
{
    if (backBuffers_.empty())
    {
        return nullptr;
    }

    UINT index = swapChain_->GetCurrentBackBufferIndex();
    return backBuffers_[index].get();
}

void D3D12RHI::CreateCommandObjects()
{
    device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator_));
    device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocator_.Get(), nullptr, IID_PPV_ARGS(&commandList_));
    commandList_->Close();
}

void D3D12RHI::CreateDescriptorHeaps()
{
    D3D12_DESCRIPTOR_HEAP_DESC rtvDesc = {};
    rtvDesc.NumDescriptors = 64;
    rtvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    device_->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(&rtvHeap_));
    rtvDescriptorSize_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_DESCRIPTOR_HEAP_DESC dsvDesc = {};
    dsvDesc.NumDescriptors = 64;
    dsvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    device_->CreateDescriptorHeap(&dsvDesc, IID_PPV_ARGS(&dsvHeap_));
    dsvDescriptorSize_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);

    D3D12_DESCRIPTOR_HEAP_DESC srvDesc = {};
    srvDesc.NumDescriptors = 128;
    srvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    srvDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    device_->CreateDescriptorHeap(&srvDesc, IID_PPV_ARGS(&srvHeap_));
    srvDescriptorSize_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    D3D12_DESCRIPTOR_HEAP_DESC cbvDesc = {};
    cbvDesc.NumDescriptors = 128;
    cbvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    cbvDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    device_->CreateDescriptorHeap(&cbvDesc, IID_PPV_ARGS(&cbvHeap_));
    cbvDescriptorSize_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
}

void D3D12RHI::CreateSamplerHeap()
{
    D3D12_DESCRIPTOR_HEAP_DESC desc = {};
    desc.NumDescriptors = 16;
    desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    device_->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&samplerHeap_));

    D3D12_SAMPLER_DESC samplerDesc = {};
    samplerDesc.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDesc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDesc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDesc.MaxLOD = D3D12_FLOAT32_MAX;

    auto handle = samplerHeap_->GetCPUDescriptorHandleForHeapStart();
    device_->CreateSampler(&samplerDesc, handle);
}

void D3D12RHI::CreateRootSignature()
{
    D3D12_DESCRIPTOR_RANGE ranges[3] = {};
    ranges[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    ranges[0].NumDescriptors = 16;
    ranges[0].BaseShaderRegister = 0;
    ranges[0].RegisterSpace = 0;
    ranges[0].OffsetInDescriptorsFromTableStart = 0;

    ranges[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
    ranges[1].NumDescriptors = 1;
    ranges[1].BaseShaderRegister = 0;
    ranges[1].RegisterSpace = 0;
    ranges[1].OffsetInDescriptorsFromTableStart = 0;

    ranges[2].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
    ranges[2].NumDescriptors = 4;
    ranges[2].BaseShaderRegister = 0;
    ranges[2].RegisterSpace = 0;
    ranges[2].OffsetInDescriptorsFromTableStart = 0;

    D3D12_ROOT_PARAMETER parameters[3] = {};
    parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parameters[0].DescriptorTable.NumDescriptorRanges = 1;
    parameters[0].DescriptorTable.pDescriptorRanges = &ranges[0];
    parameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parameters[1].DescriptorTable.NumDescriptorRanges = 1;
    parameters[1].DescriptorTable.pDescriptorRanges = &ranges[1];
    parameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    parameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parameters[2].DescriptorTable.NumDescriptorRanges = 1;
    parameters[2].DescriptorTable.pDescriptorRanges = &ranges[2];
    parameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    D3D12_ROOT_SIGNATURE_DESC desc = {};
    desc.NumParameters = 3;
    desc.pParameters = parameters;
    desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    Microsoft::WRL::ComPtr<ID3DBlob> blob;
    Microsoft::WRL::ComPtr<ID3DBlob> error;
    D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &error);
    device_->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature_));
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12RHI::AllocateRtv()
{
    D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap_->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += static_cast<SIZE_T>(rtvAllocated_) * rtvDescriptorSize_;
    ++rtvAllocated_;
    return handle;
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12RHI::AllocateSrv()
{
    D3D12_CPU_DESCRIPTOR_HANDLE handle = srvHeap_->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += static_cast<SIZE_T>(srvAllocated_) * srvDescriptorSize_;
    ++srvAllocated_;
    return handle;
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12RHI::AllocateDsv()
{
    D3D12_CPU_DESCRIPTOR_HANDLE handle = dsvHeap_->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += static_cast<SIZE_T>(dsvAllocated_) * dsvDescriptorSize_;
    ++dsvAllocated_;
    return handle;
}

void D3D12RHI::CreateRenderTargetViews(RHITexture& texture)
{
    auto handle = AllocateRtv();
    device_->CreateRenderTargetView(texture.GetNativeResource(), nullptr, handle);
    texture.SetRenderTargetHandle(handle);
}

void D3D12RHI::CreateDepthStencilView(RHITexture& texture)
{
    D3D12_DEPTH_STENCIL_VIEW_DESC desc = {};
    desc.Format = texture.GetDesc().format;
    desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
    auto handle = AllocateDsv();
    device_->CreateDepthStencilView(texture.GetNativeResource(), &desc, handle);
    texture.SetDepthStencilHandle(handle);
}

void D3D12RHI::CreateShaderResourceView(RHITexture& texture)
{
    D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};
    desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    desc.Format = texture.GetDesc().format;
    desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    desc.Texture2D.MipLevels = 1;

    auto handle = AllocateSrv();
    device_->CreateShaderResourceView(texture.GetNativeResource(), &desc, handle);
    texture.SetShaderResourceHandle(handle);
    texture.SetSrvIndex(srvAllocated_ - 1);
}

RHIConstantBuffer* D3D12RHI::CreateConstantBuffer(const RHIConstantBufferDesc& desc)
{
    auto* buffer = new RHIConstantBuffer(desc);
    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

    D3D12_RESOURCE_DESC resDesc = {};
    resDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resDesc.Width = (desc.size + 255) & ~255u;
    resDesc.Height = 1;
    resDesc.DepthOrArraySize = 1;
    resDesc.MipLevels = 1;
    resDesc.SampleDesc.Count = 1;
    resDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    Microsoft::WRL::ComPtr<ID3D12Resource> resource;
    device_->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &resDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&resource));

    buffer->SetNativeResource(resource);

    D3D12_CONSTANT_BUFFER_VIEW_DESC cbvDesc = {};
    cbvDesc.BufferLocation = resource->GetGPUVirtualAddress();
    cbvDesc.SizeInBytes = static_cast<UINT>((desc.size + 255) & ~255u);

    D3D12_CPU_DESCRIPTOR_HANDLE handle = cbvHeap_->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += static_cast<SIZE_T>(cbvAllocated_) * cbvDescriptorSize_;
    ++cbvAllocated_;
    device_->CreateConstantBufferView(&cbvDesc, handle);

    return buffer;
}

Microsoft::WRL::ComPtr<ID3D12PipelineState> D3D12RHI::CreateGraphicsPipelineState(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc)
{
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pso;
    device_->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pso));
    return pso;
}
