#include <beyond_the_stars/navigation/navigation.h>

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <utility>
#include <vector>

namespace {
// Isolated executable: sweep ordinary allocations on the calling thread, without kernel hooks.
thread_local bool armed;
thread_local bool injected;
thread_local std::size_t remaining;

using namespace beyond_the_stars;

class Provider final : public INavigationProvider {
public:
    explicit Provider(NavDomain domain = navigation_domains::volume) : domain_(domain) {}
    NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{0, 0, 0}, {8, 8, 8}};
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }

private:
    NavDomain domain_;
};

enum class Mutation {
    addProvider,
    replaceProvider,
    removeProvider,
    addLink,
    updateLink,
    removeLink,
    enableAutomatic,
    disableAutomatic,
    refreshAutomatic,
    clear
};

bool sameLinks(const std::vector<NavDomainTransition>& first,
               const std::vector<NavDomainTransition>& second) {
    if (first.size() != second.size())
        return false;
    for (std::size_t index = 0; index < first.size(); ++index) {
        const auto& a = first[index];
        const auto& b = second[index];
        if (a.id != b.id || a.fromProvider != b.fromProvider || a.toProvider != b.toProvider
            || a.entry != b.entry || a.exit != b.exit || a.userData != b.userData
            || a.constraint.guidePoints != b.constraint.guidePoints)
            return false;
    }
    return true;
}

bool invalidReplacement() {
    MultiDomainPlanner planner;
    const auto original = std::make_shared<Provider>();
    const auto first = planner.registerProvider(original);
    const auto second = planner.registerProvider(original);
    const auto links = planner.transitions();
    if (!first || !second || links.empty())
        return false;
    const auto wrongDomain = std::make_shared<Provider>(navigation_domains::surface);
    if (planner.replaceProvider(*first, wrongDomain) || !sameLinks(planner.transitions(), links))
        return false;
    auto transaction = planner.beginGraphTransaction();
    if (planner.replaceProvider(*first, wrongDomain) || planner.provider(*first) != original
        || !sameLinks(planner.transitions(), links))
        return false;
    transaction.commit();
    return sameLinks(planner.transitions(), links);
}

bool sweep(Mutation mutation, bool automatic) {
    std::size_t failures{};
    for (std::size_t ordinal = 0; ordinal < 512; ++ordinal) {
        NavigationTransitionGenerationSettings settings;
        settings.validateEndpoints = false;
        MultiDomainPlanner planner(settings);
        if (!automatic)
            planner.disableAutomaticTransitions();
        const auto original = std::make_shared<Provider>();
        const auto replacement = std::make_shared<Provider>();
        const auto first = planner.registerProvider(original);
        const auto second = planner.registerProvider(original);
        if (!first || !second)
            return false;
        NavDomainTransition link;
        link.fromProvider = *first;
        link.toProvider = *second;
        link.entry = {1, 1, 1};
        link.exit = {2, 2, 2};
        link.constraint.guidePoints = {link.entry, link.exit};
        const auto id = planner.addTransition(link);
        if (!id)
            return false;
        const auto ids = planner.providerIds();
        const auto links = planner.transitions();
        const auto report = planner.lastAutomaticTransitionReport();
        const auto apply = [&] {
            switch (mutation) {
                case Mutation::addProvider:
                    return planner.registerProvider(replacement).has_value();
                case Mutation::replaceProvider:
                    return planner.replaceProvider(*first, replacement);
                case Mutation::removeProvider:
                    return planner.unregisterProvider(*second);
                case Mutation::addLink:
                    return planner.addTransition(link).has_value();
                case Mutation::updateLink:
                    link.id = *id;
                    link.userData = 42;
                    return planner.updateTransition(link);
                case Mutation::removeLink:
                    return planner.removeTransition(*id);
                case Mutation::enableAutomatic:
                    return planner.enableAutomaticTransitions(settings);
                case Mutation::disableAutomatic:
                    planner.disableAutomaticTransitions();
                    return true;
                case Mutation::refreshAutomatic:
                    static_cast<void>(planner.refreshAutomaticTransitions());
                    return true;
                case Mutation::clear:
                    planner.clear();
                    return true;
            }
            return false;
        };
        remaining = ordinal;
        injected = false;
        armed = true;
        bool returned{};
        bool refused{};
        try {
            returned = apply();
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        armed = false;
        if (!injected) {
            std::cout << "mutation=" << static_cast<int>(mutation) << " auto=" << automatic
                      << " failed allocations=" << failures << '\n';
            // A tool replacing our allocation hook must not turn the fault sweep into a no-op.
            return returned && !refused && failures > 0;
        }
        ++failures;
        if (!refused || returned || planner.providerIds() != ids
            || !sameLinks(planner.transitions(), links) || planner.provider(*first) != original
            || planner.provider(*second) != original
            || planner.automaticTransitionsEnabled() != automatic
            || planner.lastAutomaticTransitionReport().generatedTransitions
                   != report.generatedTransitions) {
            std::cerr << "published state changed after refusal: mutation="
                      << static_cast<int>(mutation) << " auto=" << automatic
                      << " allocation=" << ordinal << '\n';
            return false;
        }
        // Transactional getters reveal working state hidden behind the old reader snapshot.
        {
            auto transaction = planner.beginGraphTransaction();
            if (planner.providerIds() != ids || !sameLinks(planner.transitions(), links)
                || planner.provider(*first) != original || planner.provider(*second) != original) {
                std::cerr << "working state changed after refusal: mutation="
                          << static_cast<int>(mutation) << " auto=" << automatic
                          << " allocation=" << ordinal << '\n';
                return false;
            }
            transaction.commit();
        }
        if (planner.providerIds() != ids || !sameLinks(planner.transitions(), links)
            || planner.provider(*first) != original || planner.provider(*second) != original) {
            std::cerr << "unpublished mutation leaked into the next transaction: mutation="
                      << static_cast<int>(mutation) << " auto=" << automatic
                      << " allocation=" << ordinal << '\n';
            return false;
        }
        if (!apply())
            return false;
    }
    std::cerr << "fault sweep did not reach a successful allocation boundary\n";
    return false;
}
} // namespace

// Replacement allocation operators must not recurse through a C++ owning container.
// NOLINTBEGIN(cppcoreguidelines-no-malloc)
void* operator new(std::size_t bytes) {
    if (armed && remaining-- == 0) {
        armed = false;
        injected = true;
        throw std::bad_alloc{};
    }
    if (void* memory = std::malloc(bytes == 0 ? 1 : bytes))
        return memory;
    throw std::bad_alloc{};
}
void operator delete(void* memory) noexcept {
    std::free(memory);
}
void operator delete(void* memory, std::size_t) noexcept {
    std::free(memory);
}
// NOLINTEND(cppcoreguidelines-no-malloc)

int main() {
    bool ok = invalidReplacement();
    if (!ok)
        std::cerr << "invalid replacement removed generated links\n";
    for (const auto mutation : {Mutation::addProvider,
                                Mutation::replaceProvider,
                                Mutation::removeProvider,
                                Mutation::addLink,
                                Mutation::updateLink,
                                Mutation::removeLink,
                                Mutation::enableAutomatic,
                                Mutation::disableAutomatic,
                                Mutation::refreshAutomatic,
                                Mutation::clear})
        for (const bool automatic : {false, true})
            ok &= sweep(mutation, automatic);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
