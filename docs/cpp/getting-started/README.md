# Getting started with C++

## Install the SDK

Use a C++20 compiler and CMake 3.23 or later. These commands use Ninja. Match the SDK and consumer toolchain, architecture and build configuration. If you have the RGN source tree, build and install the kernel as follows.

```sh
cmake -S modules/rgn-kernel -B build/sdk-native -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/sdk-native --target rgn_kernel --parallel
cmake --install build/sdk-native --prefix build/sdk-install
```

Link the exported target in your project. Set `RGNKernel_DIR` directly to the directory containing `RGNKernelConfig.cmake` if you already know its location. The export provides the library and include paths, including the generated `rgn/version.h` header. [CMake config packages and imported targets](https://cmake.org/cmake/help/latest/guide/using-dependencies/index.html).

```cmake
find_package(RGNKernel CONFIG REQUIRED)
target_link_libraries(mon_application PRIVATE RGN::Kernel)
```

From the RGN source tree, Gradle also provides `:rgn-kernel:buildProduct` and `:rgn-kernel:installNative` with `-Prgn.installPrefix=<directory>`. Use the `rgn_kernel` target for a build that only needs the library.

## Run your first plan

The example uses a bounded empty Volume, a cubic movement from a catalogue, and a plan opened through `NavigationBuilder`. The demo host models a point body in empty space. For an application, implement the [body and contact checks](../world/README.md).

In a new project directory, create `CMakeLists.txt`.

```cmake
cmake_minimum_required(VERSION 3.23)
project(RGNDocumentationExamples LANGUAGES CXX)

find_package(RGNKernel CONFIG REQUIRED)
add_executable(rgn-volume-example volume.cpp)
target_link_libraries(rgn-volume-example PRIVATE RGN::Kernel)
```

In the same directory, create `volume.cpp`.

```cpp
// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/movement/movement_catalogue.h>
#include <rgn/world/volume.h>
#include <array>
#include <iostream>
#include <memory_resource>
#include <optional>
#include <string>
#include <string_view>

namespace {

// The example world has no obstacles. Its only body is a point.
struct EmptyGeometry final : rgn::VolumeGeometry {
    rgn::SourceRevision revision() const noexcept override {
        return {1, 1};
    }

    rgn::VolumeCheck classify(const rgn::Aabb&, rgn::WorkContext&) override {
        return {rgn::VolumeStatus::ready, rgn::VolumeRegion::free};
    }
};

struct EmptyWorld final : rgn::MovementWorld {
    rgn::SourceRevision revision() const noexcept override {
        return {2, 1};
    }

    rgn::Vec3 gravity() const noexcept override {
        return {};
    }

    rgn::MovementBodyCheck validate(const rgn::MovementCandidate& candidate,
                                    rgn::MovementTrajectory& trajectory,
                                    rgn::WorkContext&) override {
        const auto bounds = trajectory.bounds(0, trajectory.duration());
        const auto status =
            candidate.request().body.value == 1 ? bounds.status : rgn::MovementStatus::unsupported;
        return {
            status, rgn::MovementRefusal::none, rgn::MovementCoverage::wholeMovement, revision()};
    }
};

int failed(std::string_view stage, int code) {
    std::cerr << stage << " failed (" << code << ")\n";
    return 1;
}

} // namespace

int main() {
    auto& memory = *std::pmr::new_delete_resource();
    rgn::WorkBudget setup(10000);
    EmptyGeometry geometry;
    EmptyWorld world;
    const auto bounds = rgn::Aabb::fromCorners({-2, -2, -2}, {2, 2, 2}).value();
    const auto built = rgn::SparseVolumeBuilder().build(
        geometry, {bounds, {}, {1, 1}}, rgn::VolumeSettings(4), {4096, 4096, 64}, setup, memory);
    if (!built.volume)
        return failed("Volume", static_cast<int>(built.status));

    const auto motion =
        rgn::MovementBuilder()
            .kinematics({10, 20, 10, 5}, rgn::MovementMetric::spatial)
            .objective({1, 0, 0})
            .contacts(rgn::MovementContact::endpointSupport, rgn::EndpointSupport::forbidden)
            .velocityTransfer(std::nullopt)
            .controlAcceleration(20);
    const auto description = motion.description();
    if (!description)
        return failed("Movement description", 0);

    const std::array<double, 1> durations{2};
    const std::array<rgn::MovementCatalogueInput, 1> entries{
        {{"example.translation", {3, 1}, *description, {10, durations}}}};
    auto catalogue = rgn::MovementCatalogueBuilder().entries(entries).build(
        {4, 1}, {1, 128, 4, 8192}, setup, memory);
    if (!catalogue.catalogue)
        return failed("Catalogue", static_cast<int>(catalogue.status));

    const rgn::NavigationSettings common{std::string(rgn::searchAlgorithms::dijkstra),
                                         {16, 16, 8192},
                                         {4096, 1e-8, 1e-8},
                                         {16, 8192, 8192},
                                         {1e-8, 1e-8, 1e-8, .25, 4096},
                                         2048,
                                         std::nullopt};
    const std::array<std::string_view, 1> selected{"example.translation"};
    const auto configuration = rgn::NavigationConfigurationBuilder()
                                   .common(common, {5, 1})
                                   .requestPolicy({})
                                   .movements(*catalogue.catalogue, selected, {6, 1})
                                   .movementRequestPolicy({})
                                   .resolve({7, 1}, {128, {1, 128, 4, 8192}}, setup, memory);
    if (!configuration.configuration)
        return failed("Configuration", static_cast<int>(configuration.status));

    rgn::WorkBudget attempt(10000);
    const rgn::SearchRegistry search;
    const std::array<rgn::VolumeMovementVariant, 1> variants{{{{}, 0}}};
    const rgn::MovementState initial{{-.5, 0, 0}, {}, {}, 0};
    const rgn::MovementState goal{{.5, 0, 0}, {}, {}, 0};
    auto result = rgn::NavigationBuilder()
                      .configuration(*configuration.configuration)
                      .body({1}, world)
                      .search(search)
                      .volume(*built.volume, variants, {4096, 4096, 16})
                      .build(initial, goal, {8, 1}, attempt, memory);
    if (!result.plan)
        return failed("Open plan", static_cast<int>(result.problem.issue));

    auto report = result.plan->report();
    while (report.phase == rgn::NavigationPhase::planning)
        report = result.plan->advance(8);

    const auto* path = result.plan->prepared();
    if (report.phase != rgn::NavigationPhase::ready || !path)
        return failed("Plan", static_cast<int>(report.problem.issue));
    std::cout << path->phases().size() << " phase(s), cost=" << path->cost()
              << ", duration=" << path->duration() << '\n';
}
```

Configure the project with the absolute path to the installed SDK.

```sh
cmake -S . -B build/doc-cpp -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=/chemin/vers/le-sdk-rgn"
cmake --build build/doc-cpp
./build/doc-cpp/rgn-volume-example
```

In PowerShell, run `.\build\doc-cpp\rgn-volume-example.exe`. With MinGW, make the compiler's runtime DLLs available through its `bin` directory or the deployment's runtime layout. The program prints a single phase with cost 2 and duration 2.

## Read the program in order

1. `SparseVolumeBuilder` builds and owns the spatial representation under explicit bounds and quotas.
2. `MovementBuilder` creates a generic movement description. The catalogue gives it a host-defined key.
3. `NavigationConfigurationBuilder` combines common settings with a movement selection. `NavigationBuilder` connects the source, body, search and configuration.
4. `advance` slices planning using the same `WorkBudget`. Inspect the prepared phases when the plan reaches `ready`.
5. See [observed execution](../control/README.md#observed-execution) to move a body, or [profile composition](../navigation/README.md) to reuse your setup.
