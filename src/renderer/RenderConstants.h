#pragma once

struct FrameConstants
{
    float time = 0.0f;
    float exposure = 1.0f;
    float padding[2] = {};
};

struct ViewConstants
{
    float uvScale[2] = { 1.0f, 1.0f };
    float uvBias[2] = { 0.0f, 0.0f };
    float screenSize[2] = { 1280.0f, 720.0f };
    float invScreenSize[2] = { 1.0f / 1280.0f, 1.0f / 720.0f };
};

struct LightConstants
{
    float direction[3] = { 0.0f, -1.0f, -1.0f };
    float intensity = 2.0f;
};

struct CompositeConstants
{
    float exposure = 1.0f;
    float padding[3] = {};
};
