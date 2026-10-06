#pragma once
#include <algorithm>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <vector>

namespace rgn::framework_detail {
/// A rectangular assignment needs one distinct column per row. The extra
/// sentinel column/row must fit before any allocation or index arithmetic.
class LinearAssignmentExtent {
    std::size_t rows_, columns_;
    LinearAssignmentExtent(std::size_t rows, std::size_t columns) noexcept
        : rows_(rows), columns_(columns) {}

public:
    static std::optional<LinearAssignmentExtent> admit(std::size_t rows,
                                                       std::size_t columns) noexcept {
        if (rows > columns || columns == std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        return LinearAssignmentExtent(rows, columns);
    }
    std::size_t rows() const noexcept {
        return rows_;
    }
    std::size_t columns() const noexcept {
        return columns_;
    }
};

/// Query-local zero-initialized storage, six allocations in historical order.
/// Allocator ownership stays with the caller; a PMR caller accounts all scratch.
/// No cost matrix or host callback is retained. Do not resize during a solve.
template <class Allocator = std::allocator<std::byte>>
struct LinearAssignmentWorkspace {
    template <class T>
    using Rebind = typename std::allocator_traits<Allocator>::template rebind_alloc<T>;
    const LinearAssignmentExtent extent;
    std::vector<double, Rebind<double>> u, v, minimum;
    std::vector<std::size_t, Rebind<std::size_t>> owner, previous;
    std::vector<bool, Rebind<bool>> used;

    explicit LinearAssignmentWorkspace(LinearAssignmentExtent size, const Allocator& allocator = {})
        : extent(size), u(size.rows() + 1, 0., Rebind<double>(allocator)),
          v(size.columns() + 1, 0., Rebind<double>(allocator)),
          minimum(size.columns() + 1, 0., Rebind<double>(allocator)),
          owner(size.columns() + 1, 0, Rebind<std::size_t>(allocator)),
          previous(size.columns() + 1, 0, Rebind<std::size_t>(allocator)),
          used(size.columns() + 1, false, Rebind<bool>(allocator)) {}

    void resetSearch() {
        std::fill(minimum.begin(), minimum.end(), std::numeric_limits<double>::infinity());
        std::fill(used.begin(), used.end(), false);
    }
};
} // namespace rgn::framework_detail
