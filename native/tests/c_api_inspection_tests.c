#include <rgn/native_api.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(value)                                                                               \
    do {                                                                                           \
        if (!(value)) {                                                                            \
            fputs("inspection C contract: " #value "\n", stderr);                                  \
            return EXIT_FAILURE;                                                                   \
        }                                                                                          \
    } while (0)
int main(void) {
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    CHECK(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS);
    RgnNavigationVolume* volume = NULL;
    CHECK(rgn_navigation_volume_create_empty((RgnAabb){{-4, -4, -4}, {4, 4, 4}}, 1, 1000, &volume)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(api.volume_set_occupied(volume, 1, 2, 3, 1) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.volume_set_occupied(volume, 2, 2, 3, 1) == RGN_NAVIGATION_SUCCESS);
    RgnInspectionSettings settings = RGN_INSPECTION_SETTINGS_INIT;
    settings.layers = RGN_INSPECTION_OCCUPIED_CELLS;
    settings.maximum_primitives = 1;
    RgnNavigationInspection* snapshot = NULL;
    CHECK(api.volume_inspect(volume, &settings, &snapshot) == RGN_NAVIGATION_SUCCESS
          && snapshot != NULL);
    RgnInspectionInfo info = RGN_INSPECTION_INFO_INIT;
    CHECK(api.inspection_get_info(snapshot, &info) == RGN_NAVIGATION_SUCCESS);
    RgnQueryCapabilities capabilities = RGN_QUERY_CAPABILITIES_INIT;
    CHECK(api.query_capabilities(info.domain, &capabilities) == RGN_NAVIGATION_SUCCESS);
    CHECK(capabilities.native_algorithms == 31 && capabilities.adapted_algorithms == 0
          && (capabilities.supported_features & (uint64_t)RGN_QUERY_FEATURE_CORRIDOR_CAPTURE) != 0);
    CHECK(api.query_capabilities(0, &capabilities) == RGN_NAVIGATION_NOT_SUPPORTED);
    CHECK(api.query_capabilities(info.domain, NULL) == RGN_NAVIGATION_INVALID_ARGUMENT);
    CHECK(api.engine_query_capabilities(NULL, NULL, &capabilities)
          == RGN_NAVIGATION_INVALID_ARGUMENT);
    capabilities.struct_size = 8;
    CHECK(api.query_capabilities(info.domain, &capabilities) == RGN_NAVIGATION_INVALID_ARGUMENT);
    CHECK(info.status == RGN_INSPECTION_SUCCESS && info.primitive_count == 1
          && info.truncated_layers == RGN_INSPECTION_OCCUPIED_CELLS);
    RgnInspectionPrimitive primitive = RGN_INSPECTION_PRIMITIVE_INIT;
    CHECK(api.inspection_get_primitive(snapshot, 0, &primitive) == RGN_NAVIGATION_SUCCESS);
    CHECK(primitive.kind == RGN_INSPECTION_BOX && primitive.layer == RGN_INSPECTION_OCCUPIED_CELLS
          && primitive.points[7].x - primitive.points[0].x == 1
          && primitive.points[7].y - primitive.points[0].y == 1
          && primitive.points[7].z - primitive.points[0].z == 1);
    CHECK(api.inspection_get_primitive(snapshot, UINT64_MAX, &primitive)
          == RGN_NAVIGATION_INVALID_ARGUMENT);
    RgnNavigationInspection* bounded = NULL;
    settings.layers = RGN_INSPECTION_REGIONS;
    settings.maximum_primitives = 1000;
    settings.maximum_work_items = 0;
    CHECK(api.volume_inspect(volume, &settings, &bounded) == RGN_NAVIGATION_SUCCESS);
    RgnInspectionInfo work = RGN_INSPECTION_INFO_INIT;
    CHECK(api.inspection_get_info(bounded, &work) == RGN_NAVIGATION_SUCCESS);
    CHECK(work.status == RGN_INSPECTION_BUDGET_EXCEEDED && work.work_items == 0
          && work.primitive_count == 0 && work.truncated_layers == RGN_INSPECTION_REGIONS);
    api.inspection_destroy(bounded);
    /* An old prefix gets generated work/scratch defaults, even with zeroed inaccessible tails. */
    settings.struct_size = 24;
    CHECK(api.volume_inspect(volume, &settings, &bounded) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.inspection_get_info(bounded, &work) == RGN_NAVIGATION_SUCCESS);
    CHECK(work.status == RGN_INSPECTION_SUCCESS && work.primitive_count > 0 && work.work_items > 0);
    work.struct_size = 72;
    work.work_items = UINT64_C(0x12345678);
    CHECK(api.inspection_get_info(bounded, &work) == RGN_NAVIGATION_SUCCESS
          && work.work_items == UINT64_C(0x12345678));
    api.inspection_destroy(bounded);
    api.volume_destroy(volume);
    CHECK(api.inspection_get_primitive(snapshot, 0, &primitive) == RGN_NAVIGATION_SUCCESS);
    RgnNavigationInspection* retained = snapshot;
    settings.layers = 0x80000000U;
    CHECK(api.volume_inspect(NULL, &settings, &snapshot) == RGN_NAVIGATION_INVALID_ARGUMENT
          && snapshot == NULL);
    api.inspection_destroy(retained);
    settings = (RgnInspectionSettings)RGN_INSPECTION_SETTINGS_INIT;
    settings.struct_size = 8;
    CHECK(api.engine_inspect(NULL, NULL, &settings, &snapshot) == RGN_NAVIGATION_INVALID_ARGUMENT
          && snapshot == NULL);
    api.inspection_destroy(NULL);
    return EXIT_SUCCESS;
}
