#include <beyond_the_stars/engine/registry/navigation_registry_handles.h>
#include <beyond_the_stars/framework/registry/slot_registry.h>

#include <array>
#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <string_view>

#include "allocation_failure.h"

namespace {
using namespace beyond_the_stars;
using Owner = std::shared_ptr<int>;
using Registry = registry_detail::SlotRegistry<Owner, NavigationProviderHandle>;

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

void retireOne(bool replace) {
    bool released = false, correct = true;
    NavigationProviderHandle old;
    Registry registry;
    auto value = Owner(new int(1), [&](int* pointer) {
        delete pointer;
        released = true;
        correct &= registry.contains(old) == replace;
        if (replace) {
            const auto current = registry.resolve(old);
            correct &= current && **current == 2;
        }
        const auto inserted = registry.insert(std::make_shared<int>(3));
        correct &= inserted && registry.erase(*inserted);
    });
    old = *registry.insert(std::move(value));
    const bool retired =
        replace ? registry.replace(old, std::make_shared<int>(2)) : registry.erase(old);
    require(retired && released && correct, "release observes publication and can mutate registry");
}

void atomicClear() {
    bool correct = true;
    unsigned releases = 0;
    std::array<NavigationProviderHandle, 4> originals;
    std::array<NavigationProviderHandle, 4> replacements;
    const auto seed = std::make_shared<int>(7);
    Registry registry;
    for (auto& handle : originals) {
        handle = *registry.insert(Owner(new int(1), [&](int* pointer) {
            delete pointer;
            for (const auto old : originals)
                correct &= !registry.contains(old);
            const auto added = registry.insert(seed);
            correct &= added.has_value();
            if (added)
                replacements[releases] = *added;
            ++releases;
        }));
    }
    registry.clear();
    require(correct && releases == originals.size() && registry.size() == originals.size(),
            "clear retires all old handles before callbacks and preserves their new entries");
    for (const auto handle : replacements)
        require(registry.contains(handle), "a reentrant registration survives the outer clear");
    registry.clear();
}

void rollback() {
    bool released = false, correct = true;
    NavigationProviderHandle provisional;
    Registry registry;
    {
        auto batch = registry.beginInsertion(1);
        provisional = *batch.insert(Owner(new int(1), [&](int* pointer) {
            delete pointer;
            released = true;
            correct &= !registry.contains(provisional) && registry.size() == 0;
            const auto added = registry.insert(std::make_shared<int>(2));
            correct &= added && *added != provisional && registry.erase(*added);
        }));
    }
    require(released && correct, "rollback invalidates provisional handles before host release");
}

void failedAdmission() {
    bool released = false, correct = true, threw = false;
    Registry registry;
    auto owner = Owner(new int(1), [&](int* pointer) {
        delete pointer;
        released = true;
        correct &= registry.size() == 0;
        const auto added = registry.insert(std::make_shared<int>(2));
        correct &= added && registry.erase(*added);
    });
    allocation_failure::arm(0);
    try {
        static_cast<void>(registry.insert(std::move(owner)));
    } catch (const std::bad_alloc&) {
        threw = true;
    }
    const bool injected = allocation_failure::disarm();
    require(injected && threw && released && correct,
            "failed admission releases the incoming host owner outside registry locks");
}
} // namespace

int main(int argc, char** argv) {
    try {
        const std::string_view mode = argc > 1 ? argv[1] : "erase";
        if (mode == "erase" || mode == "replace")
            retireOne(mode == "replace");
        else if (mode == "clear")
            atomicClear();
        else if (mode == "rollback")
            rollback();
        else if (mode == "allocation")
            failedAdmission();
        else
            throw std::runtime_error("unknown test case");
        return 0;
    } catch (const std::exception& error) {
        static_cast<void>(allocation_failure::disarm());
        std::cerr << error.what() << '\n';
        return 1;
    }
}
