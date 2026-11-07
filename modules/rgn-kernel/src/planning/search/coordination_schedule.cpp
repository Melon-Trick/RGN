// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/coordination_schedule.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <vector>

namespace rgn {
namespace {
using Status = SearchSourceStatus;
constexpr auto maximumId = std::numeric_limits<std::uint64_t>::max();
constexpr auto maskBits = std::numeric_limits<std::uint64_t>::digits;
constexpr auto maximumExactSlot = std::uint64_t{1} << std::numeric_limits<double>::digits;

bool valid(SourceRevision value) noexcept {
    return value.identity && value.revision;
}
double timeAt(std::uint64_t slot, const CoordinationScheduleSettings& settings) noexcept {
    return std::fma(static_cast<double>(slot), settings.slotDuration, settings.startTime);
}
bool validInterval(double begin,
                   double end,
                   const CoordinationScheduleSettings& settings) noexcept {
    return std::isfinite(begin) && std::isfinite(end) && end > begin
           && std::abs((end - begin) - settings.slotDuration) <= settings.clockTolerance;
}
std::uint64_t
slotBound(std::uint64_t accumulated, std::uint64_t remaining, bool simultaneous) noexcept {
    return simultaneous ? std::max(accumulated, remaining) : accumulated + remaining;
}
std::uint64_t subgroupDelta(std::span<const std::uint64_t> legs,
                            std::uint64_t packed,
                            CoordinationSubgroup subgroup) noexcept {
    std::uint64_t delta = 0, place = 1;
    bool outsideUnfinished = false;
    for (const auto count : legs) {
        const bool unfinished = packed % (count + 1) < count;
        if (subgroup.mask & 1) {
            if (!unfinished)
                return 0;
            delta += place;
        } else {
            outsideUnfinished |= unfinished;
        }
        subgroup.mask >>= 1;
        packed /= count + 1;
        place *= count + 1;
    }
    return outsideUnfinished ? delta : 0;
}

struct SubgroupMasks {
    std::uint64_t unfinished{}, longest{};

    void observe(std::size_t member, std::uint64_t left, std::uint64_t previousMaximum) noexcept {
        const auto bit = std::uint64_t{1} << member;
        unfinished |= bit;
        if (left > previousMaximum)
            longest = 0;
        if (left >= previousMaximum)
            longest |= bit;
    }
};

// Enumerate only submasks of the optional members, in descending order.
// For P proposals and G unfinished members this costs O(P+G) bit operations
// and O(1) storage. At most G singleton masks and the empty mask are skipped.
// Each visited mask charges work; physical proof and mixed-radix decode are separate.
class AutomaticSubgroups {
public:
    AutomaticSubgroups(SubgroupMasks masks, bool tight, std::uint64_t limit) noexcept
        : required_(tight ? masks.longest : 0), optional_(masks.unfinished & ~required_),
          subset_((optional_ - 1) & optional_), remaining_(limit),
          pending_(optional_ && std::popcount(masks.unfinished) > 2) {}

    std::optional<CoordinationSubgroup> next(WorkBudget& work) noexcept {
        while (pending_ && remaining_) {
            if (!work.consume(1))
                return {};
            const auto mask = required_ | subset_;
            pending_ = subset_ != 0;
            subset_ = (subset_ - 1) & optional_;
            if (std::popcount(mask) >= 2) {
                --remaining_;
                return CoordinationSubgroup{mask};
            }
        }
        return {};
    }

private:
    std::uint64_t required_, optional_, subset_, remaining_;
    bool pending_;
};
} // namespace

CoordinationSchedule::CoordinationSchedule(CoordinationScheduleWorld& world,
                                           std::span<const std::uint64_t> legs,
                                           const CoordinationScheduleSettings& settings,
                                           SourceRevision revision,
                                           SourceRevision worldRevision,
                                           std::uint64_t width,
                                           bool completeProposals) noexcept
    : world_(world), legs_(legs), settings_(settings), revision_(revision),
      worldRevision_(worldRevision), width_(width), completeProposals_(completeProposals) {}

CoordinationScheduleBuild CoordinationSchedule::build(CoordinationScheduleWorld& world,
                                                      std::span<const std::uint64_t> legs,
                                                      const CoordinationScheduleSettings& settings,
                                                      SourceRevision revision,
                                                      WorkBudget& work) noexcept {
    const auto worldRevision = world.revision();
    if (legs.empty() || !valid(revision) || !valid(worldRevision)
        || !std::isfinite(settings.startTime) || !std::isfinite(settings.slotDuration)
        || settings.slotDuration <= 0 || !std::isfinite(settings.clockTolerance)
        || settings.clockTolerance < 0 || (settings.progressingPrefix && !settings.maximumSlots))
        return {Status::invalid, {}};
    if (legs.size() > settings.maximumMembers)
        return {Status::stateLimit, {}};
    if (settings.maximumSlots > maximumExactSlot
        || (settings.simultaneous && legs.size() >= maximumId)
        || (settings.progressingPrefix && legs.size() >= maximumExactSlot))
        return {Status::numericRange, {}};
    if (!work.consume(legs.size()))
        return {Status::workLimit, {}};
    if (settings.maximumAutomaticSubgroups
        && (!settings.simultaneous || !settings.subgroups.empty() || legs.size() > maskBits))
        return {Status::invalid, {}};
    if (settings.maximumAutomaticSubgroups
        && settings.maximumAutomaticSubgroups > maximumId - legs.size() - 1)
        return {Status::numericRange, {}};
    if (!settings.subgroups.empty()) {
        if (!settings.simultaneous || legs.size() > maskBits)
            return {Status::invalid, {}};
        if (settings.subgroups.size() > maximumId - legs.size() - 1)
            return {Status::numericRange, {}};
        if (!work.consume(settings.subgroups.size()))
            return {Status::workLimit, {}};
        const auto full = maximumId >> (maskBits - legs.size());
        std::uint64_t previous = 0;
        for (const auto group : settings.subgroups) {
            if (group.mask <= previous || group.mask >= full || std::popcount(group.mask) < 2)
                return {Status::invalid, {}};
            previous = group.mask;
        }
    }

    // For A members, mixed-radix validation costs O(A) time and O(1)
    // scratch. IDs include time even when no member moves. No Cartesian
    // product is allocated; the static query bounds only visited records.
    std::uint64_t width = 1;
    std::size_t active = 0;
    for (const auto count : legs) {
        if (count == maximumId || width > maximumId / (count + 1))
            return {Status::numericRange, {}};
        width *= count + 1;
        active += count != 0;
    }
    if (settings.maximumSlots > (maximumId - (width - 1)) / width)
        return {Status::numericRange, {}};
    if (settings.maximumSlots
        && (!validInterval(timeAt(0, settings), timeAt(1, settings), settings)
            || !validInterval(timeAt(settings.maximumSlots - 1, settings),
                              timeAt(settings.maximumSlots, settings),
                              settings)))
        return {Status::numericRange, {}};
    if (world.revision() != worldRevision)
        return {Status::stale, {}};
    const auto properSubsets = settings.maximumAutomaticSubgroups && active > 2
                                   ? (maximumId >> (maskBits - active)) - active - 1
                                   : 0;
    return {Status::ready,
            CoordinationSchedule(world,
                                 legs,
                                 settings,
                                 revision,
                                 worldRevision,
                                 width,
                                 settings.maximumAutomaticSubgroups >= properSubsets)};
}

SourceRevision CoordinationSchedule::revision() const noexcept {
    return world_.revision() == worldRevision_ ? revision_ : SourceRevision{};
}

Status CoordinationSchedule::health(const WorkBudget& work) const noexcept {
    if (work.exhausted())
        return Status::workLimit;
    return revision() == revision_ ? Status::ready : Status::stale;
}

bool CoordinationSchedule::goal(std::uint64_t index, std::uint64_t packed) const noexcept {
    return packed == width_ - 1
           || (settings_.progressingPrefix && index == settings_.maximumSlots && packed != 0);
}

Status CoordinationSchedule::exhaustionStatus() const noexcept {
    if (revision() != revision_)
        return Status::stale;
    const auto status = world_.exhaustionStatus();
    if (revision() != revision_)
        return Status::stale;
    return status == Status::ready && !completeProposals_ ? Status::unsupported : status;
}

CoordinationSlotRead CoordinationSchedule::readSlot(const SearchReport& report,
                                                    std::span<const SearchPathStep> path,
                                                    std::size_t index,
                                                    std::span<std::uint64_t> progress,
                                                    WorkBudget& work) const noexcept {
    if (const auto status = health(work); status != Status::ready)
        return {status, {}};
    if (report.revision != revision_)
        return {Status::stale, {}};
    if (report.status != SearchStatus::found || report.pathSize != path.size() || path.size() < 2
        || index >= path.size() - 1 || path.size() - 1 > settings_.maximumSlots
        || path.front().state != SearchState{0} || path.front().action
        || path.back().state.value / width_ != path.size() - 1
        || !goal(path.size() - 1, path.back().state.value % width_))
        return {Status::invalid, {}};
    if (progress.size() < legs_.size())
        return {Status::stateLimit, {}};
    const auto from = path[index].state.value;
    const auto& next = path[index + 1];
    const auto jointAction = static_cast<std::uint64_t>(legs_.size()) + 1;
    const auto lastAction = static_cast<std::uint64_t>(legs_.size()) + settings_.simultaneous
                            + settings_.subgroups.size() + settings_.maximumAutomaticSubgroups;
    if (from / width_ != index || goal(index, from % width_) || !next.action
        || next.action->value > lastAction)
        return {Status::invalid, {}};
    const auto begin = timeAt(index, settings_), end = timeAt(index + 1, settings_);
    if (!validInterval(begin, end, settings_))
        return {Status::numericRange, {}};
    if (!work.consume(legs_.size()) || !work.consume(legs_.size()))
        return {Status::workLimit, {}};

    // O(A) validation/decode for A members, plus O(A+P) mask visits for
    // automatic proposal rank P. Caller storage is written only after the
    // checked arithmetic and revision establish a valid edge.
    auto target = from + width_;
    CoordinationAdvance advance;
    const auto action = next.action->value;
    if (action > legs_.size() && action != jointAction) {
        const auto ordinal = action - jointAction - 1;
        std::optional<CoordinationSubgroup> group;
        if (settings_.maximumAutomaticSubgroups) {
            SubgroupMasks masks;
            auto packed = from % width_;
            std::uint64_t remaining = 0;
            for (std::size_t member = 0; member < legs_.size(); ++member) {
                const auto radix = legs_[member] + 1;
                const auto left = legs_[member] - packed % radix;
                if (left)
                    masks.observe(member, left, remaining);
                remaining = std::max(remaining, left);
                packed /= radix;
            }
            const bool tight =
                !settings_.progressingPrefix && remaining == settings_.maximumSlots - index;
            AutomaticSubgroups proposals(masks, tight, settings_.maximumAutomaticSubgroups);
            for (auto i = std::uint64_t{0}; i <= ordinal; ++i) {
                group = proposals.next(work);
                if (!group)
                    return {work.exhausted() ? Status::workLimit : Status::invalid, {}};
            }
            if (!work.consume(legs_.size()))
                return {Status::workLimit, {}};
        } else {
            group = settings_.subgroups[ordinal];
        }
        const auto delta = subgroupDelta(legs_, from % width_, *group);
        if (!delta)
            return {Status::invalid, {}};
        target += delta;
        advance = *group;
    } else if (action > legs_.size()) {
        auto packed = from % width_;
        std::uint64_t place = 1;
        std::size_t unfinished = 0;
        for (const auto count : legs_) {
            if (packed % (count + 1) < count) {
                target += place;
                ++unfinished;
            }
            packed /= count + 1;
            place *= count + 1;
        }
        if (unfinished < 2)
            return {Status::invalid, {}};
        advance = legs_;
    } else if (action) {
        const auto mover = static_cast<std::size_t>(action - 1);
        std::uint64_t place = 1;
        for (std::size_t member = 0; member < mover; ++member)
            place *= legs_[member] + 1;
        if ((from % width_ / place) % (legs_[mover] + 1) == legs_[mover])
            return {Status::invalid, {}};
        target += place;
        advance = mover;
    }
    if (next.state.value != target)
        return {Status::invalid, {}};
    if (revision() != revision_)
        return {Status::stale, {}};
    auto packed = from % width_;
    for (std::size_t member = 0; member < legs_.size(); ++member) {
        progress[member] = packed % (legs_[member] + 1);
        packed /= legs_[member] + 1;
    }
    return {Status::ready,
            CoordinationSlot{index, begin, end, progress.first(legs_.size()), advance}};
}

SearchEvaluation CoordinationSchedule::evaluate(SearchState id, WorkContext& context) {
    if (const auto status = health(context.work); status != Status::ready)
        return {status, false, 0};
    const auto index = id.value / width_;
    if (index > settings_.maximumSlots)
        return {Status::invalid, false, 0};
    auto packed = id.value % width_;
    if (goal(index, packed))
        return {Status::ready, true, 0};
    if (!context.work.consume(legs_.size()))
        return {Status::workLimit, false, 0};
    std::uint64_t remaining = 0;
    for (const auto count : legs_) {
        remaining = slotBound(remaining, count - packed % (count + 1), settings_.simultaneous);
        packed /= count + 1;
    }
    // A serial slot advances at most one leg overall. A simultaneous slot
    // advances at most one leg per member. Both bounds remain admissible
    // after truncation to the configured exact double slot count.
    const auto horizon =
        settings_.progressingPrefix ? settings_.maximumSlots - index : settings_.maximumSlots;
    return {Status::ready, false, static_cast<double>(std::min(remaining, horizon))};
}

Status
CoordinationSchedule::expand(SearchState id, SearchTransitionSink& output, WorkContext& context) {
    if (const auto status = health(context.work); status != Status::ready)
        return status;
    const auto index = id.value / width_, packed = id.value % width_;
    if (index > settings_.maximumSlots)
        return Status::invalid;
    if (index == settings_.maximumSlots || goal(index, packed))
        return Status::ready;
    const auto begin = timeAt(index, settings_), end = timeAt(index + 1, settings_);
    if (!validInterval(begin, end, settings_))
        return Status::numericRange;
    if (!context.work.consume(legs_.size()))
        return Status::workLimit;

    // A member counts use O(A) decode work and scratch per expansion.
    // The A+2 standard choices and S configured subgroups share that
    // scratch. Subgroup decoding costs O(A) per proposal, separately
    // charged from the host proof. No extra state is retained per edge.
    std::pmr::vector<std::uint64_t> progress(legs_.size(), &context.memory);
    auto remainder = packed;
    std::uint64_t remaining = 0;
    std::uint64_t jointDelta = 0, place = 1;
    std::size_t unfinished = 0, longestRoutes = 0;
    SubgroupMasks masks;
    for (std::size_t member = 0; member < legs_.size(); ++member) {
        progress[member] = remainder % (legs_[member] + 1);
        remainder /= legs_[member] + 1;
        const auto left = legs_[member] - progress[member];
        if (settings_.simultaneous && left) {
            jointDelta += place;
            ++unfinished;
            if (left > remaining)
                longestRoutes = 1;
            else if (left == remaining)
                ++longestRoutes;
            if (!settings_.subgroups.empty() || settings_.maximumAutomaticSubgroups)
                masks.observe(member, left, remaining);
        }
        remaining = slotBound(remaining, left, settings_.simultaneous);
        place *= legs_[member] + 1;
    }
    const auto available = settings_.maximumSlots - index;
    if (!settings_.progressingPrefix && remaining > available)
        return Status::ready;
    if (!context.work.consume(legs_.size()))
        return Status::workLimit;
    const auto next = (index + 1) * width_ + packed;
    Status status = Status::ready;
    const auto emit = [&](CoordinationAdvance advance,
                          std::uint64_t target,
                          SearchAction action,
                          std::size_t advancing) {
        if (!context.work.consume(1)) {
            status = Status::workLimit;
            return false;
        }
        const auto checked = world_.check({index, begin, end, progress, advance}, context);
        status = health(context.work);
        if (status == Status::ready)
            status = checked.status;
        const double cost =
            settings_.progressingPrefix ? static_cast<double>(legs_.size() - advancing + 1) : 1;
        return status == Status::ready
               && (!checked.admissible || output.offer({{target}, action, cost, 0}));
    };
    if (unfinished > 1
        && !emit(
            legs_, next + jointDelta, {static_cast<std::uint64_t>(legs_.size()) + 1}, unfinished))
        return status;
    // When the lower bound equals the available slots, a single advance
    // must lower that bound. The O(A) decode already counted the longest
    // routes. This avoids proofs for impossible edges with O(1) extra state.
    const bool tight =
        !settings_.progressingPrefix && settings_.simultaneous && remaining == available;
    for (std::size_t i = 0; unfinished > 2 && i < settings_.subgroups.size(); ++i) {
        if (!context.work.consume(1))
            return Status::workLimit;
        const auto group = settings_.subgroups[i];
        if (tight && (group.mask & masks.longest) != masks.longest)
            continue;
        if (!context.work.consume(legs_.size()))
            return Status::workLimit;
        const auto delta = subgroupDelta(legs_, packed, group);
        if (delta
            && !emit(group,
                     next + delta,
                     {static_cast<std::uint64_t>(legs_.size()) + 2 + i},
                     std::popcount(group.mask)))
            return status;
    }
    AutomaticSubgroups proposals(masks, tight, settings_.maximumAutomaticSubgroups);
    const auto firstSubgroup = static_cast<std::uint64_t>(legs_.size()) + 2;
    for (std::uint64_t ordinal = 0; const auto group = proposals.next(context.work); ++ordinal) {
        if (!context.work.consume(legs_.size()))
            return Status::workLimit;
        const auto delta = subgroupDelta(legs_, packed, *group);
        if (!emit(*group, next + delta, {firstSubgroup + ordinal}, std::popcount(group->mask)))
            return status;
    }
    if (context.work.exhausted())
        return Status::workLimit;
    place = 1;
    for (std::size_t member = 0; member < legs_.size(); ++member) {
        const auto left = legs_[member] - progress[member];
        if (left && (!tight || (longestRoutes == 1 && left == remaining))
            && !emit(member, next + place, {member + 1}, 1))
            return status;
        place *= legs_[member] + 1;
    }
    const bool hold =
        settings_.progressingPrefix ? packed != 0 || available > 1 : remaining < available;
    if (hold)
        emit({}, next, {0}, 0);
    return status;
}
} // namespace rgn
