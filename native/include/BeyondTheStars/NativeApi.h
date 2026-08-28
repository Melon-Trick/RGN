#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct BtsNavigationVolume BtsNavigationVolume;
typedef struct BtsNavigationPath BtsNavigationPath;

typedef enum BtsNavigationStatus {
    BTS_NAVIGATION_SUCCESS = 0,
    BTS_NAVIGATION_INVALID_ARGUMENT = 1,
    BTS_NAVIGATION_BUILD_FAILED = 2,
    BTS_NAVIGATION_NO_PATH = 3,
    BTS_NAVIGATION_OUT_OF_MEMORY = 4,
    BTS_NAVIGATION_INTERNAL_ERROR = 5
} BtsNavigationStatus;

typedef struct BtsVec3 {
    float x;
    float y;
    float z;
} BtsVec3;

typedef struct BtsAabb {
    BtsVec3 min;
    BtsVec3 max;
} BtsAabb;

typedef struct BtsPathPoint {
    BtsVec3 position;
    BtsVec3 direction;
    BtsVec3 facing_direction;
    float clearance;
    float recommended_speed;
} BtsPathPoint;

uint32_t bts_native_api_version(void);
BtsNavigationStatus bts_navigation_volume_create_empty(
    BtsAabb bounds, float voxel_size, uint64_t maximum_voxels,
    BtsNavigationVolume** output_volume);
void bts_navigation_volume_destroy(BtsNavigationVolume* volume);
BtsNavigationStatus bts_navigation_volume_set_occupied(
    BtsNavigationVolume* volume, int32_t x, int32_t y, int32_t z,
    int occupied);
BtsNavigationStatus bts_navigation_find_path(
    const BtsNavigationVolume* volume, BtsVec3 start, BtsVec3 goal,
    float agent_radius, BtsNavigationPath** output_path);
void bts_navigation_path_destroy(BtsNavigationPath* path);
size_t bts_navigation_path_point_count(const BtsNavigationPath* path);
BtsNavigationStatus bts_navigation_path_point(
    const BtsNavigationPath* path, size_t index, BtsPathPoint* output_point);

#ifdef __cplusplus
}
#endif
