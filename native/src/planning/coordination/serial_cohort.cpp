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
    std::pmr::vector<std::size_t> order_, rejected_;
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
        // N slots, K orders: prefix comparison/retirement and rejected-prefix
        // comparison cost O(N) per order, O(K*N) in total. At most three O(N)
        // index buffers are admitted once; no retained tree or per-order allocation.
        // Reuse requires the identical ordered prefix under one stable, explicitly
        // granted preparation source. A rejection is reusable only for that full
        // rejected prefix. Callback/geometry/forecast work and candidate reclamation
        // retain their own costs and cumulative credits. Cooperative F-signal
        // polling adds O((K+Q+C)*(1+F)) for Q preparations and C certificates.
        // This saves callback work,
        // not the factorial worst-case number of priority orderings.
        if (reuse_ && !rejected_.empty()
            && std::equal(rejected_.begin(), rejected_.end(), order_.begin()))
            return PathStatus::noPath;
        rejected_.clear();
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
                if (reuse_)
                    rejected_.assign(order_.begin(),
                                     order_.begin() + static_cast<std::ptrdiff_t>(slot + 1));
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
          order_(members, memory), rejected_(memory), candidates_(source, memory),
          reuse_(source.reusesPreparationPrefix()), callbackFailed_(callbackFailed) {
        std::iota(order_.begin(), order_.end(), std::size_t{});
        if (reuse_)
            rejected_.reserve(members);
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
