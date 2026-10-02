#include <rgn/engine/registry/compiled_query_pipeline.h>
#include <rgn/engine/world/navigation_modifier_system.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_query_observer.h>
#include <rgn/world/volume/volume_build_region.h>

#include <memory>
#include <type_traits>

namespace {

class NoopObserver final : public rgn::NavigationQueryObserver {
public:
    void expanded(rgn::VolumeId, rgn::Int3, float) noexcept override {}
};

} // namespace

int main() {
    static_assert(std::is_convertible_v<rgn::Aabb, rgn::VolumeBuildRegion>);
    static_assert(std::is_convertible_v<std::shared_ptr<const rgn::NavigationModifierSnapshot>,
                                        rgn::NavigationModifierQueryFilter>);
    static_assert(std::is_polymorphic_v<NoopObserver>);
    const rgn::NavigationPipelineCompileResult result;
    return result.error == rgn::NavigationPipelineCompileError::none ? 0 : 1;
}
