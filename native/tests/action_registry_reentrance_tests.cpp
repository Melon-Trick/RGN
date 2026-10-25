#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/core/navigation_domain_route.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>
using namespace rgn;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Probe {
    NavigationActionSystem& actions;
    bool correct{true};
    bool copyArmed{};
    bool destroyArmed{};
    std::size_t copies{}, releases{};
    void reenter() noexcept {
        try {
            const auto sentinel = NavAction::fromValue(999);
            static_cast<void>(actions.activeCount());
            correct =
                correct
                && actions.registerHandler(sentinel, NavigationActionRegistration::external());
            correct = correct && actions.unregisterHandler(sentinel);
        } catch (...) {
            correct = false;
        }
    }
};
// Reference-bound aggregate observer: retain implicit copies/deleted assignment
// and destructor callbacks; adding constructors would change its aggregate port.
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
struct OwnedCapture {
    Probe& probe;
    ~OwnedCapture() {
        if (probe.destroyArmed) {
            probe.reenter();
            ++probe.releases;
        }
    }
};
// Reference-bound destructor observer; preserve implicit copy construction and
// deleted assignment instead of adding an unobserved move/ownership operation.
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class Handler final : public INavigationActionHandler {
public:
    explicit Handler(Probe& probe) : probe_(probe) {}
    ~Handler() override {
        if (probe_.destroyArmed) {
            probe_.reenter();
            ++probe_.releases;
        }
    }
    bool begin(const NavigationActionContext&) noexcept override {
        return true;
    }
    NavigationActionStatus update(const NavigationActionContext&, float) noexcept override {
        return NavigationActionStatus::succeeded;
    }
    void cancel(const NavigationActionContext&) noexcept override {}

private:
    Probe& probe_;
};
// The copy callback is the reentrancy probe, including construction from rvalues.
// A new move constructor would bypass that observation; assignment stays deleted.
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
struct CopyingFactory {
    Probe& probe;
    explicit CopyingFactory(Probe& value) : probe(value) {}
    CopyingFactory(const CopyingFactory& source) : probe(source.probe) {
        if (probe.copyArmed) {
            probe.reenter();
            ++probe.copies;
        }
    }
    std::unique_ptr<INavigationActionHandler> operator()() const {
        return std::make_unique<Handler>(probe);
    }
};
NavigationActionRegistration captured(Probe& probe) {
    auto owner = std::make_shared<OwnedCapture>(probe);
    return {[owner] { return std::make_unique<Handler>(owner->probe); }, 1};
}
void run(std::string_view operation) {
    NavigationActionSystem actions;
    Probe probe{actions};
    const auto action = NavAction::fromValue(1);
    const auto domain = NavDomain::fromValue(2);
    const bool duplicate = operation.ends_with("duplicate");
    const auto initial = NavigationActionRegistration::external();
    if (operation.starts_with("action") || operation.starts_with("transition")
        || operation.starts_with("provider")) {
        const auto add = [&](NavigationActionRegistration value) {
            if (operation.starts_with("action"))
                return actions.registerHandler(action, std::move(value));
            if (operation.starts_with("transition"))
                return actions.registerTransitionHandler(1, std::move(value));
            return actions.registerProviderLinkHandler(domain, std::move(value));
        };
        const auto remove = [&] {
            if (operation.starts_with("action"))
                return actions.unregisterHandler(action);
            if (operation.starts_with("transition"))
                return actions.unregisterTransitionHandler(1);
            return actions.unregisterProviderLinkHandler(domain);
        };
        if (duplicate) {
            require(add(initial), "initial registration");
            probe.destroyArmed = true;
            require(!add(captured(probe)), "duplicate registration refused");
        } else {
            require(add(captured(probe)), "host factory registered");
            probe.destroyArmed = true;
            require(remove(), "factory retired");
        }
        probe.destroyArmed = false;
        require(probe.correct && probe.releases == 1, "factory owner released outside lock");
    } else if (operation == "batch") {
        const std::array ids{action, NavAction::fromValue(3)};
        for (auto id : ids)
            require(actions.registerHandler(id, captured(probe)), "batch registrations");
        probe.destroyArmed = true;
        require(actions.unregisterHandlers(ids), "batch retired atomically");
        probe.destroyArmed = false;
        require(probe.correct && probe.releases == 2, "both factory owners released outside lock");
    } else if (operation == "copy" || operation == "release") {
        require(actions.registerHandler(action, {CopyingFactory(probe), 1}),
                "copying factory registered");
        TransitionTraversal traversal;
        traversal.action = action;
        traversal.transition = 1;
        probe.copyArmed = operation == "copy";
        const auto execution = actions.begin(1, traversal, {});
        require(execution.has_value(), "handler began");
        probe.copyArmed = false;
        require(actions.update(*execution, {}, .1F) == NavigationActionStatus::succeeded,
                "handler completed");
        probe.destroyArmed = operation == "release";
        require(actions.release(*execution), "terminal handler retired");
        probe.destroyArmed = false;
        require(probe.correct && (operation == "copy" ? probe.copies > 0 : probe.releases == 1),
                "copy and handler destructor may reenter");
    } else
        throw std::runtime_error("unknown case");
    std::cout << operation << " reentrant action ownership passed\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one process per case");
        run(argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
