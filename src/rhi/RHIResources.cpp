#include "rhi/RHIResources.h"
#include <cstring>

RHITexture::RHITexture(const RHITextureDesc& desc)
    : desc_(desc)
{
}

RHIConstantBuffer::RHIConstantBuffer(const RHIConstantBufferDesc& desc)
    : desc_(desc)
{
}

void RHIConstantBuffer::SetNativeResource(Microsoft::WRL::ComPtr<ID3D12Resource> resource)
{
    resource_ = resource;
    gpuAddress_ = resource_ ? resource_->GetGPUVirtualAddress() : 0;
    if (resource_)
    {
        resource_->Map(0, nullptr, &mappedPtr_);
    }
}

void RHIConstantBuffer::Update(const void* data, size_t size)
{
    if (!mappedPtr_ || !data)
    {
        return;
    }

    memcpy(mappedPtr_, data, size);
}
