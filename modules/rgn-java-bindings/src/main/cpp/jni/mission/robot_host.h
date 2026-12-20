// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../movement/world.h"
#include "../navigation/detail/memory.h"
#include "../navigation/following/detail/input.h"
#include "../support/callback_dispatch.h"
#include <rgn/mission/robot.h>
#include <rgn/mission/robot_regional.h>

namespace rgn_java::jni::mission {
std::optional<rgn::NavigationStopConnector> readConnector(JNIEnv&, Record&, rgn::WorkContext&);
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
    void requestRegion(const rgn::RobotRegionalDemand&, rgn::WorkContext&) override;
    bool permitRegional(const rgn::RobotRegionalHandoff&,
                        rgn::RobotRegionalPermit&,
                        rgn::WorkContext&) override;
    bool restartRegional(const rgn::RobotRegionalRestartKey&,
                         const rgn::MovementObservation&,
                         rgn::RobotRegionalRestart&,
                         rgn::WorkContext&) override;
    rgn::RobotFollowingInput resolveFollowing(const rgn::MissionActionOrder&,
                                              const rgn::MovementSequence&,
                                              rgn::WorkContext&) override;

private:
    std::shared_ptr<const rgn::RobotRegionalRoute>
    regionalRoute(JNIEnv&, jobject, rgn::MovementBody, const rgn::MovementWorld&);
    const std::size_t maximumBytes_;
    navigation::OwnerMemory transport_;
    std::optional<rgn::NavigationConfiguration> configuration_;
    CallbackDispatch dispatch_;
    jmethodID read_, navigation_, following_;
    jmethodID demand_{}, permit_{}, restart_{};
    std::weak_ptr<movement::World> live_, snapshot_;
    std::optional<navigation::following::Input> prepared_;
};
}
