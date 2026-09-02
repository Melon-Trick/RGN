#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/observability/navigation_query_observer.h> // NOLINT(misc-include-cleaner)
#include <beyond_the_stars/navigation/pathfinding/core/navigation_query_observer.h>
#include <beyond_the_stars/navigation/planning/compiled_query_pipeline.h> // NOLINT(misc-include-cleaner)
#include <beyond_the_stars/navigation/registry/compiled_query_pipeline.h>

#include <type_traits>

namespace {

class NoopObserver final : public beyond_the_stars::NavigationQueryObserver {
public:
    void expanded(beyond_the_stars::VolumeId, beyond_the_stars::Int3, float) noexcept override {}
};

} // namespace

int main() {
    static_assert(std::is_polymorphic_v<NoopObserver>);
    const beyond_the_stars::NavigationPipelineCompileResult result;
    return result.error == beyond_the_stars::NavigationPipelineCompileError::none ? 0 : 1;
}
