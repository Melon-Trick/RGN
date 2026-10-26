#include <rgn/framework/hashing/hash_mix.h>
#include <rgn/motion/trajectory/ground_trajectory_constraint.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/foundation/planar_orientation.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <tuple>
#include <utility>
#include <vector>

namespace rgn {
namespace {

struct SurfaceTriangle {
    std::array<Vec3, 3> vertices;
    double slopeX{};
    double slopeY{};
    std::size_t sourceView{};
    std::array<std::size_t, 3> neighbors{std::numeric_limits<std::size_t>::max(),
                                         std::numeric_limits<std::size_t>::max(),
                                         std::numeric_limits<std::size_t>::max()};
};

struct BoundaryEdge {
    Vec3 start;
    Vec3 end;
    bool reversed{};
    std::size_t triangle{};
    std::size_t side{};
    double first{};
    double last{1};
};

struct Point2 {
    double x;
    double y;
};

Point2 xy(Vec3 point) noexcept {
    return {static_cast<double>(point.x), static_cast<double>(point.y)};
}

Point2 boundaryPoint(const BoundaryEdge& edge, double fraction) noexcept {
    const auto start = xy(edge.start);
    const auto end = xy(edge.end);
    return {start.x + (end.x - start.x) * fraction, start.y + (end.y - start.y) * fraction};
}

auto coordinates(Vec3 point) noexcept {
    return std::tuple(point.x, point.y, point.z);
}

double delta(float a, float b) noexcept {
    return static_cast<double>(a) - static_cast<double>(b);
}

using foundation_detail::signedAreaXY;

bool clip(double start, double end, double& first, double& last) noexcept {
    if (start < 0.0 && end < 0.0)
        return false;
    if (start < 0.0)
        first = std::max(first, start / (start - end));
    else if (end < 0.0)
        last = std::min(last, start / (start - end));
    return first <= last;
}

bool clipSurfaceEdge(Vec3 a, Vec3 b, Vec3 start, Vec3 end, double& first, double& last) noexcept {
    // Adjacent faces traverse their common edge in opposite directions. Evaluate
    // both from the same anchor so their crossing fractions are complementary
    // even when the two algebraically equivalent determinants round differently.
    const bool reversed = coordinates(b) < coordinates(a);
    if (reversed)
        std::swap(a, b);
    const double orientation = reversed ? -1.0 : 1.0;
    return clip(orientation * signedAreaXY(a, b, start),
                orientation * signedAreaXY(a, b, end),
                first,
                last);
}

double heightError(const SurfaceTriangle& triangle, Vec3 point) noexcept {
    const Vec3 origin = triangle.vertices.front();
    return delta(point.z, origin.z) - triangle.slopeX * delta(point.x, origin.x)
           - triangle.slopeY * delta(point.y, origin.y);
}

bool coplanar(const SurfaceTriangle& a, const SurfaceTriangle& b) noexcept {
    return std::ranges::all_of(b.vertices, [&](Vec3 point) { return heightError(a, point) == 0.0; })
           && std::ranges::all_of(a.vertices,
                                  [&](Vec3 point) { return heightError(b, point) == 0.0; });
}

bool sharesSurface(const SurfaceTriangle& a, const SurfaceTriangle& b) noexcept {
    if (a.sourceView == b.sourceView)
        return false;
    // Independent views may represent different detail planes meeting at one real edge.
    // Only opposite orientations join here; same-side incidence is not an adjacency proof.
    for (std::size_t i = 0; i < a.vertices.size(); ++i)
        for (std::size_t j = 0; j < b.vertices.size(); ++j)
            if (a.vertices[i] == b.vertices[(j + 1) % b.vertices.size()]
                && a.vertices[(i + 1) % a.vertices.size()] == b.vertices[j])
                return true;
    if (!coplanar(a, b))
        return false;
    // Strict separating-axis tests certify positive-area coplanar overlap. Mere proximity of
    // height envelopes is insufficient: both actual surface planes must agree above.
    const auto interiorOverlap = [](const SurfaceTriangle& from, const SurfaceTriangle& to) {
        for (std::size_t edge = 0; edge < 3; ++edge) {
            const Vec3 start = from.vertices[edge];
            const Vec3 end = from.vertices[(edge + 1) % 3];
            if (!std::ranges::any_of(
                    to.vertices, [&](Vec3 point) { return signedAreaXY(start, end, point) > 0; }))
                return false;
        }
        return true;
    };
    if (interiorOverlap(a, b) && interiorOverlap(b, a))
        return true;
    // A positive-length collinear edge also joins T-junctions. A corner-only touch does not.
    for (std::size_t edgeA = 0; edgeA < 3; ++edgeA) {
        const Vec3 start = a.vertices[edgeA];
        const Vec3 end = a.vertices[(edgeA + 1) % 3];
        const auto coordinate = [&](Vec3 point) { return start.x != end.x ? point.x : point.y; };
        for (std::size_t edgeB = 0; edgeB < 3; ++edgeB) {
            const Vec3 first = b.vertices[edgeB];
            const Vec3 last = b.vertices[(edgeB + 1) % 3];
            if (signedAreaXY(start, end, first) == 0 && signedAreaXY(start, end, last) == 0
                && std::max(std::min(coordinate(start), coordinate(end)),
                            std::min(coordinate(first), coordinate(last)))
                       < std::min(std::max(coordinate(start), coordinate(end)),
                                  std::max(coordinate(first), coordinate(last))))
                return true;
        }
    }
    return false;
}

double pointEdgeDistanceSquared(Point2 point, Point2 a, Point2 b) noexcept {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double px = point.x - a.x;
    const double py = point.y - a.y;
    const double lengthSquared = dx * dx + dy * dy;
    const double t =
        lengthSquared > 0.0 ? std::clamp((px * dx + py * dy) / lengthSquared, 0.0, 1.0) : 0.0;
    return (px - t * dx) * (px - t * dx) + (py - t * dy) * (py - t * dy);
}

double edgeDistanceSquared(Point2 a, Point2 b, Point2 c, Point2 d) noexcept {
    // Opposite-side intersection, including endpoints; collinear disjoint edges are handled by
    // endpoint distances. No division by near-parallel cross products is needed.
    const auto orientation = [](Point2 start, Point2 end, Point2 point) {
        return (end.x - start.x) * (point.y - start.y) - (end.y - start.y) * (point.x - start.x);
    };
    const double abC = orientation(a, b, c);
    const double abD = orientation(a, b, d);
    const double cdA = orientation(c, d, a);
    const double cdB = orientation(c, d, b);
    if (((abC < 0.0 && abD > 0.0) || (abC > 0.0 && abD < 0.0))
        && ((cdA < 0.0 && cdB > 0.0) || (cdA > 0.0 && cdB < 0.0)))
        return 0.0;
    return std::min({pointEdgeDistanceSquared(a, c, d),
                     pointEdgeDistanceSquared(b, c, d),
                     pointEdgeDistanceSquared(c, a, b),
                     pointEdgeDistanceSquared(d, a, b)});
}

auto edgeCoordinates(const BoundaryEdge& edge) noexcept {
    return std::pair(coordinates(edge.start), coordinates(edge.end));
}

void appendEdges(std::span<const SurfaceTriangle> triangles, std::vector<BoundaryEdge>& edges) {
    for (std::size_t index = 0; index < triangles.size(); ++index) {
        const auto& triangle = triangles[index];
        for (std::size_t side = 0; side < triangle.vertices.size(); ++side) {
            BoundaryEdge edge{triangle.vertices[side],
                              triangle.vertices[(side + 1) % triangle.vertices.size()]};
            edge.triangle = index;
            edge.side = side;
            edge.reversed = coordinates(edge.end) < coordinates(edge.start);
            if (edge.reversed)
                std::swap(edge.start, edge.end);
            edges.push_back(edge);
        }
    }
}

} // namespace

struct GroundTrajectoryConstraint::Implementation {
    std::vector<NavigationCorridorView> views;
    std::vector<SurfaceTriangle> triangles;
    std::vector<BoundaryEdge> boundary;
    std::vector<std::size_t> sharedSurfaceOffsets;
    std::vector<std::size_t> sharedSurfacePairs;
    std::uint64_t policyRevision{};
    double maximumDeviation{};
    double heightErrorScale{1.0};

    std::span<const std::size_t> sharedSurfaceNeighbors(std::size_t triangle) const noexcept {
        if (sharedSurfaceOffsets.empty())
            return {};
        return std::span{sharedSurfacePairs}.subspan(sharedSurfaceOffsets[triangle],
                                                     sharedSurfaceOffsets[triangle + 1]
                                                         - sharedSurfaceOffsets[triangle]);
    }

    void appendBoundary(const BoundaryEdge& edge) {
        std::vector<std::pair<double, double>> covered;
        const Vec3 a = edge.reversed ? edge.end : edge.start;
        const Vec3 b = edge.reversed ? edge.start : edge.end;
        for (const auto index : sharedSurfaceNeighbors(edge.triangle)) {
            const auto& triangle = triangles[index];
            if (!coplanar(triangles[edge.triangle], triangle))
                continue;
            // Keep the outer union boundary when both faces lie on the same side of this edge.
            if (!std::ranges::any_of(triangle.vertices,
                                     [&](Vec3 point) { return signedAreaXY(a, b, point) < 0; }))
                continue;
            double first = 0;
            double last = 1;
            bool inside = true;
            for (std::size_t sideIndex = 0; sideIndex < 3; ++sideIndex) {
                const Vec3 start = triangle.vertices[sideIndex];
                const Vec3 end = triangle.vertices[(sideIndex + 1) % 3];
                inside = inside && clipSurfaceEdge(start, end, edge.start, edge.end, first, last);
            }
            if (inside && first < last)
                covered.emplace_back(first, last);
        }
        std::ranges::sort(covered);
        double reach = 0;
        const auto append = [&](double first, double last) {
            auto piece = edge;
            piece.first = first;
            piece.last = last;
            boundary.push_back(piece);
        };
        for (std::size_t index = 0; index < covered.size();) {
            double first = covered[index].first;
            double last = covered[index++].second;
            while (index < covered.size() && covered[index].first <= last)
                last = std::max(last, covered[index++].second);
            // Merge triangle intervals before shrinking: a tessellation vertex inside covered
            // surface must not become a new wall. Round toward retaining extra boundary.
            if (first > 0)
                first = std::nextafter(first, 1.0);
            if (last < 1)
                last = std::nextafter(last, 0.0);
            if (first >= last)
                continue;
            if (first > reach)
                append(reach, first);
            reach = std::max(reach, last);
        }
        if (reach < 1)
            append(reach, 1);
    }

    bool covers(Vec3 start, Vec3 end, double margin) const {
        std::vector<std::pair<double, double>> intervals;
        intervals.reserve(triangles.size());
        for (const auto& triangle : triangles) {
            double first = 0.0;
            double last = 1.0;
            bool covered = true;
            for (std::size_t i = 0; i < triangle.vertices.size(); ++i) {
                const Vec3 a = triangle.vertices[i];
                const Vec3 b = triangle.vertices[(i + 1) % triangle.vertices.size()];
                covered = covered && clipSurfaceEdge(a, b, start, end, first, last);
            }
            const double startError = heightError(triangle, start);
            const double endError = heightError(triangle, end);
            if (covered && clip(margin - startError, margin - endError, first, last)
                && clip(margin + startError, margin + endError, first, last)) {
                // A single face already proves the same [0,1] coverage accepted by the BFS
                // below. For T triangles and P adjacency pairs, a hit at face k needs O(k)
                // clipping work instead of always O(T); worst-case O(T+P) stays unchanged.
                // The interval vector still reserves O(T) scratch; this case avoids the two
                // additional visited/pending allocations and graph initialization. Nothing is
                // retained, and radius/boundary checks still run in classifySegment(). Costs
                // of allocation, callbacks and reclamation are separate. Profile and measured
                // limits: test/benchmarks/reports/ground-view-incidence-20261026/README.md.
                if (first == 0.0 && last >= 1.0)
                    return true;
                intervals.emplace_back(first, last);
            } else {
                intervals.emplace_back(1.0, 0.0);
            }
        }
        std::vector<bool> visited(triangles.size(), false);
        std::vector<std::size_t> pending;
        pending.reserve(triangles.size());
        for (std::size_t index = 0; index < intervals.size(); ++index) {
            if (intervals[index].first == 0.0) {
                pending.push_back(index);
                visited[index] = true;
            }
        }
        for (std::size_t next = 0; next < pending.size(); ++next) {
            const std::size_t index = pending[next];
            if (intervals[index].second >= 1.0)
                return true;
            const auto visit = [&](std::size_t neighbor) {
                if (neighbor >= triangles.size() || visited[neighbor])
                    return;
                // Coverage must pass through an actual shared edge or proven coplanar overlap.
                // A plain union of intervals would silently join nearby overlapping floors. Do not
                // close gaps with an epsilon, even when smaller than the sampling distance.
                const auto [first, last] = intervals[neighbor];
                if (first <= last && first <= intervals[index].second
                    && last >= intervals[index].first) {
                    pending.push_back(neighbor);
                    visited[neighbor] = true;
                }
            };
            for (const auto neighbor : triangles[index].neighbors)
                visit(neighbor);
            for (const auto neighbor : sharedSurfaceNeighbors(index))
                visit(neighbor);
        }
        return false;
    }
};

GroundTrajectoryConstraint::GroundTrajectoryConstraint(
    std::shared_ptr<const NavigationCorridorSnapshot> snapshot,
    float maximumSurfaceDeviation,
    std::size_t maximumTriangles)
    : GroundTrajectoryConstraint(
          NavigationCorridorView{std::move(snapshot)}, maximumSurfaceDeviation, maximumTriangles) {}

GroundTrajectoryConstraint::GroundTrajectoryConstraint(const NavigationCorridorView& view,
                                                       float maximumSurfaceDeviation,
                                                       std::size_t maximumTriangles)
    : GroundTrajectoryConstraint(std::span{&view, 1}, maximumSurfaceDeviation, maximumTriangles) {}

GroundTrajectoryConstraint::GroundTrajectoryConstraint(
    std::span<const NavigationCorridorView> views,
    float maximumSurfaceDeviation,
    std::size_t maximumTriangles) {
    if (views.empty() || !std::isfinite(maximumSurfaceDeviation) || maximumSurfaceDeviation < 0.0F)
        return;
    std::size_t triangleCount{};
    float rasterBand = std::numeric_limits<float>::infinity();
    for (const auto& view : views) {
        if (!view.valid() || view.snapshot->domain != navigation_domains::ground
            || view.snapshot->geometry != NavigationCorridorGeometry::surface
            || view.triangles().empty()
            || view.triangles().size() > maximumTriangles - triangleCount
            || std::ranges::any_of(view.cells(), [](const auto& cell) { return cell.transition; }))
            return;
        triangleCount += view.triangles().size();
        rasterBand = std::min(rasterBand, view.snapshot->bakedVerticalResolution);
    }
    auto data = std::make_unique<Implementation>();
    data->views.assign(views.begin(), views.end());
    data->policyRevision = std::bit_cast<std::uint32_t>(maximumSurfaceDeviation);
    // Different selected surfaces from one provider must not share the same policy identity.
    // The certificate itself retains the immutable geometry; this hash is diagnostic provenance.
    for (std::size_t index = 0; index < views.size(); ++index) {
        if (index != 0)
            data->policyRevision = foundation_detail::mixHash64(
                data->policyRevision ^ foundation_detail::mixHash64(views[index].snapshot->source));
        for (const auto& cell : views[index].cells())
            data->policyRevision = foundation_detail::mixHash64(
                data->policyRevision ^ foundation_detail::mixHash64(cell.reference));
    }
    // The observed foot is on the physical surface, whereas the rasterized detail can sit
    // one vertical cell above it. Retain that build provenance instead of a host-specific
    // epsilon or snapping the observation to an unrelated floor. The configured allowance
    // is additional to this raster band; this remains a surface-envelope certificate.
    data->maximumDeviation =
        static_cast<double>(maximumSurfaceDeviation) + static_cast<double>(rasterBand);
    data->triangles.reserve(triangleCount);
    std::vector<BoundaryEdge> edges;
    if (triangleCount > edges.max_size() / 3)
        return;
    edges.reserve(triangleCount * 3);
    for (std::size_t sourceView = 0; sourceView < views.size(); ++sourceView) {
        const auto& view = views[sourceView];
        for (const auto& indices : view.triangles()) {
            SurfaceTriangle triangle{{view.snapshot->vertices[indices[0]],
                                      view.snapshot->vertices[indices[1]],
                                      view.snapshot->vertices[indices[2]]}};
            triangle.sourceView = sourceView;
            double area =
                signedAreaXY(triangle.vertices[0], triangle.vertices[1], triangle.vertices[2]);
            if (area == 0.0)
                return;
            if (area < 0.0) {
                std::swap(triangle.vertices[1], triangle.vertices[2]);
                area = -area;
            }
            const auto firstVertex = std::ranges::min_element(triangle.vertices, {}, coordinates);
            std::rotate(triangle.vertices.begin(), firstVertex, triangle.vertices.end());
            const Vec3 a = triangle.vertices[0];
            const Vec3 b = triangle.vertices[1];
            const Vec3 c = triangle.vertices[2];
            const double dzB = delta(b.z, a.z);
            const double dzC = delta(c.z, a.z);
            triangle.slopeX = (dzB * delta(c.y, a.y) - dzC * delta(b.y, a.y)) / area;
            triangle.slopeY = (delta(b.x, a.x) * dzC - delta(c.x, a.x) * dzB) / area;
            data->heightErrorScale = std::max(data->heightErrorScale,
                                              std::sqrt(1.0 + triangle.slopeX * triangle.slopeX
                                                        + triangle.slopeY * triangle.slopeY));
            data->triangles.push_back(triangle);
        }
    }
    if (views.size() > 1) {
        // A union combines independent selected meshes, not one newly welded manifold.
        // Validate each input before deduplication can hide an invalid incidence. For T input
        // triangles, both edge sorts are O(T log T), scans O(T); reuse the same O(T) edge
        // capacity, with O(1) scan state and no additional retained topology. This adds a
        // constant-factor validation pass, not an asymptotic optimization. Allocation, pair
        // construction, callbacks and destruction retain their separate documented costs.
        appendEdges(data->triangles, edges);
        const auto sourceEdge = [&](const BoundaryEdge& edge) {
            return std::pair(data->triangles[edge.triangle].sourceView, edgeCoordinates(edge));
        };
        std::ranges::sort(edges, {}, sourceEdge);
        for (std::size_t first = 0; first < edges.size();) {
            std::size_t last = first + 1;
            while (last < edges.size() && sourceEdge(edges[first]) == sourceEdge(edges[last]))
                ++last;
            if (last - first > 2
                || (last - first == 2 && edges[first].reversed == edges[first + 1].reversed))
                return;
            first = last;
        }
        edges.clear();
        const auto geometryKey = [](const SurfaceTriangle& triangle) {
            return std::tuple(coordinates(triangle.vertices[0]),
                              coordinates(triangle.vertices[1]),
                              coordinates(triangle.vertices[2]));
        };
        std::ranges::sort(data->triangles, {}, [&](const SurfaceTriangle& triangle) {
            return std::pair(geometryKey(triangle), triangle.sourceView);
        });
        std::size_t retained{};
        for (std::size_t first = 0; first < data->triangles.size();) {
            std::size_t last = first + 1;
            while (last < data->triangles.size()
                   && geometryKey(data->triangles[first]) == geometryKey(data->triangles[last])) {
                if (data->triangles[last - 1].sourceView == data->triangles[last].sourceView)
                    return;
                ++last;
            }
            data->triangles[retained++] = data->triangles[first];
            first = last;
        }
        data->triangles.resize(retained);
        // Sorted canonical vertices also order minimum X. Bound candidate checks and retained
        // overlap pairs by the caller's preprocessing budget, rather than allowing quadratic
        // memory/work on pathological stacks of overlapping input faces.
        std::vector<std::pair<std::size_t, std::size_t>> pairs;
        std::size_t checks{};
        const auto maximumChecks = maximumTriangles > std::numeric_limits<std::size_t>::max() / 3
                                       ? std::numeric_limits<std::size_t>::max()
                                       : maximumTriangles * 3;
        for (std::size_t a = 0; a < retained; ++a) {
            const auto& left = data->triangles[a];
            const float maximumX =
                std::max({left.vertices[0].x, left.vertices[1].x, left.vertices[2].x});
            for (std::size_t b = a + 1;
                 b < retained && data->triangles[b].vertices[0].x <= maximumX;
                 ++b) {
                if (checks == maximumChecks)
                    return;
                ++checks;
                if (sharesSurface(left, data->triangles[b]))
                    pairs.emplace_back(a, b);
            }
        }
        data->sharedSurfaceOffsets.resize(retained + 1);
        for (const auto& [a, b] : pairs) {
            ++data->sharedSurfaceOffsets[a + 1];
            ++data->sharedSurfaceOffsets[b + 1];
        }
        for (std::size_t index = 1; index < data->sharedSurfaceOffsets.size(); ++index)
            data->sharedSurfaceOffsets[index] += data->sharedSurfaceOffsets[index - 1];
        data->sharedSurfacePairs.resize(data->sharedSurfaceOffsets.back());
        auto positions = data->sharedSurfaceOffsets;
        for (const auto& [a, b] : pairs) {
            data->sharedSurfacePairs[positions[a]++] = b;
            data->sharedSurfacePairs[positions[b]++] = a;
        }
    }
    appendEdges(data->triangles, edges);
    std::ranges::sort(edges, {}, [&](const BoundaryEdge& edge) {
        return std::pair(edgeCoordinates(edge), data->triangles[edge.triangle].sourceView);
    });
    for (std::size_t first = 0; first < edges.size();) {
        std::size_t last = first + 1;
        while (last < edges.size() && edgeCoordinates(edges[first]) == edgeCoordinates(edges[last]))
            ++last;
        if (last - first == 2 && edges[first].reversed != edges[first + 1].reversed) {
            const auto& a = edges[first];
            const auto& b = edges[first + 1];
            data->triangles[a.triangle].neighbors[a.side] = b.triangle;
            data->triangles[b.triangle].neighbors[b.side] = a.triangle;
        } else {
            // Equal coordinates across independent views do not weld their edge ownership.
            // Preserve local opposite halfedges; cross-view adjacency was proved separately
            // under the unchanged pair-work cap. Keep unmatched boundaries conservatively,
            // including non-coplanar superpositions. No point is moved or surface enlarged.
            for (std::size_t viewFirst = first; viewFirst < last;) {
                std::size_t viewLast = viewFirst + 1;
                const auto view = data->triangles[edges[viewFirst].triangle].sourceView;
                while (viewLast < last
                       && data->triangles[edges[viewLast].triangle].sourceView == view)
                    ++viewLast;
                if (viewLast - viewFirst == 1) {
                    data->appendBoundary(edges[viewFirst]);
                } else if (viewLast - viewFirst == 2
                           && edges[viewFirst].reversed != edges[viewFirst + 1].reversed) {
                    const auto& a = edges[viewFirst];
                    const auto& b = edges[viewFirst + 1];
                    data->triangles[a.triangle].neighbors[a.side] = b.triangle;
                    data->triangles[b.triangle].neighbors[b.side] = a.triangle;
                } else {
                    return;
                }
                viewFirst = viewLast;
            }
        }
        first = last;
    }
    if (data->boundary.empty() || !std::isfinite(data->heightErrorScale))
        return;
    implementation_ = std::move(data);
}

GroundTrajectoryConstraint::~GroundTrajectoryConstraint() = default;
GroundTrajectoryConstraint::GroundTrajectoryConstraint(GroundTrajectoryConstraint&&) noexcept =
    default;
GroundTrajectoryConstraint&
GroundTrajectoryConstraint::operator=(GroundTrajectoryConstraint&&) noexcept = default;

bool GroundTrajectoryConstraint::valid() const noexcept {
    return static_cast<bool>(implementation_);
}

TrajectoryConstraintStamp GroundTrajectoryConstraint::stamp() const {
    return {navigation_domains::ground,
            implementation_ ? implementation_->views.front().snapshot->source : 0,
            implementation_ ? implementation_->policyRevision : 0};
}

bool GroundTrajectoryConstraint::contains(Vec3 point) const {
    return implementation_ && point.finite()
           && implementation_->covers(point, point, implementation_->maximumDeviation);
}

float GroundTrajectoryConstraint::preferredRoom(Vec3 point, float radius, float horizon) const {
    if (!std::isfinite(horizon) || horizon <= 0 || !permitsSegment(point, point, radius))
        return 0;
    double room = static_cast<double>(horizon);
    for (const auto& edge : implementation_->boundary) {
        const double squaredDistance = edgeDistanceSquared(
            xy(point), xy(point), boundaryPoint(edge, edge.first), boundaryPoint(edge, edge.last));
        room = std::min(room, std::sqrt(squaredDistance) - static_cast<double>(radius));
    }
    return static_cast<float>(std::max(0.0, room));
}

bool GroundTrajectoryConstraint::permitsSegment(Vec3 start, Vec3 end, float radius) const {
    return classifySegment(start, end, radius) == TrajectorySegmentStatus::permitted;
}
TrajectorySegmentStatus
GroundTrajectoryConstraint::classifySegment(Vec3 start, Vec3 end, float radius) const {
    if (!implementation_ || !validTrajectorySegmentInput(start, end, radius))
        return TrajectorySegmentStatus::invalidRequest;
    // A surface with gradient norm L is L-Lipschitz. Cauchy-Schwarz bounds the height error
    // of every point of a 3-D radius-r tube by r*sqrt(1+L^2), including inter-triangle kinks.
    const double margin = implementation_->maximumDeviation
                          - static_cast<double>(radius) * implementation_->heightErrorScale;
    if (margin < 0.0 || !implementation_->covers(start, end, margin))
        return TrajectorySegmentStatus::rejected;
    // The baked center surface is closed: a zero-extra-radius landing on its edge is supported.
    // covers still requires continuous coverage through real triangle adjacency, so touching
    // disconnected corners or crossing a hole cannot become a shortcut. Positive tubes below
    // retain the strict boundary-distance test.
    if (radius == 0.0F)
        return TrajectorySegmentStatus::permitted;
    const double squaredRadius = static_cast<double>(radius) * static_cast<double>(radius);
    return std::ranges::all_of(implementation_->boundary,
                               [&](const BoundaryEdge& edge) {
                                   return edgeDistanceSquared(xy(start),
                                                              xy(end),
                                                              boundaryPoint(edge, edge.first),
                                                              boundaryPoint(edge, edge.last))
                                          > squaredRadius;
                               })
               ? TrajectorySegmentStatus::permitted
               : TrajectorySegmentStatus::rejected;
}

} // namespace rgn
