#include <beyond_the_stars/navigation/foundation/distance.h>
#include <beyond_the_stars/planning/coordination/formation_alternatives.h>
#include <beyond_the_stars/planning/coordination/formation_layout.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/core/one_shot_query.h>
#include <beyond_the_stars/planning/core/query_failure.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars {
namespace {
constexpr double infinity = std::numeric_limits<double>::infinity();
using Failure = query_detail::QueryFailure;
using geometry_detail::distanceDouble;
class Placement {
public:
    Placement(std::span<const NavigationFormationAgent> input,
              const NavigationFormationSettings& settings,
              const QueryControl& control,
              NavigationFormationResult& result)
        : agents(input), config(settings), execution(control), output(result) {}
    void check() {
        formation_detail::check(config, execution, output);
    }
    void validate(const NavigationTransform& frame,
                  std::span<const NavigationFormationSlot> supplied,
                  std::span<const double> costs) {
        if (!frame.valid() || !config.valid() || agents.empty())
            throw Failure{PathStatus::invalidRequest};
        if (agents.size() > config.maximumAgents || supplied.size() > config.maximumSlots)
            throw Failure{PathStatus::budgetExceeded};
        for (const auto& agent : agents) {
            check();
            if (!agent.valid())
                throw Failure{PathStatus::invalidRequest};
            bodyRadius = std::max(bodyRadius, agent.radius);
        }
        if (config.shape == NavigationFormationShape::custom) {
            slots = supplied;
        } else {
            if (!supplied.empty())
                throw Failure{PathStatus::invalidRequest};
            generate(frame);
            slots = generated;
        }
        if (slots.size() < agents.size())
            throw Failure{PathStatus::noPath};
        if (slots.size() > config.maximumSlots)
            throw Failure{PathStatus::budgetExceeded};
        if (slots.size() > std::numeric_limits<std::size_t>::max() / agents.size())
            throw Failure{PathStatus::budgetExceeded};
        if (!costs.empty() && costs.size() != slots.size() * agents.size())
            throw Failure{PathStatus::invalidRequest};
        for (const double cost : costs) {
            check();
            if (std::isnan(cost) || cost < 0)
                throw Failure{PathStatus::invalidRequest};
        }
        for (const auto& slot : slots) {
            check();
            if (!slot.valid())
                throw Failure{PathStatus::invalidRequest};
        }
        // Candidate capacity spheres must be disjoint. Then any eligible matching
        // preserves body separation at the targets; routing remains a separate problem.
        for (std::size_t i = 0; i < slots.size(); ++i)
            for (std::size_t j = i + 1; j < slots.size(); ++j) {
                check();
                if (distanceDouble(slots[i].position, slots[j].position)
                    <= double(slots[i].clearance) + double(slots[j].clearance))
                    throw Failure{PathStatus::invalidRequest};
            }
        rows.resize(agents.size());
        columns.resize(slots.size());
        std::iota(rows.begin(), rows.end(), std::size_t{0});
        std::iota(columns.begin(), columns.end(), std::size_t{0});
        std::sort(
            rows.begin(), rows.end(), [&](auto a, auto b) { return agents[a].id < agents[b].id; });
        std::sort(columns.begin(), columns.end(), [&](auto a, auto b) {
            return slots[a].id < slots[b].id;
        });
        for (std::size_t i = 1; i < rows.size(); ++i)
            if (agents[rows[i - 1]].id == agents[rows[i]].id)
                throw Failure{PathStatus::invalidRequest};
        for (std::size_t i = 1; i < columns.size(); ++i)
            if (slots[columns[i - 1]].id == slots[columns[i]].id)
                throw Failure{PathStatus::invalidRequest};
        matrix = costs;
    }
    void generate(const NavigationTransform& frame) {
        generated = formation_detail::generateLayout(
            agents.size(), bodyRadius, frame, config, execution, output);
    }
    double cost(std::size_t row, std::size_t column) {
        check();
        const auto r = rows[row], c = columns[column];
        if (agents[r].radius > slots[c].clearance)
            return infinity;
        const double base = matrix.empty() ? distanceDouble(agents[r].position, slots[c].position)
                                                 / double(agents[r].maximumSpeed)
                                           : matrix[r * slots.size() + c];
        const double result = base
                              + (agents[r].previousSlot && agents[r].previousSlot != slots[c].id
                                     ? config.switchPenalty
                                     : 0);
        if (!std::isfinite(result) && std::isfinite(base))
            throw Failure{PathStatus::invalidRequest};
        return result;
    }
    void assign() {
        const auto n = rows.size(), m = columns.size();
        std::vector<double> u(n + 1), v(m + 1), minimum(m + 1);
        std::vector<std::size_t> owner(m + 1), previous(m + 1);
        std::vector<bool> used(m + 1);
        for (std::size_t i = 1; i <= n; ++i) {
            check();
            owner[0] = i;
            std::fill(minimum.begin(), minimum.end(), infinity);
            std::fill(used.begin(), used.end(), false);
            std::size_t current{};
            do {
                used[current] = true;
                const auto row = owner[current];
                double delta = infinity;
                std::size_t next{};
                for (std::size_t j = 1; j <= m; ++j)
                    if (!used[j]) {
                        const double reduced = cost(row - 1, j - 1) - u[row] - v[j];
                        if (reduced < minimum[j]) {
                            minimum[j] = reduced;
                            previous[j] = current;
                        }
                        if (minimum[j] < delta) {
                            delta = minimum[j];
                            next = j;
                        }
                    }
                if (!std::isfinite(delta))
                    throw Failure{PathStatus::noPath};
                for (std::size_t j = 0; j <= m; ++j) {
                    check();
                    if (used[j]) {
                        u[owner[j]] += delta;
                        v[j] -= delta;
                        if (!std::isfinite(u[owner[j]]) || !std::isfinite(v[j]))
                            throw Failure{PathStatus::invalidRequest};
                    } else
                        minimum[j] -= delta;
                }
                current = next;
            } while (owner[current] != 0);
            do {
                const auto next = previous[current];
                owner[current] = owner[next];
                current = next;
            } while (current);
        }
        output.assignments.resize(n);
        for (std::size_t j = 1; j <= m; ++j)
            if (owner[j]) {
                const auto row = owner[j] - 1;
                const auto r = rows[row], c = columns[j - 1];
                const double value = cost(row, j - 1);
                output.assignments[r] = {agents[r].id, slots[c].id, slots[c].position, value};
                output.totalCost += value;
            }
        if (!std::isfinite(output.totalCost))
            throw Failure{PathStatus::invalidRequest};
        check();
        output.status = PathStatus::success;
    }
    std::span<const NavigationFormationAgent> agents;
    const NavigationFormationSettings& config;
    const QueryControl& execution;
    NavigationFormationResult& output;
    float bodyRadius{};
    std::vector<NavigationFormationSlot> generated;
    std::span<const NavigationFormationSlot> slots;
    std::span<const double> matrix;
    std::vector<std::size_t> rows, columns;
};
} // namespace
NavigationFormationResult formation_detail::place(std::span<const NavigationFormationAgent> agents,
                                                  const NavigationTransform& frame,
                                                  const NavigationFormationSettings& config,
                                                  std::span<const NavigationFormationSlot> slots,
                                                  std::span<const double> costs,
                                                  const QueryControl& control) {
    NavigationFormationResult result;
    result.shape = config.shape;
    try {
        Placement placement(agents, config, control, result);
        placement.validate(frame, slots, costs);
        placement.assign();
    } catch (const Failure& failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        result.status = PathStatus::budgetExceeded;
    }
    if (result.status != PathStatus::success) {
        result.assignments.clear();
        result.totalCost = 0;
    }
    return result;
}

bool NavigationFormationSettings::valid() const noexcept {
    return maximumAgents > 0 && maximumSlots > 0 && maximumEvaluations > 0 && maximumAssignments > 0
           && columns > 0 && maximumSlots < std::numeric_limits<std::size_t>::max()
           && maximumAgents <= std::numeric_limits<std::size_t>::max() / maximumSlots
           && shape <= NavigationFormationShape::custom && std::isfinite(spacing) && spacing > 0
           && std::isfinite(corridorWidth) && corridorWidth >= 0 && std::isfinite(clearanceMargin)
           && clearanceMargin >= 0 && std::isfinite(switchPenalty) && switchPenalty >= 0;
}
struct NavigationFormation::Impl {
    NavigationFormationSettings settings;
    NavigationTransform frame;
    std::vector<NavigationFormationAgent> agents;
    std::vector<NavigationFormationSlot> slots;
    std::vector<double> costs;
    query_detail::OneShotQuery execution;
    NavigationFormationResult output;
    std::unique_ptr<formation_detail::Alternatives> alternatives;
    QueryControl control;
};
NavigationFormation::NavigationFormation(NavigationFormationSettings settings)
    : impl_(std::make_unique<Impl>()) {
    if (!settings.valid())
        throw std::invalid_argument("invalid formation settings");
    impl_->settings = settings;
}
NavigationFormation::~NavigationFormation() = default;
bool NavigationFormation::frame(NavigationTransform value) {
    if (impl_->execution.started() || !value.valid())
        return false;
    impl_->frame = value;
    return true;
}
bool NavigationFormation::add(NavigationFormationAgent value) {
    if (impl_->execution.started() || !value.valid()
        || impl_->agents.size() >= impl_->settings.maximumAgents
        || std::any_of(impl_->agents.begin(), impl_->agents.end(), [&](const auto& a) {
               return a.id == value.id;
           }))
        return false;
    impl_->agents.push_back(value);
    return true;
}
bool NavigationFormation::slots(std::span<const NavigationFormationSlot> values) {
    if (impl_->execution.started() || values.size() > impl_->settings.maximumSlots
        || (!values.empty() && impl_->settings.shape != NavigationFormationShape::custom)
        || std::any_of(
            values.begin(), values.end(), [](const auto& slot) { return !slot.valid(); }))
        return false;
    std::vector<NavigationFormationSlot> replacement(values.begin(), values.end());
    impl_->slots.swap(replacement);
    return true;
}
bool NavigationFormation::costs(std::span<const double> values) {
    if (impl_->execution.started()
        || values.size() > impl_->settings.maximumAgents * impl_->settings.maximumSlots
        || std::any_of(
            values.begin(), values.end(), [](double cost) { return std::isnan(cost) || cost < 0; }))
        return false;
    std::vector<double> replacement(values.begin(), values.end());
    impl_->costs.swap(replacement);
    return true;
}
bool NavigationFormation::execute(double timeoutSeconds) {
    return impl_->execution.execute(timeoutSeconds, [&](const QueryControl& control) {
        impl_->control = control;
        try {
            impl_->alternatives = std::make_unique<formation_detail::Alternatives>(
                impl_->agents, impl_->frame, impl_->settings, impl_->slots, impl_->costs);
            impl_->output = impl_->alternatives->next(control);
        } catch (const std::bad_alloc&) {
            impl_->output.shape = impl_->settings.shape;
            impl_->output.status = PathStatus::budgetExceeded;
        } catch (const std::length_error&) {
            impl_->output.shape = impl_->settings.shape;
            impl_->output.status = PathStatus::budgetExceeded;
        }
    });
}
bool NavigationFormation::next() {
    if (!impl_->execution.completed() || impl_->output.status != PathStatus::success)
        return false;
    impl_->output = impl_->alternatives->next(impl_->control);
    return true;
}
void NavigationFormation::cancel() noexcept {
    impl_->execution.cancel();
}
const NavigationFormationResult* NavigationFormation::result() const noexcept {
    return impl_->execution.completed() ? &impl_->output : nullptr;
}
} // namespace beyond_the_stars
