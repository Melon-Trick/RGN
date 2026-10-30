#include <rgn/framework/execution/cooperative_control.h>
#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/coordination/serial_cohort.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory_resource>
#include <numeric>
#include <span>
#include <vector>

namespace rgn::coordination_detail {
namespace {
class Operation {
    bool& busy_;

public:
    explicit Operation(bool& busy) : busy_(busy) {
        busy_ = true;
    }
    ~Operation() {
        busy_ = false;
    }
    Operation(const Operation&) = delete;
    Operation& operator=(const Operation&) = delete;
    Operation(Operation&&) = delete;
    Operation& operator=(Operation&&) = delete;
};
class Candidates {
    SerialCohortPreparation& source_;
    bool committed_{};

public:
    std::pmr::vector<std::size_t> prefix;
    Candidates(SerialCohortPreparation& source, std::pmr::memory_resource* memory)
        : source_(source), prefix(memory) {}
    Candidates(const Candidates&) = delete;
    Candidates& operator=(const Candidates&) = delete;
    Candidates(Candidates&&) = delete;
    Candidates& operator=(Candidates&&) = delete;
    ~Candidates() {
        if (!committed_)
            trim(0);
    }
    void trim(std::size_t count) noexcept {
        while (prefix.size() > count) {
            source_.discard(prefix.back());
            prefix.pop_back();
        }
    }
    void commit() noexcept {
        committed_ = true;
    }
};
bool increment(std::size_t& value, std::size_t amount = 1) noexcept {
    if (amount > std::numeric_limits<std::size_t>::max() - value)
        return false;
    value += amount;
    return true;
}
class Search {
    SerialCohortPreparation& source_;
    SerialCohortPreparationResult& result_;
    const std::size_t maximumOrders_;
    const std::chrono::steady_clock::time_point deadline_;
    const execution_detail::CancellationSignal primary_;
    std::pmr::vector<execution_detail::CancellationSignal> signals_;
    std::pmr::vector<std::size_t> order_;
    Candidates candidates_;
    const bool reuse_;
    bool& callbackFailed_;

    template <class Callback>
    PathStatus invoke(Callback&& callback) const {
        try {
            return callback();
        } catch (...) {
            callbackFailed_ = true;
            throw;
        }
    }

    PathStatus stopped() const noexcept {
        return query_detail::interruptionStatus({primary_.get(), signals_}, deadline_);
    }
    PathStatus check() const {
        auto status = stopped();
        if (status != PathStatus::success)
            return status;
        status = invoke([&] { return source_.sourceStatus(); });
        if (status == PathStatus::partial)
            status = PathStatus::invalidRequest;
        const auto after = stopped();
        return after == PathStatus::success ? status : after;
    }
    PathStatus prepareOrder() {
        const auto common =
            reuse_ ? static_cast<std::size_t>(std::ranges::mismatch(candidates_.prefix, order_).in1
                                              - candidates_.prefix.begin())
                   : 0;
        candidates_.trim(common);
        if (!increment(result_.reusedPrefixMembers, common))
            return PathStatus::budgetExceeded;
        // N slots, K visited orders: prefix comparison/retirement costs O(K*N).
        // Two O(N) index buffers are admitted once; no retained tree or per-order
        // allocation. Reuse requires the identical ordered prefix under one stable,
        // explicitly granted preparation source. Callback/geometry/forecast work
        // and candidate reclamation keep their costs and cumulative credits.
        // F-signal polling adds O((K+Q+C)*(1+F)) for Q preparations/C certificates.
        for (auto slot = common; slot < order_.size(); ++slot) {
            if (!increment(result_.candidates))
                return PathStatus::budgetExceeded;
            const auto status =
                invoke([&] { return source_.prepare(order_[slot], candidates_.prefix); });
            if (status == PathStatus::success)
                candidates_.prefix.push_back(order_[slot]);
            const auto guarded = check();
            if (guarded != PathStatus::success)
                return guarded;
            if (status == PathStatus::noPath) {
                if (reuse_) {
                    // R=slot+1 is a certified rejected ordered prefix; every
                    // permutation of its S=N-R unprepared suffix has the SAME
                    // feasibility by the port's explicit reuse contract. Put that
                    // suffix in descending order, so next_permutation visits the
                    // first lexicographic order outside this entire subtree.
                    // This skips S! proven redundant visits, not S! callbacks
                    // (the old cache already avoided those). Sort costs O(S log S)
                    // comparisons, O(log S) stack, no allocation/retained rejection
                    // vector; orchestration is O(K*N log N) worst case with two
                    // O(N) buffers, versus scanning each redundant permutation.
                    // Successful prefix ownership is unchanged until trim(); no
                    // candidate is published, refunded or retimed. Only a guarded
                    // ordinary noPath from a reusable port permits this pruning;
                    // resource/source/execution refusals and full certificates do
                    // not. Callbacks, allocation/reclamation and sorting-library
                    // constants are separate. The factorial worst case remains
                    // when failures occur only at complete orders. Regression and
                    // observed work: rested-routability-20261022 evidence.
                    std::ranges::sort(std::span(order_).subspan(slot + 1), std::greater{});
                }
                return status;
            }
            if (status != PathStatus::success)
                return status == PathStatus::partial ? PathStatus::invalidRequest : status;
        }
        return PathStatus::success;
    }
    PathStatus prepareAndCertify() {
        const auto prepared = prepareOrder();
        if (prepared != PathStatus::success)
            return prepared;
        ++result_.certificates;
        const auto certificate = invoke([&] { return source_.certify(order_); });
        const auto guarded = check();
        if (guarded != PathStatus::success)
            return guarded;
        return certificate == PathStatus::partial ? PathStatus::invalidRequest : certificate;
    }

public:
    Search(SerialCohortPreparation& source,
           SerialCohortPreparationResult& result,
           std::size_t members,
           std::size_t maximumOrders,
           const QueryControl& execution,
           std::pmr::memory_resource* memory,
           bool& callbackFailed)
        : source_(source), result_(result), maximumOrders_(maximumOrders),
          deadline_(execution.deadline), primary_(execution.cancellationFlag),
          signals_(execution.runtimeCancellationFlags.begin(),
                   execution.runtimeCancellationFlags.end(),
                   memory),
          order_(members, memory), candidates_(source, memory),
          reuse_(source.reusesPreparationPrefix()), callbackFailed_(callbackFailed) {
        std::iota(order_.begin(), order_.end(), std::size_t{});
        candidates_.prefix.reserve(members);
    }
    void run(std::span<std::size_t> output) {
        do {
            if (result_.orders == maximumOrders_) {
                result_.status = PathStatus::budgetExceeded;
                return;
            }
            ++result_.orders;
            result_.status = check();
            if (result_.status != PathStatus::success)
                return;
            result_.status = prepareAndCertify();
            if (result_.status == PathStatus::success) {
                result_.status = check();
                if (result_.status == PathStatus::success) {
                    std::ranges::copy(order_, output.begin());
                    candidates_.commit();
                }
                return;
            }
            if (result_.status != PathStatus::noPath)
                return;
            ++result_.rejectedOrders;
        } while (std::ranges::next_permutation(order_).found);
        result_.exhaustedOrderSpace = true;
    }
};
} // namespace
SerialCohortPreparationResult prepareSerialCohort(SerialCohortPreparation& source,
                                                  std::size_t members,
                                                  std::size_t maximumOrders,
                                                  std::span<std::size_t> output,
                                                  const QueryControl& execution) {
    SerialCohortPreparationResult result;
    if (source.busy_ || !members || !maximumOrders || output.size() < members || execution.observer
        || members > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max())
                         / sizeof(std::size_t))
        return result;
    result.status = query_detail::interruptionStatus(execution);
    if (result.status != PathStatus::success)
        return result;
    const Operation operation(source.busy_);
    bool callbackFailed{};
    try {
        foundation_detail::OwnedBudgetMemoryResource owner(execution.memoryBudget);
        // With no ledger, preserve ordinary allocation. A process-wide default PMR
        // resource is not an explicit preparation grant and could call foreign code
        // under an existing consumer lock. Budgeted calls still use their owned resource.
        auto* memory = owner.get() ? static_cast<std::pmr::memory_resource*>(owner.get())
                                   : std::pmr::new_delete_resource();
        Search search(source, result, members, maximumOrders, execution, memory, callbackFailed);
        search.run(output);
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        if (callbackFailed)
            throw;
        result.status = PathStatus::budgetExceeded;
    }
    return result;
}
} // namespace rgn::coordination_detail
