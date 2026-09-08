#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/registry/slot_registry.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/reserve_capacity.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/foundation/slot_generation.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <utility>
#include <vector>

#include "allocation_failure.h"

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/world/geometry/triangle_soup.h>
#endif

namespace {
using namespace beyond_the_stars;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class Box final : public INavigationProvider {
public:
    explicit Box(float offset, const NavigationEngine* engine = nullptr)
        : bounds_{{offset, -2, -2}, {offset + 4, 2, 2}}, engine_(engine) {}
    NavDomain domain() const noexcept override {
        if (engine_)
            observedRegions = engine_->regionCount();
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return bounds_;
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        if (!bounds_.contains(start) || !bounds_.contains(goal))
            return {PathStatus::noPath, {}, {}};
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }

    mutable std::size_t observedRegions{};

private:
    Aabb bounds_;
    const NavigationEngine* engine_;
};

bool slotRollback() {
    registry_detail::SlotRegistry<int, NavigationRegionHandle> registry;
    const auto original = registry.insert(7);
    const auto reusable = registry.insert(8);
    if (!original || !reusable || !registry.erase(*reusable))
        return false;
    std::array<NavigationRegionHandle, 2> provisional;
    {
        auto batch = registry.beginInsertion(2);
        const auto first = batch.insert(9), second = batch.insert(10);
        if (!first || !second)
            return false;
        provisional = {*first, *second};
        if (!require(registry.size() == 1 && !registry.contains(*first)
                         && !registry.contains(*second),
                     "readers must see the old registry throughout preparation"))
            return false;
        allocation_failure::arm(0);
    }
    const bool allocated = allocation_failure::disarm();
    const auto replacement = registry.insert(11);
    return require(
        !allocated && registry.resolve(*original) == 7 && replacement && registry.size() == 2
            && !registry.contains(provisional[0]) && !registry.contains(provisional[1]),
        "rollback must allocate nothing, preserve old slots and retire provisional handles");
}

bool slotCleanupWithoutAllocation(bool batched) {
    registry_detail::SlotRegistry<int, NavigationRegionHandle> registry;
    std::array<NavigationRegionHandle, 64> handles;
    if (batched) {
        auto batch = registry.beginInsertion(handles.size());
        for (auto& handle : handles) {
            const auto inserted = batch.insert(7);
            if (!inserted)
                return false;
            handle = *inserted;
        }
        batch.commit();
    } else {
        for (auto& handle : handles) {
            const auto inserted = registry.insert(7);
            if (!inserted)
                return false;
            handle = *inserted;
        }
    }
    bool cleaned = true;
    allocation_failure::arm(0);
    try {
        // Both paths must work when the allocator is exhausted, including clear with holes.
        for (std::size_t index = 0; index < handles.size(); index += 2)
            cleaned &= registry.erase(handles[index]);
        registry.clear();
        registry.clear();
    } catch (const std::bad_alloc&) {
        cleaned = false;
    }
    const bool allocated = allocation_failure::disarm();
    bool stale = true;
    for (const auto handle : handles)
        stale &= !registry.contains(handle);
    if (!require(cleaned && !allocated && stale && registry.size() == 0,
                 "erase/clear must retire every handle without allocating under pressure"))
        return false;
    for (std::size_t index = 0; index < handles.size(); ++index) {
        const auto replacement = registry.insert(11);
        if (!replacement)
            return false;
    }
    for (const auto handle : handles)
        stale &= !registry.contains(handle);
    return require(stale && registry.size() == handles.size(),
                   "reusing cleared slots must not revive old handles");
}

bool sharedAllocationFailure() {
    RetainedMemoryBudget budget(1024);
    foundation_detail::SharedBudgetAllocator<int> allocator(&budget);
    bool failed = false;
    allocation_failure::arm(0);
    try {
        static_cast<void>(std::allocate_shared<int>(allocator, 42));
    } catch (const std::bad_alloc&) {
        failed = true;
    }
    const bool injected = allocation_failure::disarm();
    return require(failed && injected && budget.used() == 0,
                   "upstream shared allocation failure must release the acquired ledger bytes");
}

bool generationRetirement() {
    constexpr auto maximum = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t ordinary = 1;
    bool ok = require(foundation_detail::retireSlotGeneration(ordinary) && ordinary == 2,
                      "ordinary retirement must advance without reviving an issued generation");
    std::uint32_t last = maximum - 1;
    ok &= require(foundation_detail::retireSlotGeneration(last) && last == maximum,
                  "the last representable generation must remain available exactly once");
    const NavigationRegionHandle issued{7, last};
    ok &= require(!foundation_detail::retireSlotGeneration(last) && last == 0
                      && !NavigationRegionHandle{issued.index(), last}.valid(),
                  "saturation must retire a slot instead of wrapping to generation one");
    for (unsigned attempt = 0; attempt < 8; ++attempt)
        ok &= require(!foundation_detail::retireSlotGeneration(last) && last == 0,
                      "retirement of an exhausted slot must be idempotent");
    return ok;
}

bool serviceAgentAdmission() {
    auto budget = std::make_shared<RetainedMemoryBudget>(65'536);
    bool ok = true;
    {
        NavigationService service({}, budget);
        const auto baseline = budget->used();
        const auto original = service.registerAgent({});
        if (!original)
            return false;
        const auto occupied = budget->used();
        ok &= require(occupied > baseline,
                      "Service agent storage must be admitted before publication");
        auto pressure = budget->tryReserve(budget->maximum() - budget->used());
        bool refused = false;
        try {
            static_cast<void>(service.registerAgent({}));
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
        }
        ok &= require(pressure && refused && service.agentCount() == 1,
                      "saturated Service must refuse a new agent without partial publication");
        ok &= service.unregisterAgent(*original);
        pressure.reset();
        const auto vacant = budget->used();
        ok &=
            require(vacant < occupied && vacant > baseline,
                    "agent destruction must release its object but retain reusable table capacity");
        pressure = budget->tryReserve(budget->maximum() - budget->used());
        refused = false;
        try {
            static_cast<void>(service.registerAgent({}));
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
        }
        ok &= require(pressure && refused && service.agentCount() == 0,
                      "reusing a Service slot must still admit its new agent object");
        pressure.reset();
        const auto replacement = service.registerAgent({});
        ok &= require(replacement && *replacement != *original && service.agentCount() == 1
                          && !service.unregisterAgent(*original),
                      "Service must recover from admission refusal without reviving stale handles");
    }
    return require(ok && budget->used() == 0,
                   "Service destruction must release agent storage charges");
}

bool engineRegistryAdmission() {
    NavigationEngineSettings settings;
    settings.maximumRetainedBytes = 4096;
    NavigationEngine engine(settings);
    std::array<NavigationEngineAgentHandle, 128> handles;
    std::size_t count{};
    bool refused = false;
    for (; count < handles.size(); ++count) {
        try {
            const auto handle = engine.createAgent();
            if (!handle)
                return require(false, "valid agent must publish or report admission refusal");
            handles[count] = *handle;
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
            break;
        }
    }
    bool ok =
        require(refused && count > 0 && engine.agentCount() == count
                    && engine.runtimeStats().retainedPayloadBytes > 0
                    && engine.runtimeStats().retainedPayloadBytes <= settings.maximumRetainedBytes,
                "Engine agent tables must compete for the configured shared budget");
    for (std::size_t index = 0; index < count; ++index)
        ok &= engine.destroyAgent(handles[index]);
    ok &= require(engine.agentCount() == 0, "admission refusal must not strand existing agents");
    settings.maximumRetainedBytes = 0;
    std::unique_ptr<NavigationEngine> disabled;
    refused = false;
    try {
        // Some standard libraries allocate empty graph containers during Engine construction.
        disabled = std::make_unique<NavigationEngine>(settings);
        static_cast<void>(disabled->createAgent());
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        refused = true;
    }
    return require(ok && refused
                       && (!disabled
                           || (disabled->agentCount() == 0
                               && disabled->runtimeStats().retainedPayloadBytes == 0)),
                   "a zero-byte ledger must reject agent tables without publishing an agent");
}

bool registryAdmission() {
    RetainedMemoryBudget budget(4096);
    foundation_detail::BudgetMemoryResource resource(budget);
    bool ok = true;
    {
        registry_detail::SlotRegistry<int, NavigationRegionHandle> registry(&resource);
        const auto original = registry.insert(7);
        const auto spare = registry.insert(8);
        if (!original || !spare || !registry.erase(*spare))
            return false;
        const auto persistent = budget.used();
        ok &= require(persistent > 0, "registry slot and retirement capacity must be admitted");
        for (const bool commit : {false, true}) {
            NavigationRegionHandle provisional;
            std::optional<RetainedMemoryBudget::Reservation> pressure;
            {
                auto batch = registry.beginInsertion(1);
                const auto staged = batch.insert(9);
                if (!staged)
                    return false;
                provisional = *staged;
                ok &= require(budget.used() > persistent && registry.size() == 1,
                              "staging must be admitted without publishing its values");
                pressure = budget.tryReserve(budget.maximum() - budget.used());
                if (!pressure)
                    return false;
                if (commit)
                    batch.commit();
            }
            pressure.reset();
            ok &= require(budget.used() == persistent && registry.resolve(*original) == 7
                              && registry.contains(provisional) == commit,
                          "batch teardown must release all staging charges under pressure");
            if (commit)
                ok &= registry.erase(provisional);
        }
        auto pressure = budget.tryReserve(budget.maximum() - budget.used());
        bool refused = false;
        try {
            auto batch = registry.beginInsertion(4);
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
        }
        ok &=
            require(pressure && refused && registry.size() == 1 && registry.resolve(*original) == 7,
                    "refused registry growth must preserve the old values");
        registry.clear();
        pressure.reset();
        ok &= require(registry.size() == 0 && budget.used() == persistent,
                      "clear must reuse its admitted capacity even under a saturated ledger");
    }
    return require(ok && budget.used() == 0, "registry destruction must release every charge");
}

bool reservationGrowth() {
    std::vector<int> values;
    std::size_t growths{};
    for (int index = 0; index < 1024; ++index) {
        const auto before = values.capacity();
        foundation_detail::reserveGeometrically(values, values.size() + 1);
        if (values.capacity() != before)
            ++growths;
        values.push_back(index);
    }
    bool refused = false;
    allocation_failure::arm(0);
    try {
        foundation_detail::reserveGeometrically(values, values.capacity() + 1);
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    const bool injected = allocation_failure::disarm();
    allocation_failure::arm(0);
    foundation_detail::reserveGeometrically(values, values.size());
    const bool unnecessary = allocation_failure::disarm();
    bool intact = values.size() == 1024;
    for (std::size_t index = 0; index < values.size(); ++index)
        intact &= values[index] == static_cast<int>(index);
    values.reserve(values.capacity() + 1);
    const auto copy = foundation_detail::copyWithBoundedHeadroom(values);
    const bool copied = copy == values && copy.capacity() >= values.size();
    values.resize(1);
    const auto sparseCopy = foundation_detail::copyWithBoundedHeadroom(values);
    return require(growths <= 11 && refused && injected && !unnecessary && intact && copied
                       && sparseCopy == values && sparseCopy.capacity() <= 2,
                   "publication capacity must grow logarithmically and survive refusal");
}

bool agentPublicationFailures(bool reuseSlot) {
    std::size_t failures{};
    for (std::size_t ordinal = 0; ordinal < 128; ++ordinal) {
        NavigationEngine engine;
        const auto region = engine.registerProvider(std::make_shared<Box>(0.0F));
        const auto original = engine.createAgent();
        if (!region || !original || !engine.navigate(*original, {1, 0, 0}, {3, 0, 0}))
            return false;
        if (reuseSlot) {
            const auto temporary = engine.createAgent();
            if (!temporary || !engine.destroyAgent(*temporary))
                return false;
        }
        std::optional<NavigationEngineAgentHandle> created;
        allocation_failure::arm(ordinal);
        try {
            created = engine.createAgent();
        } catch (const std::bad_alloc&) {
            created.reset();
        }
        const bool injected = allocation_failure::disarm();
        if (!require(engine.agentCount() == (created ? 2U : 1U)
                         && engine.navigate(*original, {1, 0, 0}, {3, 0, 0}),
                     "failed agent publication must not leave an unreachable agent")) {
            std::cerr << "agent ordinal=" << ordinal << " reused=" << reuseSlot << '\n';
            return false;
        }
        if (created && !engine.destroyAgent(*created))
            return false;
        const auto retried = engine.createAgent();
        if (!require(retried && engine.agentCount() == 2 && engine.destroyAgent(*retried)
                         && engine.destroyAgent(*original) && engine.agentCount() == 0,
                     "agent publication must remain reusable after allocation failure"))
            return false;
        if (!injected) {
            std::cout << "agents reused=" << reuseSlot << " injected=" << failures << '\n';
            return require(failures > 0, "agent sweep must actually fail allocations");
        }
        ++failures;
    }
    return require(false, "agent sweep did not reach a successful boundary");
}

bool publicationFailures(bool reuseSlot, bool lod) {
    std::size_t failures{}, rollbacks{}, recovered{};
    for (std::size_t ordinal = 0; ordinal < 1024; ++ordinal) {
        NavigationEngine engine;
        const auto original = engine.registerProvider(std::make_shared<Box>(0.0F));
        const auto agent = engine.createAgent();
        if (!original || !agent || !engine.navigate(*agent, {1, 0, 0}, {3, 0, 0}))
            return false;
        if (reuseSlot) {
            const auto temporary = engine.registerProvider(std::make_shared<Box>(8.0F));
            if (!temporary || !engine.removeRegion(temporary.region))
                return false;
        }
        const auto candidate = std::make_shared<Box>(8.0F);
#if defined(BEYONDTHESTARS_HAS_GROUND)
        const TriangleSoup floor(
            {{{8, 0, 0}, {12, 4, 0}, {8, 4, 0}}, {{8, 0, 0}, {12, 0, 0}, {12, 4, 0}}});
        std::array<NavigationGroundLodLevel, 2> levels;
        for (auto& level : levels) {
            level.streaming.tileSize = 32;
            level.streaming.coarseCellScale = 1;
            level.streaming.asynchronousRefinement = false;
        }
#endif
        bool succeeded{};
        allocation_failure::arm(ordinal);
        try {
#if defined(BEYONDTHESTARS_HAS_GROUND)
            if (lod)
                succeeded = static_cast<bool>(
                    engine.buildGroundLod(floor, {{8, 0, -1}, {12, 4, 3}}, levels));
            else
#endif
                succeeded = static_cast<bool>(engine.registerProvider(candidate));
        } catch (const std::bad_alloc&) {
            succeeded = false;
        }
        const bool injected = allocation_failure::disarm();
        if (!injected) {
            std::cout << "lod=" << lod << " reused=" << reuseSlot << " injected=" << failures
                      << " rollbacks=" << rollbacks << " recovered=" << recovered << '\n';
            return require(succeeded && failures > 0 && rollbacks > 0
                               && engine.regionCount() == (lod ? 3U : 2U),
                           "fault sweep must actually inject and eventually publish every region");
        }
        ++failures;
        if (succeeded) {
            // Ground may recover an optional allocation internally. A complete successful batch
            // remains valid, but a partial registration or a damaged old route never does.
            ++recovered;
            if (!require(engine.regionCount() == (lod ? 3U : 2U)
                             && engine.navigate(*agent, {1, 0, 0}, {3, 0, 0}),
                         "recovered allocation must still publish a complete navigable batch"))
                return false;
            continue;
        }
        ++rollbacks;
        if (!require(!succeeded && engine.regionCount() == 1
                         && engine.navigate(*agent, {1, 0, 0}, {3, 0, 0})
                         && engine.removeRegion(original.region),
                     "failed publication must leave only the original navigable region")) {
            std::cerr << "ordinal=" << ordinal << " lod=" << lod << " reused=" << reuseSlot << '\n';
            return false;
        }
        const auto retried = engine.registerProvider(candidate);
        if (!require(retried && engine.regionCount() == 1,
                     "a rolled-back registry must remain usable"))
            return false;
    }
    return require(false, "fault sweep did not reach a successful boundary");
}

#if defined(BEYONDTHESTARS_HAS_GROUND)
bool saturatedLodRollback() {
    const TriangleSoup floor(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    std::array<NavigationGroundLodLevel, 2> levels;
    for (auto& level : levels) {
        level.ground.cellSize = 0.2F;
        level.streaming.tileSize = 32;
        level.streaming.coarseCellScale = 1;
        level.streaming.asynchronousRefinement = false;
        level.streaming.maximumInputTriangles = 2;
    }
    const Aabb bounds{{0, 0, -1}, {32, 32, 3}};
    NavigationEngine calibration;
    if (!calibration.buildGroundStream(floor, bounds, levels[0].ground, levels[0].streaming))
        return false;
    const auto baseline = calibration.runtimeStats().retainedPayloadBytes;
    for (std::size_t extra = 0; extra <= 1024; extra += 32) {
        NavigationEngineSettings settings;
        settings.maximumRetainedBytes = baseline + extra;
        NavigationEngine engine(settings);
        const auto before = engine.runtimeStats().retainedPayloadBytes;
        try {
            if (!require(!engine.buildGroundLod(floor, bounds, levels) && engine.regionCount() == 0
                             && engine.runtimeStats().retainedPayloadBytes == before,
                         "saturated LOD preparation must publish nothing and release all bakes"))
                return false;
        } catch (const std::bad_alloc&) {
            return require(false, "LOD admission refusal must not throw from rollback");
        }
    }
    return true;
}
#endif
} // namespace

int main() try {
    bool ok = slotRollback();
    ok &= engineRegistryAdmission();
    ok &= registryAdmission();
    ok &= reservationGrowth();
    ok &= serviceAgentAdmission();
    ok &= generationRetirement();
    ok &= sharedAllocationFailure();
    ok &= slotCleanupWithoutAllocation(false);
    ok &= slotCleanupWithoutAllocation(true);
    {
        NavigationEngine engine;
        const auto original = engine.registerProvider(std::make_shared<Box>(0.0F));
        const auto observer = std::make_shared<Box>(4.0F, &engine);
        const auto next = engine.registerProvider(observer);
        ok &=
            require(original && next && engine.regionCount() == 2 && observer->observedRegions == 1,
                    "provider callbacks must read the old registry without blocking publication");
    }
    for (const bool reuse : {false, true}) {
        ok &= agentPublicationFailures(reuse);
        ok &= publicationFailures(reuse, false);
#if defined(BEYONDTHESTARS_HAS_GROUND)
        ok &= publicationFailures(reuse, true);
#endif
    }
#if defined(BEYONDTHESTARS_HAS_GROUND)
    ok &= saturatedLodRollback();
#endif
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
} catch (const std::exception& error) {
    static_cast<void>(allocation_failure::disarm());
    std::cerr << "unexpected publication test exception: " << error.what() << '\n';
    return EXIT_FAILURE;
}
