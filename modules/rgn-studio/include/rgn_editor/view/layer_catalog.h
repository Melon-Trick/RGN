#pragma once
#include <array>
#include <cstddef>

#include <rgn_editor/view/view_options.h>

namespace rgn_editor {
struct LayerDefinition {
    // Stable scene key, independent of presentation. Preserve legacy spellings.
    const char* key;
    const char* label;
    const char* explanation;
    std::array<float, 3> color;
    bool initial;
};
inline constexpr std::array<LayerDefinition, static_cast<std::size_t>(Layer::count)>
    layerDefinitions{
        {{"Terrain", "Terrain", "Surface source", {.42F, .51F, .60F}, true},
         {"Aretes", "Aretes", "Triangles du terrain", {.22F, .29F, .36F}, false},
         {"Sommets", "Sommets", "Positions des vertices", {.94F, .78F, .34F}, false},
         {"Navmesh", "Navmesh", "Triangles navigables detailles", {.12F, .72F, .68F}, false},
         {"Corridors", "Corridors", "Surface empruntee par la route", {.16F, .83F, .62F}, true},
         {"Tuiles", "Tuiles", "Tuiles / volumes / graphes natifs", {.58F, .50F, .95F}, false},
         {"Liens", "Liens", "Sauts, chutes et passages guides", {.95F, .35F, .62F}, false},
         {"Chemins", "Chemins", "Points avant lissage", {.2F, .8F, 1.F}, false},
         {"Acteurs", "Acteurs", "Corps et destinations", {.96F, .80F, .39F}, true},
         {"Vitesses", "Vitesses", "Vitesse appliquee", {.95F, .96F, .97F}, false},
         {"Avoidance", "Avoidance", "Rayon de perception des voisins", {.68F, .49F, .91F}, false},
         {"Traces", "Traces", "Positions executees", {.98F, .51F, .28F}, false},
         {"Limites", "Limites", "Bornes du monde", {.52F, .58F, .70F}, false},
         {"Voxels", "Voxels", "Voxels solides / colonnes Ground", {.65F, .43F, .82F}, false},
         {"Regions", "Regions", "Regions natives : une teinte par ID", {.7F, .5F, .8F}, false},
         {"Programme", "Programme", "Objectifs demandes (pointilles)", {.8F, .45F, 1.F}, false},
         {"Detail corridor",
          "Detail corridor",
          "Triangles de la route retenue",
          {.16F, .83F, .62F},
          false},
         {"Trajectoire", "Trajectoire", "Courbe native suivie", {.98F, .65F, .25F}, true},
         {"Axes dynamiques",
          "Axes dynamiques",
          "Avant cyan, haut orange du modele",
          {.2F, .8F, 1.F},
          false},
         {"Trafic", "Trafic", "Zones de cout des agents observes", {1.F, .35F, .1F}, false},
         {"Reservations", "Reservations", "Trajets alloues dans le temps", {.8F, .4F, 1.F}, false},
         {"Champ", "Champ", "Directions calculees vers l'objectif", {.3F, .9F, .85F}, false}}};

} // namespace rgn_editor
