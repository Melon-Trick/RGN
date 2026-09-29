// SPDX-FileCopyrightText: 2008 University of North Carolina at Chapel Hill
// SPDX-License-Identifier: Apache-2.0
// Substantially modified by BeyondTheStars contributors in 2026.

#ifndef BTS_AVOIDANCE_AGENT_H_
#define BTS_AVOIDANCE_AGENT_H_

/**
 * @file  agent.h
 * @brief Contains the Agent class.
 */

#include <cstddef>
#include <utility>
#include <vector>

#include "plane.h"
#include "reachable_velocity.h"
#include "vector3.h"

namespace beyond_the_stars::avoidance_detail {
class ReciprocalSimulator;

/**
 * @brief Defines an agent in the simulation.
 */
class Agent {
 private:
  /**
   * @brief     Constructs an agent instance.
   * @param[in] sim The simulator instance.
   */
  explicit Agent(ReciprocalSimulator *sim);

  /**
   * @brief Destroys this agent instance.
   */
  ~Agent();

  /**
   * @brief Computes the neighbors of this agent.
   */
  void computeNeighbors();

  /**
   * @brief Computes the new velocity of this agent.
   */
  void computeNewVelocity();

  /**
   * @brief     Inserts an agent neighbor into the set of neighbors of this
   *            agent.
   * @param[in] agent   A pointer to the agent to be inserted.
   * @param[in] rangeSq The squared range around this agent.
   */
  void insertAgentNeighbor(const Agent *agent,
                           float &rangeSq); /* NOLINT(runtime/references) */

  /**
   * @brief Updates the three-dimensional position and three-dimensional
   *        velocity of this agent.
   */
  void update();
  Vector3 proposedPosition() const;

  float supportRadius(const Vector3 &direction) const;

  Agent(const Agent &other) = delete;
  Agent(Agent &&other) = delete;
  Agent &operator=(const Agent &other) = delete;
  Agent &operator=(Agent &&other) = delete;

  bool velocityCertified_{true};
  std::size_t projectionIterations_{};
  std::optional<ReciprocalMotion> motion_;
  Vector3 newVelocity_;
  Vector3 position_;
  Vector3 prefVelocity_;
  Vector3 velocityPlaneNormal_;
  Vector3 velocity_;
  ReciprocalSimulator *sim_;
  std::size_t id_;
  std::size_t maxNeighbors_;
  float maxSpeed_;
  float neighborDist_;
  float radius_;
  int shapeType_;
  float shapeRadius_;
  float shapeHalfHeight_;
  Vector3 shapeHalfExtents_;
  Vector3 shapeForward_;
  Vector3 shapeUp_;
  float timeHorizon_;
  std::vector<std::pair<float, const Agent *> > agentNeighbors_;
  std::vector<Plane> orcaPlanes_;

  friend class KdTree;
  friend class ReciprocalSimulator;
};
} /* namespace beyond_the_stars::avoidance_detail */

#endif /* BTS_AVOIDANCE_AGENT_H_ */
