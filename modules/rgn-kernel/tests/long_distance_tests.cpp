// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
using Clock = std::chrono::steady_clock;
constexpr MovementBody body{1};
constexpr MovementSupport support{1};
constexpr SourceRevision sceneRevision{91, 1}, planRevision{92, 1};
constexpr double stride = 16, width = 12, height = 8, radius = .25, reach = 12;
constexpr std::uint64_t credits = 50000000;
constexpr std::array lengths{64U, 128U, 256U, 512U};

enum class Domain {
    ground,
    volume
};
enum class Layout {
    alternating,
    sealed,
    missing
};

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

Aabb box(Vec3 minimum, Vec3 maximum) {
    return *Aabb::fromCorners(minimum, maximum);
}

bool contains(const Aabb& outer, const Aabb& inner) noexcept {
    return outer.classify(inner.minimum()) == PointRelation::inside
           && outer.classify(inner.maximum()) == PointRelation::inside;
}

bool segmentHits(Vec3 from, Vec3 to, const Aabb& obstacle) {
    // Fixed-orientation body clearance by obstacle dilation and three closed
    // slab intervals. O(1) work and scratch per tested obstacle.
    constexpr Vec3 margin{radius, radius, radius};
    const auto low = obstacle.minimum() - margin, high = obstacle.maximum() + margin;
    double begin = 0, end = 1;
    const auto clip = [&](double first, double last, double a, double b) {
        if (first == last)
            return first >= a && first <= b;
        auto start = (a - first) / (last - first), stop = (b - first) / (last - first);
        if (start > stop)
            std::swap(start, stop);
        begin = std::max(begin, start);
        end = std::min(end, stop);
        return begin <= end;
    };
    return clip(from.x, to.x, low.x, high.x) && clip(from.y, to.y, low.y, high.y)
           && clip(from.z, to.z, low.z, high.z);
}

class Corridor final : public VolumeGeometry, public GroundStateSampler, public MovementWorld {
public:
    Corridor(unsigned length, Domain domain, Layout layout)
        : length_(length), domain_(domain), layout_(layout) {}

    SourceRevision revision() const noexcept override {
        return sceneRevision;
    }
    Vec3 gravity() const noexcept override {
        return {0, -8, 0};
    }
    unsigned gates() const noexcept {
        return static_cast<unsigned>(length_ / stride);
    }
    std::uint64_t bodyChecks() const noexcept {
        return bodyChecks_;
    }
    std::uint64_t bodyWork() const noexcept {
        return bodyWork_;
    }
    MovementState endpoint(bool goal) const noexcept {
        const bool grounded = domain_ == Domain::ground;
        return {{goal ? length_ - 2 : 2, grounded ? radius : 3, 9},
                {},
                grounded ? std::optional{support} : std::nullopt,
                0};
    }
    Aabb gate(unsigned index) const {
        const auto origin = index * stride;
        if (layout_ == Layout::sealed && index == gates() / 2)
            return box({origin + 6, 0, 0}, {origin + 10, height, width});
        const bool upper = index % 2 != 0;
        return box({origin + 6, 0, upper ? 5. : 0.}, {origin + 10, height, upper ? width : 7.});
    }
    VolumeCheck classify(const Aabb& region, WorkContext& context) override {
        const auto low = region.minimum(), high = region.maximum();
        if (low.y > height || low.z > width)
            return {VolumeStatus::ready, VolumeRegion::blocked};
        const auto first = tile(low.x), last = tile(high.x);
        if (layout_ == Layout::missing) {
            const auto missing = box({length_ / 2 - 2, 0, 0}, {length_ / 2 + 2, height, width});
            if (missing.overlaps(region))
                return {VolumeStatus::ready,
                        contains(missing, region) ? VolumeRegion::unknown
                                                  : VolumeRegion::mixedUnknown};
        }
        bool mixed = high.y > height || high.z > width;
        // The first/last tile may touch only at an edge. Testing up to the
        // first three tiles covers both wall parities and that boundary.
        // One extra sealed gate is checked explicitly. O(1) geometry work and
        // storage, apart from the native volume traversal using this callback.
        const std::array candidates{
            first, std::min(last, first + 1), std::min(last, first + 2), gates() / 2};
        for (const auto index : candidates) {
            if (!context.work.consume(1))
                return {VolumeStatus::workLimit, VolumeRegion::unknown};
            const auto wall = gate(index);
            if (contains(wall, region))
                return {VolumeStatus::ready, VolumeRegion::blocked};
            mixed = mixed || wall.overlaps(region);
        }
        return {VolumeStatus::ready, mixed ? VolumeRegion::mixed : VolumeRegion::free};
    }
    SearchSourceStatus sample(const GroundMesh&,
                              std::uint32_t,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        local.y = radius;
        const auto free = clear(local, local, context);
        if (!free)
            return SearchSourceStatus::workLimit;
        if (*free && !sink.offer({local, {}, support, 0}))
            return SearchSourceStatus::invalid;
        return SearchSourceStatus::ready;
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory&,
                               WorkContext& context) override {
        ++bodyChecks_;
        const auto& request = candidate.request();
        const auto expected = domain_ == Domain::ground ? std::optional{support} : std::nullopt;
        const auto answer = [](MovementStatus status,
                               MovementRefusal refusal = MovementRefusal::none) {
            return MovementBodyCheck{
                status, refusal, MovementCoverage::wholeMovement, sceneRevision};
        };
        if (request.body.value != body.value || request.initial.support != expected
            || request.terminal.support != expected || request.initial.velocity != Vec3{}
            || request.terminal.velocity != Vec3{})
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        // The sole immutable model has zero endpoint speeds and no impulses.
        // Its cubic traces the complete segment, so this is a whole sweep.
        const auto before = context.work.used();
        const auto free = clear(request.initial.position, request.terminal.position, context);
        bodyWork_ += context.work.used() - before;
        if (!free)
            return answer(MovementStatus::workLimit);
        return *free ? answer(MovementStatus::ready)
                     : answer(MovementStatus::refused, MovementRefusal::collision);
    }

private:
    unsigned tile(double x) const noexcept {
        return std::min(gates() - 1, static_cast<unsigned>(std::clamp(x, 0., length_) / stride));
    }
    std::optional<bool> clear(Vec3 a, Vec3 b, WorkContext& context) const {
        if (!context.work.consume(1))
            return {};
        const auto usable =
            box({radius, radius, radius}, {length_ - radius, height - radius, width - radius});
        if (usable.classify(a) != PointRelation::inside
            || usable.classify(b) != PointRelation::inside)
            return false;
        // K overlapped gate strips: O(K) work and O(1) scratch. Candidate
        // horizons bound K independently of total world length.
        const auto first = tile(std::min(a.x, b.x) - radius);
        const auto last = tile(std::max(a.x, b.x) + radius);
        for (auto index = first; index <= last; ++index) {
            if (!context.work.consume(1))
                return {};
            if (segmentHits(a, b, gate(index)))
                return false;
        }
        return true;
    }

    double length_;
    Domain domain_;
    Layout layout_;
    std::uint64_t bodyChecks_{}, bodyWork_{};
};

std::vector<Triangle> floors(const Corridor& corridor) {
    std::vector<Triangle> triangles;
    triangles.reserve(corridor.gates() * 6);
    const auto append = [&](double lowX, double highX, double lowZ, double highZ) {
        if (lowZ == highZ)
            return;
        const Vec3 a{lowX, 0, lowZ}, b{lowX, 0, highZ}, c{highX, 0, highZ}, d{highX, 0, lowZ};
        triangles.push_back({a, b, c});
        triangles.push_back({a, c, d});
    };
    for (unsigned index = 0; index < corridor.gates(); ++index) {
        const auto wall = corridor.gate(index);
        const auto low = wall.minimum(), high = wall.maximum();
        const auto start = index * stride;
        append(start, low.x, 0, width);
        append(low.x, high.x, low.z == 0 ? high.z : 0, low.z == 0 ? width : low.z);
        append(high.x, start + stride, 0, width);
    }
    return triangles;
}

double verify(const MovementSequence& sequence, const Corridor& corridor) {
    auto observed = corridor.endpoint(false);
    std::vector<bool> crossed(corridor.gates());
    double distance = 0;
    for (const auto& phase : sequence.phases()) {
        const auto& request = phase.candidate.request();
        require(request.initial == observed && request.body.value == body.value,
                "continuous physical route and body");
        const auto a = request.initial.position, b = request.terminal.position;
        const auto delta = b - a;
        const auto span = delta.length();
        require(span <= reach && std::isfinite(span), "declared local movement horizon");
        distance += span;
        // Independent oracle: interpolate through each gate's centre plane.
        // These crossing witnesses do not call the wall-sweep implementation.
        if (delta.x != 0)
            for (unsigned index = 0; index < corridor.gates(); ++index) {
                const auto fraction = (index * stride + stride / 2 - a.x) / delta.x;
                if (fraction < 0 || fraction > 1)
                    continue;
                const auto z = a.z + fraction * delta.z;
                require(index % 2 == 0 ? z > 7 + radius : z < 5 - radius,
                        "each gate uses the correct opening with body clearance");
                crossed[index] = true;
            }
        observed = request.terminal;
    }
    const auto travel = observed.position.x - corridor.endpoint(false).position.x;
    require(observed == corridor.endpoint(true) && distance > travel
                && std::ranges::all_of(crossed, [](bool passed) { return passed; })
                && sequence.phases().size() >= std::ceil(travel / reach)
                && sequence.cost() == static_cast<double>(sequence.phases().size()) * 2,
            "destination, every required gate and the declared cost are independently checked");
    return distance;
}

struct Limits {
    std::uint64_t work{credits};
    std::size_t searchBytes{8 << 20};
};

struct Measurement {
    NavigationReport report{};
    std::uint64_t geometryWork{}, generationWork{}, totalWork{}, bodyChecks{}, bodyWork{};
    std::size_t inputBytes{}, geometryItems{}, geometryBytes{}, geometryPeak{}, queryPeak{},
        phases{};
    std::size_t geometryAllocations{}, queryAllocations{};
    double distance{}, geometryMs{}, generationMs{}, searchAndPreparationMs{};
};

struct ReferenceLimit {
    std::uint64_t work;
    std::size_t resident, peak;

    bool admits(std::uint64_t used, std::size_t retained, std::size_t highWater) const noexcept {
        return used <= work && retained <= resident && highWater <= peak;
    }
};

void checkReference(Domain domain, const Measurement& measured) {
    // Regression ceilings for the 512-unit fixture, rounded above the measured
    // x64 Debug counters. Each group observes an existing resource owner.
    const bool ground = domain == Domain::ground;
    const ReferenceLimit geometry = ground ? ReferenceLimit{5'750'000, 38'000, 1'000'000}
                                           : ReferenceLimit{53'000, 27'000, 42'000};
    const ReferenceLimit source =
        ground ? ReferenceLimit{12'000, 190'000, 250'000} : ReferenceLimit{32, 96, 96};
    const ReferenceLimit query = ground ? ReferenceLimit{2'900'000, 16'500, 390'000}
                                        : ReferenceLimit{900'000, 64'000, 100'000};
    const auto& report = measured.report;
    require(geometry.admits(measured.geometryWork, measured.geometryBytes, measured.geometryPeak),
            "512-unit reference exceeded its geometry work, residence or peak ceiling");
    require(
        source.admits(measured.generationWork, report.sourceResidentBytes, report.sourcePeakBytes),
        "512-unit reference exceeded its source work, residence or peak ceiling");
    require(query.admits(measured.totalWork, report.sequence.residentBytes, measured.queryPeak),
            "512-unit reference exceeded its query work, sequence residence or peak ceiling");
}

double milliseconds(Clock::time_point first, Clock::time_point last) {
    return std::chrono::duration<double, std::milli>(last - first).count();
}

Measurement
run(Domain domain, unsigned length, Layout layout = Layout::alternating, Limits limits = {}) {
    Corridor corridor(length, domain, layout);
    rgn_tests::TrackingResource geometryMemory, queryMemory;
    WorkBudget geometryWork(credits), navigation(limits.work);
    std::unique_ptr<GroundMesh> mesh;
    std::unique_ptr<Volume> volume;
    Measurement result;
    const auto startGeometry = Clock::now();
    if (domain == Domain::ground) {
        const auto triangles = floors(corridor);
        result.inputBytes = triangles.capacity() * sizeof(Triangle);
        auto built =
            RecastGroundBuilder().build({triangles,
                                         {{}, GroundUpAxis::positiveY},
                                         box({-1, -1, -1}, {length + 1., 2, width + 1}),
                                         sceneRevision},
                                        {.5, .25, 1, radius, 0, 45, 1.3F, 12, 0, 0, 6, .0001},
                                        {8 << 20, 8 << 20, 1 << 20},
                                        geometryWork,
                                        geometryMemory);
        require(built.status == GroundBuildStatus::built && built.mesh, "native Ground build");
        result.geometryItems = built.mesh->polygons().size();
        mesh = std::move(built.mesh);
    } else {
        // Cubic root grows with the corridor. A finest leaf stays two world
        // units wide. All distant solid regions remain implicit in the octree.
        const double extent = length;
        auto built =
            SparseVolumeBuilder().build(corridor,
                                        {box({}, {extent, extent, extent}), {}, sceneRevision},
                                        VolumeSettings(std::bit_width(length) - 2),
                                        {8 << 20, 8 << 20, 1 << 20},
                                        geometryWork,
                                        geometryMemory);
        require(built.status == VolumeStatus::ready && built.volume, "native Volume build");
        result.geometryItems = built.statistics.cells;
        volume = std::move(built.volume);
    }
    result.geometryMs = milliseconds(startGeometry, Clock::now());
    result.geometryWork = geometryWork.used();
    result.geometryBytes = geometryMemory.live;
    result.geometryPeak = geometryMemory.peak;
    result.geometryAllocations = geometryMemory.allocations;

    const bool grounded = domain == Domain::ground;
    const auto model =
        MovementBuilder()
            .kinematics({64, 128, reach, 2}, MovementMetric::spatial)
            .objective({1, 0, 0})
            .contacts(grounded ? MovementContact::continuousSupport
                               : MovementContact::endpointSupport,
                      grounded ? EndpointSupport::required : EndpointSupport::forbidden)
            .velocityTransfer(std::nullopt)
            .controlAcceleration(136)
            .build({93, 1});
    require(bool(model.model), "corridor model");
    const std::array<double, 1> durations{2};
    const std::array choices{MovementChoice{model.model, reach, durations}};
    const std::array variants{VolumeMovementVariant{{}, 0}};
    const NavigationSettings settings{std::string(searchAlgorithms::aStar),
                                      {8192, 32768, limits.searchBytes},
                                      {4096, 1e-7, 1e-7},
                                      {1024, 2 << 20, 2 << 20},
                                      {1e-7, 1e-7, 1e-7, .125, 4096},
                                      1 << 20};
    const auto configured = NavigationConfigurationBuilder()
                                .common(settings, {94, 1})
                                .requestPolicy({})
                                .resolve({94, 2}, 256);
    require(bool(configured.configuration), "corridor settings");
    SearchRegistry registry;
    NavigationBuilder builder;
    builder.body(body, corridor)
        .configuration(*configured.configuration)
        .search(registry)
        .movements(choices);
    if (mesh)
        builder.ground(*mesh, corridor, {3, .5}, {8192, 4 << 20});
    else
        builder.volume(*volume, variants, {1 << 18, 1 << 18, 128});

    const auto startGeneration = Clock::now();
    auto built = builder.build(
        corridor.endpoint(false), corridor.endpoint(true), planRevision, navigation, queryMemory);
    const auto startSearch = Clock::now();
    result.generationMs = milliseconds(startGeneration, startSearch);
    result.generationWork = navigation.used();
    if (built.plan) {
        result.report = built.plan->advance(std::numeric_limits<std::uint64_t>::max());
        result.searchAndPreparationMs = milliseconds(startSearch, Clock::now());
        if (const auto* route = built.plan->prepared()) {
            result.phases = route->phases().size();
            result.distance = verify(*route, corridor);
        }
    } else {
        result.report.problem = built.problem;
    }
    result.totalWork = navigation.used();
    result.queryPeak = queryMemory.peak;
    result.queryAllocations = queryMemory.allocations;
    result.bodyChecks = corridor.bodyChecks();
    result.bodyWork = corridor.bodyWork();
    return result;
}

void metrics(Domain domain, unsigned length, const Measurement& m) {
    const auto& r = m.report;
    std::printf(
        "%s,%u,%.3f,%zu,%zu,%zu,%llu,%zu,%zu,%zu,%llu,%zu,%zu,%llu,%llu,%zu,%zu,%llu,%zu,%zu,%zu,%zu,%llu,%llu,%llu,%.6f,%.6f,%.6f\n",
        domain == Domain::ground ? "ground" : "volume",
        length,
        m.distance,
        m.phases,
        m.geometryItems,
        m.inputBytes,
        static_cast<unsigned long long>(m.geometryWork),
        m.geometryBytes,
        m.geometryPeak,
        m.geometryAllocations,
        static_cast<unsigned long long>(m.generationWork),
        r.sourceResidentBytes,
        r.sourcePeakBytes,
        static_cast<unsigned long long>(r.search.statistics.work),
        static_cast<unsigned long long>(r.search.statistics.expansions),
        r.search.statistics.states,
        r.search.statistics.peakBytes,
        static_cast<unsigned long long>(r.sequence.work),
        r.sequence.residentBytes,
        r.peakAssemblyBytes,
        m.queryPeak,
        m.queryAllocations,
        static_cast<unsigned long long>(m.bodyChecks),
        static_cast<unsigned long long>(m.bodyWork),
        static_cast<unsigned long long>(m.totalWork),
        m.geometryMs,
        m.generationMs,
        m.searchAndPreparationMs);
}

void routes(Domain domain, unsigned repetitions) {
    double previous = 0;
    for (const auto length : lengths) {
        double distance = 0;
        for (unsigned repetition = 0; repetition < repetitions; ++repetition) {
            const auto measured = run(domain, length);
            if (measured.report.phase != NavigationPhase::ready)
                std::fprintf(stderr,
                             "route %u search=%d source=%d nav=%d work=%llu\n",
                             length,
                             static_cast<int>(measured.report.search.status),
                             static_cast<int>(measured.report.problem.source),
                             static_cast<int>(measured.report.problem.issue),
                             static_cast<unsigned long long>(measured.totalWork));
            require(measured.report.phase == NavigationPhase::ready && measured.phases > 0,
                    "native physical route ready");
            if (length == lengths.back())
                checkReference(domain, measured);
            require(!repetition || measured.distance == distance, "repeatable route oracle");
            distance = measured.distance;
            if (repetitions > 1)
                metrics(domain, length, measured);
        }
        require(distance > previous, "distance actually grows at fixed local resolution");
        previous = distance;
    }
}

void coverage() {
    for (const auto domain : {Domain::ground, Domain::volume}) {
        const auto sealed = run(domain, lengths.front(), Layout::sealed);
        require(sealed.report.search.status == SearchStatus::noPath && !sealed.phases,
                "a known sealed gate is a complete negative result");
    }
    const auto missing = run(Domain::volume, lengths.front(), Layout::missing);
    require(missing.report.search.status == SearchStatus::missingData && !missing.phases,
            "missing cells are distinguished from a known closed gate");
}

void resources() {
    for (const auto domain : {Domain::ground, Domain::volume}) {
        const auto baseline = run(domain, lengths.front());
        require(baseline.report.phase == NavigationPhase::ready, "resource control route");
        const auto limited =
            run(domain, lengths.front(), Layout::alternating, {baseline.generationWork + 8});
        require(limited.report.search.status == SearchStatus::workLimit && !limited.phases,
                "query work cap gives a distinct refusal");
        const auto memory = run(domain, lengths.front(), Layout::alternating, {credits, 1});
        require(memory.report.search.status == SearchStatus::memoryLimit && !memory.phases,
                "query memory cap gives a distinct refusal");
    }
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2)
            return 2;
        const std::string_view mode = argv[1];
        if (argc == 4 && mode == "profile") {
            const std::string_view domain = argv[2], count = argv[3];
            unsigned repetitions{};
            const auto parsed =
                std::from_chars(count.data(), count.data() + count.size(), repetitions);
            if ((domain != "ground" && domain != "volume") || parsed.ec != std::errc{}
                || parsed.ptr != count.data() + count.size() || repetitions < 2 || repetitions > 5)
                return 2;
            std::puts(
                "domain,length,distance,phases,geometry_items,input_bytes,geometry_work,geometry_bytes,geometry_peak,geometry_allocations,generation_work,source_bytes,source_peak,search_work,search_expansions,search_states,search_peak,preparation_work,sequence_bytes,assembly_peak,query_peak,query_allocations,body_checks,body_work,total_work,geometry_ms,generation_ms,search_and_preparation_ms");
            routes(domain == "ground" ? Domain::ground : Domain::volume, repetitions);
        } else if (argc != 2) {
            return 2;
        } else if (mode == "ground" || mode == "volume") {
            routes(mode == "ground" ? Domain::ground : Domain::volume, 1);
        } else if (mode == "coverage") {
            coverage();
        } else if (mode == "resources") {
            resources();
        } else {
            return 2;
        }
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Long-distance corpus: %s\n", error.what());
        return 1;
    }
}
