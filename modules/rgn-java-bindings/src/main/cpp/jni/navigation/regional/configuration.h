// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/navigation/configuration.h>

namespace rgn_java::jni::movement {
class World;
}

namespace rgn_java::jni::navigation::regional {
struct RegionalCaps {
    std::uint64_t work, consumedWork;
    std::size_t planBytes, handleBytes, providerBytes, loadBytes, callbackBytes;
    bool admitsControls(std::size_t extraBytes = 0) const noexcept;
};
RegionalCaps readCaps(JNIEnv&, jobject limits);

struct Refinement {
    rgn::SourceRevision world, window;
    rgn::Vec3 gravity;
    RegionalCaps caps;
    std::size_t maximumLookupBytes, maximumTransferBytes;
};
bool supportsCatalogueProvider(JNIEnv&, jobject, const char* interfaceName);
rgn::ResolvedMovementLookup readMovementReference(JNIEnv&,
                                                  jstring,
                                                  rgn::SourceRevision,
                                                  const rgn::NavigationConfiguration&,
                                                  std::size_t& maximumKeyBytes,
                                                  rgn::WorkBudget&,
                                                  std::pmr::memory_resource&);
Refinement readRefinement(JNIEnv&, jobject);
rgn::SearchSourceStatus checkWorld(movement::World&, const Refinement&) noexcept;
rgn::NavigationConfigurationResult
resolveConfiguration(JNIEnv&, jobject input, jobject profile, rgn::SourceRevision);
}
