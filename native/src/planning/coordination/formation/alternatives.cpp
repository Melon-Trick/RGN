#include <beyond_the_stars/navigation/foundation/distance.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/planning/coordination/formation_alternatives.h>
#include <beyond_the_stars/planning/coordination/formation_layout.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <new>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>

namespace beyond_the_stars::formation_detail {
using Failure = query_detail::QueryFailure;
namespace {
constexpr double infinity = std::numeric_limits<double>::infinity();
}
Alternatives::Alternatives(std::span<const NavigationFormationAgent> agents,
                           NavigationTransform frame,
                           NavigationFormationSettings settings,
                           std::span<const NavigationFormationSlot> slots,
                           std::span<const double> costs)
    : agents_(agents.begin(), agents.end()), frame_(frame), settings_(settings),
      slots_(slots.begin(), slots.end()), costs_(costs.begin(), costs.end()) {}
bool Alternatives::later(const Partition& first, const Partition& second) noexcept {
    return first.result.totalCost != second.result.totalCost
               ? first.result.totalCost > second.result.totalCost
               : first.order > second.order;
}
void Alternatives::check(const QueryControl& control, std::size_t count) {
    const auto status = query_detail::interruptionStatus(control);
    if (status != PathStatus::success)
        throw Failure{status};
    if (count > settings_.maximumEvaluations - evaluations_)
        throw Failure{PathStatus::budgetExceeded};
    evaluations_ += count;
}
void Alternatives::identify(Partition& partition) {
    partition.solution.resize(agents_.size());
    for (std::size_t i = 0; i < agents_.size(); ++i) {
        const auto slot = std::ranges::find(
            slots_, partition.result.assignments[i].slot, &NavigationFormationSlot::id);
        if (slot == slots_.end())
            throw Failure{PathStatus::invalidRequest};
        partition.solution[i] = static_cast<std::size_t>(slot - slots_.begin());
    }
}
void Alternatives::initialize(const QueryControl& control) {
    if (settings_.shape != NavigationFormationShape::custom) {
        if (evaluations_ == settings_.maximumEvaluations)
            throw Failure{PathStatus::budgetExceeded};
        float radius{};
        for (const auto& agent : agents_)
            radius = std::max(radius, agent.radius);
        auto config = settings_;
        config.maximumEvaluations -= evaluations_;
        const auto generated =
            generateFormationLayout(agents_.size(), radius, frame_, config, control);
        evaluations_ += generated.evaluations;
        if (generated.status != PathStatus::success)
            throw Failure{generated.status};
        slots_ = generated.slots;
    }
    check(control, agents_.size() * slots_.size());
    if (costs_.empty()) {
        costs_.reserve(agents_.size() * slots_.size());
        for (const auto& agent : agents_)
            for (const auto& slot : slots_)
                costs_.push_back(geometry_detail::distanceDouble(agent.position, slot.position)
                                 / static_cast<double>(agent.maximumSpeed));
    }
    rows_.resize(agents_.size());
    std::iota(rows_.begin(), rows_.end(), std::size_t{});
    std::ranges::sort(rows_, [&](auto a, auto b) { return agents_[a].id < agents_[b].id; });
    identify(*previous_);
    initialized_ = true;
}
void Alternatives::solve(Partition partition, const QueryControl& control) {
    check(control, costs_.size());
    scratch_ = costs_;
    for (const auto& [row, column] : partition.excluded)
        scratch_[row * slots_.size() + column] = infinity;
    for (std::size_t i = 0; i < partition.fixed.size(); ++i) {
        const auto row = rows_[i];
        for (std::size_t column = 0; column < slots_.size(); ++column)
            if (column != partition.fixed[i])
                scratch_[row * slots_.size() + column] = infinity;
    }
    auto config = settings_;
    config.layout(NavigationFormationShape::custom);
    if (evaluations_ == config.maximumEvaluations)
        throw Failure{PathStatus::budgetExceeded};
    config.maximumEvaluations -= evaluations_;
    partition.result = place(agents_, frame_, config, slots_, scratch_, control);
    evaluations_ += partition.result.evaluations;
    if (partition.result.status == PathStatus::noPath)
        return;
    if (partition.result.status != PathStatus::success)
        throw Failure{partition.result.status};
    identify(partition);
    partition.order = sequence_++;
    frontier_.push_back(std::move(partition));
    std::push_heap(frontier_.begin(), frontier_.end(), later);
}
void Alternatives::split(const QueryControl& control) {
    // Fix the preceding choices and exclude this choice. Children are disjoint and
    // cover the parent minus its emitted matching, also for rectangular matrices.
    const auto parent = std::move(*previous_);
    previous_.reset();
    for (std::size_t i = parent.fixed.size(); i < agents_.size(); ++i) {
        check(control);
        Partition child;
        child.excluded = parent.excluded;
        child.excluded.emplace_back(rows_[i], parent.solution[rows_[i]]);
        child.fixed.reserve(i);
        for (std::size_t j = 0; j < i; ++j)
            child.fixed.push_back(parent.solution[rows_[j]]);
        solve(std::move(child), control);
    }
}
NavigationFormationResult Alternatives::next(const QueryControl& control) {
    if (terminal_)
        return output_;
    try {
        check(control, 0);
        if (!emitted_) {
            auto result = place(agents_, frame_, settings_, slots_, costs_, control);
            evaluations_ = result.evaluations;
            output_ = result;
            if (result.status != PathStatus::success)
                throw Failure{result.status};
            previous_ = Partition{};
            previous_->result = std::move(result);
        } else {
            if (emitted_ >= settings_.maximumAssignments)
                throw Failure{PathStatus::budgetExceeded};
            if (!initialized_)
                initialize(control);
            split(control);
            if (frontier_.empty())
                throw Failure{PathStatus::noPath};
            std::pop_heap(frontier_.begin(), frontier_.end(), later);
            previous_ = std::move(frontier_.back());
            frontier_.pop_back();
            const auto shape = output_.shape;
            const auto columns = output_.columns;
            const auto narrowed = output_.narrowed;
            output_ = previous_->result;
            output_.shape = shape;
            output_.columns = columns;
            output_.narrowed = narrowed;
        }
        ++emitted_;
        output_.evaluations = evaluations_;
        // Copying a successful public result allocates too. Keep that publication inside
        // the failure boundary; a refused copy terminates without exposing old assignments.
        return output_;
    } catch (const Failure& failure) {
        output_.status = failure.status;
        terminal_ = true;
    } catch (const std::bad_alloc&) {
        output_.status = PathStatus::budgetExceeded;
        terminal_ = true;
    } catch (const std::length_error&) {
        output_.status = PathStatus::budgetExceeded;
        terminal_ = true;
    }
    output_.evaluations = evaluations_;
    if (terminal_) {
        output_.assignments.clear();
        output_.totalCost = 0;
        frontier_.clear();
        previous_.reset();
    }
    return output_;
}
} // namespace beyond_the_stars::formation_detail
