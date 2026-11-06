// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation/local_steering.h"
#include <cstdio>
#include <stdexcept>

using namespace rgn;
using namespace rgn::studio;

namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

void run(SceneDomain domain, LocalSteeringScene mode) {
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto& memory = *std::pmr::new_delete_resource();
    const PreviewScene scene(localSteeringPreview(domain), {ground, volume}, {1, 1}, memory);
    LocalSteeringControl control(scene, mode, localSteeringSettings(domain, mode), memory);
    const auto initial = control.view();
    require(initial.steeringTarget && initial.companion && !initial.observation.owner,
            "unstarted view uses scene and neighbor observations");
    require(!control.request(JourneyAction::planForward)
                && !control.requestEdit(scene.definition(), control.settings()),
            "scripted scene excludes simultaneous route commands and edits");
    const auto step = control.settings().physicalStep;
    control.frame(step / 2);
    require(control.view().observation.version == initial.observation.version
                && !control.finished(),
            "partial frame time does not apply a command");
    bool sawSecondPhase = false;
    for (unsigned i = 0; i < 32 && !control.finished(); ++i) {
        control.frame(step);
        const auto report = control.report();
        const auto view = control.view();
        if (report.localSteering->targetChanged && report.phase == JourneyPhase::executing) {
            require(report.localSteering->boundary->owner
                        && view.observation.owner == report.localSteering->boundary->owner
                        && view.steeringTarget->position != initial.steeringTarget->position,
                    "changed target keeps the same execution authority");
            sawSecondPhase = true;
        }
        if (report.phase == JourneyPhase::failed)
            break;
    }
    const auto report = control.report();
    const auto view = control.view();
    const auto& local = *report.localSteering;
    if (!report.problem.empty())
        std::fprintf(stderr,
                     "%.*s (%u/%u)\n",
                     static_cast<int>(report.problem.size()),
                     report.problem.data(),
                     unsigned(report.execution.movement),
                     unsigned(report.execution.refusal));
    require(control.finished() && local.boundary && local.boundary->owner
                && view.observation.state.position != initial.observation.state.position
                && view.companion->state.position != initial.companion->state.position
                && bool(view.observation.state.support) == (domain == SceneDomain::ground),
            "physical body and independently moving peer are visible");
    const auto& boundary = *local.boundary;
    const auto& external = *report.external;
    const auto& body = view.observation;
    require(external.receipt.has_value(), "the view reports the actual last command receipt");
    if (mode == LocalSteeringScene::retarget) {
        require(sawSecondPhase && report.phase == JourneyPhase::completed && !body.owner
                    && body.time > boundary.time
                    && body.state.position.z > boundary.state.position.z && external.sampled
                    && view.companion->time == body.time
                    && external.receipt->status == ExecutionReceiptStatus::applied,
                "changed direction was integrated and the latest peer sample is displayed");
    } else {
        require(!local.targetChanged && !external.sampled && view.companion->time < boundary.time,
                "the missing peer sample freezes the last displayed observation");
        if (mode == LocalSteeringScene::signalLoss) {
            require(report.phase == JourneyPhase::stopped && !body.owner && external.boundsValid
                        && body.state.velocity == Vec3{} && body.time > boundary.time
                        && body.state.position.x > boundary.state.position.x
                        && external.receipt->status == ExecutionReceiptStatus::applied,
                    "the fallback moved and stopped the body before releasing its owner");
        } else {
            require(report.phase == JourneyPhase::failed && local.proofRevoked
                        && !external.boundsValid && body.owner == boundary.owner
                        && body.state == boundary.state && body.time == boundary.time
                        && external.receipt->status == ExecutionReceiptStatus::unknown,
                    "revoked proof leaves the stop pending and applies no movement");
        }
    }
}
}

int main(int argc, char** argv) {
    try {
        const std::string_view category = argc == 2 ? argv[1] : "";
        if (category == "ground")
            run(SceneDomain::ground, LocalSteeringScene::retarget);
        else if (category == "volume")
            run(SceneDomain::volume, LocalSteeringScene::retarget);
        else if (category == "signal-loss" || category == "revoked") {
            const auto mode = category == "signal-loss" ? LocalSteeringScene::signalLoss
                                                        : LocalSteeringScene::revoked;
            for (const auto domain : {SceneDomain::ground, SceneDomain::volume})
                run(domain, mode);
        } else
            return 1;
    } catch (const std::exception& problem) {
        std::fprintf(stderr, "%s\n", problem.what());
        return 1;
    }
}
