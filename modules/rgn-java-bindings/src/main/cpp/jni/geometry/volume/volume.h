// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/volume.h>
#include <memory>
#include <jni.h>

namespace rgn_java::jni::volume {
struct VolumePeer {
    std::shared_ptr<const rgn::Volume> value;
    bool external{};
    std::size_t declaredExternalBytes{};
};
rgn::VolumeBuildResult buildSparse(JNIEnv&,
                                   rgn::SourceRevision,
                                   jobject domain,
                                   jobject classifier,
                                   rgn::VolumeBuildLimits,
                                   rgn::WorkBudget&,
                                   std::pmr::memory_resource&);
jobject buildVolume(JNIEnv&,
                    rgn::VolumeStatus,
                    std::uint64_t,
                    const rgn::VolumeBuildStatistics&,
                    std::shared_ptr<const rgn::Volume> = {},
                    bool external = false,
                    std::size_t declaredExternalBytes = 0);
}
