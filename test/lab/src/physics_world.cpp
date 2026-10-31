#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/terrain_contact.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "physics/context.h"
#include "physics/jolt_context.h"

namespace rgn::test_lab {
static_assert(physics_detail::PhysicsContext<physics_detail::JoltPhysicsContext>);

bool PhysicsState::finite() const noexcept {
    return position.finite() && velocity.finite() && obstaclePosition.finite();
}

PhysicsWorld::PhysicsWorld()
    : implementation_(std::make_unique<physics_detail::JoltPhysicsContext>()) {}
PhysicsWorld::~PhysicsWorld() = default;
PhysicsWorld::PhysicsWorld(PhysicsWorld&& other) noexcept
    : implementation_(std::move(other.implementation_)) {
    if (implementation_)
        implementation_->invalidateSource();
}
PhysicsWorld& PhysicsWorld::operator=(PhysicsWorld&& other) noexcept {
    if (this != &other) {
        if (other.implementation_)
            other.implementation_->invalidateSource();
        implementation_ = std::move(other.implementation_);
    }
    return *this;
}

bool PhysicsWorld::initialize(const Terrain& terrain, const Scenario& scenario, Vec3 start) {
    return physics_detail::initializePhysicsContext(implementation_, terrain, scenario, start, [] {
        return std::make_unique<physics_detail::JoltPhysicsContext>();
    });
}
bool PhysicsWorld::allowSleeping(bool allowed) {
    return implementation_->allowSleeping(allowed);
}
bool PhysicsWorld::step(Vec3 desiredVelocity, float simulationTime, float deltaTime) {
    return stepWithReceipt(desiredVelocity, simulationTime, deltaTime).succeeded();
}
PhysicsStepResult
PhysicsWorld::stepWithReceipt(Vec3 desiredVelocity, float simulationTime, float deltaTime) {
    return physics_detail::stepPhysicsContext(
        *implementation_, desiredVelocity, simulationTime, deltaTime);
}
PhysicsState PhysicsWorld::state() const noexcept {
    return implementation_->state;
}
std::optional<PhysicsActuationObservation> PhysicsWorld::actuationObservation() const {
    if (!implementation_)
        return std::nullopt;
    return implementation_->actuationObservation();
}
PhysicsTerrainContactObservation
PhysicsWorld::terrainContact(const PhysicsTerrainContactQuery& query) const {
    if (!implementation_)
        return {query.valid() ? PhysicsTerrainContactStatus::unavailable
                              : PhysicsTerrainContactStatus::invalidRequest};
    return implementation_->terrainContact(query);
}
const std::string& PhysicsWorld::error() const noexcept {
    return implementation_->error;
}
} // namespace rgn::test_lab
