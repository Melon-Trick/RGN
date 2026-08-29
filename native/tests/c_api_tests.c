#include <beyond_the_stars/native_api.h>

#include <stddef.h>
#include <stdint.h>

typedef struct ExtendedVersionInfo {
    BtsNativeVersionInfo base;
    uint64_t future_field;
} ExtendedVersionInfo;

int main(void) {
    const BtsAabb bounds = {
        {0.0F, 0.0F, 0.0F},
        {4.0F, 4.0F, 4.0F}
    };
    BtsNativeVersionInfo version = BTS_NATIVE_VERSION_INFO_INIT;
    if (bts_native_api_version() != BTS_NATIVE_API_VERSION_MAJOR ||
        bts_native_get_version(&version) != BTS_NAVIGATION_SUCCESS ||
        version.api_major != BTS_NATIVE_API_VERSION_MAJOR ||
        version.api_minor != BTS_NATIVE_API_VERSION_MINOR ||
        version.api_patch != BTS_NATIVE_API_VERSION_PATCH ||
        (version.capabilities & BTS_NATIVE_CAPABILITY_VOLUME_QUERY) == 0)
        return 1;

    ExtendedVersionInfo extended = {
        BTS_NATIVE_VERSION_INFO_INIT,
        UINT64_C(0)
    };
    extended.base.struct_size = (uint32_t)sizeof(extended);
    if (bts_native_get_version(&extended.base) != BTS_NAVIGATION_SUCCESS)
        return 2;

    BtsNativeVersionInfo invalid_version = BTS_NATIVE_VERSION_INFO_INIT;
    invalid_version.struct_size = sizeof(uint32_t);
    if (bts_native_get_version(&invalid_version) !=
        BTS_NAVIGATION_INVALID_ARGUMENT)
        return 3;

    BtsNavigationVolumeCreateInfo create_info =
        BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    create_info.bounds = bounds;
    create_info.voxel_size = 1.0F;
    create_info.maximum_voxels = 64;
    BtsNavigationVolume* volume = NULL;
    if (bts_navigation_volume_create(&create_info, &volume) !=
            BTS_NAVIGATION_SUCCESS ||
        volume == NULL)
        return 4;

    BtsNavigationPath* path = NULL;
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = (BtsVec3){0.5F, 0.5F, 0.5F};
    query.goal = (BtsVec3){3.5F, 3.5F, 3.5F};
    if (bts_navigation_path_find(volume, &query, &path) !=
            BTS_NAVIGATION_SUCCESS ||
        path == NULL) {
        bts_navigation_volume_destroy(volume);
        return 5;
    }

    BtsNavigationPathPointInfo point =
        BTS_NAVIGATION_PATH_POINT_INFO_INIT;
    const int valid = bts_navigation_path_point_count(path) >= 2 &&
        bts_navigation_path_get_point(path, 0, &point) ==
            BTS_NAVIGATION_SUCCESS;
    bts_navigation_path_destroy(path);
    bts_navigation_volume_destroy(volume);
    if (!valid)
        return 6;

    /* The original entry points remain usable for existing integrations. */
    volume = NULL;
    if (bts_navigation_volume_create_empty(bounds, 1.0F, 64, &volume) !=
            BTS_NAVIGATION_SUCCESS ||
        volume == NULL)
        return 7;
    path = NULL;
    if (bts_navigation_find_path(
            volume, (BtsVec3){0.5F, 0.5F, 0.5F},
            (BtsVec3){3.5F, 3.5F, 3.5F}, 0.0F, &path) !=
            BTS_NAVIGATION_SUCCESS ||
        path == NULL) {
        bts_navigation_volume_destroy(volume);
        return 8;
    }
    BtsPathPoint legacy_point;
    const int legacy_valid = bts_navigation_path_point(
        path, 0, &legacy_point) == BTS_NAVIGATION_SUCCESS;
    bts_navigation_path_destroy(path);
    bts_navigation_volume_destroy(volume);
    return legacy_valid ? 0 : 9;
}
