#pragma once

#include <rgn/motion/control/navigation_moving_formation.h>
#include <rgn/planning/coordination/navigation_formation.h>

#include <array>
#include <vector>

namespace rgn_editor {
inline constexpr std::array<const char*, 6> formationNames{
    "Ligne", "Colonne", "Grille", "Chevron", "Cercle", "Places libres"};
struct FormationProgram {
    bool enabled{};
    bool moving{};
    rgn::NavigationMovingFormationSettings motion;
    std::vector<rgn::NavigationTransform> guide;
    rgn::NavigationFormationSettings settings;
    rgn::NavigationTransform frame;
    std::vector<rgn::NavigationFormationSlot> slots;
};
} // namespace rgn_editor
