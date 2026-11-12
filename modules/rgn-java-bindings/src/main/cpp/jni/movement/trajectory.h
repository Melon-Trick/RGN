// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "context.h"
#include <utility>

namespace rgn_java::jni::movement {
class TrajectoryScope {
public:
    TrajectoryScope(rgn::MovementTrajectory&, const rgn::MovementCandidate&, rgn::WorkContext&);
    ~TrajectoryScope();
    TrajectoryScope(const TrajectoryScope&) = delete;
    TrajectoryScope& operator=(const TrajectoryScope&) = delete;
    static TrajectoryScope& find(JNIEnv&, jlong);
    QueryScope& query() noexcept {
        return query_;
    }
    rgn::SourceRevision source() const noexcept {
        return source_;
    }
    rgn::MovementStatus outcome(rgn::MovementStatus) const noexcept;
    template <class Result, class Operation>
    Result run(Result failure, Operation&& operation) {
        const auto prior = outcome(rgn::MovementStatus::ready);
        if (prior != rgn::MovementStatus::ready) {
            failure.status = prior;
            return failure;
        }
        SuspendedQueryScope suspended(query_);
        auto* previous = std::exchange(active, nullptr);
        struct Restore {
            TrajectoryScope* previous;
            ~Restore() {
                active = previous;
            }
        } restore{previous};
        auto result = operation(trajectory_, query_.context());
        latch(result.status);
        const auto status = outcome(result.status);
        if (status != result.status) {
            failure.status = status;
            return failure;
        }
        return result;
    }

private:
    void latch(rgn::MovementStatus) noexcept;
    static thread_local TrajectoryScope* active;
    QueryScope query_;
    rgn::MovementTrajectory& trajectory_;
    rgn::SourceRevision source_;
    TrajectoryScope* previous_;
    rgn::MovementStatus failure_{rgn::MovementStatus::ready};
};
}
