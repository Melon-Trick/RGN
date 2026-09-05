#include <beyond_the_stars/navigation/foundation/hash_mix.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_corridor.h>
#include <beyond_the_stars/navigation/trajectory/ground_trajectory_constraint.h>
#include <beyond_the_stars/navigation/trajectory/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

struct SurfaceTriangle {
    std::array<Vec3, 3> vertices;
    double slopeX{};
    double slopeY{};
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
};

auto coordinates(Vec3 point) noexcept {
    return std::tuple(point.x, point.y, point.z);
}

double delta(float a, float b) noexcept {
    return static_cast<double>(a) - static_cast<double>(b);
}

double side(Vec3 a, Vec3 b, Vec3 point) noexcept {
    return delta(b.x, a.x) * delta(point.y, a.y) - delta(b.y, a.y) * delta(point.x, a.x);
}

bool clip(double start, double end, double& first, double& last) noexcept {
    if (start < 0.0 && end < 0.0)
        return false;
    if (start < 0.0)
        first = std::max(first, start / (start - end));
    else if (end < 0.0)
        last = std::min(last, start / (start - end));
    return first <= last;
}

double heightError(const SurfaceTriangle& triangle, Vec3 point) noexcept {
    const Vec3 origin = triangle.vertices.front();
    return delta(point.z, origin.z) - triangle.slopeX * delta(point.x, origin.x)
           - triangle.slopeY * delta(point.y, origin.y);
}

double pointEdgeDistanceSquared(Vec3 point, Vec3 a, Vec3 b) noexcept {
    const double dx = delta(b.x, a.x);
    const double dy = delta(b.y, a.y);
    const double px = delta(point.x, a.x);
    const double py = delta(point.y, a.y);
    const double lengthSquared = dx * dx + dy * dy;
    const double t =
        lengthSquared > 0.0 ? std::clamp((px * dx + py * dy) / lengthSquared, 0.0, 1.0) : 0.0;
    return (px - t * dx) * (px - t * dx) + (py - t * dy) * (py - t * dy);
}

double edgeDistanceSquared(Vec3 a, Vec3 b, Vec3 c, Vec3 d) noexcept {
    // Opposite-side intersection, including endpoints; collinear disjoint edges are handled by
    // endpoint distances. No division by near-parallel cross products is needed.
    const double abC = side(a, b, c);
    const double abD = side(a, b, d);
    const double cdA = side(c, d, a);
    const double cdB = side(c, d, b);
    if (((abC < 0.0 && abD > 0.0) || (abC > 0.0 && abD < 0.0))
        && ((cdA < 0.0 && cdB > 0.0) || (cdA > 0.0 && cdB < 0.0)))
        return 0.0;
    return std::min({pointEdgeDistanceSquared(a, c, d),
                     pointEdgeDistanceSquared(b, c, d),
                     pointEdgeDistanceSquared(c, a, b),
                     pointEdgeDistanceSquared(d, a, b)});
}

} // namespace

struct GroundTrajectoryConstraint::Implementation {
    std::shared_ptr<const NavigationCorridorSnapshot> snapshot;
    std::vector<SurfaceTriangle> triangles;
    std::vector<BoundaryEdge> boundary;
    std::uint64_t policyRevision{};
    double maximumDeviation{};
    double heightErrorScale{1.0};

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
                covered = covered && clip(side(a, b, start), side(a, b, end), first, last);
            }
            const double startError = heightError(triangle, start);
            const double endError = heightError(triangle, end);
            if (covered && clip(margin - startError, margin - endError, first, last)
                && clip(margin + startError, margin + endError, first, last))
                intervals.emplace_back(first, last);
            else
                intervals.emplace_back(1.0, 0.0);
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
            for (const auto neighbor : triangles[index].neighbors) {
                if (neighbor >= triangles.size() || visited[neighbor])
                    continue;
                // Coverage must pass through an ACTUAL shared 3-D edge. A plain union of
                // parameter intervals would silently join nearby overlapping floors. Do not
                // close gaps with an epsilon, even when smaller than the sampling distance.
                const auto [first, last] = intervals[neighbor];
                if (first <= last && first <= intervals[index].second
                    && last >= intervals[index].first) {
                    pending.push_back(neighbor);
                    visited[neighbor] = true;
                }
            }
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
                                                       std::size_t maximumTriangles) {
    if (!view.valid() || view.snapshot->domain != navigation_domains::ground
        || view.triangles().empty() || view.triangles().size() > maximumTriangles
        || !std::isfinite(maximumSurfaceDeviation) || maximumSurfaceDeviation < 0.0F
        || std::ranges::any_of(view.cells(), [](const auto& cell) { return cell.transition; }))
        return;
    auto data = std::make_unique<Implementation>();
    data->snapshot = view.snapshot;
    data->policyRevision = std::bit_cast<std::uint32_t>(maximumSurfaceDeviation);
    // Different selected surfaces from one provider must not share the same policy identity.
    // The certificate itself retains the immutable geometry; this hash is diagnostic provenance.
    for (const auto& cell : view.cells())
        data->policyRevision = foundation_detail::mixHash64(
            data->policyRevision ^ foundation_detail::mixHash64(cell.reference));
    // The observed foot is on the physical surface, whereas the rasterized detail can sit
    // one vertical cell above it. Retain that build provenance instead of a host-specific
    // epsilon or snapping the observation to an unrelated floor. The configured allowance
    // is additional to this raster band; this remains a surface-envelope certificate.
    data->maximumDeviation = static_cast<double>(maximumSurfaceDeviation)
                             + static_cast<double>(data->snapshot->bakedVerticalResolution);
    data->triangles.reserve(view.triangles().size());
    std::vector<BoundaryEdge> edges;
    if (view.triangles().size() > edges.max_size() / 3)
        return;
    edges.reserve(view.triangles().size() * 3);
    for (const auto& indices : view.triangles()) {
        SurfaceTriangle triangle{{data->snapshot->vertices[indices[0]],
                                  data->snapshot->vertices[indices[1]],
                                  data->snapshot->vertices[indices[2]]}};
        double area = side(triangle.vertices[0], triangle.vertices[1], triangle.vertices[2]);
        if (area == 0.0)
            return;
        if (area < 0.0) {
            std::swap(triangle.vertices[1], triangle.vertices[2]);
            area = -area;
        }
        const Vec3 a = triangle.vertices[0];
        const Vec3 b = triangle.vertices[1];
        const Vec3 c = triangle.vertices[2];
        const double dzB = delta(b.z, a.z);
        const double dzC = delta(c.z, a.z);
        triangle.slopeX = (dzB * delta(c.y, a.y) - dzC * delta(b.y, a.y)) / area;
        triangle.slopeY = (delta(b.x, a.x) * dzC - delta(c.x, a.x) * dzB) / area;
        data->heightErrorScale = std::max(
            data->heightErrorScale,
            std::sqrt(1.0 + triangle.slopeX * triangle.slopeX + triangle.slopeY * triangle.slopeY));
        data->triangles.push_back(triangle);
        for (std::size_t i = 0; i < triangle.vertices.size(); ++i) {
            BoundaryEdge edge{triangle.vertices[i], triangle.vertices[(i + 1) % 3]};
            edge.triangle = data->triangles.size() - 1;
            edge.side = i;
            edge.reversed = coordinates(edge.end) < coordinates(edge.start);
            if (edge.reversed)
                std::swap(edge.start, edge.end);
            edges.push_back(edge);
        }
    }
    const auto key = [](const BoundaryEdge& edge) {
        return std::pair(coordinates(edge.start), coordinates(edge.end));
    };
    std::ranges::sort(edges, {}, key);
    for (std::size_t first = 0; first < edges.size();) {
        std::size_t last = first + 1;
        while (last < edges.size() && key(edges[first]) == key(edges[last]))
            ++last;
        if (last - first == 1)
            data->boundary.push_back(edges[first]);
        else if (last - first != 2 || edges[first].reversed == edges[first + 1].reversed)
            return;
        else {
            const auto& a = edges[first];
            const auto& b = edges[first + 1];
            data->triangles[a.triangle].neighbors[a.side] = b.triangle;
            data->triangles[b.triangle].neighbors[b.side] = a.triangle;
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
            implementation_ ? implementation_->snapshot->source : 0,
            implementation_ ? implementation_->policyRevision : 0};
}

bool GroundTrajectoryConstraint::contains(Vec3 point) const {
    return implementation_ && point.finite()
           && implementation_->covers(point, point, implementation_->maximumDeviation);
}

bool GroundTrajectoryConstraint::permitsSegment(Vec3 start, Vec3 end, float radius) const {
    if (!implementation_ || !start.finite() || !end.finite() || !std::isfinite(radius)
        || radius < 0.0F)
        return false;
    // A surface with gradient norm L is L-Lipschitz. Cauchy-Schwarz bounds the height error
    // of every point of a 3-D radius-r tube by r*sqrt(1+L^2), including inter-triangle kinks.
    const double margin = implementation_->maximumDeviation
                          - static_cast<double>(radius) * implementation_->heightErrorScale;
    if (margin < 0.0 || !implementation_->covers(start, end, margin))
        return false;
    const double squaredRadius = static_cast<double>(radius) * static_cast<double>(radius);
    return std::ranges::all_of(implementation_->boundary, [&](const BoundaryEdge& edge) {
        return edgeDistanceSquared(start, end, edge.start, edge.end) > squaredRadius;
    });
}

} // namespace beyond_the_stars
