// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "rgn_internal_runtime_NativeLibrary.h"
#include "../../transport/navigation.h"

JNIEXPORT jint JNICALL Java_rgn_internal_runtime_NativeLibrary_jniRevision(JNIEnv*, jclass) {
    return rgn_internal_runtime_NativeLibrary_JNI_REVISION;
}
JNIEXPORT jint JNICALL Java_rgn_internal_runtime_NativeLibrary_abiVersion(JNIEnv*, jclass) {
    return static_cast<jint>(rgnAbiVersion());
}
