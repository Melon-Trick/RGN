// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "detail/dispatch.h"
#include "world_capabilities.h"
#include "metadata.h"
#include <rgn/planning/movement_route.h>

namespace rgn_java::jni::movement {
class World final {
public:
    World(JNIEnv&, jobject);
    ~World();
    rgn::MovementWorld& value() const noexcept {
        return *value_;
    }
    static std::size_t controlBytes() noexcept;
    static std::size_t metadataBytes() noexcept;
    WorldCapabilities* capabilities() noexcept {
        return capabilities_ ? &*capabilities_ : nullptr;
    }
    rgn::MovementStatus accept(rgn::MovementStatus status) {
        latch(status);
        return outcome(status);
    }
    rgn::MovementBodyCheck accept(rgn::MovementBodyCheck result) {
        lastCheck_ = result;
        result.status = accept(result.status);
        return result;
    }
    rgn::SourceRevision revision() const noexcept;
    rgn::Vec3 gravity() const noexcept;
    bool samplesPose() const noexcept {
        return pose_.has_value();
    }
    rgn::MovementPoseSample
    samplePose(rgn::SourceRevision, const rgn::MovementRequest&, double, rgn::WorkContext&);
    rgn::MovementBodyCheck
    validate(const rgn::MovementCandidate&, rgn::MovementTrajectory&, rgn::WorkContext&);
    rgn::MovementRouteClearance
    clearance(const rgn::MovementCandidate&, rgn::MovementTrajectory&, rgn::WorkContext&);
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
    mutable MetadataFields fields_;
    std::optional<GlobalReference> pose_;
    std::optional<GlobalReference> clearance_;
    jmethodID metadata_{}, sample_{}, validate_{}, measure_{};
    mutable rgn::MovementStatus failure_{rgn::MovementStatus::ready};
    std::optional<rgn::MovementBodyCheck> lastCheck_;
    std::optional<WorldCapabilities> capabilities_;
    // Adapter first at destruction, while all referenced dispatch/resources live.
    std::unique_ptr<rgn::MovementWorld> value_;
};
std::shared_ptr<rgn::MovementWorld> shareWorld(const std::shared_ptr<World>&);
}
