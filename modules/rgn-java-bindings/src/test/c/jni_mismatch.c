// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "rgn_internal_runtime_NativeLibrary.h"

JNIEXPORT jint JNICALL Java_rgn_internal_runtime_NativeLibrary_jniRevision(JNIEnv* env,
                                                                           jclass type) {
    (void)env;
    (void)type;
    return rgn_internal_runtime_NativeLibrary_JNI_REVISION - 1;
}
