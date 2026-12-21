// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "movement_capture.h"
#include "../../motion/smoothing/detail/settings.h"

namespace rgn::navigation_detail {
// Unpublished profile draft. Each policy owns complete sections, so an
// explicit declaration cannot silently win or lose by changing call order.
struct ExpandPreset {
    const NavigationSettings& common;
    NavigationOverrides& profile;
    WorkBudget& work;

    static void check(bool valid) {
        requireCapture(valid, ConfigurationStatus::invalidSettings);
    }

    void operator()(navigationPresets::Balanced) const {}

    void operator()(navigationPresets::Responsive cap) const {
        check(!profile.smoothing && common.smoothing
              && cap.maximumSmoothingAttempts <= common.smoothing->maximumAttempts);
        // Preserve the host chain. O(P + K) work and temporary standard
        // storage for P passes and K key bytes, charged before copying.
        for (const auto& key : common.smoothing->strategies())
            requireCapture(work.consume(1) && work.consume(key.size()),
                           ConfigurationStatus::workLimit);
        profile.smoothing = common.smoothing;
        profile.smoothing->maximumAttempts = cap.maximumSmoothingAttempts;
    }

    void operator()(navigationPresets::Precise limits) const {
        const auto& target = limits.requested;
        const auto& floor = limits.observationResolution;
        const auto bounded = [](double resolution, double value, double maximum) {
            return 0 <= resolution && resolution <= value && value <= maximum;
        };
        check(!profile.execution
              && bounded(floor.position, target.position, common.execution.positionTolerance)
              && bounded(floor.velocity, target.velocity, common.execution.velocityTolerance)
              && bounded(floor.time, target.time, common.execution.timeTolerance));
        profile.execution = common.execution;
        profile.execution->positionTolerance = target.position;
        profile.execution->velocityTolerance = target.velocity;
        profile.execution->timeTolerance = target.time;
    }

    void operator()(navigationPresets::Natural) const {
        const auto& following = profile.following ? profile.following : common.following;
        check(!profile.smoothing && common.smoothing && common.smoothing->maximumAttempts
              && following && following->selection.adaptive);
        constexpr auto key = smoothingAlgorithms::adaptiveComfort;
        requireCapture(work.consume(key.size()), ConfigurationStatus::workLimit);
        profile.smoothing = smoothing_detail::copySmoothingParameters(*common.smoothing);
        profile.smoothing->strategy = key;
    }

    void operator()(navigationPresets::Fastest) const {
        check(!profile.routePreference);
        profile.routePreference = MovementRoutePreference{MovementRouteMode::fastest};
    }

    void operator()(navigationPresets::LowMemory cap) const {
        check(!profile.search && !profile.sequence && !profile.maximumPathBytes
              && cap.searchBytes <= common.search.maximumBytes
              && cap.sequenceScratchBytes <= common.sequence.maximumScratchBytes
              && cap.sequenceRetainedBytes <= common.sequence.maximumRetainedBytes
              && cap.pathBytes <= common.maximumPathBytes);
        profile.search = common.search;
        profile.search->maximumBytes = cap.searchBytes;
        profile.sequence = MovementSequenceLimits{
            common.sequence.maximumPhases, cap.sequenceScratchBytes, cap.sequenceRetainedBytes};
        profile.maximumPathBytes = cap.pathBytes;
    }
};
} // namespace rgn::navigation_detail
