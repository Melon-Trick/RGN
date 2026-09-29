#pragma once

#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>

#include <array>
#include <vector>

namespace bts_editor {
inline constexpr std::array<const char*, 6> formationNames{
    "Ligne", "Colonne", "Grille", "Chevron", "Cercle", "Places libres"};
struct FormationProgram {
    bool enabled{};
    bool moving{};
    beyond_the_stars::NavigationMovingFormationSettings motion;
    std::vector<beyond_the_stars::NavigationTransform> guide;
    beyond_the_stars::NavigationFormationSettings settings;
    beyond_the_stars::NavigationTransform frame;
    std::vector<beyond_the_stars::NavigationFormationSlot> slots;
};
} // namespace bts_editor
