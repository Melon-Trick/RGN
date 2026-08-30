#pragma once

#include <beyond_the_stars/navigation/registry/navigation_registry_handles.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace beyond_the_stars {

class NavigationPathHeuristicCalculator;
class NavigationPathTraversalCostCalculator;
class NavigationQueryFilter;
class NavigationEventSink;

/// Thread-safe registry of immutable edge/traversal cost policies.
class NavigationCostRegistry final {
public:
    /// Constructs an empty registry and optionally publishes lifecycle events.
    explicit NavigationCostRegistry(std::shared_ptr<NavigationEventSink> events = {});
    ~NavigationCostRegistry();
    NavigationCostRegistry(NavigationCostRegistry&&) noexcept;
    NavigationCostRegistry& operator=(NavigationCostRegistry&&) noexcept;
    NavigationCostRegistry(const NavigationCostRegistry&) = delete;
    NavigationCostRegistry& operator=(const NavigationCostRegistry&) = delete;

    [[nodiscard]] std::optional<NavigationCostHandle>
    registerCost(std::shared_ptr<const NavigationPathTraversalCostCalculator> cost);
    [[nodiscard]] bool unregisterCost(NavigationCostHandle handle);
    [[nodiscard]] std::shared_ptr<const NavigationPathTraversalCostCalculator>
    resolve(NavigationCostHandle handle) const;
    [[nodiscard]] std::size_t size() const;
    void clear();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

/// Thread-safe registry of immutable query-constraint policies.
class NavigationConstraintRegistry final {
public:
    /// Constructs an empty registry and optionally publishes lifecycle events.
    explicit NavigationConstraintRegistry(std::shared_ptr<NavigationEventSink> events = {});
    ~NavigationConstraintRegistry();
    NavigationConstraintRegistry(NavigationConstraintRegistry&&) noexcept;
    NavigationConstraintRegistry& operator=(NavigationConstraintRegistry&&) noexcept;
    NavigationConstraintRegistry(const NavigationConstraintRegistry&) = delete;
    NavigationConstraintRegistry& operator=(const NavigationConstraintRegistry&) = delete;

    [[nodiscard]] std::optional<NavigationConstraintHandle>
    registerConstraint(std::shared_ptr<const NavigationQueryFilter> constraint);
    [[nodiscard]] bool unregisterConstraint(NavigationConstraintHandle handle);
    [[nodiscard]] std::shared_ptr<const NavigationQueryFilter>
    resolve(NavigationConstraintHandle handle) const;
    [[nodiscard]] std::size_t size() const;
    void clear();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

/// Thread-safe registry of immutable search heuristic policies.
class NavigationHeuristicRegistry final {
public:
    /// Constructs an empty registry and optionally publishes lifecycle events.
    explicit NavigationHeuristicRegistry(std::shared_ptr<NavigationEventSink> events = {});
    ~NavigationHeuristicRegistry();
    NavigationHeuristicRegistry(NavigationHeuristicRegistry&&) noexcept;
    NavigationHeuristicRegistry& operator=(NavigationHeuristicRegistry&&) noexcept;
    NavigationHeuristicRegistry(const NavigationHeuristicRegistry&) = delete;
    NavigationHeuristicRegistry& operator=(const NavigationHeuristicRegistry&) = delete;

    [[nodiscard]] std::optional<NavigationHeuristicHandle>
    registerHeuristic(std::shared_ptr<const NavigationPathHeuristicCalculator> heuristic);
    [[nodiscard]] bool unregisterHeuristic(NavigationHeuristicHandle handle);
    [[nodiscard]] std::shared_ptr<const NavigationPathHeuristicCalculator>
    resolve(NavigationHeuristicHandle handle) const;
    [[nodiscard]] std::size_t size() const;
    void clear();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace beyond_the_stars
