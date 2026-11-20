// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../movement/world.h"
#include "../navigation/detail/memory.h"
#include "../navigation/following/detail/input.h"
#include "../support/callback_dispatch.h"
#include <rgn/mission/robot.h>

namespace rgn_java::jni::mission {
class RobotHost final : public rgn::RobotHost {
public:
    RobotHost(JNIEnv&,
              jobject,
              std::optional<rgn::NavigationConfiguration>,
              std::size_t maximumBytes);
    void begin() noexcept;
    void releaseFollowingInput() noexcept;
    std::shared_ptr<movement::World> liveWorld() const noexcept;
    rgn::ConditionReading
    read(rgn::PredicateId, const rgn::MissionObservationView&, rgn::WorkContext&) override;
    rgn::RobotNavigationInput resolveNavigation(const rgn::MissionActionOrder&,
                                                rgn::MovementBody,
                                                rgn::WorkContext&) override;
    rgn::RobotFollowingInput resolveFollowing(const rgn::MissionActionOrder&,
                                              const rgn::MovementSequence&,
                                              rgn::WorkContext&) override;

private:
    const std::size_t maximumBytes_;
    navigation::OwnerMemory transport_;
    std::optional<rgn::NavigationConfiguration> configuration_;
    CallbackDispatch dispatch_;
    jmethodID read_, navigation_, following_;
    std::weak_ptr<movement::World> live_, snapshot_;
    std::optional<navigation::following::Input> prepared_;
};
}
