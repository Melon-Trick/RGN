#include <rgn/native_api.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_check.h"

#define CHECK(expression)                                                                          \
    do {                                                                                           \
        if (!(expression)) {                                                                       \
            RGN_TEST_CHECK_FAILURE(stderr, #expression);                                           \
            abort();                                                                               \
        }                                                                                          \
    } while (0)

typedef struct Scene {
    float scale, offset;
    unsigned rotated;
} Scene;
// Transport canaries intentionally cover every output byte, including padding.
// Access through unsigned char observes the object representation without treating
// a floating-point result as a semantic value or requiring optional Annex K APIs.
static void fill_canary(void* object, size_t size) {
    unsigned char* bytes = object;
    for (size_t i = 0; i < size; ++i)
        bytes[i] = 0xA5;
}
static RgnVec3 point(Scene s, float x, float y, float z) {
    return (RgnVec3){s.offset + s.scale * (s.rotated ? y : x),
                     -s.offset + s.scale * (s.rotated ? x : y),
                     s.scale * z};
}
static void rectangle(Scene s, float minimum, float maximum, RgnTriangle* out) {
    const RgnVec3 a = point(s, minimum, -2, 0), c = point(s, maximum, 2, 0);
    RgnVec3 b = point(s, maximum, -2, 0), d = point(s, minimum, 2, 0);
    if (s.rotated) {
        const RgnVec3 temporary = b;
        b = d;
        d = temporary;
    }
    out[0] = (RgnTriangle){a, b, c};
    out[1] = (RgnTriangle){a, c, d};
}
static RgnGroundNavigationSettings config(Scene s) {
    RgnGroundNavigationSettings value = RGN_GROUND_NAVIGATION_SETTINGS_INIT;
    value.cell_size = .25F * s.scale;
    value.cell_height = .1F * s.scale;
    value.agent_radius = .2F * s.scale;
    value.agent_height = s.scale;
    value.minimum_region_size = 1;
    value.merged_region_size = 2;
    value.maximum_generated_links = 64;
    value.maximum_jump_distance = 4 * s.scale;
    value.maximum_climb = .6F * s.scale;
    value.maximum_jump_rise = 1.25F * s.scale;
    value.maximum_fall_distance = 3 * s.scale;
    return value;
}
static void expect_refusal(RgnNavigationEngine* engine,
                           const RgnNavigationEngineHandle* region,
                           const RgnTriangle* triangles,
                           const RgnAabb* bounds,
                           const RgnGroundNavigationSettings* settings,
                           RgnNavigationStatus expected) {
    RgnNavigationEngineRegionInfo output;
    fill_canary(&output, sizeof(output));
    output.struct_size = sizeof(output);
    output.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    unsigned char before[sizeof(output)];
    const unsigned char* bytes = (const unsigned char*)&output;
    for (size_t i = 0; i < sizeof(output); ++i)
        before[i] = bytes[i];
    CHECK(rgn_navigation_engine_replace_ground(
              engine, region, triangles, 4, bounds, settings, &output)
          == expected);
    for (size_t i = 0; i < sizeof(output); ++i)
        CHECK(before[i] == bytes[i]);
}
static void
expect_geometry(RgnNavigationEngine* engine, RgnNavigationEngineHandle region, uint64_t count) {
    RgnGroundNavigationInfo info = RGN_GROUND_NAVIGATION_INFO_INIT;
    CHECK(rgn_navigation_engine_get_ground_info(engine, &region, &info) == RGN_NAVIGATION_SUCCESS);
    CHECK(info.triangle_count == count && info.polygon_count > 0);
}
static void dispatch_prefix(void) {
    RgnNativeApi api;
    fill_canary(&api, sizeof(api));
    const size_t legacy_size = offsetof(RgnNativeApi, engine_replace_ground);
    api.struct_size = (uint32_t)legacy_size;
    api.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    CHECK(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS);
    const unsigned char* bytes = (const unsigned char*)&api;
    for (size_t i = legacy_size; i < sizeof(api); ++i)
        CHECK(bytes[i] == 0xA5);
    CHECK(api.abi_minor == RGN_NATIVE_ABI_VERSION_MINOR);
    api.struct_size = sizeof(api);
    CHECK(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.engine_replace_ground == &rgn_navigation_engine_replace_ground);
}
static void exercise(Scene scene) {
    RgnNavigationEngineCreateInfo create = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    RgnNavigationEngine* engine = NULL;
    CHECK(rgn_navigation_engine_create(&create, &engine) == RGN_NAVIGATION_SUCCESS);
    RgnTriangle full[2], split[4];
    rectangle(scene, -4, 4, full);
    rectangle(scene, -4, -1, split);
    rectangle(scene, 1, 4, split + 2);
    const RgnAabb bounds = {point(scene, -5, -3, -1), point(scene, 5, 3, 3)};
    const RgnGroundNavigationSettings settings = config(scene);
    RgnNavigationEngineRegionInfo region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    CHECK(rgn_navigation_engine_build_ground(engine, full, 2, &bounds, &settings, &region)
          == RGN_NAVIGATION_SUCCESS);
    RgnNavigationEngineRegionInfo replacement = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    CHECK(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.engine_replace_ground(
              engine, &region.handle, split, 4, &bounds, &settings, &replacement)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(replacement.handle.index == region.handle.index
          && replacement.handle.generation == region.handle.generation);
    expect_geometry(engine, region.handle, 4);
    CHECK(rgn_navigation_engine_replace_ground(
              engine, &region.handle, full, 2, &bounds, &settings, &replacement)
          == RGN_NAVIGATION_SUCCESS);
    expect_geometry(engine, region.handle, 2);

    RgnGroundNavigationSettings limited = settings;
    limited.maximum_triangles = 1;
    expect_refusal(
        engine, &region.handle, split, &bounds, &limited, RGN_NAVIGATION_BUDGET_EXCEEDED);
    expect_geometry(engine, region.handle, 2);
    RgnAabb changed = bounds;
    changed.max.x += scene.scale;
    expect_refusal(
        engine, &region.handle, split, &changed, &settings, RGN_NAVIGATION_INVALID_ARGUMENT);
    expect_geometry(engine, region.handle, 2);

    RgnGroundStreamingSettings streaming = RGN_GROUND_STREAMING_SETTINGS_INIT;
    streaming.tile_size = 16 * scene.scale;
    streaming.tile_border = scene.scale;
    streaming.coarse_cell_scale = 1;
    streaming.asynchronous_refinement = 0;
    RgnNavigationEngineRegionInfo stream = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    RgnGroundStreamingUpdate update = RGN_GROUND_STREAMING_UPDATE_INIT;
    CHECK(rgn_navigation_engine_build_ground_stream(
              engine, full, 2, &bounds, &settings, &streaming, &stream, &update)
          == RGN_NAVIGATION_SUCCESS);
    expect_refusal(
        engine, &stream.handle, split, &bounds, &settings, RGN_NAVIGATION_INVALID_ARGUMENT);
    CHECK(rgn_navigation_engine_remove_region(engine, &region.handle) == RGN_NAVIGATION_SUCCESS);
    expect_refusal(
        engine, &region.handle, split, &bounds, &settings, RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_navigation_engine_destroy(engine);
}
int main(void) {
    dispatch_prefix();
    const float scales[] = {.5F, 1.F, 2.F}, offsets[] = {-32.F, 32.F};
    for (size_t i = 0; i < 3; ++i)
        for (size_t j = 0; j < 2; ++j)
            for (unsigned rotated = 0; rotated < 2; ++rotated)
                exercise((Scene){scales[i], offsets[j], rotated});
    puts("c_ground_replacement=12 budget_rollback=12 bounds_refusal=12 stream_refusal=12 "
         "stale_refusal=12 abi_prefix=1");
    return EXIT_SUCCESS;
}
