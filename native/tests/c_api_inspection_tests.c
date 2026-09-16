#include <beyond_the_stars/native_api.h>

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
    BtsNativeApi api = BTS_NATIVE_API_INIT;
    CHECK(bts_native_get_api(BTS_NATIVE_ABI_VERSION_MAJOR, &api) == BTS_NAVIGATION_SUCCESS);
    BtsNavigationVolume* volume = NULL;
    CHECK(bts_navigation_volume_create_empty((BtsAabb){{-4, -4, -4}, {4, 4, 4}}, 1, 1000, &volume)
          == BTS_NAVIGATION_SUCCESS);
    CHECK(api.volume_set_occupied(volume, 1, 2, 3, 1) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.volume_set_occupied(volume, 2, 2, 3, 1) == BTS_NAVIGATION_SUCCESS);
    BtsInspectionSettings settings = BTS_INSPECTION_SETTINGS_INIT;
    settings.layers = BTS_INSPECTION_OCCUPIED_CELLS;
    settings.maximum_primitives = 1;
    BtsNavigationInspection* snapshot = NULL;
    CHECK(api.volume_inspect(volume, &settings, &snapshot) == BTS_NAVIGATION_SUCCESS
          && snapshot != NULL);
    BtsInspectionInfo info = BTS_INSPECTION_INFO_INIT;
    CHECK(api.inspection_get_info(snapshot, &info) == BTS_NAVIGATION_SUCCESS);
    BtsQueryCapabilities capabilities = BTS_QUERY_CAPABILITIES_INIT;
    CHECK(api.query_capabilities(info.domain, &capabilities) == BTS_NAVIGATION_SUCCESS);
    CHECK(capabilities.native_algorithms == 31 && capabilities.adapted_algorithms == 0
          && (capabilities.supported_features & (uint64_t)BTS_QUERY_FEATURE_CORRIDOR_CAPTURE) != 0);
    CHECK(api.query_capabilities(0, &capabilities) == BTS_NAVIGATION_NOT_SUPPORTED);
    CHECK(api.query_capabilities(info.domain, NULL) == BTS_NAVIGATION_INVALID_ARGUMENT);
    CHECK(api.engine_query_capabilities(NULL, NULL, &capabilities)
          == BTS_NAVIGATION_INVALID_ARGUMENT);
    capabilities.struct_size = 8;
    CHECK(api.query_capabilities(info.domain, &capabilities) == BTS_NAVIGATION_INVALID_ARGUMENT);
    CHECK(info.status == BTS_INSPECTION_SUCCESS && info.primitive_count == 1
          && info.truncated_layers == BTS_INSPECTION_OCCUPIED_CELLS);
    BtsInspectionPrimitive primitive = BTS_INSPECTION_PRIMITIVE_INIT;
    CHECK(api.inspection_get_primitive(snapshot, 0, &primitive) == BTS_NAVIGATION_SUCCESS);
    CHECK(primitive.kind == BTS_INSPECTION_BOX && primitive.layer == BTS_INSPECTION_OCCUPIED_CELLS
          && primitive.points[7].x - primitive.points[0].x == 1
          && primitive.points[7].y - primitive.points[0].y == 1
          && primitive.points[7].z - primitive.points[0].z == 1);
    CHECK(api.inspection_get_primitive(snapshot, UINT64_MAX, &primitive)
          == BTS_NAVIGATION_INVALID_ARGUMENT);
    BtsNavigationInspection* bounded = NULL;
    settings.layers = BTS_INSPECTION_REGIONS;
    settings.maximum_primitives = 1000;
    settings.maximum_work_items = 0;
    CHECK(api.volume_inspect(volume, &settings, &bounded) == BTS_NAVIGATION_SUCCESS);
    BtsInspectionInfo work = BTS_INSPECTION_INFO_INIT;
    CHECK(api.inspection_get_info(bounded, &work) == BTS_NAVIGATION_SUCCESS);
    CHECK(work.status == BTS_INSPECTION_BUDGET_EXCEEDED && work.work_items == 0
          && work.primitive_count == 0 && work.truncated_layers == BTS_INSPECTION_REGIONS);
    api.inspection_destroy(bounded);
    /* An old prefix gets generated work/scratch defaults, even with zeroed inaccessible tails. */
    settings.struct_size = 24;
    CHECK(api.volume_inspect(volume, &settings, &bounded) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.inspection_get_info(bounded, &work) == BTS_NAVIGATION_SUCCESS);
    CHECK(work.status == BTS_INSPECTION_SUCCESS && work.primitive_count > 0 && work.work_items > 0);
    work.struct_size = 72;
    work.work_items = UINT64_C(0x12345678);
    CHECK(api.inspection_get_info(bounded, &work) == BTS_NAVIGATION_SUCCESS
          && work.work_items == UINT64_C(0x12345678));
    api.inspection_destroy(bounded);
    api.volume_destroy(volume);
    CHECK(api.inspection_get_primitive(snapshot, 0, &primitive) == BTS_NAVIGATION_SUCCESS);
    BtsNavigationInspection* retained = snapshot;
    settings.layers = 0x80000000U;
    CHECK(api.volume_inspect(NULL, &settings, &snapshot) == BTS_NAVIGATION_INVALID_ARGUMENT
          && snapshot == NULL);
    api.inspection_destroy(retained);
    settings = (BtsInspectionSettings)BTS_INSPECTION_SETTINGS_INIT;
    settings.struct_size = 8;
    CHECK(api.engine_inspect(NULL, NULL, &settings, &snapshot) == BTS_NAVIGATION_INVALID_ARGUMENT
          && snapshot == NULL);
    api.inspection_destroy(NULL);
    return EXIT_SUCCESS;
}
