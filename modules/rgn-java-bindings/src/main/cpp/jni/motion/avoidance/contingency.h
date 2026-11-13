// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/callback_dispatch.h"
#include <rgn/motion/avoidance.h>
#include <memory_resource>
#include <vector>

namespace rgn_java::jni::avoidance {
class Branch final : public rgn::MovementContingency {
public:
    Branch(JNIEnv&, jobject, std::size_t maximumCallbackBytes);
    const rgn::MovementContingencyDescription& description() const noexcept override {
        return description_;
    }
    rgn::MovementBoundsResult bounds(double, double, rgn::WorkContext&) const override;

private:
    const rgn::MovementContingencyDescription description_;
    CallbackDispatch dispatch_;
    const std::size_t maximumCallbackBytes_;
    jmethodID bounds_{};
};
struct Window final : rgn::MovementContingencyWindow {
    Window(rgn::SourceRevision revision, std::pmr::memory_resource& memory)
        : revision_(revision), branches_(&memory) {}
    rgn::SourceRevision revision() const noexcept override {
        return revision_;
    }
    std::size_t size() const noexcept override {
        return branches_.size();
    }
    const rgn::MovementContingency& branch(std::size_t index) const noexcept override {
        return *branches_[index];
    }
    const rgn::SourceRevision revision_;
    std::pmr::vector<const Branch*> branches_;
};
}
