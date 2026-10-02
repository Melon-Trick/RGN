#include <rgn/native_api.h>

#include <stddef.h> // IWYU pragma: keep

int main(void) {
    RgnNativeVersionInfo version = RGN_NATIVE_VERSION_INFO_INIT;
    if (rgn_native_get_version(&version) != RGN_NAVIGATION_SUCCESS
        || version.api_major != RGN_NATIVE_API_VERSION_MAJOR
        || version.api_minor < RGN_NATIVE_API_VERSION_MINOR)
        return 1;

    RgnNavigationVolumeCreateInfo create_info = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    create_info.bounds = (RgnAabb){{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    create_info.voxel_size = 1.0F;
    create_info.maximum_voxels = 64;
    RgnNavigationVolume* volume = NULL; // NOLINT(misc-include-cleaner): C NULL macro.
    if (rgn_navigation_volume_create(&create_info, &volume) != RGN_NAVIGATION_SUCCESS)
        return 2;

    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = (RgnVec3){0.5F, 0.5F, 0.5F};
    query.goal = (RgnVec3){3.5F, 3.5F, 3.5F};
    RgnNavigationPath* path = NULL;
    if (rgn_navigation_path_find(volume, &query, &path) != RGN_NAVIGATION_SUCCESS || path == NULL) {
        rgn_navigation_volume_destroy(volume);
        return 3;
    }
    RgnNavigationPathPointInfo point = RGN_NAVIGATION_PATH_POINT_INFO_INIT;
    const int valid = rgn_navigation_path_point_count(path) >= 2
                      && rgn_navigation_path_get_point(path, 0, &point) == RGN_NAVIGATION_SUCCESS;
    rgn_navigation_path_destroy(path);
    rgn_navigation_volume_destroy(volume);
    return valid ? 0 : 4;
}
