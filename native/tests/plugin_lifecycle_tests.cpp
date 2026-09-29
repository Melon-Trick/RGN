#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/plugins/navigation_plugin_host.h>
#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/engine/registry/navigation_policy_registries.h>
#include <beyond_the_stars/engine/registry/navigation_provider_registry.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>

#include <cstddef>
#include <filesystem>
#include <iostream>
#include <memory>
#include <new>
#include <string_view>
#include <utility>

#include "allocation_failure.h"
namespace {
using namespace beyond_the_stars;
class PersistentRefusal final : public NavigationEventSink {
public:
    bool triggered{};
    void emit(NavigationEventPayload) noexcept override {
        if (!triggered) {
            triggered = true;
            allocation_failure::armPersistent();
        }
    }
};
struct Services {
    NavigationPlannerRegistry planners;
    NavigationCostRegistry costs;
    NavigationConstraintRegistry constraints;
    NavigationHeuristicRegistry heuristics;
    NavigationProviderRegistry providers;
    explicit Services(std::shared_ptr<NavigationEventSink> events = {})
        : providers(std::move(events)) {}
    NavigationActionSystem actions;
    NavigationMotionModelRegistry models;
    NavigationPluginServices ports() {
        return {&planners, &costs, &constraints, &heuristics, &providers, &actions, &models};
    }
    std::size_t size() const {
        return planners.size() + costs.size() + constraints.size() + heuristics.size()
               + providers.size() + models.ids().size();
    }
};
} // namespace

int main(int argc, char** argv) {
    using namespace beyond_the_stars;
    if (argc != 3 && argc != 4)
        return 2;
    const std::string_view identifier = argc == 4 ? argv[3] : "test.fixture";
    const std::filesystem::path fixture(argv[1]);
    if (std::string_view(argv[2]) == "persistent") {
        auto events = std::make_shared<PersistentRefusal>();
        Services services(events);
        NavigationPluginHost host(services.ports());
        bool accepted = false;
        try {
            accepted = bool(host.load(fixture));
        } catch (const std::bad_alloc&) {
            accepted =
                false; // Allocation refusal is the injected outcome, then checked for rollback.
        }
        const bool injected = allocation_failure::disarm();
        const bool action = services.actions.unregisterHandler(NavAction::fromValue(0xA001));
        std::cout << "persistent injected=" << injected << " registrations=" << services.size()
                  << " action=" << action << '\n';
        if (accepted || !injected || services.size() != 0 || action || !host.plugins().empty())
            return 1;
        return host.load(fixture) ? 0 : 1;
    }
    if (std::string_view(argv[2]) == "move") {
        Services services;
        NavigationPluginHost host(services.ports());
        if (!host.load(fixture))
            return 3;
        // Self move must preserve existing ownership; replacing it retires the old host.
        auto* alias = &host;
        host = std::move(*alias);
        if (!host.plugin(identifier))
            return 6;
        host = NavigationPluginHost(services.ports());
        const bool action = services.actions.unregisterHandler(NavAction::fromValue(0xA001));
        std::cout << "registrations after move assignment=" << services.size()
                  << " action=" << action << '\n';
        return services.size() == 0 && !action ? 0 : 1;
    }
    std::size_t injected = 0, orphaned = 0, acceptedCount = 0;
    for (std::size_t ordinal = 0; ordinal < 200; ++ordinal) {
        Services services;
        NavigationPluginHost host(services.ports());
        bool accepted = false;
        allocation_failure::arm(ordinal);
        try {
            accepted = bool(host.load(fixture));
        } catch (const std::bad_alloc&) {
            accepted =
                false; // Allocation refusal is the injected outcome, then checked for rollback.
        }
        const bool failed = allocation_failure::disarm();
        injected += failed ? 1U : 0U;
        const bool orphanAction =
            !accepted && services.actions.unregisterHandler(NavAction::fromValue(0xA001));
        if (!accepted && (services.size() != 0 || !host.plugins().empty() || orphanAction)) {
            std::cout << "ordinal=" << ordinal << " orphaned=" << services.size()
                      << " action=" << orphanAction << '\n';
            ++orphaned;
        }
        if (accepted) {
            ++acceptedCount;
            static_cast<void>(host.unload(identifier));
            if (services.size() != 0
                || services.actions.unregisterHandler(NavAction::fromValue(0xA001)))
                return 5;
        }
        if (!accepted && services.size() == 0 && !orphanAction) {
            if (!host.load(fixture)) {
                std::cerr << "retry failed at " << ordinal << '\n';
                return 4;
            }
            static_cast<void>(host.unload(identifier));
        }
    }
    std::cout << "injected=" << injected << " orphaned=" << orphaned << '\n';
    return orphaned == 0 && injected > 0 && acceptedCount > 0 ? 0 : 1;
}
