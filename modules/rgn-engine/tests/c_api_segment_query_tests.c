#include <rgn/native_api.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "c_api_test_buffer.h"

typedef struct Fixture {
    RgnTrajectorySegmentStatus result;
    unsigned calls, references;
    int omit_result;
} Fixture;
static void RGN_NATIVE_CALL retain(void* value) {
    ++((Fixture*)value)->references;
}
static void RGN_NATIVE_CALL release(void* value) {
    --((Fixture*)value)->references;
}
static RgnNavigationStatus RGN_NATIVE_CALL stamp(void* value, RgnTrajectoryConstraintStamp* out) {
    (void)value;
    *out = (RgnTrajectoryConstraintStamp){1, 17, 3};
    return RGN_NAVIGATION_SUCCESS;
}
static RgnNavigationStatus RGN_NATIVE_CALL contains(void* value, const RgnVec3* p, uint32_t* out) {
    (void)value;
    (void)p;
    *out = 1;
    return RGN_NAVIGATION_SUCCESS;
}
static RgnNavigationStatus RGN_NATIVE_CALL
permits(void* value, const RgnVec3* a, const RgnVec3* b, float radius, uint32_t* out) {
    Fixture* f = (Fixture*)value;
    (void)a;
    (void)b;
    (void)radius;
    ++f->calls;
    *out = f->result == RGN_TRAJECTORY_SEGMENT_PERMITTED;
    return RGN_NAVIGATION_SUCCESS;
}
static RgnNavigationStatus RGN_NATIVE_CALL classify(void* value,
                                                    const RgnVec3* a,
                                                    const RgnVec3* b,
                                                    float radius,
                                                    RgnTrajectorySegmentStatus* out) {
    Fixture* f = (Fixture*)value;
    (void)a;
    (void)b;
    (void)radius;
    ++f->calls;
    if (!f->omit_result)
        *out = f->result;
    return RGN_NAVIGATION_SUCCESS;
}
static int check(int value, const char* message) {
    if (!value)
        fputs(message, stderr);
    return value;
}
int main(void) {
    int ok = 1;
    Fixture f = {RGN_TRAJECTORY_SEGMENT_REJECTED, 0, 0, 0};
    RgnTrajectoryConstraint callbacks = RGN_TRAJECTORY_CONSTRAINT_INIT;
    callbacks.user_data = &f;
    callbacks.stamp = stamp;
    callbacks.contains = contains;
    callbacks.permits_segment = permits;
    RgnRetainedConstraintSettings settings = RGN_RETAINED_CONSTRAINT_SETTINGS_INIT;
    settings.callbacks = &callbacks;
    settings.user_data = &f;
    settings.retain = retain;
    settings.release = release;
    RgnRetainedConstraint* source = NULL;
    RgnVec3 point = {0, 0, 0};
    RgnTrajectorySegmentStatus result = -1;
    ok &= check(rgn_navigation_constraint_create(&settings, &source) == RGN_NAVIGATION_SUCCESS,
                "legacy create\n");
    ok &= check(rgn_navigation_constraint_classify_segment(source, &point, &point, 0, &result)
                        == RGN_NAVIGATION_SUCCESS
                    && result == RGN_TRAJECTORY_SEGMENT_UNCLASSIFIED_REFUSAL,
                "legacy false stays unclassified\n");
    rgn_navigation_constraint_destroy(source);
    source = NULL;
    callbacks.classify_segment = classify;
    ok &= check(rgn_navigation_constraint_create(&settings, &source) == RGN_NAVIGATION_SUCCESS,
                "typed create\n");
    for (int32_t status = RGN_TRAJECTORY_SEGMENT_PERMITTED;
         status <= RGN_TRAJECTORY_SEGMENT_UNCLASSIFIED_REFUSAL;
         ++status) {
        f.result = status;
        ok &= check(rgn_navigation_constraint_classify_segment(source, &point, &point, .1F, &result)
                            == RGN_NAVIGATION_SUCCESS
                        && result == status,
                    "known typed identity roundtrip\n");
    }
    f.result = INT32_MAX;
    result = 12345;
    ok &= check(rgn_navigation_constraint_classify_segment(source, &point, &point, .1F, &result)
                        != RGN_NAVIGATION_SUCCESS
                    && result == 12345,
                "unknown callback identity preserves output\n");
    f.omit_result = 1;
    ok &= check(rgn_navigation_constraint_classify_segment(source, &point, &point, .1F, &result)
                        != RGN_NAVIGATION_SUCCESS
                    && result == 12345,
                "unwritten callback result cannot certify permission\n");
    f.omit_result = 0;
    const unsigned before = f.calls;
    ok &= check(rgn_navigation_constraint_classify_segment(source, &point, &point, NAN, &result)
                        == RGN_NAVIGATION_SUCCESS
                    && result == RGN_TRAJECTORY_SEGMENT_INVALID_REQUEST && f.calls == before,
                "invalid input invokes no callback\n");
    rgn_navigation_constraint_destroy(source);
    source = NULL;
    // Allocate both historical ABI extents. No access past either prefix is legal.
    const size_t prefix = offsetof(RgnTrajectoryConstraint, classify_segment);
    const size_t prefixes[] = {offsetof(RgnTrajectoryConstraint, preferred_room), prefix};
    for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); ++i) {
        callbacks.struct_size = (uint32_t)prefixes[i];
        RgnTrajectoryConstraint* old = (RgnTrajectoryConstraint*)rgn_test_copy_prefix(
            &callbacks, sizeof(callbacks), prefixes[i]);
        if (!old)
            return EXIT_FAILURE;
        settings.callbacks = old;
        ok &= check(rgn_navigation_constraint_create(&settings, &source) == RGN_NAVIGATION_SUCCESS,
                    "old allocation accepted\n");
        f.result = RGN_TRAJECTORY_SEGMENT_REJECTED;
        ok &= check(rgn_navigation_constraint_classify_segment(source, &point, &point, 0, &result)
                            == RGN_NAVIGATION_SUCCESS
                        && result == RGN_TRAJECTORY_SEGMENT_UNCLASSIFIED_REFUSAL,
                    "omitted tail is not read\n");
        ok &= check(rgn_navigation_constraint_callbacks(source, old) == RGN_NAVIGATION_SUCCESS,
                    "old output prefix is written without a typed tail\n");
        rgn_navigation_constraint_destroy(source);
        source = NULL;
        free(old);
    }
    settings.callbacks = &callbacks;
    for (callbacks.struct_size = (uint32_t)prefix + 1; callbacks.struct_size < sizeof(callbacks);
         ++callbacks.struct_size)
        ok &= check(rgn_navigation_constraint_create(&settings, &source)
                            == RGN_NAVIGATION_INVALID_ARGUMENT
                        && source == NULL,
                    "partial typed callback tail refused\n");
    callbacks.struct_size = sizeof(callbacks);
    ok &= check(rgn_navigation_constraint_create(&settings, &source) == RGN_NAVIGATION_SUCCESS,
                "full source for partial output tests\n");
    for (uint32_t size = (uint32_t)prefix + 1; size < sizeof(callbacks); ++size) {
        RgnTrajectoryConstraint output = RGN_TRAJECTORY_CONSTRAINT_INIT;
        output.struct_size = size;
        RgnTrajectoryConstraint before_output = output;
        ok &= check(rgn_navigation_constraint_callbacks(source, &output)
                            == RGN_NAVIGATION_INVALID_ARGUMENT
                        && memcmp(&output, &before_output, sizeof(output)) == 0,
                    "partial callback output rejected before mutation\n");
    }
    rgn_navigation_constraint_destroy(source);
    return ok && f.references == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
