// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_sequence.h>
#include <rgn/world/ground.h>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace rgn {
namespace smoothingAlgorithms {
inline constexpr std::string_view greedyShortcut = "rgn.greedy-shortcut";
inline constexpr std::string_view catmullRom = "rgn.catmull-rom";
inline constexpr std::string_view gradientDescent = "rgn.gradient-descent";
inline constexpr std::string_view naturalCubic = "rgn.natural-cubic";
inline constexpr std::string_view cubicBSpline = "rgn.cubic-b-spline";
inline constexpr std::string_view adaptiveOptimal = "rgn.auto-optimal";
inline constexpr std::string_view adaptiveComfort = "rgn.auto-comfort";
inline constexpr std::string_view adaptiveBalanced = "rgn.auto-balanced";
inline constexpr std::string_view groundFunnel = "rgn.ground-funnel";
}
enum class SmoothingMode {
    optimal,
    comfortable,
    balanced
};
struct SmoothingGradientSettings {
    // Dimensionless fidelity and projected step. step <= 1/(4 + fidelityWeight).
    double fidelityWeight, step;
    double maximumDisplacement, convergenceDistance; // World length.
    std::size_t maximumIterations;                   // Per eligible window.
};
struct SmoothingNaturalSettings {
    double maximumDisplacement;      // Length of any editable knot's change.
    double maximumAccelerationError; // Length/time^2, realized cubic residual.
};
struct SmoothingSettings {
    std::string strategy;
    std::size_t maximumAttempts, maximumSpan, maximumModels, maximumFixedJunctions,
        maximumScratchBytes, maximumOutputBytes;
    // Set either strategy or chain. A chain requires an explicit pass cap.
    std::vector<std::string> chain{};
    std::size_t maximumPasses{};
    std::optional<SmoothingGradientSettings> gradient{};
    std::optional<SmoothingNaturalSettings> natural{};

    [[nodiscard]] std::span<const std::string> strategies() const noexcept {
        return chain.empty() ? std::span(&strategy, 1) : std::span(chain);
    }
};
bool validSmoothingSettings(const SmoothingSettings&) noexcept;
bool smoothingKeysFit(const SmoothingSettings&, std::size_t maximum) noexcept;
// Trusted HOST permission, not an untrusted request adding physical capabilities.
// Listed models may replace repeated traversal phases without hidden intermediate
// events. Model identity is the object, not a behavior name or coincident revision.
// fixedJunctions are strictly increasing boundaries in [1, input.phases().size()).
// input binds these ordinal boundaries to ONE exact sequence revision. Reusing
// permissions after replanning requires an explicit new binding, not old indices.
// All inputs/configuration are immutable and borrowed through prepare only.
struct SmoothingPermissions {
    SmoothingPermissions(SourceRevision revision,
                         std::span<const std::shared_ptr<const MovementModel>> models,
                         std::span<const std::size_t> fixed,
                         SourceRevision input,
                         bool reshape = false) noexcept
        : revision(revision), models(models), fixedJunctions(fixed), input(input),
          allowReshape(reshape) {}
    SourceRevision revision;
    std::span<const std::shared_ptr<const MovementModel>> models;
    std::span<const std::size_t> fixedJunctions;
    SourceRevision input;
    // Explicit host consent to edit inner kinematics and timing on listed models.
    bool allowReshape;
    // Synchronous borrow of the active Ground mesh and its projection allowance.
    std::optional<GroundCorridorSurface> ground{};
};
struct SmoothingTrial {
    MovementStatus status;
    bool accepted;
};
struct SmoothingKnot {
    Vec3 position, velocity; // World length and length/time.
    double time;             // Sequence-local time, in the same units as phase.end.
};
// Constraints on the realized cubic reference, not only proposed knots.
// The finite nonnegative allowance is an acceleration norm in length/time^2.
struct SmoothingCurveConstraints {
    double maximumAccelerationError;
    bool zeroBoundaryAcceleration;
};
// Strategy selects trials; the shared service owns eligibility, physical
// preparation, exact objective checks, atomic buffers and publication. Shortcut
// ranges start at position() and have an EXCLUSIVE end. keep() advances one phase.
// Every successful strategy must cover the whole input. No effects/retained
// references/reentrancy; use cumulative credits and callback-local scratch.
class SmoothingPass {
public:
    virtual ~SmoothingPass() = default;
    virtual std::span<const PreparedMovementPhase> phases() const noexcept = 0;
    virtual std::size_t position() const noexcept = 0;
    virtual std::size_t windowEnd() const noexcept = 0;
    virtual std::size_t attemptsRemaining() const noexcept = 0;
    virtual const SmoothingSettings& settings() const noexcept = 0;
    virtual SmoothingTrial shortcut(std::size_t exclusiveEnd) = 0;
    virtual bool reshapingAllowed() const noexcept = 0;
    // Propose one replacement for each internal boundary of a consecutive
    // run. The run spans knots.size()+1 existing phases from position().
    // The outer times/states, model, support and host state remain fixed.
    // A rejected proposal leaves the cursor and all selected phases intact.
    virtual SmoothingTrial reshape(std::span<const SmoothingKnot> knots) = 0;
    // Optional stronger trial: preserve the same outer states/times and require
    // the realized references to satisfy the curve constraints. A legacy pass
    // cannot claim these guarantees from knots or endpoint samples alone.
    virtual SmoothingTrial reshape(std::span<const SmoothingKnot>, SmoothingCurveConstraints) {
        return {MovementStatus::unsupported, false};
    }
    virtual MovementStatus keep() = 0;
    // Compare the trials at the current cursor with the unchanged suffix of
    // this window. Use exact cost and prefer fewer phases on a tie.
    virtual SmoothingTrial bestShortcut() {
        return {MovementStatus::unsupported, false};
    }
    virtual std::optional<GroundCorridorSurface> groundSurface() const noexcept {
        return {};
    }
    // Replace a contiguous run by at most the same number of straight phases.
    // Knots are internal, in time order. The input end is exclusive.
    virtual SmoothingTrial reshapeStraight(std::size_t, std::span<const SmoothingKnot>) {
        return {MovementStatus::unsupported, false};
    }
};
using SmoothingFunction = std::function<MovementStatus(SmoothingPass&, WorkContext&)>;
struct SmoothingStatistics {
    std::uint64_t work{};
    std::size_t attempts{}, shortcuts{}, peakScratchBytes{};
    bool attemptLimited{};
    std::size_t completedPasses{};
    std::size_t reshapes{}, rejectedReshapes{};
    // Output sequence only. The input already belongs to the caller and remains
    // live during preparation. Added output has its own explicit byte cap; these
    // snapshots are not summed RSS/config/registry/allocator metadata.
    MovementSequenceStatistics sequence{};
};
struct SmoothingReport {
    MovementStatus status{MovementStatus::invalidSettings};
    MovementRefusal refusal{MovementRefusal::none};
    SourceRevision input{}, output{}, permissions{};
    std::optional<SourceRevision> configuration;
    double inputCost{}, outputCost{};
    bool changed{};
    SmoothingStatistics statistics{};
};
struct SmoothingPreparation {
    SmoothingReport report;
    std::unique_ptr<MovementSequence> sequence;
};
// Local owner-thread registry, immutable closures and serialized non-reentrant
// calls. No key replacement, agent history, geometry copy, IO or new authority.
// Registered keys/closures are setup storage outside per-call quotas. Strategies
// propose shortcuts or changes to internal knots, both physically prepared.
// Input sequence/world/queries and PMR outlive the call; returned model/program
// data and PMR outlive the result and execution. Pass queries iff input has their
// revision; output retains that dependency. Output revision differs from input.
// Attempts and work are cumulative across passes. Intermediate retained data
// counts against scratch; final retained data uses the output cap. Protected
// junctions are remapped between private passes. A pass may keep phases when
// the attempt cap is reached. Work/memory/fault exhaustion publishes nothing.
class SmoothingRegistry {
public:
    SmoothingRegistry();
    SmoothingRegistry(const SmoothingRegistry&) = delete;
    SmoothingRegistry& operator=(const SmoothingRegistry&) = delete;
    bool add(std::string, SmoothingFunction);
    SmoothingPreparation prepare(const MovementSequence&,
                                 SmoothingPermissions,
                                 const SmoothingSettings&,
                                 MovementWorld&,
                                 MovementEndpointQueries*,
                                 MovementChecks,
                                 MovementSequenceLimits,
                                 SourceRevision,
                                 WorkBudget&,
                                 std::pmr::memory_resource&) const;

private:
    std::map<std::string, SmoothingFunction, std::less<>> functions_;
    mutable bool busy_{};
    mutable MovementStatus fault_{MovementStatus::ready};
};
} // namespace rgn
