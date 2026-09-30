#include <algorithm>
#include <chrono>
#include <utility>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "bts_editor/navigation/build.h"
#include "build_work.h"

namespace bts_editor {
namespace build_detail {
bool BuildWork::uses(beyond_the_stars::NavDomain domain) const {
    return std::ranges::any_of(input.actors, [domain](const auto& actor) {
        return actor.enabled && actor.navigationDomain == domain;
    });
}
} // namespace build_detail
namespace {
class NativeNavigationBuilder final : public INavigationBuilder {
public:
    [[nodiscard]] NavigationBuildResult
    build(const NavigationBuildInput& input,
          std::chrono::steady_clock::time_point started) const override {
        build_detail::BuildWork work{input, {}, started};
        if (!work.ground() || !work.volume())
            return std::move(work.result);
        work.inspect();
        work.result.succeeded = true;
        return std::move(work.result);
    }
};
} // namespace
const INavigationBuilder& nativeNavigationBuilder() noexcept {
    static const NativeNavigationBuilder builder;
    return builder;
}
} // namespace bts_editor
