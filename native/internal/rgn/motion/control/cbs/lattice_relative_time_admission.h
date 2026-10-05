#pragma once
#include <rgn/framework/math/dyadic_lattice.h>
#include <rgn/motion/control/reservation_relative_time_admission_contract.h>

#include <bit>
#include <cmath>
namespace rgn::coordination_detail {
struct CbsLatticeRelativeTimeAdmission {
    template <class Expand>
    std::optional<CbsRelativeTimeCertificate> operator()(CbsRelativeTimeQuery query,
                                                         const Expand& expand) const {
        const auto [agents, maximum, maximumBound, quantum, horizon, seconds] = query;
        if (maximum > maximumBound)
            return std::nullopt;
        framework_detail::Binary64DyadicLattice lattice;
        lattice.inspect(quantum);
        lattice.inspect(horizon);
        lattice.inspect(seconds);
        for (std::size_t agent = 0; agent < agents.size(); ++agent) {
            expand();
            const auto routes = agents.routes(agent);
            if (routes.empty() || routes.size() > 64)
                return std::nullopt;
            for (const auto& route : routes) {
                const auto& points = route.schedule.points;
                if (points.front().seconds != seconds
                    || points.back().position != points[points.size() - 2].position)
                    return std::nullopt;
                for (const auto& point : points) {
                    expand();
                    lattice.inspect(point.seconds);
                }
            }
        }
        // The dyadic lattice makes shifted timestamps and their differences exact.
        // Normalization removes only a common initial hold at separated starts.
        // The unchanged horizon only extends an already stationary final hold.
        // This proves conflict existence, not a bitwise translated contact time.
        const int countExponent =
            agents.size() > 1 ? static_cast<int>(std::bit_width(agents.size() - 1)) : 0;
        const double scaled =
            std::ldexp(lattice.magnitude(), 2 - lattice.exponent() + countExponent);
        if (!std::isfinite(scaled) || scaled > 0x1p52)
            return std::nullopt;
        return CbsRelativeTimeCertificate{framework_detail::ExactDyadicSumCertificate::admit(
            agents.size(), maximum, quantum, lattice.magnitude(), lattice.exponent())};
    }
};
} // namespace rgn::coordination_detail
