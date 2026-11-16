// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>

namespace rgn_java::steering {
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

// Compatibility accounting for the public Java wire counter. Layout is measured
// where the original C records are defined, with no ABI payload passed from JNI.
StandaloneWireLayout standaloneWireLayout() noexcept;

bool weightedTermsFit(std::size_t terms, std::size_t conversionBytes) noexcept;
bool weightedMotionsFit(std::size_t terms,
                        std::size_t motions,
                        std::size_t conversionBytes) noexcept;

rgn::SteeringEvaluation evaluateStandalone(const rgn::SteeringSettings&,
                                           rgn::SourceRevision,
                                           const rgn::MovementState&,
                                           double interval,
                                           std::optional<rgn::SteeringEpoch>,
                                           std::span<const rgn::SteeringTerm>,
                                           const rgn::SteeringComposition*,
                                           rgn::WorkBudget&,
                                           const rgn::SteeringRegistry* = nullptr);
}
