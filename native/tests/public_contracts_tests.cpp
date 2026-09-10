#include <beyond_the_stars/engine/registry/compiled_query_pipeline.h>
#include <beyond_the_stars/engine/world/navigation_modifier_system.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_query_observer.h>
#include <beyond_the_stars/world/volume/volume_build_region.h>

#include <memory>
#include <type_traits>

namespace {

class NoopObserver final : public beyond_the_stars::NavigationQueryObserver {
public:
    void expanded(beyond_the_stars::VolumeId, beyond_the_stars::Int3, float) noexcept override {}
};

} // namespace

int main() {
    static_assert(
        std::is_convertible_v<beyond_the_stars::Aabb, beyond_the_stars::VolumeBuildRegion>);
    static_assert(
        std::is_convertible_v<std::shared_ptr<const beyond_the_stars::NavigationModifierSnapshot>,
                              beyond_the_stars::NavigationModifierQueryFilter>);
    static_assert(std::is_polymorphic_v<NoopObserver>);
    const beyond_the_stars::NavigationPipelineCompileResult result;
    return result.error == beyond_the_stars::NavigationPipelineCompileError::none ? 0 : 1;
}
