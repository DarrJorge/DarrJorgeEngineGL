#include "PhysicsWorldFactory.h"
#include "Physics/Jolt/JoltPhysicsWorld.h"

using namespace DarrJorge;

std::unique_ptr<IPhysicsWorld> PhysicsWorldFactory::Create()
{
    return std::make_unique<JoltPhysicsWorld>();
}
