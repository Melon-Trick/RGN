// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "search_probe_codec.h"
#include <rgn/planning/search_registry.h>
#include <atomic>
#include <limits>
#include <new>
#include <type_traits>

namespace {
static_assert(std::is_same_v<decltype(rgn::SearchState::value), std::uint64_t>);
constexpr rgn::SearchState goal{std::numeric_limits<std::uint64_t>::max()};
constexpr rgn::SourceRevision fixtureRevision{71, 1};

// This fixture supplies one discrete edge. The registered factory still
// constructs and advances the same native query as any other registry client.
class Space final : public rgn::SearchSpace {
public:
    rgn::SourceRevision revision() const noexcept override {
        return fixtureRevision;
    }

    rgn::SearchEvaluation evaluate(rgn::SearchState state, rgn::WorkContext&) override {
        return {rgn::SearchSourceStatus::ready, state == goal, 0};
    }

    rgn::SearchSourceStatus
    expand(rgn::SearchState state, rgn::SearchTransitionSink& output, rgn::WorkContext&) override {
        if (state.value == 0)
            output.offer({goal, {goal.value - 1}, 2, 0});
        return rgn::SearchSourceStatus::ready;
    }
};

class FactoryScope final {
public:
    explicit FactoryScope(rgn::WorkBudget& work) noexcept : work_(work), token_(nextToken()) {
        activeScope = this;
    }
    ~FactoryScope() {
        activeScope = nullptr;
    }
    FactoryScope(const FactoryScope&) = delete;
    FactoryScope& operator=(const FactoryScope&) = delete;

    [[nodiscard]] RgnSearchProbeScope token() const noexcept {
        return token_;
    }
    [[nodiscard]] static bool active() noexcept {
        return activeScope != nullptr;
    }
    [[nodiscard]] static bool available(RgnSearchProbeScope token,
                                        std::uint64_t* remaining) noexcept {
        if (!activeScope || token == 0 || activeScope->token_ != token || !remaining)
            return false;
        *remaining = activeScope->work_.limit() - activeScope->work_.used();
        return true;
    }

private:
    static RgnSearchProbeScope nextToken() noexcept {
        auto token = nextScope.load(std::memory_order_relaxed);
        const auto maximum = std::numeric_limits<RgnSearchProbeScope>::max();
        while (token != maximum) {
            if (nextScope.compare_exchange_weak(token, token + 1, std::memory_order_relaxed))
                return token;
        }
        return 0;
    }

    inline static std::atomic<RgnSearchProbeScope> nextScope{1};
    inline static thread_local FactoryScope* activeScope{};
    rgn::WorkBudget& work_;
    const RgnSearchProbeScope token_;
};

using HostState = std::unique_ptr<void, RgnSearchProbeRetire>;

rgn::SearchStatus failure(rgn::SearchCreationStatus status) noexcept {
    switch (status) {
        case rgn::SearchCreationStatus::callbackFailure:
            return rgn::SearchStatus::callbackFailure;
        case rgn::SearchCreationStatus::allocationFailure:
            return rgn::SearchStatus::allocationFailure;
        default:
            return rgn::SearchStatus::invalidSource;
    }
}
}

struct RgnSearchProbe {
    HostState state;
    Space source;
    rgn::WorkBudget work;
    std::unique_ptr<rgn::SearchQuery> query;

    RgnSearchProbe(HostState state, std::uint64_t credits)
        : state(std::move(state)), work(credits) {}
};

RgnSearchProbeOpened
rgnSearchProbeOpen(RgnSearchProbeHost host, RgnSearchProbeLimits limits, std::uint64_t credits) {
    if (!host.retire)
        return {rgnSearchProbeInvalidSource, nullptr};
    HostState state(host.state, host.retire);
    if (!host.create || !state || FactoryScope::active())
        return {rgnSearchProbeInvalidSource, nullptr};
    try {
        auto probe = std::make_unique<RgnSearchProbe>(std::move(state), credits);
        // Charge one native credit before the synchronous host call. The
        // selected query subsequently spends from this same cumulative grant.
        if (!probe->work.consume(1))
            return {rgnSearchProbeWorkLimit, nullptr};
        rgn::SearchRegistry registry;
        auto create = [&](rgn::SearchSpace& source,
                          rgn::SearchState initial,
                          rgn::WorkBudget& work,
                          rgn::SearchLimits bounds,
                          std::pmr::memory_resource& memory) -> std::unique_ptr<rgn::SearchQuery> {
            const auto choice = [&]() {
                FactoryScope scope(work);
                if (scope.token() == 0)
                    return static_cast<RgnSearchProbeChoice>(rgnSearchProbeReject);
                return host.create(
                    probe->state.get(), scope.token(), initial.value, search_probe::encode(bounds));
            }();
            if (choice != rgnSearchProbeUseAStar && choice != rgnSearchProbeUseDijkstra)
                throw rgn::SearchCreationStatus::callbackFailure;
            const auto key = choice == rgnSearchProbeUseAStar ? rgn::searchAlgorithms::aStar
                                                              : rgn::searchAlgorithms::dijkstra;
            auto delegated = registry.create(key, source, initial, work, bounds, memory);
            if (delegated.status == rgn::SearchCreationStatus::allocationFailure)
                throw std::bad_alloc();
            return std::move(delegated.query);
        };
        if (!registry.add("probe.host", create))
            return {rgnSearchProbeInvalidSource, nullptr};
        auto result = registry.create("probe.host",
                                      probe->source,
                                      {0},
                                      probe->work,
                                      search_probe::decode(limits),
                                      *std::pmr::new_delete_resource());
        if (!result.query)
            return {search_probe::encode(failure(result.status)), nullptr};
        const auto status = search_probe::encode(result.query->report().status);
        probe->query = std::move(result.query);
        return {status, probe.release()};
    } catch (const std::bad_alloc&) {
        return {rgnSearchProbeAllocationFailure, nullptr};
    } catch (...) {
        return {rgnSearchProbeCallbackFailure, nullptr};
    }
}

bool rgnSearchProbeAvailable(RgnSearchProbeScope scope, std::uint64_t* remaining) {
    return FactoryScope::available(scope, remaining);
}

RgnSearchProbeReport rgnSearchProbeAdvance(RgnSearchProbe* probe, std::uint64_t maximumExpansions) {
    try {
        return search_probe::encode(probe->query->advance(maximumExpansions));
    } catch (const std::bad_alloc&) {
        return search_probe::encode(
            rgn::SearchReport{fixtureRevision, rgn::SearchStatus::allocationFailure});
    } catch (...) {
        return search_probe::encode(
            rgn::SearchReport{fixtureRevision, rgn::SearchStatus::callbackFailure});
    }
}

void rgnSearchProbeRelease(RgnSearchProbe* probe) {
    delete probe;
}
