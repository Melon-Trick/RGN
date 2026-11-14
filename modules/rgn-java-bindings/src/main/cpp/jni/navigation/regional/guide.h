// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "topology.h"
#include <rgn/support/quota_resource.h>
#include <vector>
namespace rgn_java::jni::navigation::regional {
struct GuidePeer {
    GuidePeer(JNIEnv& env, jobject source, std::size_t bytes, std::size_t callbackBytes)
        : memory(bytes, *std::pmr::new_delete_resource()), topology(env, source, callbackBytes),
          path(&memory) {}
    rgn::SearchReport report;
    rgn::QuotaResource memory;
    Topology topology;
    std::pmr::vector<rgn::SearchPathStep> path;
};
}
