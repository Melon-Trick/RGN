// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>

namespace rgn_java::steering {
struct FieldWireLayout {
    std::size_t observation, report, vector, surface, plane, terrain, climb, revision;
};
// Historical admission sizes, shared without passing any C records through JNI.
FieldWireLayout fieldWireLayout() noexcept;

struct SideWireLayout {
    std::size_t guide, report, passing;
};
SideWireLayout sideWireLayout() noexcept;

struct SectionWireLayout {
    std::size_t lane, corridor, query, report;
};
SectionWireLayout sectionWireLayout() noexcept;

struct TargetWireLayout {
    std::size_t leadReport, interceptionReport, offsetReport, poseReport;
    std::size_t target, motion, epoch, lead, prediction, scalar, vector, frame, localPose;
};
TargetWireLayout targetWireLayout() noexcept;

struct CollectionTargetWireLayout {
    std::size_t trail, trailSample, region, targetReport, destinations, randomPointReport;
    std::size_t wander, wanderReport, vector;
};
CollectionTargetWireLayout collectionTargetWireLayout() noexcept;

struct CompositionWireLayout {
    std::size_t basic, extended, extendedReport, selectionReport, springRequest;
    std::size_t vector, target, facing, facingObservation, displacement;
    std::size_t planeCorrection, drive, normalVelocity, radius, ellipse, frame, lead, angular;
};
struct SelectionWireLayout {
    std::size_t selection, guarded, condition, node;
};
struct StandaloneWireLayout {
    std::size_t input, epoch, scalar, prediction, range, facing, report, term, motion, spring;
    CompositionWireLayout composition;
    SelectionWireLayout selection;
};

StandaloneWireLayout standaloneWireLayout() noexcept;
}
