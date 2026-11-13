// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/objects.h"
#include <rgn/navigation/configuration.h>
#include <array>
namespace rgn_java::jni::configuration {
using Issue = rgn::ConfigurationStatus;
inline const char* statusName(Issue issue) {
    switch (issue) {
        case Issue::ready:
            return "READY";
        case Issue::keyLimit:
        case Issue::collectionLimit:
        case Issue::memoryLimit:
            return "MEMORY_LIMIT";
        case Issue::workLimit:
            return "WORK_LIMIT";
        case Issue::allocationFailure:
            return "ALLOCATION_FAILURE";
        case Issue::callbackFailure:
            return "CALLBACK_FAILURE";
        case Issue::forbiddenOverride:
            return "REFUSED";
        default:
            return "INVALID";
    }
}
inline jobject issueValue(JNIEnv& env, Issue issue) {
    constexpr std::array names{std::pair{Issue::ready, "NONE"},
                               std::pair{Issue::invalidSettings, "INVALID"},
                               std::pair{Issue::forbiddenOverride, "FORBIDDEN_OVERRIDE"},
                               std::pair{Issue::keyLimit, "KEY_LIMIT"},
                               std::pair{Issue::allocationFailure, "ALLOCATION_FAILURE"},
                               std::pair{Issue::movement, "MOVEMENT"},
                               std::pair{Issue::resourcesRequired, "RESOURCES_REQUIRED"},
                               std::pair{Issue::collectionLimit, "COLLECTION_LIMIT"},
                               std::pair{Issue::workLimit, "WORK_LIMIT"},
                               std::pair{Issue::memoryLimit, "MEMORY_LIMIT"},
                               std::pair{Issue::callbackFailure, "CALLBACK_FAILURE"}};
    for (const auto& entry : names)
        if (entry.first == issue)
            return enumValue(env,
                             "rgn/navigation/configuration/ConfigurationIssue",
                             entry.second,
                             "Lrgn/navigation/configuration/ConfigurationIssue;");
    throw std::invalid_argument("Unknown native configuration issue");
}
}
