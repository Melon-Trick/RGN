#pragma once
#include <beyond_the_stars/planning/coordination/navigation_formation.h>

#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars::formation_detail {
/// Lazy disjoint partitions of the assignment space, solved by the shared matcher.
/// A popped partition is split only if its assignment was not accepted by the consumer.
class Alternatives {
public:
    Alternatives(std::span<const NavigationFormationAgent> agents,
                 NavigationTransform frame,
                 NavigationFormationSettings settings,
                 std::span<const NavigationFormationSlot> slots,
                 std::span<const double> costs);
    [[nodiscard]] NavigationFormationResult next(const QueryControl& control);

private:
    struct Partition {
        std::vector<std::size_t> fixed;
        std::vector<std::pair<std::size_t, std::size_t>> excluded;
        std::vector<std::size_t> solution;
        NavigationFormationResult result;
        std::size_t order{};
    };
    static bool later(const Partition& first, const Partition& second) noexcept;
    void check(const QueryControl& control, std::size_t count = 1);
    void initialize(const QueryControl& control);
    void split(const QueryControl& control);
    void solve(Partition partition, const QueryControl& control);
    void identify(Partition& partition);
    std::vector<NavigationFormationAgent> agents_;
    NavigationTransform frame_;
    NavigationFormationSettings settings_;
    std::vector<NavigationFormationSlot> slots_;
    std::vector<double> costs_, scratch_;
    std::vector<std::size_t> rows_;
    std::vector<Partition> frontier_;
    std::optional<Partition> previous_;
    NavigationFormationResult output_;
    std::size_t evaluations_{}, emitted_{}, sequence_{};
    bool initialized_{}, terminal_{};
};
} // namespace beyond_the_stars::formation_detail
