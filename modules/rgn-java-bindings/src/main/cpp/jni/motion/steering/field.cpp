// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "field_values.h"
#include "values.h"
#include "../../geometry/values.h"
#include "../../movement/values.h"
#include "../../navigation/values.h"
#include "../../support/text.h"
#include "../../../motion/steering/field_wire.h"
#include "rgn_internal_jni_motion_steering_BoundFieldSteering.h"
#include <rgn/motion/surface_steering.h>

namespace rgn_java::jni::steering {
namespace {
using Kind = rgn::SteeringStatus;

jobject outcome(
    JNIEnv& env, const char* code, Kind issue, jobject preference, std::uint64_t work, jlong wire) {
    return construct(
        env,
        "rgn/motion/steering/SteeringTargets$Outcome",
        "(Lrgn/support/Status;Lrgn/motion/steering/Steering$Issue;Ljava/util/Optional;JJJ)V",
        status(env, code),
        fixedIssueValue(env, issue),
        optional(env, preference),
        std::bit_cast<jlong>(work),
        wire,
        jlong{0});
}

jobject resolved(JNIEnv& env, Kind kind, jobject preference, std::uint64_t work, jlong wire) {
    const auto* code = kind == Kind::ready && !preference ? "NATIVE_FAILURE" : statusName(kind);
    const auto issue =
        kind == Kind::allocationFailure || kind == Kind::callbackFailure ? Kind::ready : kind;
    return outcome(env, code, issue, preference, work, wire);
}

jobject driveValue(JNIEnv& env, const rgn::SteeringDriveRequest& drive) {
    const auto* target = std::get_if<rgn::SteeringVelocityTarget>(&drive.target);
    if (!target || drive.strategy != rgn::steeringAlgorithms::moveVelocity)
        return nullptr;
    return construct(
        env,
        "rgn/motion/steering/Steering$Drive",
        "(Ljava/lang/String;Lrgn/motion/steering/Steering$Epoch;Lrgn/motion/steering/Steering$DriveTarget;)V",
        textValue(env, drive.strategy),
        epochValue(env, drive.epoch),
        construct(env,
                  "rgn/motion/steering/Steering$Velocity",
                  "(Lrgn/geometry/Vec3;)V",
                  geometry::vector(env, target->velocity)));
}

jobject
projectField(JNIEnv& env, const rgn::SteeringSurfaceResult& value, std::uint64_t work, jlong wire) {
    jobject preference{};
    if (value.status == Kind::ready && value.normal
        && value.normal->strategy == rgn::steeringAlgorithms::maintainPlane) {
        const auto& plane = value.normal->target;
        preference = construct(
            env,
            "rgn/motion/steering/Steering$PlaneCorrection",
            "(Ljava/lang/String;Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;DLrgn/motion/steering/Steering$Epoch;)V",
            textValue(env, value.normal->strategy),
            geometry::vector(env, plane.origin),
            geometry::vector(env, plane.normal),
            plane.signedDistance,
            epochValue(env, plane.epoch));
    }
    return resolved(env, value.status, preference, work, wire);
}

jobject
projectField(JNIEnv& env, const rgn::SteeringFieldResult& value, std::uint64_t work, jlong wire) {
    return fieldOutcome(env, value, work, wire);
}

struct WireRefusal {};
class Admission {
public:
    explicit Admission(jlong maximum) : maximum_(amount(maximum)) {}

    // Only a fixed number of records are visited. O(1) work and stack storage,
    // excluding JNI projection. Each refusal preserves the last full record.
    void visit(std::size_t width) {
        if (width > maximum_ - used_)
            throw WireRefusal{};
        used_ += width;
    }
    jlong used() const noexcept {
        return static_cast<jlong>(used_);
    }

private:
    std::size_t maximum_;
    std::size_t used_{};
};

void requireType(JNIEnv& env, jobject value, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    requireInstance(env, value, type);
    env.DeleteLocalRef(type);
}

struct VectorSample {
    FieldObservation observed;
    std::optional<rgn::Vec3> velocity;
    rgn::SteeringVectorSample view() const& noexcept {
        return {observed.view(), velocity};
    }
    rgn::SteeringVectorSample view() const&& = delete;
};

VectorSample vectorSample(JNIEnv& env, jobject value) {
    Record sample(env, value);
    auto observed = readFieldObservation(
        env, sample.object("observed", "Lrgn/motion/steering/modes/FieldSteering$Observed;"));
    const auto velocity = optionalValue(env, sample.object("velocity", "Ljava/util/Optional;"));
    if (velocity)
        requireType(env, velocity, "rgn/geometry/Vec3");
    return {observed, velocity ? std::optional{geometry::vector(env, velocity)} : std::nullopt};
}

struct SupportSample {
    FieldObservation observed;
    rgn::MovementSupport support;
    rgn::Vec3 normal;
    rgn::SteeringSurfaceSample view() const& noexcept {
        return {observed.view(), support, normal};
    }
    rgn::SteeringSurfaceSample view() const&& = delete;
};

SupportSample supportSample(JNIEnv& env, jobject value) {
    Record sample(env, value);
    return {
        readFieldObservation(
            env, sample.object("observed", "Lrgn/motion/steering/modes/FieldSteering$Observed;")),
        {std::bit_cast<std::uint64_t>(sample.wide("support"))},
        geometry::vector(env, sample.object("normal", "Lrgn/geometry/Vec3;"))};
}

struct PlaneSample {
    FieldObservation observed;
    std::optional<rgn::SteeringSurfacePlane> plane;
    rgn::SteeringSurfaceReference view() const& noexcept {
        return {observed.view(), plane};
    }
    rgn::SteeringSurfaceReference view() const&& = delete;
};

PlaneSample planeSample(JNIEnv& env, jobject value) {
    Record sample(env, value);
    auto observed = readFieldObservation(
        env, sample.object("observed", "Lrgn/motion/steering/modes/FieldSteering$Observed;"));
    const auto plane = optionalValue(env, sample.object("plane", "Ljava/util/Optional;"));
    if (!plane)
        return {observed, {}};
    requireType(env, plane, "rgn/motion/steering/modes/FieldSteering$Plane");
    Record input(env, plane);
    return {observed,
            rgn::SteeringSurfacePlane{
                geometry::vector(env, input.object("point", "Lrgn/geometry/Vec3;")),
                geometry::vector(env, input.object("normal", "Lrgn/geometry/Vec3;"))}};
}

template <class Resolve>
jobject
resolveField(JNIEnv& env, jobject current, jlong work, jlong maximumWire, Resolve&& operation) {
    return invokeValue<jobject>(env, [&] {
        navigation::reserveLocals(env);
        const auto layout = rgn_java::steering::fieldWireLayout();
        Admission admission(maximumWire);
        try {
            admission.visit(layout.observation);
            admission.visit(layout.report);
            const auto observed = readFieldObservation(env, current);
            rgn::WorkBudget credits(amount(work));
            const auto value = operation(layout, admission, observed.view(), credits);
            return projectField(env, value, credits.used(), admission.used());
        } catch (const WireRefusal&) {
            return outcome(env, "MEMORY_LIMIT", Kind::ready, nullptr, 0, admission.used());
        }
    });
}
} // namespace

FieldObservation readFieldObservation(JNIEnv& env, jobject value) {
    Record observation(env, value);
    auto body =
        movement::readObservation(env, observation.object("body", "Lrgn/movement/Observation;"));
    Record epoch(
        env, observation.object("epoch", "Lrgn/motion/steering/modes/SideSteering$GuideEpoch;"));
    return {body,
            {readEpoch(env, epoch.object("steering", "Lrgn/motion/steering/Steering$Epoch;")),
             movement::readRevision(env, epoch.object("guide", "Lrgn/support/Revision;"))}};
}

jobject
fieldOutcome(JNIEnv& env, const rgn::SteeringFieldResult& value, std::uint64_t work, jlong wire) {
    const auto drive =
        value.status == Kind::ready && value.drive ? driveValue(env, *value.drive) : nullptr;
    return resolved(env, value.status, drive, work, wire);
}
} // namespace rgn_java::jni::steering

using namespace rgn_java::jni;

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_BoundFieldSteering_vector(
    JNIEnv* env, jclass, jobject sample, jobject current, jlong work, jlong wire) {
    return steering::resolveField(
        *env,
        current,
        work,
        wire,
        [&](const auto& layout, auto& admission, const auto& observed, auto& credits) {
            admission.visit(layout.vector);
            const auto input = steering::vectorSample(*env, sample);
            return rgn::followVectorField(input.view(), observed, credits);
        });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_motion_steering_BoundFieldSteering_surfaceFlow(
    JNIEnv* env, jclass, jobject sample, jobject surface, jobject current, jlong work, jlong wire) {
    return steering::resolveField(
        *env,
        current,
        work,
        wire,
        [&](const auto& layout, auto& admission, const auto& observed, auto& credits) {
            admission.visit(layout.surface);
            const auto support = steering::supportSample(*env, surface);
            admission.visit(layout.vector);
            const auto input = steering::vectorSample(*env, sample);
            return rgn::followSurfaceFlow(input.view(), support.view(), observed, credits);
        });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_BoundFieldSteering_surface(JNIEnv* env,
                                                                 jclass,
                                                                 jobject sample,
                                                                 jobject current,
                                                                 jdouble distance,
                                                                 jlong work,
                                                                 jlong wire) {
    return steering::resolveField(
        *env,
        current,
        work,
        wire,
        [&](const auto& layout, auto& admission, const auto& observed, auto& credits) {
            admission.visit(layout.plane);
            const auto input = steering::planeSample(*env, sample);
            return rgn::followSurface(input.view(), observed, distance, credits);
        });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_BoundFieldSteering_terrain(JNIEnv* env,
                                                                 jclass,
                                                                 jobject sample,
                                                                 jobject current,
                                                                 jobject settings,
                                                                 jlong work,
                                                                 jlong wire) {
    return steering::resolveField(
        *env,
        current,
        work,
        wire,
        [&](const auto& layout, auto& admission, const auto& observed, auto& credits) {
            admission.visit(layout.terrain);
            Record config(*env, settings);
            const rgn::TerrainFollowingSettings terrain{
                geometry::vector(*env, config.object("elevationAxis", "Lrgn/geometry/Vec3;")),
                config.number("clearance"),
                config.number("minimumAlignment")};
            admission.visit(layout.plane);
            const auto input = steering::planeSample(*env, sample);
            return rgn::followTerrain(input.view(), observed, terrain, credits);
        });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_motion_steering_BoundFieldSteering_climb(JNIEnv* env,
                                                               jclass,
                                                               jobject sample,
                                                               jobject support,
                                                               jobject current,
                                                               jobject movementRevision,
                                                               jlong work,
                                                               jlong wire) {
    return steering::resolveField(
        *env,
        current,
        work,
        wire,
        [&](const auto& layout, auto& admission, const auto& observed, auto& credits) {
            admission.visit(layout.climb);
            Record config(*env, support);
            const auto surface = steering::supportSample(
                *env,
                config.object("surface",
                              "Lrgn/motion/steering/modes/FieldSteering$SurfaceSample;"));
            const auto allowed =
                optionalValue(*env, config.object("movement", "Ljava/util/Optional;"));
            std::optional<rgn::SourceRevision> revision;
            if (allowed) {
                steering::requireType(*env, allowed, "rgn/support/Revision");
                revision = movement::readRevision(*env, allowed);
            }
            admission.visit(layout.revision);
            const auto requested = movement::readRevision(*env, movementRevision);
            admission.visit(layout.vector);
            const auto input = steering::vectorSample(*env, sample);
            return rgn::climbDirection(
                input.view(), {surface.view(), revision}, observed, requested, credits);
        });
}
