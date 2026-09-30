#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <vector>

namespace bts_editor {
enum class BehaviorKind {
    once,
    pingPong,
    patrol,
    loop,
    circle,
    idle,
    count
};
inline constexpr std::array<const char*, 6> behaviorNames{
    "Trajet simple", "Aller-retour", "Patrouille", "Boucle", "Cercle", "Immobile"};
struct Behavior {
    BehaviorKind kind{BehaviorKind::once};
    std::vector<beyond_the_stars::Vec3> points;
    beyond_the_stars::Vec3 center{};
    float radius{5}, pauseSeconds{};
    int samples{12}, cycles{}; // Zero cycles means repeat indefinitely.
    bool clockwise{};
    [[nodiscard]] bool valid() const;
    [[nodiscard]] bool repeats() const;
};
[[nodiscard]] std::vector<beyond_the_stars::Vec3> behaviorTargets(const Behavior& behavior,
                                                                  beyond_the_stars::Vec3 start,
                                                                  beyond_the_stars::Vec3 goal);
} // namespace bts_editor
