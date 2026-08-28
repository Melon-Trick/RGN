/*
 * Plane.h
 * Derived from RVO2-3D.
 *
 * SPDX-FileCopyrightText: 2008 University of North Carolina at Chapel Hill
 * SPDX-License-Identifier: Apache-2.0
 *
 * Modified by BeyondTheStars contributors in 2026:
 * renamed and integrated into the private reciprocal-avoidance module.
 */

#ifndef BTS_AVOIDANCE_PLANE_H_
#define BTS_AVOIDANCE_PLANE_H_

/**
 * @file  Plane.h
 * @brief Contains the Plane class.
 */

#include "Export.h"
#include "Vector3.h"

namespace beyond_the_stars::avoidance_detail {
/**
 * @brief Defines a plane.
 */
class BTS_AVOIDANCE_EXPORT Plane {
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
} /* namespace beyond_the_stars::avoidance_detail */

#endif /* BTS_AVOIDANCE_PLANE_H_ */
