#pragma once

#include <rgn/test_lab/physics_world.h>

#include <cstddef>
#include <stdexcept>

// Jolt requires its prelude before its narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/EPhysicsUpdateError.h>

namespace rgn::test_lab::support {

using UpdateError = JPH::EPhysicsUpdateError;
class UpdateWitnessError final : public std::runtime_error {
public:
    UpdateWitnessError() : std::runtime_error("test fault after real physical update") {}
};

struct UpdateWitness {
    PhysicsState actual;
    UpdateError injected{UpdateError::None};
    UpdateError backend{UpdateError::None};
    std::size_t calls{};
    // Zero delivers the requested mask on every call. Otherwise only this
    // completed call delivers it. Selection belongs solely to test fixtures.
    std::size_t faultAtCall{};
    std::size_t deliveredFailures{};
    bool terrainContact{};
    bool throwAfterUpdate{};
};

// Single-world synchronous fixture owner. Reset only between serialized world
// operations; reads occur after the real Update has joined its jobs. No runtime
// host hook or alternate Jolt implementation is exposed by the shipped Lab.
[[nodiscard]] UpdateWitness& updateWitness() noexcept;
[[nodiscard]] UpdateError combinedFlags(UpdateError first, UpdateError second) noexcept;

} // namespace rgn::test_lab::support
