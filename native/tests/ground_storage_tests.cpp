#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <ground_builder_allocation.h>
#include <iostream>
#include <limits>

namespace {
bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}
int calls{};
int rejected{-1};
int blocks{};
rgnGroundBuildAllocHint lastHint{};
void* allocate(std::size_t bytes, rgnGroundBuildAllocHint hint) {
    lastHint = hint;
    if (calls++ == rejected)
        return nullptr;
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): compatible with the default free hook.
    void* result = std::malloc(bytes);
    if (result)
        ++blocks;
    return result;
}
void deallocate(void* data) {
    --blocks;
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): matches allocate and the default allocator.
    std::free(data);
}
struct Hook final {
    explicit Hook(int reject = -1) {
        calls = 0;
        rejected = reject;
        rgnGroundBuildAllocSetCustom(allocate, deallocate);
    }
    ~Hook() {
        rgnGroundBuildAllocSetCustom(nullptr, nullptr);
    }
    Hook(const Hook&) = delete;
    Hook& operator=(const Hook&) = delete;
    Hook(Hook&&) = delete;
    Hook& operator=(Hook&&) = delete;
};
template <class Operation>
bool storageRefuses(Operation operation) {
    try {
        operation();
    } catch (const rgnGroundBuildStorageFailure&) {
        return true;
    }
    return false;
}
using Ints = rgnGroundBuildTempVector<int>;
bool ordinary() {
    Hook hook;
    bool ok = true;
    {
        Ints values;
        ok &=
            require(values.begin() == values.end() && values.data() == nullptr, "empty iterators");
        Ints emptyCopy(values);
        values.assign(nullptr, nullptr);
        ok &= require(calls == 0, "empty copies never allocate");
        values.resize(3);
        ok &= require(values[0] == 0 && values[2] == 0, "initialized default scalars");
        values[0] = 7;
        values.push_back(values[0]);
        ok &= require(values.size() == 4 && values.capacity() == 6 && values.back() == 7,
                      "growth and aliased push");
        values.resize(9, values[0]);
        ok &= require(values.capacity() == 12 && values.back() == 7, "aliased resize");
        values.assign(values.data() + 2, values.data() + 5);
        ok &= require(values.size() == 3 && values[0] == 0 && values[2] == 7,
                      "overlapping range assignment");
        values.assign(5, values.back());
        Ints copied(values);
        copied[0] = 99;
        ok &= require(values[0] == 7 && copied[0] == 99, "independent deep copy");
        values.clear();
        ok &= require(values.capacity() == 12 && values.empty(), "clear retains storage");
        rgnGroundBuildPermVector<int> permanent(2, 5);
        ok &= require(lastHint == RGN_GROUND_BUILD_ALLOC_PERM && permanent[1] == 5,
                      "allocation lifetime hint");
        values.swap(copied);
        values.pop_back();
        ok &= require(values.size() == 4 && copied.empty(), "swap/pop lifetime");
    }
    return require(blocks == 0, "ordinary storage reclaimed") && ok;
}
bool refusal() {
    bool ok = true;
    for (int operation = 0; operation < 6; ++operation) {
        Hook hook;
        {
            Ints values(2, 7);
            const auto* original = values.data();
            const int retained = blocks;
            rejected = calls;
            const std::array<int, 3> range{8, 9, 10};
            const bool refused = operation == 0 ? !values.reserve(8) : storageRefuses([&] {
                if (operation == 1)
                    values.resize(8, values[0]);
                if (operation == 2)
                    values.push_back(values[0]);
                if (operation == 3)
                    values.assign(range.data(), range.data() + range.size());
                if (operation == 4)
                    values.assign(1, values[0]);
                if (operation == 5) {
                    // Exercise the allocating copy constructor under a rejected allocation.
                    // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
                    Ints copied(values);
                }
            });
            ok &= require(refused && values.data() == original && values.size() == 2
                              && values.capacity() == 2 && values[0] == 7 && values[1] == 7
                              && blocks == retained,
                          "failed operation must preserve the complete old vector");
        }
        ok &= require(blocks == 0, "failed operation leaks no storage");
    }
    Hook hook(0);
    ok &= require(storageRefuses([] { Ints values(2); }), "sized constructor refusal");
    return require(blocks == 0, "constructor refusal leaks no storage") && ok;
}
struct ElementFailure final {};
struct Element final {
    static inline int alive{};
    static inline int copies{};
    static inline int failAt{-1};
    int value{};
    Element() {
        ++alive;
    }
    explicit Element(int number) : value(number) {
        ++alive;
    }
    Element(const Element& other) : value(other.value) {
        if (copies++ == failAt)
            throw ElementFailure{};
        ++alive;
    }
    ~Element() {
        --alive;
    }
    Element& operator=(const Element&) = delete;
    Element(Element&&) = delete;
    Element& operator=(Element&&) = delete;
};
bool elementFailures() {
    Hook hook;
    bool ok = true;
    for (bool grow : {false, true}) {
        for (int failure = 0; failure < (grow ? 5 : 3); ++failure) {
            rgnGroundBuildTempVector<Element> values(2, Element(7));
            if (!grow && !values.reserve(8))
                return false;
            const auto* original = values.data();
            const auto capacity = values.capacity();
            const auto retained = blocks;
            Element::copies = 0;
            Element::failAt = failure;
            bool refused = false;
            try {
                values.resize(5, values[0]);
            } catch (const ElementFailure&) {
                refused = true;
            }
            Element::failAt = -1;
            ok &= require(refused && values.data() == original && values.size() == 2
                              && values.capacity() == capacity && Element::alive == 2
                              && blocks == retained && values[0].value == 7,
                          "throwing copy rolls back appended tail and grown prefix");
        }
    }
    // A failure in the second nested copy must reclaim the outer buffer and the
    // first completed child. reserve alone translates the private marker to bool.
    for (int failure = 0; failure < 3; ++failure) {
        rgnGroundBuildTempVector<Ints> outer;
        Ints child(2, 5);
        outer.push_back(child);
        outer.push_back(child);
        const auto retained = blocks;
        const auto* original = outer.data();
        rejected = calls + failure;
        ok &= require(!outer.reserve(8) && outer.data() == original && outer.size() == 2
                          && outer[1][1] == 5 && blocks == retained,
                      "nested allocation failure reclaims all uncommitted children");
        rejected = -1;
    }
    return require(blocks == 0 && Element::alive == 0, "nested destructors balance") && ok;
}
bool limits() {
    Hook hook;
    Ints values(1, 7);
    const auto* original = values.data();
    const int before = calls;
    bool ok = require(!values.reserve(-1), "negative reservation refused");
    for (auto count :
         {rgnGroundBuildSizeType(-1), std::numeric_limits<rgnGroundBuildSizeType>::max()}) {
        ok &= require(storageRefuses([&] { values.resize(count); }) && storageRefuses([&] {
                          values.assign(count, values[0]);
                      }) && !values.reserve(count),
                      "unrepresentable element/byte count refused before allocation");
    }
    return require(calls == before && values.data() == original && values.size() == 1
                       && values[0] == 7,
                   "invalid counts preserve storage and do not call the allocator")
           && ok;
}
bool publication() {
    using namespace rgn;
    bool ok = true;
    int refusals = 0;
    int optional = 0;
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        for (float scale : {.5F, 2.F}) {
            for (bool sampled : {false, true}) {
                GroundBuildSettings settings;
                settings.cellSize = scale;
                settings.cellHeight = scale;
                settings.agentRadius = 0;
                settings.agentHeight = scale;
                settings.minimumRegionSize = 0;
                settings.mergedRegionSize = 0;
                settings.maximumGeneratedLinks = 0;
                settings.maximumInspectionCells = 0;
                settings.detailSampleDistance = sampled ? 1.F : 0.F;
                settings.regionPartitioning = mode;
                const Vec3 a{-13 * scale, 7 * scale, 3 * scale};
                const Vec3 b{a.x + 16 * scale, a.y, a.z};
                const Vec3 c{b.x, a.y + 16 * scale, a.z};
                const Vec3 d{a.x, c.y, a.z};
                const TriangleSoup soup({{a, b, c}, {a, c, d}});
                const Aabb bounds{{a.x, a.y, a.z - scale}, {c.x, c.y, a.z + 4 * scale}};
                GroundNavigationProvider provider;
                if (!require(static_cast<bool>(provider.build(soup, bounds, settings)),
                             "published control mesh"))
                    return false;
                int allocations = 0;
                {
                    // Count only the candidate's allocation calls. Existing mesh
                    // storage was created by the compatible default allocator.
                    Hook hook;
                    ok &= require(static_cast<bool>(provider.build(soup, bounds, settings)),
                                  "count candidate allocations");
                    allocations = calls;
                }
                for (int failure = 0; failure < allocations; ++failure) {
                    const auto revision = provider.revision();
                    const auto polygons = provider.field().polygonCount;
                    GroundBuildResult result;
                    {
                        Hook hook(failure);
                        result = provider.build(soup, bounds, settings);
                    }
                    if (result) {
                        ++optional; // Historical optional reserve may fail without aborting.
                    } else {
                        ++refusals;
                        ok &= require(provider.revision() == revision
                                          && provider.field().polygonCount == polygons,
                                      "refusal keeps old published mesh and revision");
                    }
                    ok &= require(static_cast<bool>(
                                      provider.findPath({a.x + 4 * scale, a.y + 4 * scale, a.z},
                                                        {a.x + 12 * scale, a.y + 12 * scale, a.z})),
                                  "admitted route remains usable after fault injection");
                }
            }
        }
    }
    std::cout << "public allocation sweep: " << refusals << " refusals, " << optional
              << " optional-reserve successes\n";
    return ok;
}
} // namespace
int main() {
    bool ok = ordinary();
    ok &= refusal();
    ok &= elementFailures();
    ok &= limits();
    // Public meshes outlive hook registrations; their allocations are not part
    // of the local balance counter. Memcheck checks their complete lifetime.
    ok &= publication();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
