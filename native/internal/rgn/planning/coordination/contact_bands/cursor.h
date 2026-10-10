#pragma once
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <algorithm>
#include <cstddef>

namespace rgn::coordination_detail {
class ReservationContactCursor {
    using Index = ReservationTrajectoryIndex;

public:
    template <class Expand>
    ReservationContactCursor(Index::View view, double seconds, const Expand& expand) : view_(view) {
        const auto points = view.index->points();
        const auto end = std::upper_bound(points.begin(),
                                          points.end() - 1,
                                          seconds - view.delay,
                                          [&](double time, const NavigationTimedPoint& point) {
                                              expand();
                                              return time < point.seconds;
                                          });
        end_ = static_cast<std::size_t>(end - points.begin());
    }
    template <class Expand>
    auto shifted(double delay, double time, const Expand& expand) {
        view_.delay = delay;
        const auto size = view_.index->points().size();
        while (end_ + 1 < size && Index::point(view_, end_).seconds <= time) {
            expand();
            ++end_;
        }
        while (end_ > 0 && Index::point(view_, end_ - 1).seconds > time) {
            expand();
            --end_;
        }
        return Index::segment(view_, end_);
    }

    std::size_t end() const noexcept {
        return end_;
    }
    Index::View view() const noexcept {
        return view_;
    }
    auto segment() const {
        return Index::segment(view_, end_);
    }

private:
    Index::View view_;
    std::size_t end_{};
};

} // namespace rgn::coordination_detail
