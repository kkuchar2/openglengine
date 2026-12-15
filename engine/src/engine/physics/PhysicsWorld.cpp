// Jolt must be included first in every translation unit that uses it.
#include <Jolt/Jolt.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

#include "engine/physics/PhysicsWorld.h"

#include "engine/scene/Components.h"

#include <entt/entity/registry.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <thread>
#include <unordered_map>
#include <vector>

namespace engine {

namespace {

// --- Collision layers ----------------------------------------------------------------

namespace layers {
constexpr JPH::ObjectLayer kStatic = 0;
constexpr JPH::ObjectLayer kMoving = 1;
constexpr JPH::ObjectLayer kCount = 2;
} // namespace layers

namespace broadphase {
constexpr JPH::BroadPhaseLayer kStatic{0};
constexpr JPH::BroadPhaseLayer kMoving{1};
constexpr JPH::uint kCount = 2;
} // namespace broadphase

class BroadPhaseLayers final : public JPH::BroadPhaseLayerInterface {
public:
    [[nodiscard]] JPH::uint GetNumBroadPhaseLayers() const override { return broadphase::kCount; }

    [[nodiscard]] JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const override {
        return layer == layers::kStatic ? broadphase::kStatic : broadphase::kMoving;
    }

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    [[nodiscard]] const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer layer) const override {
        return layer == broadphase::kStatic ? "static" : "moving";
    }
#endif
};

class ObjectVsBroadPhaseFilter final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer layer, JPH::BroadPhaseLayer broadPhaseLayer) const override {
        return layer == layers::kMoving || broadPhaseLayer == broadphase::kMoving;
    }
};

class ObjectPairFilter final : public JPH::ObjectLayerPairFilter {
public:
    [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer a, JPH::ObjectLayer b) const override {
        return a == layers::kMoving || b == layers::kMoving; // static never collides with static
    }
};

// --- Global Jolt setup (once per process) ------------------------------------------------

void trace(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char buffer[1024];
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    spdlog::debug("[Jolt] {}", buffer);
}

#ifdef JPH_ENABLE_ASSERTS
bool assertFailed(const char* expression, const char* message, const char* file, JPH::uint line) {
    spdlog::critical("[Jolt] {}:{}: ({}) {}", file, line, expression, message ? message : "");
    return true; // break into the debugger
}
#endif

struct JoltRuntime {
    JoltRuntime() {
        JPH::RegisterDefaultAllocator();
        JPH::Trace = trace;
        JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = assertFailed;)
        JPH::Factory::sInstance = new JPH::Factory();
        JPH::RegisterTypes();
    }
    ~JoltRuntime() {
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
    }
    JoltRuntime(const JoltRuntime&) = delete;
    JoltRuntime& operator=(const JoltRuntime&) = delete;
};

void ensureJoltRuntime() {
    static JoltRuntime runtime;
}

// --- Conversions -------------------------------------------------------------------------

JPH::Vec3 toJolt(const glm::vec3& v) {
    return {v.x, v.y, v.z};
}

JPH::Quat toJolt(const glm::quat& q) {
    return {q.x, q.y, q.z, q.w};
}

glm::vec3 toGlm(const JPH::Vec3& v) {
    return {v.GetX(), v.GetY(), v.GetZ()};
}

glm::quat toGlm(const JPH::Quat& q) {
    return {q.GetW(), q.GetX(), q.GetY(), q.GetZ()};
}

JPH::EMotionType toJolt(BodyType type) {
    switch (type) {
        case BodyType::Static:
            return JPH::EMotionType::Static;
        case BodyType::Kinematic:
            return JPH::EMotionType::Kinematic;
        case BodyType::Dynamic:
            break;
    }
    return JPH::EMotionType::Dynamic;
}

constexpr JPH::uint kMaxBodies = 65536;
constexpr JPH::uint kMaxBodyPairs = 65536;
constexpr JPH::uint kMaxContactConstraints = 16384;
constexpr std::size_t kTempAllocatorBytes = 32 * 1024 * 1024;

} // namespace

struct PhysicsWorld::Impl {
    Impl()
        : tempAllocator((ensureJoltRuntime(), kTempAllocatorBytes)),
          jobSystem(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers,
                    static_cast<int>(std::max(1u, std::thread::hardware_concurrency()) - 1)) {
        system.Init(kMaxBodies, 0, kMaxBodyPairs, kMaxContactConstraints, broadPhaseLayers, objectVsBroadPhase,
                    objectPairs);
    }

    JPH::TempAllocatorImpl tempAllocator;
    JPH::JobSystemThreadPool jobSystem;
    BroadPhaseLayers broadPhaseLayers;
    ObjectVsBroadPhaseFilter objectVsBroadPhase;
    ObjectPairFilter objectPairs;
    JPH::PhysicsSystem system;

    std::unordered_map<entt::entity, JPH::BodyID> bodies;

    void removeBody(JPH::BodyID id) {
        JPH::BodyInterface& bodyInterface = system.GetBodyInterface();
        bodyInterface.RemoveBody(id);
        bodyInterface.DestroyBody(id);
    }
};

PhysicsWorld::PhysicsWorld() : m_impl(std::make_unique<Impl>()) {}

PhysicsWorld::~PhysicsWorld() {
    clear();
}

void PhysicsWorld::sync(entt::registry& registry) {
    JPH::BodyInterface& bodyInterface = m_impl->system.GetBodyInterface();

    // Remove bodies whose entity or RigidBody component no longer exists. Entity ids are
    // recycled, so also check that the component still refers to this exact body.
    std::erase_if(m_impl->bodies, [&](const auto& entry) {
        const auto& [entity, id] = entry;
        if (registry.valid(entity)) {
            const auto* body = registry.try_get<RigidBody>(entity);
            if (body && body->bodyId == id.GetIndexAndSequenceNumber()) {
                return false;
            }
        }
        m_impl->removeBody(id);
        return true;
    });

    // Create bodies for new RigidBody components.
    std::size_t created = 0;
    for (auto [entity, transform, body] : registry.view<const Transform, RigidBody>().each()) {
        if (body.bodyId != RigidBody::kInvalidBody) {
            continue;
        }

        JPH::ShapeRefC shape;
        if (body.shape == ColliderShape::Sphere) {
            shape = new JPH::SphereShape(std::max(body.radius, 0.001f));
        } else {
            const glm::vec3 half = glm::max(body.halfExtents, glm::vec3(0.001f));
            const float convexRadius = std::min(JPH::cDefaultConvexRadius, 0.5f * std::min({half.x, half.y, half.z}));
            shape = new JPH::BoxShape(toJolt(half), convexRadius);
        }

        const JPH::ObjectLayer layer = body.type == BodyType::Static ? layers::kStatic : layers::kMoving;
        JPH::BodyCreationSettings settings(shape, JPH::RVec3(toJolt(transform.position)),
                                           toJolt(glm::normalize(transform.rotation)), toJolt(body.type), layer);
        settings.mFriction = body.friction;
        settings.mRestitution = body.restitution;
        if (body.type == BodyType::Dynamic) {
            settings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
            settings.mMassPropertiesOverride.mMass = std::max(body.mass, 0.001f);
        }

        const JPH::BodyID id = bodyInterface.CreateAndAddBody(settings, JPH::EActivation::Activate);
        if (id.IsInvalid()) {
            spdlog::warn("Physics body limit reached ({} bodies)", kMaxBodies);
            break;
        }
        body.bodyId = id.GetIndexAndSequenceNumber();
        m_impl->bodies.emplace(entity, id);
        ++created;
    }

    if (created > 64) {
        m_impl->system.OptimizeBroadPhase();
    }
}

void PhysicsWorld::step(float dt) {
    const auto error = m_impl->system.Update(dt, 1, &m_impl->tempAllocator, &m_impl->jobSystem);
    if (error != JPH::EPhysicsUpdateError::None) {
        spdlog::warn("Physics update reported error flags {}", static_cast<unsigned>(error));
    }
}

void PhysicsWorld::writeBack(entt::registry& registry) const {
    const JPH::BodyInterface& bodyInterface = m_impl->system.GetBodyInterface();
    for (auto [entity, transform, body] : registry.view<Transform, const RigidBody>().each()) {
        if (body.type != BodyType::Dynamic || body.bodyId == RigidBody::kInvalidBody) {
            continue;
        }
        const JPH::BodyID id(body.bodyId);
        if (!bodyInterface.IsActive(id)) {
            continue; // sleeping bodies have not moved
        }
        JPH::RVec3 position;
        JPH::Quat rotation;
        bodyInterface.GetPositionAndRotation(id, position, rotation);
        transform.position = toGlm(JPH::Vec3(position));
        transform.rotation = toGlm(rotation);
    }
}

void PhysicsWorld::teleport(const RigidBody& body, const Transform& transform) {
    if (body.bodyId == RigidBody::kInvalidBody) {
        return;
    }
    m_impl->system.GetBodyInterface().SetPositionAndRotation(
        JPH::BodyID(body.bodyId), JPH::RVec3(toJolt(transform.position)), toJolt(glm::normalize(transform.rotation)),
        JPH::EActivation::Activate);
}

void PhysicsWorld::clear() {
    for (const auto& [entity, id] : m_impl->bodies) {
        m_impl->removeBody(id);
    }
    m_impl->bodies.clear();
}

void PhysicsWorld::setGravity(const glm::vec3& gravity) {
    m_impl->system.SetGravity(toJolt(gravity));
}

std::size_t PhysicsWorld::bodyCount() const {
    return m_impl->bodies.size();
}

} // namespace engine
