#pragma once

#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/motion/avoidance/intents/motion_intent_runtime.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/schedule/controller_capture.h>

#include <memory_resource>
#include <optional>
#include <vector>

namespace rgn::avoidance_detail {
/// One retained forecast. Metadata and both sinks use the cache resource. The two
/// explicit leases cover the controller's identifier arrays, whose public containers
/// use their own allocator. The immutable source plan/support are shared inputs.
struct IntentForecastBounds {
    Vec3 minimum{}, maximum{};
    float magnitude{};
};
struct IntentForecast {
    explicit IntentForecast(std::pmr::memory_resource* resource)
        : points(resource), states(resource) {}
    std::uint64_t id{}, revision{};
    bool braking{};
    IntentObservation observation;
    std::shared_ptr<const Path> plan;
    rgn::motion_detail::ControllerCapture capture;
    std::optional<IntentForecastBounds> bounds;
    std::pmr::vector<NavigationTimedPoint> points;
    std::pmr::vector<MovementState> states;
};

/// Resources precede their borrowing containers and survive every deallocation.
/// The outer ledger charges shared allocation ownership, including the owner/control
/// block. maximumBytes additionally caps this owner's payload and all private arrays;
/// allocator metadata and the small ledger implementation are excluded.
struct MotionIntentCache {
    explicit MotionIntentCache(const AvoidanceIntentSettings& settings, float step);
    foundation_detail::OwnedBudgetMemoryResource outer;
    RetainedMemoryBudget local;
    RetainedMemoryBudget::Reservation fixed;
    foundation_detail::BudgetMemoryResource resource;
    std::pmr::vector<IntentForecast> actors;
    std::pmr::vector<Vec3> commands;
    std::size_t maximumAgents{}, maximumSteps{}, maximumChecks{}, cursor{};
    std::size_t retrySteps{}, retryRemaining{};
    std::optional<AvoidanceIntentResult> refusal;
    float timeStep{};
    AvoidanceForecastAlgorithm forecastAlgorithm{};
};

/// Reset trial contents/capture, retaining both PMR vector capacities. Destruction
/// costs are O(P+S+I) upper bounds for P points, S states and I identifiers, plus
/// allocator/last-owner release costs. No allocation or extra retained storage.
void resetIntentForecast(IntentForecast&) noexcept;
/// Seed an empty trial from immutable slot inputs; keeps the destination resource
/// and capacities, resets execution payload, and borrows shared plan/support owners.
void prepareIntentForecastTrial(IntentForecast&, const IntentForecast&) noexcept;

[[nodiscard]] std::array<float, 7> intentKinematicProfile(const NavigationAgentProfile& profile);
/// All source identities are validated and privately captured before this builder runs.
/// Uses the common controller rollout and continuous occupancy oracle, sharing one work
/// budget across all agents. No backend mutation or publication occurs here.
[[nodiscard]] AvoidanceIntentResult forecastIntents(MotionIntentCache& cache,
                                                    std::span<const AvoidanceMotionIntent> sources,
                                                    const AvoidanceIntentSettings& settings);
} // namespace rgn::avoidance_detail
