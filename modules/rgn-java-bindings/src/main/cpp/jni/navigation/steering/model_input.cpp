// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "model_input.h"
#include "../../movement/model.h"
#include "../../movement/values.h"
#include "../../support/text.h"
#include <rgn/movement/sampled_movement.h>
#include <algorithm>

namespace rgn_java::jni::navigation::steering_execution {
namespace {
bool instance(JNIEnv& env, jobject value, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    const bool result = env.IsInstanceOf(value, type);
    env.DeleteLocalRef(type);
    return result;
}
}
ModelResolution resolveModel(JNIEnv& env,
                             Peer& owner,
                             jobject input,
                             const rgn::MovementObservation& observed,
                             std::size_t maximumInputBytes,
                             std::size_t maximumConversionBytes,
                             rgn::QuotaResource& conversion) {
    if (instance(env, input, "rgn/internal/jni/movement/NativeModel"))
        return {{rgn::MovementStatus::ready,
                 readPeer<movement::ModelPeer>(env, input, "rgn/internal/jni/movement/NativeModel")
                     .model},
                0};
    using Status = rgn::MovementStatus;
    const auto metadata = sizeof(rgn::MovementObservation) + sizeof(rgn::SteeringSettings)
                          + sizeof(rgn::SourceRevision) + sizeof(double);
    if (maximumInputBytes < metadata)
        return {{Status::memoryLimit, {}}, 0};
    if (!owner.work.consume(1))
        return {{Status::workLimit, {}}, metadata};
    Record source(env, input);
    const auto available = maximumInputBytes - metadata;
    if (instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$DeclaredModel")) {
        const auto bytes = sizeof(rgn::MovementDescription) + sizeof(rgn::SourceRevision);
        if (available < bytes)
            return {{Status::memoryLimit, {}}, metadata};
        movement::ModelFacts facts{
            movement::readRevision(env, source.object("revision", "Lrgn/support/Revision;")),
            Status::invalidInput};
        if (!facts.revision.identity || !facts.revision.revision)
            return {{Status::invalidInput, {}}, metadata + bytes};
        const auto description = movement::description(
            env, source.object("description", "Lrgn/movement/MovementDescription;"));
        const auto model = movement::createDeclaredModel(
            env, description, nullptr, navigation::size(source.wide("maximumBytes")), facts, 0);
        return {{facts.status, model}, metadata + bytes};
    }
    if (instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$SampledModel")) {
        std::size_t bytes{};
        auto result =
            movement::createSampledModel(env,
                                         observed.source,
                                         observed.body,
                                         source.object("trace", "Lrgn/movement/SampledMovement;"),
                                         navigation::size(source.wide("maximumBytes")),
                                         available,
                                         maximumConversionBytes,
                                         owner.work,
                                         conversion,
                                         bytes);
        return {std::move(result), metadata + bytes};
    }
    if (instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$ConfiguredModel")) {
        const auto* configuration = std::get_if<rgn::NavigationConfiguration>(&owner.configuration);
        if (!configuration)
            return {{Status::unsupported, {}}, metadata};
        const auto key =
            readText(env,
                     static_cast<jstring>(source.object("key", "Ljava/lang/String;")),
                     std::min(available, navigation::size(source.wide("maximumKeyBytes"))),
                     &owner.work,
                     conversion);
        // M captured entries, K UTF-8 bytes: O(M*K) worst-case lookup, O(K)
        // conversion, no catalogue/model copy or second owner/grant. Metadata
        // and equal-length comparisons are debited before examining the key.
        // Native physical validation and shared model storage are separate.
        for (const auto& movement : configuration->movements()) {
            if (!owner.work.consume(1))
                return {{Status::workLimit, {}}, metadata + key.size()};
            const auto candidate = movement.entry->key();
            if (candidate.size() == key.size()) {
                if (!owner.work.consume(key.size()))
                    return {{Status::workLimit, {}}, metadata + key.size()};
                if (candidate == std::string_view(key.data(), key.size()))
                    return {{Status::ready, movement.entry->choice().model}, metadata + key.size()};
            }
        }
        return {{Status::unsupported, {}}, metadata + key.size()};
    }
    raise(env,
          "java/lang/IllegalArgumentException",
          "An RGN model owner or phase model input is required");
    throw JavaException{};
}
}
