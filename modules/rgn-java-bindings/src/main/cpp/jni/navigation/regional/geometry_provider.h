// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/planning/regional_geometry_cache.h>
#include <rgn/planning/regional_movement.h>

namespace rgn_java::jni::navigation::regional {
rgn::RegionalGeometryProduct buildStreamingGeometry(JNIEnv&,
                                                    jobject,
                                                    const rgn::RegionalGeometryKey&,
                                                    rgn::RegionalGeometryReservation,
                                                    rgn::WorkBudget&,
                                                    std::pmr::memory_resource&);
rgn::RegionalMovementLoad readGeometryRegion(JNIEnv&,
                                             jclass bridge,
                                             jmethodID description,
                                             jobject result,
                                             rgn::SourceRevision,
                                             const rgn::MovementWorld&,
                                             rgn::MovementBody,
                                             std::size_t maximumTransferBytes,
                                             rgn::WorkBudget&,
                                             std::pmr::memory_resource&,
                                             const rgn::NavigationConfiguration*);
}
