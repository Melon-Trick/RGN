#include <rgn/native_api.h>

int main(void) {
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    if (rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) != RGN_NAVIGATION_SUCCESS)
        return 1;
    if (api.abi_major != RGN_NATIVE_ABI_VERSION_MAJOR || !api.volume_create || !api.path_get_count
        || !api.snapshot_find_path || !api.scheduler_submit || !api.trajectory_create
        || !api.movement_update)
        return 2;
    return 0;
}
