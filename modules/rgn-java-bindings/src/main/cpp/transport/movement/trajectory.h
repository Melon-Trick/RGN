// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../search_query.h"
#include <rgn/movement/movement.h>

namespace rgn_java {
// One stack borrow, shared by ordinary validation and steering. SourceScope
// owns callback-local scratch and the existing work/token failure protocol.
class TrajectoryScope {
public:
    TrajectoryScope(rgn::MovementTrajectory&,
                    const rgn::MovementCandidate&,
                    rgn::SourceRevision,
                    rgn::WorkContext&);
    ~TrajectoryScope();
    TrajectoryScope(const TrajectoryScope&) = delete;
    TrajectoryScope& operator=(const TrajectoryScope&) = delete;
    uint64_t token() const noexcept {
        return callback_.token;
    }
    rgn::MovementStatus outcome(rgn::MovementStatus) const noexcept;
    RgnStatus outcome(RgnStatus) const noexcept;
    static bool busy() noexcept;
    static TrajectoryScope* find(uint64_t) noexcept;
    rgn::MovementTrajectory& trajectory;
    const rgn::SourceRevision source, model;
    const rgn::MovementBody body;
    search_wire::SourceScope& callback() noexcept {
        return callback_;
    }
    void latch(rgn::MovementStatus) noexcept;

private:
    search_wire::SourceScope callback_;
    TrajectoryScope* previous_;
    rgn::MovementStatus failure_{rgn::MovementStatus::ready};
};
}
