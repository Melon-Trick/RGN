#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/temporary_obstacle_publication.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <optional>
#include <sstream>
#include <thread>
#include <utility>
#include <vector>

#include "allocation_failure.h"

namespace {
using namespace beyond_the_stars;
using namespace beyond_the_stars::engine_detail;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool observationAdmission() {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    settings.maximumRetainedBytes = 65'536;
    NavigationEngine engine(settings);
    const auto initial = engine.runtimeStats().retainedPayloadBytes;
    std::size_t accepted{};
    for (std::size_t index = 1; index <= 8'192; ++index) {
        NavigationTemporaryObstacleObservation observation{index, {{0, 0, 0}, {1, 1, 1}}, 0, 0};
        const auto before = engine.runtimeStats().retainedPayloadBytes;
        try {
            if (engine.observeTemporaryObstacle(observation)
                != NavigationTemporaryObstacleState::observing)
                return false;
        } catch (const std::bad_alloc&) {
            if (!require(accepted > 32 && engine.runtimeStats().retainedPayloadBytes == before
                             && !engine.removeTemporaryObstacle(observation.id),
                         "refused observation must preserve records and exact admission"))
                return false;
            const NavigationTemporaryObstacleObservation existing{1, {{2, 2, 2}, {3, 3, 3}}, 0, 0};
            allocation_failure::arm(0);
            const auto state = engine.observeTemporaryObstacle(existing);
            const bool allocated = allocation_failure::disarm();
            if (!require(
                    !allocated && state == NavigationTemporaryObstacleState::observing
                        && engine.runtimeStats().retainedPayloadBytes == before,
                    "updating an existing observation must work without allocation at capacity"))
                return false;
            for (std::size_t id = 1; id <= accepted; ++id)
                if (!engine.removeTemporaryObstacle(id))
                    return false;
            const auto emptied = engine.runtimeStats().retainedPayloadBytes;
            if (!require(
                    emptied >= initial && emptied < before
                        && engine.observeTemporaryObstacle(observation)
                               == NavigationTemporaryObstacleState::observing,
                    "removal must release nodes and allow admission again; buckets stay charged"))
                return false;
            std::cout << "observation_budget=" << settings.maximumRetainedBytes
                      << " accepted=" << accepted << " full_bytes=" << before
                      << " empty_bytes=" << emptied << '\n';
            return true;
        }
        const auto after = engine.runtimeStats().retainedPayloadBytes;
        if (!require(after > before && after <= settings.maximumRetainedBytes,
                     "every new observation must charge node and bucket storage"))
            return false;
        ++accepted;
    }
    return require(false, "observations escaped their shared Engine budget");
}

bool observationStorageLifetime() {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    auto state = std::make_unique<NavigationEngineState>(settings);
    const auto ledger = state->retention->retainedBudget;
    const auto before = ledger->used();
    for (std::size_t id = 1; id <= 1'024; ++id)
        state->obstacles.try_emplace(id, state->registryMemory.get());
    const auto populated = ledger->used();
    state->obstacles.clear();
    const auto cleared = ledger->used();
    state.reset();
    return require(populated > cleared && cleared > before && ledger->used() == 0,
                   "cleared observation buckets stay charged until Engine destruction");
}

// Exercise real shared-budget pressure across promotion, movement and removal in
// two volumes, including aliasing regions. Scalar-new injection misses PMR storage.
bool ownerAdmissionSweep(bool alias, int operation) {
    bool sawRefusal{};
    for (std::size_t headroom = 0; headroom <= 2'048; headroom += 16) {
        NavigationEngineSettings settings;
        settings.workerCount = 1;
        settings.maximumRetainedBytes = 1'048'576;
        NavigationEngineState state(settings);
        const auto ledger = state.retention->retainedBudget;
        std::array<std::shared_ptr<Volume>, 2> volumes;
        for (std::size_t index = 0; index < volumes.size(); ++index) {
            const auto built = alias && index == 1
                                   ? BuildResult{volumes[0], BuildError::none, {}}
                                   : Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
            if (!built)
                return false;
            volumes[index] = built.volume;
            RegionBinding binding;
            binding.mutableVolume = built.volume;
            binding.authoritativeBounds = built.volume->volumeBounds();
            const auto region = state.regions.insert(std::move(binding));
            if (!region)
                return false;
            state.liveRegions.push_back(*region);
        }
        TemporaryObstacleRecord obstacle(state.registryMemory.get());
        const Aabb original{{2, 2, 2}, {3, 3, 3}};
        const Aabb destination{{4, 2, 2}, {5, 3, 3}};
        const auto baseline = ledger->used();
        if (operation != 0) {
            if (!TemporaryObstaclePublication::replace(state, obstacle, original, true))
                return false;
            obstacle.bounds = original;
            obstacle.integrated = true;
        }
        const auto retained = ledger->used();
        const auto firstOwner = obstacle.volumeOcclusions.empty()
                                    ? nullptr
                                    : obstacle.volumeOcclusions.front().second.get();
        const std::array revisions{volumes[0]->revision(), volumes[1]->revision()};
        auto pressure = ledger->tryReserve(ledger->maximum() - retained - headroom);
        if (!pressure)
            return false;
        const auto charged = ledger->used();
        bool refused{};
        try {
            static_cast<void>(TemporaryObstaclePublication::replace(
                state, obstacle, destination, operation != 2));
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        if (refused) {
            sawRefusal = true;
            if (!require(ledger->used() == charged
                             && obstacle.volumeOcclusions.size() == (operation == 0 ? 0 : 2)
                             && (operation == 0
                                 || obstacle.volumeOcclusions.front().second.get() == firstOwner),
                         "owner admission refusal must return scratch and retain exact owners"))
                return false;
            for (std::size_t index = 0; index < volumes.size(); ++index) {
                const auto oldCell = volumes[index]->worldToVoxel({2.5F, 2.5F, 2.5F});
                const auto newCell = volumes[index]->worldToVoxel({4.5F, 2.5F, 2.5F});
                if (!require(oldCell && newCell && volumes[index]->revision() == revisions[index]
                                 && volumes[index]->occupied(*oldCell) == (operation != 0)
                                 && !volumes[index]->occupied(*newCell),
                             "owner admission refusal mutated live volume occupancy"))
                    return false;
            }
        }
        pressure.reset();
        if (refused)
            static_cast<void>(TemporaryObstaclePublication::replace(
                state, obstacle, destination, operation != 2));
        using OwnerEntry = decltype(obstacle.volumeOcclusions)::value_type;
        const auto expectedBytes =
            baseline + obstacle.volumeOcclusions.capacity() * sizeof(OwnerEntry)
            + obstacle.volumeOcclusions.size() * sizeof(NavigationDynamicOcclusion);
        if (!require(ledger->used() >= expectedBytes
                         && (operation == 2 || ledger->used() > expectedBytes),
                     "owner, deferred node and voxel storage must all be admitted"))
            return false;
        for (const auto& volume : volumes) {
            const auto oldCell = volume->worldToVoxel({2.5F, 2.5F, 2.5F});
            const auto newCell = volume->worldToVoxel({4.5F, 2.5F, 2.5F});
            if (!oldCell || !newCell || volume->occupied(*oldCell)
                || volume->occupied(*newCell) != (operation != 2))
                return false;
        }
        static_cast<void>(
            TemporaryObstaclePublication::replace(state, obstacle, destination, false));
        if (!require(ledger->used() == baseline,
                     "removing owners must release all admitted storage"))
            return false;
        if (!refused) {
            std::cout << "owner_alias=" << alias << " operation=" << operation
                      << " admitted_headroom=" << headroom << '\n';
            return require(sawRefusal, "owner storage escaped shared-budget pressure");
        }
    }
    return require(false, "owner admission sweep exhausted its bound");
}

bool admittedOwnerDeferredLifetime() {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    auto state = std::make_unique<NavigationEngineState>(settings);
    const auto ledger = state->retention->retainedBudget;
    const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!built)
        return false;
    RegionBinding binding;
    binding.mutableVolume = built.volume;
    binding.authoritativeBounds = built.volume->volumeBounds();
    const auto region = state->regions.insert(std::move(binding));
    if (!region)
        return false;
    state->liveRegions.push_back(*region);
    auto& obstacle = state->obstacles.try_emplace(1, state->registryMemory.get()).first->second;
    if (!TemporaryObstaclePublication::replace(*state, obstacle, {{2, 2, 2}, {3, 3, 3}}, true))
        return false;
    const auto frozen = built.volume->immutableSnapshot();
    allocation_failure::armPersistent();
    state.reset();
    const bool deferred = allocation_failure::disarm();
    return require(deferred && ledger->used() > 0 && !built.volume->occupied({2, 2, 2})
                       && ledger->used() == 0 && frozen->occupied({2, 2, 2}),
                   "deferred voxel cleanup must survive admitted owner and Engine destruction");
}

bool voxelStorageAdmission() {
    const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!built)
        return false;
    RetainedMemoryBudget denied(0);
    bool deniedNode{};
    try {
        NavigationDynamicOcclusion refusedOwner(built.volume, &denied);
    } catch (const std::bad_alloc&) {
        deniedNode = true;
    }
    if (!require(deniedNode && denied.used() == 0,
                 "deferred node construction must refuse before retaining any storage"))
        return false;
    auto ledger = std::make_unique<RetainedMemoryBudget>(65'536);
    auto owner = std::make_unique<NavigationDynamicOcclusion>(built.volume, ledger.get());
    const auto nodeBytes = ledger->used();
    bool ok = require(nodeBytes > 0, "deferred node must be admitted before voxel insertion");
    const std::vector<Int3> small{{2, 2, 2}};
    ok &= owner->update(small);
    const auto populatedBytes = ledger->used();
    ok &= require(populatedBytes > nodeBytes, "voxel nodes and buckets must increase admission");
    const auto revision = built.volume->revision();
    std::vector<Int3> large;
    for (int x = 1; x < 7; ++x)
        for (int y = 1; y < 7; ++y)
            for (int z = 1; z < 7; ++z)
                large.push_back({x, y, z});
    auto pressure = ledger->tryReserve(ledger->maximum() - populatedBytes);
    const auto before = ledger->used();
    bool refused{};
    try {
        static_cast<void>(owner->update(large));
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    ok &=
        require(pressure && refused && ledger->used() == before && owner->voxels().size() == 1
                    && owner->voxels().contains({2, 2, 2}) && built.volume->revision() == revision,
                "voxel growth refusal must preserve exact ownership, revision and admission");
    pressure.reset();
    ok &= owner->update(large);
    const auto grownBytes = ledger->used();
    ok &= require(grownBytes > populatedBytes && owner->voxels().size() == large.size(),
                  "voxel growth retry must account for the larger set");
    ok &= owner->clear();
    const auto clearedBytes = ledger->used();
    ok &= require(clearedBytes < grownBytes && clearedBytes >= nodeBytes,
                  "clear releases voxel storage while retaining the deferred node");
    // Clearing must preserve the allocator for the next update, not swap in an unbudgeted set.
    ok &= owner->update(small);
    ok &= require(ledger->used() > clearedBytes, "update after clear lost its voxel allocator");
    auto copy = owner->voxels();
    const auto copiedBytes = ledger->used();
    owner.reset();
    ok &=
        require(ledger->used() > 0 && ledger->used() < copiedBytes,
                "a copied public voxel set must retain its own admission after owner destruction");
    ledger.reset();
    copy.insert({3, 3, 3});
    return require(ok && copy.contains({2, 2, 2}) && copy.contains({3, 3, 3}),
                   "public voxel copies must remain usable after the ledger object disappears");
}

bool publicationSweep(bool remove, bool alias) {
    for (std::size_t ordinal = 0; ordinal < 1'024; ++ordinal) {
        NavigationEngineState state(NavigationEngineSettings{});
        std::array<std::shared_ptr<Volume>, 2> volumes;
        for (std::size_t index = 0; index < volumes.size(); ++index) {
            const float offset = static_cast<float>(index) * 4;
            const auto built =
                alias && index == 1
                    ? BuildResult{volumes[0], BuildError::none, {}}
                    : Volume::empty({{offset, 0, 0}, {offset + 8, 8, 8}}, {1, 0, 1'024});
            if (!built)
                return false;
            volumes[index] = built.volume;
            RegionBinding binding;
            binding.mutableVolume = built.volume;
            binding.authoritativeBounds = built.volume->volumeBounds();
            const auto region = state.regions.insert(std::move(binding));
            if (!region)
                return false;
            state.liveRegions.push_back(*region);
        }
        TemporaryObstacleRecord obstacle(state.registryMemory.get());
        const Aabb original{{5, 2, 2}, {6, 3, 3}};
        const Aabb destination{{6, 2, 2}, {7, 3, 3}};
        if (!TemporaryObstaclePublication::replace(state, obstacle, original, true))
            return false;
        obstacle.bounds = original;
        obstacle.integrated = true;
        const std::array revisions{volumes[0]->revision(), volumes[1]->revision()};
        allocation_failure::arm(0);
        const bool changed = TemporaryObstaclePublication::replace(state, obstacle, original, true);
        const bool allocated = allocation_failure::disarm();
        if (!require(!changed && !allocated && volumes[0]->revision() == revisions[0]
                         && volumes[1]->revision() == revisions[1],
                     "unchanged obstacle must preserve revisions without allocation"))
            return false;
        const std::array frozen{volumes[0]->immutableSnapshot(), volumes[1]->immutableSnapshot()};
        bool rejected{};
        allocation_failure::arm(ordinal);
        try {
            static_cast<void>(
                TemporaryObstaclePublication::replace(state, obstacle, destination, !remove));
        } catch (const std::bad_alloc&) {
            rejected = true;
        } catch (...) {
            static_cast<void>(allocation_failure::disarm());
            throw;
        }
        const bool injected = allocation_failure::disarm();
        if (injected) {
            bool intact = rejected && obstacle.volumeOcclusions.size() == 2;
            for (std::size_t index = 0; index < volumes.size(); ++index) {
                const auto oldCell = volumes[index]->worldToVoxel({5.5F, 2.5F, 2.5F});
                const auto newCell = volumes[index]->worldToVoxel({6.5F, 2.5F, 2.5F});
                intact &= oldCell && newCell && volumes[index]->occupied(*oldCell)
                          && !volumes[index]->occupied(*newCell)
                          && volumes[index]->revision() == revisions[index];
            }
            if (!require(intact,
                         "refused obstacle publication changed a Volume or lost ownership")) {
                std::cerr << "remove=" << remove << " allocation=" << ordinal << '\n';
                return false;
            }
            static_cast<void>(
                TemporaryObstaclePublication::replace(state, obstacle, destination, !remove));
        }
        for (std::size_t index = 0; index < volumes.size(); ++index) {
            const auto oldCell = volumes[index]->worldToVoxel({5.5F, 2.5F, 2.5F});
            const auto newCell = volumes[index]->worldToVoxel({6.5F, 2.5F, 2.5F});
            if (!require(oldCell && newCell && !volumes[index]->occupied(*oldCell)
                             && volumes[index]->occupied(*newCell) == !remove
                             && volumes[index]->revision() == revisions[index] + 1
                             && frozen[index]->occupied(*oldCell)
                             && !frozen[index]->occupied(*newCell),
                         "obstacle commit/retry must publish one coherent revision per Volume"))
                return false;
        }
        if (!injected) {
            std::cout << "obstacle_remove=" << remove << " alias=" << alias
                      << " refused_allocations=" << ordinal << '\n';
            return require(ordinal > 8, "obstacle sweep missed fallible preparation");
        }
    }
    return require(false, "obstacle sweep exhausted its allocation bound");
}

bool observationFailureSweep(bool fresh) {
    for (std::size_t ordinal = 0; ordinal < 1'024; ++ordinal) {
        NavigationEngineSettings settings;
        settings.temporaryObstacles.stationarySeconds = 1;
        NavigationEngine engine(settings);
        if (!engine.buildVolume(TriangleSoup{}, {{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024}))
            return false;
        NavigationTemporaryObstacleObservation observation{1, {{2, 2, 2}, {3, 3, 3}}, 0, 0.25F};
        if (!fresh
            && engine.observeTemporaryObstacle(observation)
                   != NavigationTemporaryObstacleState::observing)
            return false;
        observation.deltaSeconds = fresh ? 1.0F : 0.75F;
        bool rejected{};
        allocation_failure::arm(ordinal);
        try {
            static_cast<void>(engine.observeTemporaryObstacle(observation));
        } catch (const std::bad_alloc&) {
            rejected = true;
        } catch (...) {
            static_cast<void>(allocation_failure::disarm());
            throw;
        }
        const bool injected = allocation_failure::disarm();
        if (injected) {
            observation.deltaSeconds = 0;
            const bool retained = fresh ? !engine.removeTemporaryObstacle(observation.id)
                                        : engine.observeTemporaryObstacle(observation)
                                              == NavigationTemporaryObstacleState::observing;
            if (!require(rejected && engine.runtimeStats().localInvalidations == 0 && retained,
                         "failed promotion changed observation metadata or invalidated routes"))
                return false;
            observation.deltaSeconds = fresh ? 1.0F : 0.75F;
            if (!require(engine.observeTemporaryObstacle(observation)
                             == NavigationTemporaryObstacleState::integrated,
                         "failed promotion cannot be retried"))
                return false;
        }
        if (!require(engine.removeTemporaryObstacle(observation.id),
                     "integrated obstacle must retain a removable record"))
            return false;
        if (!injected) {
            std::cout << "observation_fresh=" << fresh << " refused_allocations=" << ordinal
                      << '\n';
            return require(ordinal > 8, "observation sweep missed fallible promotion");
        }
    }
    return require(false, "observation sweep exhausted its allocation bound");
}

bool regionReconciliation() {
    NavigationEngineState state(NavigationEngineSettings{});
    const auto first = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    const auto second = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    const auto replacement = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!first || !second || !replacement)
        return false;
    const auto bindingFor = [](const auto& volume) {
        RegionBinding binding;
        binding.mutableVolume = volume;
        binding.authoritativeBounds = volume->volumeBounds();
        return binding;
    };
    const auto firstRegion = state.regions.insert(bindingFor(first.volume));
    if (!firstRegion)
        return false;
    state.liveRegions.push_back(*firstRegion);
    TemporaryObstacleRecord obstacle(state.registryMemory.get());
    obstacle.bounds = {{2, 2, 2}, {3, 3, 3}};
    static_cast<void>(
        TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, true));
    obstacle.integrated = true;
    const auto secondRegion = state.regions.insert(bindingFor(second.volume));
    if (!secondRegion)
        return false;
    state.liveRegions.push_back(*secondRegion);
    bool ok =
        require(TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, true)
                    && first.volume->occupied({2, 2, 2}) && second.volume->occupied({2, 2, 2}),
                "unchanged obstacle must populate a newly registered Volume");
    if (!state.regions.replace(*firstRegion, bindingFor(replacement.volume)))
        return false;
    ok &= require(TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, true)
                      && !first.volume->occupied({2, 2, 2})
                      && replacement.volume->occupied({2, 2, 2}),
                  "same-handle Volume replacement must transfer ownership");
    if (!state.regions.erase(*secondRegion))
        return false;
    ok &= require(TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, true)
                      && !second.volume->occupied({2, 2, 2})
                      && replacement.volume->occupied({2, 2, 2}),
                  "removed region must release its obstacle even if its Volume stays alive");
    static_cast<void>(
        TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, false));
    return ok && require(!replacement.volume->occupied({2, 2, 2}), "final owner did not release");
}

bool extremeShapeBounds() {
    const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!built)
        return false;
    NavigationDynamicOcclusion owner(built.volume);
    if (!owner.update({{2, 2, 2}}))
        return false;
    const auto revision = built.volume->revision();
    bool ok =
        require(!owner.updateShape(NavigationShape::orientedBox({1.0e30F, 1.0e30F, 1.0e30F}))
                    && built.volume->occupied({2, 2, 2}) && built.volume->revision() == revision,
                "non-finite derived bounds must not clear the previous shape");
    NavigationTransform farAway;
    farAway.translation = {1.0e30F, 1.0e30F, 1.0e30F};
    ok &= require(owner.updateShape(NavigationShape::sphere(1), farAway) && owner.voxels().empty()
                      && !built.volume->occupied({2, 2, 2}),
                  "finite distant shapes must clip before integer coordinate conversion");
    return ok;
}

bool failedOwnerRelease(bool moveAssignment) {
    const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!built)
        return false;
    std::optional<NavigationDynamicOcclusion> owner(std::in_place, built.volume);
    NavigationDynamicOcclusion incoming(built.volume);
    NavigationDynamicOcclusion overlapping(built.volume);
    if (!owner->update({{2, 2, 2}, {4, 2, 2}}) || !incoming.update({{3, 2, 2}})
        || !overlapping.update({{4, 2, 2}}))
        return false;
    const auto frozen = built.volume->immutableSnapshot();
    const auto revision = built.volume->revision();
    allocation_failure::armPersistent();
    if (moveAssignment)
        *owner = std::move(incoming);
    else
        owner.reset();
    const bool releaseRefused = allocation_failure::disarm();
    bool readRefused{};
    allocation_failure::arm(0);
    try {
        static_cast<void>(built.volume->occupied({2, 2, 2}));
    } catch (const std::bad_alloc&) {
        readRefused = true;
    }
    const bool retryRefused = allocation_failure::disarm();
    bool ok = require(releaseRefused && retryRefused && readRefused,
                      "failed owner release must retain retriable removal, not stale occupancy");
    ok &=
        require(!built.volume->occupied({2, 2, 2}) && built.volume->occupied({3, 2, 2})
                    && built.volume->occupied({4, 2, 2}) && built.volume->revision() == revision + 1
                    && frozen->occupied({2, 2, 2}) && frozen->revision() == revision,
                "deferred removal must preserve snapshots, overlap and incoming ownership");
    ok &= require(overlapping.clear() && !built.volume->occupied({4, 2, 2}),
                  "deferred removal must decrement the overlapping cell exactly once");
    return ok;
}

bool deferredReleaseEntryPoints() {
    const std::array<void (*)(Volume&), 10> accessors{
        [](Volume& volume) { static_cast<void>(volume.traversable({2, 2, 2})); },
        [](Volume& volume) { static_cast<void>(volume.clearance({2, 2, 2}, 2)); },
        [](Volume& volume) { static_cast<void>(volume.leafMask({0, 0, 0})); },
        [](Volume& volume) { static_cast<void>(volume.revision()); },
        [](Volume& volume) { static_cast<void>(volume.immutableSnapshot()); },
        [](Volume& volume) { static_cast<void>(volume.stats()); },
        [](Volume& volume) { static_cast<void>(volume.closestFree({2.5F, 2.5F, 2.5F})); },
        [](Volume& volume) { static_cast<void>(volume.setOccupied(Int3{1, 1, 1}, true)); },
        [](Volume& volume) {
            std::ostringstream archive;
            static_cast<void>(volume.serialize(archive));
        },
        [](Volume& volume) { volume.clearClearanceFieldCache(); }};
    for (const auto access : accessors) {
        const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
        if (!built)
            return false;
        auto owner = std::make_unique<NavigationDynamicOcclusion>(built.volume);
        if (!owner->update({{2, 2, 2}}))
            return false;
        allocation_failure::arm(0);
        owner.reset();
        if (!allocation_failure::disarm())
            return false;
        bool refused{};
        allocation_failure::arm(0);
        try {
            access(*built.volume);
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        const bool injected = allocation_failure::disarm();
        if (!require(refused && injected, "state access bypassed a pending removal"))
            return false;
        access(*built.volume);
        if (!require(!built.volume->occupied({2, 2, 2}), "state access lost the queued removal"))
            return false;
    }
    return true;
}

bool deferredReleaseBatch() {
    auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!built)
        return false;
    std::vector<std::unique_ptr<NavigationDynamicOcclusion>> owners;
    for (std::size_t index = 0; index < 64; ++index) {
        auto owner = std::make_unique<NavigationDynamicOcclusion>(built.volume);
        if (!owner->update({{2, 2, 2}}))
            return false;
        owners.push_back(std::move(owner));
    }
    const auto frozen = built.volume->immutableSnapshot();
    const auto revision = built.volume->revision();
    for (auto& owner : owners) {
        allocation_failure::armPersistent();
        owner.reset();
        if (!allocation_failure::disarm())
            return false;
    }
    // Concurrent readers race to flush, but each observes the same committed generation.
    std::array<bool, 4> released{};
    std::array<std::thread, 4> readers;
    for (std::size_t index = 0; index < readers.size(); ++index)
        readers[index] = std::thread([&, index] {
            released[index] =
                !built.volume->occupied({2, 2, 2}) && built.volume->revision() == revision + 1;
        });
    for (auto& reader : readers)
        reader.join();
    for (const bool success : released)
        if (!require(success, "concurrent readers must publish a deferred batch exactly once"))
            return false;
    return require(frozen->occupied({2, 2, 2}) && frozen->revision() == revision,
                   "deferred batch changed a previously acquired snapshot");
}

bool abandonedVolumeRelease() {
    auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!built)
        return false;
    auto owner = std::make_unique<NavigationDynamicOcclusion>(built.volume);
    if (!owner->update({{2, 2, 2}}))
        return false;
    const auto frozen = built.volume->immutableSnapshot();
    allocation_failure::armPersistent();
    owner.reset();
    const bool releaseRefused = allocation_failure::disarm();
    allocation_failure::armPersistent();
    built.volume.reset();
    const bool allocated = allocation_failure::disarm();
    return require(releaseRefused && !allocated && frozen->occupied({2, 2, 2}),
                   "dead Volume cleanup must not allocate, leak ownership or mutate a snapshot");
}

bool deferredReleaseRetrySweep(bool replacement) {
    for (std::size_t ordinal = 0; ordinal < 256; ++ordinal) {
        const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
        if (!built)
            return false;
        auto owner = std::make_unique<NavigationDynamicOcclusion>(built.volume);
        NavigationDynamicOcclusion survivor(built.volume);
        if (!owner->update({{2, 2, 2}}) || !survivor.update({{3, 2, 2}}))
            return false;
        const auto frozen = built.volume->immutableSnapshot();
        allocation_failure::arm(0);
        owner.reset();
        if (!allocation_failure::disarm())
            return false;
        bool refused{};
        allocation_failure::arm(ordinal);
        try {
            if (replacement)
                static_cast<void>(survivor.clear());
            else
                static_cast<void>(built.volume->occupied({2, 2, 2}));
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        const bool injected = allocation_failure::disarm();
        if (!require((replacement || refused == injected) && frozen->occupied({2, 2, 2})
                         && !built.volume->occupied({2, 2, 2})
                         && built.volume->occupied({3, 2, 2}) == (injected || !replacement),
                     "failed flush/publication lost queued removal or surviving ownership"))
            return false;
        if (!require(survivor.clear() && !built.volume->occupied({3, 2, 2}),
                     "flush/publication retry lost surviving ownership"))
            return false;
        if (!injected) {
            std::cout << "deferred_replacement=" << replacement
                      << " refused_allocations=" << ordinal << '\n';
            return require(ordinal > 8, "deferred sweep missed fallible generation repair");
        }
    }
    return require(false, "deferred sweep exhausted its allocation bound");
}
} // namespace

int main() {
    bool ok = observationAdmission();
    for (const bool alias : {false, true})
        for (int operation = 0; operation < 3; ++operation)
            ok &= ownerAdmissionSweep(alias, operation);
    ok &= observationStorageLifetime();
    ok &= admittedOwnerDeferredLifetime();
    ok &= voxelStorageAdmission();
    ok &= publicationSweep(false, false);
    ok &= publicationSweep(true, false);
    ok &= publicationSweep(false, true);
    ok &= publicationSweep(true, true);
    ok &= observationFailureSweep(false);
    ok &= observationFailureSweep(true);
    ok &= regionReconciliation();
    ok &= extremeShapeBounds();
    ok &= failedOwnerRelease(false);
    ok &= failedOwnerRelease(true);
    ok &= deferredReleaseEntryPoints();
    ok &= deferredReleaseBatch();
    ok &= deferredReleaseRetrySweep(false);
    ok &= deferredReleaseRetrySweep(true);
    ok &= abandonedVolumeRelease();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
