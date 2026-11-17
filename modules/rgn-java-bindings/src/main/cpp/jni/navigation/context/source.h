// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/movement/movement_catalogue.h>
#include <rgn/navigation/domain.h>
#include <rgn/planning/movement_search.h>

namespace rgn {
class NavigationConfiguration;
}

namespace rgn_java::jni::navigation {
std::optional<rgn::NavigationSourceDomain> readSourceDomain(JNIEnv&, jobject);
std::size_t movementSourceControlBytes() noexcept;
std::shared_ptr<rgn::MovementSource>
captureMovementSource(JNIEnv&,
                      jobject,
                      rgn::MovementCatalogue,
                      std::size_t scratchBytes,
                      std::size_t callbackBytes,
                      std::pmr::memory_resource& memory = *std::pmr::new_delete_resource(),
                      const rgn::NavigationConfiguration* selection = nullptr);
}
