// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "callback_scope.h"
#include "ground_codec.h"
#include "ground_handle.h"
#include <rgn/support/quota_resource.h>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
namespace exec = rgn_c::execution;
namespace wire = rgn_c::ground;
static_assert(std::is_same_v<int, std::int32_t>);
}

std::uint64_t rgnGroundAbiFingerprint() {
    return rgnGroundAbiFingerprintValue;
}

std::size_t rgnGroundHandleBytes() {
    return sizeof(RgnGroundHandle);
}

RgnGroundCreated rgnGroundBuild(const RgnGroundBuildSetup* setup) {
    if (rgn_c::CallbackScope::active())
        return {rgnGroundBuildStatusReentrant, nullptr, {}};
    if (!setup || (setup->triangleCount && !setup->triangles)
        || setup->triangleCount
               > std::numeric_limits<std::ptrdiff_t>::max() / sizeof(RgnGroundTriangle)
        || wire::encode(wire::decode(setup->frame.up)) != setup->frame.up)
        return {rgnGroundBuildStatusInvalidInput, nullptr, {}};
    if (setup->maximumHandleBytes < sizeof(RgnGroundHandle))
        return {rgnGroundBuildStatusRetainedMemoryLimit, nullptr, {}};
    const auto bounds =
        rgn::Aabb::fromCorners(exec::decodeExecutionVec3(setup->localBounds.minimum),
                               exec::decodeExecutionVec3(setup->localBounds.maximum));
    if (!bounds)
        return {rgnGroundBuildStatusInvalidInput, nullptr, {}};
    rgn::WorkBudget work(setup->work);
    if (!work.consume(setup->triangleCount))
        return {rgnGroundBuildStatusWorkLimit, nullptr, {}};
    RgnGroundBuildStatistics statistics{};
    try {
        auto& upstream = *std::pmr::new_delete_resource();
        rgn::QuotaResource adapter(setup->maximumAdapterBytes, upstream);
        // O(N) conversion time and N native triangle records. The bridge
        // bounds staging separately from the builder's raster and mesh bytes.
        std::pmr::vector<rgn::Triangle> triangles(&adapter);
        triangles.reserve(setup->triangleCount);
        for (const auto& triangle : std::span(setup->triangles, setup->triangleCount))
            triangles.push_back(wire::decode(triangle));
        auto built =
            rgn::RecastGroundBuilder{}.build({triangles,
                                              wire::decode(setup->frame),
                                              *bounds,
                                              exec::decodeExecutionSourceRevision(setup->revision)},
                                             wire::decode(setup->settings),
                                             wire::decode(setup->limits),
                                             work,
                                             upstream);
        statistics = wire::encode(built.statistics);
        const auto status = wire::encode(built.status);
        if (!built.mesh)
            return {status, nullptr, statistics};
        // O(1) extra storage for the opaque shared owner. No topology copy.
        return {status,
                new RgnGroundHandle{std::shared_ptr<const rgn::GroundMesh>(std::move(built.mesh))},
                statistics};
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return {rgnGroundBuildStatusTemporaryMemoryLimit, nullptr, statistics};
    } catch (const std::bad_alloc&) {
        return {rgnGroundBuildStatusAllocationFailure, nullptr, statistics};
    } catch (...) {
        return {rgnGroundBuildStatusResourceFailure, nullptr, statistics};
    }
}

void rgnGroundRelease(RgnGroundHandle* handle) {
    delete handle;
}
