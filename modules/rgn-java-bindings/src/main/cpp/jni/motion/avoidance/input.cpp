// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "input.h"
#include "../../geometry/values.h"
#include "../../movement/engagement.h"
#include "../../movement/values.h"
#include "../../support/sequence.h"
#include "../../navigation/execution/access.h"
#include "../steering/values.h"
#include <algorithm>

namespace rgn_java::jni::avoidance {
namespace {
void typed(JNIEnv& env, jobject value, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    requireInstance(env, value, type);
    env.DeleteLocalRef(type);
}
std::size_t inputBytes(JNIEnv& env, jobject value, bool coordinated, jobject conversion) {
    if (!value || !coordinated)
        return 0;
    Record input(env, value);
    Record limits(
        env, input.object("limits", "Lrgn/internal/jni/motion/avoidance/NativeAvoidance$Limits;"));
    const auto cap = amount(limits.wide("maximumInputBytes"));
    // Fixed borrowed metadata is preflighted even for empty lists. Remaining
    // staged arrays/nodes are charged by the child PMR, without double counting.
    constexpr auto metadata = sizeof(rgn::AvoidancePhaseInput) + sizeof(rgn::MovementPhasePermit);
    if (cap < metadata)
        throw steering::Refusal{rgn::SteeringStatus::memoryLimit};
    if (!conversion)
        return cap - metadata;
    Record conversionLimits(env, conversion);
    const auto wire = amount(conversionLimits.wide("maximumWireBytes"));
    if (wire < metadata)
        throw steering::Refusal{rgn::SteeringStatus::memoryLimit};
    // These are bounded native input records, not C25 wire allocations. The
    // explicit PMR cap and logical payload cap both apply; neither renews the
    // physical grant or includes JVM/reference/control overhead.
    return std::min(
        {cap - metadata, amount(conversionLimits.wide("maximumBytes")), wire - metadata});
}
std::optional<rgn::WorkBudget> conversionWork(JNIEnv& env, jobject value) {
    if (!value)
        return {};
    Record limits(env, value);
    return std::optional<rgn::WorkBudget>(std::in_place, amount(limits.wide("work")));
}
rgn::MovementEngagement appliedEngagement(JNIEnv& env, jobject value) {
    constexpr auto snapshot = "rgn/internal/jni/movement/NativeEngagement";
    if (navigation::execution::detail::instance(env, value, snapshot))
        return readPeer<movement::EngagementPeer>(env, value, snapshot).value;
    return navigation::execution::detail::withOwner(env, value, [](auto& owner) {
        auto engagement = navigation::execution::detail::engagement(owner);
        if (!engagement)
            throw Refusal{Kind::stale};
        return std::move(*engagement);
    });
}
void charge(rgn::WorkBudget& work, std::size_t count) {
    if (!work.consume(count))
        throw steering::Refusal{rgn::SteeringStatus::workLimit};
}
std::size_t count(Sequence& sequence, jobject values, std::size_t maximum) {
    const auto size = sequence.count(values);
    if (size < 0)
        throw steering::Refusal{rgn::SteeringStatus::invalidInput};
    if (static_cast<std::size_t>(size) > maximum)
        throw steering::Refusal{rgn::SteeringStatus::memoryLimit};
    return static_cast<std::size_t>(size);
}
std::optional<rgn::SourceRevision> revision(JNIEnv& env, Record& input, const char* field) {
    const auto value = optionalValue(env, input.object(field, "Ljava/util/Optional;"));
    if (!value)
        return {};
    typed(env, value, "rgn/support/Revision");
    return movement::readRevision(env, value);
}
}
Input::Input(JNIEnv& env,
             jobject input,
             bool coordinated,
             rgn::WorkBudget& work,
             std::pmr::memory_resource& memory,
             jobject conversion,
             InputMetrics* metrics)
    : conversionWork_(conversionWork(env, conversion)),
      memory_(inputBytes(env, input, coordinated, conversion),
              conversion ? *std::pmr::new_delete_resource() : memory),
      meter_{conversionWork_ ? *conversionWork_ : work,
             memory_,
             metrics,
             conversionWork_ ? conversionWork_->used() : work.used()},
      engagements_(&memory_), branches_(&memory_), windows_(&memory_), commitments_(&memory_),
      peers_(&memory_) {
    if (!input)
        return;
    Record value(env, input);
    population_ =
        readPeer<PopulationPeer>(
            env,
            value.object("population", "Lrgn/internal/jni/motion/avoidance/NativePopulation;"),
            "rgn/internal/jni/motion/avoidance/NativePopulation")
            .value;
    const auto index = amount(value.wide("selfIndex"));
    std::optional<rgn::AvoidanceVelocityPlane> plane;
    if (const auto p = optionalValue(env, value.object("velocityPlane", "Ljava/util/Optional;"))) {
        typed(env, p, "rgn/internal/jni/motion/avoidance/NativeAvoidance$VelocityPlane");
        Record fields(env, p);
        plane = rgn::AvoidanceVelocityPlane{
            geometry::vector(env, fields.object("normal", "Lrgn/geometry/Vec3;")),
            fields.number("offset"),
            fields.number("maximumResidual")};
    }
    if (coordinated) {
        Record limits(
            env,
            value.object("limits", "Lrgn/internal/jni/motion/avoidance/NativeAvoidance$Limits;"));
        maximumPeers_ = amount(limits.wide("maximumPeers"));
        maximumBranches_ = amount(limits.wide("maximumBranches"));
        maximumCallbackBytes_ = amount(limits.wide("maximumCallbackBytes"));
        auto& grant = conversionWork_ ? *conversionWork_ : work;
        commitments(env, value.object("commitments", "Ljava/util/List;"), grant);
        if (const auto p = optionalValue(env, value.object("permit", "Ljava/util/Optional;"))) {
            typed(env, p, "rgn/internal/jni/motion/avoidance/NativeAvoidance$Permit");
            permit(env, p, grant);
        }
    }
    value_.emplace(*population_,
                   index,
                   commitments_,
                   permit_ ? &*permit_ : nullptr,
                   value.flag("selfHullCoversPhase"),
                   plane);
    // Seal before any physical proposal uses the same legacy budget. On a
    // conversion exception, the member meter records only the visited prefix.
    meter_.finish();
}
const Branch& Input::branch(JNIEnv& env, jobject value, rgn::WorkBudget& work) {
    typed(env, value, "rgn/internal/jni/motion/avoidance/NativeContingencies$Branch");
    if (branches_.size() >= maximumBranches_)
        throw steering::Refusal{rgn::SteeringStatus::memoryLimit};
    charge(work, 1);
    branches_.emplace_back(env, value, maximumCallbackBytes_);
    return branches_.back();
}
const Window& Input::window(JNIEnv& env, jobject value, rgn::WorkBudget& work) {
    typed(env, value, "rgn/internal/jni/motion/avoidance/NativeContingencies$Window");
    Record input(env, value);
    windows_.emplace_back(
        movement::readRevision(env, input.object("revision", "Lrgn/support/Revision;")), memory_);
    auto& result = windows_.back();
    Sequence sequence(env);
    const auto values = input.object("branches", "Ljava/util/List;");
    const auto size = count(sequence, values, maximumBranches_ - branches_.size());
    result.branches_.reserve(size);
    for (std::size_t i = 0; i < size; ++i) {
        LocalFrame frame(env, 48);
        if (!frame.valid())
            throw JavaException{};
        result.branches_.push_back(&branch(env, sequence.at(values, static_cast<jint>(i)), work));
    }
    return result;
}
void Input::commitments(JNIEnv& env, jobject values, rgn::WorkBudget& work) {
    Sequence sequence(env);
    const auto size = count(sequence, values, maximumPeers_);
    charge(work, size);
    // P peers/B branches: O(P+B) conversion and temporary PMR, O(1) local
    // refs per row. One reserve keeps all sealed engagement references stable;
    // PMR list nodes keep adapters stable without rereading mutable Java lists.
    // Kernel verification, callbacks/VM/control allocations are excluded.
    engagements_.reserve(size);
    commitments_.reserve(size);
    for (std::size_t i = 0; i < size; ++i) {
        LocalFrame frame(env, 64);
        if (!frame.valid())
            throw JavaException{};
        const auto value = sequence.at(values, static_cast<jint>(i));
        typed(env, value, "rgn/internal/jni/motion/avoidance/NativeAvoidance$Commitment");
        Record input(env, value);
        engagements_.push_back(appliedEngagement(
            env,
            input.object("engagement",
                         "Lrgn/internal/jni/motion/avoidance/NativeAvoidance$EngagementSource;")));
        const auto b = optionalValue(env, input.object("branch", "Ljava/util/Optional;"));
        const auto w = optionalValue(env, input.object("window", "Ljava/util/Optional;"));
        commitments_.push_back({amount(input.wide("neighborIndex")),
                                engagements_.back(),
                                input.number("trackingError"),
                                b ? &branch(env, b, work) : nullptr,
                                w ? &window(env, w, work) : nullptr});
    }
}
void Input::permit(JNIEnv& env, jobject value, rgn::WorkBudget& work) {
    Record input(env, value);
    Sequence sequence(env);
    const auto values = input.object("peers", "Ljava/util/List;");
    const auto size = count(sequence, values, maximumPeers_);
    charge(work, size);
    peers_.reserve(size);
    for (std::size_t i = 0; i < size; ++i) {
        LocalFrame frame(env, 48);
        if (!frame.valid())
            throw JavaException{};
        const auto row = sequence.at(values, static_cast<jint>(i));
        typed(env, row, "rgn/internal/jni/motion/avoidance/NativeAvoidance$Peer");
        Record peer(env, row);
        peers_.push_back(
            {{std::bit_cast<std::uint64_t>(peer.wide("body"))},
             movement::readRevision(env, peer.object("execution", "Lrgn/support/Revision;")),
             std::bit_cast<std::uint64_t>(peer.wide("observationVersion")),
             std::bit_cast<std::uint64_t>(peer.wide("receiptSequence")),
             peer.number("trackingError"),
             revision(env, peer, "contingency")});
    }
    permit_.emplace(
        movement::readRevision(env, input.object("revision", "Lrgn/support/Revision;")),
        movement::readRevision(env, input.object("population", "Lrgn/support/Revision;")),
        movement::readRevision(env, input.object("frame", "Lrgn/support/Revision;")),
        rgn::MovementBody{std::bit_cast<std::uint64_t>(input.wide("body"))},
        std::bit_cast<std::uint64_t>(input.wide("observationVersion")),
        input.number("sampledAt"),
        input.number("duration"),
        peers_);
}
}
