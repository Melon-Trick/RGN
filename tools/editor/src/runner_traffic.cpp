#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include <bts_editor/actor_body.h>
#include <bts_editor/runner.h>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/planning/coordination/navigation_congestion.h"
#include "bts_editor/document.h"

namespace bts_editor {
bool Runner::collectTraffic(const Document& document, bool initial) {
    if (!traffic_ || !std::isfinite(document.trafficPadding) || document.trafficPadding < 0
        || !std::isfinite(document.trafficPressure) || document.trafficPressure < 0
        || !std::isfinite(document.trafficInterval) || document.trafficInterval <= 0
        || document.trafficSettings.scope != beyond_the_stars::CongestionScope::world
        || document.revision == std::numeric_limits<std::uint64_t>::max()) {
        message = "Configuration de trafic invalide";
        return false;
    }
    std::vector<beyond_the_stars::NavigationCongestionObservation> rows;
    rows.reserve(document.actors.size());
    for (std::size_t i = 0; i < document.actors.size(); ++i) {
        const auto& definition = document.actors[i];
        if (!definition.enabled)
            continue;
        const auto position = initial ? definition.start : actors_.at(i).position;
        rows.push_back({i + 1,
                        actorBounds(position, definition.profile.radius, definition.profile.height)
                            .expanded(document.trafficPadding),
                        document.trafficPressure,
                        seconds});
    }
    if (!traffic_->collect({beyond_the_stars::navigation_domains::ground, 1, document.revision + 1},
                           seconds,
                           rows)) {
        message = "Collecte de trafic refusee";
        return false;
    }
    ++trafficCollections;
    nextTrafficCollection_ = seconds + document.trafficInterval;
    return true;
}
} // namespace bts_editor
