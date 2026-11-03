#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <vector>

namespace rgn_editor {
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
    std::vector<rgn::Vec3> points;
    rgn::Vec3 center{};
    float radius{5}, pauseSeconds{};
    int samples{12}, cycles{}; // Zero cycles means repeat indefinitely.
    bool clockwise{};
    [[nodiscard]] bool valid() const;
    [[nodiscard]] bool repeats() const;
};
[[nodiscard]] std::vector<rgn::Vec3>
behaviorTargets(const Behavior& behavior, rgn::Vec3 start, rgn::Vec3 goal);
} // namespace rgn_editor
