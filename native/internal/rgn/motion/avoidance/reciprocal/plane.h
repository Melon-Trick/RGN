// SPDX-FileCopyrightText: 2008 University of North Carolina at Chapel Hill
// SPDX-License-Identifier: Apache-2.0
// Substantially modified by RGN contributors in 2026.

#ifndef RGN_AVOIDANCE_PLANE_H_
#define RGN_AVOIDANCE_PLANE_H_

/**
 * @file  plane.h
 * @brief Contains the Plane class.
 */

#include "vector3.h"

namespace rgn::avoidance_detail {
/**
 * @brief Defines a plane.
 */
class Plane {
 public:
  /**
   * @brief Constructs a plane.
   */
  Plane();

  /**
   * @brief A point on the plane.
   */
  Vector3 point;

  /**
   * @brief The normal to the plane.
   */
  Vector3 normal;
};
} /* namespace rgn::avoidance_detail */

#endif /* RGN_AVOIDANCE_PLANE_H_ */
