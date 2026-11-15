// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../navigation/plan/plan.h"

namespace rgn_java::jni::movement {
struct PreparationRefusal {
    rgn::MovementStatus status;
};
// One physical setup, reused by generic and compatibility declaration inputs.
// No Java reference, grant, source or authority is owned by this stack value.
struct SequenceSetup {
    rgn::MovementSequenceRequest request;
    rgn::SourceRevision revision;
    rgn::MovementChecks checks;
    rgn::MovementExecutionSettings execution;
    rgn::MovementSequenceLimits limits;
    std::uint64_t work;
};
struct PreparedSequence {
    rgn::MovementStatus status;
    rgn::MovementRefusal refusal;
    rgn::MovementSequenceStatistics statistics;
};
rgn::MovementExecutionSettings
executionSettings(JNIEnv&, jobject parameters, std::size_t samplingBytes);
SequenceSetup sequenceSetup(JNIEnv&,
                            jobject input,
                            std::size_t checkBytes,
                            rgn::MovementSequenceLimits,
                            std::size_t samplingBytes,
                            std::uint64_t work);
std::unique_ptr<navigation::PlanPeer> sequencePlan(JNIEnv&, jobject world, const SequenceSetup&);
PreparedSequence prepareSequence(navigation::PlanPeer&,
                                 const SequenceSetup&,
                                 std::span<const rgn::MovementPhase>,
                                 std::unique_ptr<rgn::MovementEndpointQueries> = {});
}
