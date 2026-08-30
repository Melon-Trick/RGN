#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct BtsNavigationVolume BtsNavigationVolume;
typedef struct BtsNavigationPath BtsNavigationPath;

typedef int32_t BtsNavigationStatus;
enum {
    BTS_NAVIGATION_SUCCESS = 0,
    BTS_NAVIGATION_INVALID_ARGUMENT = 1,
    BTS_NAVIGATION_BUILD_FAILED = 2,
    BTS_NAVIGATION_NO_PATH = 3,
    BTS_NAVIGATION_OUT_OF_MEMORY = 4,
    BTS_NAVIGATION_INTERNAL_ERROR = 5
};

enum {
    BTS_NATIVE_API_VERSION_MAJOR = 1,
    BTS_NATIVE_API_VERSION_MINOR = 1,
    BTS_NATIVE_API_VERSION_PATCH = 0,
    BTS_NATIVE_STRUCT_VERSION_1 = 1
};

typedef uint64_t BtsNativeCapabilityFlags;
enum {
    BTS_NATIVE_CAPABILITY_VOLUME_QUERY = UINT64_C(1) << 0,
    BTS_NATIVE_CAPABILITY_CLEARANCE = UINT64_C(1) << 1,
    BTS_NATIVE_CAPABILITY_KINEMATIC_QUERY = UINT64_C(1) << 2
};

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

typedef struct BtsNativeVersionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t api_major;
    uint32_t api_minor;
    uint32_t api_patch;
    BtsNativeCapabilityFlags capabilities;
} BtsNativeVersionInfo;

typedef struct BtsNavigationVolumeCreateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsAabb bounds;
    float voxel_size;
    uint64_t maximum_voxels;
    uint64_t maximum_distance_field_voxels;
    float maximum_propagated_distance;
} BtsNavigationVolumeCreateInfo;

typedef uint32_t BtsNavigationSearchAlgorithm;
enum {
    BTS_NAVIGATION_SEARCH_A_STAR = 1,
    BTS_NAVIGATION_SEARCH_THETA_STAR = 2,
    BTS_NAVIGATION_SEARCH_LAZY_THETA_STAR = 3,
    BTS_NAVIGATION_SEARCH_KINEMATIC_A_STAR = 4
};

typedef struct BtsNavigationPathQuery {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 start;
    BtsVec3 goal;
    float agent_radius;
    BtsNavigationSearchAlgorithm algorithm;
    uint64_t maximum_expanded_nodes;
} BtsNavigationPathQuery;

typedef struct BtsNavigationPathPointInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPathPoint point;
} BtsNavigationPathPointInfo;

#define BTS_NATIVE_VERSION_INFO_INIT                                                               \
    {sizeof(BtsNativeVersionInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}
#define BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT                                                     \
    {sizeof(BtsNavigationVolumeCreateInfo),                                                        \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     1.0F,                                                                                         \
     UINT64_C(16777216),                                                                           \
     UINT64_C(1048576),                                                                            \
     8.0F}
#define BTS_NAVIGATION_PATH_QUERY_INIT                                                             \
    {sizeof(BtsNavigationPathQuery),                                                               \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0.0F,                                                                                         \
     BTS_NAVIGATION_SEARCH_LAZY_THETA_STAR,                                                        \
     UINT64_C(250000)}
#define BTS_NAVIGATION_PATH_POINT_INFO_INIT                                                        \
    {sizeof(BtsNavigationPathPointInfo),                                                           \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, 0}}

uint32_t bts_native_api_version(void);
BtsNavigationStatus bts_native_get_version(BtsNativeVersionInfo* version_info);
BtsNavigationStatus bts_navigation_volume_create(const BtsNavigationVolumeCreateInfo* create_info,
                                                 BtsNavigationVolume** output_volume);
BtsNavigationStatus bts_navigation_volume_create_empty(BtsAabb bounds,
                                                       float voxel_size,
                                                       uint64_t maximum_voxels,
                                                       BtsNavigationVolume** output_volume);
void bts_navigation_volume_destroy(BtsNavigationVolume* volume);
BtsNavigationStatus bts_navigation_volume_set_occupied(
    BtsNavigationVolume* volume, int32_t x, int32_t y, int32_t z, int occupied);
BtsNavigationStatus bts_navigation_find_path(const BtsNavigationVolume* volume,
                                             BtsVec3 start,
                                             BtsVec3 goal,
                                             float agent_radius,
                                             BtsNavigationPath** output_path);
BtsNavigationStatus bts_navigation_path_find(const BtsNavigationVolume* volume,
                                             const BtsNavigationPathQuery* query,
                                             BtsNavigationPath** output_path);
void bts_navigation_path_destroy(BtsNavigationPath* path);
size_t bts_navigation_path_point_count(const BtsNavigationPath* path);
BtsNavigationStatus
bts_navigation_path_point(const BtsNavigationPath* path, size_t index, BtsPathPoint* output_point);
BtsNavigationStatus bts_navigation_path_get_point(const BtsNavigationPath* path,
                                                  size_t index,
                                                  BtsNavigationPathPointInfo* output_point);

#ifdef __cplusplus
}
#endif
