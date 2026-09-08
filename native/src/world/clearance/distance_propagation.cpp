// SPDX-FileCopyrightText: 2011-2012 C. Sprunk, B. Lau, W. Burgard,
// University of Freiburg
// SPDX-License-Identifier: BSD-3-Clause
// Substantially modified by BeyondTheStars contributors in 2026.

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/clearance/distance_propagation.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

namespace beyond_the_stars::clearance_detail {
namespace {

template <typename T, std::size_t PageSize>
class CopyOnWritePagedArray final {
public:
    void resize(std::size_t size, const T& initial = T{}) {
        size_ = size;
        pages_.clear();
        pages_.reserve((size + PageSize - 1) / PageSize);
        for (std::size_t offset = 0; offset < size; offset += PageSize)
            pages_.push_back(std::make_shared<Page>(initial));
    }

    [[nodiscard]] const T& read(std::size_t index) const noexcept {
        return pages_[index / PageSize]->values[index % PageSize];
    }

    [[nodiscard]] T& write(std::size_t index) {
        auto& page = pages_[index / PageSize];
        if (page.use_count() != 1)
            page = std::make_shared<Page>(*page);
        return page->values[index % PageSize];
    }

private:
    struct Page {
        explicit Page(const T& initial) {
            values.fill(initial);
        }
        std::array<T, PageSize> values;
    };

    std::vector<std::shared_ptr<Page>> pages_;
    std::size_t size_{};
};

constexpr Int3 invalidCoordinate{std::numeric_limits<std::int32_t>::max(),
                                 std::numeric_limits<std::int32_t>::max(),
                                 std::numeric_limits<std::int32_t>::max()};

bool validCoordinate(Int3 coordinate) noexcept {
    return coordinate != invalidCoordinate;
}

std::int64_t axisSurfaceDistanceSquared4(std::int32_t delta) noexcept {
    const auto magnitude = std::abs(static_cast<std::int64_t>(delta));
    if (magnitude == 0)
        return 0;
    const std::int64_t doubledSurfaceDistance = magnitude * 2 - 1;
    return doubledSurfaceDistance * doubledSurfaceDistance;
}

std::int64_t surfaceDistanceSquared4(Int3 coordinate, Int3 obstacle) noexcept {
    return axisSurfaceDistanceSquared4(coordinate.x - obstacle.x)
           + axisSurfaceDistanceSquared4(coordinate.y - obstacle.y)
           + axisSurfaceDistanceSquared4(coordinate.z - obstacle.z);
}

} // namespace

struct DistancePropagation::Implementation {
    struct Cell {
        Int3 closest{invalidCoordinate};
        std::int64_t distanceSquared4{};
        std::int64_t queuedPriority{std::numeric_limits<std::int64_t>::max()};
        bool needsRaise{};
    };

    struct QueueEntry {
        std::int64_t priority{};
        Int3 coordinate{};

        [[nodiscard]] bool operator>(const QueueEntry& other) const noexcept {
            return priority > other.priority;
        }
    };

    Implementation(Int3 requestedDimensions, float maximumDistanceInVoxels)
        : dimensions(requestedDimensions) {
        if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)
            return;
        if (!std::isfinite(maximumDistanceInVoxels) || maximumDistanceInVoxels <= 0.0F)
            return;
        const auto count = static_cast<std::uint64_t>(dimensions.x)
                           * static_cast<std::uint64_t>(dimensions.y)
                           * static_cast<std::uint64_t>(dimensions.z);
        if (count > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
            return;
        const double doubledDistance =
            std::ceil(static_cast<double>(maximumDistanceInVoxels) * 2.0);
        if (doubledDistance > static_cast<double>(std::numeric_limits<std::int32_t>::max()))
            return;
        const auto doubled = static_cast<std::int64_t>(doubledDistance);
        maximumDistanceSquared4 = doubled * doubled;
        Cell initialCell;
        initialCell.distanceSquared4 = maximumDistanceSquared4;
        cells.resize(static_cast<std::size_t>(count), initialCell);
        occupiedCells.resize(static_cast<std::size_t>(count), std::uint8_t{});
        initialized = true;
    }

    [[nodiscard]] bool contains(Int3 coordinate) const noexcept {
        return coordinate.x >= 0 && coordinate.y >= 0 && coordinate.z >= 0
               && coordinate.x < dimensions.x && coordinate.y < dimensions.y
               && coordinate.z < dimensions.z;
    }

    [[nodiscard]] std::size_t index(Int3 coordinate) const noexcept {
        return static_cast<std::size_t>(coordinate.x)
               + static_cast<std::size_t>(dimensions.x)
                     * (static_cast<std::size_t>(coordinate.y)
                        + static_cast<std::size_t>(dimensions.y)
                              * static_cast<std::size_t>(coordinate.z));
    }

    [[nodiscard]] bool sourceOccupied(Int3 coordinate) const noexcept {
        return contains(coordinate) && occupiedCells.read(index(coordinate)) != 0;
    }

    void push(std::int64_t priority, Int3 coordinate) {
        const std::size_t cellIndex = index(coordinate);
        if (priority >= cells.read(cellIndex).queuedPriority)
            return;
        cells.write(cellIndex).queuedPriority = priority;
        open.push({priority, coordinate});
    }

    [[nodiscard]] QueueEntry pop() {
        const QueueEntry result = open.top();
        open.pop();
        return result;
    }

    template <typename Visitor>
    void forEachNeighbour(Int3 coordinate, Visitor&& visitor) {
        for (std::int32_t z = -1; z <= 1; ++z)
            for (std::int32_t y = -1; y <= 1; ++y)
                for (std::int32_t x = -1; x <= 1; ++x) {
                    if (x == 0 && y == 0 && z == 0)
                        continue;
                    const Int3 neighbour = coordinate + Int3{x, y, z};
                    if (contains(neighbour))
                        visitor(neighbour);
                }
    }

    void raise(Int3 coordinate) {
        Cell& cell = cells.write(index(coordinate));
        forEachNeighbour(coordinate, [&](Int3 neighbour) {
            const std::size_t neighbourIndex = index(neighbour);
            const Cell candidate = cells.read(neighbourIndex);
            if (!validCoordinate(candidate.closest) || candidate.needsRaise)
                return;
            if (!sourceOccupied(candidate.closest)) {
                const std::int64_t oldDistance = candidate.distanceSquared4;
                Cell& changed = cells.write(neighbourIndex);
                changed.closest = invalidCoordinate;
                changed.distanceSquared4 = maximumDistanceSquared4;
                changed.needsRaise = true;
                push(oldDistance, neighbour);
            } else {
                push(candidate.distanceSquared4, neighbour);
            }
        });
        cell.needsRaise = false;
    }

    void lower(Int3 coordinate) {
        const Cell source = cells.read(index(coordinate));
        if (!validCoordinate(source.closest) || !sourceOccupied(source.closest))
            return;
        forEachNeighbour(coordinate, [&](Int3 neighbour) {
            // Inspect first: requesting mutable access clones a shared page even when this
            // neighbour cannot improve. Only accepted updates may detach transactional storage.
            const std::size_t neighbourIndex = index(neighbour);
            const Cell& candidate = cells.read(neighbourIndex);
            if (candidate.needsRaise)
                return;
            const std::int64_t distance = surfaceDistanceSquared4(neighbour, source.closest);
            if (distance >= candidate.distanceSquared4)
                return;
            Cell& changed = cells.write(neighbourIndex);
            changed.closest = source.closest;
            changed.distanceSquared4 = distance;
            push(distance, neighbour);
        });
    }

    Int3 dimensions{};
    std::int64_t maximumDistanceSquared4{};
    CopyOnWritePagedArray<Cell, 1'024> cells;
    CopyOnWritePagedArray<std::uint8_t, 4'096> occupiedCells;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<>> open;
    std::size_t lastWorkItemCount{};
    bool initialized{};
};

DistancePropagation::DistancePropagation(Int3 dimensions, float maximumDistanceInVoxels)
    : implementation_(std::make_unique<Implementation>(dimensions, maximumDistanceInVoxels)) {}

DistancePropagation::~DistancePropagation() = default;
DistancePropagation::DistancePropagation(const DistancePropagation& other)
    : implementation_(other.implementation_
                          ? std::make_unique<Implementation>(*other.implementation_)
                          : nullptr) {}
DistancePropagation& DistancePropagation::operator=(const DistancePropagation& other) {
    if (this == &other)
        return *this;
    auto replacement =
        other.implementation_ ? std::make_unique<Implementation>(*other.implementation_) : nullptr;
    implementation_ = std::move(replacement);
    return *this;
}
DistancePropagation::DistancePropagation(DistancePropagation&&) noexcept = default;
DistancePropagation& DistancePropagation::operator=(DistancePropagation&&) noexcept = default;

bool DistancePropagation::valid() const noexcept {
    return implementation_ && implementation_->initialized;
}

Int3 DistancePropagation::dimensions() const noexcept {
    return valid() ? implementation_->dimensions : Int3{};
}

bool DistancePropagation::setOccupied(Int3 coordinate, bool occupied) {
    if (!valid() || !implementation_->contains(coordinate))
        return false;
    const std::size_t index = implementation_->index(coordinate);
    if ((implementation_->occupiedCells.read(index) != 0) == occupied)
        return false;
    implementation_->occupiedCells.write(index) = static_cast<std::uint8_t>(occupied);
    Implementation::Cell& cell = implementation_->cells.write(index);
    if (occupied) {
        cell.closest = coordinate;
        cell.distanceSquared4 = 0;
        cell.needsRaise = false;
    } else {
        cell.closest = invalidCoordinate;
        cell.distanceSquared4 = implementation_->maximumDistanceSquared4;
        cell.needsRaise = true;
    }
    implementation_->push(0, coordinate);
    return true;
}

void DistancePropagation::update() {
    if (!valid())
        return;
    implementation_->lastWorkItemCount = 0;
    while (!implementation_->open.empty()) {
        const Implementation::QueueEntry entry = implementation_->pop();
        const Int3 coordinate = entry.coordinate;
        const auto cellIndex = implementation_->index(coordinate);
        if (entry.priority != implementation_->cells.read(cellIndex).queuedPriority)
            continue;
        Implementation::Cell& cell = implementation_->cells.write(cellIndex);
        cell.queuedPriority = std::numeric_limits<std::int64_t>::max();
        ++implementation_->lastWorkItemCount;
        if (cell.needsRaise)
            implementation_->raise(coordinate);
        else
            implementation_->lower(coordinate);
    }
}

bool DistancePropagation::occupied(Int3 coordinate) const noexcept {
    return valid() && implementation_->contains(coordinate)
           && implementation_->occupiedCells.read(implementation_->index(coordinate)) != 0;
}

float DistancePropagation::distanceInVoxels(Int3 coordinate) const noexcept {
    if (!valid() || !implementation_->contains(coordinate))
        return std::numeric_limits<float>::infinity();
    const auto& cell = implementation_->cells.read(implementation_->index(coordinate));
    if (!validCoordinate(cell.closest))
        return std::numeric_limits<float>::infinity();
    return static_cast<float>(std::sqrt(static_cast<double>(cell.distanceSquared4))) * 0.5F;
}

std::optional<Int3> DistancePropagation::closestObstacle(Int3 coordinate) const noexcept {
    if (!valid() || !implementation_->contains(coordinate))
        return std::nullopt;
    const Int3 result = implementation_->cells.read(implementation_->index(coordinate)).closest;
    return validCoordinate(result) ? std::optional<Int3>{result} : std::nullopt;
}

std::size_t DistancePropagation::lastUpdateWorkItemCount() const noexcept {
    return valid() ? implementation_->lastWorkItemCount : 0;
}

} // namespace beyond_the_stars::clearance_detail
