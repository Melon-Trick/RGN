// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../avoidance/population.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/list_cursor.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_motion_steering_NativeFormationTargets.h"
#include <rgn/motion/formation.h>
#include <rgn/support/quota_resource.h>
#include <bit>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
using NeighborKind = rgn::NeighborStatus;

struct Limits {
    std::size_t entries, conversion, wire, work;
};
Limits readLimits(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {amount(input.wide("maximumEntries")),
            amount(input.wide("maximumConversionBytes")),
            amount(input.wide("maximumWireBytes")),
            amount(input.wide("work"))};
}

jobject targetValue(JNIEnv& env, const rgn::SteeringTargetObservation& value) {
    jobject motion{};
    if (value.motion) {
        const auto& sample = *value.motion;
        motion = construct(
            env,
            "rgn/motion/steering/Steering$TargetMotion",
            "(Lrgn/geometry/Vec3;Lrgn/support/Revision;Lrgn/support/Revision;DDLrgn/motion/steering/Steering$TimeModel;)V",
            geometry::vector(env, sample.velocity),
            movement::revision(env, sample.frame),
            movement::revision(env, sample.observation),
            sample.sampledAt,
            sample.validUntil,
            enumValue(env,
                      "rgn/motion/steering/Steering$TimeModel",
                      sample.timeModel == rgn::SteeringTargetTimeModel::instantaneous
                          ? "INSTANTANEOUS"
                          : "LINEAR",
                      "Lrgn/motion/steering/Steering$TimeModel;"));
    }
    return construct(env,
                     "rgn/motion/steering/Steering$Target",
                     "(Lrgn/geometry/Vec3;Lrgn/motion/steering/Steering$TargetMotion;)V",
                     geometry::vector(env, value.position),
                     motion);
}

jobject placementValue(JNIEnv& env, const rgn::FormationPlacement& value) {
    return construct(
        env,
        "rgn/motion/steering/SteeringTargets$FormationPlacement",
        "(JLrgn/motion/steering/Steering$Target;Lrgn/motion/steering/Steering$Epoch;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;JJ)V",
        std::bit_cast<jlong>(value.slot),
        targetValue(env, value.target),
        epochValue(env, value.epoch.steering),
        movement::revision(env, value.epoch.formation),
        movement::revision(env, value.population),
        movement::revision(env, value.world),
        std::bit_cast<jlong>(value.body.value),
        std::bit_cast<jlong>(value.observationVersion));
}

class FormationQuery {
public:
    FormationQuery(JNIEnv& env, Limits limits)
        : env_(env), limits_(limits), work_(limits.work),
          memory_(limits.conversion, *std::pmr::new_delete_resource()) {}

    void
    reserve(std::size_t entries, std::size_t converted, std::size_t stride, std::size_t fixed) {
        if (entries > limits_.entries)
            throw Refusal{Kind::termLimit};
        if (converted > limits_.work)
            throw Refusal{Kind::workLimit};
        // Preflight the complete conversion before visiting the host list(s).
        // For a member entry, entries is the declared table size and
        // converted is one. No bytes for the other table entries are charged.
        if (converted > limits_.conversion / stride || limits_.wire < fixed
            || converted > (limits_.wire - fixed) / stride)
            throw Refusal{Kind::memoryLimit};
        if (!work_.consume(converted))
            throw Refusal{Kind::workLimit};
        wire_ = fixed + converted * stride;
    }
    rgn::WorkBudget& work() noexcept {
        return work_;
    }
    std::pmr::memory_resource& memory() noexcept {
        return memory_;
    }
    void recordMemberConversion() noexcept {
        scalarConversion_ = sizeof(rgn::FormationSlot);
    }

    jobject result(Kind kind, const std::optional<rgn::SteeringTargetObservation>& value = {}) {
        const bool absent = kind == Kind::missingFormationTarget;
        const auto detail = absent || kind == Kind::allocationFailure ? Kind::ready : kind;
        return outcome(status(env_, absent ? "ABSENT" : statusName(kind)),
                       fixedIssueValue(env_, detail),
                       value ? targetValue(env_, *value) : nullptr);
    }
    jobject result(const rgn::FormationPlacementResult& result) {
        const auto state = result.status == NeighborKind::ready && !result.placement
                               ? status(env_, "ABSENT")
                               : avoidance::publicStatus(env_, result.status);
        return outcome(state,
                       fixedIssueValue(env_, Kind::ready),
                       result.placement ? placementValue(env_, *result.placement) : nullptr);
    }

private:
    jobject outcome(jobject state, jobject issue, jobject value) {
        return construct(
            env_,
            "rgn/motion/steering/SteeringTargets$Outcome",
            "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Ljava/util/Optional;JJJ)V",
            state,
            issue,
            optional(env_, value),
            static_cast<jlong>(work_.used()),
            static_cast<jlong>(wire_),
            static_cast<jlong>(memory_.peak() + scalarConversion_));
    }

    JNIEnv& env_;
    const Limits limits_;
    rgn::WorkBudget work_;
    rgn::QuotaResource memory_;
    std::size_t wire_{}, scalarConversion_{};
};

jobject evaluate(JNIEnv& env, jobject owner, jobject limits, auto operation) {
    return invoke<jobject>(env, [&] {
        navigation::reserveLocals(env);
        const auto& source = *avoidance::borrowPopulation(env, owner).source();
        FormationQuery query(env, readLimits(env, limits));
        try {
            return operation(query, source);
        } catch (const Refusal& error) {
            return query.result(error.status);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return query.result(Kind::memoryLimit);
        } catch (const std::bad_alloc&) {
            return query.result(Kind::allocationFailure);
        }
    });
}

rgn::SourceRevision revision(JNIEnv& env, Record& input, const char* field) {
    return movement::readRevision(env, input.object(field, "Lrgn/support/Revision;"));
}
rgn::FormationEpoch epoch(JNIEnv& env, Record& frame) {
    return {readEpoch(env, frame.object("epoch", "Lrgn/motion/steering/Steering$Epoch;")),
            revision(env, frame, "formation")};
}

std::size_t count(Sequence& list, jobject values) {
    const auto value = list.count(values);
    if (value < 0)
        throw Refusal{Kind::invalidInput};
    return static_cast<std::size_t>(value);
}

void append(JNIEnv& env, jobject values, std::size_t count, auto add) {
    if (!count)
        return;
    // N entries: one sequential pass and O(1) local JNI refs per entry.
    // The caller owns the quota-backed buffer; iterator/VM costs are separate.
    ListCursor cursor(env, values);
    for (std::size_t i = 0; i < count; ++i) {
        if (!cursor.hasNext())
            throw Refusal{Kind::invalidInput};
        LocalFrame frame(env, 32);
        if (!frame.valid())
            throw JavaException{};
        add(cursor.next());
    }
    if (cursor.hasNext())
        throw Refusal{Kind::invalidInput};
}

rgn::FormationSlot slot(JNIEnv& env, jobject value, jclass type) {
    requireInstance(env, value, type);
    Record input(env, value);
    return {std::bit_cast<std::uint64_t>(input.wide("identity")),
            geometry::vector(env, input.object("offset", "Lrgn/geometry/Vec3;"))};
}

jobject resolveMember(JNIEnv& env,
                      FormationQuery& query,
                      const rgn::NeighborSource& source,
                      jobject frame,
                      Record& assignment,
                      std::size_t count,
                      std::size_t index,
                      jlong body,
                      auto readSlot) {
    if (index >= count || count != source.observations().size())
        return query.result(Kind::invalidInput);
    constexpr auto fixed = sizeof(rgn::SteeringFrameObservation) + sizeof(rgn::FormationEpoch)
                           + sizeof(rgn::FormationMemberAssignment) - sizeof(rgn::FormationSlot)
                           + sizeof(Limits) + sizeof(rgn::MovementBody) + sizeof(std::size_t)
                           + sizeof(rgn::SteeringOffsetResult);
    // O(1) conversion and scratch for one slot, regardless of table size.
    // For a list, host get(index) follows that implementation's own cost.
    query.reserve(count, 1, sizeof(rgn::FormationSlot), fixed);
    const auto type =
        checked(env, env.FindClass("rgn/motion/steering/SteeringTargets$FormationSlot"));
    const auto value = slot(env, readSlot(), type);
    query.recordMemberConversion();
    Record input(env, frame);
    const auto result = rgn::resolveAssignedFormationMember(
        source,
        readFrame(env, input.object("frame", "Lrgn/motion/steering/Steering$Frame;")),
        {revision(env, assignment, "formation"),
         revision(env, assignment, "population"),
         count,
         value},
        index,
        {std::bit_cast<std::uint64_t>(body)},
        epoch(env, input),
        query.work());
    return query.result(result.status, result.target);
}
}
}

using namespace rgn_java::jni;
using namespace rgn_java::jni::steering;

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeFormationTargets_center(JNIEnv* env,
                                                                    jclass,
                                                                    jobject owner,
                                                                    jobject roster,
                                                                    jobject observed,
                                                                    jobject expected,
                                                                    jobject limits) {
    return evaluate(
        *env, owner, limits, [&](FormationQuery& query, const rgn::NeighborSource& source) {
            Record members(*env, roster);
            const auto indices = members.object("indices", "Ljava/util/List;");
            Sequence list(*env);
            const auto size = count(list, indices);
            if (size > source.observations().size())
                return query.result(Kind::invalidInput);
            constexpr auto fixed = sizeof(rgn::FormationMembers) + sizeof(rgn::FormationEpoch)
                                   + sizeof(Limits) + sizeof(rgn::SteeringOffsetResult);
            query.reserve(size, size, sizeof(std::size_t), fixed);
            std::pmr::vector<std::size_t> values(&query.memory());
            values.reserve(size);
            const auto integer = checked(*env, env->FindClass("java/lang/Integer"));
            const auto read = checked(*env, env->GetMethodID(integer, "intValue", "()I"));
            append(*env, indices, size, [&](jobject value) {
                requireInstance(*env, value, integer);
                const auto index = env->CallIntMethod(value, read);
                pending(*env);
                values.push_back(static_cast<std::size_t>(index));
            });
            const auto result = rgn::resolveFormationCenter(
                source,
                {revision(*env, members, "formation"),
                 revision(*env, members, "population"),
                 values},
                {readEpoch(*env, observed), movement::readRevision(*env, expected)},
                query.work());
            return query.result(result.status, result.target);
        });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeFormationTargets_select(JNIEnv* env,
                                                                    jclass,
                                                                    jobject owner,
                                                                    jobject frame,
                                                                    jobject assignments,
                                                                    jint bodyIndex,
                                                                    jobject observed,
                                                                    jobject candidates,
                                                                    jdouble clearance,
                                                                    jobject limits) {
    return evaluate(
        *env, owner, limits, [&](FormationQuery& query, const rgn::NeighborSource& source) {
            Record assignment(*env, assignments);
            const auto slots = assignment.object("slots", "Ljava/util/List;");
            Sequence list(*env);
            const auto assigned = count(list, slots);
            const auto index = static_cast<std::size_t>(bodyIndex);
            if (index >= assigned || assigned != source.observations().size())
                return query.result(Kind::invalidInput);
            const auto offered = count(list, candidates);
            const auto total = assigned + offered;
            constexpr auto fixed = sizeof(rgn::FormationPlacementRequest)
                                   + sizeof(rgn::SteeringFrameObservation) + sizeof(Limits)
                                   + sizeof(rgn::FormationPlacementResult);
            query.reserve(total, total, sizeof(rgn::FormationSlot), fixed);
            // A assignments and C candidates occupy one bounded O(A+C) buffer
            // and take O(A+C) work to decode, outside the kernel occupancy checks.
            std::pmr::vector<rgn::FormationSlot> converted(&query.memory());
            converted.reserve(total);
            const auto type =
                checked(*env, env->FindClass("rgn/motion/steering/SteeringTargets$FormationSlot"));
            const auto add = [&](jobject value) { converted.push_back(slot(*env, value, type)); };
            append(*env, slots, assigned, add);
            append(*env, candidates, offered, add);
            Record input(*env, frame);
            const auto values = std::span<const rgn::FormationSlot>{converted};
            return query.result(rgn::selectFreeFormationSlot(
                source,
                readFrame(*env, input.object("frame", "Lrgn/motion/steering/Steering$Frame;")),
                {epoch(*env, input),
                 {revision(*env, assignment, "formation"),
                  revision(*env, assignment, "population"),
                  values.first(assigned)},
                 values.subspan(assigned),
                 index,
                 movement::readObservation(*env, observed),
                 clearance},
                query.work()));
        });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeFormationTargets_assignedSlot(JNIEnv* env,
                                                                          jclass,
                                                                          jobject owner,
                                                                          jobject frame,
                                                                          jobject assignments,
                                                                          jint index,
                                                                          jlong body,
                                                                          jobject limits) {
    return evaluate(
        *env, owner, limits, [&](FormationQuery& query, const rgn::NeighborSource& source) {
            Record input(*env, assignments);
            const auto slots = input.object("slots", "Ljava/util/List;");
            Sequence list(*env);
            return resolveMember(*env,
                                 query,
                                 source,
                                 frame,
                                 input,
                                 count(list, slots),
                                 static_cast<std::size_t>(index),
                                 body,
                                 [&] { return list.at(slots, index); });
        });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_NativeFormationTargets_assignedMember(JNIEnv* env,
                                                                            jclass,
                                                                            jobject owner,
                                                                            jobject frame,
                                                                            jobject assignment,
                                                                            jint index,
                                                                            jlong body,
                                                                            jobject limits) {
    return evaluate(
        *env, owner, limits, [&](FormationQuery& query, const rgn::NeighborSource& source) {
            Record input(*env, assignment);
            const auto count = input.integer("count");
            if (count < 0)
                return query.result(Kind::invalidInput);
            return resolveMember(*env,
                                 query,
                                 source,
                                 frame,
                                 input,
                                 static_cast<std::size_t>(count),
                                 static_cast<std::size_t>(index),
                                 body,
                                 [&] {
                                     return input.object(
                                         "slot",
                                         "Lrgn/motion/steering/SteeringTargets$FormationSlot;");
                                 });
        });
}
