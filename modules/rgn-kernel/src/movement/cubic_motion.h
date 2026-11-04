// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_models.h>
#include <array>

namespace rgn::movement_detail {
// Offsets from the request's initial position; no absolute-origin coefficients.
using Cubic=std::array<Vec3,4>;
std::optional<Cubic> controls(const MovementRequest&,const MovementProgram&) noexcept;
MovementSampleResult sampleCubic(const MovementCandidate&,double,WorkContext&);
MovementBoundsResult boundCubic(const MovementCandidate&,double,double,WorkContext&);
double velocityBound(const Cubic&,double duration,Vec3 projection={}) noexcept;
double accelerationBound(const Cubic&,double duration,Vec3 projection={},Vec3 offset={}) noexcept;
bool valid(const TranslationSettings&) noexcept;
bool valid(const JumpSettings&) noexcept;
MovementCreation translation(TranslationSettings,SourceRevision,MovementContact) noexcept;
} // namespace rgn::movement_detail
