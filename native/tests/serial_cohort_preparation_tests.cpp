#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/serial_cohort.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn::motion_detail;
using namespace rgn::coordination_detail;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Member {
    Vec3 start, goal, current;
    float radius{};
    bool retained{};
    std::size_t calls{};
};
class GeometryPreparation final : public SerialCohortPreparation {
public:
    std::array<Member, 3> members;
    std::size_t generation{1}, discarded{};
    std::function<void(std::size_t)> onPrepare;
    std::function<PathStatus()> onCertify;
    bool reusable{true};
    explicit GeometryPreparation(std::array<std::size_t, 3> order = {0, 1, 2},
                                 float scale = 1,
                                 bool translated = false,
                                 bool otherPlane = false,
                                 bool reverse = false) {
        const std::array starts{Vec3{-2, 0, 0}, Vec3{0, 0, 0}, Vec3{3, 3, 0}};
        const std::array goals{Vec3{2, 0, 0}, Vec3{0, 2, 0}, Vec3{4, 3, 0}};
        const auto transform = [&](Vec3 point) {
            if (otherPlane)
                std::swap(point.y, point.z);
            point = point * scale;
            return translated ? point + Vec3{48, -24, 8} : point;
        };
        for (std::size_t i = 0; i < members.size(); ++i) {
            const auto index = order[i];
            const auto a = transform(starts[index]), b = transform(goals[index]);
            members[i] = {reverse ? b : a, reverse ? a : b, reverse ? b : a, .125F * scale};
        }
    }
    PathStatus sourceStatus() const override {
        return generation == 1 ? PathStatus::success : PathStatus::staleVolume;
    }
    bool reusesPreparationPrefix() const noexcept override {
        return reusable;
    }
    PathStatus certify(std::span<const std::size_t> order) override {
        require(order.size() == members.size()
                    && std::ranges::all_of(members,
                                           [](const Member& member) { return member.retained; }),
                "final certificate sees a complete private candidate cohort");
        return onCertify ? onCertify() : PathStatus::success;
    }
    PathStatus prepare(std::size_t member, std::span<const std::size_t> prefix) override {
        auto& selected = members[member];
        ++selected.calls;
        if (onPrepare)
            onPrepare(member);
        require(!selected.retained, "prepare cannot overwrite a retained candidate");
        for (std::size_t other = 0; other < members.size(); ++other) {
            if (other == member)
                continue;
            const auto& body = members[other];
            const bool before = std::ranges::find(prefix, other) != prefix.end();
            require(body.retained == before && body.current == (before ? body.goal : body.start),
                    "oracle observes exactly the retained ordered prefix");
            const StationarySphereChord chord(selected.start, selected.goal, {}, selected.radius);
            if (!chord.pair(body.current, {}, body.radius).narrowSeparated())
                return PathStatus::noPath;
        }
        selected.current = selected.goal;
        selected.retained = true;
        return PathStatus::success;
    }
    void discard(std::size_t member) noexcept override {
        auto& selected = members[member];
        selected.current = selected.start;
        selected.retained = false;
        ++discarded;
    }
    [[nodiscard]] bool empty() const {
        return std::ranges::all_of(members, [](const Member& member) {
            return !member.retained && member.current == member.start;
        });
    }
};
void geometryCase(std::array<std::size_t, 3> permutation,
                  float scale,
                  bool translated,
                  bool otherPlane,
                  bool reverse) {
    GeometryPreparation source(permutation, scale, translated, otherPlane, reverse);
    const auto initial = source.members;
    std::array<std::size_t, 4> output{99, 99, 99, 77};
    auto budget = std::make_shared<RetainedMemoryBudget>(4096);
    QueryControl control;
    control.memoryBudget = budget;
    const auto result = prepareSerialCohort(source, 3, 6, output, control);
    require(result.status == PathStatus::success && result.orders <= 6
                && result.candidates <= result.orders * 3,
            "geometry selects a complete conditional ordering within its grant");
    require(output.back() == 77 && budget->used() == 0,
            "output tail is untouched and scratch credit is returned");
    std::array<bool, 3> seen{};
    for (std::size_t i = 0; i < 3; ++i) {
        require(output[i] < 3 && !seen[output[i]], "output is a complete permutation");
        seen[output[i]] = true;
        require(source.members[i].retained && source.members[i].current == source.members[i].goal
                    && initial[i].start == source.members[i].start,
                "success retains candidates without changing physical initial inputs");
    }
}
void geometryOrders() {
    std::size_t cases{};
    for (const float scale : {.5F, 1.F, 4.F})
        for (const bool translated : {false, true})
            for (const bool otherPlane : {false, true})
                for (const bool reverse : {false, true}) {
                    std::array<std::size_t, 3> permutation{0, 1, 2};
                    do {
                        geometryCase(permutation, scale, translated, otherPlane, reverse);
                        ++cases;
                    } while (std::ranges::next_permutation(permutation).found);
                }
    std::cout << "serial_cohort_geometry_variants=" << cases << '\n';
}
void boundsAndReuse() {
    GeometryPreparation source({2, 0, 1});
    std::array<std::size_t, 3> output{99, 99, 99};
    const auto result = prepareSerialCohort(source, 3, 6, output, {});
    require(result.status == PathStatus::success && result.orders == 2
                && result.reusedPrefixMembers == 1 && source.members[0].calls == 1,
            "unchanged successful prefix is reused rather than re-prepared");
    GeometryPreparation limited;
    const auto before = output;
    const auto refusal = prepareSerialCohort(limited, 3, 1, output, {});
    require(refusal.status == PathStatus::budgetExceeded && !refusal.exhaustedOrderSpace
                && refusal.orders == 1 && limited.empty() && output == before,
            "order allowance exhaustion is not geometric noPath or a partial publication");
    GeometryPreparation impossible;
    impossible.members[1].goal = impossible.members[0].start;
    impossible.members[0].goal = impossible.members[1].start;
    const auto rejected = prepareSerialCohort(impossible, 3, 6, output, {});
    require(rejected.status == PathStatus::noPath && rejected.exhaustedOrderSpace
                && impossible.empty() && output == before
                && rejected.candidates < rejected.orders * 3,
            "rejected prefixes are reused; finite order exhaustion exposes no candidates");
}
class PrefixPreparation final : public SerialCohortPreparation {
public:
    std::vector<bool> retained;
    std::vector<std::size_t> forbidden;
    bool reusable{true}, rejectEveryFirst{};
    PathStatus rejection{PathStatus::noPath};
    std::size_t calls{}, certificates{};
    explicit PrefixPreparation(std::size_t count) : retained(count) {}
    bool reusesPreparationPrefix() const noexcept override {
        return reusable;
    }
    PathStatus sourceStatus() const override {
        return PathStatus::success;
    }
    bool rejects(std::size_t member, std::span<const std::size_t> prefix) const {
        return (rejectEveryFirst && prefix.empty())
               || (prefix.size() + 1 == forbidden.size() && member == forbidden.back()
                   && std::equal(prefix.begin(), prefix.end(), forbidden.begin()));
    }
    PathStatus prepare(std::size_t member, std::span<const std::size_t> prefix) override {
        ++calls;
        require(!retained[member], "pruned search never overwrites a candidate");
        for (std::size_t i = 0; i < retained.size(); ++i)
            require(retained[i] == (std::ranges::find(prefix, i) != prefix.end()),
                    "pruned search restores exactly its ordered retained prefix");
        if (rejects(member, prefix))
            return rejection;
        retained[member] = true;
        return PathStatus::success;
    }
    void discard(std::size_t member) noexcept override {
        retained[member] = false;
    }
    PathStatus certify(std::span<const std::size_t>) override {
        ++certificates;
        require(std::ranges::all_of(retained, [](bool value) { return value; }),
                "pruning cannot bypass a complete certificate");
        return PathStatus::success;
    }
    bool empty() const {
        return std::ranges::none_of(retained, [](bool value) { return value; });
    }
};
void rejectedSubtreePruning() {
    // The parent kernel consumes both orders on permutations beginning with 0;
    // this is a red witness for visiting a different first member under the SAME grant.
    for (const auto count : {4U, 8U, 64U}) {
        PrefixPreparation source(count);
        source.forbidden = {0};
        std::vector<std::size_t> output(count, 99);
        const auto result = prepareSerialCohort(source, count, 2, output, {});
        require(result.status == PathStatus::success && result.orders == 2
                    && result.candidates == count + 1 && output.front() == 1
                    && source.certificates == 1,
                "one certified bad first member skips its entire factorial suffix");
    }
    for (const auto count : {4U, 8U}) {
        PrefixPreparation source(count);
        source.rejectEveryFirst = true;
        std::vector<std::size_t> output(count, 99);
        const auto result = prepareSerialCohort(source, count, count, output, {});
        require(result.status == PathStatus::noPath && result.exhaustedOrderSpace
                    && result.orders == count && result.candidates == count && source.empty()
                    && std::ranges::all_of(output, [](auto value) { return value == 99; }),
                "complete pruned coverage is exhaustion, without partial output or retained work");
    }
    for (const auto status : {PathStatus::noPath,
                              PathStatus::budgetExceeded,
                              PathStatus::cancelled,
                              PathStatus::timedOut,
                              PathStatus::staleVolume,
                              PathStatus::invalidRequest}) {
        PrefixPreparation source(8);
        source.forbidden = {0};
        source.reusable = false;
        source.rejection = status;
        std::array<std::size_t, 8> output{};
        const auto result = prepareSerialCohort(source, 8, 2, output, {});
        require(result.status
                        == (status == PathStatus::noPath ? PathStatus::budgetExceeded : status)
                    && result.orders == (status == PathStatus::noPath ? 2U : 1U)
                    && source.calls == result.orders && source.empty(),
                "nonreusable sources keep fresh permutations and resource/execution refusals stay "
                "final");
    }
    std::size_t cases{};
    for (std::size_t count = 2; count <= 6; ++count) {
        std::vector<std::size_t> forbidden(count);
        for (std::size_t i = 0; i < count; ++i)
            forbidden[i] = i;
        do {
            for (std::size_t depth = 1; depth <= count; ++depth) {
                PrefixPreparation source(count);
                source.forbidden.assign(forbidden.begin(),
                                        forbidden.begin() + static_cast<std::ptrdiff_t>(depth));
                std::vector<std::size_t> expected(count), output(count, 99);
                for (std::size_t i = 0; i < count; ++i)
                    expected[i] = i;
                // Independent exhaustive oracle: never calls the pruning implementation.
                while (
                    std::equal(source.forbidden.begin(), source.forbidden.end(), expected.begin()))
                    require(std::ranges::next_permutation(expected).found,
                            "one forbidden prefix leaves a feasible ordering");
                const auto result = prepareSerialCohort(source, count, 720, output, {});
                require(result.status == PathStatus::success && output == expected
                            && source.certificates == 1,
                        "all prefix depths and input orders preserve the first feasible "
                        "lexicographic order");
                ++cases;
            }
        } while (std::ranges::next_permutation(forbidden).found);
    }
    std::cout << "serial_cohort_exhaustive_pruning_cases=" << cases << '\n';
}
void certificatesAndFreshOrders() {
    GeometryPreparation fresh({2, 0, 1});
    fresh.reusable = false;
    std::array<std::size_t, 3> output{99, 99, 99};
    const auto result = prepareSerialCohort(fresh, 3, 6, output, {});
    require(result.status == PathStatus::success && result.orders == 2
                && fresh.members[0].calls == 2 && result.reusedPrefixMembers == 0,
            "non-reusable preparation preserves fresh-order callback semantics");
    GeometryPreparation conditional({2, 0, 1});
    std::size_t certificates{};
    conditional.onCertify = [&] {
        return ++certificates == 1 ? PathStatus::noPath : PathStatus::success;
    };
    const auto complete = prepareSerialCohort(conditional, 3, 6, output, {});
    require(complete.status == PathStatus::success && complete.certificates == 2
                && certificates == 2 && complete.orders > 2,
            "individually prepared candidates cannot bypass the collective certificate");
    for (const auto status :
         {PathStatus::invalidRequest, PathStatus::budgetExceeded, PathStatus::cancelled}) {
        GeometryPreparation rejected({2, 0, 1});
        rejected.onCertify = [=] { return status; };
        const auto before = output;
        const auto refusal = prepareSerialCohort(rejected, 3, 6, output, {});
        require(refusal.status == status && refusal.certificates == 1 && rejected.empty()
                    && output == before,
                "a typed certificate refusal is final and retires all private candidates");
    }
}
void interruptionAndMutation() {
    for (const auto status :
         {PathStatus::cancelled, PathStatus::timedOut, PathStatus::staleVolume}) {
        GeometryPreparation source({2, 0, 1});
        auto flag = std::make_shared<std::atomic_bool>(false);
        QueryControl control;
        control.cancellationFlag = flag;
        if (status == PathStatus::timedOut)
            control.deadline = std::chrono::steady_clock::now() - std::chrono::seconds(1);
        else
            source.onPrepare = [&](std::size_t) {
                if (status == PathStatus::cancelled) {
                    flag->store(true);
                    control.cancellationFlag.reset();
                } else
                    ++source.generation;
            };
        std::array<std::size_t, 3> output{99, 99, 99};
        const auto before = output;
        const auto result = prepareSerialCohort(source, 3, 6, output, control);
        require(result.status == status && source.empty() && output == before,
                "interruption/source mutation rolls back even a newly successful prefix");
    }
    GeometryPreparation frozen;
    QueryControl control;
    frozen.onPrepare = [&](std::size_t) {
        control.deadline = std::chrono::steady_clock::now() - std::chrono::seconds(1);
        control.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    };
    std::array<std::size_t, 3> output{};
    require(prepareSerialCohort(frozen, 3, 6, output, control).status == PathStatus::success,
            "callbacks cannot replace the captured control grant");
}
void resourceAndException() {
    GeometryPreparation source;
    auto budget = std::make_shared<RetainedMemoryBudget>(1);
    QueryControl control;
    control.memoryBudget = budget;
    std::array<std::size_t, 3> output{99, 99, 99};
    const auto before = output;
    require(prepareSerialCohort(source, 3, 6, output, control).status == PathStatus::budgetExceeded
                && budget->used() == 0 && source.members[0].calls == 0 && output == before,
            "scratch is admitted before the first preparation callback");
    GeometryPreparation throwing({2, 0, 1});
    throwing.onPrepare = [](std::size_t member) {
        if (member == 1)
            throw 7;
    };
    bool propagated{};
    try {
        static_cast<void>(prepareSerialCohort(throwing, 3, 6, output, {}));
    } catch (int) {
        propagated = true;
    }
    require(propagated && throwing.empty() && throwing.discarded == 1 && output == before,
            "foreign exceptions propagate after retiring all retained prefixes");
    GeometryPreparation typed({2, 0, 1});
    typed.onPrepare = [](std::size_t member) {
        if (member == 1)
            throw foundation_detail::MemoryBudgetExceeded{};
    };
    bool typedPropagated{};
    try {
        static_cast<void>(prepareSerialCohort(typed, 3, 6, output, {}));
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        typedPropagated = true;
    }
    require(typedPropagated && typed.empty() && output == before,
            "callback exception types are not reclassified as orchestration admission failures");
    for (const auto status :
         {PathStatus::budgetExceeded, PathStatus::invalidRequest, PathStatus::partial}) {
        class Refusing final : public SerialCohortPreparation {
        public:
            PathStatus refusal;
            std::size_t calls{};
            explicit Refusing(PathStatus value) : refusal(value) {}
            PathStatus sourceStatus() const override {
                return PathStatus::success;
            }
            bool reusesPreparationPrefix() const noexcept override {
                return false;
            }
            PathStatus certify(std::span<const std::size_t>) override {
                return PathStatus::success;
            }
            PathStatus prepare(std::size_t, std::span<const std::size_t>) override {
                ++calls;
                return refusal;
            }
            void discard(std::size_t) noexcept override {}
        } refusing(status);
        const auto result = prepareSerialCohort(refusing, 3, 6, output, {});
        const auto expected = status == PathStatus::partial ? PathStatus::invalidRequest : status;
        require(result.status == expected && refusing.calls == 1 && output == before,
                "only noPath authorizes another ordering");
    }
}
void unbudgetedAllocationOwnership() {
    class RefusingResource final : public std::pmr::memory_resource {
        void* do_allocate(std::size_t, std::size_t) override {
            ++calls;
            throw 37;
        }
        void do_deallocate(void*, std::size_t, std::size_t) override {}
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
            return this == &other;
        }

    public:
        std::size_t calls{};
    } foreign;
    class RestoreDefault final {
        std::pmr::memory_resource* original_;

    public:
        explicit RestoreDefault(std::pmr::memory_resource& replacement)
            : original_(std::pmr::set_default_resource(&replacement)) {}
        ~RestoreDefault() {
            std::pmr::set_default_resource(original_);
        }
        RestoreDefault(const RestoreDefault&) = delete;
        RestoreDefault& operator=(const RestoreDefault&) = delete;
        RestoreDefault(RestoreDefault&&) = delete;
        RestoreDefault& operator=(RestoreDefault&&) = delete;
    };
    GeometryPreparation source({2, 0, 1});
    std::array<std::size_t, 3> output{99, 99, 99};
    PathStatus status{PathStatus::invalidRequest};
    bool intercepted{};
    {
        const RestoreDefault restore(foreign);
        try {
            status = prepareSerialCohort(source, 3, 6, output, {}).status;
        } catch (int) {
            intercepted = true;
        }
    }
    require(!intercepted && foreign.calls == 0 && status == PathStatus::success,
            "omitted ledger uses ordinary allocation, never an arbitrary default PMR callback");
}
void malformedAndReentrant() {
    GeometryPreparation source;
    std::array<std::size_t, 3> output{99, 99, 99};
    const auto before = output;
    require(prepareSerialCohort(source, 0, 6, output, {}).status == PathStatus::invalidRequest
                && prepareSerialCohort(source, 3, 0, output, {}).status
                       == PathStatus::invalidRequest
                && prepareSerialCohort(source, 3, 6, std::span(output).first(2), {}).status
                       == PathStatus::invalidRequest
                && source.members[0].calls == 0 && output == before,
            "malformed shapes and absent grant do no preparation work");
    bool entered{};
    source.onPrepare = [&](std::size_t) {
        if (!entered) {
            entered = true;
            std::array<std::size_t, 3> nested{77, 77, 77};
            const auto result = prepareSerialCohort(source, 3, 6, nested, {});
            require(result.status == PathStatus::invalidRequest && result.orders == 0
                        && nested == std::array<std::size_t, 3>{77, 77, 77},
                    "reentrant preparation cannot retire or publish the outer prefix");
        }
    };
    require(prepareSerialCohort(source, 3, 6, output, {}).status == PathStatus::success && entered,
            "outer preparation survives rejected reentrancy");
}
} // namespace
int main() {
    try {
        geometryOrders();
        boundsAndReuse();
        rejectedSubtreePruning();
        certificatesAndFreshOrders();
        interruptionAndMutation();
        resourceAndException();
        unbudgetedAllocationOwnership();
        malformedAndReentrant();
        std::cout << "serial_cohort_contract_categories=5\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
