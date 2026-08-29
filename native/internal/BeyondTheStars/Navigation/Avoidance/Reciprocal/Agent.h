/*
 * Agent.h
 * Derived from RVO2-3D.
 *
 * SPDX-FileCopyrightText: 2008 University of North Carolina at Chapel Hill
 * SPDX-License-Identifier: Apache-2.0
 *
 * Modified by BeyondTheStars contributors in 2026:
 * renamed and integrated into the private reciprocal-avoidance module.
 */

#ifndef BTS_AVOIDANCE_AGENT_H_
#define BTS_AVOIDANCE_AGENT_H_

/**
 * @file  Agent.h
 * @brief Contains the Agent class.
 */

#include <cstddef>
#include <utility>
#include <vector>

#include "Plane.h"
#include "Vector3.h"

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

  float supportRadius(const Vector3 &direction) const;

  /* Not implemented. */
  Agent(const Agent &other);

  /* Not implemented. */
  Agent &operator=(const Agent &other);

  Vector3 newVelocity_;
  Vector3 position_;
  Vector3 prefVelocity_;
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
