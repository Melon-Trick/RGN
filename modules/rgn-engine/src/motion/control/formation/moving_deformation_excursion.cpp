#include <rgn/motion/control/formation/moving/deformation_candidates.h>
#include <rgn/motion/control/formation/moving/deformation.h>
#include <rgn/motion/control/formation/moving/work.h> // IWYU pragma: keep (Work member access)

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
namespace rgn::moving_formation_detail::deformation_detail {
// Initial assembly may need room before a narrow tail crosses an obstacle. A rigid
// excursion changes no assignment; every translated subsegment uses the same oracle.
namespace {
DeformationSpan translatedAssembly(const DeformationInput& in, std::size_t axis, float sign) {
    if (!in.stationaryFrame)
        return empty(in);
    float distance{};
    for (std::size_t i = 0; i < in.from.size(); ++i)
        distance =
            std::max(distance, std::abs(coordinate(in.to[i], axis) - coordinate(in.from[i], axis)));
    if (!std::isfinite(distance) || distance == 0)
        return empty(in);
    Vec3 displacement;
    coordinate(displacement, axis, sign * distance);
    auto from = copy(in, in.from), to = copy(in, in.to);
    for (std::size_t i = 0; i < from.size(); ++i) {
        from[i] += displacement;
        to[i] += displacement;
        if (!from[i].finite() || !to[i].finite() || !permits(in, i, in.from[i], from[i])
            || !permits(in, i, to[i], in.to[i]))
            return empty(in);
    }
    const DeformationInput shifted{in.work, from, to, in.offset, in.stationaryFrame};
    for (const auto builder : localCandidates()) {
        in.work.check();
        auto inner = builder(shifted);
        if (certify(shifted, inner) != Certificate::accepted)
            continue;
        auto result = empty(in);
        result.knots.push_back(copy(in, in.from));
        for (auto& knot : inner.knots)
            result.knots.push_back(std::move(knot));
        result.knots.push_back(copy(in, in.to));
        return result;
    }
    return empty(in);
}
} // namespace
DeformationSpan forwardAssembly(const DeformationInput& in) {
    return translatedAssembly(in, 0, 1);
}
DeformationSpan backwardAssembly(const DeformationInput& in) {
    return translatedAssembly(in, 0, -1);
}
DeformationSpan rightAssembly(const DeformationInput& in) {
    return translatedAssembly(in, 1, 1);
}
DeformationSpan leftAssembly(const DeformationInput& in) {
    return translatedAssembly(in, 1, -1);
}

} // namespace rgn::moving_formation_detail::deformation_detail
