#include <BeyondTheStars/NativeApi.h>

#include <stddef.h>

int main(void) {
    const BtsAabb bounds = {
        {0.0F, 0.0F, 0.0F},
        {4.0F, 4.0F, 4.0F}
    };
    BtsNavigationVolume* volume = NULL;
    if (bts_native_api_version() != 1 ||
        bts_navigation_volume_create_empty(
            bounds, 1.0F, 64, &volume) != BTS_NAVIGATION_SUCCESS ||
        volume == NULL)
        return 1;
    BtsNavigationPath* path = NULL;
    if (bts_navigation_find_path(
            volume, (BtsVec3){0.5F, 0.5F, 0.5F},
            (BtsVec3){3.5F, 3.5F, 3.5F}, 0.0F,
            &path) != BTS_NAVIGATION_SUCCESS || path == NULL) {
        bts_navigation_volume_destroy(volume);
        return 2;
    }
    BtsPathPoint point;
    const int valid = bts_navigation_path_point_count(path) >= 2 &&
        bts_navigation_path_point(path, 0, &point) == BTS_NAVIGATION_SUCCESS;
    bts_navigation_path_destroy(path);
    bts_navigation_volume_destroy(volume);
    return valid ? 0 : 3;
}
