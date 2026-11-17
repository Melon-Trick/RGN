// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <jni.h>

// Loadable JNI fixture with no RGN revision entry point.
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    (void)vm;
    (void)reserved;
    return JNI_VERSION_1_8;
}
