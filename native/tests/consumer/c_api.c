#include <beyond_the_stars/native_api.h>

int main(void) {
    BtsNativeApi api = BTS_NATIVE_API_INIT;
    if (bts_native_get_api(BTS_NATIVE_ABI_VERSION_MAJOR, &api) != BTS_NAVIGATION_SUCCESS)
        return 1;
    if (api.abi_major != BTS_NATIVE_ABI_VERSION_MAJOR || !api.volume_create || !api.path_get_count
        || !api.snapshot_find_path || !api.scheduler_submit || !api.trajectory_create
        || !api.movement_update)
        return 2;
    return 0;
}
