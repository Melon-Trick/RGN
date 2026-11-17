// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../plan/publication.h"
#include "source.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_context_NativeAgentRequest.h"
#include "rgn_internal_jni_navigation_context_NativeDestinationRanking.h"
#include <bit>

namespace rgn_java::jni::navigation {
namespace {
using Issue = rgn::NavigationIssue;
constexpr auto eligibilityClass = "rgn/navigation/context/DestinationRanking$Eligibility";
constexpr auto eligibilityType = "Lrgn/navigation/context/DestinationRanking$Eligibility;";
constexpr auto entryClass = "rgn/navigation/context/DestinationRanking$Entry";
constexpr auto rankingClass = "rgn/internal/jni/navigation/context/NativeDestinationRanking";

struct RankingPeer {
    // Ownership and destruction order matter: rank holds references to the
    // final PlanPeer's work and allocator even before any plan is selected.
    std::unique_ptr<PlanPeer> plan;
    std::optional<rgn::NavigationDestinationRanking> ranking;
};
RankingPeer& rankingPeer(jlong handle) {
    return *reinterpret_cast<RankingPeer*>(static_cast<std::uintptr_t>(handle));
}

// One C-element PMR table, O(C) work and O(1) live local JNI references during
// conversion. The table is charged to the same aggregate PMR as the native
// graph. Java array/VM and host costs are separate.
rgn::NavigationDestination candidate(JNIEnv& env, jobject value) {
    Record row(env, value);
    const auto domain = readSourceDomain(
        env, row.object("domain", "Lrgn/navigation/context/NavigationSourceComposition$Domain;"));
    if (!domain)
        throw std::invalid_argument("Unknown candidate domain");
    return {std::bit_cast<std::uint64_t>(row.wide("id")),
            {*domain, movement::readState(env, row.object("state", "Lrgn/movement/State;"))},
            row.flag("allowed"),
            row.number("terminalCost")};
}

jobjectArray entries(JNIEnv& env, std::span<const rgn::DestinationRank> ranks) {
    // The native contract returns one row per input; the original count is a
    // jsize. The typed Java array is filled once in native order. Local frames
    // keep references bounded even when thousands of entries are projected.
    const auto type = checked(env, env.FindClass(entryClass));
    const auto constructor = checked(
        env,
        env.GetMethodID(
            type,
            "<init>",
            "(JLrgn/navigation/context/DestinationRanking$Eligibility;DLjava/util/Optional;)V"));
    const auto array =
        checked(env, env.NewObjectArray(static_cast<jsize>(ranks.size()), type, nullptr));
    const std::array eligibility{enumValue(env, eligibilityClass, "REACHABLE", eligibilityType),
                                 enumValue(env, eligibilityClass, "EXCLUDED", eligibilityType),
                                 enumValue(env, eligibilityClass, "ABSENT", eligibilityType),
                                 enumValue(env, eligibilityClass, "UNREACHABLE", eligibilityType)};
    for (std::size_t index = 0; index < ranks.size(); ++index) {
        LocalFrame local(env, 16);
        checked(env, local.valid());
        const auto& rank = ranks[index];
        const auto costs = rank.costs ? construct(env,
                                                  "rgn/navigation/context/DestinationRanking$Costs",
                                                  "(DD)V",
                                                  rank.costs->route,
                                                  rank.costs->total)
                                      : nullptr;
        const auto element =
            checked(env,
                    env.NewObject(type,
                                  constructor,
                                  std::bit_cast<jlong>(rank.candidate.id),
                                  eligibility.at(static_cast<std::size_t>(rank.eligibility)),
                                  rank.candidate.terminalCost,
                                  optional(env, costs)));
        env.SetObjectArrayElement(array, static_cast<jsize>(index), element);
        pending(env);
    }
    return array;
}

jobject publishRanking(JNIEnv& env,
                       const rgn::NavigationDestinationBuild& built,
                       std::unique_ptr<RankingPeer> peer) {
    reserveLocals(env);
    auto& plan = *peer->plan;
    const auto cause = Call::current()->cause();
    auto outcome = built.problem.issue == Issue::search
                       ? searchStatusValue(env, built.report.search.status)
                       : statusValue(env, built.problem);
    if (cause)
        outcome = status(env, "CALLBACK_FAILURE");
    else if (plan.work.exhausted())
        outcome = status(env, "WORK_LIMIT");
    else if (plan.memory.exhausted())
        outcome = status(env, "MEMORY_LIMIT");
    else if (plan.memory.allocationFailed())
        outcome = status(env, "ALLOCATION_FAILURE");
    const auto ready = peer->ranking && !Call::current()->failed() && !plan.work.exhausted()
                       && !plan.memory.exhausted() && !plan.memory.allocationFailed();
    const auto rows = ready ? entries(env, peer->ranking->entries()) : nullptr;
    const auto work = plan.work.used();
    const auto peak = plan.memory.peak();
    auto resident = ready ? plan.memory.resident() : 0;
    if (ready
        && peer->ranking->entries().front().eligibility != rgn::DestinationEligibility::reachable) {
        peer->ranking.reset();
        peer->plan.reset();
        resident = 0;
    }
    const auto report = construct(
        env,
        "rgn/navigation/context/DestinationRanking$Report",
        "(Lrgn/support/Revision;Lrgn/support/Revision;JJJLrgn/navigation/search/SearchQuery$Statistics;)V",
        movement::revision(env, built.report.search.revision),
        movement::revision(env, built.report.world),
        static_cast<jlong>(work),
        static_cast<jlong>(resident),
        static_cast<jlong>(peak),
        searchStatistics(env, built.report.search.traversal));
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/internal/jni/navigation/context/NativeDestinationRanking$Build",
            "(Lrgn/support/Status;Lrgn/navigation/context/DestinationRanking$Report;Lrgn/internal/jni/navigation/context/NativeDestinationRanking;[Lrgn/navigation/context/DestinationRanking$Entry;Ljava/lang/Throwable;)V",
            outcome,
            report,
            owner,
            rows,
            cause);
    };
    const auto output =
        ready ? publishPeer(env,
                            std::move(peer),
                            [&](jlong address) {
                                return finish(construct(env, rankingClass, "(J)V", address));
                            })
              : finish(nullptr);
    Call::current()->resultOwnsCause(cause);
    return output;
}
} // namespace
} // namespace rgn_java::jni::navigation

using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeAgentRequest_rankValue(JNIEnv* env,
                                                                      jclass,
                                                                      jlong handle,
                                                                      jobject revision,
                                                                      jobjectArray candidates,
                                                                      jlong work,
                                                                      jlong maximumWireBytes,
                                                                      jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        required(*env, candidates);
        const auto& request = navigation::requestPeer(handle);
        auto peer = std::make_unique<navigation::RankingPeer>();
        peer->plan = std::make_unique<navigation::PlanPeer>(
            request.current, navigation::size(work), navigation::size(maximumBytes));
        auto& plan = *peer->plan;
        rgn::NavigationDestinationBuild built;
        const auto graph = movement::readRevision(*env, revision);
        built.report.search.revision = graph;
        const auto count = env->GetArrayLength(candidates);
        pending(*env);
        const auto wire = navigation::size(maximumWireBytes);
        if (wire < sizeof(rgn::SourceRevision)
            || static_cast<std::size_t>(count)
                   > (wire - sizeof(rgn::SourceRevision)) / sizeof(rgn::NavigationDestination))
            built.problem.issue = rgn::NavigationIssue::memoryLimit;
        else if (!plan.work.consume(static_cast<std::uint64_t>(count)))
            built.problem.issue = rgn::NavigationIssue::workLimit;
        else {
            try {
                std::pmr::vector<rgn::NavigationDestination> values(&plan.memory);
                values.reserve(static_cast<std::size_t>(count));
                for (jsize index = 0; index < count; ++index) {
                    LocalFrame local(*env, 24);
                    checked(*env, local.valid());
                    const auto row = env->GetObjectArrayElement(candidates, index);
                    pending(*env);
                    values.push_back(navigation::candidate(*env, row));
                }
                plan.begin();
                built = request.value.rank(values, graph, plan.work, plan.memory);
                if (built.ranking && !plan.work.consume(built.ranking->entries().size()))
                    built.problem.issue = rgn::NavigationIssue::workLimit;
                else
                    peer->ranking = std::move(built.ranking);
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                built.problem.issue = rgn::NavigationIssue::memoryLimit;
            } catch (const std::bad_alloc&) {
                built.problem.issue = rgn::NavigationIssue::allocationFailure;
            }
        }
        // A failed output reservation can leave a core result in built. It
        // borrows PlanPeer's PMR, so retire it before handing the peer away.
        built.ranking.reset();
        return navigation::publishRanking(*env, built, std::move(peer));
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeDestinationRanking_openValue(
    JNIEnv* env, jclass, jlong handle, jlong id, jobject revision) {
    return invoke<jobject>(*env, [&] {
        auto& ranking = navigation::rankingPeer(handle);
        if (!ranking.plan || !ranking.ranking)
            return navigation::publishPlanRefusal(
                *env, {rgn::NavigationIssue::invalidInput}, nullptr);
        ranking.plan->begin();
        auto built = ranking.ranking->open(std::bit_cast<std::uint64_t>(id),
                                           movement::readRevision(*env, revision));
        if (!built.plan)
            return navigation::publishPlanRefusal(*env, built.problem, ranking.plan.get());
        ranking.plan->value = std::move(built.plan);
        ranking.ranking.reset();
        return navigation::publishPlan(*env, built.problem, std::move(ranking.plan));
    });
}
JNIEXPORT void JNICALL
Java_rgn_internal_jni_navigation_context_NativeDestinationRanking_destroyValue(JNIEnv* env,
                                                                               jclass,
                                                                               jlong handle) {
    invoke<bool>(*env, [&] {
        delete &navigation::rankingPeer(handle);
        return true;
    });
}
