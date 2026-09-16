// SPDX-FileCopyrightText: 2008 University of North Carolina at Chapel Hill
// SPDX-License-Identifier: Apache-2.0
// Substantially modified by BeyondTheStars contributors in 2026.

#include "reciprocal_simulator.h"

#include <cstddef>

#ifdef _OPENMP
#include <omp.h>
#endif /* _OPENMP */

#include "agent.h"
#include "kd_tree.h"
#include "plane.h"
#include "vector3.h"

namespace beyond_the_stars::avoidance_detail {
ReciprocalSimulator::ReciprocalSimulator()
    : defaultAgent_(nullptr),
      kdTree_(new KdTree(this)),
      globalTime_(0.0F),
      timeStep_(0.0F) {}

ReciprocalSimulator::ReciprocalSimulator(float timeStep, float neighborDist,
                           std::size_t maxNeighbors, float timeHorizon,
                           float radius, float maxSpeed,
                           const Vector3 &velocity)
    : defaultAgent_(new Agent(this)),
      kdTree_(new KdTree(this)),
      globalTime_(0.0F),
      timeStep_(timeStep) {
  defaultAgent_->maxNeighbors_ = maxNeighbors;
  defaultAgent_->maxSpeed_ = maxSpeed;
  defaultAgent_->neighborDist_ = neighborDist;
  defaultAgent_->radius_ = radius;
  defaultAgent_->shapeRadius_ = radius;
  defaultAgent_->timeHorizon_ = timeHorizon;
  defaultAgent_->velocity_ = velocity;
}

ReciprocalSimulator::~ReciprocalSimulator() {
  delete defaultAgent_;
  delete kdTree_;

  for (Agent* agent : agents_) {
    delete agent;
  }
}

std::size_t ReciprocalSimulator::getAgentNumAgentNeighbors(std::size_t agentNo) const {
  return agents_[agentNo]->agentNeighbors_.size();
}

std::size_t ReciprocalSimulator::getAgentAgentNeighbor(std::size_t agentNo,
                                                std::size_t neighborNo) const {
  return agents_[agentNo]->agentNeighbors_[neighborNo].second->id_;
}

std::size_t ReciprocalSimulator::getAgentNumORCAPlanes(std::size_t agentNo) const {
  return agents_[agentNo]->orcaPlanes_.size();
}

const Plane &ReciprocalSimulator::getAgentORCAPlane(std::size_t agentNo,
                                             std::size_t planeNo) const {
  return agents_[agentNo]->orcaPlanes_[planeNo];
}

void ReciprocalSimulator::removeAgent(std::size_t agentNo) {
  delete agents_[agentNo];
  agents_[agentNo] = agents_.back();
  agents_.pop_back();
}

std::size_t ReciprocalSimulator::addAgent(const Vector3 &position) {
  if (defaultAgent_ == nullptr) {
    return invalidAgentIndex;
  }

  Agent *agent = new Agent(this);

  agent->position_ = position;
  agent->maxNeighbors_ = defaultAgent_->maxNeighbors_;
  agent->maxSpeed_ = defaultAgent_->maxSpeed_;
  agent->neighborDist_ = defaultAgent_->neighborDist_;
  agent->radius_ = defaultAgent_->radius_;
  agent->shapeType_ = defaultAgent_->shapeType_;
  agent->shapeRadius_ = defaultAgent_->shapeRadius_;
  agent->shapeHalfHeight_ = defaultAgent_->shapeHalfHeight_;
  agent->shapeHalfExtents_ = defaultAgent_->shapeHalfExtents_;
  agent->shapeForward_ = defaultAgent_->shapeForward_;
  agent->shapeUp_ = defaultAgent_->shapeUp_;
  agent->timeHorizon_ = defaultAgent_->timeHorizon_;
  agent->velocity_ = defaultAgent_->velocity_;

  agent->id_ = agents_.size();

  agents_.push_back(agent);

  return agents_.size() - 1U;
}

std::size_t ReciprocalSimulator::addAgent(const Vector3 &position, float neighborDist,
                                   std::size_t maxNeighbors, float timeHorizon,
                                   float radius, float maxSpeed,
                                   const Vector3 &velocity) {
  Agent *agent = new Agent(this);

  agent->position_ = position;
  agent->maxNeighbors_ = maxNeighbors;
  agent->maxSpeed_ = maxSpeed;
  agent->neighborDist_ = neighborDist;
  agent->radius_ = radius;
  agent->shapeRadius_ = radius;
  agent->timeHorizon_ = timeHorizon;
  agent->velocity_ = velocity;

  agent->id_ = agents_.size();

  agents_.push_back(agent);

  return agents_.size() - 1U;
}

void ReciprocalSimulator::doStep() {
  kdTree_->buildAgentTree();

#ifdef _OPENMP
#pragma omp parallel for
#endif /* _OPENMP */
  // NOLINTNEXTLINE(modernize-loop-convert): OpenMP requires a canonical index loop.
  for (std::size_t i = 0; i < agents_.size(); ++i) {
    agents_[i]->computeNeighbors();
    agents_[i]->computeNewVelocity();
  }

#ifdef _OPENMP
#pragma omp parallel for
#endif /* _OPENMP */
  // NOLINTNEXTLINE(modernize-loop-convert): OpenMP requires a canonical index loop.
  for (std::size_t i = 0; i < agents_.size(); ++i) {
    agents_[i]->update();
  }

  globalTime_ += timeStep_;
}

std::size_t ReciprocalSimulator::getAgentMaxNeighbors(std::size_t agentNo) const {
  return agents_[agentNo]->maxNeighbors_;
}

float ReciprocalSimulator::getAgentMaxSpeed(std::size_t agentNo) const {
  return agents_[agentNo]->maxSpeed_;
}

float ReciprocalSimulator::getAgentNeighborDist(std::size_t agentNo) const {
  return agents_[agentNo]->neighborDist_;
}

const Vector3 &ReciprocalSimulator::getAgentPosition(std::size_t agentNo) const {
  return agents_[agentNo]->position_;
}

const Vector3 &ReciprocalSimulator::getAgentPrefVelocity(std::size_t agentNo) const {
  return agents_[agentNo]->prefVelocity_;
}

float ReciprocalSimulator::getAgentRadius(std::size_t agentNo) const {
  return agents_[agentNo]->radius_;
}

float ReciprocalSimulator::getAgentTimeHorizon(std::size_t agentNo) const {
  return agents_[agentNo]->timeHorizon_;
}

const Vector3 &ReciprocalSimulator::getAgentVelocity(std::size_t agentNo) const {
  return agents_[agentNo]->velocity_;
}

void ReciprocalSimulator::setAgentDefaults(float neighborDist,
                                    std::size_t maxNeighbors, float timeHorizon,
                                    float radius, float maxSpeed,
                                    const Vector3 &velocity) {
  if (defaultAgent_ == nullptr) {
    defaultAgent_ = new Agent(this);
  }

  defaultAgent_->maxNeighbors_ = maxNeighbors;
  defaultAgent_->maxSpeed_ = maxSpeed;
  defaultAgent_->neighborDist_ = neighborDist;
  defaultAgent_->radius_ = radius;
  defaultAgent_->timeHorizon_ = timeHorizon;
  defaultAgent_->velocity_ = velocity;
}

void ReciprocalSimulator::setAgentMaxNeighbors(std::size_t agentNo,
                                        std::size_t maxNeighbors) {
  agents_[agentNo]->maxNeighbors_ = maxNeighbors;
}

void ReciprocalSimulator::setAgentMaxSpeed(std::size_t agentNo, float maxSpeed) {
  agents_[agentNo]->maxSpeed_ = maxSpeed;
}

void ReciprocalSimulator::setAgentNeighborDist(std::size_t agentNo,
                                        float neighborDist) {
  agents_[agentNo]->neighborDist_ = neighborDist;
}

void ReciprocalSimulator::setAgentPosition(std::size_t agentNo,
                                    const Vector3 &position) {
  agents_[agentNo]->position_ = position;
}

void ReciprocalSimulator::setAgentPrefVelocity(std::size_t agentNo,
                                        const Vector3 &prefVelocity) {
  agents_[agentNo]->prefVelocity_ = prefVelocity;
}

void ReciprocalSimulator::setAgentRadius(std::size_t agentNo, float radius) {
  agents_[agentNo]->radius_ = radius;
  agents_[agentNo]->shapeRadius_ = radius;
}

void ReciprocalSimulator::setAgentShape(
    std::size_t agentNo, int shapeType, float shapeRadius, float halfHeight,
    const Vector3 &halfExtents, const Vector3 &forward, const Vector3 &up) {
  Agent *const agent = agents_[agentNo];
  agent->shapeType_ = shapeType;
  agent->shapeRadius_ = shapeRadius;
  agent->shapeHalfHeight_ = halfHeight;
  agent->shapeHalfExtents_ = halfExtents;
  agent->shapeForward_ = normalize(forward);
  agent->shapeUp_ = normalize(up);
}

void ReciprocalSimulator::setAgentVelocityPlane(std::size_t agentNo, const Vector3 &normal) {
  agents_[agentNo]->velocityPlaneNormal_ = normal;
}

void ReciprocalSimulator::setAgentTimeHorizon(std::size_t agentNo, float timeHorizon) {
  agents_[agentNo]->timeHorizon_ = timeHorizon;
}

void ReciprocalSimulator::setAgentVelocity(std::size_t agentNo,
                                    const Vector3 &velocity) {
  agents_[agentNo]->velocity_ = velocity;
}
} /* namespace beyond_the_stars::avoidance_detail */
