// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include "rgn_internal_runtime_NativeLibrary.h"
/* Test-only incompatible layout generation: no navigation entry point. */
uint32_t rgnAbiVersion(void) {
    return rgnAbiCurrent - 1;
}
JNIEXPORT jint JNICALL Java_rgn_internal_runtime_NativeLibrary_jniRevision(JNIEnv* env,
                                                                           jclass type) {
    (void)env;
    (void)type;
    return rgn_internal_runtime_NativeLibrary_JNI_REVISION - 1;
}
JNIEXPORT jint JNICALL Java_rgn_internal_runtime_NativeLibrary_abiVersion(JNIEnv* env,
                                                                          jclass type) {
    (void)type;
    /* Rejection must happen before even the C compatibility query. */
    jclass error = (*env)->FindClass(env, "java/lang/AssertionError");
    if (error) {
        (*env)->ThrowNew(env, error, "Incompatible JNI reached the C ABI query");
        (*env)->DeleteLocalRef(env, error);
    }
    return 0;
}
