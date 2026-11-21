// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "ground_corridor.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace rgn::smoothing_detail {
long double turnXZ(Vec3 apex, Vec3 a, Vec3 b) noexcept {
    const auto ax = static_cast<long double>(a.x) - apex.x;
    const auto az = static_cast<long double>(a.z) - apex.z;
    const auto bx = static_cast<long double>(b.x) - apex.x;
    const auto bz = static_cast<long double>(b.z) - apex.z;
    return ax * bz - az * bx;
}

namespace {
struct Failure {
    MovementStatus status;
};

void charge(WorkBudget& work) {
    if (!work.consume(1))
        throw Failure{MovementStatus::workLimit};
}

long double side(Vec3 a, Vec3 b, Vec3 p) {
    const auto value = turnXZ(a, b, p);
    if (!std::isfinite(value))
        throw Failure{MovementStatus::numericRange};
    return value;
}

struct Cell {
    std::span<const GroundCorner> corners;
    std::span<const Vec3> vertices;
    double floor;
    int winding;

    std::pair<Vec3, Vec3> edge(std::size_t index) const noexcept {
        return {vertices[corners[index].vertex],
                vertices[corners[(index + 1) % corners.size()].vertex]};
    }
};

std::optional<Cell> cell(const GroundMesh& mesh, std::size_t index, WorkBudget& work) {
    charge(work);
    const auto polygons = mesh.polygons();
    const auto corners = mesh.corners();
    const auto vertices = mesh.vertices();
    if (index >= polygons.size())
        return {};
    const auto& polygon = polygons[index];
    if (polygon.cornerCount < 3 || polygon.firstCorner > corners.size()
        || polygon.cornerCount > corners.size() - polygon.firstCorner || !polygon.center.finite())
        return {};
    const auto owned = corners.subspan(polygon.firstCorner, polygon.cornerCount);
    if (owned.front().vertex >= vertices.size())
        return {};
    Cell result{owned, vertices, vertices[owned.front().vertex].y, 0};
    for (const auto& corner : owned) {
        charge(work);
        if (corner.vertex >= vertices.size() || !vertices[corner.vertex].finite()
            || vertices[corner.vertex].y != result.floor)
            return {};
    }
    for (std::size_t edge = 0; edge < owned.size(); ++edge) {
        charge(work);
        const auto [a, b] = result.edge(edge);
        const auto area = side(a, b, polygon.center);
        const int sign = area > 0 ? 1 : area < 0 ? -1 : 0;
        if (!sign || (result.winding && result.winding != sign))
            return {};
        result.winding = sign;
    }
    return result;
}

bool convex(const Cell& polygon, WorkBudget& work) {
    // Imported topology can contain concave or self-intersecting polygons.
    // Verify every vertex is on the inner side of every edge before clipping.
    for (std::size_t edge = 0; edge < polygon.corners.size(); ++edge) {
        const auto [a, b] = polygon.edge(edge);
        for (const auto& corner : polygon.corners) {
            charge(work);
            if (side(a, b, polygon.vertices[corner.vertex]) * polygon.winding < 0)
                return false;
        }
    }
    return true;
}

struct LocatedCell {
    std::size_t index;
    Cell polygon;
    double distance;
    bool boundary;
};

std::optional<LocatedCell>
locate(const GroundMesh& mesh, Vec3 point, double projection, WorkBudget& work) {
    std::optional<LocatedCell> selected;
    bool ambiguous = false;
    for (std::size_t index = 0; index < mesh.polygons().size(); ++index) {
        const auto polygon = cell(mesh, index, work);
        if (!polygon)
            continue;
        const auto distance = std::abs(polygon->floor - point.y);
        if (distance > projection || (selected && distance > selected->distance))
            continue;
        bool boundary = false, inside = true;
        for (std::size_t edge = 0; edge < polygon->corners.size(); ++edge) {
            charge(work);
            const auto [a, b] = polygon->edge(edge);
            const auto value = side(a, b, point) * polygon->winding;
            if (value < 0) {
                inside = false;
                break;
            }
            boundary |= value == 0;
        }
        if (!inside)
            continue;
        if (!selected || distance < selected->distance) {
            selected = LocatedCell{index, *polygon, distance, boundary};
            ambiguous = false;
        } else if (polygon->floor != selected->polygon.floor || !boundary || !selected->boundary) {
            ambiguous = true;
        }
    }
    return ambiguous ? std::nullopt : selected;
}

struct Clip {
    long double begin{}, end{1};
    std::size_t exitEdge{};
    bool ambiguous{};
};

std::optional<Clip> clip(const Cell& polygon, Vec3 start, Vec3 end, WorkBudget& work) {
    Clip result;
    for (std::size_t index = 0; index < polygon.corners.size(); ++index) {
        charge(work);
        const auto [a, b] = polygon.edge(index);
        const auto first = side(a, b, start) * polygon.winding;
        const auto last = side(a, b, end) * polygon.winding;
        if (first < 0 && last < 0)
            return {};
        if ((first < 0) == (last < 0))
            continue;
        const auto span = first - last;
        if (!std::isfinite(span))
            throw Failure{MovementStatus::numericRange};
        const auto crossing = first / span;
        if (last >= 0) {
            result.begin = std::max(result.begin, crossing);
        } else if (crossing < result.end) {
            result.end = crossing;
            result.exitEdge = index;
            result.ambiguous = false;
        } else if (crossing == result.end) {
            result.ambiguous = true;
        }
    }
    return result.begin <= result.end ? std::optional{result} : std::nullopt;
}

bool reciprocal(const Cell& next, std::size_t prior, Vec3 a, Vec3 b, WorkBudget& work) {
    for (std::size_t index = 0; index < next.corners.size(); ++index) {
        charge(work);
        const auto [from, to] = next.edge(index);
        if (next.corners[index].neighbor == prior && from == b && to == a)
            return true;
    }
    return false;
}
}

GroundCorridor::GroundCorridor(const GroundMesh& mesh, WorkContext& context)
    : mesh_(mesh), context_(context), portals_(&context.memory), visited_(&context.memory) {}

MovementStatus GroundCorridor::trace(std::span<const PreparedMovementPhase> phases,
                                     double projection) {
    portals_.clear();
    visited_.clear();
    try {
        const auto frame = mesh_.frame();
        const auto start = frame.toLocal(phases.front().candidate.request().initial.position);
        if (!start)
            return MovementStatus::numericRange;
        auto current = locate(mesh_, *start, projection, context_.work);
        if (!current || !convex(current->polygon, context_.work))
            return MovementStatus::refused;
        visited_.push_back(current->index);
        auto from = *start;
        // S phases, E mesh edge visits for the initial location, K crossings
        // and D maximum visited polygon degree. O(E + (S+K)D + KD² + K log K)
        // work, O(K) reused scratch and no retained mesh copy. Edges, convexity
        // and duplicate detection are charged. Model/body validation is separate.
        for (const auto& phase : phases) {
            charge(context_.work);
            const auto to = frame.toLocal(phase.candidate.request().terminal.position);
            if (!to)
                return MovementStatus::numericRange;
            if (to->y != start->y)
                return MovementStatus::refused;
            long double entered = 0;
            bool crossed = false;
            while (true) {
                const auto part = clip(current->polygon, from, *to, context_.work);
                if (!part || part->begin > entered || part->end < entered)
                    return MovementStatus::refused;
                if (part->end == 1)
                    break;
                if (part->ambiguous || (crossed && part->end <= entered))
                    return MovementStatus::refused;
                const auto neighbor = current->polygon.corners[part->exitEdge].neighbor;
                if (!neighbor || *neighbor == current->index)
                    return MovementStatus::refused;
                const auto next = cell(mesh_, *neighbor, context_.work);
                const auto [a, b] = current->polygon.edge(part->exitEdge);
                if (!next || next->floor != current->polygon.floor || !convex(*next, context_.work)
                    || !reciprocal(*next, current->index, a, b, context_.work))
                    return MovementStatus::refused;
                const auto portal =
                    current->polygon.winding > 0 ? GroundPortal{b, a} : GroundPortal{a, b};
                portals_.push_back(portal);
                visited_.push_back(*neighbor);
                current = LocatedCell{*neighbor, *next, 0, false};
                entered = part->end;
                crossed = true;
            }
            from = *to;
        }
        std::sort(visited_.begin(), visited_.end(), [&](auto a, auto b) {
            charge(context_.work);
            return a < b;
        });
        if (std::adjacent_find(visited_.begin(),
                               visited_.end(),
                               [&](auto a, auto b) {
                                   charge(context_.work);
                                   return a == b;
                               })
            != visited_.end())
            return MovementStatus::refused;
        return MovementStatus::ready;
    } catch (Failure error) {
        return error.status;
    }
}
}
