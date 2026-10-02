#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RgnNavigationVolume RgnNavigationVolume;
typedef struct RgnNavigationPath RgnNavigationPath;
typedef int32_t RgnNavigationStatus;
enum {
    RGN_NAVIGATION_SUCCESS = 0,
    RGN_NAVIGATION_INVALID_ARGUMENT = 1,
    RGN_NAVIGATION_BUILD_FAILED = 2,
    RGN_NAVIGATION_NO_PATH = 3,
    RGN_NAVIGATION_OUT_OF_MEMORY = 4,
    RGN_NAVIGATION_INTERNAL_ERROR = 5
};
enum {
    RGN_NATIVE_API_VERSION_MAJOR = 1,
    RGN_NATIVE_API_VERSION_MINOR = 1,
    RGN_NATIVE_API_VERSION_PATCH = 0,
    RGN_NATIVE_STRUCT_VERSION_1 = 1
};
typedef uint64_t RgnNativeCapabilityFlags;
typedef struct RgnVec3 {
    float x;
    float y;
    float z;
} RgnVec3;
typedef struct RgnAabb {
    RgnVec3 min;
    RgnVec3 max;
} RgnAabb;
typedef struct RgnPathPoint {
    RgnVec3 position;
    RgnVec3 direction;
    RgnVec3 facing_direction;
    float clearance;
    float recommended_speed;
} RgnPathPoint;
typedef struct RgnNativeVersionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t api_major;
    uint32_t api_minor;
    uint32_t api_patch;
    RgnNativeCapabilityFlags capabilities;
} RgnNativeVersionInfo;
typedef struct RgnNavigationVolumeCreateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnAabb bounds;
    float voxel_size;
    uint64_t maximum_voxels;
    uint64_t maximum_distance_field_voxels;
    float maximum_propagated_distance;
} RgnNavigationVolumeCreateInfo;
typedef uint32_t RgnNavigationSearchAlgorithm;
enum {
    RGN_NAVIGATION_SEARCH_A_STAR = 1,
    RGN_NAVIGATION_SEARCH_THETA_STAR = 2,
    RGN_NAVIGATION_SEARCH_LAZY_THETA_STAR = 3,
    RGN_NAVIGATION_SEARCH_KINEMATIC_A_STAR = 4
};
typedef struct RgnNavigationPathQuery {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 start;
    RgnVec3 goal;
    float agent_radius;
    RgnNavigationSearchAlgorithm algorithm;
    uint64_t maximum_expanded_nodes;
} RgnNavigationPathQuery;
typedef struct RgnNavigationPathPointInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPathPoint point;
} RgnNavigationPathPointInfo;

#define RGN_NATIVE_VERSION_INFO_INIT                                                               \
    {sizeof(RgnNativeVersionInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}
#define RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT                                                     \
    {sizeof(RgnNavigationVolumeCreateInfo),                                                        \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     1.0F,                                                                                         \
     UINT64_C(16777216),                                                                           \
     UINT64_C(1048576),                                                                            \
     8.0F}
#define RGN_NAVIGATION_PATH_QUERY_INIT                                                             \
    {sizeof(RgnNavigationPathQuery),                                                               \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0.0F,                                                                                         \
     RGN_NAVIGATION_SEARCH_LAZY_THETA_STAR,                                                        \
     UINT64_C(250000)}
#define RGN_NAVIGATION_PATH_POINT_INFO_INIT                                                        \
    {sizeof(RgnNavigationPathPointInfo),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, 0}}

uint32_t rgn_native_api_version(void);
RgnNavigationStatus rgn_native_get_version(RgnNativeVersionInfo* version_info);
RgnNavigationStatus rgn_navigation_volume_create(const RgnNavigationVolumeCreateInfo* create_info,
                                                 RgnNavigationVolume** output_volume);
void rgn_navigation_volume_destroy(RgnNavigationVolume* volume);
RgnNavigationStatus rgn_navigation_path_find(const RgnNavigationVolume* volume,
                                             const RgnNavigationPathQuery* query,
                                             RgnNavigationPath** output_path);
void rgn_navigation_path_destroy(RgnNavigationPath* path);
size_t rgn_navigation_path_point_count(const RgnNavigationPath* path);
RgnNavigationStatus rgn_navigation_path_get_point(const RgnNavigationPath* path,
                                                  size_t index,
                                                  RgnNavigationPathPointInfo* output_point);

#ifdef __cplusplus
}
#endif
