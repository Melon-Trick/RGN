// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "motion/avoidance/detail/orca_population.h"
#include <rgn/motion/neighborhood.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn::avoidance_detail;

// Development corpus settings only. The radius includes 0.125 of clearance
// above the test's unit separation, independent of the numerical allowance.
constexpr double radius = 1.125, horizon = 2, allowance = 1e-9;
constexpr std::uint64_t pairCredits = 6;

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

OrcaPair pairAt(Vec3 displacement, Vec3 self = {}, Vec3 other = {}) {
    return {displacement,
            self,
            other,
            radius,
            horizon,
            {0, 1, 0},
            1e-10,
            1e-5,
            allowance,
            OrcaResponsibility::reciprocal};
}

VelocityPlane ready(const OrcaPair& pair, WorkBudget& work) {
    const auto result = makeOrcaConstraint(pair, work);
    require(result.status == OrcaConstraintStatus::ready && result.plane.has_value(),
            "pair yields a complete plane");
    return *result.plane;
}

long double dotOracle(Vec3 a, Vec3 b) {
    return static_cast<long double>(a.x) * b.x + static_cast<long double>(a.y) * b.y
           + static_cast<long double>(a.z) * b.z;
}

void checkSupport(const OrcaPair& pair, const VelocityPlane& plane) {
    // Independent scalar support check on the returned coefficients.
    const auto outward = plane.normal * -1;
    const auto numerator = dotOracle(outward, pair.displacement)
                           + pair.combinedRadius * std::sqrt(dotOracle(outward, outward));
    require(numerator < 0, "plane separates the initial sphere");
    auto threshold = dotOracle(outward, pair.otherVelocity) + numerator / pair.horizon;
    if (pair.responsibility == OrcaResponsibility::reciprocal)
        threshold = (threshold + dotOracle(outward, pair.selfVelocity)) / 2;
    require(-static_cast<long double>(plane.offset) - pair.maximumViolation >= threshold,
            "plane bounds the support after accounting for solver allowance");
}

long double closestDistance(Vec3 displacement, Vec3 self, Vec3 other, double duration) {
    // Minimize squared position separation along two linear paths on [0,T].
    const std::array relative{static_cast<long double>(self.x) - other.x,
                              static_cast<long double>(self.y) - other.y,
                              static_cast<long double>(self.z) - other.z};
    const std::array<long double, 3> position{displacement.x, displacement.y, displacement.z};
    long double axial{}, squaredSpeed{};
    for (std::size_t i = 0; i < relative.size(); ++i) {
        axial += position[i] * relative[i];
        squaredSpeed += relative[i] * relative[i];
    }
    const auto time =
        squaredSpeed > 0 ? std::clamp(axial / squaredSpeed, 0.L, static_cast<long double>(duration))
                         : 0.L;
    return std::hypot(position[0] - time * relative[0],
                      position[1] - time * relative[1],
                      position[2] - time * relative[2]);
}

Vec3 project(std::span<const VelocityPlane> planes, Vec3 preference, WorkBudget& work) {
    constexpr double speed = 12;
    const auto cap = std::nextafter(speed - allowance, 0.);
    const auto result = projectVelocity({planes, preference, cap, allowance, planes.size()}, work);
    require(result.status == ProjectionStatus::candidate && result.velocity.has_value(),
            "feasible fixture yields a bounded candidate");
    require(dotOracle(*result.velocity, *result.velocity) <= speed * speed, "reserved speed cap");
    return *result.velocity;
}

void geometry() {
    WorkBudget work(10000);
    auto pair = pairAt({10, 0, 0}, {}, {1, 0, 0});
    pair.combinedRadius = 1;
    pair.responsibility = OrcaResponsibility::full;
    auto plane = ready(pair, work);
    checkSupport(pair, plane);
    require(std::abs((plane.offset + allowance) / plane.normal.x - 5.5) < 1e-12
                && plane.normal.y == 0 && plane.normal.z == 0,
            "front cap for full responsibility includes the peer's speed");
    auto preference = Vec3{8, 0, 0};
    require(closestDistance(pair.displacement, preference, pair.otherVelocity, horizon) < 1,
            "the unconstrained preference would collide");
    const auto admitted = project(std::span{&plane, 1}, preference, work);
    require(closestDistance(pair.displacement, admitted, pair.otherVelocity, horizon) >= 1,
            "front cap avoids a constant-speed peer");

    pair.responsibility = OrcaResponsibility::reciprocal;
    plane = ready(pair, work);
    checkSupport(pair, plane);
    require(std::abs((plane.offset + allowance) / plane.normal.x - 2.75) < 1e-12,
            "reciprocal front cap splits the change");

    pair = pairAt({10, 0, 0}, {8, .25, .5});
    plane = ready(pair, work);
    checkSupport(pair, plane);
    require(plane.normal.y < 0 && plane.normal.z < 0, "spatial cone preserves the side of travel");
    pair = pairAt({0, 10, 0}, {0, 8, 0});
    plane = ready(pair, work);
    checkSupport(pair, plane);
    require(plane.normal.z != 0, "collinear reference still gives a repeatable lateral tie");
}

void reciprocity() {
    WorkBudget work(100000);
    std::uint32_t seed = 0x8d3a5f2bu;
    auto sample = [&] {
        // Binary fractions, deterministic independently of standard-library RNG.
        seed = seed * 1664525u + 1013904223u;
        return (static_cast<double>(seed >> 24) - 128) / 64;
    };
    for (int index = 0; index < 512; ++index) {
        const Vec3 displacement{4 + std::abs(sample()), sample(), sample()};
        const Vec3 self{3 + sample(), sample(), sample()};
        const Vec3 other{sample() - 3, sample(), sample()};
        const auto forward = pairAt(displacement, self, other);
        const auto backward = pairAt(displacement * -1, other, self);
        const auto a = ready(forward, work), b = ready(backward, work);
        checkSupport(forward, a);
        checkSupport(backward, b);
        require(a.normal == b.normal * -1, "mirrored pairs use identical opposing normals");
        const auto aVelocity = project(std::span{&a, 1}, self, work);
        const auto bVelocity = project(std::span{&b, 1}, other, work);
        require(closestDistance(displacement, aVelocity, bVelocity, horizon) > 1,
                "both accepted velocities preserve clearance together");
    }
    std::puts("512 reciprocal pairs checked with an independent linear clearance oracle");
}

NeighborObservation actor(std::uint64_t id, Vec3 position, Vec3 velocity) {
    constexpr Vec3 half{.25, .25, .25};
    return {{{id}, {10, 1}, 1, 0, {position, velocity, {}, 0}, {}},
            *Aabb::fromCorners(position - half, position + half),
            NeighborKnowledge::linearVelocity,
            SourceRevision{13, 1}};
}

template <std::size_t size>
void checkPopulation(const std::array<NeighborObservation, size>& actors, bool planar) {
    WorkBudget work(100000);
    const NeighborDescription description{
        {11, 1}, {12, 1}, 0, 1, Aabb::fromCorners({-20, -20, -20}, {20, 20, 20})};
    const auto population = NeighborPopulationBuilder().observations(actors).build(
        description, {size, 2, 16384}, work, *std::pmr::new_delete_resource());
    require(population.status == NeighborStatus::ready && population.source,
            "one shared observation snapshot");
    const auto observed = population.source->observations();
    std::array<Vec3, size> output{};
    for (std::size_t i = 0; i < size; ++i) {
        const auto& self = observed[i].observation;
        std::array<std::size_t, size> neighbors{};
        const auto found = population.source->query(
            {description.revision, description.frame, 0, *description.coverage, self.body},
            neighbors,
            work);
        require(found.status == NeighborStatus::ready && found.count == size - 1,
                "complete bounded fixture query");
        std::array<VelocityPlane, size + 1> planes{};
        for (std::size_t j = 0; j < found.count; ++j) {
            const auto& other = observed[neighbors[j]].observation;
            planes[j] = ready(pairAt(other.state.position - self.state.position,
                                     self.state.velocity,
                                     other.state.velocity),
                              work);
        }
        auto count = found.count;
        if (planar) {
            planes[count++] = {{0, 1, 0}, 0};
            planes[count++] = {{0, -1, 0}, 0};
        }
        output[i] = project(std::span{planes}.first(count), self.state.velocity, work);
        require(!planar || std::abs(output[i].y) <= allowance, "planar speed remains planar");
    }
    for (std::size_t i = 0; i < size; ++i)
        for (std::size_t j = i + 1; j < size; ++j) {
            const auto displacement =
                observed[j].observation.state.position - observed[i].observation.state.position;
            require(closestDistance(displacement, output[i], output[j], horizon) > 1,
                    "simultaneous proposals preserve clearance through the horizon");
        }
}

void projection() {
    checkPopulation(std::array{actor(1, {-4, 0, 0}, {3, 0, 0}), actor(2, {4, 0, 0}, {-3, 0, 0})},
                    true);
    checkPopulation(std::array{actor(1, {-4, 0, 0}, {3, 0, 0}),
                               actor(2, {4, 0, 0}, {-3, 0, 0}),
                               actor(3, {0, 0, -4}, {0, 0, 3}),
                               actor(4, {0, 0, 4}, {0, 0, -3})},
                    true);
    std::array<NeighborObservation, 8> cube{actor(1, {-4, -4, -4}, {2, 2, 2}),
                                            actor(2, {-4, -4, 4}, {2, 2, -2}),
                                            actor(3, {-4, 4, -4}, {2, -2, 2}),
                                            actor(4, {-4, 4, 4}, {2, -2, -2}),
                                            actor(5, {4, -4, -4}, {-2, 2, 2}),
                                            actor(6, {4, -4, 4}, {-2, 2, -2}),
                                            actor(7, {4, 4, -4}, {-2, -2, 2}),
                                            actor(8, {4, 4, 4}, {-2, -2, -2})};
    checkPopulation(cube, false);
    std::puts("three shared snapshots with 2, 4 and 8 simultaneous proposals");
}

void validity() {
    using Status = OrcaConstraintStatus;
    WorkBudget work(100);
    const auto expect = [&](const OrcaPair& pair, Status status) {
        const auto result = makeOrcaConstraint(pair, work);
        require(result.status == status && !result.plane, "typed refusal without partial plane");
    };
    expect(pairAt({}), Status::notSeparated);
    expect(pairAt({radius, 0, 0}), Status::notSeparated);
    expect(pairAt({1, .125, 0}), Status::notSeparated);
    auto pair = pairAt({10, 0, 0});
    pair.horizon = 0;
    expect(pair, Status::invalidInput);
    pair = pairAt({10, 0, 0});
    pair.combinedRadius = 0;
    expect(pair, Status::invalidInput);
    pair = pairAt({10, 0, 0});
    pair.sideAxis = {};
    expect(pair, Status::invalidInput);
    pair = pairAt({10, 0, 0});
    pair.maximumViolation = -1;
    expect(pair, Status::invalidInput);
    pair = pairAt({10, 0, 0});
    pair.responsibility = static_cast<OrcaResponsibility>(9);
    expect(pair, Status::invalidInput);
    pair = pairAt({10, 0, 0});
    pair.otherSpeedUncertainty = 1;
    expect(pair, Status::invalidInput);
    constexpr auto infinity = std::numeric_limits<double>::infinity();
    constexpr auto largest = std::numeric_limits<double>::max();
    expect(pairAt({infinity, 0, 0}), Status::invalidInput);
    expect(pairAt({largest, largest, 0}), Status::numericRange);
    expect(pairAt({10, 0, 0}, {largest, 0, 0}, {-largest, 0, 0}), Status::numericRange);
    pair = pairAt({2, 0, 0}, {2, 0, 0});
    pair.normalInset = 0;
    const auto boundary = makeOrcaConstraint(pair, work);
    if (boundary.plane)
        checkSupport(pair, *boundary.plane);
    else
        require(boundary.status == Status::numericRange, "uncertifiable tangency refused");
}

void resources() {
    const auto pair = pairAt({8, 0, 0});
    for (std::uint64_t grant = 0; grant < pairCredits; ++grant) {
        WorkBudget work(grant);
        const auto result = makeOrcaConstraint(pair, work);
        require(result.status == OrcaConstraintStatus::workLimit && !result.plane
                    && work.used() == grant && result.work == grant,
                "construction consumes only granted credits");
    }
    for (const std::uint64_t count : {8, 64, 1024}) {
        WorkBudget work(count * pairCredits);
        for (std::uint64_t i = 0; i < count; ++i) {
            const auto result = makeOrcaConstraint(pair, work);
            require(result.status == OrcaConstraintStatus::ready && result.plane
                        && result.work == pairCredits,
                    "a complete plane at exact per-pair work");
        }
        const auto exhausted = makeOrcaConstraint(pair, work);
        require(exhausted.status == OrcaConstraintStatus::workLimit && !exhausted.plane
                    && exhausted.work == 0 && work.used() == count * pairCredits,
                "shared budget is cumulative");
        std::printf("ORCA pairs=%llu credits=%llu\n",
                    static_cast<unsigned long long>(count),
                    static_cast<unsigned long long>(work.used()));
    }
}

constexpr SourceRevision populationId{21, 1}, populationFrame{22, 1}, policy{13, 1};

AvoidancePopulationSettings populationSettings() {
    return {2, 2, 1.5, .125, {0, 1, 0}, 1e-10, 1e-5, allowance};
}

Aabb box(Vec3 minimum, Vec3 maximum) {
    return *Aabb::fromCorners(minimum, maximum);
}

std::shared_ptr<const NeighborSource> sourceFor(std::span<const NeighborObservation> observations,
                                                std::optional<Aabb> coverage) {
    WorkBudget work(1000000);
    const auto result = NeighborPopulationBuilder()
                            .observations(observations)
                            .build({populationId, populationFrame, 0, 1, coverage},
                                   {observations.size(), 4, 1 << 20},
                                   work,
                                   *std::pmr::new_delete_resource());
    require(result.status == NeighborStatus::ready && result.source, "native population built");
    return result.source;
}

AvoidancePopulation prepared(std::shared_ptr<const NeighborSource> source,
                             AvoidancePopulationSettings settings) {
    WorkBudget work(100000);
    const auto result = AvoidancePopulation::prepare(std::move(source), settings, work);
    require(result.status == NeighborStatus::ready && result.population, "valid ORCA population");
    return *result.population;
}

OrcaProposalRequest request(std::size_t index, Vec3 preferred = {2, 0, 0}, double speed = 2) {
    return {populationId, populationFrame, 0, index, preferred, speed, policy};
}

OrcaProposal propose(const AvoidancePopulation& population,
                     const OrcaProposalRequest& request,
                     std::span<std::size_t> indices,
                     std::span<VelocityPlane> planes,
                     WorkBudget& work) {
    const auto constraints = constrainOrca(population, request, indices, planes, work);
    return projectOrca(constraints, planes, request.preferred, work);
}

Vec3 proposed(const OrcaProposal& result) {
    require(result.status == OrcaPopulationStatus::ready && result.velocity.has_value(),
            "ready population proposal");
    return *result.velocity;
}

long double referenceRadius(const NeighborObservation& body) {
    const auto p = body.observation.state.position;
    const auto low = body.envelope.minimum(), high = body.envelope.maximum();
    const auto extent = [](double p, double a, double b) {
        return std::max(std::abs(static_cast<long double>(p) - a),
                        std::abs(static_cast<long double>(p) - b));
    };
    return std::hypot(
        extent(p.x, low.x, high.x), extent(p.y, low.y, high.y), extent(p.z, low.z, high.z));
}

void populationCoverage() {
    for (const auto offset : {Vec3{}, Vec3{0x1p40, -0x1p40, 0x1p40}}) {
        std::vector<NeighborObservation> actors{actor(1, offset, {}),
                                                actor(2, offset + Vec3{9.5, 0, 0}, {})};
        actors[1].envelope = box(offset + Vec3{10.5, -.25, -.25}, offset + Vec3{10.75, .25, .25});
        for (int x = -4; x <= 4; ++x)
            for (int z = -4; z <= 4; ++z)
                if (x != 0 || z != 0)
                    actors.push_back(actor(
                        actors.size() + 1, offset + Vec3{double(x) * 5, 0, double(z) * 5}, {}));
        const auto source =
            sourceFor(actors, box(offset - Vec3{25, 25, 25}, offset + Vec3{25, 25, 25}));
        const auto settings = populationSettings();
        const auto view = prepared(source, settings);
        std::array<std::size_t, 82> indices{};
        std::array<VelocityPlane, 82> planes{};
        WorkBudget work(10000);
        const auto result = propose(view, request(0), indices, planes, work);
        const auto velocity = proposed(result);
        const auto hits = std::span{indices}.first(result.statistics.requiredNeighbors);
        std::size_t reachable{};
        // Independent full scan of actual center separations and AABB corner
        // radii. Closed boundary is included and the off-pivot body matters.
        for (std::size_t index = 1; index < actors.size(); ++index) {
            const auto position = actors[index].observation.state.position;
            const auto separation = std::hypot(static_cast<long double>(position.x) - offset.x,
                                               static_cast<long double>(position.y) - offset.y,
                                               static_cast<long double>(position.z) - offset.z);
            const auto reach = referenceRadius(actors[0]) + referenceRadius(actors[index])
                               + settings.clearance
                               + settings.horizon * (2 + settings.maximumActorSpeed);
            if (separation <= reach) {
                ++reachable;
                require(std::find(hits.begin(), hits.end(), index) != hits.end(),
                        "no reachable actor outside the closed query");
            }
        }
        require(result.statistics.constraints == reachable && reachable < hits.size()
                    && std::find(hits.begin(), hits.end(), 1) != hits.end(),
                "prune false positives but retain the actor with an offset pivot");
        require(velocity.length() <= 2 && result.statistics.query.testedBodies < 2 * actors.size(),
                "bounded proposal using the shared index");
    }
    std::puts("full-scan coverage oracle at origin and at a 2^40 coordinate offset");
}

void populationExternal() {
    const auto settings = populationSettings();
    const auto coverage = box({-20, -20, -20}, {20, 20, 20});
    std::array actors{actor(1, {}, {}), actor(2, {1.25, 0, 0}, {1000, 0, 0})};
    actors[1].knowledge = NeighborKnowledge::positionOnly;
    actors[1].reciprocalPolicy.reset();
    actors[1].observation.owner = SourceRevision{42, 1};
    const auto predict = [&](double speed) {
        const auto view = prepared(sourceFor(actors, coverage), settings);
        std::array<std::size_t, 1> indices{};
        std::array<VelocityPlane, 1> planes{};
        WorkBudget work(1000);
        return propose(view, request(0, {2, 0, 0}, speed), indices, planes, work);
    };
    const auto unknown = proposed(predict(2));
    require(unknown.x < -1.5 && unknown.y == 0 && unknown.z == 0,
            "the approaching actor forces retreat");
    // On this axial case, the analytic worst-case trajectory advances at the
    // speed bound towards A. The minimum of the linear gap occurs at an end.
    const auto gap =
        1.25L
        - (static_cast<long double>(unknown.x) + settings.maximumActorSpeed) * settings.horizon;
    require(std::min(1.25L, gap) > referenceRadius(actors[0]) + referenceRadius(actors[1]),
            "all externally reachable centers preserve positive clearance");
    actors[1].observation.state.velocity.x = -1000;
    require(proposed(predict(2)) == unknown, "position-only field has no influence");
    actors[1].knowledge = NeighborKnowledge::linearVelocity;
    actors[1].observation.state.velocity.x = 1;
    actors[1].reciprocalPolicy = SourceRevision{policy.identity, policy.revision + 1};
    require(proposed(predict(2)) == unknown,
            "foreign policy and known speed do not imply cooperation");
    const auto impossible = predict(1);
    require(impossible.status == OrcaPopulationStatus::noCandidate && !impossible.velocity,
            "inadequate retreat speed produces no candidate");
}

void populationReciprocal() {
    const std::array actors{actor(1, {-4, 0, 0}, {3, 0, 0}),
                            actor(2, {4, 0, 0}, {-3, 0, 0}),
                            actor(3, {0, 0, -4}, {0, 0, 3}),
                            actor(4, {0, 0, 4}, {0, 0, -3})};
    auto settings = populationSettings();
    settings.maximumActorSpeed = 4;
    const auto view = prepared(sourceFor(actors, box({-25, -25, -25}, {25, 25, 25})), settings);
    std::array<std::size_t, 3> neighbors{};
    std::array<VelocityPlane, 3> planes{};
    std::array<Vec3, actors.size()> velocities{};
    WorkBudget work(10000);
    for (std::size_t index = 0; index < actors.size(); ++index) {
        const auto preferred = actors[index].observation.state.velocity;
        const auto speed = index % 2 == 0 ? 3. : 4.;
        const auto result =
            propose(view, request(index, preferred, speed), neighbors, planes, work);
        velocities[index] = proposed(result);
        require(result.statistics.constraints == 3 && velocities[index].length() <= speed,
                "one policy and distinct profile speed caps");
    }
    for (std::size_t a = 0; a < actors.size(); ++a)
        for (std::size_t b = a + 1; b < actors.size(); ++b) {
            const auto displacement =
                actors[b].observation.state.position - actors[a].observation.state.position;
            require(closestDistance(displacement, velocities[a], velocities[b], settings.horizon)
                        > referenceRadius(actors[a]) + referenceRadius(actors[b]),
                    "simultaneous cohort clears every pair under the linear model");
        }
}

void populationValidity() {
    using Status = OrcaPopulationStatus;
    const auto settings = populationSettings();
    const auto coverage = box({-20, -20, -20}, {20, 20, 20});
    std::array actors{actor(1, {}, {}), actor(2, {.5, 0, 0}, {})};
    const auto source = sourceFor(actors, coverage);
    const auto view = prepared(source, settings);
    WorkBudget work(10000);
    std::array<std::size_t, 1> neighbors{};
    std::array<VelocityPlane, 1> planes{};
    const auto expect =
        [&](const AvoidancePopulation& population, OrcaProposalRequest input, Status status) {
            const auto result = propose(population, input, neighbors, planes, work);
            require(result.status == status && !result.velocity, "typed population refusal");
        };
    expect(view, request(0), Status::notSeparated);
    expect(view, request(2), Status::invalidInput);
    expect(view, request(0, {}, 3), Status::invalidInput);
    auto input = request(0);
    ++input.population.revision;
    expect(view, input, Status::stale);
    input = request(0);
    input.sampledAt = .5;
    expect(view, input, Status::stale);
    input = request(0);
    ++input.frame.revision;
    expect(view, input, Status::incompatibleFrame);
    actors[0].reciprocalPolicy.reset();
    expect(prepared(sourceFor(actors, coverage), settings), request(0), Status::incompatiblePolicy);
    const auto narrow = sourceFor(actors, box({-5, -5, -5}, {5, 5, 5}));
    expect(prepared(narrow, settings), request(1), Status::missingCoverage);
    require(AvoidancePopulation::prepare(sourceFor(actors, {}), settings, work).status
                == NeighborStatus::missingCoverage,
            "no unspecified outside coverage");
    auto tooSmall = settings;
    tooSmall.maximumActorRadius = .2;
    require(AvoidancePopulation::prepare(source, tooSmall, work).status
                == NeighborStatus::invalidSettings,
            "an observed shape exceeding the declared radius is refused at setup");
    auto invalid = settings;
    invalid.maximumActorSpeed = std::numeric_limits<double>::infinity();
    require(AvoidancePopulation::prepare(source, invalid, work).status
                == NeighborStatus::invalidSettings,
            "unbounded unknown actors have no finite model");
}

void populationResources() {
    using Status = OrcaPopulationStatus;
    std::vector<NeighborObservation> actors{actor(1, {}, {})};
    for (std::size_t i = 1; i <= 256; ++i)
        actors.push_back(actor(i + 1, {static_cast<double>(i) * 100, 0, 0}, {}));
    const auto settings = populationSettings();
    const auto coverage = box({-30000, -30000, -30000}, {30000, 30000, 30000});
    auto source = sourceFor(actors, coverage);
    WorkBudget shortSetup(actors.size());
    require(AvoidancePopulation::prepare(source, settings, shortSetup).status
                == NeighborStatus::workLimit,
            "all observations must fit the setup grant");
    WorkBudget setup(actors.size() + 1);
    const auto build = AvoidancePopulation::prepare(source, settings, setup);
    require(build.status == NeighborStatus::ready && build.population
                && setup.used() == actors.size() + 1,
            "one credit per observation after setup");
    const std::weak_ptr<const NeighborSource> original = source;
    source.reset();
    require(!original.expired(), "view keeps the same source alive");
    const auto& view = *build.population;
    WorkBudget work(1000);
    const auto sparse = propose(view, request(0), {}, {}, work);
    (void)proposed(sparse);
    require(sparse.statistics.requiredNeighbors == 0 && sparse.statistics.query.testedBodies < 8,
            "sparse query does not scan the population");
    const auto cost = sparse.statistics.work;
    WorkBudget shortProposal(cost - 1);
    const auto refused = propose(view, request(0), {}, {}, shortProposal);
    require(refused.status == Status::workLimit && !refused.velocity, "no proposal on short grant");
    WorkBudget exactProposal(cost);
    (void)proposed(propose(view, request(0), {}, {}, exactProposal));
    require(exactProposal.used() == cost
                && propose(view, request(0), {}, {}, exactProposal).status == Status::workLimit,
            "proposal shares the cumulative grant");
    require(proposed(propose(view, request(0, {2, 0, 0}, 0), {}, {}, work)) == Vec3{},
            "zero speed remains literal even with an allowance");

    const std::array dense{actor(1, {}, {}), actor(2, {4, 0, 0}, {}), actor(3, {0, 0, 4}, {})};
    const auto local = prepared(sourceFor(dense, coverage), settings);
    std::array<std::size_t, 2> neighbors{};
    std::array<VelocityPlane, 1> planes{};
    const auto tooMany = propose(local, request(0), neighbors, planes, work);
    require(tooMany.status == Status::neighborLimit && !tooMany.velocity
                && tooMany.statistics.requiredNeighbors == 2 && tooMany.statistics.constraints == 0,
            "capacity failure never truncates the neighbor set");
    std::printf("sparse population=%zu query_bodies=%zu proposal_credits=%llu\n",
                actors.size(),
                sparse.statistics.query.testedBodies,
                static_cast<unsigned long long>(cost));
}
} // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 2, "one ORCA category required");
        const std::string_view category{argv[1]};
        if (category == "geometry")
            geometry();
        else if (category == "reciprocity")
            reciprocity();
        else if (category == "projection")
            projection();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else if (category == "population-coverage")
            populationCoverage();
        else if (category == "population-external")
            populationExternal();
        else if (category == "population-reciprocal")
            populationReciprocal();
        else if (category == "population-validity")
            populationValidity();
        else if (category == "population-resources")
            populationResources();
        else
            require(false, "unknown ORCA category");
        std::printf("ORCA %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& failure) {
        std::fprintf(stderr, "%s\n", failure.what());
        return 1;
    }
}
