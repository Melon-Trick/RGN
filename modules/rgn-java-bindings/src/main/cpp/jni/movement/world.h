// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "detail/dispatch.h"

namespace rgn_java::jni::movement {
class World final : public rgn::MovementWorld {
public:
    World(JNIEnv&, jobject);
    rgn::SourceRevision revision() const noexcept override;
    rgn::Vec3 gravity() const noexcept override;
    rgn::MovementPoseSample samplePose(rgn::SourceRevision,
                                       const rgn::MovementRequest&,
                                       double,
                                       rgn::WorkContext&) override;
    rgn::MovementBodyCheck
    validate(const rgn::MovementCandidate&, rgn::MovementTrajectory&, rgn::WorkContext&) override;
    void reset() noexcept;
    rgn::MovementStatus outcome(rgn::MovementStatus) const noexcept;
    const std::optional<rgn::MovementBodyCheck>& lastCheck() const noexcept {
        return lastCheck_;
    }

private:
    struct Metadata {
        rgn::SourceRevision source;
        rgn::Vec3 gravity;
    };
    std::optional<Metadata> inspect() const noexcept;
    void latch(rgn::MovementStatus) const noexcept;
    detail::Dispatch dispatch_;
    std::optional<GlobalReference> pose_;
    jmethodID metadata_{}, sample_{}, validate_{};
    mutable rgn::MovementStatus failure_{rgn::MovementStatus::ready};
    std::optional<rgn::MovementBodyCheck> lastCheck_;
};
}
