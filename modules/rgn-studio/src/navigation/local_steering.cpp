// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "local_steering.h"
#include "frame_clock.h"
#include <cmath>
#include <stdexcept>
#include <utility>

namespace rgn::studio {
namespace {
constexpr MovementBody body{1};
constexpr SourceRevision authority{31, 1}, modelRevision{32, 1};
constexpr std::uint64_t boundaryIdentity = 33;

NavigationConfiguration configure(const JourneySettings& journey,
                                  const SteeringSettings& steering,
                                  const AvoidanceTraceLimits& trace,
                                  SourceRevision revision) {
    NavigationSettings values{journey.strategy,
                              journey.searchLimits,
                              journey.checks,
                              journey.sequenceLimits,
                              journey.execution,
                              journey.maximumPathBytes};
    values.steering = steering;
    values.steeringAvoidance = AvoidancePhaseSettings{
        trace.frame, trace.trackingError, trace.maximumNeighbors, trace.maximumSubdivision};
    auto result = NavigationConfigurationBuilder()
                      .common(values, revision)
                      .requestPolicy({})
                      .resolve(revision, journey.maximumStrategyKeyLength);
    if (!result.configuration)
        throw std::invalid_argument("Invalid local steering configuration");
    return std::move(*result.configuration);
}
}

LocalSteeringControl::LocalSteeringControl(const PreviewScene& scene,
                                           LocalSteeringScene scenario,
                                           LocalSteeringSettings config,
                                           std::pmr::memory_resource& memory)
    : scenario_(scenario), settings_(std::move(config.journey)), duration_(config.duration),
      markerRadius_(config.markerRadius), retargetOffset_(config.retargetOffset),
      plane_(scene.definition().domain == SceneDomain::ground
                 ? std::optional{AvoidanceVelocityPlane{{0, 1, 0}, 0, 0}}
                 : std::nullopt),
      memory_(memory), world_(makeSceneWorld(scene, settings_, body, true)),
      neighbor_(world_.physics.shape, config.neighbor),
      host_(world_,
            world_,
            body,
            {scene.definition().spawn, {}, world_.contact(scene.definition().spawn, {}), 0},
            settings_.physics,
            nullptr,
            nullptr,
            &neighbor_,
            simulation::ForceLocalSettings{
                config.neighbor.trace.frame, boundaryIdentity, config.maximumBrakeDuration}),
      steeringWorld_(host_),
      configuration_(
          configure(settings_, config.steering, config.neighbor.trace, scene.revision())),
      model_(MovementBuilder(plane_ ? settings_.walk : settings_.volume.value().movement)
                 .build(modelRevision)
                 .model),
      navigation_(settings_.navigationWork), physics_(settings_.physicalWork),
      physical_{physics_, memory} {
    if (!model_ || (plane_ && !host_.snapshot().state.support) || !std::isfinite(duration_)
        || duration_ <= 0 || !std::isfinite(markerRadius_) || markerRadius_ <= 0)
        throw std::invalid_argument("Invalid local steering scene");
    builder_.body(body, steeringWorld_).configuration(configuration_);
    intent_.target.position = scene.definition().goal;
    intent_.linear = steeringAlgorithms::seek;
    observePeer();
}

bool LocalSteeringControl::running() const noexcept {
    return phase_ == JourneyPhase::idle || phase_ == JourneyPhase::executing
           || phase_ == JourneyPhase::stopping;
}

bool LocalSteeringControl::finished() const noexcept {
    switch (scenario_) {
        case LocalSteeringScene::retarget:
            return phase_ == JourneyPhase::completed && targetChanged_ && !host_.snapshot().owner;
        case LocalSteeringScene::signalLoss:
            return phase_ == JourneyPhase::stopped && !host_.snapshot().owner && problem_.empty();
        case LocalSteeringScene::revoked:
            return proofRevoked_;
        case LocalSteeringScene::none:
            return false;
    }
    return false;
}

void LocalSteeringControl::frame(double elapsed) {
    if (!running())
        return;
    if (!advanceFrameClock(
            elapsed,
            settings_,
            backlog_,
            [&] { return running(); },
            [&] { return host_.snapshot().time; },
            [&] { advance(); }))
        fail("Horloge locale invalide");
}

void LocalSteeringControl::advance() {
    if (phase_ == JourneyPhase::idle) {
        prepare();
    } else if (phase_ == JourneyPhase::stopping) {
        settleStop();
    } else if (!boundary_ && host_.snapshot().time >= duration_) {
        continueAtBoundary();
    } else {
        const auto next = execution_->propose(host_.snapshot(), settings_.physicalStep);
        if (next.command)
            submit(*next.command);
        else
            fail("Commande locale indisponible", next.update.report.problem);
    }
    observePeer();
}

void LocalSteeringControl::prepare() {
    WorkContext context{navigation_, memory_};
    const auto sample = neighbor_.sample(host_.snapshot(), context);
    const auto permit = steeringWorld_.boundaryPermit();
    if (!sample.population || !permit) {
        fail("Preparation locale sans echantillon ou permis");
        return;
    }
    const AvoidancePhaseInput input{*sample.population, 0, {}, nullptr, true, plane_};
    const auto built = builder_.buildSteeringExecution(execution_,
                                                       steeringWorld_,
                                                       model_,
                                                       registry_,
                                                       intent_,
                                                       host_.snapshot(),
                                                       duration_,
                                                       authority,
                                                       navigation_,
                                                       memory_,
                                                       &input,
                                                       permit);
    if (built.status != MovementStatus::ready) {
        fail("Preparation locale refusee",
             {ExecutionIssue::movementFailure, built.status, built.refusal});
        return;
    }
    phase_ = JourneyPhase::executing;
}

void LocalSteeringControl::continueAtBoundary() {
    boundary_ = host_.snapshot();
    if (boundary_->owner != authority) {
        fail("Controle absent au changement de phase");
        return;
    }
    WorkContext context{navigation_, memory_};
    const auto sample = neighbor_.sample(*boundary_, context);
    if (sample.population) {
        intent_.target.position = boundary_->state.position + retargetOffset_;
        targetChanged_ = true;
    }
    const auto input =
        sample.population
            ? std::optional{AvoidancePhaseInput{*sample.population, 0, {}, nullptr, true, plane_}}
            : std::nullopt;
    const auto next = builder_.continueSteeringExecution(*execution_,
                                                         steeringWorld_,
                                                         model_,
                                                         registry_,
                                                         intent_,
                                                         *boundary_,
                                                         duration_,
                                                         input ? &*input : nullptr);
    if (next.proposal.command) {
        submit(*next.proposal.command);
        return;
    }
    if (!next.proposal.update.report.interruptionRequested) {
        fail("Continuation locale refusee", next.proposal.update.report.problem);
        return;
    }
    const auto expectedLoss = scenario_ != LocalSteeringScene::retarget
                              && next.preparation.status == MovementStatus::missingData
                              && !neighbor_.observationsAvailable(boundary_->time);
    if (!expectedLoss) {
        problem_ = "Continuation locale refusee";
        executionProblem_ = next.proposal.update.report.problem;
    }
    if (expectedLoss && scenario_ == LocalSteeringScene::revoked)
        neighbor_.revokeBounds();
    const auto stop = execution_->propose(*boundary_, settings_.physicalStep);
    if (!stop.command || stop.command->kind() != MovementCommandKind::interrupt) {
        fail("Interruption locale indisponible", stop.update.report.problem);
        return;
    }
    submit(*stop.command);
}

void LocalSteeringControl::submit(const MovementCommand& command) {
    if (command.execution() != authority) {
        fail("Changement de proprietaire local");
        return;
    }
    receipt_ = host_.submit(command, physical_);
    const auto update = execution_->acknowledge(*receipt_);
    if (command.kind() == MovementCommandKind::interrupt
        && update.event == ExecutionEvent::awaitingReceipt
        && receipt_->status == ExecutionReceiptStatus::unknown) {
        phase_ = JourneyPhase::stopping;
    } else if (update.event == ExecutionEvent::completed
               && receipt_->status == ExecutionReceiptStatus::applied && !host_.snapshot().owner) {
        phase_ = JourneyPhase::completed;
    } else if ((update.event != ExecutionEvent::began && update.event != ExecutionEvent::advanced)
               || receipt_->status != ExecutionReceiptStatus::applied
               || host_.snapshot().owner != authority) {
        fail("Commande locale refusee", update.report.problem);
    }
}

void LocalSteeringControl::settleStop() {
    try {
        host_.safetyTick(settings_.physicalStep, physical_);
    } catch (const std::runtime_error&) {
        const auto problem = host_.physicsProblem();
        const auto now = host_.snapshot();
        proofRevoked_ = !neighbor_.boundsRevision() && problem.movement == MovementStatus::stale
                        && now.owner == boundary_->owner && now.time == boundary_->time
                        && now.version == boundary_->version && now.state == boundary_->state;
        fail(proofRevoked_ ? "Preuve revoquee : arret non confirme" : "Freinage local refuse",
             problem);
        return;
    }
    if (host_.snapshot().owner)
        return;
    receipt_ = host_.reconcile(receipt_->execution, receipt_->sequence, physical_);
    const auto update = execution_->acknowledge(*receipt_);
    if (update.event == ExecutionEvent::interrupted && host_.snapshot().state.velocity == Vec3{})
        phase_ = JourneyPhase::stopped;
    else
        fail("Arret local non confirme", update.report.problem);
}

void LocalSteeringControl::fail(std::string_view problem, ExecutionProblem details) {
    problem_ = problem;
    executionProblem_ = details;
    phase_ = JourneyPhase::failed;
}

void LocalSteeringControl::observePeer() {
    const auto time = host_.snapshot().time;
    if (neighbor_.observationsAvailable(time))
        peer_ = neighbor_.observe(time);
}

JourneyReport LocalSteeringControl::report() const noexcept {
    return {.phase = phase_,
            .playing = running(),
            .navigationWork = navigation_.used(),
            .physicalWork = physics_.used(),
            .backlog = backlog_,
            .action = targetChanged_ ? 1u : 0u,
            .problem = problem_,
            .execution = executionProblem_,
            .external = ExternalInspection{neighbor_.observationsAvailable(host_.snapshot().time),
                                           neighbor_.boundsRevision().has_value(),
                                           receipt_},
            .localSteering = LocalSteeringInspection{targetChanged_, proofRevoked_, boundary_}};
}

JourneyView LocalSteeringControl::view() const noexcept {
    return {.observation = host_.snapshot(),
            .prediction = {},
            .companion = peer_,
            .companionParts = neighbor_.parts(),
            .steeringTarget = SteeringTargetView{intent_.target.position, markerRadius_}};
}
} // namespace rgn::studio
