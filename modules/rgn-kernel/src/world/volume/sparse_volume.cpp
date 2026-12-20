// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/volume.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <bit>
#include <cfenv>
#include <limits>
#include <vector>

namespace rgn {
namespace {
using Status = VolumeStatus;
using Region = VolumeRegion;
struct Failure {
    Status status;
};
void require(bool value, Status status) {
    if (!value)
        throw Failure{status};
}
void numericalMode() {
    require(std::fegetround() == FE_TONEAREST, Status::numericRange);
}
// Eight 3-bit classifications and eight branch bits. Leaves have NO descriptor.
// One 32-bit parent CELL id reconstructs ancestry for the entire child group.
// This is a private in-memory encoding, not upstream code or a persisted format.
struct Descriptor {
    std::uint32_t firstChild{}, parent{}, flags{};
};
constexpr unsigned children = 8, classBits = 3, branchShift = children * classBits;
constexpr unsigned octantBits = std::bit_width(children - 1);
constexpr std::uint32_t packedPathCapacity =
    std::numeric_limits<std::uint64_t>::digits / octantBits;
Region region(const Descriptor& node, unsigned octant) {
    return static_cast<Region>((node.flags >> (classBits * octant)) & 7U);
}
unsigned branches(const Descriptor& node) {
    return node.flags >> branchShift;
}
bool branch(const Descriptor& node, unsigned octant) {
    return (branches(node) & (1U << octant)) != 0;
}
// Rank within an eight-bit mask is O(1) time/space regardless of tree size;
// avoids a pointer/neighbor record for every implicit leaf. No allocator cost.
std::uint32_t child(const Descriptor& node, unsigned octant) {
    return node.firstChild + std::popcount(branches(node) & ((1U << octant) - 1));
}
std::uint32_t id(std::size_t parent, unsigned octant) {
    return static_cast<std::uint32_t>(1 + parent * children + octant);
}
bool mixed(Region value) {
    return value == Region::mixed || value == Region::mixedUnknown;
}
bool contained(const Aabb& region, const Aabb& domain) {
    return domain.classify(region.minimum()) == PointRelation::inside
           && domain.classify(region.maximum()) == PointRelation::inside;
}
Aabb subregion(const Aabb& bounds, Vec3 mid, unsigned octant) {
    const auto low = bounds.minimum(), high = bounds.maximum();
    require(mid.x > low.x && mid.x < high.x && mid.y > low.y && mid.y < high.y && mid.z > low.z
                && mid.z < high.z,
            Status::numericRange);
    return *Aabb::fromCorners(
        {octant & 1 ? mid.x : low.x, octant & 2 ? mid.y : low.y, octant & 4 ? mid.z : low.z},
        {octant & 1 ? high.x : mid.x, octant & 2 ? high.y : mid.y, octant & 4 ? high.z : mid.z});
}
Aabb subregion(const Aabb& bounds, unsigned octant) {
    return subregion(bounds, bounds.center(), octant);
}
// The parent already intersects the query. Only its split planes can exclude
// children. Strict inequalities keep both halves on face, edge or corner contact.
// One bit per octant, using the x/y/z bits of the same index as subregion().
unsigned intersectingOctants(const Aabb& query, Vec3 midpoint) noexcept {
    constexpr unsigned highX = 0b10101010, highY = 0b11001100, highZ = 0b11110000;
    const auto low = query.minimum(), high = query.maximum();
    const auto allowed = [](double minimum, double maximum, double split, unsigned upper) {
        if (minimum > split)
            return upper;
        if (maximum < split)
            return ~upper;
        return ~0U;
    };
    return allowed(low.x, high.x, midpoint.x, highX) & allowed(low.y, high.y, midpoint.y, highY)
           & allowed(low.z, high.z, midpoint.z, highZ);
}
struct Frame {
    std::uint32_t node;
    Aabb bounds;
    std::uint32_t depth;
    unsigned next{};
};
void charge(WorkBudget& work) {
    require(work.consume(1), Status::workLimit);
}
void leaf(VolumeBuildStatistics& stats, Region kind, std::uint32_t depth) {
    ++stats.leaves;
    stats.deepestLeaf = std::max(stats.deepestLeaf, depth);
    switch (kind) {
        case Region::free:
            ++stats.freeLeaves;
            break;
        case Region::blocked:
            ++stats.blockedLeaves;
            break;
        case Region::mixed:
            ++stats.mixedLeaves;
            break;
        case Region::unknown:
            ++stats.unknownLeaves;
            break;
        case Region::mixedUnknown:
            throw Failure{Status::callbackFailure};
    }
}
Region join(Region a, Region b) {
    if (a == b)
        return a;
    if (a == Region::unknown || b == Region::unknown || a == Region::mixedUnknown
        || b == Region::mixedUnknown)
        return Region::mixedUnknown;
    return Region::mixed;
}
class Tree final : public Volume, public VolumeCellIdBound {
public:
    Tree(VolumeBuildInput input,
         VolumeSettings settings,
         std::size_t retained,
         std::pmr::memory_resource& upstream)
        : memory(retained, upstream), nodes(&memory), input_(input), settings_(settings) {}
    SourceRevision revision() const noexcept override {
        return input_.revision;
    }
    Aabb bounds() const noexcept override {
        return input_.localBounds;
    }
    Vec3 origin() const noexcept override {
        return input_.origin;
    }
    VolumeSettings settings() const noexcept override {
        return settings_;
    }
    bool fullyKnown() const noexcept override {
        return stats.unknownLeaves == 0;
    }
    const VolumeBuildStatistics& statistics() const noexcept override {
        return stats;
    }
    std::uint64_t cellIdLimit() const noexcept override {
        return stats.cells;
    }
    VolumeCellResult locate(Vec3, WorkContext&) const override;
    VolumeCellResult cell(VolumeCellId, std::size_t, WorkContext&) const override;
    VolumeVisitResult visit(const Aabb&, VolumeCellSink&, std::size_t, WorkContext&) const override;
    VolumeRegionResult classify(const Aabb&, std::size_t, WorkContext&) const override;
    QuotaResource memory;
    std::pmr::vector<Descriptor> nodes;
    Region root{Region::unknown};
    VolumeBuildStatistics stats;

private:
    VolumeBuildInput input_;
    VolumeSettings settings_;
};
VolumeCellResult Tree::locate(Vec3 point, WorkContext& context) const {
    VolumeCellResult result{Status::ready, {}, {}};
    const auto before = context.work.used();
    if (!point.finite())
        result.status = Status::invalidInput;
    else if (bounds().classify(point) != PointRelation::inside)
        result.status = Status::outside;
    else
        try {
            numericalMode();
            // Depth D: O(D) time, O(1) temporary/retained query memory. Bounds stay
            // local double, recomputed from the same midpoints as construction.
            // Tree storage and caller allocator/coordinate conversion excluded.
            auto box = bounds();
            std::uint32_t current{}, depth{}, node{};
            auto kind = root;
            bool internal = !nodes.empty();
            for (;;) {
                charge(context.work);
                ++result.statistics.visitedCells;
                if (!internal) {
                    result.cell = VolumeCell{{current}, box, kind, depth, true};
                    break;
                }
                const auto mid = box.center();
                const unsigned octant = (point.x >= mid.x ? 1 : 0) | (point.y >= mid.y ? 2 : 0)
                                        | (point.z >= mid.z ? 4 : 0);
                const auto& descriptor = nodes[node];
                current = id(node, octant);
                kind = region(descriptor, octant);
                box = subregion(box, mid, octant);
                ++depth;
                internal = branch(descriptor, octant);
                if (internal)
                    node = child(descriptor, octant);
            }
        } catch (Failure e) {
            result.status = e.status;
        }
    if (context.work.exhausted())
        result.status = Status::workLimit;
    result.statistics.work = context.work.used() - before;
    return result;
}
// Bounded queries share failure precedence and charge only the delta of the
// caller's cumulative grant. O(1) accounting with a synchronous callback.
template <class Result, class Query>
Result boundedQuery(std::size_t maximumScratch, WorkContext& context, Query query) {
    Result result{};
    result.status = Status::ready;
    const auto before = context.work.used();
    QuotaResource scratch(maximumScratch, context.memory);
    try {
        numericalMode();
        query(result, scratch);
    } catch (Failure e) {
        result.status = e.status;
    } catch (const std::bad_alloc&) {
        result.status =
            scratch.exhausted() ? Status::temporaryMemoryLimit : Status::allocationFailure;
    } catch (...) {
        result.status = Status::resourceFailure;
    }
    if (context.work.exhausted())
        result.status = Status::workLimit;
    result.statistics.work = context.work.used() - before;
    result.statistics.peakTemporaryBytes = scratch.peak();
    return result;
}
VolumeCellResult
Tree::cell(VolumeCellId identity, std::size_t maximumScratch, WorkContext& context) const {
    const auto lookup = [&](VolumeCellResult& result, QuotaResource& scratch) {
        require(identity.value < stats.cells, Status::invalidInput);
        charge(context.work);
        auto box = bounds();
        auto kind = root;
        bool internal = !nodes.empty();
        std::uint64_t packedPath{};
        std::uint32_t depth{};
        std::pmr::vector<unsigned char> ancestors(&scratch);
        if (identity.value) {
            const auto parent = (identity.value - 1) / children,
                       octant = (identity.value - 1) % children;
            kind = region(nodes[parent], octant);
            internal = branch(nodes[parent], octant);
        }
        // Parent links are per group. With D ancestors and P octants fitting
        // one word, O(D) time, O(1) inline scratch and dynamic storage only for
        // max(0, D-P) older ancestors. Replay those first, then the packed
        // suffix in reverse. No retained geometry or change to work credits.
        // Spill vector growth counts against its quota; allocator cost excluded.
        for (auto current = identity.value; current;) {
            charge(context.work);
            ++result.statistics.visitedCells;
            const auto octant = (current - 1) % children;
            if (depth < packedPathCapacity)
                packedPath |= std::uint64_t(octant) << (depth * octantBits);
            else
                ancestors.push_back(static_cast<unsigned char>(octant));
            ++depth;
            current = nodes[(current - 1) / children].parent;
        }
        for (auto it = ancestors.rbegin(); it != ancestors.rend(); ++it) {
            charge(context.work);
            box = subregion(box, *it);
        }
        for (auto remaining = std::min(depth, packedPathCapacity); remaining > 0; --remaining) {
            charge(context.work);
            const auto octant = (packedPath >> ((remaining - 1) * octantBits)) & (children - 1);
            box = subregion(box, static_cast<unsigned>(octant));
        }
        result.cell = VolumeCell{identity, box, kind, depth, !internal};
    };
    return boundedQuery<VolumeCellResult>(maximumScratch, context, lookup);
}
VolumeVisitResult Tree::visit(const Aabb& query,
                              VolumeCellSink& sink,
                              std::size_t maximumScratch,
                              WorkContext& context) const {
    const auto traverse = [&](VolumeVisitResult& result, QuotaResource& scratch) {
        const auto offer = [&](VolumeCell cell) {
            charge(context.work);
            bool accepted;
            try {
                accepted = sink.offer(cell);
            } catch (const std::bad_alloc&) {
                throw;
            } catch (...) {
                throw Failure{Status::callbackFailure};
            }
            require(!context.work.exhausted(), Status::workLimit);
            numericalMode();
            require(accepted, Status::stopped);
            ++result.statistics.offeredCells;
        };
        require(contained(query, bounds()), Status::outside);
        charge(context.work);
        ++result.statistics.visitedCells;
        if (nodes.empty())
            offer({{0}, bounds(), root, 0, true});
        else {
            Frame frame{0, bounds(), 0};
            unsigned rootNext{};
            std::pmr::vector<Frame> parents(&scratch);
            auto midpoint = frame.bounds.center();
            auto mask = intersectingOctants(query, midpoint);
            // V inspected cells, depth D: O(V) time + sink costs, O(1) fixed
            // storage for the active frame and the suspended root's cursor.
            // Root bounds and identity are available from the tree, so only
            // suspended non-root frames use O(D) quota-backed scratch.
            // Through depth two, traversal allocates no frames dynamically.
            // Recompute midpoint and mask on descent or resumption using O(1)
            // extra space. Charge all V inspections in order, building boxes
            // only for M intersections. O(V) bit tests and O(M) constructions.
            for (;;) {
                charge(context.work);
                if (frame.next == children) {
                    if (frame.depth == 0)
                        break;
                    if (parents.empty())
                        frame = {0, bounds(), 0, rootNext};
                    else {
                        frame = parents.back();
                        parents.pop_back();
                    }
                    midpoint = frame.bounds.center();
                    mask = intersectingOctants(query, midpoint);
                    continue;
                }
                const auto octant = frame.next++;
                ++result.statistics.visitedCells;
                if (!(mask & (1U << octant)))
                    continue;
                const auto box = subregion(frame.bounds, midpoint, octant);
                const auto descriptor = nodes[frame.node];
                const auto depth = frame.depth + 1;
                if (branch(descriptor, octant)) {
                    if (frame.depth == 0)
                        rootNext = frame.next;
                    else
                        parents.push_back(frame);
                    frame = {child(descriptor, octant), box, depth};
                    midpoint = box.center();
                    mask = intersectingOctants(query, midpoint);
                } else
                    offer({{id(frame.node, octant)}, box, region(descriptor, octant), depth, true});
            }
        }
    };
    return boundedQuery<VolumeVisitResult>(maximumScratch, context, traverse);
}
VolumeRegionResult
Tree::classify(const Aabb& query, std::size_t scratch, WorkContext& context) const {
    struct Merge final : VolumeCellSink {
        std::optional<Region> value;
        bool offer(const VolumeCell& cell) override {
            value = value ? join(*value, cell.region) : cell.region;
            return true;
        }
    } merge;
    const auto traversed = visit(query, merge, scratch, context);
    return {{traversed.status,
             traversed.status == Status::ready ? merge.value.value_or(Region::unknown)
                                               : Region::unknown},
            traversed.statistics};
}
} // namespace

std::size_t SparseVolumeBuilder::controlBytes() noexcept {
    return sizeof(Tree);
}

VolumeBuildResult SparseVolumeBuilder::build(VolumeGeometry& geometry,
                                             const VolumeBuildInput& input,
                                             VolumeSettings settings,
                                             VolumeBuildLimits limits,
                                             WorkBudget& work,
                                             std::pmr::memory_resource& upstream) const {
    VolumeBuildResult result{Status::ready, {}, {}};
    const auto before = work.used();
    QuotaResource scratch(limits.maximumTemporaryBytes, upstream);
    std::unique_ptr<Tree> candidate;
    const auto expected = geometry.revision();
    try {
        numericalMode();
        const auto low = input.localBounds.minimum(), high = input.localBounds.maximum();
        require(input.origin.finite() && low.x < high.x && low.y < high.y && low.z < high.z,
                Status::invalidInput);
        require(limits.maximumCells <= std::numeric_limits<std::uint32_t>::max(),
                Status::invalidSettings);
        require(limits.maximumCells > 0, Status::cellLimit);
        candidate = std::make_unique<Tree>(input, settings, limits.maximumRetainedBytes, upstream);
        WorkContext context{work, scratch};
        const auto classify = [&](const Aabb& box) {
            charge(work);
            require(geometry.revision() == expected, Status::stale);
            VolumeCheck checked;
            try {
                checked = geometry.classify(box, context);
            } catch (const std::bad_alloc&) {
                throw;
            } catch (...) {
                throw Failure{Status::callbackFailure};
            }
            ++candidate->stats.classifications;
            require(!work.exhausted(), Status::workLimit);
            require(geometry.revision() == expected, Status::stale);
            numericalMode();
            require(static_cast<unsigned>(checked.status)
                        <= static_cast<unsigned>(Status::unsupported),
                    Status::callbackFailure);
            require(checked.status == Status::ready, checked.status);
            require(static_cast<unsigned>(checked.region)
                        <= static_cast<unsigned>(Region::mixedUnknown),
                    Status::callbackFailure);
            return checked.region;
        };
        const auto leafKind = [&](Region kind, std::uint32_t depth) {
            return kind == Region::mixedUnknown && depth == settings.maximumDepth ? Region::unknown
                                                                                  : kind;
        };
        candidate->root = leafKind(classify(input.localBounds), 0);
        if (!mixed(candidate->root) || settings.maximumDepth == 0)
            leaf(candidate->stats, candidate->root, 0);
        else {
            require(limits.maximumCells >= 1 + children, Status::cellLimit);
            candidate->nodes.push_back({});
            std::pmr::vector<Frame> pending(&scratch);
            pending.push_back({0, input.localBounds, 0});
            // B internal regions, logical N=1+8B cells: O(N) construction plus
            // geometry callback costs, O(B) retained descriptors (implicit
            // leaves), O(D) temporary frames. One descriptor per branch, no
            // dense 8^D grid or per-cell AABB/neighbor list. Both vector-growth
            // peaks are charged to their quotas; fixed control/allocator excluded.
            while (!pending.empty()) {
                charge(work);
                auto& frame = pending.back();
                if (frame.next == 0) {
                    std::uint32_t flags{};
                    unsigned mask{};
                    const auto depth = frame.depth + 1;
                    // Eight children share this exact midpoint. O(1) scratch
                    // without changing callback order, grants or bounds.
                    const auto midpoint = frame.bounds.center();
                    for (unsigned octant = 0; octant < children; ++octant) {
                        const auto box = subregion(frame.bounds, midpoint, octant);
                        const auto kind = leafKind(classify(box), depth);
                        flags |= static_cast<std::uint32_t>(kind) << (classBits * octant);
                        if (mixed(kind) && depth < settings.maximumDepth)
                            mask |= 1U << octant;
                        else
                            leaf(candidate->stats, kind, depth);
                    }
                    const auto count = std::popcount(mask);
                    const auto base = candidate->nodes.size();
                    require(static_cast<std::size_t>(count)
                                <= (limits.maximumCells - 1) / children - base,
                            Status::cellLimit);
                    candidate->nodes.resize(base + count);
                    candidate->nodes[frame.node].firstChild = static_cast<std::uint32_t>(base);
                    candidate->nodes[frame.node].flags = flags | (mask << branchShift);
                    unsigned rank{};
                    for (unsigned octant = 0; octant < children; ++octant)
                        if (mask & (1U << octant))
                            candidate->nodes[base + rank++].parent = id(frame.node, octant);
                }
                const auto descriptor = candidate->nodes[frame.node];
                while (frame.next < children && !branch(descriptor, frame.next)) {
                    charge(work);
                    ++frame.next;
                }
                if (frame.next == children) {
                    pending.pop_back();
                    continue;
                }
                const auto octant = frame.next++;
                const auto box = subregion(frame.bounds, octant);
                pending.push_back({child(descriptor, octant), box, frame.depth + 1});
            }
        }
    } catch (Failure e) {
        result.status = e.status;
    } catch (const std::bad_alloc&) {
        result.status = scratch.exhausted()                          ? Status::temporaryMemoryLimit
                        : candidate && candidate->memory.exhausted() ? Status::retainedMemoryLimit
                                                                     : Status::allocationFailure;
    } catch (...) {
        result.status = Status::resourceFailure;
    }
    if (work.exhausted())
        result.status = Status::workLimit;
    result.statistics.work = work.used() - before;
    result.statistics.peakTemporaryBytes = scratch.peak();
    if (candidate) {
        auto& stats = candidate->stats;
        stats.cells = 1 + children * candidate->nodes.size();
        stats.branches = candidate->nodes.size();
        stats.work = result.statistics.work;
        stats.peakTemporaryBytes = scratch.peak();
        stats.controlBytes = sizeof(Tree);
        stats.descriptorBytes = sizeof(Descriptor);
        stats.peakRetainedBytes = candidate->memory.peak();
        stats.retainedBytes = result.status == Status::ready ? candidate->memory.resident() : 0;
        result.statistics = stats;
        if (result.status == Status::ready)
            result.volume = std::move(candidate);
    }
    return result;
}
} // namespace rgn
