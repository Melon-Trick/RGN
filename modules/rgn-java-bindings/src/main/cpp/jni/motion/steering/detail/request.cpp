// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "request.h"
#include "guards.h"
#include "../choice.h"
#include <algorithm>
#include <limits>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
bool instance(JNIEnv& env, jobject value, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    const auto result = env.IsInstanceOf(value, type);
    pending(env);
    env.DeleteLocalRef(type);
    return result;
}
jint count(JNIEnv& env, Sequence& list, jobject value, std::size_t maximum, bool fallback) {
    const auto size = list.count(value);
    if (size < 0)
        throw Refusal{Kind::invalidInput};
    if (static_cast<std::size_t>(size) > maximum
        || (fallback && static_cast<std::size_t>(size) == maximum))
        throw Refusal{Kind::termLimit};
    return size;
}
void reserveItems(Reader& reader, std::size_t count, std::size_t width) {
    if (count > std::numeric_limits<std::size_t>::max() / width)
        throw Refusal{Kind::memoryLimit};
    reader.reservePayloadBytes(count * width);
}
jobject selected(JNIEnv& env,
                 jobject input,
                 bool guarded,
                 std::size_t maximum,
                 std::size_t bytes,
                 rgn::SteeringMovementWorld& world,
                 const rgn::MovementObservation& observed,
                 rgn::WorkBudget& work,
                 std::pmr::memory_resource& memory,
                 Reader& reader,
                 std::optional<std::size_t>& branch) {
    Record data(env, input);
    Sequence list(env);
    const auto branches = data.object("branches", "Ljava/util/List;");
    const auto size = count(env, list, branches, maximum, true);
    const auto guardTarget = readGuardTarget(env, data, &reader);
    const rgn::SteeringGuardObservation guard{
        guardTarget,
        guardTarget ? std::optional{rgn::SteeringEpoch{world.steeringFrame(), observed.time}}
                    : std::nullopt};
    rgn::SteeringBranchSelection selection;
    if (guarded) {
        reader.reservePayloadBytes(sizeof(rgn::SteeringGuardLimits));
        Record limits(env, data.object("limits", "Lrgn/motion/steering/SteeringGuard$Limits;"));
        rgn::SteeringGuardLimits bounded{amount(limits.wide("maximumConditions")),
                                         amount(limits.wide("maximumNodes")),
                                         amount(limits.wide("maximumDepth")),
                                         bytes};
        if (static_cast<std::size_t>(size) > bounded.maximumConditions)
            throw Refusal{Kind::termLimit};
        rgn::SteeringGuardBuilder builder(bounded, work, memory);
        std::size_t nodes{};
        for (jint i = 0; i < size; ++i) {
            LocalFrame frame(env, 32);
            if (!frame.valid())
                throw JavaException{};
            const auto item = list.at(branches, i);
            const auto type =
                checked(env, env.FindClass("rgn/motion/steering/SteeringGuard$Branch"));
            requireInstance(env, item, type);
            Record row(env, item);
            const auto guard = row.object("guard", "Lrgn/motion/steering/SteeringGuard;");
            // N immutable guard occurrences: O(1) logical-size preflight before
            // the shared O(N) parser/PMR builder; no second tree traversal/copy.
            // Aggregate model + selection + selected observations share this cap.
            reserveItems(
                reader, amount(Record(env, guard).wide("nodes")), sizeof(rgn::SteeringGuardNode));
            readGuard(env, guard, builder, bounded, nodes, work, memory);
        }
        const auto built = builder.build();
        if (!built.guards)
            throw Refusal{built.status};
        selection = rgn::selectSteeringBranch(
            built.guards->view(), size, bounded.maximumConditions, observed.state, work, guard);
    } else {
        reserveItems(reader, static_cast<std::size_t>(size), sizeof(rgn::SteeringCondition));
        if (!work.consume(size))
            throw Refusal{Kind::workLimit};
        std::pmr::vector<rgn::SteeringCondition> conditions(&memory);
        conditions.reserve(size);
        for (jint i = 0; i < size; ++i) {
            LocalFrame frame(env, 32);
            if (!frame.valid())
                throw JavaException{};
            const auto item = list.at(branches, i);
            const auto type = checked(env, env.FindClass("rgn/motion/steering/Steering$Branch"));
            requireInstance(env, item, type);
            Record row(env, item);
            conditions.push_back(readCondition(
                env, row.object("condition", "Lrgn/motion/steering/Steering$Condition;")));
        }
        selection = rgn::selectSteeringBranch(
            conditions, amount(data.wide("maximumConditions")), observed.state, work, guard);
    }
    branch = selection.branch;
    if (!branch)
        throw Refusal{selection.status};
    // N conditions or G nodes: O(N)/O(G) native selection and temporary PMR.
    // Only ONE composition is read, after native validation/selection. No
    // branch fallthrough or cloned trajectory; host/VM/allocator costs excluded.
    if (*branch == static_cast<std::size_t>(size))
        return data.object("fallback", "Lrgn/motion/steering/Steering$ExtendedComposition;");
    Record row(env, list.at(branches, static_cast<jint>(*branch)));
    return row.object("composition", "Lrgn/motion/steering/Steering$ExtendedComposition;");
}
}
Request::Request(JNIEnv& env,
                 jobject input,
                 const rgn::SteeringSettings& configured,
                 const std::optional<rgn::SteeringChoice>& choice,
                 rgn::SteeringMovementWorld& world,
                 const rgn::MovementObservation& observed,
                 double duration,
                 jobject limits,
                 rgn::WorkBudget& work,
                 std::pmr::memory_resource& conversion,
                 std::pmr::memory_resource& callback,
                 std::optional<std::size_t>& branch,
                 std::size_t previousInputBytes,
                 rgn::SteeringSettings* observationSettings,
                 bool standalone)
    : reader_(env, work, conversion, amount(Record(env, limits).wide("maximumKeyBytes"))),
      wireKeys_(amount(Record(env, limits).wide("maximumInputBytes"))) {
    required(env, input);
    Record values(env, input), bounded(env, limits);
    const auto payload = amount(bounded.wide("maximumInputBytes"));
    reader_.limitPayloadBytes(payload);
    reserveInputBytes(previousInputBytes);
    auto* wireKeys = standalone ? &wireKeys_ : nullptr;
    const auto acceptSettings = [&](const CompositionData& data) {
        if (observationSettings)
            applyObservationSettings(data, *observationSettings);
        else
            requireCompatible(data, configured);
    };
    const auto maximum = amount(bounded.wide("maximumEntries"));
    if (instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$BoundComposition")) {
        if (choice)
            throw Refusal{Kind::invalidInput};
        if (!maximum)
            throw Refusal{Kind::termLimit};
        const auto& selectedRecipe =
            readPeer<ChoicePeer>(
                env,
                values.object("recipe", "Lrgn/internal/jni/motion/steering/NativeChoice;"),
                "rgn/internal/jni/motion/steering/NativeChoice")
                .value;
        const auto* recipe = std::get_if<rgn::SteeringRecipe>(&selectedRecipe);
        if (!recipe)
            throw Refusal{Kind::invalidInput};
        reader_.composition(
            values.object("value", "Lrgn/motion/steering/Steering$ExtendedComposition;"),
            composition_,
            true,
            wireKeys);
        acceptSettings(composition_);
        auto result = recipe->bind(composition_.value, work);
        if (!result.composition)
            throw Refusal{result.status};
        // Fixed six-axis native binding: O(1) snapshot/shared references, no
        // key/payload clone. Reader conversion is O(input bytes) under its
        // existing caps; registry calculation and host checks are separate.
        bound_ = std::move(result.composition);
        value_ = bound_->view();
        return;
    }
    if (instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$Table")) {
        const auto inputs = values.object("values", "Ljava/util/List;");
        Sequence list(env);
        const auto size = count(env, list, inputs, maximum, false);
        table_.emplace(env, inputs, reader_, configured);
        value_ = rgn::SteeringProgramQuery{static_cast<std::size_t>(size), *table_};
        return;
    }
    if (instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$Acquired")) {
        if (!choice || !std::holds_alternative<rgn::SteeringProgram>(*choice))
            throw Refusal{Kind::invalidInput};
        const auto size = std::get<rgn::SteeringProgram>(*choice).statistics().choices;
        if (size > maximum)
            throw Refusal{Kind::termLimit};
        acquired_.emplace(
            env,
            values.object("source", "Lrgn/motion/steering/SteeringProgram$ObservationSource;"),
            reader_,
            configured,
            callback,
            amount(bounded.wide("maximumSourceBytes")));
        value_ =
            rgn::SteeringProgramQuery{size, *acquired_, readGuardTarget(env, values, &reader_)};
        return;
    }
    if (instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$Dynamic")) {
        const auto size = amount(values.wide("choices"));
        if (size > maximum)
            throw Refusal{Kind::termLimit};
        const auto source =
            values.object("source", "Lrgn/internal/jni/motion/steering/NativeInputs$Source;");
        source_.emplace(env,
                        source,
                        world,
                        observed,
                        duration,
                        configured,
                        amount(bounded.wide("maximumSourceBytes")),
                        amount(bounded.wide("maximumKeyBytes")),
                        callback);
        value_ = rgn::SteeringProgramQuery{size, *source_};
        return;
    }
    const auto simple =
        instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$Selected");
    const auto guarded =
        instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$Guarded");
    jobject composition{};
    if (simple || guarded) {
        if (choice && std::holds_alternative<rgn::SteeringProgram>(*choice))
            throw Refusal{Kind::invalidInput};
        composition =
            selected(env,
                     values.object("value",
                                   guarded ? "Lrgn/motion/steering/SteeringGuard$Selection;"
                                           : "Lrgn/motion/steering/Steering$Selection;"),
                     guarded,
                     maximum,
                     amount(bounded.wide("maximumBytes")),
                     world,
                     observed,
                     work,
                     conversion,
                     reader_,
                     branch);
    } else {
        if (!instance(env, input, "rgn/internal/jni/motion/steering/NativeInputs$Composition"))
            throw Refusal{Kind::invalidInput};
        if (!maximum)
            throw Refusal{Kind::termLimit};
        composition = values.object("value", "Lrgn/motion/steering/Steering$ExtendedComposition;");
    }
    reader_.composition(composition, composition_, false, wireKeys);
    acceptSettings(composition_);
    value_ = composition_.value;
}
}
