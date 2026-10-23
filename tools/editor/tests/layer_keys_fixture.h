#pragma once
#include <array>
#include <string_view>

namespace editor_tests {
// Independent expected wire names; presentation edits must not rewrite fixtures.
inline constexpr std::array<std::string_view, 22> legacyLayerKeys{
    "Terrain",         "Aretes",  "Sommets",      "Navmesh",   "Corridors",       "Tuiles",
    "Liens",           "Chemins", "Acteurs",      "Vitesses",  "Avoidance",       "Traces",
    "Limites",         "Voxels",  "Regions",      "Programme", "Detail corridor", "Trajectoire",
    "Axes dynamiques", "Trafic",  "Reservations", "Champ"};
} // namespace editor_tests
