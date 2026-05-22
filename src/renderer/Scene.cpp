#include "renderer/Scene.h"

void Scene::AddPrimitive(const Primitive& primitive)
{
    primitives_.push_back(primitive);
}

DrawList Scene::BuildDrawList(const ViewInfo& view) const
{
    DrawList list;
    for (const auto& primitive : primitives_)
    {
        float dx = primitive.position[0] - view.position[0];
        float dy = primitive.position[1] - view.position[1];
        float dz = primitive.position[2] - view.position[2];
        float distanceSquared = dx * dx + dy * dy + dz * dz;
        float radius = primitive.boundsRadius;
        float maxDistance = view.cullDistance + radius;
        if (distanceSquared <= maxDistance * maxDistance)
        {
            list.primitives.push_back(primitive);
        }
    }
    return list;
}
