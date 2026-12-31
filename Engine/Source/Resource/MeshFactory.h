#pragma once

#include <memory>

namespace DarrJorge
{
class Mesh;

class MeshFactory
{
public:
    static std::shared_ptr<Mesh> createCube();
    // Unit quad in the XY plane centred on the origin, facing +Z.
    static std::shared_ptr<Mesh> createQuad();
};
}  // namespace DarrJorge