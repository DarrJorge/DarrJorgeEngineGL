#define GLM_ENABLE_EXPERIMENTAL

#include "JoltPhysicsWorld.h"
#include "Log/Log.h"

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/euler_angles.hpp>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <thread>

using namespace DarrJorge;

DEFINE_LOG_CATEGORY_STATIC(LogPhysics);

namespace
{
constexpr float c_fixedTimeStep = 1.0f / 60.0f;
constexpr int c_maxSubSteps = 4;

constexpr JPH::uint c_maxBodies = 1024;
constexpr JPH::uint c_numBodyMutexes = 0;
constexpr JPH::uint c_maxBodyPairs = 1024;
constexpr JPH::uint c_maxContactConstraints = 1024;
constexpr size_t c_tempAllocatorSize = 10 * 1024 * 1024;

namespace ObjectLayers
{
constexpr JPH::ObjectLayer c_nonMoving = 0;
constexpr JPH::ObjectLayer c_moving = 1;
}  // namespace ObjectLayers

namespace BroadPhaseLayers
{
constexpr JPH::BroadPhaseLayer c_nonMoving(0);
constexpr JPH::BroadPhaseLayer c_moving(1);
constexpr JPH::uint c_count = 2;
}  // namespace BroadPhaseLayers

class ObjectLayerPairFilterImpl final : public JPH::ObjectLayerPairFilter
{
public:
    bool ShouldCollide(JPH::ObjectLayer first, JPH::ObjectLayer second) const override
    {
        return first == ObjectLayers::c_moving || second == ObjectLayers::c_moving;
    }
};

class BroadPhaseLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface
{
public:
    JPH::uint GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::c_count; }

    JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const override
    {
        return layer == ObjectLayers::c_nonMoving ? BroadPhaseLayers::c_nonMoving : BroadPhaseLayers::c_moving;
    }

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer layer) const override
    {
        return layer == BroadPhaseLayers::c_nonMoving ? "NonMoving" : "Moving";
    }
#endif
};

class ObjectVsBroadPhaseLayerFilterImpl final : public JPH::ObjectVsBroadPhaseLayerFilter
{
public:
    bool ShouldCollide(JPH::ObjectLayer layer, JPH::BroadPhaseLayer broadPhaseLayer) const override
    {
        return layer == ObjectLayers::c_moving || broadPhaseLayer == BroadPhaseLayers::c_moving;
    }
};

void traceToLog(const char* format, ...)
{
    char buffer[1024];

    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    LOG(LogPhysics, Display, "{}", buffer);
}

// Jolt's allocator, factory and type registry are process-global; keep them alive while any world exists.
class JoltRuntime
{
public:
    JoltRuntime()
    {
        if (s_refCount++ > 0) return;

        JPH::RegisterDefaultAllocator();
        JPH::Trace = traceToLog;
        JPH::Factory::sInstance = new JPH::Factory();
        JPH::RegisterTypes();
    }

    ~JoltRuntime()
    {
        if (--s_refCount > 0) return;

        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
    }

    JoltRuntime(const JoltRuntime&) = delete;
    JoltRuntime& operator=(const JoltRuntime&) = delete;

private:
    static inline int s_refCount = 0;
};

JPH::Vec3 toJolt(const glm::vec3& v)
{
    return JPH::Vec3(v.x, v.y, v.z);
}

glm::vec3 toGlm(JPH::Vec3Arg v)
{
    return glm::vec3(v.GetX(), v.GetY(), v.GetZ());
}

// Must match TransformComponent::matrix(), which applies rotateX * rotateY * rotateZ.
JPH::Quat eulerToJoltQuat(const glm::vec3& euler)
{
    const glm::quat q = glm::angleAxis(euler.x, glm::vec3(1.0f, 0.0f, 0.0f)) * glm::angleAxis(euler.y, glm::vec3(0.0f, 1.0f, 0.0f)) *
                        glm::angleAxis(euler.z, glm::vec3(0.0f, 0.0f, 1.0f));
    return JPH::Quat(q.x, q.y, q.z, q.w);
}

glm::vec3 joltQuatToEuler(JPH::QuatArg rotation)
{
    const glm::quat q(rotation.GetW(), rotation.GetX(), rotation.GetY(), rotation.GetZ());

    glm::vec3 euler;
    glm::extractEulerAngleXYZ(glm::mat4_cast(q), euler.x, euler.y, euler.z);
    return euler;
}
}  // namespace

struct JoltPhysicsWorld::Impl
{
    Impl()
        : tempAllocator(std::make_unique<JPH::TempAllocatorImpl>(c_tempAllocatorSize)),
          jobSystem(std::make_unique<JPH::JobSystemThreadPool>(
              JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, std::max(1, static_cast<int>(std::thread::hardware_concurrency()) - 1)))
    {
        physicsSystem.Init(c_maxBodies, c_numBodyMutexes, c_maxBodyPairs, c_maxContactConstraints, broadPhaseLayers,
            objectVsBroadPhaseFilter, objectLayerPairFilter);
    }

    // Declared first so the Jolt globals outlive every member below.
    JoltRuntime runtime;

    BroadPhaseLayerInterfaceImpl broadPhaseLayers;
    ObjectVsBroadPhaseLayerFilterImpl objectVsBroadPhaseFilter;
    ObjectLayerPairFilterImpl objectLayerPairFilter;

    std::unique_ptr<JPH::TempAllocatorImpl> tempAllocator;
    std::unique_ptr<JPH::JobSystemThreadPool> jobSystem;
    JPH::PhysicsSystem physicsSystem;

    float accumulator = 0.0f;
};

JoltPhysicsWorld::JoltPhysicsWorld() : m_impl(std::make_unique<Impl>()) {}

JoltPhysicsWorld::~JoltPhysicsWorld() = default;

void JoltPhysicsWorld::step(float deltaTime)
{
    m_impl->accumulator += deltaTime;

    int subSteps = 0;
    while (m_impl->accumulator >= c_fixedTimeStep && subSteps < c_maxSubSteps)
    {
        m_impl->physicsSystem.Update(c_fixedTimeStep, 1, m_impl->tempAllocator.get(), m_impl->jobSystem.get());
        m_impl->accumulator -= c_fixedTimeStep;
        ++subSteps;
    }

    // Drop the backlog after a long frame instead of trying to catch up forever.
    if (subSteps == c_maxSubSteps)
    {
        m_impl->accumulator = 0.0f;
    }
}

PhysicsBodyId JoltPhysicsWorld::createBody(const RigidBodyDesc& desc)
{
    if (!desc.isStatic && desc.mass <= 0.0f)
    {
        LOG(LogPhysics, Error, "Dynamic body requires a positive mass, got {}", desc.mass);
        return {};
    }

    const JPH::BoxShapeSettings shapeSettings(toJolt(desc.shape.halfExtents));
    const JPH::ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();

    if (shapeResult.HasError())
    {
        LOG(LogPhysics, Error, "Failed to create box shape: {}", shapeResult.GetError().c_str());
        return {};
    }

    const JPH::EMotionType motionType = desc.isStatic ? JPH::EMotionType::Static : JPH::EMotionType::Dynamic;
    const JPH::ObjectLayer layer = desc.isStatic ? ObjectLayers::c_nonMoving : ObjectLayers::c_moving;

    JPH::BodyCreationSettings settings(shapeResult.Get(), JPH::RVec3(desc.position.x, desc.position.y, desc.position.z),
        eulerToJoltQuat(desc.rotationEuler), motionType, layer);

    if (!desc.isStatic)
    {
        settings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
        settings.mMassPropertiesOverride.mMass = desc.mass;
    }

    const JPH::EActivation activation = desc.isStatic ? JPH::EActivation::DontActivate : JPH::EActivation::Activate;
    const JPH::BodyID bodyId = m_impl->physicsSystem.GetBodyInterface().CreateAndAddBody(settings, activation);

    if (bodyId.IsInvalid())
    {
        LOG(LogPhysics, Error, "Failed to create body: limit of {} bodies reached", c_maxBodies);
        return {};
    }

    return PhysicsBodyId{bodyId.GetIndexAndSequenceNumber()};
}

void JoltPhysicsWorld::destroyBody(PhysicsBodyId id)
{
    if (!id.isValid()) return;

    JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();
    const JPH::BodyID bodyId(id.value);

    bodyInterface.RemoveBody(bodyId);
    bodyInterface.DestroyBody(bodyId);
}

void JoltPhysicsWorld::getBodyTransform(PhysicsBodyId id, glm::vec3& outPosition, glm::vec3& outRotationEuler) const
{
    if (!id.isValid()) return;

    JPH::RVec3 position;
    JPH::Quat rotation;
    m_impl->physicsSystem.GetBodyInterface().GetPositionAndRotation(JPH::BodyID(id.value), position, rotation);

    outPosition = toGlm(JPH::Vec3(position));
    outRotationEuler = joltQuatToEuler(rotation);
}
