// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "fixed_values.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../support/list_cursor.h"
#include "../../support/sequence.h"
#include "../../support/text.h"
#include <array>
#include <algorithm>
#include <limits>
#include <type_traits>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;
struct StatusEntry {
    const char* detail;
    const char* status;
    const char* issue;
};
constexpr std::array statuses{
    StatusEntry{"READY", "READY", "NONE"},
    StatusEntry{"INVALID_INPUT", "INVALID", "INVALID_INPUT"},
    StatusEntry{"INVALID_SETTINGS", "INVALID", "INVALID_SETTINGS"},
    StatusEntry{"UNKNOWN_STRATEGY", "UNSUPPORTED", "UNKNOWN_STRATEGY"},
    StatusEntry{"TERM_LIMIT", "MEMORY_LIMIT", "TERM_LIMIT"},
    StatusEntry{"WORK_LIMIT", "WORK_LIMIT", "OTHER"},
    StatusEntry{"MEMORY_LIMIT", "MEMORY_LIMIT", "OTHER"},
    StatusEntry{"ALLOCATION_FAILURE", "ALLOCATION_FAILURE", "OTHER"},
    StatusEntry{"CALLBACK_FAILURE", "CALLBACK_FAILURE", "OTHER"},
    StatusEntry{"NUMERIC_RANGE", "NUMERIC_RANGE", "OTHER"},
    StatusEntry{"MISSING_TARGET_MOTION", "MISSING_DATA", "MISSING_TARGET_MOTION"},
    StatusEntry{"STALE_TARGET", "STALE", "STALE_TARGET"},
    StatusEntry{"INCOMPATIBLE_FRAME", "INVALID", "INCOMPATIBLE_FRAME"},
    StatusEntry{"INCOMPATIBLE_INTERVAL", "INVALID", "INCOMPATIBLE_INTERVAL"},
    StatusEntry{"UNDEFINED_DIRECTION", "REFUSED", "UNDEFINED_DIRECTION"},
    StatusEntry{"MISSING_PLANE", "MISSING_DATA", "MISSING_PLANE"},
    StatusEntry{"MISSING_FACING_OBSERVATION", "MISSING_DATA", "MISSING_FACING_OBSERVATION"},
    StatusEntry{"STALE_FACING", "STALE", "STALE_FACING"},
    StatusEntry{"INCOMPATIBLE_AXIS", "INVALID", "INCOMPATIBLE_AXIS"},
    StatusEntry{"MISSING_DISPLACEMENT_PREDICTION", "MISSING_DATA", "MISSING_DISPLACEMENT"},
    StatusEntry{"STALE_DISPLACEMENT_PREDICTION", "STALE", "STALE_DISPLACEMENT"},
    StatusEntry{"PREDICTION_HORIZON_EXCEEDED", "REFUSED", "PREDICTION_HORIZON_EXCEEDED"},
    StatusEntry{"MISSING_REGION_CANDIDATE", "MISSING_DATA", "MISSING_REGION_CANDIDATE"},
    StatusEntry{"MISSING_FORMATION_TARGET", "MISSING_DATA", "OTHER"},
    StatusEntry{"MISSING_FIELD_SAMPLE", "MISSING_DATA", "MISSING_FIELD_SAMPLE"},
    StatusEntry{"NO_INTERCEPTION", "REFUSED", "NO_INTERCEPTION"},
    StatusEntry{"TRAIL_SAMPLE_LIMIT", "MEMORY_LIMIT", "TRAIL_SAMPLE_LIMIT"},
    StatusEntry{"DISCONTINUOUS_TRAIL", "INVALID", "DISCONTINUOUS_TRAIL"},
    StatusEntry{"INSUFFICIENT_TRAIL", "MISSING_DATA", "INSUFFICIENT_TRAIL"}};
static_assert(statuses.size() == static_cast<std::size_t>(Kind::insufficientTrail) + 1);
bool matches(JNIEnv& env, jobject value, const char* name) {
    return enumMatches(env, value, "rgn/support/Status", name, "Lrgn/support/Status;");
}
rgn::Vec3 vector(JNIEnv& env, Record& record, const char* field) {
    return geometry::vector(env, record.object(field, "Lrgn/geometry/Vec3;"));
}
std::optional<rgn::Vec3> optionalVector(JNIEnv& env, Record& record, const char* field) {
    const auto object = record.object(field, "Lrgn/geometry/Vec3;");
    return object ? std::optional{geometry::vector(env, object)} : std::nullopt;
}
std::optional<double> number(JNIEnv& env, jobject value) {
    required(env, value);
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto present = checked(env, env.GetMethodID(type, "isPresent", "()Z"));
    const bool has = env.CallBooleanMethod(value, present);
    pending(env);
    std::optional<double> result;
    if (has) {
        const auto method = checked(env, env.GetMethodID(type, "getAsDouble", "()D"));
        result = env.CallDoubleMethod(value, method);
        pending(env);
    }
    env.DeleteLocalRef(type);
    return result;
}
rgn::SteeringFacingObservation facing(JNIEnv& env, jobject input) {
    Record v(env, input);
    return {vector(env, v, "forward"),
            vector(env, v, "angularVelocity"),
            readEpoch(env, v.object("epoch", "Lrgn/motion/steering/Steering$Epoch;")),
            optionalVector(env, v, "upHint")};
}
jobject facing(JNIEnv& env, const rgn::SteeringFacingObservation& v) {
    return construct(
        env,
        "rgn/motion/steering/Steering$FacingObservation",
        "(Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;Lrgn/motion/steering/Steering$Epoch;Lrgn/geometry/Vec3;)V",
        geometry::vector(env, v.forward),
        geometry::vector(env, v.angularVelocity),
        epochValue(env, v.epoch),
        v.upHint ? geometry::vector(env, *v.upHint) : nullptr);
}
rgn::SteeringDriveTarget drive(JNIEnv& env, jobject input) {
    required(env, input);
    const auto is = [&](const char* name) {
        const auto type = checked(env, env.FindClass(name));
        const bool result = env.IsInstanceOf(input, type);
        env.DeleteLocalRef(type);
        pending(env);
        return result;
    };
    Record v(env, input);
    if (is("rgn/motion/steering/Steering$Direction"))
        return rgn::SteeringDirectionTarget{vector(env, v, "direction"), v.number("speed")};
    if (is("rgn/motion/steering/Steering$Velocity"))
        return rgn::SteeringVelocityTarget{vector(env, v, "velocity")};
    if (is("rgn/motion/steering/Steering$DirectedAcceleration"))
        return rgn::SteeringDirectedAccelerationTarget{vector(env, v, "direction"),
                                                       v.number("magnitude")};
    if (is("rgn/motion/steering/Steering$Acceleration"))
        return rgn::SteeringAccelerationTarget{vector(env, v, "acceleration")};
    if (is("rgn/motion/steering/Steering$Brake"))
        return rgn::SteeringBrakeTarget{v.number("deceleration")};
    if (is("rgn/motion/steering/Steering$Coast"))
        return rgn::SteeringCoastTarget{};
    throw Refusal{Kind::invalidInput};
}
jobject drive(JNIEnv& env, const rgn::SteeringDriveTarget& source) {
    return std::visit(
        [&](const auto& v) -> jobject {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, rgn::SteeringDirectionTarget>)
                return construct(env,
                                 "rgn/motion/steering/Steering$Direction",
                                 "(Lrgn/geometry/Vec3;D)V",
                                 geometry::vector(env, v.direction),
                                 v.speed);
            else if constexpr (std::is_same_v<T, rgn::SteeringVelocityTarget>)
                return construct(env,
                                 "rgn/motion/steering/Steering$Velocity",
                                 "(Lrgn/geometry/Vec3;)V",
                                 geometry::vector(env, v.velocity));
            else if constexpr (std::is_same_v<T, rgn::SteeringDirectedAccelerationTarget>)
                return construct(env,
                                 "rgn/motion/steering/Steering$DirectedAcceleration",
                                 "(Lrgn/geometry/Vec3;D)V",
                                 geometry::vector(env, v.direction),
                                 v.magnitude);
            else if constexpr (std::is_same_v<T, rgn::SteeringAccelerationTarget>)
                return construct(env,
                                 "rgn/motion/steering/Steering$Acceleration",
                                 "(Lrgn/geometry/Vec3;)V",
                                 geometry::vector(env, v.acceleration));
            else if constexpr (std::is_same_v<T, rgn::SteeringBrakeTarget>)
                return construct(env, "rgn/motion/steering/Steering$Brake", "(D)V", v.deceleration);
            else
                return construct(env, "rgn/motion/steering/Steering$Coast", "()V");
        },
        source);
}
}
rgn::SteeringFacingObservation readFacing(JNIEnv& env, jobject value) {
    return facing(env, value);
}
jobject facingValue(JNIEnv& env, const rgn::SteeringFacingObservation& value) {
    return facing(env, value);
}
std::size_t amount(jlong value) {
    if (value < 0 || static_cast<std::uint64_t>(value) > std::numeric_limits<std::size_t>::max())
        throw std::invalid_argument("Invalid steering amount");
    return static_cast<std::size_t>(value);
}
const char* statusName(Kind value) {
    return statuses.at(static_cast<std::size_t>(value)).status;
}
jobject detailValue(JNIEnv& env, Kind value) {
    return enumValue(env,
                     "rgn/internal/jni/motion/steering/NativeRegistry$Detail",
                     statuses.at(static_cast<std::size_t>(value)).detail,
                     "Lrgn/internal/jni/motion/steering/NativeRegistry$Detail;");
}
jobject issueValue(JNIEnv& env, Kind value) {
    return enumValue(env,
                     "rgn/motion/steering/Steering$Issue",
                     statuses.at(static_cast<std::size_t>(value)).issue,
                     "Lrgn/motion/steering/Steering$Issue;");
}
jobject fixedIssueValue(JNIEnv& env, Kind value) {
    // Fixed preference queries carry resource and range failures in Status.
    const bool noIssue =
        value == Kind::memoryLimit || value == Kind::workLimit || value == Kind::numericRange;
    return issueValue(env, noIssue ? Kind::ready : value);
}
Kind readDetail(JNIEnv& env, jobject value) {
    for (std::size_t i = 0; i < statuses.size(); ++i)
        if (enumMatches(env,
                        value,
                        "rgn/internal/jni/motion/steering/NativeRegistry$Detail",
                        statuses[i].detail,
                        "Lrgn/internal/jni/motion/steering/NativeRegistry$Detail;"))
            return static_cast<Kind>(i);
    throw Refusal{Kind::invalidInput};
}
Kind callbackStatus(JNIEnv& env, jobject status, jobject issue) {
    required(env, status);
    required(env, issue);
    for (std::size_t i = 0; i < statuses.size(); ++i) {
        const auto& entry = statuses[i];
        // The legacy callback Issue has no formation member. Do not invent a
        // specific missing datum from the generic OTHER + MISSING_DATA pair.
        if (i == static_cast<std::size_t>(Kind::missingFormationTarget))
            continue;
        if (!matches(env, status, entry.status))
            continue;
        constexpr auto issueType = "rgn/motion/steering/Steering$Issue";
        constexpr auto issueSignature = "Lrgn/motion/steering/Steering$Issue;";
        const auto kind = static_cast<Kind>(i);
        const bool resourceFailure =
            kind == Kind::memoryLimit || kind == Kind::workLimit || kind == Kind::allocationFailure;
        if (enumMatches(env, issue, issueType, entry.issue, issueSignature)
            || (resourceFailure && enumMatches(env, issue, issueType, "NONE", issueSignature)))
            return kind;
    }
    // A returned pair outside the public vocabulary is malformed input.
    // CallbackDispatch owns the distinct case where the host actually threw.
    return Kind::invalidInput;
}
rgn::SteeringEpoch readEpoch(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {movement::readRevision(env, input.object("frame", "Lrgn/support/Revision;")),
            input.number("time")};
}
rgn::SteeringFrameObservation readFrame(JNIEnv& env, jobject value) {
    Record frame(env, value);
    return {vector(env, frame, "origin"),
            vector(env, frame, "forward"),
            vector(env, frame, "upHint"),
            vector(env, frame, "linearVelocity"),
            vector(env, frame, "angularVelocity"),
            readEpoch(env, frame.object("epoch", "Lrgn/motion/steering/Steering$Epoch;")),
            movement::readRevision(env, frame.object("observation", "Lrgn/support/Revision;"))};
}
jobject epochValue(JNIEnv& env, const rgn::SteeringEpoch& value) {
    return construct(env,
                     "rgn/motion/steering/Steering$Epoch",
                     "(Lrgn/support/Revision;D)V",
                     movement::revision(env, value.frame),
                     value.time);
}
jobject numberValue(JNIEnv& env, std::optional<double> value) {
    const auto type = checked(env, env.FindClass("java/util/OptionalDouble"));
    const auto method = checked(env,
                                env.GetStaticMethodID(type,
                                                      value ? "of" : "empty",
                                                      value ? "(D)Ljava/util/OptionalDouble;"
                                                            : "()Ljava/util/OptionalDouble;"));
    const auto result = checked(env,
                                value ? env.CallStaticObjectMethod(type, method, *value)
                                      : env.CallStaticObjectMethod(type, method));
    env.DeleteLocalRef(type);
    return result;
}
Reader::Reader(JNIEnv& env,
               rgn::WorkBudget& work,
               std::pmr::memory_resource& memory,
               std::size_t keys)
    : env_(env), work_(work), memory_(memory), keys_(keys), strings_(&memory), terms_(&memory),
      motions_(&memory) {}
void Reader::reserveKeyBytes(std::size_t bytes) {
    if (bytes > keys_)
        throw Refusal{rgn::SteeringStatus::memoryLimit};
    reservePayloadBytes(bytes);
    keys_ -= bytes;
}
void Reader::limitPayloadBytes(std::size_t bytes) {
    payloadBytes_ = payloadBytes_ ? std::min(*payloadBytes_, bytes) : bytes;
}
void Reader::reservePayloadBytes(std::size_t bytes) {
    if (bytes > std::numeric_limits<std::size_t>::max() - payloadUsed_
        || (payloadBytes_ && bytes > *payloadBytes_))
        throw Refusal{rgn::SteeringStatus::memoryLimit};
    if (payloadBytes_)
        *payloadBytes_ -= bytes;
    payloadUsed_ += bytes;
}
std::string_view Reader::key(jobject source, CompositionKeys* wireKeys) {
    if (!source)
        return {};
    const auto maximum = payloadBytes_ ? std::min(keys_, *payloadBytes_) : keys_;
    if (wireKeys && wireKeys->used == wireKeys->axes.size())
        throw Refusal{Kind::invalidInput};
    auto& allocator = wireKeys ? wireKeys->memory : memory_;
    const bool admitted = wireKeys && wireKeys->work == CompositionKeys::Work::admittedBytes;
    auto bytes = readText(
        env_, static_cast<jstring>(source), maximum, admitted ? nullptr : &work_, allocator);
    if (bytes.empty())
        throw Refusal{Kind::invalidInput};
    if (admitted && !work_.consume(bytes.size()))
        throw Refusal{Kind::workLimit};
    if (wireKeys) {
        // In a standalone composition the key width is a per-axis cap. The
        // wire budget still covers the sum of all UTF-8 bytes.
        reservePayloadBytes(bytes.size());
        // For K admitted UTF-8 bytes, O(K) exact wire storage and one encoding
        // per key. The six controls and all resulting views stay local to this
        // synchronous request without list nodes or scratch. VM costs are excluded.
        const auto& stored = wireKeys->axes[wireKeys->used++].emplace(std::move(bytes));
        return {stored.data(), stored.size()};
    }
    reserveKeyBytes(bytes.size());
    strings_.emplace_back(bytes.data(), bytes.size());
    return strings_.back();
}
rgn::SteeringLeadPrediction readLead(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {vector(env, input, "acceleration"),
            input.number("anticipation"),
            input.number("modelUntil")};
}

rgn::SteeringPredictionSettings readPredictionSettings(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {input.number("maximumTime"),
            number(env, input.object("maximumAcceleration", "Ljava/util/OptionalDouble;"))};
}

rgn::SteeringTargetMotion readTargetMotion(JNIEnv& env, jobject value) {
    Record m(env, value);
    const auto mode = m.object("timeModel", "Lrgn/motion/steering/Steering$TimeModel;");
    const bool linear = enumMatches(env,
                                    mode,
                                    "rgn/motion/steering/Steering$TimeModel",
                                    "LINEAR",
                                    "Lrgn/motion/steering/Steering$TimeModel;");
    if (!linear
        && !enumMatches(env,
                        mode,
                        "rgn/motion/steering/Steering$TimeModel",
                        "INSTANTANEOUS",
                        "Lrgn/motion/steering/Steering$TimeModel;"))
        throw Refusal{Kind::invalidInput};
    return {vector(env, m, "velocity"),
            movement::readRevision(env, m.object("frame", "Lrgn/support/Revision;")),
            movement::readRevision(env, m.object("observation", "Lrgn/support/Revision;")),
            m.number("sampledAt"),
            m.number("validUntil"),
            linear ? rgn::SteeringTargetTimeModel::linear
                   : rgn::SteeringTargetTimeModel::instantaneous};
}

rgn::SteeringTarget Reader::target(jobject input,
                                   std::optional<rgn::SteeringTargetMotion>& motion) {
    if (!input)
        return {};
    Record v(env_, input);
    if (const auto object = v.object("motion", "Lrgn/motion/steering/Steering$TargetMotion;")) {
        motion = readTargetMotion(env_, object);
    }
    return {vector(env_, v, "position"), motion ? &*motion : nullptr};
}
rgn::SteeringTargetObservation Reader::targetObservation(jobject source) {
    required(env_, source);
    std::optional<rgn::SteeringTargetMotion> motion;
    const auto value = target(source, motion);
    return {value.position, motion};
}
std::span<const rgn::SteeringTerm> Reader::terms(jobject source, std::size_t maximum) {
    Sequence list(env_);
    const auto count = list.count(source);
    if (count < 0)
        throw Refusal{Kind::invalidInput};
    if (static_cast<std::size_t>(count) > maximum)
        throw Refusal{Kind::termLimit};
    if (!work_.consume(count))
        throw Refusal{Kind::workLimit};
    // N terms and K key bytes: O(N+K) native conversion work and payload.
    // One iterator avoids repeated indexed lookup on sequential lists. Compare
    // its length to the admitted count before the native evaluation. Reserve
    // motions before forming views; stable string nodes prevent SSO relocation.
    // Java iterator implementations and VM/allocator costs are separate.
    terms_.reserve(count);
    motions_.resize(count);
    const auto type = checked(env_, env_.FindClass("rgn/motion/steering/Steering$Term"));
    ListCursor cursor(env_, source);
    for (jint i = 0; i < count; ++i) {
        if (!cursor.hasNext())
            throw Refusal{Kind::invalidInput};
        LocalFrame frame(env_, 32);
        if (!frame.valid())
            throw JavaException{};
        auto value = cursor.next();
        requireInstance(env_, value, type);
        Record v(env_, value);
        const auto mode = v.object("strategy", "Ljava/lang/String;");
        required(env_, mode);
        const auto input = v.object("target", "Lrgn/motion/steering/Steering$Target;");
        required(env_, input);
        auto t = target(input, motions_[i]);
        terms_.push_back({key(mode), t.position, v.number("weight"), t.motion});
    }
    env_.DeleteLocalRef(type);
    if (cursor.hasNext())
        throw Refusal{Kind::invalidInput};
    return terms_;
}
void Reader::composition(jobject source,
                         CompositionData& data,
                         bool recipeKeys,
                         CompositionKeys* wireKeys) {
    if (!source)
        throw Refusal{Kind::invalidInput};
    const auto type =
        checked(env_, env_.FindClass("rgn/motion/steering/Steering$ExtendedComposition"));
    requireInstance(env_, source, type);
    env_.DeleteLocalRef(type);
    if ((!wireKeys || wireKeys->work != CompositionKeys::Work::admittedBytes) && !work_.consume(1))
        throw Refusal{Kind::workLimit};
    Record v(env_, source);
    Record axes(env_, v.object("axes", "Lrgn/motion/steering/Steering$Composition;"));
    // A null strategy inherits the recipe's key. An explicit strategy must
    // be nonempty and match the recipe in SteeringRecipe::bind.
    const auto axisKey = [&](Record& axis) {
        const auto mode = axis.object("strategy", "Ljava/lang/String;");
        if (!recipeKeys)
            required(env_, mode);
        return key(mode, wireKeys);
    };
    auto& out = data.value;
    out.target =
        target(axes.object("target", "Lrgn/motion/steering/Steering$Target;"), data.targetMotion);
    if (const auto value = axes.object("radial", "Ljava/lang/String;"))
        out.radial = key(value, wireKeys);
    if (const auto value = axes.object("tangential", "Ljava/lang/String;"))
        out.tangential = key(value, wireKeys);
    out.tangentNormal = optionalVector(env_, axes, "tangentNormal");
    if (const auto object = axes.object("facing", "Lrgn/motion/steering/Steering$Facing;")) {
        Record f(env_, object);
        rgn::SteeringFacingRequest request{};
        request.strategy = axisKey(f);
        if (const auto value =
                f.object("observed", "Lrgn/motion/steering/Steering$FacingObservation;")) {
            data.facing = facing(env_, value);
            request.observed = &*data.facing;
        }
        request.planeNormal = optionalVector(env_, f, "planeNormal");
        request.reversalAxis = optionalVector(env_, f, "reversalAxis");
        if (const auto value = f.object("target", "Lrgn/motion/steering/Steering$Target;"))
            request.target = target(value, data.facingMotion);
        if (const auto value =
                f.object("prediction", "Lrgn/motion/steering/Steering$Displacement;")) {
            Record d(env_, value);
            data.displacement = rgn::SteeringDisplacementPrediction{
                vector(env_, d, "displacement"),
                d.number("horizon"),
                readEpoch(env_, d.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"))};
            request.prediction = &*data.displacement;
        }
        out.facing = request;
    }
    if (const auto value = v.object("linear", "Ljava/lang/String;"))
        out.linear = key(value, wireKeys);
    if (const auto object = v.object("normal", "Lrgn/motion/steering/Steering$PlaneCorrection;")) {
        Record n(env_, object);
        out.normal = rgn::SteeringPlaneRequest{
            axisKey(n),
            {vector(env_, n, "origin"),
             vector(env_, n, "normal"),
             n.number("signedDistance"),
             readEpoch(env_, n.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"))}};
    }
    if (const auto object = v.object("drive", "Lrgn/motion/steering/Steering$Drive;")) {
        Record d(env_, object);
        out.drive = rgn::SteeringDriveRequest{
            axisKey(d),
            drive(env_, d.object("target", "Lrgn/motion/steering/Steering$DriveTarget;")),
            readEpoch(env_, d.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"))};
    }
    out.terminalSpeedLimit =
        number(env_, v.object("terminalSpeedLimit", "Ljava/util/OptionalDouble;"));
    if (const auto object =
            v.object("normalVelocity", "Lrgn/motion/steering/Steering$NormalVelocity;")) {
        Record n(env_, object);
        out.normalVelocity = rgn::SteeringNormalVelocityTarget{
            vector(env_, n, "normal"),
            n.number("signedSpeed"),
            readEpoch(env_, n.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"))};
    }
    if (const auto object = v.object("orbit", "Lrgn/motion/steering/Steering$Orbit;")) {
        Record o(env_, object);
        out.linearPlaneNormal = optionalVector(env_, o, "planeNormal");
        if (const auto value = o.object("radius", "Lrgn/motion/steering/Steering$RadiusProgram;")) {
            Record r(env_, value);
            out.radiusProgram = rgn::SteeringRadiusProgram{
                readEpoch(env_, r.object("begin", "Lrgn/motion/steering/Steering$Epoch;")),
                r.number("endTime"),
                r.number("initialRadius"),
                r.number("finalRadius")};
        }
        if (const auto value = o.object("ellipse", "Lrgn/motion/steering/Steering$Ellipse;")) {
            Record e(env_, value);
            out.ellipse = rgn::SteeringEllipse{
                vector(env_, e, "firstAxis"), e.number("firstRadius"), e.number("secondRadius")};
        }
        if (const auto value = o.object("frame", "Lrgn/motion/steering/Steering$Frame;")) {
            data.frame = readFrame(env_, value);
            out.orbitFrame = &*data.frame;
        }
    }
    if (const auto object = v.object("lead", "Lrgn/motion/steering/Steering$Lead;")) {
        out.lead = readLead(env_, object);
    }
    if (const auto object =
            v.object("facingTarget", "Lrgn/motion/steering/Steering$FacingTarget;")) {
        if (!out.facing)
            throw Refusal{Kind::invalidInput};
        const auto attitude =
            checked(env_, env_.FindClass("rgn/motion/steering/Steering$AttitudeTarget"));
        const bool matches = env_.IsInstanceOf(object, attitude);
        env_.DeleteLocalRef(attitude);
        pending(env_);
        Record f(env_, object);
        if (matches) {
            data.attitude = facing(
                env_, f.object("observation", "Lrgn/motion/steering/Steering$FacingObservation;"));
            out.facing->attitudeTarget = &*data.attitude;
        } else {
            const auto angular =
                checked(env_, env_.FindClass("rgn/motion/steering/Steering$AngularVelocityTarget"));
            requireInstance(env_, object, angular);
            env_.DeleteLocalRef(angular);
            data.angular = rgn::SteeringAngularVelocityTarget{
                vector(env_, f, "velocity"),
                readEpoch(env_, f.object("epoch", "Lrgn/motion/steering/Steering$Epoch;"))};
            out.facing->angularVelocityTarget = &*data.angular;
        }
    }
    Record settings(env_,
                    v.object("settings", "Lrgn/motion/steering/Steering$CompositionSettings;"));
    data.planeResponse =
        number(env_, settings.object("planeResponseTime", "Ljava/util/OptionalDouble;"));
    data.rendezvousResponse =
        number(env_, settings.object("rendezvousResponseTime", "Ljava/util/OptionalDouble;"));
}
std::size_t inputBytes(const rgn::SteeringInput& v, const rgn::SteeringSettings& s) noexcept {
    // Fixed catalogue of optional records: O(1) time/storage, no graph/key copy.
    // Counts visited native layouts; VM/allocator/host payloads remain excluded.
    return sizeof(v) + sizeof(s) + sizeof(rgn::MovementState) + (v.motion ? sizeof(*v.motion) : 0)
           + (v.epoch ? sizeof(*v.epoch) : 0) + (v.facing ? sizeof(*v.facing) : 0)
           + (v.displacementPrediction ? sizeof(*v.displacementPrediction) : 0)
           + (v.attitudeTarget ? sizeof(*v.attitudeTarget) : 0) + (v.plane ? sizeof(*v.plane) : 0)
           + (v.drive ? sizeof(*v.drive) : 0)
           + (v.angularVelocityTarget ? sizeof(*v.angularVelocityTarget) : 0)
           + (v.radiusProgram ? sizeof(*v.radiusProgram) : 0) + (v.ellipse ? sizeof(*v.ellipse) : 0)
           + (v.orbitFrame ? sizeof(*v.orbitFrame) : 0) + (v.lead ? sizeof(*v.lead) : 0);
}
jobject inputValue(JNIEnv& env, const rgn::SteeringInput& v) {
    jobject motion = nullptr, displacement = nullptr, plane = nullptr, angular = nullptr,
            radius = nullptr, ellipse = nullptr, frame = nullptr, lead = nullptr;
    if (v.motion) {
        const auto& m = *v.motion;
        motion = construct(
            env,
            "rgn/motion/steering/Steering$TargetMotion",
            "(Lrgn/geometry/Vec3;Lrgn/support/Revision;Lrgn/support/Revision;DDLrgn/motion/steering/Steering$TimeModel;)V",
            geometry::vector(env, m.velocity),
            movement::revision(env, m.frame),
            movement::revision(env, m.observation),
            m.sampledAt,
            m.validUntil,
            enumValue(env,
                      "rgn/motion/steering/Steering$TimeModel",
                      m.timeModel == rgn::SteeringTargetTimeModel::linear ? "LINEAR"
                                                                          : "INSTANTANEOUS",
                      "Lrgn/motion/steering/Steering$TimeModel;"));
    }
    if (v.displacementPrediction) {
        const auto& d = *v.displacementPrediction;
        displacement = construct(env,
                                 "rgn/motion/steering/Steering$Displacement",
                                 "(Lrgn/geometry/Vec3;DLrgn/motion/steering/Steering$Epoch;)V",
                                 geometry::vector(env, d.displacement),
                                 d.horizon,
                                 epochValue(env, d.epoch));
    }
    if (v.plane) {
        const auto& p = *v.plane;
        plane = construct(
            env,
            "rgn/motion/steering/SteeringAlgorithm$Plane",
            "(Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;DLrgn/motion/steering/Steering$Epoch;)V",
            geometry::vector(env, p.origin),
            geometry::vector(env, p.normal),
            p.signedDistance,
            epochValue(env, p.epoch));
    }
    if (v.angularVelocityTarget) {
        const auto& a = *v.angularVelocityTarget;
        angular = construct(env,
                            "rgn/motion/steering/Steering$AngularVelocityTarget",
                            "(Lrgn/geometry/Vec3;Lrgn/motion/steering/Steering$Epoch;)V",
                            geometry::vector(env, a.velocity),
                            epochValue(env, a.epoch));
    }
    if (v.radiusProgram) {
        const auto& r = *v.radiusProgram;
        radius = construct(env,
                           "rgn/motion/steering/Steering$RadiusProgram",
                           "(Lrgn/motion/steering/Steering$Epoch;DDD)V",
                           epochValue(env, r.begin),
                           r.endTime,
                           r.initialRadius,
                           r.finalRadius);
    }
    if (v.ellipse) {
        const auto& e = *v.ellipse;
        ellipse = construct(env,
                            "rgn/motion/steering/Steering$Ellipse",
                            "(Lrgn/geometry/Vec3;DD)V",
                            geometry::vector(env, e.firstAxis),
                            e.firstRadius,
                            e.secondRadius);
    }
    if (v.orbitFrame) {
        const auto& f = *v.orbitFrame;
        frame = construct(
            env,
            "rgn/motion/steering/Steering$Frame",
            "(Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;Lrgn/motion/steering/Steering$Epoch;Lrgn/support/Revision;)V",
            geometry::vector(env, f.origin),
            geometry::vector(env, f.forward),
            geometry::vector(env, f.upHint),
            geometry::vector(env, f.linearVelocity),
            geometry::vector(env, f.angularVelocity),
            epochValue(env, f.epoch),
            movement::revision(env, f.revision));
    }
    if (v.lead) {
        const auto& l = *v.lead;
        lead = construct(env,
                         "rgn/motion/steering/Steering$Lead",
                         "(Lrgn/geometry/Vec3;DD)V",
                         geometry::vector(env, l.acceleration),
                         l.anticipation,
                         l.modelUntil);
    }
    return construct(
        env,
        "rgn/motion/steering/SteeringAlgorithm$Input",
        "(Lrgn/movement/State;Lrgn/motion/steering/Steering$Target;Lrgn/motion/steering/Steering$Epoch;DLrgn/geometry/Vec3;Lrgn/geometry/Vec3;Lrgn/motion/steering/Steering$FacingObservation;Lrgn/motion/steering/Steering$Displacement;Lrgn/motion/steering/Steering$FacingObservation;Lrgn/motion/steering/SteeringAlgorithm$Plane;Lrgn/motion/steering/Steering$DriveTarget;Lrgn/motion/steering/Steering$AngularVelocityTarget;Lrgn/geometry/Vec3;Lrgn/motion/steering/Steering$RadiusProgram;Lrgn/motion/steering/Steering$Ellipse;Lrgn/motion/steering/Steering$Frame;Lrgn/motion/steering/Steering$Lead;)V",
        movement::state(env, v.observed),
        construct(env,
                  "rgn/motion/steering/Steering$Target",
                  "(Lrgn/geometry/Vec3;Lrgn/motion/steering/Steering$TargetMotion;)V",
                  geometry::vector(env, v.target),
                  motion),
        v.epoch ? epochValue(env, *v.epoch) : nullptr,
        v.interval,
        v.planeNormal ? geometry::vector(env, *v.planeNormal) : nullptr,
        v.reversalAxis ? geometry::vector(env, *v.reversalAxis) : nullptr,
        v.facing ? facing(env, *v.facing) : nullptr,
        displacement,
        v.attitudeTarget ? facing(env, *v.attitudeTarget) : nullptr,
        plane,
        v.drive ? drive(env, *v.drive) : nullptr,
        angular,
        v.linearPlaneNormal ? geometry::vector(env, *v.linearPlaneNormal) : nullptr,
        radius,
        ellipse,
        frame,
        lead);
}
rgn::SteeringRecipeBinding readBinding(JNIEnv& env,
                                       Record& output,
                                       const rgn::SteeringRecipe& recipe,
                                       const rgn::SteeringSettings& settings,
                                       rgn::WorkBudget& work,
                                       std::pmr::memory_resource& memory,
                                       std::size_t keys) {
    const auto kind = readDetail(
        env, output.object("detail", "Lrgn/internal/jni/motion/steering/NativeRegistry$Detail;"));
    if (kind != rgn::SteeringStatus::ready)
        return {kind, {}, 0};
    const auto value = optionalValue(env, output.object("composition", "Ljava/util/Optional;"));
    required(env, value);
    const auto type =
        checked(env, env.FindClass("rgn/motion/steering/Steering$ExtendedComposition"));
    requireInstance(env, value, type);
    env.DeleteLocalRef(type);
    Reader reader(env, work, memory, keys);
    CompositionData data;
    reader.composition(value, data);
    requireCompatible(data, settings);
    return recipe.bind(data.value, work);
}

}
