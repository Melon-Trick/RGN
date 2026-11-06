// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/coordination_schedule.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace rgn {
namespace {
using Status = SearchSourceStatus;
constexpr auto maximumId = std::numeric_limits<std::uint64_t>::max();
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
} // namespace

CoordinationSchedule::CoordinationSchedule(CoordinationScheduleWorld& world,
                                           std::span<const std::uint64_t> legs,
                                           const CoordinationScheduleSettings& settings,
                                           SourceRevision revision,
                                           SourceRevision worldRevision,
                                           std::uint64_t width) noexcept
    : world_(world), legs_(legs), settings_(settings), revision_(revision),
      worldRevision_(worldRevision), width_(width) {}

CoordinationScheduleBuild CoordinationSchedule::build(CoordinationScheduleWorld& world,
                                                      std::span<const std::uint64_t> legs,
                                                      const CoordinationScheduleSettings& settings,
                                                      SourceRevision revision,
                                                      WorkBudget& work) noexcept {
    const auto worldRevision = world.revision();
    if (legs.empty() || !valid(revision) || !valid(worldRevision)
        || !std::isfinite(settings.startTime) || !std::isfinite(settings.slotDuration)
        || settings.slotDuration <= 0 || !std::isfinite(settings.clockTolerance)
        || settings.clockTolerance < 0)
        return {Status::invalid, {}};
    if (legs.size() > settings.maximumMembers)
        return {Status::stateLimit, {}};
    if (settings.maximumSlots > maximumExactSlot)
        return {Status::numericRange, {}};
    if (!work.consume(legs.size()))
        return {Status::workLimit, {}};

    // For A members, mixed-radix validation costs O(A) time and O(1)
    // scratch. IDs include time even when no member moves. No Cartesian
    // product is allocated; the static query bounds only visited records.
    std::uint64_t width = 1;
    for (const auto count : legs) {
        if (count == maximumId || width > maximumId / (count + 1))
            return {Status::numericRange, {}};
        width *= count + 1;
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
    return {Status::ready,
            CoordinationSchedule(world, legs, settings, revision, worldRevision, width)};
}

SourceRevision CoordinationSchedule::revision() const noexcept {
    return world_.revision() == worldRevision_ ? revision_ : SourceRevision{};
}

Status CoordinationSchedule::health(const WorkBudget& work) const noexcept {
    if (work.exhausted())
        return Status::workLimit;
    return revision() == revision_ ? Status::ready : Status::stale;
}

Status CoordinationSchedule::exhaustionStatus() const noexcept {
    if (revision() != revision_)
        return Status::stale;
    const auto status = world_.exhaustionStatus();
    return revision() == revision_ ? status : Status::stale;
}

SearchEvaluation CoordinationSchedule::evaluate(SearchState id, WorkContext& context) {
    if (const auto status = health(context.work); status != Status::ready)
        return {status, false, 0};
    if (id.value / width_ > settings_.maximumSlots)
        return {Status::invalid, false, 0};
    auto packed = id.value % width_;
    if (packed == width_ - 1)
        return {Status::ready, true, 0};
    if (!context.work.consume(legs_.size()))
        return {Status::workLimit, false, 0};
    std::uint64_t remaining = 0;
    for (const auto count : legs_) {
        remaining += count - packed % (count + 1);
        packed /= count + 1;
    }
    // At most one leg advances per slot. Truncating to the configured exact
    // double slot count is admissible, including states beyond the horizon.
    return {Status::ready, false, static_cast<double>(std::min(remaining, settings_.maximumSlots))};
}

Status
CoordinationSchedule::expand(SearchState id, SearchTransitionSink& output, WorkContext& context) {
    if (const auto status = health(context.work); status != Status::ready)
        return status;
    const auto index = id.value / width_, packed = id.value % width_;
    if (index > settings_.maximumSlots)
        return Status::invalid;
    if (index == settings_.maximumSlots || packed == width_ - 1)
        return Status::ready;
    const auto begin = timeAt(index, settings_), end = timeAt(index + 1, settings_);
    if (!validInterval(begin, end, settings_))
        return Status::numericRange;
    if (!context.work.consume(legs_.size()))
        return Status::workLimit;

    // A member counts use O(A) decode work and scratch per expansion.
    // O(A) potential choices share that scratch, excluding the host proof
    // and the sink. Nothing is retained per edge or in the source.
    std::pmr::vector<std::uint64_t> progress(legs_.size(), &context.memory);
    auto remainder = packed;
    std::uint64_t remaining = 0;
    for (std::size_t member = 0; member < legs_.size(); ++member) {
        progress[member] = remainder % (legs_[member] + 1);
        remainder /= legs_[member] + 1;
        remaining += legs_[member] - progress[member];
    }
    const auto available = settings_.maximumSlots - index;
    if (remaining > available)
        return Status::ready;
    if (!context.work.consume(legs_.size()))
        return Status::workLimit;
    const auto next = (index + 1) * width_ + packed;
    Status status = Status::ready;
    const auto emit =
        [&](std::optional<std::size_t> member, std::uint64_t target, SearchAction action) {
            if (!context.work.consume(1)) {
                status = Status::workLimit;
                return false;
            }
            const auto checked = world_.check({index, begin, end, progress, member}, context);
            status = health(context.work);
            if (status == Status::ready)
                status = checked.status;
            return status == Status::ready
                   && (!checked.admissible || output.offer({{target}, action, 1, 0}));
        };
    std::uint64_t place = 1;
    for (std::size_t member = 0; member < legs_.size(); ++member) {
        if (progress[member] < legs_[member] && !emit(member, next + place, {member + 1}))
            return status;
        place *= legs_[member] + 1;
    }
    if (remaining < available)
        emit({}, next, {0});
    return status;
}
} // namespace rgn
