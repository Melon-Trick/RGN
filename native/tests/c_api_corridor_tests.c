#include <beyond_the_stars/native_api.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_buffer.h"
#include "c_api_test_check.h"

static int check_capture(const BtsNavigationCorridor* corridor) {
    BtsNavigationCorridorInfo info = BTS_NAVIGATION_CORRIDOR_INFO_INIT;
    int ok = bts_navigation_corridor_get_info(corridor, &info) == BTS_NAVIGATION_SUCCESS
             && info.source != 0 && info.vertex_count >= 3 && info.triangle_count > 0
             && info.cell_count > 0 && info.first_path_point == 0 && info.last_path_point >= 1;
    if (!ok)
        return 0;
    BtsVec3 vertex = {0};
    BtsNavigationCorridorTriangle triangle = {{0}};
    BtsNavigationCorridorCell cell = {0};
    bts_test_accumulate(&ok,
                        bts_navigation_corridor_copy_vertices(corridor, 0, 1, &vertex)
                            == BTS_NAVIGATION_SUCCESS);
    bts_test_accumulate(&ok,
                        bts_navigation_corridor_copy_triangles(corridor, 0, 1, &triangle)
                            == BTS_NAVIGATION_SUCCESS);
    bts_test_accumulate(
        &ok, bts_navigation_corridor_copy_cells(corridor, 0, 1, &cell) == BTS_NAVIGATION_SUCCESS);
    bts_test_accumulate(&ok,
                        cell.reference != 0 && cell.first_vertex == 0
                            && cell.boundary_vertex_count >= 3
                            && cell.vertex_count >= cell.boundary_vertex_count && !cell.transition);
    for (size_t index = 0; index < 3; ++index)
        bts_test_accumulate(&ok, triangle.vertices[index] < info.vertex_count);
    const BtsVec3 sentinel = {91, 92, 93};
    vertex = sentinel;
    bts_test_accumulate(&ok,
                        bts_navigation_corridor_copy_vertices(corridor, UINT64_MAX, 1, &vertex)
                                == BTS_NAVIGATION_INVALID_ARGUMENT
                            && vertex.x == sentinel.x && vertex.y == sentinel.y
                            && vertex.z == sentinel.z);
    bts_test_accumulate(&ok,
                        bts_navigation_corridor_copy_vertices(corridor, info.vertex_count, 0, NULL)
                            == BTS_NAVIGATION_SUCCESS);
    bts_test_accumulate(
        &ok,
        bts_navigation_corridor_copy_vertices(corridor, info.vertex_count, 1, &vertex)
            == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(&ok,
                        bts_navigation_corridor_copy_vertices(corridor, 0, 1, NULL)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(&ok,
                        bts_navigation_corridor_copy_vertices(corridor, 0, UINT64_MAX, &vertex)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok,
        bts_navigation_corridor_copy_triangles(corridor, info.triangle_count, 1, &triangle)
            == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(&ok,
                        bts_navigation_corridor_copy_cells(corridor, info.cell_count, 1, &cell)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok, bts_navigation_corridor_get_info(NULL, &info) == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok, bts_navigation_corridor_get_info(corridor, NULL) == BTS_NAVIGATION_INVALID_ARGUMENT);
    const size_t prefix_size = offsetof(BtsNavigationCorridorInfo, domain);
    BtsNavigationCorridorInfo prefix_source = BTS_NAVIGATION_CORRIDOR_INFO_INIT;
    prefix_source.struct_size = (uint32_t)prefix_size;
    BtsNavigationCorridorInfo* short_info =
        bts_test_copy_prefix(&prefix_source, sizeof(prefix_source), prefix_size);
    if (short_info) {
        bts_test_accumulate(&ok,
                            bts_navigation_corridor_get_info(corridor, short_info)
                                == BTS_NAVIGATION_INVALID_ARGUMENT);
        free(short_info);
    } else {
        ok = 0;
    }
    struct ExtendedInfo {
        BtsNavigationCorridorInfo base;
        uint64_t sentinel;
    } extended = {BTS_NAVIGATION_CORRIDOR_INFO_INIT, UINT64_MAX};
    extended.base.struct_size = sizeof(extended);
    bts_test_accumulate(&ok,
                        bts_navigation_corridor_get_info(corridor, &extended.base)
                                == BTS_NAVIGATION_SUCCESS
                            && extended.sentinel == UINT64_MAX);
    return ok;
}

int main(void) {
    BtsNativeVersionInfo version = BTS_NATIVE_VERSION_INFO_INIT;
    if (bts_native_get_version(&version) != BTS_NAVIGATION_SUCCESS)
        return EXIT_FAILURE;
    if (!(version.capabilities & (BtsNativeCapabilityFlags)BTS_NATIVE_CAPABILITY_GROUND_NAVIGATION))
        return EXIT_SUCCESS;
    const BtsTriangle triangles[] = {{{-4, -4, 0}, {4, 4, 0}, {-4, 4, 0}},
                                     {{-4, -4, 0}, {4, -4, 0}, {4, 4, 0}}};
    const BtsAabb bounds = {{-4, -4, -1}, {4, 4, 2}};
    const BtsGroundNavigationSettings settings = BTS_GROUND_NAVIGATION_SETTINGS_INIT;
    BtsGroundNavigation* ground = NULL;
    BtsNavigationPath* path = NULL;
    BtsNavigationCorridor* corridor = NULL;
    BtsNavigationCorridor* invalid = NULL;
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = (BtsVec3){-3, -3, 0};
    query.goal = (BtsVec3){3, 3, 0};
    uint64_t count = 0;
    int ok = bts_ground_navigation_create(triangles, 2, &bounds, &settings, &ground)
                 == BTS_NAVIGATION_SUCCESS
             && bts_ground_navigation_find_path(ground, &query, &path) == BTS_NAVIGATION_SUCCESS
             && bts_navigation_path_get_corridor_count(path, &count) == BTS_NAVIGATION_SUCCESS
             && count == 1
             && bts_navigation_path_capture_corridor(path, 0, &corridor) == BTS_NAVIGATION_SUCCESS;
    bts_test_accumulate(&ok,
                        bts_navigation_path_capture_corridor(path, UINT64_MAX, &invalid)
                                == BTS_NAVIGATION_INVALID_ARGUMENT
                            && invalid == NULL);
    bts_test_accumulate(&ok,
                        bts_navigation_path_capture_corridor(path, 0, NULL)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_navigation_path_destroy(path);
    query.algorithm = BTS_NAVIGATION_SEARCH_KINEMATIC_A_STAR;
    path = NULL;
    const BtsNavigationStatus refused = bts_ground_navigation_find_path(ground, &query, &path);
    bts_test_accumulate(&ok, refused == BTS_NAVIGATION_INVALID_ARGUMENT && path == NULL);
    if (refused != BTS_NAVIGATION_INVALID_ARGUMENT)
        fputs("Ground accepted unsupported kinematic constraints\n", stderr);
    bts_navigation_path_destroy(path);
    bts_ground_navigation_destroy(ground);
    if (ok)
        ok = check_capture(corridor);
    bts_navigation_corridor_destroy(corridor);
    bts_navigation_corridor_destroy(NULL);
    if (!ok)
        fputs("selected corridor ABI contract failed\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
