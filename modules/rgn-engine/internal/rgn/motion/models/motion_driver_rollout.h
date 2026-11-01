#pragma once

#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>

#include <cstddef>

namespace rgn::motion_detail {

// One validated, synchronous fit borrows these immutable inputs. No implementation
// retains this view or any work reference after a call; caller serializes mutation.
struct MotionDriverRolloutInput {
    const NavigationMotionDriverSettings& settings;
    const NavigationMotionEnvironment& environment;
    const NavigationMotionState& state;
    float deltaTime;
};

struct MotionDriverPrediction {
    NavigationMotionState horizon;
    NavigationMotionStep immediate;
};

enum class MotionDriverProposalStatus {
    unsupported,
    unavailable,
    available
};
struct MotionDriverControlProposal {
    MotionDriverProposalStatus status{MotionDriverProposalStatus::unsupported};
    NavigationMotionControl control;
};

// Calculation boundary owned by Motion's actuator driver, never body authority.
// evaluate starts both branches from input.state: the held-control horizon first,
// then the independent immediate interval. immediate starts from the same source
// for the final selected control. Return complete valid steps or propagate the
// original failure; no partial candidate, retry, credit reset or refund.
// Increment work before every integration, including one that throws/refuses.
// Implementations own any isolated branch state and obey the caller's source,
// concurrency and resource contracts. No live World mutation or global cache.
class IMotionDriverRollout {
public:
    IMotionDriverRollout() = default;
    IMotionDriverRollout(const IMotionDriverRollout&) = default;
    IMotionDriverRollout& operator=(const IMotionDriverRollout&) = default;
    IMotionDriverRollout(IMotionDriverRollout&&) = default;
    IMotionDriverRollout& operator=(IMotionDriverRollout&&) = default;
    virtual ~IMotionDriverRollout() = default;
    [[nodiscard]] virtual bool valid() const noexcept = 0;
    [[nodiscard]] virtual MotionDriverPrediction evaluate(const MotionDriverRolloutInput& input,
                                                          const NavigationMotionControl& control,
                                                          std::size_t& work) const = 0;
    [[nodiscard]] virtual NavigationMotionStep immediate(const MotionDriverRolloutInput& input,
                                                         const NavigationMotionControl& control,
                                                         std::size_t& work) const = 0;
    // Optional bounded calculation from the SAME immutable source, not another
    // fit/rollout or application. No input/work borrow escapes. Unsupported means
    // this provider offers no such capability; unavailable means no representable
    // normalized offer for this source. Available controls are only proposals:
    // the driver must evaluate them through its original native/additional gates.
    // Called at most once after a constrained search refuses, before admission.
    // Exceptions abort with their original type; no retry, credit renewal or
    // implicit movement. Provider declares its own arithmetic/allocation costs;
    // no model integration work is hidden in this calculation boundary.
    [[nodiscard]] virtual MotionDriverControlProposal
    proposeControl(const MotionDriverRolloutInput&) const {
        return {MotionDriverProposalStatus::unsupported, {}};
    }
};

// Existing stateless model adapter; stack-only borrowed model, no retained branch
// or additional model calls. For P horizon steps: evaluate costs P+1 integrations
// and O(1) auxiliary storage; immediate costs one. Model callbacks, allocation,
// failure and destruction retain their original costs. No optimization claimed.
class StatelessMotionDriverRollout final : public IMotionDriverRollout {
public:
    explicit StatelessMotionDriverRollout(const INavigationMotionModel& model) : model_(model) {}
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] MotionDriverPrediction evaluate(const MotionDriverRolloutInput& input,
                                                  const NavigationMotionControl& control,
                                                  std::size_t& work) const override;
    [[nodiscard]] NavigationMotionStep immediate(const MotionDriverRolloutInput& input,
                                                 const NavigationMotionControl& control,
                                                 std::size_t& work) const override;

private:
    [[nodiscard]] NavigationMotionStep advance(const NavigationMotionState& state,
                                               const NavigationMotionControl& control,
                                               const NavigationMotionEnvironment& environment,
                                               float deltaTime,
                                               std::size_t& work) const;
    const INavigationMotionModel& model_;
};

struct MotionDriverTarget;
struct MotionDriverFit;
// Composition supplies a rollout; shared validation/objective/search/work and
// final selection stay in the existing driver. No public ABI or mode is added.
[[nodiscard]] MotionDriverFit driveMotionTarget(const IMotionDriverRollout& rollout,
                                                const NavigationMotionDriverSettings& settings,
                                                const NavigationMotionEnvironment& environment,
                                                const NavigationMotionState& state,
                                                NavigationMotionControl previous,
                                                const MotionDriverTarget& target,
                                                float deltaTime);
} // namespace rgn::motion_detail
