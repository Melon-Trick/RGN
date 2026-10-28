#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/body_audit.h>

#include "assertions.h"

namespace {
using namespace rgn_editor;
using editor_tests::require;

struct Frame {
    float scale;
    bool turn;
    Vec3 origin;
    float height{1.5F};
    Vec3 point(Vec3 p) const {
        return origin + direction(p) * scale;
    }
    Vec3 direction(Vec3 p) const {
        return turn ? Vec3{-p.y, p.x, p.z} : p;
    }
};
ActorDefinition body(BodyKind kind, const Frame& frame) {
    ActorDefinition result;
    result.body = kind;
    result.profile.radius = .25F * frame.scale;
    result.profile.height = frame.height * frame.scale;
    return result;
}
std::array<rgn::Triangle, 2> plane(const Frame& frame, bool wall) {
    const auto at = [&](float a, float b) {
        return frame.point(wall ? Vec3{0, a, b} : Vec3{a, b, 0});
    };
    return {{{at(-8, -8), at(8, -8), at(8, 8)}, {at(-8, -8), at(8, 8), at(-8, 8)}}};
}
void wallContacts(const Frame& frame, const ActorDefinition& actor) {
    const auto mesh = plane(frame, true);
    BodyAudit audit(mesh);
    const auto left = frame.point({-2, 0, .5F}), right = frame.point({2, 0, .5F});
    require(!audit.terrain(actor, left, left) && !audit.terrain(actor, right, right),
            "thin wall has two clear endpoints");
    for (const bool reverse : {false, true}) {
        const auto hit = audit.terrain(actor, reverse ? right : left, reverse ? left : right);
        require(hit && hit->position.finite() && hit->normal.finite(),
                "continuous cast detects wall with finite contact metadata");
        require(std::abs(hit->fraction - .4375F) < .005F,
                "wall time of impact agrees with independent half-width calculation");
        const auto approach = frame.direction({reverse ? -1.F : 1.F, 0, 0});
        require(rgn::dot(hit->normal, approach) < -.9F, "wall normal opposes approach");
    }
    const auto inside = frame.point({0, 0, .5F});
    require(audit.terrain(actor, inside, inside).has_value(), "initial wall overlap is refused");
}
void floorContacts(const Frame& frame, const ActorDefinition& actor) {
    const auto mesh = plane(frame, false);
    BodyAudit audit(mesh);
    const auto start = frame.point({0, 0, 0});
    require(!audit.terrain(actor, start, frame.point({1, 0, 0})), "floor tangency is allowed");
    require(!audit.terrain(actor, start, frame.point({1, 0, 1})), "separating floor departure");
    require(!audit.terrain(actor, frame.point({0, 0, 1}), start), "exact floor landing");
    const auto hit = audit.terrain(actor, frame.point({0, 0, 1}), frame.point({0, 0, -.1F}));
    require(hit && hit->fraction > 0 && hit->fraction < 1,
            "penetrating landing is refused before its endpoint");
}
void relativeContacts(const Frame& frame, const ActorDefinition& first, BodyKind kind) {
    const auto second = body(kind, frame);
    const auto a = frame.point({-2, 0, .5F}), b = frame.point({2, 0, .5F});
    const auto drift = frame.direction({0, 3, 0}) * frame.scale;
    const auto hit = BodyAudit::actors(first, a, b, second, b, a);
    const auto swapped = BodyAudit::actors(second, b, a, first, a, b);
    const auto moving = BodyAudit::actors(first, a, b + drift, second, b, a + drift);
    require(hit && swapped && moving, "exchanging bodies collide regardless of order/drift");
    require(std::abs(hit->fraction - .4375F) < .005F
                && std::abs(swapped->fraction - hit->fraction) < .005F
                && std::abs(moving->fraction - hit->fraction) < .005F,
            "relative time of impact agrees with independent summed-width calculation");
    require((moving->position - hit->position - drift * moving->fraction).length()
                < .01F * frame.scale,
            "relative contact position is transported at time of impact");
    require(!BodyAudit::actors(first, a, a + drift, second, b, b + drift),
            "common translation cannot create a contact between separated bodies");
}
void invalidKinds() {
    const Frame frame{1, false, {}};
    const auto valid = body(BodyKind::capsule, frame);
    auto invalid = valid;
    // Scoped BodyKind has fixed int representation; -1 is deliberately outside
    // the admitted identities, testing API refusal rather than undefined storage.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
    invalid.body = static_cast<BodyKind>(-1);
    const auto mesh = plane(frame, false);
    BodyAudit audit(mesh);
    std::size_t refused{};
    for (int query = 0; query < 3; ++query) {
        try {
            if (query == 0)
                static_cast<void>(audit.terrain(invalid, {0, 0, 2}, {0, 0, 3}));
            else if (query == 1)
                static_cast<void>(
                    BodyAudit::actors(invalid, {0, 0, 2}, {0, 0, 3}, valid, {4, 0, 2}, {4, 0, 3}));
            else
                static_cast<void>(
                    BodyAudit::actors(valid, {0, 0, 2}, {0, 0, 3}, invalid, {4, 0, 2}, {4, 0, 3}));
        } catch (const std::runtime_error&) {
            ++refused;
        }
    }
    require(refused == 3, "unknown body kind must be refused at each collision query boundary");
    std::cout << "body_contact_invalid_kind=" << refused << '\n';
}
void compactBodyContacts() {
    std::size_t count{};
    for (float scale : {.5F, 1.F, 2.F})
        for (Vec3 origin : {Vec3{}, Vec3{32, -16, 4}}) {
            const Frame frame{scale, false, origin, .5F};
            auto lower = frame;
            lower.origin = frame.point({0, 0, -.05F});
            const auto floor = plane(lower, false);
            BodyAudit audit(floor);
            for (auto kind : {BodyKind::capsule, BodyKind::box}) {
                auto actor = body(kind, frame);
                actor.profile.radius = .4F * scale;
                const auto feet = frame.point({});
                const auto hit = audit.terrain(actor, frame.point({0, 0, 2}), feet);
                const auto bounds =
                    actorBounds(kind, feet, actor.profile.radius, actor.profile.height);
                if (kind == BodyKind::capsule) {
                    // Sphere centre=h/2=.25, radius=.4: bottom=-.15. A plane
                    // at -.05 is touched at feet=.1 on this two-unit descent.
                    require(
                        hit && std::abs(hit->fraction - .95F) < .005F
                            && bounds.contains(lower.origin),
                        "compact capsule cast and published bounds agree below the feet anchor");
                    require(
                        !audit.terrain(actor, frame.point({0, 0, .1F}), frame.point({0, 0, .1F})),
                        "the same compact sphere permits exact floor tangency");
                } else {
                    require(!hit && bounds.min.z > lower.origin.z,
                            "a short box retains its chosen height and clear foot anchor");
                }
                ++count;
            }
        }
    std::cout << "compact_body_contact_cases=" << count << '\n';
}
template <class Query>
void refusesInvalidPose(Query&& query, std::size_t& count) {
    bool refused{};
    try {
        const auto result = query();
        std::cerr << "unrefused_body_query_contact=" << bool(result) << '\n';
    } catch (const std::runtime_error&) {
        refused = true;
    }
    require(refused, "invalid body query data must be refused, never reported collision-free");
    ++count;
}
void invalidPoses() {
    const Frame frame{1, false, {}};
    const auto floor = plane(frame, false);
    BodyAudit audit(floor);
    const Vec3 a{-2, 0, 2}, b{2, 0, 2};
    const auto nan = std::numeric_limits<float>::quiet_NaN();
    const auto inf = std::numeric_limits<float>::infinity();
    std::size_t count{};
    for (auto kind : {BodyKind::capsule, BodyKind::box}) {
        const auto actor = body(kind, frame);
        for (float value : {nan, inf, -inf})
            for (auto invalid : {Vec3{value, 0, 2}, Vec3{0, value, 2}, Vec3{0, 0, value}}) {
                refusesInvalidPose([&] { return audit.terrain(actor, invalid, b); }, count);
                refusesInvalidPose([&] { return audit.terrain(actor, a, invalid); }, count);
                refusesInvalidPose(
                    [&] { return BodyAudit::actors(actor, invalid, b, actor, a, b); }, count);
                refusesInvalidPose(
                    [&] { return BodyAudit::actors(actor, a, invalid, actor, a, b); }, count);
                refusesInvalidPose(
                    [&] { return BodyAudit::actors(actor, a, b, actor, invalid, b); }, count);
                refusesInvalidPose(
                    [&] { return BodyAudit::actors(actor, a, b, actor, a, invalid); }, count);
            }
    }
    std::cout << "body_query_invalid_anchors=" << count << '\n';
}
void unrepresentableQueries() {
    const Frame frame{1, false, {}};
    const auto floor = plane(frame, false);
    BodyAudit audit(floor);
    const Vec3 a{-2, 0, 2}, b{2, 0, 2};
    const float largest = std::numeric_limits<float>::max();
    std::size_t centers{}, sweeps{};
    for (auto kind : {BodyKind::capsule, BodyKind::box}) {
        auto tall = body(kind, frame);
        tall.profile.height = largest;
        const Vec3 invalidCenter{0, 0, largest};
        refusesInvalidPose([&] { return audit.terrain(tall, invalidCenter, b); }, centers);
        refusesInvalidPose([&] { return audit.terrain(tall, a, invalidCenter); }, centers);
        refusesInvalidPose([&] { return BodyAudit::actors(tall, invalidCenter, b, tall, a, b); },
                           centers);
        refusesInvalidPose([&] { return BodyAudit::actors(tall, a, invalidCenter, tall, a, b); },
                           centers);
        refusesInvalidPose([&] { return BodyAudit::actors(tall, a, b, tall, invalidCenter, b); },
                           centers);
        refusesInvalidPose([&] { return BodyAudit::actors(tall, a, b, tall, a, invalidCenter); },
                           centers);
        const auto actor = body(kind, frame);
        for (auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
            for (float sign : {-1.F, 1.F}) {
                const auto high = axis * (largest * sign);
                const auto normOverflow = axis * (1.e20F * sign);
                refusesInvalidPose([&] { return audit.terrain(actor, high * -1, high); }, sweeps);
                refusesInvalidPose([&] { return audit.terrain(actor, {}, normOverflow); }, sweeps);
                refusesInvalidPose(
                    [&] { return BodyAudit::actors(actor, high * -1, high, actor, a, b); }, sweeps);
                refusesInvalidPose(
                    [&] { return BodyAudit::actors(actor, a, b, actor, high * -1, high); }, sweeps);
                refusesInvalidPose(
                    [&] {
                        return BodyAudit::actors(actor, high * -.75F, {}, actor, {}, high * -.75F);
                    },
                    sweeps);
                refusesInvalidPose(
                    [&] { return BodyAudit::actors(actor, {}, normOverflow, actor, a, a); },
                    sweeps);
                refusesInvalidPose(
                    [&] { return BodyAudit::actors(actor, a, a, actor, {}, normOverflow); },
                    sweeps);
            }
    }
    std::cout << "body_query_center_overflows=" << centers << " unrepresentable_sweeps=" << sweeps
              << '\n';
}
void validCases() {
    std::size_t geometry{}, pairs{};
    for (const float scale : {.5F, 1.F, 2.F})
        for (const bool turn : {false, true})
            for (const Vec3 origin : {Vec3{}, Vec3{32, -16, 4}}) {
                for (const float height : {.5F, 1.5F}) {
                    const Frame frame{scale, turn, origin, height};
                    for (const auto kind : {BodyKind::capsule, BodyKind::box}) {
                        const auto actor = body(kind, frame);
                        wallContacts(frame, actor);
                        floorContacts(frame, actor);
                        ++geometry;
                        for (const auto other : {BodyKind::capsule, BodyKind::box}) {
                            relativeContacts(frame, actor, other);
                            ++pairs;
                        }
                    }
                }
            }
    std::cout << "body_contact_geometry=" << geometry << " relative_pairs=" << pairs << '\n';
}
} // namespace
int main() {
    try {
        validCases();
        invalidKinds();
        compactBodyContacts();
        invalidPoses();
        unrepresentableQueries();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
