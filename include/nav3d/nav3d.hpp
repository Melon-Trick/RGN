#pragma once

// Single supported entry point for the standalone Nav3D API.
#include <nav3d/math.hpp>
#include <nav3d/svo.hpp>
#include <nav3d/raycast.hpp>
#include <nav3d/pathfinding.hpp>
#include <nav3d/tactical.hpp>
#include <nav3d/navigation.hpp>

#if defined(NAV3D_HAS_AVOIDANCE)
#include <nav3d/avoidance.hpp>
#endif

#if defined(NAV3D_HAS_GROUND)
#include <nav3d/ground.hpp>
#endif
