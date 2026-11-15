// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "declared_provider.h"
#include "../values.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/list_cursor.h"
#include "../../support/sequence.h"
#include <rgn/planning/cubic_movement_source.h>
#include <bit>

namespace rgn_java::jni::navigation::regional {
namespace {
using Status = rgn::SearchSourceStatus;

// Public transfer accounting is defined by the x64 layout: six doubles for
// position/velocity, two IDs, two tags and two edge indices per node. Each
// edge has a target and a cubic record (revision, eight doubles, four tags).
constexpr auto nodeBytes =
    6 * sizeof(double) + 4 * sizeof(std::uint64_t) + 2 * sizeof(std::uint32_t);
constexpr auto edgeBytes =
    8 * sizeof(double) + 3 * sizeof(std::uint64_t) + 4 * sizeof(std::uint32_t);

class DeclaredReader final : public rgn::DeclaredCubicReader {
public:
    DeclaredReader(JNIEnv& env, jclass bridge, jmethodID description, jobject nodes, jobject edges)
        : env_(env), bridge_(bridge), description_(description), nodes_(env, nodes),
          edges_(env, edges),
          nodeType_(checked(env, env.FindClass("rgn/navigation/regional/RegionalRefinement$Node"))),
          edgeType_(
              checked(env, env.FindClass("rgn/navigation/regional/RegionalRefinement$Edge"))) {}

    bool finished() {
        return !nodes_.hasNext() && !edges_.hasNext();
    }

    std::optional<rgn::DeclaredMovementNode> nextNode() override {
        LocalFrame frame(env_, 32);
        checked(env_, frame.valid());
        if (!nodes_.hasNext())
            return {};
        const auto value = nodes_.next();
        requireInstance(env_, value, nodeType_);
        Record row(env_, value);
        const auto first = row.wide("firstEdge"), count = row.wide("edgeCount");
        if (first < 0 || count < 0)
            return {};
        return rgn::DeclaredMovementNode{
            movement::readState(env_, row.object("state", "Lrgn/movement/State;")),
            size(first),
            size(count)};
    }

    std::optional<rgn::DeclaredCubicEdge> nextEdge() override {
        LocalFrame frame(env_, 64);
        checked(env_, frame.valid());
        if (!edges_.hasNext())
            return {};
        const auto item = edges_.next();
        requireInstance(env_, item, edgeType_);
        Record row(env_, item);
        const auto value = row.object("movement", "Lrgn/movement/CubicMovement;");
        Record move(env_, value);
        const auto declaration = movement::description(
            env_, checked(env_, env_.CallStaticObjectMethod(bridge_, description_, value)));
        return rgn::DeclaredCubicEdge{
            {std::bit_cast<std::uint64_t>(row.wide("target"))},
            {movement::readRevision(env_, move.object("model", "Lrgn/support/Revision;")),
             declaration.limits,
             declaration.objective,
             declaration.metric,
             declaration.contact,
             declaration.endpoints,
             move.number("duration")}};
    }

private:
    JNIEnv& env_;
    jclass bridge_;
    jmethodID description_;
    ListCursor nodes_, edges_;
    jclass nodeType_, edgeType_;
};

Status sourceStatus(rgn::MovementStatus status) {
    using enum rgn::MovementStatus;
    switch (status) {
        case ready:
            return Status::ready;
        case workLimit:
            return Status::workLimit;
        case memoryLimit:
            return Status::memoryLimit;
        case allocationFailure:
            return Status::allocationFailure;
        case callbackFailure:
            return Status::callbackFailure;
        default:
            return Status::invalid;
    }
}
}

rgn::RegionalMovementLoad readDeclaredRegion(JNIEnv& env,
                                             jclass bridge,
                                             jmethodID description,
                                             jobject result,
                                             rgn::SourceRevision requested,
                                             rgn::MovementBody body,
                                             std::size_t maximumTransferBytes,
                                             rgn::WorkBudget& work,
                                             std::pmr::memory_resource& memory) {
    Record load(env, result);
    const auto used = load.wide("work");
    if (used < 0)
        return {Status::invalid, {}};
    if (!work.consume(static_cast<std::uint64_t>(used)))
        return {Status::workLimit, {}};
    const auto status = readAvailability(
        env, load.object("status", "Lrgn/navigation/search/SearchSpace$Availability;"));
    if (status != Status::ready)
        return {status, {}};
    const auto input = load.object("region", "Lrgn/navigation/regional/RegionalRefinement$Region;");
    if (!input)
        return {Status::invalid, {}};
    Record region(env, input);
    const auto revision =
        movement::readRevision(env, region.object("revision", "Lrgn/support/Revision;"));
    if (revision != requested)
        return {Status::stale, {}};
    const auto bounds = geometry::bounds(env, region.object("bounds", "Lrgn/geometry/Bounds;"));
    if (!bounds)
        return {Status::invalid, {}};
    const auto nodeList = region.object("nodes", "Ljava/util/List;");
    const auto edgeList = region.object("edges", "Ljava/util/List;");
    Sequence list(env);
    const auto nodes = list.count(nodeList), edges = list.count(edgeList);
    if (nodes <= 0 || edges < 0)
        return {Status::invalid, {}};
    const auto nodeCount = static_cast<std::size_t>(nodes);
    const auto edgeCount = static_cast<std::size_t>(edges);
    if (nodeCount > maximumTransferBytes / nodeBytes
        || edgeCount > (maximumTransferBytes - nodeCount * nodeBytes) / edgeBytes)
        return {Status::memoryLimit, {}};
    if (!work.consume(nodeCount + edgeCount))
        return {Status::workLimit, {}};
    // N nodes and E edges: O(N+E) checked row reads and O(1) JNI references
    // beyond the native graph. VM/host collection and allocator costs excluded.
    DeclaredReader reader(env, bridge, description, nodeList, edgeList);
    auto built = rgn::makeDeclaredCubicMovementSource(
        revision, body, reader, nodeCount, edgeCount, region.flag("complete"), work, memory);
    if (!built.source)
        return {sourceStatus(built.status), {}};
    if (!reader.finished())
        return {Status::invalid, {}};
    return {Status::ready, rgn::LoadedMovementRegion{std::move(built.source), *bounds}};
}
}
