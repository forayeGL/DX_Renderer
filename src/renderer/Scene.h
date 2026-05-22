#pragma once

#include <vector>

struct Primitive
{
    int id = 0;
    float position[3] = {};
    float boundsRadius = 1.0f;
};

struct DrawList
{
    std::vector<Primitive> primitives;
};

struct ViewInfo
{
    float viewProjection[16] = {};
    float position[3] = {};
    float cullDistance = 1000.0f;
};

class Scene
{
public:
    void AddPrimitive(const Primitive& primitive);
    DrawList BuildDrawList(const ViewInfo& view) const;

private:
    std::vector<Primitive> primitives_;
};
