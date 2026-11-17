// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../navigation/detail/memory.h"
#include "../../navigation/values.h"
#include "../../support/objects.h"
#include <rgn/motion/avoidance.h>

namespace rgn_java::jni::avoidance {
using Kind = rgn::NeighborStatus;
struct SourceState {
    SourceState(std::uint64_t credits, std::size_t bytes) : work(credits), memory(bytes) {}
    rgn::WorkBudget work;
    navigation::OwnerMemory memory;
    // Derived while decoding the immutable source, then unchanged. Empty means
    // empty/mixed worlds; group proofs require an exact single-world epoch.
    std::optional<rgn::SourceRevision> world;
    // Raw native control never escapes alone. Destroy source before its PMR.
    std::shared_ptr<const rgn::NeighborSource> source;
};
struct NeighborsPeer {
    std::shared_ptr<SourceState> state;
};
struct PopulationPeer {
    std::shared_ptr<SourceState> state;
    rgn::AvoidancePopulation value;
};
inline const rgn::AvoidancePopulation& borrowPopulation(JNIEnv& env, jobject owner) {
    return readPeer<PopulationPeer>(
               env, owner, "rgn/internal/jni/motion/avoidance/NativePopulation")
        .value;
}
inline std::shared_ptr<const rgn::NeighborSource>
shareSource(const std::shared_ptr<SourceState>& state) {
    // O(1) alias, no index copy or ownership cycle. All aliases/weak aliases
    // retain SourceState's control; source retires before its upstream memory.
    return {state, state->source.get()};
}
struct Refusal {
    Kind status;
};
struct SnapshotDescription {
    rgn::SourceRevision world;
    rgn::NeighborDescription neighbors;
};
std::size_t amount(jlong);
jobject detail(JNIEnv&, Kind);
jobject publicStatus(JNIEnv&, Kind);
jobject statistics(JNIEnv&, const rgn::NeighborBuildStatistics&);
jobject sourceInfo(JNIEnv&, const SourceState&);
jobject populationInfo(JNIEnv&, const PopulationPeer&);
jobject shareSnapshot(JNIEnv&, const std::shared_ptr<SourceState>&, jlong);
rgn::NeighborDescription readDescription(JNIEnv&, jobject);
jobject description(JNIEnv&, const rgn::NeighborDescription&);
rgn::NeighborObservation readActor(JNIEnv&, jobject);
rgn::NeighborObservation readSnapshotActor(JNIEnv&, jobject);
SnapshotDescription readSnapshotDescription(JNIEnv&, jobject);
rgn::AvoidancePopulationSettings
readSnapshotSettings(JNIEnv&, jobject separation, jobject projection);
jobject actor(JNIEnv&, const rgn::NeighborObservation&);
}
