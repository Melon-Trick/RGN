/*
 * kd_tree.h
 * Derived from RVO2-3D.
 *
 * SPDX-FileCopyrightText: 2008 University of North Carolina at Chapel Hill
 * SPDX-License-Identifier: Apache-2.0
 *
 * Modified by BeyondTheStars contributors in 2026:
 * renamed and integrated into the private reciprocal-avoidance module.
 */

#ifndef BTS_AVOIDANCE_KD_TREE_H_
#define BTS_AVOIDANCE_KD_TREE_H_

/**
 * @file  kd_tree.h
 * @brief Contains the KdTree class.
 */

#include <cstddef>
#include <vector>

namespace beyond_the_stars::avoidance_detail {
class Agent;
class ReciprocalSimulator;

/**
 * @brief Defines a k-D tree for agents in the simulation.
 */
class KdTree {
 private:
  class AgentTreeNode;

  /**
   * @brief     Constructs a k-D tree instance.
   * @param[in] sim The simulator instance.
   */
  explicit KdTree(ReciprocalSimulator *sim);

  /**
   * @brief Destroys this k-D tree instance.
   */
  ~KdTree();

  /**
   * @brief Builds an agent k-D tree.
   */
  void buildAgentTree();

  /**
   * @brief     Recursive function to build a k-D tree.
   * @param[in] begin The beginning k-D tree node.
   * @param[in] end   The ending k-D tree node.
   * @param[in] node  The current k-D tree node.
   */
  void buildAgentTreeRecursive(std::size_t begin, std::size_t end,
                               std::size_t node);

  /**
   * @brief     Computes the agent neighbors of the specified agent.
   * @param[in] agent   A pointer to the agent for which agent neighbors are to
   *                    be computed.
   * @param[in] rangeSq The squared range around the agent.
   */
  void computeAgentNeighbors(Agent *agent, float rangeSq) const;

  /**
   * @brief         Recursive function to compute the neighbors of the specified
   *                agent.
   * @param[in]     agent   A pointer to the agent for which neighbors are to be
   *                        computed.
   * @param[in,out] rangeSq The squared range around the agent.
   * @param[in]     node    The current k-D tree node.
   */

  void queryAgentTreeRecursive(Agent *agent,
                               float &rangeSq, /* NOLINT(runtime/references) */
                               std::size_t node) const;

  /* Not implemented. */
  KdTree(const KdTree &other);

  /* Not implemented. */
  KdTree &operator=(const KdTree &other);

  std::vector<Agent *> agents_;
  std::vector<AgentTreeNode> agentTree_;
  ReciprocalSimulator *sim_;

  friend class Agent;
  friend class ReciprocalSimulator;
};
} /* namespace beyond_the_stars::avoidance_detail */

#endif /* BTS_AVOIDANCE_KD_TREE_H_ */
