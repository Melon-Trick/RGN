#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>

#include "beyond_the_stars/engine/navigation_engine_settings.h"
#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/i_navigation_provider.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_capabilities.h"
#include "beyond_the_stars/planning/core/query_options.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class ObservedProvider final : public INavigationProvider {
public:
    explicit ObservedProvider(std::shared_ptr<const Volume> volume) : source_(std::move(volume)) {}
    mutable std::atomic_size_t active, peak;
    mutable std::atomic_bool overlap, reject;
    bool synchronize{};
    NavDomain domain() const noexcept override {
        return source_.domain();
    }
    bool valid() const noexcept override {
        return source_.valid();
    }
    Aabb bounds() const noexcept override {
        return source_.bounds();
    }
    QueryCapabilities queryCapabilities() const noexcept override {
        return source_.queryCapabilities();
    }
    std::uint64_t revision() const noexcept override {
        return source_.revision();
    }
    std::optional<std::uint64_t> queryRevision() const noexcept override {
        return source_.queryRevision();
    }
    std::shared_ptr<const TrajectoryConstraint>
    captureMotionConstraint(const Path& path) const override {
        return source_.captureMotionConstraint(path);
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const override {
        const auto count = active.fetch_add(1) + 1;
        auto previous = peak.load();
        while (previous < count && !peak.compare_exchange_weak(previous, count)) {}
        struct Exit {
            std::atomic_size_t& active;
            explicit Exit(std::atomic_size_t& value) : active(value) {}
            Exit(const Exit&) = delete;
            Exit& operator=(const Exit&) = delete;
            Exit(Exit&&) = delete;
            Exit& operator=(Exit&&) = delete;
            ~Exit() {
                --active;
            }
        } exit{active};
        if (synchronize) {
            std::unique_lock lock(mutex_);
            if (count > 1) {
                overlap = true;
                ready_.notify_all();
            }
            ready_.wait_for(lock, std::chrono::seconds(1), [&] { return overlap.load(); });
        }
        if (reject)
            throw std::runtime_error("injected provider refusal");
        return source_.findPath(start, goal, options);
    }

private:
    VolumeNavigationProvider source_;
    mutable std::mutex mutex_;
    mutable std::condition_variable ready_;
};
void scenario(std::size_t workers) {
    NavigationEngineSettings settings;
    settings.workers(workers);
    settings.maximumCachedPaths = 0;
    NavigationEngine engine(settings);
    auto built = Volume::empty({{-12, -12, -4}, {12, 12, 4}}, {1, 0});
    require(static_cast<bool>(built), "volume");
    auto provider = std::make_shared<ObservedProvider>(built.volume);
    require(static_cast<bool>(engine.registerProvider(provider)), "provider");
    provider->synchronize = workers > 1;
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> agents;
    std::array<NavigationFormationSlot, 2> slots;
    for (std::size_t i = 0; i < agents.size(); ++i) {
        const float y = i ? 3.F : -3.F;
        const auto handle = engine.agent([&](auto& a) {
            a.flight().radius(.2F).height(.4F).speed(3).reservations(
                NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.3F));
        });
        require(handle.has_value(), "agent");
        agents[i].agent = *handle;
        agents[i].observed.position = {-8, y, 0};
        slots[i] = {i + 1, {8, y, 0}, .4F};
    }
    const auto formation = NavigationFormationSettings{}.layout(NavigationFormationShape::custom);
    const auto recovery = NavigationReservationRecoverySettings{}.step(.03125F).steps(1024);
    const auto result = engine.navigateFormation(*table, agents, {}, formation, recovery, slots);
    require(result.admission.status == PathStatus::success, "complete group publication");
    require(provider->peak <= workers && (workers == 1 || provider->overlap),
            "formation queries must overlap within the configured worker bound");
    require(result.placement.assignments[0].slot == 1 && result.placement.assignments[1].slot == 2,
            "deterministic physical assignment");
    const auto request = engine.status(agents[0].agent).request;
    const auto sample = table->sample(1, 1, 2);
    provider->reject = true;
    const auto refused = engine.navigateFormation(*table, agents, {}, formation, recovery, slots);
    require(refused.admission.status == PathStatus::invalidRequest
                && engine.status(agents[0].agent).request == request
                && table->sample(1, 1, 2).position == sample.position,
            "worker failure preserves all live requests and reservations");
    require(provider->active == 0, "every worker joins before returning");
    std::cout << "formation workers=" << workers << " concurrent_queries=" << provider->peak
              << " refusal_preserved=1\n";
}
} // namespace
int main() {
    try {
        for (const auto workers : {1U, 2U, 4U})
            scenario(workers);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
