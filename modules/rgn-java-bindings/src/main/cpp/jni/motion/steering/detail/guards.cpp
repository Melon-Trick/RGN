// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "guards.h"
#include "../../../geometry/values.h"
#include <array>
#include <limits>
namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
void require(bool value, Kind kind) {
    if (!value)
        throw Refusal{kind};
}
}
std::optional<double> optionalDouble(JNIEnv& env, jobject value) {
    required(env, value);
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    const auto hasValue = env.CallBooleanMethod(value, present);
    pending(env);
    std::optional<double> result;
    if (hasValue) {
        const auto method = checked(env, env.GetMethodID(type, "getAsDouble", "()D"));
        result = env.CallDoubleMethod(value, method);
        pending(env);
    }
    env.DeleteLocalRef(type);
    return result;
}
rgn::SteeringCondition readCondition(JNIEnv& env, jobject source) {
    Record input(env, source);
    const auto support = input.object("support", "Lrgn/motion/steering/Steering$SupportCondition;");
    const std::array names{"ANY", "PRESENT", "ABSENT"};
    const std::array values{rgn::SteeringSupportCondition::any,
                            rgn::SteeringSupportCondition::present,
                            rgn::SteeringSupportCondition::absent};
    for (std::size_t index = 0; index < names.size(); ++index)
        if (enumMatches(env,
                        support,
                        "rgn/motion/steering/Steering$SupportCondition",
                        names[index],
                        "Lrgn/motion/steering/Steering$SupportCondition;"))
            return {values[index],
                    optionalDouble(env, input.object("maximumSpeed", "Ljava/util/OptionalDouble;")),
                    optionalDouble(
                        env, input.object("maximumTargetDistance", "Ljava/util/OptionalDouble;"))};
    throw Refusal{Kind::invalidInput};
}
std::optional<rgn::SteeringGuardTarget>
readGuardTarget(JNIEnv& env, Record& owner, Reader* reader) {
    const auto target = owner.object("guardTarget", "Lrgn/motion/steering/SteeringGuard$Target;");
    if (!target)
        return {};
    // Fixed position and epoch. O(1) conversion/scratch with no retained object.
    if (reader)
        reader->reservePayloadBytes(sizeof(rgn::SteeringGuardTarget));
    Record input(env, target);
    return rgn::SteeringGuardTarget{
        geometry::vector(env, input.object("position", "Lrgn/geometry/Vec3;")),
        readEpoch(env, input.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"))};
}
rgn::SteeringGuardKind guardKind(JNIEnv& env, jobject value) {
    const std::array names{"PREDICATE", "ALL", "ANY", "NOT"};
    const std::array values{rgn::SteeringGuardKind::predicate,
                            rgn::SteeringGuardKind::all,
                            rgn::SteeringGuardKind::any,
                            rgn::SteeringGuardKind::negate};
    for (std::size_t index = 0; index < names.size(); ++index)
        if (enumMatches(env,
                        value,
                        "rgn/motion/steering/SteeringGuard$Kind",
                        names[index],
                        "Lrgn/motion/steering/SteeringGuard$Kind;"))
            return values[index];
    throw Refusal{Kind::invalidInput};
}
void appendGuardNodes(JNIEnv& env,
                      jobject source,
                      std::size_t maximumNodes,
                      std::pmr::vector<rgn::SteeringGuardNode>& nodes) {
    Record root(env, source);
    const auto depth = amount(root.wide("depth")), occurrences = amount(root.wide("nodes"));
    const auto first = nodes.size();
    require(first <= maximumNodes && depth && depth <= occurrences
                && occurrences <= maximumNodes - first,
            Kind::invalidInput);
    require(depth <= static_cast<std::size_t>(std::numeric_limits<jsize>::max()),
            Kind::memoryLimit);
    const auto end = first + occurrences;
    // For N occurrences and depth D: O(N) preorder conversion, O(D) pending
    // siblings in Java references and native indices. The pending stack stays
    // outside the historical node-conversion counter. The caller reserves the
    // N destination rows and charges their work once before this traversal.
    const auto type = checked(env, env.FindClass("rgn/motion/steering/SteeringGuard"));
    const auto stack = checked(env, env.NewObjectArray(static_cast<jsize>(depth), type, nullptr));
    env.DeleteLocalRef(type);
    std::vector<std::size_t> parents(depth);
    std::size_t pendingCount{};
    const auto push = [&](jobject node, std::size_t parent) {
        require(pendingCount < depth, Kind::invalidInput);
        env.SetObjectArrayElement(stack, static_cast<jsize>(pendingCount), node);
        pending(env);
        parents[pendingCount++] = parent;
    };
    push(source, first);
    while (pendingCount) {
        LocalFrame frame(env, 32);
        if (!frame.valid())
            throw JavaException{};
        const auto slot = static_cast<jsize>(--pendingCount);
        Record row(env, checked(env, env.GetObjectArrayElement(stack, slot)));
        env.SetObjectArrayElement(stack, slot, nullptr);
        pending(env);
        const auto index = nodes.size();
        const auto count = amount(row.wide("nodes"));
        require(count && count <= end - index, Kind::invalidInput);
        const auto kind =
            guardKind(env, row.object("kind", "Lrgn/motion/steering/SteeringGuard$Kind;"));
        rgn::SteeringGuardNode node{kind, parents[pendingCount], index + count};
        if (kind == rgn::SteeringGuardKind::predicate) {
            node.predicate = readCondition(
                env, row.object("predicate", "Lrgn/motion/steering/Steering$Condition;"));
        } else {
            if (kind != rgn::SteeringGuardKind::negate)
                push(row.object("right", "Lrgn/motion/steering/SteeringGuard;"), index);
            push(row.object("left", "Lrgn/motion/steering/SteeringGuard;"), index);
        }
        nodes.push_back(node);
    }
    env.DeleteLocalRef(stack);
    require(nodes.size() == end, Kind::invalidInput);
}
void readGuard(JNIEnv& env,
               jobject source,
               rgn::SteeringGuardBuilder& builder,
               const rgn::SteeringGuardLimits& limits,
               std::size_t& nodeCount,
               rgn::WorkBudget& work,
               std::pmr::memory_resource& memory) {
    Record root(env, source);
    const auto count = amount(root.wide("nodes")), depth = amount(root.wide("depth"));
    require(count <= limits.maximumNodes - nodeCount && depth <= limits.maximumDepth && depth > 0,
            Kind::termLimit);
    require(depth <= static_cast<std::size_t>(std::numeric_limits<jint>::max()), Kind::memoryLimit);
    require(work.consume(count), Kind::workLimit);
    nodeCount += count;
    std::pmr::vector<std::uint8_t> stages(&memory);
    stages.resize(depth);
    const auto type = checked(env, env.FindClass("rgn/motion/steering/SteeringGuard"));
    const auto stack = checked(env, env.NewObjectArray(static_cast<jsize>(depth), type, nullptr));
    env.DeleteLocalRef(type);
    env.SetObjectArrayElement(stack, 0, source);
    pending(env);
    std::size_t level = 0;
    // N occurrences/D admitted depth: O(N) conversion, O(D) PMR stages and
    // Java references, O(1) local refs per step. No native recursion. Guard
    // builder charges the SAME grant; VM/allocator metadata are separate.
    for (;;) {
        require(work.consume(1), Kind::workLimit);
        LocalFrame frame(env, 64);
        if (!frame.valid()) {
            Call::current()->capture(frame);
            throw JavaException{};
        }
        try {
            Record row(env,
                       checked(env, env.GetObjectArrayElement(stack, static_cast<jsize>(level))));
            const auto kind =
                guardKind(env, row.object("kind", "Lrgn/motion/steering/SteeringGuard$Kind;"));
            bool pop = false;
            if (stages[level] == 0 && kind == rgn::SteeringGuardKind::predicate) {
                builder.test(readCondition(
                    env, row.object("predicate", "Lrgn/motion/steering/Steering$Condition;")));
                pop = true;
            } else if (stages[level] == 0) {
                if (kind == rgn::SteeringGuardKind::all)
                    builder.all();
                else if (kind == rgn::SteeringGuardKind::any)
                    builder.any();
                else
                    builder.negate();
                require(builder.status() == Kind::ready, builder.status());
                stages[level] = 1;
                require(level + 1 < depth, Kind::termLimit);
                env.SetObjectArrayElement(
                    stack,
                    static_cast<jsize>(level + 1),
                    row.object("left", "Lrgn/motion/steering/SteeringGuard;"));
                pending(env);
                stages[++level] = 0;
            } else if (stages[level] == 1 && kind != rgn::SteeringGuardKind::negate) {
                stages[level] = 2;
                require(level + 1 < depth, Kind::termLimit);
                env.SetObjectArrayElement(
                    stack,
                    static_cast<jsize>(level + 1),
                    row.object("right", "Lrgn/motion/steering/SteeringGuard;"));
                pending(env);
                stages[++level] = 0;
            } else {
                builder.end();
                pop = true;
            }
            require(builder.status() == Kind::ready, builder.status());
            if (pop) {
                env.SetObjectArrayElement(stack, static_cast<jsize>(level), nullptr);
                pending(env);
                if (level == 0)
                    break;
                --level;
            }
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    env.DeleteLocalRef(stack);
}
}
