// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include <memory_resource>
#include <vector>

namespace rgn_java::jni::navigation::detail {
struct PermissionRefusal {
    rgn::NavigationIssue issue;
    rgn::MovementStatus detail;
};
struct ModelPermissions {
    explicit ModelPermissions(std::pmr::memory_resource& memory)
        : models(&memory), fixed(&memory) {}
    std::pmr::vector<std::shared_ptr<const rgn::MovementModel>> models;
    std::pmr::vector<std::size_t> fixed;
};
ModelPermissions readPermissions(JNIEnv&,
                                 const rgn::MovementSequence&,
                                 jobject models,
                                 jobject fixed,
                                 std::size_t maximumModels,
                                 std::size_t maximumFixed,
                                 rgn::WorkBudget&,
                                 std::pmr::memory_resource&,
                                 std::span<const rgn::MovementSourceLink> = {});
}
