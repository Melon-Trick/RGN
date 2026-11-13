// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/query_context.h"
#include <rgn/movement/movement.h>

namespace rgn_java::jni::movement {
rgn::MovementStatus resourceStatus(ResourceFailure) noexcept;
// Stack-borrowed candidate/world during one synchronous model callback. No
// registry, retained world or new grant. QueryScope supplies the checked token.
class ModelScope {
public:
    ModelScope(rgn::WorkContext&,
               rgn::MovementWorld*,
               const rgn::MovementCandidate*,
               const rgn::MovementModel* = nullptr);
    ~ModelScope();
    ModelScope(const ModelScope&) = delete;
    ModelScope& operator=(const ModelScope&) = delete;
    static ModelScope& find(JNIEnv&, jlong);
    QueryScope& query() noexcept {
        return query_;
    }
    rgn::MovementStatus outcome(rgn::MovementStatus) const noexcept;
    rgn::MovementStatus inspect(rgn::SourceRevision&, rgn::Vec3&) noexcept;
    rgn::MovementPoseSample pose(double) noexcept;
    const rgn::MovementModel& selectedModel() const;
    rgn::MovementPrediction predict(const rgn::MovementRequest&, rgn::Vec3);

private:
    void latch(rgn::MovementStatus) noexcept;
    QueryScope query_;
    rgn::MovementWorld* world_;
    const rgn::MovementCandidate* candidate_;
    const rgn::MovementModel* model_;
    ModelScope* previous_;
    rgn::MovementStatus failure_{rgn::MovementStatus::ready};
};
}
