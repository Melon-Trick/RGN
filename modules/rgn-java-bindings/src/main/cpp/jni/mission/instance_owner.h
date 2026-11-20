// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "action_delivery.h"
#include <rgn/mission/action.h>
#include <utility>

namespace rgn_java::jni::mission {
class InstanceOwner {
public:
    explicit InstanceOwner(rgn::MissionInstance instance) : instance_(std::move(instance)) {}

    rgn::MissionInstance& instance() noexcept {
        return instance_;
    }
    ActionDelivery<rgn::MissionActionPoll>& actions() noexcept {
        return actions_;
    }

private:
    rgn::MissionInstance instance_;
    ActionDelivery<rgn::MissionActionPoll> actions_;
};
}
