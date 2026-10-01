#include <beyond_the_stars/motion/control/formation_motion_validation.h>
#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <utility>

namespace beyond_the_stars::moving_formation_detail::deformation_detail {
namespace {
bool planarConflict(const DeformationInput& input,
                    const DeformationSpan& proposal,
                    std::size_t a,
                    std::size_t b) {
    for (std::size_t knot = 1; knot < proposal.knots.size(); ++knot) {
        input.work.check();
        auto pa = proposal.knots[knot - 1][a] + input.offset[a];
        auto pb = proposal.knots[knot - 1][b] + input.offset[b];
        auto qa = proposal.knots[knot][a] + input.offset[a];
        auto qb = proposal.knots[knot][b] + input.offset[b];
        pa.z = pb.z = qa.z = qb.z = 0;
        if (!separated(pa,
                       pb,
                       qa,
                       qb,
                       input.work.agents[a].reservationRadius,
                       input.work.agents[b].reservationRadius))
            return true;
    }
    return false;
}
bool available(const DeformationInput& input,
               const DeformationSpan& proposal,
               std::span<const std::size_t> layers,
               std::size_t member,
               std::size_t layer) {
    for (std::size_t other = 0; other < member; ++other)
        if (layers[other] == layer && planarConflict(input, proposal, member, other))
            return false;
    return true;
}
} // namespace

// Deterministic greedy coloring reuses height only for non-conflicting projected paths.
// Each proposal edge is charged to Work; scratch stays on its ledger. With N members, N
// layers suffice for coloring, but the finite terrain may reject the resulting heights.
// This is a candidate only: lifting/lowering and differing initial heights are certified too.
DeformationSpan
layered(const DeformationInput& input, DeformationBuilder builder, float direction) {
    if (!input.stationaryFrame)
        return empty(input);
    auto proposal = builder(input);
    auto layers = input.work.storage<std::size_t>(input.from.size());
    float radius{};
    for (const auto& agent : input.work.agents)
        radius = std::max(radius, agent.reservationRadius);
    const float pitch = std::max(input.work.settings.formation.spacing,
                                 2 * radius + input.work.settings.formation.clearanceMargin);
    if (!std::isfinite(pitch))
        return empty(input);
    for (std::size_t member = 0; member < layers.size(); ++member)
        for (std::size_t layer = 0; layer < layers.size(); ++layer)
            if (available(input, proposal, layers, member, layer)) {
                layers[member] = layer;
                break;
            }
    auto result = empty(input);
    result.knots.push_back(copy(input, input.from));
    for (auto& knot : proposal.knots) {
        for (std::size_t member = 0; member < knot.size(); ++member)
            knot[member].z += direction * static_cast<float>(layers[member]) * pitch;
        result.knots.push_back(std::move(knot));
    }
    result.knots.push_back(copy(input, input.to));
    return result;
}
} // namespace beyond_the_stars::moving_formation_detail::deformation_detail
