#pragma once

static const char* kFullscreenTriangleVS = R"(
struct VSOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

cbuffer ViewConstants : register(b1)
{
    float2 UVScale;
    float2 UVBias;
    float2 ScreenSize;
    float2 InvScreenSize;
};

VSOutput main(uint vertexId : SV_VertexID)
{
    float2 pos = float2((vertexId << 1) & 2, vertexId & 2);
    VSOutput output;
    output.uv = pos * UVScale + UVBias;
    output.position = float4(pos * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f), 0.0f, 1.0f);
    return output;
}
)";

static const char* kGBufferPS = R"(
struct PSOutput
{
    float4 baseColor : SV_Target0;
    float4 normal : SV_Target1;
};

PSOutput main(float4 position : SV_Position, float2 uv : TEXCOORD0)
{
    PSOutput output;
    output.baseColor = float4(uv, 0.2f, 1.0f);
    output.normal = float4(0.0f, 0.0f, 1.0f, 1.0f);
    return output;
}
)";

static const char* kLightingPS = R"(
Texture2D BaseColor : register(t0);
Texture2D Normal : register(t1);
Texture2D Depth : register(t2);
SamplerState Sampler0 : register(s0);

cbuffer FrameConstants : register(b0)
{
    float Time;
    float Exposure;
    float2 FramePadding;
};

cbuffer LightConstants : register(b2)
{
    float3 LightDirection;
    float LightIntensity;
};

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target
{
    float3 baseColor = BaseColor.Sample(Sampler0, uv).rgb;
    float3 normal = Normal.Sample(Sampler0, uv).xyz * 2.0f - 1.0f;
    float ndotl = max(dot(normalize(normal), -LightDirection), 0.0f);
    float3 lighting = baseColor * (0.2f + ndotl * LightIntensity);
    return float4(lighting, 1.0f);
}
)";

static const char* kCompositePS = R"(
Texture2D Lighting : register(t0);
SamplerState Sampler0 : register(s0);

cbuffer CompositeConstants : register(b3)
{
    float Exposure;
    float3 Padding;
};

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target
{
    float3 color = Lighting.Sample(Sampler0, uv).rgb;
    return float4(color * Exposure, 1.0f);
}
)";
