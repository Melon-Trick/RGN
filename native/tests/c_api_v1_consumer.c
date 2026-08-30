#include <beyond_the_stars/native_api.h>

#include <stddef.h> // IWYU pragma: keep

int main(void) {
    BtsNativeVersionInfo version = BTS_NATIVE_VERSION_INFO_INIT;
    if (bts_native_get_version(&version) != BTS_NAVIGATION_SUCCESS
        || version.api_major != BTS_NATIVE_API_VERSION_MAJOR
        || version.api_minor < BTS_NATIVE_API_VERSION_MINOR)
        return 1;

    BtsNavigationVolumeCreateInfo create_info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    create_info.bounds = (BtsAabb){{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    create_info.voxel_size = 1.0F;
    create_info.maximum_voxels = 64;
    BtsNavigationVolume* volume = NULL; // NOLINT(misc-include-cleaner): C NULL macro.
    if (bts_navigation_volume_create(&create_info, &volume) != BTS_NAVIGATION_SUCCESS)
        return 2;

    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = (BtsVec3){0.5F, 0.5F, 0.5F};
    query.goal = (BtsVec3){3.5F, 3.5F, 3.5F};
    BtsNavigationPath* path = NULL;
    if (bts_navigation_path_find(volume, &query, &path) != BTS_NAVIGATION_SUCCESS || path == NULL) {
        bts_navigation_volume_destroy(volume);
        return 3;
    }
    BtsNavigationPathPointInfo point = BTS_NAVIGATION_PATH_POINT_INFO_INIT;
    const int valid = bts_navigation_path_point_count(path) >= 2
                      && bts_navigation_path_get_point(path, 0, &point) == BTS_NAVIGATION_SUCCESS;
    bts_navigation_path_destroy(path);
    bts_navigation_volume_destroy(volume);
    return valid ? 0 : 4;
}
