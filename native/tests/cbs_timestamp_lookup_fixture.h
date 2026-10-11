#pragma once
#include <rgn/planning/coordination/contact_bands/cursor.h>

#include <cstddef>
#include <iostream>
#include <memory_resource>
#include <stdexcept>
#include <vector>

namespace cbs_test::timestamp_lookup {
inline void one(double step,
                double origin,
                double delay,
                bool held,
                std::size_t count,
                std::size_t first,
                std::size_t budget) {
    using Index = rgn::coordination_detail::ReservationTrajectoryIndex;
    std::vector<rgn::NavigationTimedPoint> points;
    points.reserve(count + 1);
    for (std::size_t i = 0; i <= count; ++i)
        points.push_back({{float(i), 0, 0}, origin + double(i) * step});
    const Index index(points, std::pmr::new_delete_resource(), [] {}, 0);
    const Index::View view{&index, delay, origin + double(2 * count) * step + delay, held};
    const double time = origin + (double(first) + .25) * step + delay;
    std::size_t work{};
    const rgn::coordination_detail::ReservationContactCursor cursor(view, time, [&] {
        if (work == budget)
            throw std::runtime_error("timestamp lookup exceeds admitted read budget");
        ++work;
    });
    if (cursor.end() != first + 1
        || cursor.segment().first.seconds != points[first].seconds + delay)
        throw std::runtime_error("regular timestamp lookup changed its exact leaf");
}
inline void varied(std::size_t count, std::size_t first, std::size_t budget) {
    for (double step : {1. / 64., 1., 64.})
        for (double origin : {0., 0x1p40})
            for (double delay : {0., .375})
                for (bool held : {false, true})
                    one(step, origin, delay, held, count, first, budget);
}
inline void verifyShort() {
    varied(3, 0, 2);
    std::cout << "timestamp_lookup_short=24 budget=2 exact_leaves=passed\n";
}
inline void verify() {
    verifyShort();
    varied(1024, 441, 6);
    std::cout << "timestamp_lookup_regressions=24 budget=6 exact_leaves=passed\n";
}
} // namespace cbs_test::timestamp_lookup
