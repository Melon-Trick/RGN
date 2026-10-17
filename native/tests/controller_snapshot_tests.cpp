#include "controller_snapshot_tests.h"

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <span>
#include <utility>

#if defined(_WIN32)
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#else
    #include <unistd.h>

    #include <sys/mman.h>
#endif

namespace {
bool failure(const char* stage) {
    std::cerr << "Controller snapshot: " << stage << '\n';
    return false;
}
std::size_t pageBytes() {
#if defined(_WIN32)
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    return static_cast<std::size_t>(info.dwPageSize);
#else
    const auto bytes = sysconf(_SC_PAGESIZE);
    return bytes > 0 ? static_cast<std::size_t>(bytes) : 0;
#endif
}

// Fixture-only read sentinel: keep an interior data page inaccessible during
// capture. It changes no path value and restores the allocation before teardown.
// A geometry scan faults deterministically, without a timing threshold. The
// page lies strictly inside one live vector, away from allocator/header metadata.
class PathReadGuard final {
public:
    PathReadGuard(const rgn::Path& path, std::size_t page) : bytes_(page) {
        const auto begin = reinterpret_cast<std::uintptr_t>(path.points.data());
        const auto end = begin + path.points.size() * sizeof(rgn::PathPoint);
        const auto interior = (begin / page + 2) * page;
        if (interior + page >= end)
            return;
        const auto memory = std::as_bytes(std::span(path.points));
        address_ =
            const_cast<std::byte*>(memory.data() + static_cast<std::size_t>(interior - begin));
#if defined(_WIN32)
        active_ = VirtualProtect(address_, bytes_, PAGE_NOACCESS, &previous_) != 0;
#else
        active_ = mprotect(address_, bytes_, PROT_NONE) == 0;
#endif
    }
    PathReadGuard(const PathReadGuard&) = delete;
    PathReadGuard& operator=(const PathReadGuard&) = delete;
    PathReadGuard(PathReadGuard&&) = delete;
    PathReadGuard& operator=(PathReadGuard&&) = delete;
    ~PathReadGuard() {
        if (!active_)
            return;
#if defined(_WIN32)
        DWORD ignored{};
        static_cast<void>(VirtualProtect(address_, bytes_, previous_, &ignored));
#else
        static_cast<void>(mprotect(address_, bytes_, PROT_READ | PROT_WRITE));
#endif
    }
    bool active() const noexcept {
        return active_;
    }

private:
    void* address_{};
    std::size_t bytes_{};
    bool active_{};
#if defined(_WIN32)
    DWORD previous_{};
#endif
};

bool sameProgress(const rgn::MovementController& a, const rgn::MovementController& b) {
    const auto x = a.progress(), y = b.progress();
    return x.status == y.status && x.secondsWithoutProgress == y.secondsWithoutProgress
           && x.referenceRemainingDistance == y.referenceRemainingDistance
           && x.pathPointIndex == y.pathPointIndex;
}

bool captureWithoutPointReads(std::size_t pages, bool finalDestination, bool braking) {
    using namespace rgn;
    const auto page = pageBytes();
    if (!page)
        return failure("page size unavailable");
    Path path;
    path.points.resize(pages * page / sizeof(PathPoint) + 1);
    for (std::size_t i = 0; i < path.points.size(); ++i)
        path.points[i].position = {static_cast<float>(i) / 8, 0, 0};
    const auto count = path.points.size();
    const auto* points = path.points.data();
    auto plan = MotionPlan::buildGround(std::move(path), .3F, 1.8F);
    MovementControllerSettings settings;
    settings.arrivalRadius(2.F);
    NavigationAgentProfile agent;
    static_cast<void>(agent.actions.allow(navigation_actions::jump));
    MovementController source(agent, settings);
    if (!source.setMotionPlan(plan, finalDestination))
        return failure("source plan admission");
    MovementState observed;
    observed.position = {.5F, 0, 0};
    if (!source.update(observed, .05F).valid)
        return failure("source tracking seed");
    source.braking(braking);
    std::optional<MovementController> copy;
    {
        PathReadGuard guard(source.path(), page);
        if (!guard.active())
            return failure("interior page protection");
        copy = snapshotMotionController(source);
        if (!copy || copy->path().points.data() != points || !sameProgress(source, *copy)
            || copy->isBraking() != braking)
            return failure("capture identity/state");
    }
    const auto& a = source.agent().domains.values();
    const auto& b = copy->agent().domains.values();
    const auto& x = source.agent().actions.values();
    const auto& y = copy->agent().actions.values();
    if (!std::ranges::equal(a, b) || !std::ranges::equal(x, y)
        || (!a.empty() && a.data() == b.data()) || (!x.empty() && x.data() == y.data()))
        return failure("owned identifiers");
    source.braking(false);
    copy->braking(false);
    observed.position = {static_cast<float>(count - 1) / 8 - 1, 0, 0};
    const auto expected = source.update(observed, .05F);
    const auto expectedProgress = source.progress();
    source.braking(true);
    if (copy->isBraking())
        return failure("braking isolation");
    source.clear();
    plan = {};
    if (!copy->hasPath() || copy->path().points.size() != count)
        return failure("shared geometry lifetime");
    const auto command = copy->update(observed, .05F);
    const auto progress = copy->progress();
    if (!command.valid || command.valid != expected.valid
        || command.reachedPathEnd != expected.reachedPathEnd
        || command.desiredVelocity != expected.desiredVelocity
        || command.desiredAcceleration != expected.desiredAcceleration
        || command.desiredJerk != expected.desiredJerk || command.target != expected.target
        || command.remainingDistance != expected.remainingDistance
        || command.pathPointIndex != expected.pathPointIndex
        || progress.status != expectedProgress.status
        || progress.secondsWithoutProgress != expectedProgress.secondsWithoutProgress
        || progress.referenceRemainingDistance != expectedProgress.referenceRemainingDistance
        || progress.pathPointIndex != expectedProgress.pathPointIndex)
        return failure("tracking continuation equals the independent source");
    return true;
}
} // namespace

bool controllerSnapshotContracts() {
    if (rgn::snapshotMotionController(rgn::MovementController{}))
        return false;
    for (const auto pages : std::array<std::size_t, 3>{8, 32, 128})
        for (const bool finalDestination : {false, true})
            for (const bool braking : {false, true})
                if (!captureWithoutPointReads(pages, finalDestination, braking))
                    return false;
    return true;
}
