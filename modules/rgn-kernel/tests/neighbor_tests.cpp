// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/neighborhood.h>
#include "support/tracking_resource.h"
#include "simulation/scene_world.h"
#include <array>
#include <algorithm>
#include <chrono>
#include <charconv>
#include <future>
#include <cmath>
#include <cstdio>
#include <limits>
#include <set>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
Aabb box(Vec3 low, Vec3 high) {
    return *Aabb::fromCorners(low, high);
}
NeighborObservation actor(std::uint64_t id, Vec3 position, Vec3 half = {.25, .25, .25}) {
    return {{{id}, {10, 1}, 1, 0, {position, {}, {}, 0}, {}},
            box(position - half, position + half),
            NeighborKnowledge::linearVelocity,
            {}};
}
struct Fixture {
    rgn_tests::TrackingResource memory;
    std::vector<NeighborObservation> actors;
    NeighborDescription description{
        {11, 1}, {12, 1}, 0, 1, box({-100, -100, -100}, {100, 100, 100})};
    NeighborLimits limits{10000, 8, 8 << 20};
    WorkBudget work{10000000};
    NeighborBuild build() {
        return NeighborPopulationBuilder().observations(actors).build(
            description, limits, work, memory);
    }
    NeighborQuery query(Aabb region) const {
        return {description.revision, description.frame, 0, region, {}};
    }
};
void expect(const NeighborQueryResult& result, NeighborStatus status) {
    require(result.status == status && (status == NeighborStatus::ready || result.count == 0),
            "typed neighbor query status");
}
void data() {
    Fixture f;
    f.actors = {actor(1, {}), actor(2, {2, 0, 0})};
    auto good = f.build();
    require(good.source && good.source->observations().size() == 2, "valid aligned population");
    f.actors[1].observation.body.value = 1;
    require(f.build().status == NeighborStatus::duplicateBody,
            "duplicate physical identity refused");
    f.actors[1].observation.body.value = 0;
    require(f.build().status == NeighborStatus::invalidInput, "zero body id refused");
    f.actors[1] = actor(2, {2, 0, 0});
    f.actors[1].observation.time = .125;
    require(f.build().status == NeighborStatus::invalidInput,
            "asynchronous observations require explicit host alignment");
    f.actors[1] = actor(2, {2, 0, 0});
    f.actors[1].knowledge = NeighborKnowledge::positionOnly;
    require(bool(f.build().source), "unknown velocity remains explicitly position-only");
    f.actors[1].reciprocalPolicy = SourceRevision{13, 1};
    require(f.build().status == NeighborStatus::invalidInput,
            "unknown velocity cannot claim reciprocal motion");
    f.actors[1] = actor(2, {2, 0, 0});
    f.actors[1].observation.state.velocity.x = std::numeric_limits<double>::infinity();
    require(f.build().status == NeighborStatus::invalidInput, "nonfinite state refused");
    auto query = f.query(*f.description.coverage);
    std::array<std::size_t, 2> output{99, 99};
    query.frame.revision++;
    expect(good.source->query(query, output, f.work), NeighborStatus::incompatibleFrame);
    query.frame = f.description.frame;
    query.population.revision++;
    expect(good.source->query(query, output, f.work), NeighborStatus::stale);
    query.population = f.description.revision;
    query.time = std::nextafter(1., 2.);
    expect(good.source->query(query, output, f.work), NeighborStatus::stale);
    require(output == std::array<std::size_t, 2>{99, 99}, "data refusals preserve output");
    query.time = 1;
    expect(good.source->query(query, output, f.work), NeighborStatus::ready);
}
// Independent closed-box predicate, not the native overlap/traversal helper.
bool intersects(const Aabb& a, const Aabb& b) {
    const auto x = a.minimum(), y = a.maximum(), p = b.minimum(), q = b.maximum();
    return !(y.x < p.x || q.x < x.x || y.y < p.y || q.y < x.y || y.z < p.z || q.z < x.z);
}
void geometry() {
    for (unsigned domain = 0; domain < 3; ++domain) {
        Fixture f;
        for (unsigned i = 0; i < 257; ++i) {
            const Vec3 point{double(i % 17) - 8,
                             domain == 0   ? 0.
                             : domain == 1 ? double(i / 85) * 4
                                           : double((i / 17) % 5),
                             domain == 1 ? double((i / 17) % 5) - 2 : double(i / 85) - 1};
            f.actors.push_back(actor(
                i + 1, point, i % 37 ? Vec3{.25, domain == 0 ? 0. : .25, .25} : Vec3{12, 2, 2}));
        }
        auto population = f.build();
        require(bool(population.source), "mixed size population built");
        std::vector<std::size_t> output(f.actors.size());
        for (unsigned index = 0; index < 32; ++index) {
            const Vec3 origin{double(index % 16) - 8,
                              domain == 0   ? 0.
                              : domain == 1 ? double(index % 3) * 4
                                            : double(index % 5),
                              double(index % 3) - 1};
            auto query = f.query(box(origin, origin + Vec3{1, domain == 0 ? 0. : 1, 1}));
            query.excluded = MovementBody{index + 1};
            const auto result = population.source->query(query, output, f.work);
            expect(result, NeighborStatus::ready);
            std::set<std::uint64_t> expected, actual;
            for (const auto& entry : f.actors)
                if (entry.observation.body.value != query.excluded->value
                    && intersects(entry.envelope, query.envelope))
                    expected.insert(entry.observation.body.value);
            for (std::size_t n = 0; n < result.count; ++n) {
                require(output[n] < f.actors.size(), "source ordinal in range");
                actual.insert(population.source->observations()[output[n]].observation.body.value);
            }
            require(actual == expected && actual.size() == result.count,
                    "complete set matches independent oracle without duplicates");
        }
        auto outside = f.query(box({-101, 0, 0}, {-100, 0, 0}));
        expect(population.source->query(outside, output, f.work), NeighborStatus::missingCoverage);
        f.description.coverage.reset();
        auto unknown = f.build();
        expect(unknown.source->query(f.query(box({}, {})), output, f.work),
               NeighborStatus::missingCoverage);
    }
    Fixture empty;
    auto population = empty.build();
    expect(population.source->query(empty.query(box({}, {})), {}, empty.work),
           NeighborStatus::ready);
}
void ownership() {
    Fixture f;
    f.actors = {actor(1, {}), actor(2, {2, 0, 0})};
    auto first = f.build();
    f.actors[0].observation.state.position = {20, 0, 0};
    f.actors[0].envelope = box({19, -1, -1}, {21, 1, 1});
    ++f.actors[0].observation.version;
    ++f.description.revision.revision;
    auto second = f.build();
    require(first.source && second.source
                && first.source->observations()[0].observation.state.position == Vec3{},
            "publication owns snapshot independent of mutated host buffer");
    require(second.source->observations()[0].observation.state.position == Vec3{20, 0, 0},
            "new revision owns replacement");
    auto retained = second.source;
    f.actors.clear();
    first.source.reset();
    second.source.reset();
    require(retained->observations().size() == 2, "one source shared across consumers");
    std::weak_ptr<const NeighborSource> weak = retained;
    retained.reset();
    require(weak.expired() && f.memory.live > 0, "weak control safely retains quota ownership");
    weak.reset();
    require(f.memory.live == 0, "all retained allocations retire after last weak reference");
}
void composition() {
    using namespace rgn::studio::simulation;
    SceneWorld a({{1}, {21, 1}, {0, -10, 0}, {.2, .25, .2}, false, 0, 20}, {});
    SceneWorld b({{2}, {22, 1}, {0, -10, 0}, {.2, .25, .2}, false, 0, 20}, {});
    const ForceBodySettings settings{
        2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 65536, ForceConstraint::freeSpace, 1e-7};
    ForceHost first(a, a, {1}, {{-2, 2, 0}, {}, {}, 0}, settings);
    ForceHost second(b, b, {2}, {{2, 2, 0}, {}, {}, 0}, settings);
    const auto one = first.snapshot(), two = second.snapshot();
    Fixture f;
    f.actors = {{one,
                 box(one.state.position + a.physics.shape.envelope().minimum(),
                     one.state.position + a.physics.shape.envelope().maximum()),
                 NeighborKnowledge::linearVelocity,
                 {}},
                {two,
                 box(two.state.position + b.physics.shape.envelope().minimum(),
                     two.state.position + b.physics.shape.envelope().maximum()),
                 NeighborKnowledge::linearVelocity,
                 {}}};
    auto population = f.build();
    require(bool(population.source), "native force-host observations share a population");
    for (auto body : {MovementBody{1}, MovementBody{2}}) {
        auto query = f.query(box({-3, 1, -1}, {3, 3, 1}));
        query.excluded = body;
        std::array<std::size_t, 1> output{};
        const auto result = population.source->query(query, output, f.work);
        require(result.status == NeighborStatus::ready && result.count == 1
                    && population.source->observations()[output[0]].observation.body.value
                           != body.value,
                "same snapshot serves independent bodies without copying actors");
    }
    const auto reader = [&](MovementBody body) {
        return std::async(std::launch::async,
                          [source = population.source,
                           body,
                           query = f.query(box({-3, 1, -1}, {3, 3, 1}))]() mutable {
                              query.excluded = body;
                              WorkBudget work(100000);
                              std::array<std::size_t, 1> output{};
                              for (unsigned iteration = 0; iteration < 100; ++iteration) {
                                  const auto result = source->query(query, output, work);
                                  if (result.status != NeighborStatus::ready || result.count != 1
                                      || source->observations()[output[0]].observation.body.value
                                             == body.value)
                                      return false;
                              }
                              return true;
                          });
    };
    auto left = reader({1}), right = reader({2});
    require(left.get() && right.get(), "concurrent readers share only immutable population data");
    require(first.snapshot().state == one.state && second.snapshot().state == two.state
                && first.snapshot().time == one.time && second.snapshot().time == two.time
                && !first.snapshot().owner && !second.snapshot().owner,
            "neighbor queries acquire no authority or physical effects");
}
void resources() {
    Fixture f;
    f.actors = {actor(1, {}), actor(2, {2, 0, 0}), actor(3, {4, 0, 0})};
    auto population = f.build();
    require(bool(population.source), "resource fixture");
    std::array<std::size_t, 3> output{99, 99, 99};
    auto query = f.query(*f.description.coverage);
    const auto measured = population.source->query(query, output, f.work);
    require(measured.count == 3, "complete result to measure work");
    for (std::uint64_t limit = 0; limit < measured.statistics.work; ++limit) {
        WorkBudget work(limit);
        output.fill(99);
        expect(population.source->query(query, output, work), NeighborStatus::workLimit);
        require(output == std::array<std::size_t, 3>{99, 99, 99},
                "any exhausted grant preserves whole output buffer");
    }
    output.fill(99);
    const auto shortResult = population.source->query(query, std::span(output).first(2), f.work);
    require(shortResult.status == NeighborStatus::outputLimit && shortResult.requiredCount == 3
                && output == std::array<std::size_t, 3>{99, 99, 99},
            "capacity refusal is not a truncated success");
    f.memory.refuse = true;
    expect(population.source->query(query, output, f.work), NeighborStatus::ready);
    require(f.build().status == NeighborStatus::allocationFailure,
            "upstream allocation refusal explicit");
    f.memory.refuse = false;
    f.limits.maximumRetainedBytes = population.statistics.retainedBytes - 1;
    require(f.build().status == NeighborStatus::memoryLimit,
            "retained byte cap counts all arrays and control");
    f.limits.maximumRetainedBytes++;
    require(bool(f.build().source), "exact requested byte cap succeeds");
    f.limits.maximumActors = 2;
    require(f.build().status == NeighborStatus::actorLimit, "actor count public quota");
    f.limits.maximumActors = 3;
    WorkBudget none(0);
    require(NeighborPopulationBuilder()
                    .observations(f.actors)
                    .build(f.description, f.limits, none, f.memory)
                    .status
                == NeighborStatus::workLimit,
            "build has no implicit work grant");
    std::printf(
        "neighbor actors=%zu nodes=%zu retained=%zu peak=%zu observations=%zu index=%zu control=%zu quota_control=%zu query_work=%llu query_allocations=0\n",
        population.statistics.actors,
        population.statistics.nodes,
        population.statistics.retainedBytes,
        population.statistics.peakRetainedBytes,
        population.statistics.observationBytes,
        population.statistics.indexBytes,
        population.statistics.controlBytes,
        population.statistics.quotaControlBytes,
        static_cast<unsigned long long>(measured.statistics.work));
}

void queryPublicationBoundary() {
    constexpr auto maskActors = std::numeric_limits<std::uint64_t>::digits;
    for (const std::size_t count : {maskActors, maskActors + 1}) {
        Fixture fixture;
        fixture.limits.maximumLeafActors = 1;
        for (auto id = count; id != 0; --id)
            fixture.actors.push_back(actor(id, {static_cast<double>(id), 0, 0}));
        const auto population = fixture.build();
        require(bool(population.source), "build both sides of the mask capacity");
        auto query = fixture.query(*fixture.description.coverage);
        query.excluded = MovementBody{count / 2};
        const auto expectedCount = count - 1;
        const std::size_t untouched = count;
        std::vector<std::size_t> output(count, untouched);
        const auto complete = population.source->query(query, output, fixture.work);
        expect(complete, NeighborStatus::ready);
        const auto scans = count == maskActors ? 1U : 2U;
        const auto scanWork = population.statistics.nodes + count;
        require(complete.count == expectedCount && complete.requiredCount == expectedCount
                    && complete.statistics.visitedNodes == scans * population.statistics.nodes
                    && complete.statistics.testedBodies == scans * count
                    && complete.statistics.work == 1 + scans * scanWork + expectedCount
                    && output.back() == untouched,
                "only a query larger than one mask repeats the immutable walk");
        for (std::size_t i = 0; i < expectedCount; ++i) {
            const auto expectedId = i + 1 + (i + 1 >= query.excluded->value);
            require(output[i] < count
                        && population.source->observations()[output[i]].observation.body.value
                               == expectedId,
                    "both paths preserve permutation order including the last offset");
        }
        std::ranges::fill(output, untouched);
        WorkBudget shortGrant(complete.statistics.work - 1);
        expect(population.source->query(query, output, shortGrant), NeighborStatus::workLimit);
        const auto shortOutput = population.source->query(
            query, std::span(output).first(expectedCount - 1), fixture.work);
        require(shortOutput.status == NeighborStatus::outputLimit
                    && shortOutput.requiredCount == expectedCount
                    && std::ranges::all_of(output, [&](auto index) { return index == untouched; }),
                "neither work nor capacity refusal writes even the first index");
        std::printf("neighbor_boundary actors=%zu work=%llu node_tests=%zu body_tests=%zu\n",
                    count,
                    static_cast<unsigned long long>(complete.statistics.work),
                    complete.statistics.visitedNodes,
                    complete.statistics.testedBodies);
    }
}
// Opted-in bounded development comparison. Same exact input/query sets, two
// configurations of the SAME native kernel. Oracle/setup/output sorting are
// outside timed queries. Debug/OS timings are not product throughput claims.
void fillCorpus(Fixture& f, std::size_t count, std::string_view corpus) {
    for (std::size_t i = 0; i < count; ++i) {
        const auto point = corpus == "dense" ? Vec3{double(i % 8) * .125,
                                                    double((i / 8) % 8) * .125,
                                                    double((i / 64) % 8) * .125}
                                             : Vec3{double(i % 32) * 3 - 48,
                                                    double((i / 32) % 16) * 3 - 24,
                                                    double(i / 512) * 3 - 24};
        const auto half = corpus == "mixed" && i % 64 == 0 ? Vec3{12, 12, 12} : Vec3{.25, .25, .25};
        f.actors.push_back(actor(i + 1, point, half));
    }
}
void measure() {
    using Clock = std::chrono::steady_clock;
    for (std::size_t count : {256U, 2048U, 8192U}) {
        for (const auto corpus :
             {std::string_view("sparse"), std::string_view("dense"), std::string_view("mixed")}) {
            Fixture f;
            fillCorpus(f, count, corpus);
            const auto indexed = f.build();
            f.limits.maximumLeafActors = count;
            const auto linear = f.build();
            require(indexed.source && linear.source, "measured source builds");
            std::array<std::vector<std::size_t>, 32> oracle;
            std::vector<NeighborQuery> queries;
            for (unsigned q = 0; q < 32; ++q) {
                const auto point = corpus == "dense"
                                       ? Vec3{double(q % 8) * .125, double(q / 8) * .125, .25}
                                       : Vec3{double(q % 8) * 9 - 36,
                                              double(q / 8) * 6 - 12,
                                              double(q % 3) * 9 - 18};
                const auto half = corpus == "dense" ? Vec3{.25, .25, .25} : Vec3{1, 1, 1};
                queries.push_back(f.query(box(point - half, point + half)));
                for (std::size_t i = 0; i < count; ++i)
                    if (intersects(f.actors[i].envelope, queries.back().envelope))
                        oracle[q].push_back(i);
            }
            std::vector<std::size_t> output(count);
            for (const auto* built : {&indexed, &linear}) {
                const auto leaf = built == &indexed ? std::size_t{8} : count;
                for (unsigned repeat = 0; repeat < 3; ++repeat) {
                    std::uint64_t elapsed{}, work{};
                    std::size_t nodes{}, bodies{};
                    for (std::size_t q = 0; q < queries.size(); ++q) {
                        const auto start = Clock::now();
                        const auto result = built->source->query(queries[q], output, f.work);
                        elapsed += std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()
                                                                                        - start)
                                       .count();
                        require(result.status == NeighborStatus::ready
                                    && result.count == oracle[q].size(),
                                "measured complete query");
                        std::sort(output.begin(), output.begin() + result.count);
                        require(std::equal(oracle[q].begin(), oracle[q].end(), output.begin()),
                                "measured source matches independent full scan");
                        work += result.statistics.work;
                        nodes += result.statistics.visitedNodes;
                        bodies += result.statistics.testedBodies;
                    }
                    std::printf(
                        "neighbor_measure n=%zu corpus=%.*s leaf=%zu repeat=%u build_work=%llu retained=%zu index=%zu query_work=%llu nodes=%zu bodies=%zu query_ns=%llu\n",
                        count,
                        int(corpus.size()),
                        corpus.data(),
                        leaf,
                        repeat,
                        static_cast<unsigned long long>(built->statistics.work),
                        built->statistics.retainedBytes,
                        built->statistics.indexBytes,
                        static_cast<unsigned long long>(work),
                        nodes,
                        bodies,
                        static_cast<unsigned long long>(elapsed));
                }
            }
        }
    }
}
std::uint64_t positive(std::string_view raw) {
    std::uint64_t value{};
    const auto parsed = std::from_chars(raw.data(), raw.data() + raw.size(), value);
    require(parsed.ec == std::errc{} && parsed.ptr == raw.data() + raw.size() && value > 0,
            "explicit positive profile parameter");
    return value;
}
void profile(std::uint64_t leaf, std::uint64_t iterations, std::uint64_t credits) {
    require(leaf <= std::numeric_limits<std::size_t>::max(), "representable leaf size");
    Fixture f;
    fillCorpus(f, 8192, "dense");
    f.limits.maximumLeafActors = static_cast<std::size_t>(leaf);
    const auto population = f.build();
    require(bool(population.source), "dense profile source built");
    const auto query = f.query(box({.125, 0, 0}, {.625, .5, .5}));
    std::vector<std::size_t> output(f.actors.size()), expected;
    for (std::size_t i = 0; i < f.actors.size(); ++i)
        if (intersects(f.actors[i].envelope, query.envelope))
            expected.push_back(i);
    const auto probe = population.source->query(query, output, f.work);
    require(probe.status == NeighborStatus::ready && probe.count == expected.size(),
            "dense probe complete");
    std::sort(output.begin(), output.begin() + probe.count);
    require(std::equal(expected.begin(), expected.end(), output.begin()),
            "dense probe matches independent oracle");
    WorkBudget work(credits);
    const auto start = std::chrono::steady_clock::now();
    for (std::uint64_t i = 0; i < iterations; ++i) {
        const auto result = population.source->query(query, output, work);
        require(result.status == NeighborStatus::ready && result.count == expected.size(),
                "profile query refused; no implicit grant renewal");
    }
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
                             std::chrono::steady_clock::now() - start)
                             .count();
    require(std::printf(
                "neighbor_profile leaf=%llu queries=%llu work=%llu matches=%zu elapsed_ns=%llu\n",
                static_cast<unsigned long long>(leaf),
                static_cast<unsigned long long>(iterations),
                static_cast<unsigned long long>(work.used()),
                probe.count,
                static_cast<unsigned long long>(elapsed))
                    >= 0
                && std::fflush(stdout) == 0 && !std::ferror(stdout),
            "profile output write failure");
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc == 5 && std::string_view(argv[1]) == "profile") {
            profile(positive(argv[2]), positive(argv[3]), positive(argv[4]));
            return 0;
        }
        require(argc == 2, "one neighbor category");
        const std::string_view category = argv[1];
        if (category == "data")
            data();
        else if (category == "geometry")
            geometry();
        else if (category == "ownership")
            ownership();
        else if (category == "composition")
            composition();
        else if (category == "resources") {
            resources();
            queryPublicationBoundary();
        } else if (category == "measure")
            measure();
        else
            return 2;
        std::printf("neighbor %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "neighbor: %s\n", error.what());
        return 1;
    }
}
