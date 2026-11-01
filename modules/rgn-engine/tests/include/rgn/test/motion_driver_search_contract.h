#pragma once

#include <rgn/motion/models/motion_driver_search.h>
#include <rgn/motion/models/navigation_motion_model.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace rgn::test::control_search_contract {
using namespace motion_detail;

inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
inline auto values(const NavigationMotionControl& control) {
    return std::array{control.throttle,
                      control.brake,
                      control.steering,
                      control.pitch,
                      control.yaw,
                      control.roll,
                      control.lift};
}
constexpr std::array fields{&NavigationMotionControl::throttle,
                            &NavigationMotionControl::brake,
                            &NavigationMotionControl::steering,
                            &NavigationMotionControl::pitch,
                            &NavigationMotionControl::yaw,
                            &NavigationMotionControl::roll,
                            &NavigationMotionControl::lift};

struct QuadraticScore {
    NavigationMotionControl target;
    float coefficient;
    std::vector<NavigationMotionControl> trace;
    MotionControlScore operator()(const NavigationMotionControl& control) {
        require(control.valid(), "search samples stay in the normalized actuator domain");
        trace.push_back(control);
        double cost{};
        for (auto field : fields) {
            const double error = double(control.*field) - double(target.*field);
            cost += double(coefficient) * error * error;
        }
        return {cost, true, 0};
    }
};
static_assert(MotionControlEvaluator<QuadraticScore>);
struct WrongScore {
    int operator()(const NavigationMotionControl&) const;
};
static_assert(!MotionControlEvaluator<WrongScore>);

inline void substitutionCase(float coefficient,
                             float NavigationMotionControl::* field,
                             float sign,
                             int sweeps) {
    NavigationMotionControl target;
    target.*field = sign * .25F * coefficient;
    QuadraticScore first{target, coefficient, {}};
    const auto selected = selectMotionControl(first, {}, sweeps, false);
    std::vector<NavigationMotionControl> trace;
    const auto independent = [&](const NavigationMotionControl& control) {
        require(control.valid(), "independent evaluator receives valid controls");
        trace.push_back(control);
        const auto source = values(control), destination = values(target);
        double cost{};
        for (std::size_t i = 0; i < source.size(); ++i) {
            const double error = double(source[i]) - double(destination[i]);
            cost += double(coefficient) * error * error;
        }
        return MotionControlScore{cost, true, 0};
    };
    const auto replay = selectMotionControl(independent, {}, sweeps, false);
    require(values(selected.control) == values(target) && selected.score.cost == 0
                && selected.score.admissible && selected.score.violation == 0
                && values(replay.control) == values(selected.control)
                && replay.score.cost == selected.score.cost,
            "two evaluator implementations select the same exact quadratic optimum");
    require(trace.size() == first.trace.size()
                && trace.size() <= std::size_t{2} + static_cast<std::size_t>(sweeps) * 7U * 9U,
            "substitution preserves the bounded callback count");
    for (std::size_t i = 0; i < trace.size(); ++i)
        require(values(trace[i]) == values(first.trace[i]),
                "substitution preserves every callback argument and order");
}
inline std::size_t substitution() {
    std::size_t cases{};
    for (float coefficient : {.5F, 1.F, 2.F})
        for (auto field : fields)
            for (float sign : {-1.F, 1.F})
                for (int sweeps : {1, 2, 4}) {
                    substitutionCase(coefficient, field, sign, sweeps);
                    ++cases;
                }
    return cases;
}
inline std::size_t admissionPriority() {
    std::size_t cases{};
    for (float amplitude : {.125F, .25F, .5F})
        for (int sweeps : {1, 2, 4}) {
            NavigationMotionControl previous;
            previous.throttle = amplitude;
            const auto evaluator = [](const NavigationMotionControl& control) {
                const double violation = double(control.throttle) * double(control.throttle);
                return MotionControlScore{violation == 0 ? 100. : 0., violation == 0, violation};
            };
            const auto selected = selectMotionControl(evaluator, previous, sweeps, true);
            require(values(selected.control) == values(NavigationMotionControl{})
                        && selected.score.cost == 100 && selected.score.admissible
                        && selected.score.violation == 0,
                    "cheap infeasible probes never replace a feasible high-cost selection");
            ++cases;
        }
    return cases;
}
inline std::size_t tiePolicy() {
    std::size_t cases{};
    for (float amplitude : {.125F, .25F, .5F})
        for (int sweeps : {1, 2, 4}) {
            NavigationMotionControl previous;
            previous.brake = amplitude;
            const auto evaluator = [](const NavigationMotionControl&) {
                return MotionControlScore{1, true, 0};
            };
            const auto standalone = selectMotionControl(evaluator, previous, sweeps, false);
            const auto constrained = selectMotionControl(evaluator, previous, sweeps, true);
            require(values(standalone.control) == values(previous)
                        && values(constrained.control) == values(NavigationMotionControl{}),
                    "standalone tie retains its control; constrained tie minimizes actuation");
            ++cases;
        }
    return cases;
}
class ProbeFailure final : public std::runtime_error {
public:
    explicit ProbeFailure(std::size_t index)
        : std::runtime_error("fixture probe failure"), at(index) {}
    const std::size_t at;
};
inline std::size_t exceptionPropagation() {
    std::size_t cases{};
    for (int sweeps : {1, 2, 3, 4})
        for (std::size_t throwAt : {1U, 2U, 17U}) {
            std::size_t calls{};
            const auto evaluator = [&](const NavigationMotionControl&) {
                if (++calls == throwAt)
                    throw ProbeFailure{throwAt};
                return MotionControlScore{1, true, 0};
            };
            bool caught{};
            try {
                static_cast<void>(selectMotionControl(evaluator, {}, sweeps, false));
            } catch (const ProbeFailure& failure) {
                caught = failure.at == throwAt;
            }
            require(
                caught && calls == throwAt,
                "original callback exception propagates without another call or partial result");
            ++cases;
        }
    return cases;
}
inline std::size_t boundedWork() {
    std::size_t cases{};
    for (int sweeps : {1, 2, 3, 4}) {
        for (std::size_t budget : {0U, 1U, 2U, 13U, 30U}) {
            std::size_t used{}, attempted{};
            const auto evaluator = [&](const NavigationMotionControl&) {
                ++attempted;
                if (used == budget)
                    throw ProbeFailure{used};
                ++used;
                return MotionControlScore{1, true, 0};
            };
            bool refused{};
            try {
                static_cast<void>(selectMotionControl(evaluator, {}, sweeps, false));
            } catch (const ProbeFailure& failure) {
                refused = failure.at == budget;
            }
            require(refused && used == budget && attempted == budget + 1,
                    "caller-owned credits remain consumed after quota refusal");
            ++cases;
        }
        std::size_t calls{};
        // Documented conservative constrained bound, not a particular stencil trace:
        // 2+B=14 and R*(4+3*B)+9*(1+B)=317 for R=5, B=12, D=7.
        const auto maximumCalls = std::size_t{14} + static_cast<std::size_t>(sweeps) * 7U * 317U;
        const auto evaluator = [&](const NavigationMotionControl&) {
            if (++calls > maximumCalls)
                throw ProbeFailure{calls};
            return MotionControlScore{0, false, 1};
        };
        const auto incomplete = selectMotionControl(evaluator, {}, sweeps, true);
        require(!incomplete.score.admissible && incomplete.score.violation == 1 && calls > 0
                    && calls <= maximumCalls,
                "exhausted stencil returns its uncertified assessment without an implicit retry");
        ++cases;
    }
    return cases;
}
enum class NonfiniteCase {
    boundary,
    axis,
    overflow,
    refused
};
inline double nonfiniteViolation(NonfiniteCase kind, double x) {
    switch (kind) {
        case NonfiniteCase::boundary:
            return x < 0 ? std::numeric_limits<double>::infinity() : x < .125 ? 1 : 0;
        case NonfiniteCase::axis:
            return x > .05 ? std::numeric_limits<double>::infinity() : x < -.125 ? 0 : 1;
        case NonfiniteCase::overflow:
            // Every assessment is finite; the parabolic coefficients overflow.
            return x > .05 ? std::numeric_limits<double>::max() : x < -.125 ? 0 : 1;
        case NonfiniteCase::refused:
            return std::numeric_limits<double>::infinity();
    }
    throw std::logic_error("unknown non-finite fixture category");
}
inline void
nonfiniteCase(float NavigationMotionControl::* field, float sign, int sweeps, NonfiniteCase kind) {
    std::size_t calls{};
    const auto maximumCalls = std::size_t{14} + static_cast<std::size_t>(sweeps) * 7U * 317U;
    const auto evaluate = [&](const NavigationMotionControl& control) {
        require(control.valid(), "non-finite interpolation must never reach the provider");
        require(++calls <= maximumCalls, "non-finite assessments keep the original query bound");
        const double x = double(control.*field) * double(sign);
        const double error = x + .25;
        const double violation = nonfiniteViolation(kind, x);
        return MotionControlScore{error * error, violation == 0, violation};
    };
    NavigationMotionControl previous;
    previous.*field = sign * (kind == NonfiniteCase::boundary ? -.25F : .25F);
    const auto result = selectMotionControl(evaluate, previous, sweeps, true);
    const bool feasible = kind != NonfiniteCase::refused;
    require(result.control.valid() && result.score.admissible == feasible
                && (feasible ? result.score.violation == 0 : result.score.violation > 0),
            "finite sampled feasibility is retained; all-infinite refusal remains explicit");
}
inline void nonfiniteContracts() {
    std::cout << "control_search_nonfinite_begin\n";
    std::array<std::size_t, 4> counts{};
    for (auto field : fields)
        for (float sign : {-1.F, 1.F})
            for (int sweeps : {1, 2, 4})
                for (std::size_t i = 0; i < counts.size(); ++i) {
                    nonfiniteCase(field, sign, sweeps, static_cast<NonfiniteCase>(i));
                    ++counts[i];
                }
    require(counts == std::array<std::size_t, 4>{42, 42, 42, 42},
            "four non-finite interpolation categories execute across every actuator/sign/sweep");
    std::cout << "control_search_nonfinite boundary=" << counts[0] << " axis=" << counts[1]
              << " overflow=" << counts[2] << " refused=" << counts[3]
              << "\ncontrol_search_nonfinite_end\n";
}

struct CoupledScore {
    float NavigationMotionControl::* first;
    float NavigationMotionControl::* second;
    double sign;
    double destination;
    double conditioning;
    double floor{};
    MotionControlScore operator()(const NavigationMotionControl& control) const {
        require(control.valid(), "coupled proposals remain inside the normalized actuator domain");
        const double x = double(control.*first), y = sign * double(control.*second);
        const double diagonal = x - y, along = x + y - destination;
        const double q = diagonal * diagonal + conditioning * along * along;
        const double band = 2 * conditioning * conditioning * destination * destination;
        const double violation = floor + std::max(0., q - band);
        return {x * x + y * y, violation == 0, violation};
    }
};
inline void coupledCase(std::size_t first,
                        std::size_t second,
                        double sign,
                        double destination,
                        double conditioning,
                        int sweeps) {
    CoupledScore score{fields[first], fields[second], sign, destination, conditioning};
    NavigationMotionControl witness;
    witness.*fields[first] = float(destination / 2);
    witness.*fields[second] = float(sign * destination / 2);
    require(score(witness).admissible, "independently known coupled witness is admissible");
    const auto result = selectMotionControl(score, {}, sweeps, true);
    require(result.score.admissible && result.score.violation == 0
                && score(result.control).admissible,
            "jointly feasible actuator combinations must survive coupled narrow valleys");
}
inline std::size_t coupledFeasibility() {
    std::size_t count{};
    for (std::size_t first = 0; first < fields.size(); ++first)
        for (std::size_t second = first + 1; second < fields.size(); ++second)
            for (double sign : {-1., 1.})
                for (double destination : {.25, 1., 1.75})
                    for (double conditioning : {1. / 1024, 1. / 4096})
                        for (int sweeps : {1, 2, 4}) {
                            coupledCase(first, second, sign, destination, conditioning, sweeps);
                            ++count;
                        }
    return count;
}

struct ChainScore {
    std::size_t count;
    std::size_t rotation;
    double sign;
    double amplitude;
    double conditioning;
    MotionControlScore operator()(const NavigationMotionControl& control) const {
        require(control.valid(), "full-rank coupled proposals stay normalized");
        double sum{}, differences{}, previous{};
        for (std::size_t i = 0; i < count; ++i) {
            const double value = double(control.*fields[(i + rotation) % fields.size()])
                                 * (i % 2 == 0 ? sign : -sign);
            if (i > 0)
                differences += (value - previous) * (value - previous);
            sum += value;
            previous = value;
        }
        const double destination = amplitude * double(count), error = sum - destination;
        const double band = 2 * conditioning * conditioning * destination * destination;
        const double violation = std::max(0., differences + conditioning * error * error - band);
        return {sum * sum, violation == 0, violation};
    }
};
inline std::size_t chainVariants(std::size_t count, std::size_t rotation, double sign) {
    std::size_t cases{};
    for (double amplitude : {.125, .375})
        for (double conditioning : {1. / 1024, 1. / 4096})
            for (int sweeps : {1, 2, 4}) {
                ChainScore score{count, rotation, sign, amplitude, conditioning};
                NavigationMotionControl witness;
                for (std::size_t i = 0; i < count; ++i)
                    witness.*fields[(i + rotation) % fields.size()] =
                        float(amplitude * (i % 2 == 0 ? sign : -sign));
                require(score(witness).admissible, "independent chain witness is admissible");
                const auto result = selectMotionControl(score, {}, sweeps, true);
                require(result.score.admissible && result.score.violation == 0
                            && score(result.control).admissible,
                        "full-rank mixed derivatives preserve coupled feasibility");
                ++cases;
            }
    return cases;
}
inline std::size_t chainFeasibility() {
    std::size_t cases{};
    for (std::size_t count : {3U, 5U, 7U})
        for (std::size_t rotation = 0; rotation < fields.size(); ++rotation)
            for (double sign : {-1., 1.})
                cases += chainVariants(count, rotation, sign);
    return cases;
}

inline std::size_t coupledRefusal(bool nonfinite) {
    std::size_t count{};
    for (std::size_t i = 0; i < fields.size(); ++i)
        for (int sweeps : {1, 2, 4}) {
            CoupledScore score{fields[i], fields[(i + 1) % fields.size()], -1, 1, 1. / 1024, 1};
            std::size_t calls{};
            const auto evaluate = [&](const NavigationMotionControl& control) {
                ++calls;
                auto result = score(control);
                if (nonfinite && control.*fields[i] != 0)
                    result.violation = std::numeric_limits<double>::infinity();
                result.admissible = false;
                return result;
            };
            const auto result = selectMotionControl(evaluate, {}, sweeps, true);
            require(result.control.valid() && !result.score.admissible
                        && std::isfinite(result.score.violation) && result.score.violation >= 1
                        && calls <= std::size_t{14} + std::size_t(sweeps) * 7U * 317U,
                    "local interpolation cannot certify an infeasible or non-finite domain");
            ++count;
        }
    return count;
}
inline std::size_t coupledFailure(bool quota, std::size_t additionalPrefix = 0) {
    std::size_t count{};
    // A finite strictly positive separable merit uses all existing coordinate probes.
    // The next callback belongs to coupled restoration, after 2+D*(4R+9) calls.
    constexpr std::size_t coordinateCalls = 2U + 7U * (4U * 5U + 9U);
    for (std::size_t extra : {1U, 3U, 9U}) {
        const auto throwAt = coordinateCalls + additionalPrefix + extra;
        std::size_t calls{}, used{};
        const auto evaluate = [&](const NavigationMotionControl& control) {
            require(control.valid(), "failure-path proposals remain valid");
            if (++calls == throwAt)
                throw ProbeFailure{quota ? used : calls};
            ++used;
            double violation = 1;
            for (const auto field : fields)
                violation += double(control.*field) * double(control.*field);
            return MotionControlScore{0, false, violation};
        };
        bool caught{};
        try {
            static_cast<void>(selectMotionControl(evaluate, {}, 1, true));
        } catch (const ProbeFailure& failure) {
            caught = failure.at == (quota ? throwAt - 1 : throwAt);
        }
        require(caught && calls == throwAt && used == throwAt - 1,
                "coupled evaluation preserves the original exception and cumulative credits");
        ++count;
    }
    return count;
}
inline void coupledContracts() {
    std::cout << "control_search_coupled_begin\n";
    const auto feasible = coupledFeasibility() + chainFeasibility(),
               refused = coupledRefusal(false);
    const auto nonfinite = coupledRefusal(true), exceptions = coupledFailure(false);
    const auto quotas = coupledFailure(true);
    require(feasible == 1260 && refused == 21 && nonfinite == 21 && exceptions == 3 && quotas == 3,
            "five coupled-search categories execute");
    std::cout << "control_search_coupled feasible=" << feasible << " refused=" << refused
              << " nonfinite=" << nonfinite << " exceptions=" << exceptions << " quotas=" << quotas
              << "\ncontrol_search_coupled_end\n";
}

struct ActiveFaceScore {
    std::array<std::size_t, 3> axes;
    double target;
    double firstSign;
    double secondSign;
    MotionControlScore operator()(const NavigationMotionControl& control) const {
        require(control.valid(), "domain proposals remain normalized");
        const double x = double(control.*fields[axes[0]]);
        const double y = double(control.*fields[axes[1]]), z = double(control.*fields[axes[2]]);
        const double error = x - target;
        const double active =
            y == firstSign && z == secondSign ? std::max(0., error * error - .0001) : 1;
        const double violation =
            (y - firstSign) * (y - firstSign) + (z - secondSign) * (z - secondSign) + active;
        return {x * x + y * y + z * z, violation == 0, violation};
    }
};
inline void activeFaceCase(
    std::array<std::size_t, 3> axes, double target, double first, double second, int sweeps) {
    ActiveFaceScore evaluate{axes, target, first, second};
    NavigationMotionControl witness;
    witness.*fields[axes[0]] = float(target);
    witness.*fields[axes[1]] = float(first);
    witness.*fields[axes[2]] = float(second);
    require(evaluate(witness).admissible, "independent hybrid-face witness is admissible");
    const auto result = selectMotionControl(evaluate, {}, sweeps, true);
    require(result.score.admissible && result.score.violation == 0
                && evaluate(result.control).admissible,
            "a later actuator face cannot hide a distant feasible earlier actuator");
}
inline std::size_t faceVariants(std::array<std::size_t, 3> axes) {
    std::size_t cases{};
    for (double target : {-.75, -.5, -.25, .25, .5, .75})
        for (double first : {-1., 1.})
            for (double second : {-1., 1.})
                for (int sweeps : {1, 2, 4}) {
                    activeFaceCase(axes, target, first, second, sweeps);
                    ++cases;
                }
    return cases;
}
inline std::size_t outerGapContracts() {
    std::size_t cases{};
    for (const auto field : fields)
        for (double target : {-.5, -.25, -.125, .125, .25, .5})
            for (int sweeps : {1, 2, 4}) {
                const auto evaluate = [&](const NavigationMotionControl& control) {
                    require(control.valid(), "outer-gap probes remain normalized");
                    const double error = double(control.*field) - target;
                    const double violation = std::abs(error) <= .001 ? 0 : 1;
                    return MotionControlScore{0, violation == 0, violation};
                };
                NavigationMotionControl witness;
                witness.*field = float(target);
                require(evaluate(witness).admissible,
                        "independent finite-width outer-domain witness");
                const auto result = selectMotionControl(evaluate, {}, sweeps, true);
                require(result.score.admissible && evaluate(result.control).admissible,
                        "flat local models cannot suppress unsampled outer actuator intervals");
                ++cases;
            }
    return cases;
}

inline void domainContracts() {
    std::size_t cases{};
    for (std::size_t i = 0; i < fields.size(); ++i)
        for (std::size_t j = i + 1; j < fields.size(); ++j)
            for (std::size_t k = j + 1; k < fields.size(); ++k)
                cases += faceVariants({i, j, k});
    const auto gaps = outerGapContracts();
    constexpr std::size_t localModels = std::size_t{5} * (2U * 7U + 21U + 1U);
    const auto exceptions =
        coupledFailure(false, localModels) + coupledFailure(false, localModels + 56U);
    const auto quotas = coupledFailure(true, localModels) + coupledFailure(true, localModels + 56U);
    require(cases == 2520 && gaps == 126 && exceptions == 6 && quotas == 6,
            "domain faces and late callback failure categories execute");
    std::cout << "control_search_domain faces=" << cases << " gaps=" << gaps
              << " exceptions=" << exceptions << " quotas=" << quotas << '\n';
}

inline std::size_t plateauCase(std::size_t first, std::size_t second) {
    std::size_t count{};
    const auto gate = first == 0 || second == 0 ? (first == 1 || second == 1 ? 2U : 1U) : 0U;
    for (float radius : {.125F, .25F, .5F})
        for (float sign : {-1.F, 1.F})
            for (float other : {-1.F, 1.F})
                for (int sweeps : {1, 2, 4}) {
                    const auto evaluate = [&](const NavigationMotionControl& control) {
                        require(control.valid(), "coupled plateau proposals stay normalized");
                        const double x = double(control.*fields[first] - sign * radius);
                        const double y = double(control.*fields[second] - other * radius);
                        const double activation = double(control.*fields[gate] - 1.F);
                        const double plateau = std::abs(x) <= .001 && std::abs(y) <= .001 ? 0 : 1;
                        const double violation = activation * activation + plateau;
                        return MotionControlScore{0, violation == 0, violation};
                    };
                    NavigationMotionControl witness;
                    witness.*fields[first] = sign * radius;
                    witness.*fields[second] = other * radius;
                    witness.*fields[gate] = 1;
                    require(evaluate(witness).admissible, "independent coupled plateau witness");
                    const auto selected = selectMotionControl(evaluate, {}, sweeps, true);
                    require(selected.score.admissible && evaluate(selected.control).admissible,
                            "two coupled axes must escape a coordinate-flat refusal together");
                    ++count;
                }
    return count;
}
inline void plateauContracts() {
    std::size_t count{};
    for (std::size_t first = 0; first < fields.size(); ++first)
        for (auto second = first + 1; second < fields.size(); ++second)
            count += plateauCase(first, second);
    constexpr std::size_t prefix = std::size_t{5} * (2U * 7U + 21U + 1U) + 56U + 43U;
    const auto exceptions = coupledFailure(false, prefix), quotas = coupledFailure(true, prefix);
    require(count == 756 && exceptions == 3 && quotas == 3, "coupled plateau categories execute");
    std::cout << "control_search_plateau feasible=" << count << " exceptions=" << exceptions
              << " quotas=" << quotas << '\n';
}

inline void objectiveContracts() {
    std::size_t count{};
    for (const auto field : fields)
        for (double target : {-.83, .37})
            for (int sweeps : {1, 2, 4}) {
                const auto evaluate = [&](const NavigationMotionControl& control) {
                    require(control.valid(), "objective proposals remain normalized");
                    const double error = double(control.*field) - target;
                    const bool admitted = std::abs(error) <= .0001;
                    const double refusal =
                        target < 0 ? std::numeric_limits<double>::infinity() : 1.;
                    return MotionControlScore{error * error - 1, admitted, admitted ? 0. : refusal};
                };
                NavigationMotionControl witness;
                witness.*field = float(target);
                require(evaluate(witness).admissible, "independent non-grid objective witness");
                const auto selection = selectMotionControl(evaluate, {}, sweeps, true);
                require(selection.score.admissible && evaluate(selection.control).admissible,
                        "a smooth objective can locate an island hidden by flat refusal scores");
                ++count;
            }
    constexpr std::size_t proposals = std::size_t{5} * (2U * 7U + 21U + 1U) + 56U + 43U + 336U;
    const auto exceptions = coupledFailure(false, proposals),
               quotas = coupledFailure(true, proposals);
    require(count == 42 && exceptions == 3 && quotas == 3,
            "objective preparation categories execute");
    std::cout << "control_search_objective feasible=" << count << " exceptions=" << exceptions
              << " quotas=" << quotas << '\n';
}

inline void run() {
    const auto substituted = substitution(), admitted = admissionPriority(), tied = tiePolicy();
    const auto exceptions = exceptionPropagation(), bounded = boundedWork();
    require(substituted == 126 && admitted == 9 && tied == 9 && exceptions == 12 && bounded == 24,
            "five control-search contract categories executed");
    std::cout << "control_search substitution=" << substituted << " admission=" << admitted
              << " ties=" << tied << " exceptions=" << exceptions << " bounded=" << bounded << '\n';
    nonfiniteContracts();
    coupledContracts();
    domainContracts();
    plateauContracts();
    objectiveContracts();
}
} // namespace rgn::test::control_search_contract
