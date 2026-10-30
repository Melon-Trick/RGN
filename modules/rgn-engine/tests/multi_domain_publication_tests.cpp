#include <rgn/navigation/navigation.h>

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <thread>
#include <utility>
#include <vector>

#include "allocation_failure.h"

namespace {
using namespace rgn;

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

bool sameRegistrations(const MultiDomainPlanner& planner,
                       const std::vector<NavProviderId>& ids,
                       const std::vector<NavDomainTransition>& links,
                       const std::shared_ptr<Provider>& original,
                       NavProviderId first,
                       NavProviderId second) {
    return planner.providerIds() == ids && sameLinks(planner.transitions(), links)
           && planner.provider(first) == original && planner.provider(second) == original;
}

bool transactionMembership(bool publishFirst, bool publishSecond, bool reverse) {
    MultiDomainPlanner first, second;
    first.disableAutomaticTransitions();
    second.disableAutomaticTransitions();
    auto& a = reverse ? second : first;
    auto& b = reverse ? first : second;
    const auto provider = std::make_shared<Provider>();
    {
        auto outer = a.beginGraphTransaction();
        const auto one = a.registerProvider(provider);
        if (!one || a.provider(*one) != provider || a.providerIds().size() != 1)
            return false;
        {
            auto other = b.beginGraphTransaction();
            const auto two = b.registerProvider(provider);
            auto nested = a.beginGraphTransaction();
            if (!two || b.provider(*two) != provider || a.provider(*one) != provider)
                return false;
            bool isolated{};
            std::thread reader([&] {
                isolated = a.providerIds().empty() && b.providerIds().empty()
                           && !a.provider(*one) && !b.provider(*two);
            });
            reader.join();
            if (!isolated)
                return false;
            nested.commit();
            if (publishSecond)
                other.commit();
        }
        if (a.provider(*one) != provider || a.providerIds().size() != 1
            || b.providerIds().size() != (publishSecond ? 1U : 0U))
            return false;
        if (publishFirst)
            outer.commit();
    }
    if (a.providerIds().size() != (publishFirst ? 1U : 0U)
        || b.providerIds().size() != (publishSecond ? 1U : 0U))
        return false;
    // Re-entry after both markers were removed cannot inherit another planner's
    // unpublished view, and a rolled-back owner must still be usable.
    auto restarted = a.beginGraphTransaction();
    const auto replacement = a.registerProvider(provider);
    if (!replacement || a.provider(*replacement) != provider)
        return false;
    restarted.commit();
    return a.providerIds().size() == (publishFirst ? 2U : 1U);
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
        allocation_failure::arm(ordinal);
        bool returned{};
        bool refused{};
        try {
            returned = apply();
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        if (!allocation_failure::disarm()) {
            std::cout << "mutation=" << static_cast<int>(mutation) << " auto=" << automatic
                      << " failed allocations=" << failures << '\n';
            // A tool replacing our allocation hook must not turn the fault sweep into a no-op.
            return returned && !refused && failures > 0;
        }
        ++failures;
        if (!refused || returned
            || !sameRegistrations(planner, ids, links, original, *first, *second)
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
            if (!sameRegistrations(planner, ids, links, original, *first, *second)) {
                std::cerr << "working state changed after refusal: mutation="
                          << static_cast<int>(mutation) << " auto=" << automatic
                          << " allocation=" << ordinal << '\n';
                return false;
            }
            transaction.commit();
        }
        if (!sameRegistrations(planner, ids, links, original, *first, *second)) {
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

int main() {
    bool ok = invalidReplacement();
    if (!ok)
        std::cerr << "invalid replacement removed generated links\n";
    for (bool publishFirst : {false, true})
        for (bool publishSecond : {false, true})
            for (bool reverse : {false, true})
                ok &= transactionMembership(publishFirst, publishSecond, reverse);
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
