#pragma once

#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <limits>

#include "../../src/physics/motion_driver_rollout.h"
#include "ground_terminal_linear_sequence.h"
#include "ground_world_fixture.h"

namespace rgn::test_lab::test::ground {
inline void linearSequenceContracts() {
    std::size_t variants{};
    constexpr std::array fields{&Vec3::x, &Vec3::y, &Vec3::z};
    for (float scale : {.5F, 1.F, 2.F})
        for (std::size_t approach : {1U, 2U, 8U}) {
            physics_detail::VelocityControlMap map{{{Vec3{2 * scale, 0, 0},
                                                     {},
                                                     Vec3{0, 2 * scale, 0},
                                                     {},
                                                     {},
                                                     {},
                                                     Vec3{0, 0, 2 * scale}}}};
            NavigationMotionControl control;
            control.throttle = .5F;
            control.steering = -.5F;
            control.lift = .25F;
            const auto saved = control;
            const Vec3 rest{-.25F * scale, .5F * scale, 0};
            const LinearVelocitySequence sequence{map, control, rest, approach, 4, 1.F / 64};
            const auto first = map.request(control);
            require(sequence.valid() && sequence.size() == approach + 4
                        && sequence.interval() == 1.F / 64,
                    "linear family keeps explicit count/interval and settings");
            require(sequence.at(0) == first && (approach == 1 || sequence.at(approach - 1) == rest),
                    "linear family preserves endpoints and single-sample convention");
            for (std::size_t i = 0; i < sequence.size(); ++i)
                for (auto field : fields) {
                    const auto value = sequence.at(i).*field;
                    require(value >= std::min(first.*field, rest.*field)
                                && value <= std::max(first.*field, rest.*field),
                            "requests remain in their component convex hull");
                    if (i >= approach)
                        require(sequence.at(i) == rest,
                                "rest duration is not consumed by the approach");
                }
            control.throttle = -.5F;
            map.coefficients[0] = {};
            require(sequence.control().throttle == saved.throttle && sequence.at(0) == first,
                    "linear family owns its input values");
            const auto changed = sequence.withControl(control);
            require(changed.valid() && changed.size() == sequence.size()
                        && changed.interval() == sequence.interval() && changed.at(0) != first
                        && sequence.at(0) == first,
                    "binding another control preserves shape and original ownership");
            require(
                !LinearVelocitySequence{map, control, rest, 0, 4, 1.F / 64}.valid()
                    && !LinearVelocitySequence{map, control, rest, approach, 0, 1.F / 64}.valid()
                    && !LinearVelocitySequence{map, control, rest, approach, 4, 0}.valid()
                    && !LinearVelocitySequence{map,
                                               control,
                                               rest,
                                               std::numeric_limits<std::size_t>::max(),
                                               4,
                                               1.F / 64}
                            .valid(),
                "invalid explicit shapes are rejected before replay");
            ++variants;
        }
    require(variants == 9, "nine interpolation fixtures execute");
    std::cout << "linear_sequence_contract variants=9 categories=5\n";
}
} // namespace rgn::test_lab::test::ground
