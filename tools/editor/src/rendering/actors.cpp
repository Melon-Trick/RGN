#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

#include <bts_editor/actors/behavior/behavior.h>
#include <bts_editor/actors/body.h>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/rendering/scene_renderer.h"
#include "bts_editor/view/view_options.h"
#include "draw_context.h"
namespace bts_editor::rendering {
void DrawContext::bodies() {
    if (view.show(Layer::actors)) {
        sink.pipeline(Pipeline::opaque);
        sink.begin(Primitive::triangles);
        for (std::size_t i = 0; i < d.actors.size(); ++i) {
            const auto& actor = d.actors[i];
            if (!actor.enabled)
                continue;
            for (const auto& triangle : actorBodyGeometry(actor.body,
                                                          scene.actor(i).position,
                                                          actor.profile.radius,
                                                          actor.profile.height))
                if (budget(3)) {
                    actorColor(i,
                               .55F
                                   + .45F
                                         * std::abs(beyond_the_stars::dot(triangle.normal(),
                                                                          Vec3{.3F, -.4F, .866F})));
                    vertex(triangle.a);
                    vertex(triangle.b);
                    vertex(triangle.c);
                }
        }
        sink.end();
    }
}
void DrawContext::programs() {
    for (std::size_t i = 0; i < d.actors.size(); ++i) {
        const auto& actor = d.actors[i];
        if (!actor.enabled || (view.selectedActorOnly && static_cast<int>(i) != view.selectedActor))
            continue;
        actorColor(i);
        if (view.show(Layer::actors) && editor.selectedAgent
            && static_cast<int>(i) == view.selectedActor && budget(64))
            ring(scene.actor(i).position + lift, actor.profile.radius * 1.3F);
        dynamics(i);
        program(i);
    }
}

void DrawContext::routes() {
    if (!scene.current())
        return;
    for (std::size_t i = 0; i < scene.simulatedActors(); ++i) {
        if (view.selectedActorOnly && static_cast<int>(i) != view.selectedActor)
            continue;
        const auto actor = scene.actor(i);
        if (!d.actors[i].enabled)
            continue;
        actorColor(i);
        routePath(actor);
        routeLinks(actor);
        routeCurve(actor, i);
        routeTrail(actor);
        routeVelocity(actor);
        routeAvoidance(actor);
        routeCorridorEdges(actor);
    }
}

void DrawContext::routePath(const ActorView& a) {
    const auto& route = *a.route;
    const auto guides = a.guides;
    const auto* preview = a.preview;
    const bool discretePreview = view.show(Layer::curve) && preview && preview->spans.empty();
    if (view.show(Layer::path) || discretePreview) {
        color(Layer::path);
        for (std::size_t j = 1; j < route.path.points.size(); ++j)
            if (!std::any_of(
                    guides.begin(),
                    guides.end(),
                    [&](const auto& guide) {
                        return !guide.empty()
                               && (guide.front() - route.path.points[j - 1].position).length()
                                      < 1.e-5F
                               && (guide.back() - route.path.points[j].position).length() < 1.e-5F;
                    })
                && budget(2))
                line(route.path.points[j - 1].position + lift * 2,
                     route.path.points[j].position + lift * 2);
    }
}

void DrawContext::routeLinks(const ActorView& a) {
    const auto guides = a.guides;
    if (view.show(Layer::links) || view.show(Layer::path) || view.show(Layer::curve)) {
        color(Layer::links);
        for (const auto& guide : guides)
            for (std::size_t j = 1; j < guide.size(); ++j)
                if (budget(2))
                    line(guide[j - 1] + lift * 2, guide[j] + lift * 2);
    }
}

void DrawContext::routeCurve(const ActorView& a, std::size_t i) {
    const auto* preview = a.preview;
    if (view.show(Layer::curve)) {
        actorColor(i);
        if (preview)
            for (const auto& span : preview->spans)
                for (std::size_t j = 1; j < span.size(); ++j)
                    if (budget(2))
                        line(span[j - 1], span[j]);
    }
}

void DrawContext::routeTrail(const ActorView& a) {
    if (view.show(Layer::trails)) {
        color(Layer::trails);
        for (std::size_t j = 1; j < a.trail.size(); ++j)
            if (budget(2))
                line(a.trail[j - 1] + lift * 3, a.trail[j] + lift * 3);
    }
}

void DrawContext::routeVelocity(const ActorView& a) {
    if (view.show(Layer::velocity) && budget(2)) {
        color(Layer::velocity);
        line(a.position + lift, a.position + lift + a.velocity);
    }
}

void DrawContext::routeAvoidance(const ActorView& a) {
    if (view.show(Layer::avoidance) && budget(64)) {
        color(Layer::avoidance);
        ring(a.position + lift, beyond_the_stars::AvoidanceAgentSettings{}.neighbourDistance);
    }
}

void DrawContext::routeCorridorEdges(const ActorView& a) {
    const auto& route = *a.route;
    if (view.show(Layer::corridorDetails)) {
        color(Layer::corridor);
        for (const auto& span : route.path.topology) {
            if (!span.geometry.snapshot)
                continue;
            const auto& vertices = span.geometry.snapshot->vertices;
            const auto offset = span.geometry.snapshot->geometry
                                        == beyond_the_stars::NavigationCorridorGeometry::volume
                                    ? Vec3{}
                                    : lift;
            for (const auto& triangle : span.geometry.triangles())
                if (budget(6))
                    for (std::size_t j = 0; j < 3; ++j)
                        line(vertices[triangle[j]] + offset,
                             vertices[triangle[(j + 1) % 3]] + offset);
        }
    }
}

void DrawContext::program(std::size_t i) {
    const auto& actor = d.actors[i];
    if (!view.show(Layer::program))
        return;
    {
        sink.end();
        sink.pipeline(Pipeline::overlay);
        sink.begin(Primitive::lines);
        color(Layer::program);
        auto previous = actor.start;
        auto goals = behaviorTargets(actor.behavior, actor.start, actor.goal);
        if (d.formation) {
            goals.clear();
            if (scene.current() && i < scene.simulatedActors()) {
                const auto& route = (*scene.actor(i).route).path;
                if (!route.points.empty()) {
                    previous = route.points.front().position;
                    goals.push_back(route.points.back().position);
                }
            }
        }
        for (const auto target : goals) {
            if (budget(76)) {
                for (int segment = 0; segment < 12; segment += 2) {
                    line(previous + (target - previous) * (static_cast<float>(segment) / 12) + lift,
                         previous + (target - previous) * (static_cast<float>(segment + 1) / 12)
                             + lift);
                }
                ring(target + lift, .15F);
            }
            previous = target;
        }
        sink.end();
        sink.pipeline(view.xray ? Pipeline::overlay : Pipeline::opaque);
        sink.begin(Primitive::lines);
    }
}

void DrawContext::dynamics(std::size_t i) {
    const auto& actor = d.actors[i];
    if (view.show(Layer::dynamics) && budget(4)) {
        if (const auto* frame = scene.actor(i).dynamics) {
            const auto& pose = frame->motion.state.transform;
            const auto origin = pose.translation + Vec3{0, 0, actor.profile.height * .5F};
            const auto length = std::max(actor.profile.height, actor.profile.radius * 2);
            sink.color(.2F, .8F, 1.F);
            line(origin, origin + pose.forward * length);
            sink.color(1.F, .65F, .2F);
            line(origin, origin + pose.up * length);
        }
    }
}
} // namespace bts_editor::rendering
