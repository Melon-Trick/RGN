#include <rgn/navigation/foundation/navigation_shape.h>

#include <cmath>
#include <memory>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>

// Jolt requires its prelude before narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Core/Factory.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/CollisionDispatch.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/RegisterTypes.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/body_audit.h>

namespace rgn_editor {
namespace {
// The editor does not instantiate the lab's PhysicsWorld. Its runtime outlives
// every query mesh (including simultaneous runners), without per-run teardown.
struct Runtime {
    Runtime() {
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance = new JPH::Factory;
        JPH::RegisterTypes();
    }
    ~Runtime() {
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
    }
    Runtime(const Runtime&) = delete;
    Runtime& operator=(const Runtime&) = delete;
    Runtime(Runtime&&) = delete;
    Runtime& operator=(Runtime&&) = delete;
};
void initialize() {
    static const Runtime runtime;
}
JPH::Vec3 vector(Vec3 value) {
    return {value.x, value.y, value.z};
}
Vec3 vector(JPH::Vec3Arg value) {
    return {value.GetX(), value.GetY(), value.GetZ()};
}
JPH::RefConst<JPH::Shape> shape(const ActorDefinition& actor) {
    // Keep identity and dimensions under the same contract as avoidance/body
    // bounds. In particular, an unknown kind must not silently become a capsule
    // with a different orientation from its transform.
    const auto geometry =
        actorCollisionShape(actor.body, actor.profile.radius, actor.profile.height);
    if (geometry.type == rgn::NavigationShapeType::orientedBox)
        return new JPH::BoxShape(vector(geometry.halfExtents), 0);
    // Match the native ORCA capsule; a short capsule conservatively becomes a sphere.
    if (geometry.halfHeight == 0)
        return new JPH::SphereShape(geometry.radius);
    return new JPH::CapsuleShape(geometry.halfHeight, geometry.radius);
}
Vec3 checkedCenter(const ActorDefinition& actor, Vec3 feet) {
    const auto center = feet + Vec3{0, 0, actor.profile.height * .5F};
    if (!feet.finite() || !center.finite())
        throw std::runtime_error("Pose corporelle non finie");
    return center;
}
Vec3 checkedDisplacement(Vec3 from, Vec3 to) {
    const auto displacement = to - from;
    if (!displacement.finite())
        throw std::runtime_error("Deplacement corporel non representable");
    return displacement;
}
JPH::Mat44 transform(BodyKind kind, Vec3 center) {
    const auto rotation =
        kind == BodyKind::capsule
            ? JPH::Quat::sRotation(JPH::Vec3::sAxisX(), std::numbers::pi_v<float> * .5F)
            : JPH::Quat::sIdentity();
    return JPH::Mat44::sRotationTranslation(rotation, vector(center));
}
std::optional<BodyContact> collide(const JPH::Shape& moving,
                                   JPH::Mat44Arg from,
                                   Vec3 displacement,
                                   const JPH::Shape& obstacle,
                                   JPH::Mat44Arg obstacleTransform) {
    // Constant-size arithmetic checks: O(1) work/stack, no retained state.
    // Successful checks allocate nothing. Exception construction, shape
    // allocation, Jolt queries/collectors and reclamation have separate costs.
    // Finite anchors can still overflow a relative displacement or
    // its binary32 norm; those cannot enter Jolt as a collision-free query.
    // Reuse this norm for the existing zero/remainder decisions; no measured
    // throughput or asymptotic improvement is claimed.
    const float travel = displacement.length();
    if (!displacement.finite() || !std::isfinite(displacement.lengthSquared()) || !std::isfinite(travel))
        throw std::runtime_error("Balayage corporel non representable");
    JPH::CollideShapeSettings overlapSettings;
    overlapSettings.mBackFaceMode = JPH::EBackFaceMode::CollideWithBackFaces;
    JPH::ClosestHitCollisionCollector<JPH::CollideShapeCollector> overlap;
    JPH::CollisionDispatch::sCollideShapeVsShape(&moving,
                                                 &obstacle,
                                                 JPH::Vec3::sReplicate(1),
                                                 JPH::Vec3::sReplicate(1),
                                                 from,
                                                 obstacleTransform,
                                                 {},
                                                 {},
                                                 overlapSettings,
                                                 overlap);
    if (overlap.HadHit() && overlap.mHit.mPenetrationDepth > BodyAudit::penetrationTolerance)
        return BodyContact{vector(overlap.mHit.mContactPointOn2),
                           overlap.mHit.mPenetrationDepth,
                           0,
                           vector(-overlap.mHit.mPenetrationAxis.NormalizedOr(JPH::Vec3::sZero()))};
    if (travel == 0)
        return std::nullopt;
    JPH::ShapeCastSettings settings;
    settings.SetBackFaceMode(JPH::EBackFaceMode::CollideWithBackFaces);
    settings.mReturnDeepestPoint = true;
    // GJK's default 0.1 mm convergence error can turn a tangent capsule cast into
    // an inward normal. Resolve it below the unchanged 1 mm penetration tolerance.
    settings.mCollisionTolerance = BodyAudit::penetrationTolerance * .001F;
    JPH::AllHitCollisionCollector<JPH::CastShapeCollector> sweep;
    JPH::CollisionDispatch::sCastShapeVsShapeWorldSpace(
        JPH::ShapeCast(&moving, JPH::Vec3::sReplicate(1), from, vector(displacement)),
        settings,
        &obstacle,
        JPH::Vec3::sReplicate(1),
        {},
        obstacleTransform,
        {},
        {},
        sweep);
    sweep.Sort();
    for (const auto& hit : sweep.mHits) {
        // Tangential/resting contact is allowed; moving into a surface is not.
        const auto axis = hit.mPenetrationAxis.NormalizedOr(JPH::Vec3::sZero());
        if (hit.mPenetrationDepth > BodyAudit::penetrationTolerance
            || vector(displacement).Dot(axis) > BodyAudit::penetrationTolerance) {
            if (hit.mPenetrationDepth <= BodyAudit::penetrationTolerance
                && travel * (1.F - hit.mFraction) <= BodyAudit::penetrationTolerance)
                continue;
            // Departing a resting horizontal floor may return a zero-time
            // backface cast. Reject side contacts, but allow separation above it.
            const auto bottom =
                from.Multiply3x3(moving.GetLocalBounds().mMin) + from.GetTranslation();
            const auto localPoint =
                obstacleTransform.InversedRotationTranslation() * hit.mContactPointOn2;
            const auto faceNormal = obstacleTransform.Multiply3x3(
                obstacle.GetSurfaceNormal(hit.mSubShapeID2, localPoint));
            if (hit.mFraction == 0 && hit.mPenetrationDepth <= BodyAudit::penetrationTolerance
                && displacement.z >= 0 && std::abs(axis.GetZ()) > .999F && faceNormal.GetX() == 0
                && faceNormal.GetY() == 0
                && hit.mContactPointOn2.GetZ() <= bottom.GetZ() + BodyAudit::penetrationTolerance)
                continue;
            return BodyContact{
                vector(hit.mContactPointOn2), hit.mPenetrationDepth, hit.mFraction, vector(-axis)};
        }
    }
    return std::nullopt;
}
} // namespace
struct BodyAudit::Implementation {
    JPH::RefConst<JPH::Shape> mesh;
};
BodyAudit::BodyAudit(std::span<const Triangle> geometry)
    : implementation_(std::make_unique<Implementation>()) {
    initialize();
    JPH::TriangleList triangles;
    triangles.reserve(geometry.size());
    for (const auto& triangle : geometry) {
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite())
            throw std::runtime_error("Geometrie corporelle non finie");
        triangles.emplace_back(vector(triangle.a), vector(triangle.b), vector(triangle.c));
    }
    const auto result = JPH::MeshShapeSettings(triangles).Create();
    if (result.HasError())
        throw std::runtime_error("Construction du maillage de collision refusee");
    implementation_->mesh = result.Get();
}
BodyAudit::~BodyAudit() = default;
std::optional<BodyContact>
BodyAudit::terrain(const ActorDefinition& actor, Vec3 from, Vec3 to) const {
    const auto center = checkedCenter(actor, from);
    static_cast<void>(checkedCenter(actor, to));
    const auto displacement = checkedDisplacement(from, to);
    const auto body = shape(actor);
    return collide(*body,
                   transform(actor.body, center),
                   displacement,
                   *implementation_->mesh,
                   JPH::Mat44::sIdentity());
}
std::optional<BodyContact> BodyAudit::actors(const ActorDefinition& first,
                                             Vec3 firstFrom,
                                             Vec3 firstTo,
                                             const ActorDefinition& second,
                                             Vec3 secondFrom,
                                             Vec3 secondTo) {
    const auto firstCenter = checkedCenter(first, firstFrom);
    const auto secondCenter = checkedCenter(second, secondFrom);
    static_cast<void>(checkedCenter(first, firstTo));
    static_cast<void>(checkedCenter(second, secondTo));
    const auto firstDisplacement = checkedDisplacement(firstFrom, firstTo);
    const auto secondDisplacement = checkedDisplacement(secondFrom, secondTo);
    initialize();
    const auto body = shape(first), other = shape(second);
    auto hit = collide(*body,
                       transform(first.body, firstCenter),
                       firstDisplacement - secondDisplacement,
                       *other,
                       transform(second.body, secondCenter));
    if (hit) {
        hit->position += secondDisplacement * hit->fraction;
        if (!hit->position.finite())
            throw std::runtime_error("Contact corporel non representable");
    }
    return hit;
}
} // namespace rgn_editor
