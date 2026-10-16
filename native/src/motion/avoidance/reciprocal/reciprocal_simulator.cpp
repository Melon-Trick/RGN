#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/foundation/navigation_shape.h>
#include <rgn/motion/constraints/axial_body_projection.h>
#include <span>
// SPDX-FileCopyrightText: 2008 University of North Carolina at Chapel Hill
// SPDX-License-Identifier: Apache-2.0
// Substantially modified by RGN contributors in 2026.

#include "reciprocal_simulator.h"
#include <rgn/motion/avoidance/reciprocal/separation_rounding.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <reachable_velocity.h>
#include <utility>

#ifdef _OPENMP
#include <omp.h>
#endif /* _OPENMP */

#include "agent.h"
#include "kd_tree.h"
#include "plane.h"
#include "vector3.h"

namespace rgn::avoidance_detail {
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

bool ReciprocalSimulator::prepareStep() {
  observedMaximumSpeed_=0;observedMaximumRadius_=0;
  for(const auto* agent:agents_){observedMaximumSpeed_=std::max(observedMaximumSpeed_,agent->maxSpeed_);observedMaximumRadius_=std::max(observedMaximumRadius_,agent->radius_);}
  kdTree_->buildAgentTree();

#ifdef _OPENMP
#pragma omp parallel for
#endif /* _OPENMP */
  // NOLINTNEXTLINE(modernize-loop-convert): OpenMP requires a canonical index loop.
  for (std::size_t i = 0; i < agents_.size(); ++i) {
    agents_[i]->computeNeighbors();
    agents_[i]->computeNewVelocity();
  }

  return certifyProposedStep();
}
bool ReciprocalSimulator::prepareVelocities(std::span<const Vec3> velocities) {
  if(velocities.size()!=agents_.size())return false;
  for(std::size_t i=0;i<agents_.size();++i){
    auto& agent=*agents_[i];
    const auto& requested=velocities[i];
    const Vector3 velocity(requested.x,requested.y,requested.z);
    agent.projectionIterations_=0;
    if(agent.motion_){
      agent.velocityCertified_=reachableVelocity({}, {}, agent.position_, agent.velocity_,
          velocity, agent.velocityPlaneNormal_,agent.maxSpeed_,*agent.motion_,timeStep_,
          agent.newVelocity_,agent.projectionIterations_) && agent.newVelocity_==velocity;
    }else{
      agent.newVelocity_=velocity;
      agent.velocityCertified_=requested==Vec3{} && agent.velocity_==Vector3{};
    }
  }
  return certifyProposedStep();
}
bool ReciprocalSimulator::certifyProposedStep() {
  failedAgent_=invalidAgentIndex;projectionIterations_=0;collisionRejected_=false;
  for(std::size_t i=0;i<agents_.size();++i){projectionIterations_+=agents_[i]->projectionIterations_;if(!agents_[i]->velocityCertified_ && failedAgent_==invalidAgentIndex)failedAgent_=i;}
  if(failedAgent_!=invalidAgentIndex)return false;
  // Without physical participants every pair below is excluded. Avoid enumerating
  // that quadratic empty set while keeping all individual certifications above.
  if(std::none_of(agents_.begin(),agents_.end(),[](const Agent* agent){return agent->motion_.has_value();}))return true;
  for(std::size_t i=0;i<agents_.size();++i)for(std::size_t j=0;j<i;++j){
    const auto& first=*agents_[i];const auto& second=*agents_[j];if(!first.motion_&&!second.motion_)continue;
    const auto from=first.position_-second.position_;
    const auto delta=(first.proposedPosition()-first.position_)-(second.proposedPosition()-second.position_);
    const auto squared=absSq(delta);const float phase=squared>0?std::clamp(-(from*delta)/squared,0.F,1.F):0.F;
    const auto closest=from+phase*delta;const auto length=abs(closest);
    const auto radius=first.supportRadius(closest)+second.supportRadius(-closest);
    const auto margin=separationRoundingMargin(first.position_,second.position_);
    if(!(length>=radius+margin)){failedAgent_=i;collisionRejected_=true;return false;}
  }
  return true;
}
void ReciprocalSimulator::commitStep() {
#ifdef _OPENMP
#pragma omp parallel for
#endif /* _OPENMP */
  // NOLINTNEXTLINE(modernize-loop-convert): OpenMP requires a canonical index loop.
  for (std::size_t i = 0; i < agents_.size(); ++i) {
    agents_[i]->update();
  }

  globalTime_ += timeStep_;
}

bool ReciprocalSimulator::doStep() {
  if(!prepareStep())return false;
  commitStep();return true;
}
const Vector3& ReciprocalSimulator::proposedVelocity(std::size_t index) const {return agents_[index]->newVelocity_;}
void ReciprocalSimulator::setAgentMotion(std::size_t index,std::optional<ReciprocalMotion> motion) {
  agents_[index]->motion_=std::move(motion);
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

std::optional<motion_detail::AxialBodyProjection>
ReciprocalSimulator::axialProjection(std::size_t agentNo) const {
  const auto& agent = *agents_[agentNo];
  // Only a strict improvement over the enclosing sphere adds a certificate.
  if (agent.shapeType_ != static_cast<int>(NavigationShapeType::capsule)
      || !(agent.shapeRadius_ < agent.radius_)) return {};
  const auto& up = agent.shapeUp_;
  const auto axis = motion_detail::exactCoordinateAxis({up.x(), up.y(), up.z()});
  if (!axis) return {};
  return motion_detail::AxialBodyProjection{*axis, agent.shapeRadius_};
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
} /* namespace rgn::avoidance_detail */
