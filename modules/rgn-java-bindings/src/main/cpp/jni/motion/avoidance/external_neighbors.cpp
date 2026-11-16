// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "external_neighbors.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/callback_dispatch.h"
#include <rgn/motion/neighbor_validation.h>
#include <algorithm>
#include <array>
#include <bit>
#include <limits>

namespace rgn_java::jni::avoidance {
namespace {
void charge(rgn::WorkBudget& work, std::uint64_t amount) {
    if (!work.consume(amount))
        throw Refusal{Kind::workLimit};
}

jobject excludedBody(JNIEnv& env, std::optional<rgn::MovementBody> value) {
    const auto type = checked(env, env.FindClass("java/util/OptionalLong"));
    const auto method =
        value ? checked(env, env.GetStaticMethodID(type, "of", "(J)Ljava/util/OptionalLong;"))
              : checked(env, env.GetStaticMethodID(type, "empty", "()Ljava/util/OptionalLong;"));
    return checked(
        env,
        value ? env.CallStaticObjectMethod(type, method, std::bit_cast<jlong>(value->value))
              : env.CallStaticObjectMethod(type, method));
}

jobject queryValue(JNIEnv& env, const rgn::NeighborQuery& query) {
    return construct(
        env,
        "rgn/motion/avoidance/NeighborSnapshot$Query",
        "(Lrgn/support/Revision;Lrgn/support/Revision;DLrgn/geometry/Bounds;Ljava/util/OptionalLong;)V",
        movement::revision(env, query.population),
        movement::revision(env, query.frame),
        static_cast<jdouble>(query.time),
        geometry::bounds(env, query.envelope),
        excludedBody(env, query.excluded));
}

Kind outcome(JNIEnv& env, jobject value) {
    required(env, value);
    const auto type = checked(env, env.GetObjectClass(value));
    const auto ordinal = checked(env, env.GetMethodID(type, "ordinal", "()I"));
    const auto code = env.CallIntMethod(value, ordinal);
    pending(env);
    constexpr std::array statuses{Kind::ready,
                                  Kind::outputLimit,
                                  Kind::stale,
                                  Kind::missingCoverage,
                                  Kind::workLimit,
                                  Kind::memoryLimit};
    if (code < 0 || static_cast<std::size_t>(code) >= statuses.size())
        return Kind::invalidInput;
    return statuses[static_cast<std::size_t>(code)];
}

class ExternalNeighbors final : public rgn::NeighborSource {
public:
    ExternalNeighbors(JNIEnv& env,
                      jobject index,
                      rgn::NeighborDescription description,
                      std::pmr::vector<rgn::NeighborObservation> actors,
                      std::size_t capacity)
        : description_(std::move(description)), actors_(std::move(actors)),
          scratch_(capacity, actors_.get_allocator().resource()),
          dispatch_(
              env, index, "rgn/internal/jni/motion/avoidance/NativeNeighborIndexCallbacks", 48),
          query_(dispatch_.method(
              env,
              "query",
              "(Lrgn/motion/avoidance/NeighborIndex;Lrgn/motion/avoidance/NeighborSnapshot$Query;IJ)Lrgn/motion/avoidance/NeighborIndex$Reply;")) {
    }

    const rgn::NeighborDescription& description() const noexcept override {
        return description_;
    }
    std::span<const rgn::NeighborObservation> observations() const noexcept override {
        return actors_;
    }
    rgn::NeighborBuildStatistics statistics() const noexcept override {
        return statistics_;
    }
    void recordBuild(const SourceState& state, std::uint64_t before) noexcept {
        statistics_.work = state.work.used() - before;
        statistics_.actors = actors_.size();
        statistics_.observationBytes = actors_.size() * sizeof(rgn::NeighborObservation);
        statistics_.retainedBytes = state.memory.resident();
        statistics_.peakRetainedBytes = state.memory.peak();
        statistics_.controlBytes = sizeof(ExternalNeighbors);
    }

    rgn::NeighborQueryResult query(const rgn::NeighborQuery& input,
                                   std::span<std::size_t> output,
                                   rgn::WorkBudget& work) const noexcept override {
        const auto before = work.used();
        if (!work.consume(1))
            return {Kind::workLimit, 0, 0, {}};
        auto status = rgn::neighborQueryStatus(description_, input);
        if (status != Kind::ready)
            return {status, 0, 0, {work.used() - before}};
        const auto capacity = std::min(output.size(), scratch_.size());
        auto result = dispatch_.call(
            rgn::NeighborQueryResult{Kind::resourceFailure, 0, 0, {}},
            [&](JNIEnv& env, jclass type, jobject index) {
                const auto available =
                    std::min(work.limit() - work.used(),
                             static_cast<std::uint64_t>(std::numeric_limits<jlong>::max()));
                Record reply(env,
                             checked(env,
                                     env.CallStaticObjectMethod(type,
                                                                query_,
                                                                index,
                                                                queryValue(env, input),
                                                                static_cast<jint>(capacity),
                                                                static_cast<jlong>(available))));
                return accept(env, reply, input, output, capacity, work);
            });
        result.statistics.work = work.used() - before;
        return result;
    }

private:
    rgn::NeighborQueryResult accept(JNIEnv& env,
                                    Record& reply,
                                    const rgn::NeighborQuery& input,
                                    std::span<std::size_t> output,
                                    std::size_t capacity,
                                    rgn::WorkBudget& work) const {
        constexpr rgn::NeighborQueryResult malformed{Kind::invalidInput, 0, 0, {}};
        const auto spent = reply.wide("work");
        if (spent < 0)
            return malformed;
        if (!work.consume(static_cast<std::uint64_t>(spent)))
            return {Kind::workLimit, 0, 0, {}};
        if (movement::readRevision(env, reply.object("revision", "Lrgn/support/Revision;"))
            != description_.revision)
            return {Kind::stale, 0, 0, {}};
        const auto kind =
            outcome(env, reply.object("outcome", "Lrgn/motion/avoidance/NeighborIndex$Outcome;"));
        const auto reportedCount = reply.integer("requiredCount");
        if (reportedCount < 0 || static_cast<std::size_t>(reportedCount) > actors_.size())
            return malformed;
        const auto count = static_cast<std::size_t>(reportedCount);
        const auto indices = static_cast<jintArray>(reply.object("indices", "[I"));
        required(env, indices);
        const auto size = env.GetArrayLength(indices);
        pending(env);
        if (kind == Kind::outputLimit)
            return !size && count > capacity ? rgn::NeighborQueryResult{kind, 0, count, {}}
                                             : malformed;
        if (kind != Kind::ready)
            return !size && !count ? rgn::NeighborQueryResult{kind, 0, 0, {}} : malformed;
        if (size != reportedCount || count > capacity)
            return malformed;
        // K results: reserve copy, validation and publication work before
        // touching the caller span. Read once into O(R) retained scratch for
        // R reserved slots. Sorted indices detect duplicates with O(1) state.
        // Scratch is used strictly inside the owner-checked synchronous call.
        // No per-query native allocation. Host index/VM work is separate.
        if (!work.consume(static_cast<std::uint64_t>(count) * 3))
            return {Kind::workLimit, 0, 0, {}};
        if (count) {
            env.GetIntArrayRegion(indices, 0, size, scratch_.data());
            pending(env);
        }
        jint previous = -1;
        for (const auto index : std::span(scratch_).first(count)) {
            if (index <= previous || static_cast<std::size_t>(index) >= actors_.size())
                return malformed;
            const auto& actor = actors_[static_cast<std::size_t>(index)];
            if ((input.excluded && actor.observation.body.value == input.excluded->value)
                || !actor.envelope.overlaps(input.envelope))
                return malformed;
            previous = index;
        }
        std::copy_n(scratch_.begin(), count, output.begin());
        return {Kind::ready, count, count, {0, 0, count}};
    }

    rgn::NeighborDescription description_;
    std::pmr::vector<rgn::NeighborObservation> actors_;
    mutable std::pmr::vector<jint> scratch_;
    CallbackDispatch dispatch_;
    jmethodID query_;
    rgn::NeighborBuildStatistics statistics_{};
};
}

rgn::NeighborBuild buildExternalNeighbors(JNIEnv& env,
                                          jobject index,
                                          SourceState& state,
                                          rgn::NeighborDescription description,
                                          std::pmr::vector<rgn::NeighborObservation> actors,
                                          std::size_t maximumResults) {
    const auto before = state.work.used();
    charge(state.work, 1);
    if (!rgn::validNeighborDescription(description))
        throw Refusal{Kind::invalidInput};
    {
        // N actors: O(N log N) setup comparisons, O(N) temporary IDs under
        // the same cap. Sorting IDs preserves the host's original actor order.
        // No BVH or host index copy. JVM/storage allocator overhead is separate.
        std::pmr::vector<std::uint64_t> bodies(&state.memory);
        bodies.reserve(actors.size());
        for (const auto& actor : actors) {
            charge(state.work, 1);
            if (!rgn::validNeighborObservation(actor, description.sampledAt))
                throw Refusal{Kind::invalidInput};
            bodies.push_back(actor.observation.body.value);
        }
        std::sort(bodies.begin(), bodies.end(), [&](auto a, auto b) {
            charge(state.work, 1);
            return a < b;
        });
        for (std::size_t i = 1; i < bodies.size(); ++i) {
            charge(state.work, 1);
            if (bodies[i - 1] == bodies[i])
                throw Refusal{Kind::duplicateBody};
        }
    }
    const auto capacity = std::min(maximumResults, actors.size());
    charge(state.work, capacity);
    auto source = std::allocate_shared<ExternalNeighbors>(
        std::pmr::polymorphic_allocator<ExternalNeighbors>(&state.memory),
        env,
        index,
        std::move(description),
        std::move(actors),
        capacity);
    source->recordBuild(state, before);
    return {Kind::ready, source, source->statistics()};
}
}
