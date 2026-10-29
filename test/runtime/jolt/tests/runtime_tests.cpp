#include <rgn/test_runtime/jolt_runtime.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

// Jolt requires its prelude before narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/Memory.h>
#include <Jolt/Core/Reference.h>
#include <Jolt/Physics/Collision/PhysicsMaterial.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/RegisterTypes.h>

#ifdef RGN_TEST_JOLT_LAB
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#endif
#ifdef RGN_TEST_JOLT_STUDIO
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/body_audit.h>
#endif

namespace {
using rgn::test_runtime::JoltRuntimeLease;

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

void registrationCycles() {
    for (int cycle = 0; cycle < 8; ++cycle) {
        require(JPH::Factory::sInstance == nullptr, "preceding registration released");
        auto first = std::make_unique<JoltRuntimeLease>();
        const auto* factory = JPH::Factory::sInstance;
        {
            const JoltRuntimeLease second;
            first.reset();
            require(factory && JPH::Factory::sInstance == factory, "remaining lease retains registration");
            const JPH::RefConst<JPH::Shape> shape = new JPH::BoxShape({1, 1, 1});
            require(shape != nullptr, "registration remains usable");
        }
        require(JPH::Factory::sInstance == nullptr, "last lease releases registration");
    }
    std::cout << "jolt_runtime_registration_cycles=8\n";
}

void concurrentLeases() {
    std::atomic_int usable{};
    std::array<std::jthread, 4> threads;
    for (auto& thread : threads)
        thread = std::jthread([&] {
            for (int cycle = 0; cycle < 32; ++cycle) {
                const JoltRuntimeLease lease;
                const JPH::RefConst<JPH::Shape> shape = new JPH::BoxShape({1, 1, 1});
                if (shape && JPH::Factory::sInstance)
                    ++usable;
            }
        });
    for (auto& thread : threads)
        thread.join(); // Join all resource owners before inspecting final teardown.
    require(usable == 128 && JPH::Factory::sInstance == nullptr, "concurrent acquire/release keeps resources alive");
    std::cout << "jolt_runtime_concurrent_resource_intervals=" << usable << '\n';
}

#ifdef RGN_TEST_JOLT_LAB
auto scenario() {
    rgn::test_lab::Scenario value;
    value.name = "runtime-ownership";
    value.terrain.resolution = 9;
    value.terrain.amplitude = 0;
    value.obstacle.center = {1, 1, 0};
    value.obstacle.halfExtents = {.125F, .125F, .125F};
    value.obstacle.travelDistance = 0;
    return value;
}

void overlappingWorlds() {
    const auto settings = scenario();
    const rgn::test_lab::Terrain terrain{settings};
    for (bool creatorFirst : {false, true}) {
        auto first = std::make_unique<rgn::test_lab::PhysicsWorld>();
        auto second = std::make_unique<rgn::test_lab::PhysicsWorld>();
        require(first->initialize(terrain, settings, {0, 0, 2}), "first world initialized");
        require(second->initialize(terrain, settings, {0, 0, 2}), "second world initialized");
        const auto* factory = JPH::Factory::sInstance;
        if (!creatorFirst)
            first.swap(second);
        first.reset();
        require(factory && JPH::Factory::sInstance == factory, "survivor retains the same Factory");
        require(second->step({1, 0, 0}, 0, settings.timeStep), "survivor advances after peer destruction");
        require(second->state().finite(), "survivor observation finite");
        second.reset();
        require(JPH::Factory::sInstance == nullptr, "last world releases registration");
    }
    {
        rgn::test_lab::PhysicsWorld first, second;
        const auto* factory = JPH::Factory::sInstance;
        second = std::move(first);
        require(factory && JPH::Factory::sInstance == factory, "move assignment retains transferred owner");
    }
    require(JPH::Factory::sInstance == nullptr, "moved world releases its sole remaining lease");
    std::cout << "jolt_runtime_world_destruction_orders=2 move_transfers=1\n";
}
#endif

#ifdef RGN_TEST_JOLT_STUDIO
auto mesh() {
    return std::array{rgn::Triangle{{-2, -2, 0}, {2, -2, 0}, {2, 2, 0}},
                      rgn::Triangle{{-2, -2, 0}, {2, 2, 0}, {-2, 2, 0}}};
}

void staticQuery() {
    const rgn_editor::ActorDefinition actor;
    static_cast<void>(rgn_editor::BodyAudit::actors(actor, {0, 0, 2}, {1, 0, 2},
                                                   actor, {4, 0, 2}, {4, 0, 2}));
}

void studioOwnership() {
    const auto triangles = mesh();
    for (bool creatorFirst : {false, true}) {
        auto first = std::make_unique<rgn_editor::BodyAudit>(triangles);
        auto second = std::make_unique<rgn_editor::BodyAudit>(triangles);
        const auto* factory = JPH::Factory::sInstance;
        if (!creatorFirst)
            first.swap(second);
        first.reset();
        require(factory && JPH::Factory::sInstance == factory, "Studio peer retains registration");
        staticQuery();
        second.reset();
        require(JPH::Factory::sInstance == nullptr, "last Studio mesh releases registration");
    }
    staticQuery();
    require(JPH::Factory::sInstance == nullptr, "standalone actor query releases registration");
    std::cout << "jolt_runtime_studio_destruction_orders=2 standalone_query=1\n";
}
#endif

#if defined(RGN_TEST_JOLT_LAB) && defined(RGN_TEST_JOLT_STUDIO)
void mixedOwners() {
    const auto triangles = mesh();
    for (bool labFirst : {false, true}) {
        std::unique_ptr<rgn::test_lab::PhysicsWorld> world;
        std::unique_ptr<rgn_editor::BodyAudit> audit;
        if (labFirst)
            world = std::make_unique<rgn::test_lab::PhysicsWorld>();
        else
            audit = std::make_unique<rgn_editor::BodyAudit>(triangles);
        const auto* factory = JPH::Factory::sInstance;
        if (labFirst)
            audit = std::make_unique<rgn_editor::BodyAudit>(triangles);
        else
            world = std::make_unique<rgn::test_lab::PhysicsWorld>();
        require(factory && JPH::Factory::sInstance == factory, "Lab and Studio share registration");
        world.reset();
        staticQuery();
        require(JPH::Factory::sInstance == factory, "remaining Studio mesh pins mixed registration");
        audit.reset();
        require(JPH::Factory::sInstance == nullptr, "mixed owners release final registration");
    }
    std::cout << "jolt_runtime_mixed_initialization_orders=2\n";
}
#endif

void externalFactory() {
    JPH::RegisterDefaultAllocator();
    auto external = std::make_unique<JPH::Factory>();
    JPH::Factory::sInstance = external.get();
    JPH::RegisterTypes();
    const auto classes = external->GetAllClasses();
    const auto* material = JPH::PhysicsMaterial::sDefault.GetPtr();
    {
        const JoltRuntimeLease lease;
#ifdef RGN_TEST_JOLT_LAB
        const rgn::test_lab::PhysicsWorld world;
#endif
#ifdef RGN_TEST_JOLT_STUDIO
        staticQuery();
#endif
        require(JPH::Factory::sInstance == external.get(), "external Factory never replaced");
    }
    require(JPH::Factory::sInstance == external.get(), "external Factory never released by borrowers");
    require(!classes.empty() && external->GetAllClasses() == classes
            && material && JPH::PhysicsMaterial::sDefault.GetPtr() == material,
            "external types and default material remain registered and unchanged");
    {
        const JPH::RefConst<JPH::Shape> shape = new JPH::BoxShape({1, 1, 1});
        require(shape != nullptr, "external registration remains usable");
    }
    JPH::UnregisterTypes();
    JPH::Factory::sInstance = nullptr;
    std::cout << "jolt_runtime_external_factory_preserved=1\n";
}

#ifndef JPH_DISABLE_CUSTOM_ALLOCATOR
JPH::AllocateFunction hostAllocate{};
std::size_t hostAllocations{};

void* countedAllocate(std::size_t bytes) {
    ++hostAllocations;
    return hostAllocate(bytes);
}

void customAllocatorPreserved() {
    JPH::RegisterDefaultAllocator();
    hostAllocate = JPH::Allocate;
    const auto reallocate = JPH::Reallocate;
    const auto free = JPH::Free;
    const auto alignedAllocate = JPH::AlignedAllocate;
    const auto alignedFree = JPH::AlignedFree;
    JPH::Allocate = countedAllocate;
    {
        const JoltRuntimeLease lease;
#ifdef RGN_TEST_JOLT_LAB
        const rgn::test_lab::PhysicsWorld world;
#endif
#ifdef RGN_TEST_JOLT_STUDIO
        staticQuery();
#endif
        require(JPH::Allocate == countedAllocate && JPH::Reallocate == reallocate
                && JPH::Free == free && JPH::AlignedAllocate == alignedAllocate
                && JPH::AlignedFree == alignedFree, "complete host allocator callbacks preserved");
    }
    require(JPH::Factory::sInstance == nullptr && hostAllocations > 0, "host allocator served runtime resources");
    JPH::Allocate = hostAllocate;
    std::cout << "jolt_runtime_host_allocator_preserved=5 allocations=" << hostAllocations << '\n';
}

void partialAllocatorRefusal() {
    JPH::RegisterDefaultAllocator();
    const auto original = JPH::Free;
    JPH::Free = nullptr;
    bool rejected{};
    try {
        const JoltRuntimeLease lease;
    } catch (const std::logic_error&) {
        rejected = true;
    }
    const bool preserved = JPH::Free == nullptr && JPH::Factory::sInstance == nullptr;
    JPH::Free = original;
    require(rejected && preserved, "incomplete allocator refuses without replacing callbacks or Factory");
    {
        const JoltRuntimeLease recovered;
        require(JPH::Factory::sInstance != nullptr, "failed acquisition retained no lease");
    }
    require(JPH::Factory::sInstance == nullptr, "recovered acquisition releases normally");
    std::cout << "jolt_runtime_partial_allocator_refusals=1 recovery=1\n";
}
#endif
} // namespace

int main() {
    try {
        registrationCycles();
        concurrentLeases();
#ifdef RGN_TEST_JOLT_LAB
        overlappingWorlds();
#endif
#ifdef RGN_TEST_JOLT_STUDIO
        studioOwnership();
#endif
#if defined(RGN_TEST_JOLT_LAB) && defined(RGN_TEST_JOLT_STUDIO)
        mixedOwners();
#endif
        externalFactory();
#ifndef JPH_DISABLE_CUSTOM_ALLOCATOR
        customAllocatorPreserved();
        partialAllocatorRefusal();
#endif
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
