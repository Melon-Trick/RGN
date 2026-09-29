#include <beyond_the_stars/motion/avoidance/intents/intent_preparation.h>
#include <beyond_the_stars/motion/avoidance/prepared_avoidance_intents.h>

#include <cassert>
#include <memory>
#include <optional>
#include <utility>

#include "beyond_the_stars/motion/avoidance/physical_avoidance_intents.h"
#include "beyond_the_stars/motion/intent/steering_agents.h"
namespace beyond_the_stars {
PreparedAvoidanceIntents::PreparedAvoidanceIntents(
    std::shared_ptr<avoidance_detail::IntentPreparation> work)
    : work_(std::move(work)) {}
PreparedAvoidanceIntents::~PreparedAvoidanceIntents() {
    assert(canRelease() && "owner must retire execution before destroying captured work");
}
bool PreparedAvoidanceIntents::ready() const noexcept {
    return work_ && work_->ready();
}
bool PreparedAvoidanceIntents::canRelease() const noexcept {
    return !work_ || work_->releasable();
}
std::optional<AvoidanceIntentResult> PreparedAvoidanceIntents::diagnostic() const noexcept {
    return work_ ? work_->diagnostic() : std::nullopt;
}
void PreparedAvoidanceIntents::execute() {
    if (work_)
        avoidance_detail::executeIntentPreparation(*work_);
}
IPhysicalAvoidancePreparation* queryPhysicalAvoidancePreparation(ISteeringAgents& agents) noexcept {
    return dynamic_cast<IPhysicalAvoidancePreparation*>(&agents);
}
IPhysicalAvoidanceStep* queryPhysicalAvoidanceStep(ISteeringAgents& agents) noexcept {
    return dynamic_cast<IPhysicalAvoidanceStep*>(&agents);
}
} // namespace beyond_the_stars
