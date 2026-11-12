// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#define CREDITS 10000000
static const RgnTriangle triangles[] = {{{0, 0, 0}, {0, 0, 8}, {8, 0, 8}},
                                        {{0, 0, 0}, {8, 0, 8}, {8, 0, 0}}};
static const RgnGroundGeometryInput ground = {.revision = {7, 1},
                                              .localBounds = {{-1, -1, -1}, {9, 4, 9}},
                                              .up = rgnPositiveY,
                                              .cellSize = .5,
                                              .cellHeight = .25,
                                              .bodyHeight = 1,
                                              .bodyRadius = .2,
                                              .climb = .5,
                                              .inputError = 1e-5,
                                              .slopeDegrees = 45,
                                              .contourErrorCells = 1.3F,
                                              .edgeLengthCells = 12,
                                              .verticesPerPolygon = 6,
                                              .temporaryBytes = 1 << 22,
                                              .retainedBytes = 1 << 20,
                                              .cells = 1024};
static const RgnGroundProfileSource groundSource = {1, 1, 128, 1 << 20};
static const RgnVolumeRegionInput volume = {.localBounds = {{0, 0, 0}, {8, 8, 8}},
                                            .maximumDepth = 2,
                                            .temporaryBytes = 1 << 20,
                                            .retainedBytes = 1 << 20,
                                            .cells = 1024,
                                            .sourceBytes = 1 << 20,
                                            .sourceScratchBytes = 1 << 20,
                                            .proposalsPerState = 128};
static const RgnVolumeVariant variant = {{0, 0, 0}, 0};
static const RgnRevision worldRevision = {7, 1}, requestRevision = {22, 1};
static const RgnSessionRevisions revisions = {{23, 1}, {24, 1}};
static const RgnNavigationContextLimits limits = {0, 0, 1, 65536, CREDITS, 1024};
