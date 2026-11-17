// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_registry.h>
#include <rgn/planning/incremental_search.h>
#include <jni.h>

namespace rgn_java::jni::navigation {
namespace factory {
struct RegistryState;
}
struct RegistryPeer {
    std::shared_ptr<const rgn::SearchRegistry> search;
    std::shared_ptr<const rgn::IncrementalSearchRegistry> repair;
    std::shared_ptr<factory::RegistryState> mutableState;
};
// Captured roles, not another mutable registry root or a map copy.
struct RegistrySelection {
    std::shared_ptr<const rgn::SearchRegistry> search;
    std::shared_ptr<const rgn::IncrementalSearchRegistry> repair;
};
std::size_t completeRegistrySelection(RegistrySelection&);
std::shared_ptr<const rgn::SearchRegistry> captureStaticRegistry(JNIEnv&, jobject);
}
