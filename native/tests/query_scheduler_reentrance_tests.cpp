#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <mutex>
#include <new>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "allocation_failure.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class WorkerBarrier final : public NavigationEventSink {
public:
    void emit(NavigationEventPayload payload) noexcept override {
        const auto* event = std::get_if<NavigationQueryEvent>(&payload);
        if (!event || event->phase != NavigationQueryEventPhase::started)
            return;
        std::unique_lock lock(mutex_);
        entered_ = true;
        changed_.notify_all();
        changed_.wait(lock, [this] { return released_; });
    }
    bool waitUntilEntered() {
        std::unique_lock lock(mutex_);
        return changed_.wait_for(lock, std::chrono::seconds(2), [this] { return entered_; });
    }
    void release() noexcept {
        std::lock_guard lock(mutex_);
        released_ = true;
        changed_.notify_all();
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    bool entered_{}, released_{};
};
std::shared_ptr<const NavigationSnapshot> snapshot() {
    VolumeRegistry world;
    auto built = Volume::empty({{0, 0, 0}, {2, 2, 2}}, {1, 0, 64});
    require(built && world.registerVolume(built.volume), "snapshot fixture builds");
    return world.captureSnapshot();
}
struct Fixture {
    std::shared_ptr<const NavigationSnapshot> world{snapshot()};
    std::shared_ptr<WorkerBarrier> barrier{std::make_shared<WorkerBarrier>()};
    NavigationQueryScheduler scheduler{{1, 3}, barrier};
    Fixture() {
        require(scheduler.submit(query()).valid(), "worker accepted");
        if (!barrier->waitUntilEntered()) {
            barrier->release();
            throw std::runtime_error("worker entered barrier");
        }
    }
    ~Fixture() {
        barrier->release();
        scheduler.shutdown();
    }
    Fixture(const Fixture&) = delete;
    Fixture& operator=(const Fixture&) = delete;
    Fixture(Fixture&&) = delete;
    Fixture& operator=(Fixture&&) = delete;
    AsyncNavigationQuery query() const {
        AsyncNavigationQuery work;
        work.snapshot = world;
        work.start = {.5F, .5F, .5F};
        work.goal = {1.5F, 1.5F, 1.5F};
        return work;
    }
};
void shutdown(bool allocationBlocked) {
    std::vector<NavigationQueryHandle> handles;
    handles.reserve(3);
    std::size_t releases{};
    bool observed{true};
    Fixture fixture;
    for (int index = 0; index < 3; ++index) {
        auto query = fixture.query();
        query.snapshot = {fixture.world.get(), [&](const NavigationSnapshot*) {
                              fixture.barrier->release();
                              observed = observed && fixture.scheduler.stats().queued == 0;
                              for (const auto& handle : handles)
                                  observed = observed && handle.ready()
                                             && handle.state() == NavigationQueryState::cancelled;
                              if (!allocationBlocked)
                                  observed = observed
                                             && !fixture.scheduler.submit(fixture.query()).valid();
                              ++releases;
                          }};
        handles.push_back(fixture.scheduler.submit(std::move(query)));
        require(handles.back().valid(), "queued snapshot accepted");
    }
    if (allocationBlocked)
        allocation_failure::armPersistent();
    fixture.scheduler.shutdown();
    const bool allocated = allocation_failure::disarm();
    require(!allocated && observed && releases == 3,
            "shutdown retires every terminal payload without allocations or locked callbacks");
}
void failedAdmission() {
    std::size_t failures{};
    for (std::size_t ordinal = 0; ordinal < 10; ++ordinal) {
        std::atomic_size_t releases{};
        Fixture fixture;
        require(fixture.scheduler.submit(fixture.query()).valid(),
                "retain one pending slot before growth injection");
        auto query = fixture.query();
        query.snapshot = {fixture.world.get(), [&](const NavigationSnapshot*) {
                              static_cast<void>(fixture.scheduler.stats());
                              ++releases;
                          }};
        bool threw{};
        NavigationQueryHandle handle;
        allocation_failure::arm(ordinal);
        try {
            handle = fixture.scheduler.submit(std::move(query));
        } catch (const std::bad_alloc&) {
            threw = true;
        }
        const bool injected = allocation_failure::disarm();
        failures += injected ? 1U : 0U;
        const auto stats = fixture.scheduler.stats();
        require(threw == injected && stats.queued == (threw ? 1U : 2U)
                    && stats.submitted == (threw ? 2U : 3U),
                "failed admission leaves no queue or counter publication");
        if (threw)
            require(releases == 1, "failed payload released outside scheduler lock");
        fixture.barrier->release();
        fixture.scheduler.shutdown();
        require(releases == 1, "every prepared payload released once");
    }
    require(failures >= 4, "sweep reaches control, cancellation, active map and queue storage");
}
void capacity() {
    bool released{};
    Fixture fixture;
    for (int index = 0; index < 3; ++index)
        require(fixture.scheduler.submit(fixture.query()).valid(), "fill pending capacity");
    auto query = fixture.query();
    query.snapshot = {fixture.world.get(), [&](const NavigationSnapshot*) {
                          released = fixture.scheduler.stats().queued == 3;
                      }};
    require(!fixture.scheduler.submit(std::move(query)).valid() && released,
            "capacity refusal releases host owner outside lock without altering pending work");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one bounded process per case");
        const std::string_view mode{argv[1]};
        if (mode == "shutdown")
            shutdown(false);
        else if (mode == "allocation-free")
            shutdown(true);
        else if (mode == "admission")
            failedAdmission();
        else if (mode == "capacity")
            capacity();
        else
            throw std::runtime_error("unknown scheduler case");
        std::cout << mode << " scheduler ownership passed\n";
        return 0;
    } catch (const std::exception& error) {
        static_cast<void>(allocation_failure::disarm());
        std::cerr << error.what() << '\n';
        return 1;
    }
}
