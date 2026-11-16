// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "input.h"
#include <cmath>
#include "../../geometry/values.h"
#include "../../movement/engagement.h"
#include "../../movement/values.h"
#include "../../support/sequence.h"
#include "../../navigation/execution/access.h"
#include "../steering/values.h"
#include <algorithm>

namespace rgn_java::jni::avoidance {
namespace {
constexpr auto branchWireBytes = sizeof(rgn::MovementContingencyDescription) + sizeof(void*);
constexpr auto revisionAndReferenceBytes = sizeof(rgn::SourceRevision) + sizeof(void*);

void typed(JNIEnv& env, jobject value, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    requireInstance(env, value, type);
    env.DeleteLocalRef(type);
}
std::size_t
inputBytes(JNIEnv& env, jobject value, bool coordinated, jobject conversion, bool publicPermit) {
    if (!value || !coordinated)
        return 0;
    if (publicPermit)
        return amount(Record(env, conversion).wide("maximumBytes"));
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
             InputMetrics* metrics,
             const PublicProposal* proposal)
    : conversionWork_(conversionWork(env, conversion)),
      publicPermit_(
          input && coordinated && conversion
          && navigation::execution::detail::instance(
              env, input, "rgn/internal/jni/motion/avoidance/NativeAvoidance$PermitAttempt")),
      memory_(inputBytes(env, input, coordinated, conversion, publicPermit_),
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
    if (publicPermit_) {
        if (!proposal)
            throw Refusal{Kind::invalidInput};
        publicPermit(env,
                     value.object("permit", "Lrgn/coordination/PhaseCoordination$Permit;"),
                     conversion,
                     index,
                     *proposal);
    } else if (coordinated) {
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
void Input::admitWire(std::size_t bytes) {
    if (!wireRemaining_)
        return;
    if (bytes > *wireRemaining_)
        throw steering::Refusal{rgn::SteeringStatus::memoryLimit};
    *wireRemaining_ -= bytes;
}
const Branch& Input::branch(JNIEnv& env, jobject value, rgn::WorkBudget& work) {
    typed(env, value, "rgn/motion/avoidance/Contingency$Branch");
    if (branches_.size() >= maximumBranches_)
        throw steering::Refusal{rgn::SteeringStatus::memoryLimit};
    admitWire(branchWireBytes);
    charge(work, 1);
    branches_.emplace_back(env, value, maximumCallbackBytes_);
    return branches_.back();
}
const Window& Input::window(JNIEnv& env, jobject value, rgn::WorkBudget& work) {
    typed(env, value, "rgn/motion/avoidance/Contingency$Window");
    Record input(env, value);
    admitWire(revisionAndReferenceBytes);
    Sequence sequence(env);
    const auto values = input.object("branches", "Ljava/util/List;");
    auto maximum = maximumBranches_ - branches_.size();
    if (wireRemaining_)
        maximum = std::min(maximum, *wireRemaining_ / branchWireBytes);
    const auto size = count(sequence, values, maximum);
    windows_.emplace_back(
        movement::readRevision(env, input.object("revision", "Lrgn/support/Revision;")), memory_);
    auto& result = windows_.back();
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
    permitFields(env, input);
}
std::optional<rgn::SourceRevision>
Input::publicAlternative(JNIEnv& env, Record& peer, rgn::AvoidanceCommitment& commitment) {
    const auto value = optionalValue(env, peer.object("alternative", "Ljava/util/Optional;"));
    if (!value)
        return {};
    admitWire(revisionAndReferenceBytes);
    typed(env, value, "rgn/coordination/PhaseCoordination$Alternative");
    Record alternative(env, value);
    const auto expected =
        movement::readRevision(env, alternative.object("revision", "Lrgn/support/Revision;"));
    if (!expected.identity || !expected.revision)
        throw Refusal{Kind::invalidInput};
    const auto choice = alternative.object("value", "Lrgn/motion/avoidance/Contingency;");
    auto& work = *conversionWork_;
    if (navigation::execution::detail::instance(
            env, choice, "rgn/motion/avoidance/Contingency$Branch"))
        commitment.contingency = &branch(env, choice, work);
    else
        commitment.window = &window(env, choice, work);
    return expected;
}
void Input::publicPermit(JNIEnv& env,
                         jobject value,
                         jobject conversion,
                         std::size_t selfIndex,
                         const PublicProposal& proposal) {
    Record input(env, value), limits(env, conversion);
    permitFields(env, input);
    auto& permit = *permit_;
    const auto& source = *population_->source();
    const auto& observation = proposal.observation;
    // Validate the public proof before it can reach the stateful execution.
    // Kernel checks still own physical coverage, duration and verification.
    if (!permit.revision.identity || !permit.revision.revision || !permit.body.value
        || !permit.observationVersion || !std::isfinite(permit.sampledAt)
        || !std::isfinite(permit.duration) || permit.duration <= 0)
        throw Refusal{Kind::invalidInput};
    if (permit.population != source.description().revision
        || permit.frame != source.description().frame || permit.body.value != observation.body.value
        || permit.observationVersion != observation.version || permit.sampledAt != observation.time)
        throw Refusal{Kind::stale};
    const auto values = input.object("peers", "Ljava/util/List;");
    Sequence list(env);
    const auto count = list.count(values);
    if (count <= 0)
        throw steering::Refusal{rgn::SteeringStatus::invalidInput};
    const auto size = static_cast<std::size_t>(count);
    // Stable logical wire cap from the public permit contract. The fixed
    // metadata is three revisions, five integers, two scalars and one peer
    // array reference. Each row has one owner reference, one revision, four
    // integers and one scalar. Actual native staging has its own explicit cap.
    constexpr auto fixedBytes = 3 * sizeof(rgn::SourceRevision) + 5 * sizeof(std::uint64_t)
                                + 2 * sizeof(double) + sizeof(void*);
    constexpr auto peerBytes =
        sizeof(void*) + sizeof(rgn::SourceRevision) + 4 * sizeof(std::uint64_t) + sizeof(double);
    const auto wire = amount(limits.wide("maximumWireBytes"));
    if (wire < fixedBytes || size > (wire - fixedBytes) / peerBytes)
        throw steering::Refusal{rgn::SteeringStatus::memoryLimit};
    if (size >= source.observations().size())
        throw Refusal{Kind::invalidInput};
    charge(*conversionWork_, size);
    wireRemaining_ = wire - fixedBytes - size * peerBytes;
    maximumBranches_ = amount(limits.wide("maximumBranches"));
    maximumCallbackBytes_ = amount(limits.wide("maximumCallbackBytes"));
    // P peers and B branches: O(P+B) staging work and temporary PMR, with
    // one charged read per peer/branch. Wire headroom bounds each window
    // before accessing its branches. Reserved vectors and list nodes keep
    // borrows stable; host list, JVM, refcount/verification costs excluded.
    engagements_.reserve(size);
    commitments_.reserve(size);
    peers_.reserve(size);
    const auto adapter =
        checked(env, env.FindClass("rgn/internal/jni/navigation/execution/BoundExecution"));
    const auto ownerMethod = checked(
        env,
        env.GetStaticMethodID(
            adapter,
            "nativeOwner",
            "(Lrgn/navigation/execution/MovementExecution;)Lrgn/internal/jni/navigation/execution/NativeExecution$Owner;"));
    std::optional<std::size_t> previous;
    for (jint i = 0; i < count; ++i) {
        LocalFrame frame(env, 48);
        if (!frame.valid())
            throw JavaException{};
        const auto row = list.at(values, i);
        typed(env, row, "rgn/coordination/PhaseCoordination$Peer");
        Record peer(env, row);
        const auto index = peer.wide("actorIndex");
        const auto actor = amount(index);
        const auto tracking = peer.number("trackingError");
        const auto execution =
            movement::readRevision(env, peer.object("execution", "Lrgn/support/Revision;"));
        if (actor == selfIndex || actor >= source.observations().size()
            || (previous && actor <= *previous) || !std::isfinite(tracking) || tracking < 0
            || !execution.identity || !execution.revision)
            throw Refusal{Kind::invalidInput};
        const auto owner =
            checked(env,
                    env.CallStaticObjectMethod(
                        adapter,
                        ownerMethod,
                        peer.object("owner", "Lrgn/navigation/execution/MovementExecution;")));
        if (env.IsSameObject(owner, proposal.owner))
            throw Refusal{Kind::invalidInput};
        const auto& engagement = engagements_.emplace_back(appliedEngagement(env, owner));
        const auto body = std::bit_cast<std::uint64_t>(peer.wide("body"));
        const auto version = std::bit_cast<std::uint64_t>(peer.wide("observationVersion"));
        const auto receipt = std::bit_cast<std::uint64_t>(peer.wide("receiptSequence"));
        const auto& applied = engagement.observation();
        if (applied.owner != execution || applied.body.value != body || applied.version != version
            || engagement.receiptSequence() != receipt)
            throw Refusal{Kind::stale};
        auto& commitment = commitments_.emplace_back(actor, engagement, tracking);
        const auto expected = publicAlternative(env, peer, commitment);
        peers_.push_back({{body}, execution, version, receipt, tracking, expected});
        previous = actor;
    }
    permit.peers = peers_;
}
void Input::permitFields(JNIEnv& env, Record& input) {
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
