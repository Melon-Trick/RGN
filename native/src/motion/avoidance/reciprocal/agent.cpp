#include <beyond_the_stars/motion/control/kinematic_position.h>
// SPDX-FileCopyrightText: 2008 University of North Carolina at Chapel Hill
// SPDX-License-Identifier: Apache-2.0
// Substantially modified by BeyondTheStars contributors in 2026.

#include "agent.h"

#include <beyond_the_stars/motion/avoidance/reciprocal/physical_modes.h>
#include <beyond_the_stars/motion/avoidance/reciprocal/separation_rounding.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <reachable_velocity.h>
#include <utility>
#include <vector>

#include "beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h"
#include "kd_tree.h"
#include "reciprocal_simulator.h"
#include "vector3.h"

namespace beyond_the_stars::avoidance_detail {
namespace {
/**
 * @brief A sufficiently small positive number.
 */
const float BTS_AVOIDANCE_EPSILON = 0.00001F;

/**
 * @brief Defines a directed line.
 */
class Line {
 public:
  /**
   * @brief Constructs a directed line.``
   */
  Line() = default;

  /**
   * @brief The direction of the directed line.
   */
  Vector3 direction;

  /**
   * @brief A point on the directed line.
   */
  Vector3 point;
};

/**
 * @brief     Solves a one-dimensional linear program on a specified line
 *            subject to linear constraints defined by planes and a spherical
 *            constraint.
 * @param[in] planes       Planes defining the linear constraints.
 * @param[in] planeNo      The plane on which the line lies.
 * @param[in] line         The line on which the one-dimensional linear program
 *                         is solved.
 * @param[in] radius       The radius of the spherical constraint.
 * @param[in] optVelocity  The optimization velocity.
 * @param[in] directionOpt True if the direction should be optimized.
 * @param[in] result       A reference to the result of the linear program.
 * @return True if successful.
 */
bool linearProgram1(const std::vector<Plane> &planes, std::size_t planeNo,
                    const Line &line, float radius, const Vector3 &optVelocity,
                    bool directionOpt,
                    Vector3 &result) { /* NOLINT(runtime/references) */
  const float dotProduct = line.point * line.direction;
  const float discriminant =
      dotProduct * dotProduct + radius * radius - absSq(line.point);

  if (discriminant < 0.0F) {
    /* Max speed sphere fully invalidates line. */
    return false;
  }

  const float sqrtDiscriminant = std::sqrt(discriminant);
  float tLeft = -dotProduct - sqrtDiscriminant;
  float tRight = -dotProduct + sqrtDiscriminant;

  for (std::size_t i = 0U; i < planeNo; ++i) {
    const float numerator = (planes[i].point - line.point) * planes[i].normal;
    const float denominator = line.direction * planes[i].normal;

    if (denominator * denominator <= BTS_AVOIDANCE_EPSILON) {
      /* Lines line is (almost) parallel to plane i. */
      if (numerator > 0.0F) {
        return false;
      }

      continue;
    }

    const float t = numerator / denominator;

    if (denominator >= 0.0F) {
      /* Plane i bounds line on the left. */
      tLeft = std::max(tLeft, t);
    } else {
      /* Plane i bounds line on the right. */
      tRight = std::min(tRight, t);
    }

    if (tLeft > tRight) {
      return false;
    }
  }

  if (directionOpt) {
    /* Optimize direction. */
    if (optVelocity * line.direction > 0.0F) {
      /* Take right extreme. */
      result = line.point + tRight * line.direction;
    } else {
      /* Take left extreme. */
      result = line.point + tLeft * line.direction;
    }
  } else {
    /* Optimize closest point. */
    const float t = line.direction * (optVelocity - line.point);

    if (t < tLeft) {
      result = line.point + tLeft * line.direction;
    } else if (t > tRight) {
      result = line.point + tRight * line.direction;
    } else {
      result = line.point + t * line.direction;
    }
  }

  return true;
}

/**
 * @brief      Solves a two-dimensional linear program on a specified plane
 *             subject to linear constraints defined by planes and a spherical
 *             constraint.
 * @param[in]  planes       Planes defining the linear constraints.
 * @param[in]  planeNo      The plane on which the two-dimensional linear
 *                          program is solved.
 * @param[in]  radius       The radius of the spherical constraint.
 * @param[in]  optVelocity  The optimization velocity.
 * @param[in]  directionOpt True if the direction should be optimized.
 * @param[out] result       A reference to the result of the linear program.
 * @return     True if successful.
 */
bool linearProgram2(const std::vector<Plane> &planes, std::size_t planeNo,
                    float radius, const Vector3 &optVelocity, bool directionOpt,
                    Vector3 &result) { /* NOLINT(runtime/references) */
  const float planeDist = planes[planeNo].point * planes[planeNo].normal;
  const float planeDistSq = planeDist * planeDist;
  const float radiusSq = radius * radius;

  if (planeDistSq > radiusSq) {
    /* Max speed sphere fully invalidates plane planeNo. */
    return false;
  }

  const float planeRadiusSq = radiusSq - planeDistSq;

  const Vector3 planeCenter = planeDist * planes[planeNo].normal;

  if (directionOpt) {
    /* Project direction optVelocity on plane planeNo. */
    const Vector3 planeOptVelocity =
        optVelocity -
        (optVelocity * planes[planeNo].normal) * planes[planeNo].normal;
    const float planeOptVelocityLengthSq = absSq(planeOptVelocity);

    if (planeOptVelocityLengthSq <= BTS_AVOIDANCE_EPSILON) {
      result = planeCenter;
    } else {
      result =
          planeCenter + std::sqrt(planeRadiusSq / planeOptVelocityLengthSq) *
                            planeOptVelocity;
    }
  } else {
    /* Project point optVelocity on plane planeNo. */
    result = optVelocity +
             ((planes[planeNo].point - optVelocity) * planes[planeNo].normal) *
                 planes[planeNo].normal;

    /* If outside planeCircle, project on planeCircle. */
    if (absSq(result) > radiusSq) {
      const Vector3 planeResult = result - planeCenter;
      const float planeResultLengthSq = absSq(planeResult);
      result = planeCenter +
               std::sqrt(planeRadiusSq / planeResultLengthSq) * planeResult;
    }
  }

  for (std::size_t i = 0U; i < planeNo; ++i) {
    if (planes[i].normal * (planes[i].point - result) > 0.0F) {
      /* Result does not satisfy constraint i. Compute new optimal result.
       * Compute intersection line of plane i and plane planeNo.
       */
      Vector3 crossProduct = cross(planes[i].normal, planes[planeNo].normal);

      if (absSq(crossProduct) <= BTS_AVOIDANCE_EPSILON) {
        /* Planes planeNo and i are (almost) parallel, and plane i fully
         * invalidates plane planeNo.
         */
        return false;
      }

      Line line;
      line.direction = normalize(crossProduct);
      const Vector3 lineNormal = cross(line.direction, planes[planeNo].normal);
      line.point =
          planes[planeNo].point +
          (((planes[i].point - planes[planeNo].point) * planes[i].normal) /
           (lineNormal * planes[i].normal)) *
              lineNormal;

      if (!linearProgram1(planes, i, line, radius, optVelocity, directionOpt,
                          result)) {
        return false;
      }
    }
  }

  return true;
}

/**
 * @brief      Solves a three-dimensional linear program subject to linear
 *             constraints defined by planes and a spherical constraint.
 * @param[in]  planes       Planes defining the linear constraints.
 * @param[in]  radius       The radius of the spherical constraint.
 * @param[in]  optVelocity  The optimization velocity.
 * @param[in]  directionOpt True if the direction should be optimized.
 * @param[out] result       A reference to the result of the linear program.
 * @return     The number of the plane it fails on, and the number of planes if
 *             successful.
 */
std::size_t linearProgram3(const std::vector<Plane> &planes, float radius,
                           const Vector3 &optVelocity, bool directionOpt,
                           Vector3 &result) { /* NOLINT(runtime/references) */
  if (directionOpt) {
    /* Optimize direction. Note that the optimization velocity is of unit length
     * in this case.
     */
    result = optVelocity * radius;
  } else if (absSq(optVelocity) > radius * radius) {
    /* Optimize closest point and outside circle. */
    result = normalize(optVelocity) * radius;
  } else {
    /* Optimize closest point and inside circle. */
    result = optVelocity;
  }

  for (std::size_t i = 0U; i < planes.size(); ++i) {
    if (planes[i].normal * (planes[i].point - result) > 0.0F) {
      /* Result does not satisfy constraint i. Compute new optimal result. */
      const Vector3 tempResult = result;

      if (!linearProgram2(planes, i, radius, optVelocity, directionOpt,
                          result)) {
        result = tempResult;
        return i;
      }
    }
  }

  return planes.size();
}

/**
 * @brief      Solves a four-dimensional linear program subject to linear
 *             constraints defined by planes and a spherical constraint.
 * @param[in]  planes     Planes defining the linear constraints.
 * @param[in]  beginPlane The plane on which the three-dimensional linear
 *                        program failed.
 * @param[in]  radius     The radius of the spherical constraint.
 * @param[out] result     A reference to the result of the linear program.
 */
void linearProgram4(const std::vector<Plane> &planes, std::size_t beginPlane,
                    float radius,
                    Vector3 &result) { /* NOLINT(runtime/references) */
  float distance = 0.0F;

  for (std::size_t i = beginPlane; i < planes.size(); ++i) {
    if (planes[i].normal * (planes[i].point - result) > distance) {
      /* Result does not satisfy constraint of plane i. */
      std::vector<Plane> projPlanes;

      for (std::size_t j = 0U; j < i; ++j) {
        Plane plane;

        const Vector3 crossProduct = cross(planes[j].normal, planes[i].normal);

        if (absSq(crossProduct) <= BTS_AVOIDANCE_EPSILON) {
          /* Plane i and plane j are (almost) parallel. */
          if (planes[i].normal * planes[j].normal > 0.0F) {
            /* Plane i and plane j point in the same direction. */
            continue;
          }

          /* Plane i and plane j point in opposite direction. */
          plane.point = 0.5F * (planes[i].point + planes[j].point);
        } else {
          /* Plane.point is point on line of intersection between plane i and
           * plane j.
           */
          const Vector3 lineNormal = cross(crossProduct, planes[i].normal);
          plane.point =
              planes[i].point +
              (((planes[j].point - planes[i].point) * planes[j].normal) /
               (lineNormal * planes[j].normal)) *
                  lineNormal;
        }

        plane.normal = normalize(planes[j].normal - planes[i].normal);
        projPlanes.push_back(plane);
      }

      const Vector3 tempResult = result;

      if (linearProgram3(projPlanes, radius, planes[i].normal, true, result) <
          projPlanes.size()) {
        /* This should in principle not happen. The result is by definition
         * already in the feasible region of this linear program. If it fails,
         * it is due to small floating point error, and the current result is
         * kept.
         */
        result = tempResult;
      }

      distance = planes[i].normal * (planes[i].point - result);
    }
  }
}
} /* namespace */

Agent::Agent(ReciprocalSimulator *sim)
    : sim_(sim),
      id_(0U),
      maxNeighbors_(0U),
      maxSpeed_(0.0F),
      neighborDist_(0.0F),
      radius_(0.0F),
      shapeType_(0),
      shapeRadius_(0.0F),
      shapeHalfHeight_(0.0F),
      shapeForward_(1.0F, 0.0F, 0.0F),
      shapeUp_(0.0F, 0.0F, 1.0F),
      timeHorizon_(0.0F) {}

Agent::~Agent() = default;

float Agent::supportRadius(const Vector3 &direction) const {
  if (absSq(direction) <= BTS_AVOIDANCE_EPSILON) return radius_;
  const Vector3 selected = normalize(direction);
  if (shapeType_ == 0) return shapeRadius_;
  if (shapeType_ == 1)
    return shapeRadius_ + shapeHalfHeight_ * std::fabs(selected * shapeUp_);
  const Vector3 right = normalize(cross(shapeUp_, shapeForward_));
  return std::fabs(selected * shapeForward_) * shapeHalfExtents_.x() +
         std::fabs(selected * right) * shapeHalfExtents_.y() +
         std::fabs(selected * shapeUp_) * shapeHalfExtents_.z();
}

void Agent::computeNeighbors() {
  agentNeighbors_.clear();

  if (maxNeighbors_ > 0U) {
    const float range=motion_?std::max(neighborDist_,radius_+sim_->observedMaximumRadius_+timeHorizon_*(maxSpeed_+sim_->observedMaximumSpeed_)):neighborDist_;
    sim_->kdTree_->computeAgentNeighbors(this, range * range);
  }
}

void Agent::computeNewVelocity() {
  velocityCertified_=true;projectionIterations_=0;
  orcaPlanes_.clear();
  const auto algorithm=motion_?motion_->algorithm:AvoidanceMotionAlgorithm::orca;
  const auto strategy=motionStrategy(algorithm);
  if(!strategy){velocityCertified_=false;return;}
  std::vector<Plane> continuationPlanes;
  Vector3 preferred = prefVelocity_;
  /* Create agent ORCA planes. */
  for (const auto& agentNeighbor : agentNeighbors_) {
    const Agent *const other = agentNeighbor.second;
    Vector3 relativePosition = other->position_ - position_;
    Vector3 relativeVelocity = velocity_ - other->velocity_;
    if (absSq(velocityPlaneNormal_) > 0.5F &&
        std::abs(velocityPlaneNormal_ * other->velocityPlaneNormal_) > 0.9999F) {
      // Coplanar locomotion cannot resolve a collision by passing above a neighbour.
      // Construct its reciprocal plane in the same tangent space used by the solver.
      const float height = relativePosition * velocityPlaneNormal_;
      if (std::abs(height) >= supportRadius(velocityPlaneNormal_) +
                                  other->supportRadius(-velocityPlaneNormal_))
        continue;
      relativePosition -= height * velocityPlaneNormal_;
      relativeVelocity -= (relativeVelocity * velocityPlaneNormal_) * velocityPlaneNormal_;
    }
    const float reserve=motion_||other->motion_?separationRoundingMargin(position_,other->position_):0.F;
    const float combinedRadius=supportRadius(relativePosition)+other->supportRadius(-relativePosition)+reserve;
    if(motion_ && strategy->preference)
      preferred += strategy->preference({relativePosition,prefVelocity_,other->prefVelocity_,velocityPlaneNormal_,
          std::min(maxSpeed_,motion_->maximumSpeed),
          other->motion_?std::min(other->maxSpeed_,other->motion_->maximumSpeed):other->maxSpeed_,
          combinedRadius,timeHorizon_,sim_->timeStep_});
    const float effectiveSpeed=motion_?std::min(maxSpeed_,motion_->maximumSpeed):maxSpeed_;
    const float otherSpeed=other->motion_?std::min(other->maxSpeed_,other->motion_->maximumSpeed):other->maxSpeed_;
    const float responsibility=effectiveSpeed==0?0.F:otherSpeed==0?1.F:.5F;
    const auto plane=strategy->plane({relativePosition,relativeVelocity,velocity_,combinedRadius,timeHorizon_,sim_->timeStep_,responsibility});
    orcaPlanes_.push_back(plane);
    if(motion_)continuationPlanes.push_back(plane);
  }

  if(motion_) {
    velocityCertified_=reachableVelocity(orcaPlanes_,continuationPlanes,position_,velocity_,preferred,velocityPlaneNormal_,
        maxSpeed_,*motion_,sim_->timeStep_,newVelocity_,projectionIterations_);
    return;
  }
  if (absSq(velocityPlaneNormal_) > 0.5F) {
    const float normalSpeed = std::clamp(prefVelocity_ * velocityPlaneNormal_, -maxSpeed_, maxSpeed_);
    Plane motionPlane;
    motionPlane.normal = velocityPlaneNormal_;
    motionPlane.point = normalSpeed * velocityPlaneNormal_;
    orcaPlanes_.push_back(motionPlane);
    // Solve on the affine velocity plane itself; projecting a finished 3D solution
    // could invalidate reciprocal constraints. On infeasibility keep the bounded
    // partial planar solution, as the spatial solver also provides best effort.
    static_cast<void>(linearProgram2(orcaPlanes_, orcaPlanes_.size() - 1, maxSpeed_,
                                    prefVelocity_, false, newVelocity_));
    orcaPlanes_.pop_back();
  } else {
  const std::size_t planeFail = linearProgram3(
      orcaPlanes_, maxSpeed_, prefVelocity_, false, newVelocity_);

  if (planeFail < orcaPlanes_.size()) {
    linearProgram4(orcaPlanes_, planeFail, maxSpeed_, newVelocity_);
  }
  }

}

void Agent::insertAgentNeighbor(const Agent *agent, float &rangeSq) {
  if (this != agent) {
    const float distSq = absSq(position_ - agent->position_);

    if (distSq < rangeSq) {
      if (agentNeighbors_.size() < maxNeighbors_) {
        agentNeighbors_.push_back(std::make_pair(distSq, agent));
      }

      std::size_t i = agentNeighbors_.size() - 1U;

      while (i != 0U && distSq < agentNeighbors_[i - 1U].first) {
        agentNeighbors_[i] = agentNeighbors_[i - 1U];
        --i;
      }

      agentNeighbors_[i] = std::make_pair(distSq, agent);

      if (agentNeighbors_.size() == maxNeighbors_) {
        rangeSq = agentNeighbors_.back().first;
      }
    }
  }
}

Vector3 Agent::proposedPosition() const {
  if(!motion_)return position_+newVelocity_*sim_->timeStep_;
  const auto& anchor=motion_->observedAnchor;
  const auto point=integrateKinematicPosition({anchor.x(),anchor.y(),anchor.z()},
      {newVelocity_.x(),newVelocity_.y(),newVelocity_.z()},sim_->timeStep_);
  return Vector3(point.x,point.y,point.z)+motion_->centerOffset;
}
void Agent::update() {
  position_ = proposedPosition();
  velocity_ = newVelocity_;
}
} /* namespace beyond_the_stars::avoidance_detail */
