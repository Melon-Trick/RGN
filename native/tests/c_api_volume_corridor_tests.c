#include <beyond_the_stars/native_api.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "c_api_test_check.h"

/* Frozen async layouts: v1 embeds 184 bytes, v2 embeds 192. Future bytes are canaries. */
static int legacy_async(BtsNavigationVolume* volume, const BtsNavigationPathQuery* query) {
    BtsNavigationWorldCreateInfo world_info = BTS_NAVIGATION_WORLD_CREATE_INFO_INIT;
    BtsNavigationSchedulerCreateInfo scheduler_info = BTS_NAVIGATION_SCHEDULER_CREATE_INFO_INIT;
    BtsNavigationWorld* world = NULL;
    BtsNavigationSnapshot* snapshot = NULL;
    BtsNavigationScheduler* scheduler = NULL;
    int ok =
        bts_navigation_world_create(&world_info, &world) == BTS_NAVIGATION_SUCCESS
        && bts_navigation_world_add_volume(world, volume) == BTS_NAVIGATION_SUCCESS
        && bts_navigation_world_capture_snapshot(world, &snapshot) == BTS_NAVIGATION_SUCCESS
        && bts_navigation_scheduler_create(&scheduler_info, &scheduler) == BTS_NAVIGATION_SUCCESS;
    for (uint32_t version = 1; ok && version <= 2; ++version) {
        for (int extended = 0; ok && extended < 2; ++extended) {
            _Alignas(8) unsigned char legacy[264] = {0};
            const uint32_t path_size = version == 1 ? 184 : 192;
            const uint32_t size = path_size + 32 + (extended ? 32 : 0);
            const int32_t priority = -3;
            const uint64_t duration = 30000;
            BtsNavigationPathQuery prefix = *query;
            prefix.struct_size = path_size;
            prefix.maximum_corridor_cells = 0;
            // Fixed ABI offsets fit both frozen layouts and the 264-byte allocation.
            // NOLINTBEGIN(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
            memcpy(legacy, &size, sizeof(size));
            memcpy(legacy + 4, &version, sizeof(version));
            memcpy(legacy + 8, &prefix, path_size);
            memcpy(legacy + path_size + 8, &priority, sizeof(priority));
            memcpy(legacy + path_size + 16, &duration, sizeof(duration));
            memcpy(legacy + path_size + 24, &duration, sizeof(duration));
            memset(legacy + path_size + 32, 0xA5, 32);
            // NOLINTEND(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
            BtsNavigationQuery* handle = NULL;
            BtsNavigationPath* path = NULL;
            uint64_t count = UINT64_MAX;
            bts_test_accumulate(
                &ok,
                bts_navigation_scheduler_submit(
                    scheduler, snapshot, (const BtsNavigationAsyncQuery*)legacy, &handle)
                        == BTS_NAVIGATION_SUCCESS
                    && bts_navigation_query_wait(handle, 60000) == BTS_NAVIGATION_SUCCESS
                    && bts_navigation_query_get_result(handle, &path) == BTS_NAVIGATION_SUCCESS
                    && bts_navigation_path_get_corridor_count(path, &count)
                           == BTS_NAVIGATION_SUCCESS
                    && count == 0);
            bts_navigation_path_destroy(path);
            bts_navigation_query_destroy(handle);
        }
    }
    bts_navigation_scheduler_destroy(scheduler);
    bts_navigation_snapshot_destroy(snapshot);
    bts_navigation_world_destroy(world);
    return ok;
}

int main(void) {
    BtsNavigationVolumeCreateInfo settings = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    settings.bounds = (BtsAabb){{0, 0, 0}, {8, 8, 8}};
    settings.voxel_size = 1;
    BtsNavigationVolume* volume = NULL;
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = (BtsVec3){1.5F, 1.5F, 1.5F};
    query.goal = (BtsVec3){6.5F, 6.5F, 6.5F};
    query.maximum_corridor_cells = 128;
    BtsNavigationPath* path = NULL;
    BtsNavigationCorridor* corridor = NULL;
    uint64_t count = 0;
    int ok = bts_navigation_volume_create(&settings, &volume) == BTS_NAVIGATION_SUCCESS
             && bts_navigation_path_find(volume, &query, &path) == BTS_NAVIGATION_SUCCESS
             && bts_navigation_path_get_corridor_count(path, &count) == BTS_NAVIGATION_SUCCESS
             && count == 1
             && bts_navigation_path_capture_corridor(path, 0, &corridor) == BTS_NAVIGATION_SUCCESS;
    BtsNavigationCorridorInfo info = BTS_NAVIGATION_CORRIDOR_INFO_INIT;
    if (ok) {
        ok = bts_navigation_corridor_get_info(corridor, &info) == BTS_NAVIGATION_SUCCESS
             && info.geometry == BTS_NAVIGATION_CORRIDOR_VOLUME && info.cell_count > 1
             && info.cell_count <= 128 && info.vertex_count == info.cell_count * 8
             && info.triangle_count == info.cell_count * 12;
        /* Old info allocation ends exactly at byte 88. The adjacent canary is not writable. */
        _Alignas(8) unsigned char legacy_info[96];
        // Fixed local extents: 96-byte destination, 88-byte compatible prefix.
        // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
        memset(legacy_info, 0xA5, sizeof(legacy_info));
        // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
        memcpy(legacy_info, &info, 88);
        uint32_t size = 88;
        // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
        memcpy(legacy_info, &size, sizeof(size));
        bts_test_accumulate(
            &ok,
            bts_navigation_corridor_get_info(corridor, (BtsNavigationCorridorInfo*)legacy_info)
                == BTS_NAVIGATION_SUCCESS);
        for (size_t i = 88; i < sizeof(legacy_info); ++i)
            bts_test_accumulate(&ok, legacy_info[i] == 0xA5);
        bts_test_accumulate(&ok, legacy_async(volume, &query));
    }
    bts_navigation_path_destroy(path);
    path = NULL;
    query.maximum_corridor_cells = 1;
    bts_test_accumulate(&ok,
                        bts_navigation_path_find(volume, &query, &path)
                                == BTS_NAVIGATION_BUDGET_EXCEEDED
                            && path == NULL);
    bts_navigation_path_destroy(path);
    bts_navigation_volume_destroy(volume);
    if (corridor) {
        BtsNavigationCorridorCell cell = {0};
        bts_test_accumulate(&ok,
                            bts_navigation_corridor_copy_cells(corridor, 0, 1, &cell)
                                    == BTS_NAVIGATION_SUCCESS
                                && cell.vertex_count == 8 && cell.triangle_count == 12);
    }
    bts_navigation_corridor_destroy(corridor);
    if (!ok)
        fputs("volume corridor / legacy ABI contract failed\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
