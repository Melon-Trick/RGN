// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "choice.h"
#include "registry.h"
#include "detail/guards.h"
#include "../../support/objects.h"
#include "../../support/text.h"
#include "../../support/sequence.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_motion_steering_NativeChoice.h"
#include <rgn/support/quota_resource.h>
#include <array>
#include <algorithm>
#include <limits>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
void require(bool value, Kind kind) {
    if (!value)
        throw Refusal{kind};
}
void reserveInput(ChoiceFacts& facts, std::size_t maximum, std::size_t count, std::size_t width) {
    // C values of width W: O(1) checked admission before O(C) conversion.
    // The aggregate logical cap is separate from PMR, shared payload and VM.
    require(facts.inputBytes <= maximum && count <= (maximum - facts.inputBytes) / width,
            Kind::memoryLimit);
    facts.inputBytes += count * width;
}
std::size_t size(jlong value) {
    if (value < 0 || static_cast<std::uint64_t>(value) > std::numeric_limits<std::size_t>::max())
        throw std::invalid_argument("Invalid steering-choice quota");
    return static_cast<std::size_t>(value);
}
const char* outcome(Kind kind) {
    switch (kind) {
        case Kind::ready:
            return "READY";
        case Kind::workLimit:
            return "WORK_LIMIT";
        case Kind::termLimit:
        case Kind::memoryLimit:
            return "MEMORY_LIMIT";
        case Kind::allocationFailure:
            return "ALLOCATION_FAILURE";
        case Kind::callbackFailure:
            return "CALLBACK_FAILURE";
        case Kind::numericRange:
            return "NUMERIC_RANGE";
        case Kind::unknownStrategy:
            return "UNSUPPORTED";
        default:
            return "INVALID";
    }
}
jobject issue(JNIEnv& env, Kind kind) {
    const char* name;
    switch (kind) {
        case Kind::ready:
            name = "NONE";
            break;
        case Kind::invalidInput:
            name = "INVALID_INPUT";
            break;
        case Kind::invalidSettings:
            name = "INVALID_SETTINGS";
            break;
        case Kind::incompatibleAxis:
            name = "INCOMPATIBLE_AXIS";
            break;
        case Kind::unknownStrategy:
            name = "UNKNOWN_STRATEGY";
            break;
        case Kind::termLimit:
            name = "TERM_LIMIT";
            break;
        case Kind::workLimit:
        case Kind::memoryLimit:
        case Kind::allocationFailure:
        case Kind::callbackFailure:
        case Kind::numericRange:
            name = "OTHER";
            break;
        default:
            throw std::invalid_argument("Unexpected steering setup/guard issue");
    }
    return enumValue(
        env, "rgn/motion/steering/Steering$Issue", name, "Lrgn/motion/steering/Steering$Issue;");
}
jobject
report(JNIEnv& env, Kind kind, const ChoiceFacts& facts, const char* statusOverride = nullptr) {
    if (env.EnsureLocalCapacity(64) != JNI_OK) {
        pending(env);
        throw std::bad_alloc();
    }
    const auto memory = [&](bool reported, const auto& value) {
        return optional(env,
                        reported ? construct(env,
                                             "rgn/internal/jni/motion/steering/NativeChoice$Memory",
                                             "(JJJ)V",
                                             static_cast<jlong>(value.residentBytes),
                                             static_cast<jlong>(value.peakBytes),
                                             static_cast<jlong>(value.quotaControlBytes))
                                 : nullptr);
    };
    const auto stats =
        construct(env,
                  "rgn/internal/jni/motion/steering/NativeChoice$Statistics",
                  "(JJJJJLjava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;)V",
                  static_cast<jlong>(facts.work),
                  static_cast<jlong>(facts.conversionPeak),
                  static_cast<jlong>(sizeof(ChoicePeer)),
                  static_cast<jlong>(facts.keyBytes),
                  static_cast<jlong>(facts.inputBytes),
                  memory(facts.recipeReported, facts.recipe),
                  memory(facts.guardsReported, facts.guards),
                  memory(facts.programReported, facts.program));
    return construct(
        env,
        "rgn/internal/jni/motion/steering/NativeChoice$Report",
        "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Lrgn/internal/jni/motion/steering/NativeChoice$Statistics;)V",
        status(env, statusOverride ? statusOverride : outcome(kind)),
        issue(env, kind),
        stats);
}
jobject build(JNIEnv& env,
              Kind kind,
              const ChoiceFacts& facts,
              std::optional<rgn::SteeringChoice> value = {},
              const char* statusOverride = nullptr,
              jobject recipeSnapshot = nullptr) {
    const auto copied = report(env, kind, facts, statusOverride);
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/motion/steering/NativeChoice$Build",
            "(Lrgn/internal/jni/motion/steering/NativeChoice$Report;Ljava/util/Optional;Ljava/util/Optional;)V",
            copied,
            optional(env, owner),
            optional(env, recipeSnapshot));
    };
    if (!value)
        return finish(nullptr);
    return publishPeer(
        env, std::make_unique<ChoicePeer>(ChoicePeer{*value, facts}), [&](jlong handle) {
            return finish(
                construct(env, "rgn/internal/jni/motion/steering/NativeChoice", "(J)V", handle));
        });
}
ChoicePeer& peer(jlong handle) {
    return *reinterpret_cast<ChoicePeer*>(static_cast<std::uintptr_t>(handle));
}
rgn::SteeringRecipe recipe(JNIEnv& env, jobject source) {
    const auto& value =
        readPeer<ChoicePeer>(env, source, "rgn/internal/jni/motion/steering/NativeChoice").value;
    const auto result = std::get_if<rgn::SteeringRecipe>(&value);
    require(result != nullptr, Kind::invalidInput);
    return *result;
}
jobject axes(JNIEnv& env, const rgn::SteeringRecipe& recipe) {
    const auto a = recipe.axes();
    const auto key = [&](std::optional<std::string_view> value) {
        return optional(env, value ? textValue(env, *value) : nullptr);
    };
    return construct(
        env,
        "rgn/motion/steering/SteeringRecipe$Axes",
        "(Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;Z)V",
        key(a.radial),
        key(a.tangential),
        key(a.linear),
        key(a.normal),
        key(a.facing),
        key(a.drive),
        static_cast<jboolean>(a.normalVelocity));
}
jobject condition(JNIEnv& env, rgn::SteeringCondition value) {
    const char* name;
    switch (value.support) {
        case rgn::SteeringSupportCondition::any:
            name = "ANY";
            break;
        case rgn::SteeringSupportCondition::present:
            name = "PRESENT";
            break;
        case rgn::SteeringSupportCondition::absent:
            name = "ABSENT";
            break;
        default:
            throw std::invalid_argument("Unknown native support predicate");
    }
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto method =
        checked(env,
                env.GetStaticMethodID(type,
                                      value.maximumSpeed ? "of" : "empty",
                                      value.maximumSpeed ? "(D)Ljava/util/OptionalDouble;"
                                                         : "()Ljava/util/OptionalDouble;"));
    const auto speed =
        checked(env,
                value.maximumSpeed ? env.CallStaticObjectMethod(type, method, *value.maximumSpeed)
                                   : env.CallStaticObjectMethod(type, method));
    env.DeleteLocalRef(type);
    return construct(env,
                     "rgn/motion/steering/Steering$Condition",
                     "(Lrgn/motion/steering/Steering$SupportCondition;Ljava/util/OptionalDouble;)V",
                     enumValue(env,
                               "rgn/motion/steering/Steering$SupportCondition",
                               name,
                               "Lrgn/motion/steering/Steering$SupportCondition;"),
                     speed);
}
jobject node(JNIEnv& env, const rgn::SteeringGuardNode& value) {
    const char* name;
    switch (value.kind) {
        case rgn::SteeringGuardKind::predicate:
            name = "PREDICATE";
            break;
        case rgn::SteeringGuardKind::all:
            name = "ALL";
            break;
        case rgn::SteeringGuardKind::any:
            name = "ANY";
            break;
        case rgn::SteeringGuardKind::negate:
            name = "NOT";
            break;
        default:
            throw std::invalid_argument("Unknown native guard kind");
    }
    return construct(env,
                     "rgn/internal/jni/motion/steering/NativeChoice$Node",
                     "(Lrgn/motion/steering/SteeringGuard$Kind;JJLjava/util/Optional;)V",
                     enumValue(env,
                               "rgn/motion/steering/SteeringGuard$Kind",
                               name,
                               "Lrgn/motion/steering/SteeringGuard$Kind;"),
                     static_cast<jlong>(value.parent),
                     static_cast<jlong>(value.end),
                     optional(env,
                              value.kind == rgn::SteeringGuardKind::predicate
                                  ? condition(env, value.predicate)
                                  : nullptr));
}
jobject read(JNIEnv& env, Kind kind, std::uint64_t work, jobject snapshot = nullptr) {
    return construct(env,
                     "rgn/internal/jni/motion/steering/NativeChoice$Read",
                     "(Lrgn/support/Status;Ljava/util/Optional;J)V",
                     status(env, outcome(kind)),
                     optional(env, snapshot),
                     static_cast<jlong>(work));
}
}
jobject recipeAxesValue(JNIEnv& env, const rgn::SteeringRecipe& value) {
    return axes(env, value);
}
jobject captureChoice(JNIEnv& env,
                      const std::optional<rgn::SteeringChoice>& value,
                      std::size_t maximumHandleBytes) {
    if (!value)
        return build(env, Kind::ready, {}, {}, "ABSENT");
    if (maximumHandleBytes < sizeof(ChoicePeer))
        return build(env, Kind::memoryLimit, {});
    // Fixed variant/shared handles only: O(1) time/state. No new builder phase
    // runs, so its phase-memory measurements remain unreported, not fabricated.
    ChoiceFacts facts{};
    if (const auto* recipe = std::get_if<rgn::SteeringRecipe>(&*value))
        facts.keyBytes = recipe->statistics().keyBytes;
    return build(env, Kind::ready, facts, value);
}
}
using namespace rgn_java::jni;
namespace steering = rgn_java::jni::steering;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeChoice_recipeValue(
    JNIEnv* env, jclass, jobject input, jobject configuredLimits, jobject configuredRegistry) {
    return invoke<jobject>(*env, [&] {
        Record limits(*env, configuredLimits);
        const auto maximumKey = steering::size(limits.wide("maximumKeyBytes"));
        const auto maximumInput = steering::size(limits.wide("maximumInputBytes"));
        rgn::WorkBudget work(steering::size(limits.wide("work")));
        rgn::QuotaResource memory(steering::size(limits.wide("conversionBytes")),
                                  *std::pmr::new_delete_resource());
        steering::ChoiceFacts facts{};
        const auto finish = [&](steering::Kind kind,
                                std::optional<rgn::SteeringChoice> value = {}) {
            // Publish canonical native keys only on creation. O(K) copying is
            // debited here; share remains O(1), without another key snapshot.
            if (value && (!work.consume(1) || !work.consume(facts.keyBytes))) {
                value.reset();
                kind = steering::Kind::workLimit;
            }
            const auto snapshot =
                value ? steering::axes(*env, std::get<rgn::SteeringRecipe>(*value)) : nullptr;
            facts.work = work.used();
            facts.conversionPeak = memory.peak();
            return steering::build(*env, kind, facts, std::move(value), nullptr, snapshot);
        };
        try {
            steering::reserveInput(facts, maximumInput, 1, sizeof(rgn::SteeringRecipeAxes));
            if (steering::size(limits.wide("maximumHandleBytes")) < sizeof(steering::ChoicePeer))
                return finish(steering::Kind::memoryLimit);
            if (!work.consume(1))
                return finish(steering::Kind::workLimit);
            Record values(*env, input);
            rgn::SteeringRecipeBuilder builder(
                {maximumKey, steering::size(limits.wide("maximumBytes"))},
                work,
                *std::pmr::new_delete_resource());
            const std::array names{"radial", "tangential", "linear", "normal", "facing", "drive"};
            using Setter = rgn::SteeringRecipeBuilder& (
                rgn::SteeringRecipeBuilder::*)(std::string_view) noexcept;
            const std::array<Setter, 6> setters{&rgn::SteeringRecipeBuilder::radial,
                                                &rgn::SteeringRecipeBuilder::tangential,
                                                &rgn::SteeringRecipeBuilder::linear,
                                                &rgn::SteeringRecipeBuilder::normal,
                                                &rgn::SteeringRecipeBuilder::facing,
                                                &rgn::SteeringRecipeBuilder::drive};
            steering::require(builder.status() == steering::Kind::ready, builder.status());
            auto available = maximumKey;
            for (std::size_t index = 0; index < names.size(); ++index) {
                LocalFrame frame(*env, 32);
                if (!frame.valid()) {
                    Call::current()->capture(frame);
                    throw JavaException{};
                }
                try {
                    const auto value =
                        optionalValue(*env, values.object(names[index], "Ljava/util/Optional;"));
                    if (value) {
                        const auto key =
                            readText(*env,
                                     static_cast<jstring>(value),
                                     std::min(available, maximumInput - facts.inputBytes),
                                     &work,
                                     memory);
                        available -= key.size();
                        steering::reserveInput(facts, maximumInput, key.size(), 1);
                        facts.keyBytes += key.size();
                        (builder.*setters[index])({key.data(), key.size()});
                        steering::require(builder.status() == steering::Kind::ready,
                                          builder.status());
                    }
                } catch (...) {
                    Call::current()->capture(frame);
                    throw;
                }
            }
            if (values.flag("normalVelocity"))
                builder.normalVelocity();
            steering::require(builder.status() == steering::Kind::ready, builder.status());
            // Use the existing registry without cloning entries/callbacks. The
            // integrated B-entry registry is constructed only for the explicit
            // builtin factory: O(B) transient standard setup, outside payload caps.
            // Recipes retain keys only; registry lifetime/validation is per use.
            std::optional<rgn::SteeringRegistry> integrated;
            std::shared_ptr<steering::RegistryState> supplied;
            if (configuredRegistry)
                supplied =
                    readPeer<steering::RegistryPeer>(
                        *env, configuredRegistry, "rgn/internal/jni/motion/steering/NativeRegistry")
                        .state;
            else
                integrated.emplace();
            auto built = builder.build(supplied ? supplied->value : *integrated);
            facts.recipe = built.statistics;
            facts.recipeReported = true;
            return finish(built.status,
                          built.recipe ? std::optional<rgn::SteeringChoice>(*built.recipe)
                                       : std::nullopt);
        } catch (steering::Refusal error) {
            return finish(error.status);
        } catch (const TextError& error) {
            return finish(error.failure == TextFailure::workLimit ? steering::Kind::workLimit
                          : error.failure == TextFailure::memoryLimit
                              ? steering::Kind::memoryLimit
                              : steering::Kind::invalidInput);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish(steering::Kind::memoryLimit);
        } catch (const std::bad_alloc&) {
            pending(*env);
            return finish(steering::Kind::allocationFailure);
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeChoice_programValue(
    JNIEnv* env, jclass, jobject branches, jobject fallback, jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        Record limits(*env, configuredLimits);
        const rgn::SteeringGuardLimits guardLimits{steering::size(limits.wide("maximumConditions")),
                                                   steering::size(limits.wide("maximumNodes")),
                                                   steering::size(limits.wide("maximumDepth")),
                                                   steering::size(limits.wide("guardBytes"))};
        const rgn::SteeringProgramLimits programLimits{
            steering::size(limits.wide("maximumChoices")),
            steering::size(limits.wide("programBytes"))};
        const auto maximumInput = steering::size(limits.wide("maximumInputBytes"));
        rgn::WorkBudget work(steering::size(limits.wide("work")));
        rgn::QuotaResource memory(steering::size(limits.wide("conversionBytes")),
                                  *std::pmr::new_delete_resource());
        steering::ChoiceFacts facts{};
        const auto finish = [&](steering::Kind kind,
                                std::optional<rgn::SteeringChoice> value = {}) {
            facts.work = work.used();
            facts.conversionPeak = memory.peak();
            return steering::build(*env, kind, facts, std::move(value));
        };
        try {
            steering::reserveInput(facts,
                                   maximumInput,
                                   1,
                                   sizeof(rgn::SteeringGuardLimits)
                                       + sizeof(rgn::SteeringProgramLimits));
            const auto otherwise = steering::recipe(*env, fallback);
            if (steering::size(limits.wide("maximumHandleBytes")) < sizeof(steering::ChoicePeer))
                return finish(steering::Kind::memoryLimit);
            Sequence list(*env);
            const auto count = list.count(branches);
            steering::require(count >= 0, steering::Kind::invalidInput);
            steering::require(static_cast<std::size_t>(count) <= guardLimits.maximumConditions
                                  && static_cast<std::size_t>(count) < programLimits.maximumChoices,
                              steering::Kind::termLimit);
            steering::reserveInput(facts,
                                   maximumInput,
                                   static_cast<std::size_t>(count) + 1,
                                   sizeof(rgn::SteeringRecipe));
            steering::require(work.consume(static_cast<std::uint64_t>(count) + 1),
                              steering::Kind::workLimit);
            std::pmr::vector<rgn::SteeringRecipe> recipes(&memory);
            recipes.reserve(static_cast<std::size_t>(count));
            rgn::SteeringGuardBuilder guards(guardLimits, work, *std::pmr::new_delete_resource());
            steering::require(guards.status() == steering::Kind::ready, guards.status());
            std::size_t nodes = 0;
            for (jint index = 0; index < count; ++index) {
                LocalFrame frame(*env, 96);
                if (!frame.valid()) {
                    Call::current()->capture(frame);
                    throw JavaException{};
                }
                try {
                    Record row(*env, list.at(branches, index));
                    recipes.push_back(steering::recipe(
                        *env,
                        row.object("recipe", "Lrgn/internal/jni/motion/steering/NativeChoice;")));
                    const auto guard = row.object("guard", "Lrgn/motion/steering/SteeringGuard;");
                    steering::reserveInput(facts,
                                           maximumInput,
                                           steering::size(Record(*env, guard).wide("nodes")),
                                           sizeof(rgn::SteeringGuardNode));
                    steering::readGuard(*env, guard, guards, guardLimits, nodes, work, memory);
                } catch (...) {
                    Call::current()->capture(frame);
                    throw;
                }
            }
            const auto after = list.count(branches);
            steering::require(after == count, steering::Kind::invalidInput);
            auto captured = guards.build();
            facts.guards = captured.statistics;
            facts.guardsReported = true;
            if (!captured.guards)
                return finish(captured.status);
            rgn::SteeringProgramBuilder builder(
                *captured.guards, programLimits, work, *std::pmr::new_delete_resource());
            steering::require(builder.status() == steering::Kind::ready, builder.status());
            for (const auto& recipe : recipes) {
                builder.when(recipe);
                steering::require(builder.status() == steering::Kind::ready, builder.status());
            }
            builder.otherwise(otherwise);
            steering::require(builder.status() == steering::Kind::ready, builder.status());
            auto built = builder.build();
            facts.program = built.statistics;
            facts.programReported = true;
            return finish(built.status,
                          built.program ? std::optional<rgn::SteeringChoice>(*built.program)
                                        : std::nullopt);
        } catch (steering::Refusal error) {
            return finish(error.status);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish(steering::Kind::memoryLimit);
        } catch (const std::bad_alloc&) {
            pending(*env);
            return finish(steering::Kind::allocationFailure);
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeChoice_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandle) {
    return invoke<jobject>(*env, [&] {
        const auto& source = steering::peer(handle);
        if (steering::size(maximumHandle) < sizeof(steering::ChoicePeer))
            return steering::build(*env, steering::Kind::memoryLimit, {});
        auto facts = source.facts;
        facts.work = 0;
        facts.conversionPeak = 0;
        facts.inputBytes = 0;
        return steering::build(*env, steering::Kind::ready, facts, source.value);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeChoice_reportValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        return steering::report(*env, steering::Kind::ready, steering::peer(handle).facts);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeChoice_inspectValue(
    JNIEnv* env, jclass, jlong handle, jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        const auto& value = steering::peer(handle).value;
        Record limits(*env, configuredLimits);
        rgn::WorkBudget work(steering::size(limits.wide("work")));
        const auto program = std::get_if<rgn::SteeringProgram>(&value);
        const auto guards = program ? program->guards() : std::optional<rgn::SteeringGuards>{};
        const auto forest = guards ? guards->view() : rgn::SteeringGuardProgram{{}, 0, 0};
        const auto count = program ? program->statistics().choices : 1;
        if (count > steering::size(limits.wide("maximumChoices"))
            || forest.nodes.size() > steering::size(limits.wide("maximumNodes"))
            || count > static_cast<std::size_t>(std::numeric_limits<jint>::max())
            || forest.nodes.size() > static_cast<std::size_t>(std::numeric_limits<jint>::max()))
            return steering::read(*env, steering::Kind::memoryLimit, 0);
        auto available = steering::size(limits.wide("maximumKeyBytes"));
        const auto choice = [&](std::size_t index) {
            return program ? *program->choice(index) : std::get<rgn::SteeringRecipe>(value);
        };
        if (!work.consume(1) || !work.consume(forest.nodes.size()))
            return steering::read(*env, steering::Kind::workLimit, work.used());
        for (std::size_t index = 0; index < count; ++index) {
            const auto bytes = choice(index).statistics().keyBytes;
            if (bytes > available)
                return steering::read(*env, steering::Kind::memoryLimit, work.used());
            available -= bytes;
            if (!work.consume(1) || !work.consume(bytes))
                return steering::read(*env, steering::Kind::workLimit, work.used());
        }
        const auto choices =
            construct(*env, "java/util/ArrayList", "(I)V", static_cast<jint>(count));
        const auto nodes =
            construct(*env, "java/util/ArrayList", "(I)V", static_cast<jint>(forest.nodes.size()));
        const auto type = checked(*env, env->FindClass("java/util/List"));
        const auto append = checked(*env, env->GetMethodID(type, "add", "(Ljava/lang/Object;)Z"));
        const auto add = [&](jobject output, auto&& convert) {
            LocalFrame frame(*env, 64);
            if (!frame.valid()) {
                Call::current()->capture(frame);
                throw JavaException{};
            }
            try {
                const auto item = convert();
                env->CallBooleanMethod(output, append, item);
                pending(*env);
            } catch (...) {
                Call::current()->capture(frame);
                throw;
            }
        };
        for (std::size_t index = 0; index < count; ++index)
            add(choices, [&] { return steering::axes(*env, choice(index)); });
        for (const auto& item : forest.nodes)
            add(nodes, [&] { return steering::node(*env, item); });
        env->DeleteLocalRef(type);
        const auto snapshot = construct(
            *env,
            "rgn/internal/jni/motion/steering/NativeChoice$Snapshot",
            "(Lrgn/internal/jni/motion/steering/NativeChoice$Kind;Ljava/util/List;Ljava/util/List;JJJ)V",
            enumValue(*env,
                      "rgn/internal/jni/motion/steering/NativeChoice$Kind",
                      program ? "PROGRAM" : "RECIPE",
                      "Lrgn/internal/jni/motion/steering/NativeChoice$Kind;"),
            choices,
            nodes,
            static_cast<jlong>(guards ? guards->conditions() : 0),
            static_cast<jlong>(forest.maximumNodes),
            static_cast<jlong>(forest.maximumDepth));
        return steering::read(*env, steering::Kind::ready, work.used(), snapshot);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_NativeChoice_selectValue(
    JNIEnv* env, jclass, jlong handle, jobject observed, jlong maximumWork) {
    return invoke<jobject>(*env, [&] {
        const auto& value = steering::peer(handle).value;
        const auto state = movement::readState(*env, observed);
        rgn::WorkBudget work(steering::size(maximumWork));
        const auto program = std::get_if<rgn::SteeringProgram>(&value);
        const auto guards = program ? program->guards() : std::optional<rgn::SteeringGuards>{};
        const auto selected =
            guards ? rgn::selectSteeringBranch(
                         guards->view(), guards->conditions(), guards->conditions(), state, work)
                   : rgn::selectSteeringBranch(
                         std::span<const rgn::SteeringCondition>{}, 0, state, work);
        return construct(
            *env,
            "rgn/internal/jni/motion/steering/NativeChoice$Selection",
            "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Ljava/util/OptionalLong;J)V",
            status(*env, steering::outcome(selected.status)),
            steering::issue(*env, selected.status),
            movement::optionalLong(*env,
                                   selected.branch ? std::optional<std::uint64_t>(*selected.branch)
                                                   : std::nullopt),
            static_cast<jlong>(work.used()));
    });
}
JNIEXPORT void JNICALL
Java_rgn_internal_jni_motion_steering_NativeChoice_destroyValue(JNIEnv* env, jclass, jlong handle) {
    invoke<jint>(*env, [&] {
        delete &steering::peer(handle);
        return jint{};
    });
}
