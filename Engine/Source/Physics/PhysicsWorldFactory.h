#pragma once

#include <memory>

namespace DarrJorge
{
class IPhysicsWorld;

class PhysicsWorldFactory
{
public:
    static std::unique_ptr<IPhysicsWorld> Create();
};
}  // namespace DarrJorge
