// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/dsl/runtime.h>
#include <stdexcept>

namespace rgn::dsl {
LocalHost::LocalHost(std::uint64_t owner,
                     MovementBody body,
                     NavigationProfile profile,
                     NavigationContext world,
                     std::shared_ptr<RobotHost> sensors,
                     MovementCommandTarget& driver,
                     RobotJourneyLimits limits,
                     WorkContext& startup,
                     MissionTime start) noexcept
    : owner_(owner), body_(body), profile_(std::move(profile)), world_(std::move(world)),
      sensors_(std::move(sensors)), driver_(driver), limits_(limits), startup_(startup),
      start_(start) {}

Result<Runtime> RuntimeBuilder::build() const noexcept {
    if (!host_ || !host_->sensors_ || !host_->owner_ || !host_->body_.value)
        return DecisionStatus::invalidInput;
    return Runtime(*host_);
}

Result<Robot> RobotBuilder::build() const noexcept {
    if (body_.value != host_.body().value)
        return DecisionStatus::invalidInput;
    return Robot(host_);
}

Result<Trip> Travel::start() const noexcept {
    if (host_.leased_ || host_.journey_ || host_.settled_)
        return DecisionStatus::refused;
    // Reserve before host callbacks. No second open can consume the same
    // mission identity, even if a callback re-enters through another builder.
    host_.leased_ = true;
    auto opened = rgn::RobotBuilder(host_.owner_, host_.body_)
                      .usingProfile(host_.profile_)
                      .in(host_.world_)
                      .host(host_.sensors_)
                      .navigateTo(destination_, host_.limits_, host_.startup_, host_.start_);
    if (!opened.journey) {
        host_.leased_ = false;
        return opened.status;
    }
    host_.journey_.emplace(std::move(*opened.journey));
    return Trip(host_);
}

Result<Trip> LocalHost::recover() noexcept {
    if (leased_ || !journey_)
        return DecisionStatus::refused;
    leased_ = true;
    return Trip(*this);
}

Trip::~Trip() {
    if (!host_)
        return;
    if (host_->journey_->finished()) {
        host_->settled_ = true;
        host_->journey_.reset();
    }
    host_->leased_ = false;
}

RobotJourneyStep Trip::tick(const Frame& frame) noexcept {
    if (!host_)
        return {DecisionStatus::invalidInput, RobotJourneyPhase::failed, {}};
    // O(1) adapter, no copying of the route, no allocation and no second
    // dispatch. Both grants and observation are borrowed for this tick only.
    return host_->journey_->tick(frame.now,
                                 frame.observation,
                                 frame.step,
                                 frame.logic,
                                 host_->driver_,
                                 frame.physical,
                                 frame.avoidance);
}

void Trip::cancel() noexcept {
    if (host_)
        host_->journey_->cancel();
}

const RobotJourney& Trip::journey() const {
    if (!host_)
        throw std::logic_error("moved trip");
    return *host_->journey_;
}
}
