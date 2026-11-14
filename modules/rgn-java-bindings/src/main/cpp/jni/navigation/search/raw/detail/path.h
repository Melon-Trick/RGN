// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../query.h"
namespace rgn_java::jni::navigation::raw::detail {
// Synchronous loan under the caller's existing Call + NativeOwner scope.
// No state/grant/owner is copied or renewed. Do not retain pointers or the
// borrowed failure reference after returning from that call.
struct StaticPath {
    rgn::SearchQuery* query;
    rgn::WorkBudget* work;
    rgn::SearchReport report;
    jobject failure;
    bool sourceMatches;
};
StaticPath path(Handle, jobject source);
}
