#include <rgn/native_api.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_buffer.h"
#include "c_api_test_check.h"

static int check_capture(const RgnNavigationCorridor* corridor) {
    RgnNavigationCorridorInfo info = RGN_NAVIGATION_CORRIDOR_INFO_INIT;
    int ok = rgn_navigation_corridor_get_info(corridor, &info) == RGN_NAVIGATION_SUCCESS
             && info.source != 0 && info.vertex_count >= 3 && info.triangle_count > 0
             && info.cell_count > 0 && info.first_path_point == 0 && info.last_path_point >= 1;
    if (!ok)
        return 0;
    RgnVec3 vertex = {0};
    RgnNavigationCorridorTriangle triangle = {{0}};
    RgnNavigationCorridorCell cell = {0};
    rgn_test_accumulate(&ok,
                        rgn_navigation_corridor_copy_vertices(corridor, 0, 1, &vertex)
                            == RGN_NAVIGATION_SUCCESS);
    rgn_test_accumulate(&ok,
                        rgn_navigation_corridor_copy_triangles(corridor, 0, 1, &triangle)
                            == RGN_NAVIGATION_SUCCESS);
    rgn_test_accumulate(
        &ok, rgn_navigation_corridor_copy_cells(corridor, 0, 1, &cell) == RGN_NAVIGATION_SUCCESS);
    rgn_test_accumulate(&ok,
                        cell.reference != 0 && cell.first_vertex == 0
                            && cell.boundary_vertex_count >= 3
                            && cell.vertex_count >= cell.boundary_vertex_count && !cell.transition);
    for (size_t index = 0; index < 3; ++index)
        rgn_test_accumulate(&ok, triangle.vertices[index] < info.vertex_count);
    const RgnVec3 sentinel = {91, 92, 93};
    vertex = sentinel;
    rgn_test_accumulate(&ok,
                        rgn_navigation_corridor_copy_vertices(corridor, UINT64_MAX, 1, &vertex)
                                == RGN_NAVIGATION_INVALID_ARGUMENT
                            && vertex.x == sentinel.x && vertex.y == sentinel.y
                            && vertex.z == sentinel.z);
    rgn_test_accumulate(&ok,
                        rgn_navigation_corridor_copy_vertices(corridor, info.vertex_count, 0, NULL)
                            == RGN_NAVIGATION_SUCCESS);
    rgn_test_accumulate(
        &ok,
        rgn_navigation_corridor_copy_vertices(corridor, info.vertex_count, 1, &vertex)
            == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(&ok,
                        rgn_navigation_corridor_copy_vertices(corridor, 0, 1, NULL)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(&ok,
                        rgn_navigation_corridor_copy_vertices(corridor, 0, UINT64_MAX, &vertex)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok,
        rgn_navigation_corridor_copy_triangles(corridor, info.triangle_count, 1, &triangle)
            == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(&ok,
                        rgn_navigation_corridor_copy_cells(corridor, info.cell_count, 1, &cell)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok, rgn_navigation_corridor_get_info(NULL, &info) == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok, rgn_navigation_corridor_get_info(corridor, NULL) == RGN_NAVIGATION_INVALID_ARGUMENT);
    const size_t prefix_size = offsetof(RgnNavigationCorridorInfo, domain);
    RgnNavigationCorridorInfo prefix_source = RGN_NAVIGATION_CORRIDOR_INFO_INIT;
    prefix_source.struct_size = (uint32_t)prefix_size;
    RgnNavigationCorridorInfo* short_info =
        rgn_test_copy_prefix(&prefix_source, sizeof(prefix_source), prefix_size);
    if (short_info) {
        rgn_test_accumulate(&ok,
                            rgn_navigation_corridor_get_info(corridor, short_info)
                                == RGN_NAVIGATION_INVALID_ARGUMENT);
        free(short_info);
    } else {
        ok = 0;
    }
    struct ExtendedInfo {
        RgnNavigationCorridorInfo base;
        uint64_t sentinel;
    } extended = {RGN_NAVIGATION_CORRIDOR_INFO_INIT, UINT64_MAX};
    extended.base.struct_size = sizeof(extended);
    rgn_test_accumulate(&ok,
                        rgn_navigation_corridor_get_info(corridor, &extended.base)
                                == RGN_NAVIGATION_SUCCESS
                            && extended.sentinel == UINT64_MAX);
    return ok;
}

int main(void) {
    RgnNativeVersionInfo version = RGN_NATIVE_VERSION_INFO_INIT;
    if (rgn_native_get_version(&version) != RGN_NAVIGATION_SUCCESS)
        return EXIT_FAILURE;
    if (!(version.capabilities & (RgnNativeCapabilityFlags)RGN_NATIVE_CAPABILITY_GROUND_NAVIGATION))
        return EXIT_SUCCESS;
    const RgnTriangle triangles[] = {{{-4, -4, 0}, {4, 4, 0}, {-4, 4, 0}},
                                     {{-4, -4, 0}, {4, -4, 0}, {4, 4, 0}}};
    const RgnAabb bounds = {{-4, -4, -1}, {4, 4, 2}};
    const RgnGroundNavigationSettings settings = RGN_GROUND_NAVIGATION_SETTINGS_INIT;
    RgnGroundNavigation* ground = NULL;
    RgnNavigationPath* path = NULL;
    RgnNavigationCorridor* corridor = NULL;
    RgnNavigationCorridor* invalid = NULL;
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = (RgnVec3){-3, -3, 0};
    query.goal = (RgnVec3){3, 3, 0};
    uint64_t count = 0;
    int ok = rgn_ground_navigation_create(triangles, 2, &bounds, &settings, &ground)
                 == RGN_NAVIGATION_SUCCESS
             && rgn_ground_navigation_find_path(ground, &query, &path) == RGN_NAVIGATION_SUCCESS
             && rgn_navigation_path_get_corridor_count(path, &count) == RGN_NAVIGATION_SUCCESS
             && count == 1
             && rgn_navigation_path_capture_corridor(path, 0, &corridor) == RGN_NAVIGATION_SUCCESS;
    rgn_test_accumulate(&ok,
                        rgn_navigation_path_capture_corridor(path, UINT64_MAX, &invalid)
                                == RGN_NAVIGATION_INVALID_ARGUMENT
                            && invalid == NULL);
    rgn_test_accumulate(&ok,
                        rgn_navigation_path_capture_corridor(path, 0, NULL)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_navigation_path_destroy(path);
    query.algorithm = RGN_NAVIGATION_SEARCH_KINEMATIC_A_STAR;
    path = NULL;
    const RgnNavigationStatus refused = rgn_ground_navigation_find_path(ground, &query, &path);
    rgn_test_accumulate(&ok, refused == RGN_NAVIGATION_INVALID_ARGUMENT && path == NULL);
    if (refused != RGN_NAVIGATION_INVALID_ARGUMENT)
        fputs("Ground accepted unsupported kinematic constraints\n", stderr);
    rgn_navigation_path_destroy(path);
    rgn_ground_navigation_destroy(ground);
    if (ok)
        ok = check_capture(corridor);
    rgn_navigation_corridor_destroy(corridor);
    rgn_navigation_corridor_destroy(NULL);
    if (!ok)
        fputs("selected corridor ABI contract failed\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
