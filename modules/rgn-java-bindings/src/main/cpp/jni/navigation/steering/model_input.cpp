// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "model_input.h"
#include "../profile/profile.h"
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
        const auto* local = std::get_if<rgn::SteeringConfiguration>(&owner.configuration);
        const auto modelBytes = navigation::size(source.wide("maximumBytes"));
        rgn::QuotaResource modelStorage(modelBytes, *std::pmr::new_delete_resource());
        std::size_t bytes{};
        auto result =
            movement::createSampledModel(env,
                                         observed.source,
                                         observed.body,
                                         source.object("trace", "Lrgn/movement/SampledMovement;"),
                                         modelBytes,
                                         available,
                                         local ? modelBytes : maximumConversionBytes,
                                         owner.work,
                                         local ? modelStorage : conversion,
                                         bytes,
                                         local ? movement::SampledBudget::combinedModel
                                               : movement::SampledBudget::separateConversion);
        // Sampled programs advance on integral host ticks. Keep any input
        // decoding failure (including a host exception) as the first cause.
        if (result.model && local && local->execution.maximumStep < 1)
            return {{Status::invalidInput, {}}, metadata + bytes};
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
        return {profile::findModel(*configuration, {key.data(), key.size()}, owner.work),
                metadata + key.size()};
    }
    raise(env,
          "java/lang/IllegalArgumentException",
          "An RGN model owner or phase model input is required");
    throw JavaException{};
}
}
