// The same source is compiled with each revision's headers and static library.
#include <beyond_the_stars/engine/managed_navigation_provider.h>
#include <beyond_the_stars/engine/world/navigation_reference_frame_system.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <iostream>
#include <memory>
using namespace beyond_the_stars;
class Source final : public INavigationProvider {
public:
    mutable int calls{};
    std::uint64_t generation{};
    NavDomain domain() const noexcept override { return navigation_domains::ground; }
    bool valid() const noexcept override { return true; }
    Aabb bounds() const noexcept override { return {{-100,-100,-100},{100,100,100}}; }
    std::uint64_t revision() const noexcept override { return generation; }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        ++calls; Path path; path.points = {{start},{goal}};
        path.length = distance(start,goal); path.cost = path.length;
        return {PathStatus::success,std::move(path),{}};
    }
};
int main() {
    auto source = std::make_shared<Source>();
    auto frame = std::make_shared<NavigationReferenceFrameProvider>(1,source,NavigationTransform{});
    engine_detail::ManagedNavigationProvider cache(frame,{},8,1'000'000);
    const Vec3 start{0,0,0}, goal{5,0,0};
    if (!cache.findPath(start,goal) || !cache.findPath(start,goal) || source->calls != 1) return 2;
    NavigationTransform transform; transform.translation={3,0,0};
    if (!frame->update(transform) || !cache.findPath(start,goal)) return 2;
    const bool frameInvalidated = source->calls == 2;
    ++source->generation;
    if (!cache.findPath(start,goal)) return 2;
    const bool sourceInvalidated = source->calls == 3;
    std::cout << "frame_invalidated=" << frameInvalidated << "\nsource_invalidated=" << sourceInvalidated << '\n';
    return frameInvalidated && sourceInvalidated ? 0 : 1;
}
