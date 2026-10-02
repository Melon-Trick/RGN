#pragma once
#include <array>
#include <cstddef>

#include <rgn_editor/view/view_options.h>

namespace rgn_editor {
struct LayerDefinition {
    const char* name;
    const char* explanation;
    std::array<float, 3> color;
    bool initial;
};
inline constexpr std::array<LayerDefinition, static_cast<std::size_t>(Layer::count)>
    layerDefinitions{
        {{"Terrain", "Surface source", {.42F, .51F, .60F}, true},
         {"Aretes", "Triangles du terrain", {.22F, .29F, .36F}, false},
         {"Sommets", "Positions des vertices", {.94F, .78F, .34F}, false},
         {"Navmesh", "Triangles navigables detailles", {.12F, .72F, .68F}, false},
         {"Corridors", "Surface empruntee par la route", {.16F, .83F, .62F}, true},
         {"Tuiles", "Tuiles / volumes / graphes natifs", {.58F, .50F, .95F}, false},
         {"Liens", "Sauts, chutes et passages guides", {.95F, .35F, .62F}, false},
         {"Chemins", "Points avant lissage", {.2F, .8F, 1.F}, false},
         {"Acteurs", "Corps et destinations", {.96F, .80F, .39F}, true},
         {"Vitesses", "Vitesse appliquee", {.95F, .96F, .97F}, false},
         {"Avoidance", "Rayon de perception des voisins", {.68F, .49F, .91F}, false},
         {"Traces", "Positions executees", {.98F, .51F, .28F}, false},
         {"Limites", "Bornes du monde", {.52F, .58F, .70F}, false},
         {"Voxels", "Voxels solides / colonnes Ground", {.65F, .43F, .82F}, false},
         {"Regions", "Regions natives : une teinte par ID", {.7F, .5F, .8F}, false},
         {"Programme", "Objectifs demandes (pointilles)", {.8F, .45F, 1.F}, false},
         {"Detail corridor", "Triangles de la route retenue", {.16F, .83F, .62F}, false},
         {"Trajectoire", "Courbe native suivie", {.98F, .65F, .25F}, true},
         {"Axes dynamiques", "Avant cyan, haut orange du modele", {.2F, .8F, 1.F}, false},
         {"Trafic", "Zones de cout des agents observes", {1.F, .35F, .1F}, false},
         {"Reservations", "Trajets alloues dans le temps", {.8F, .4F, 1.F}, false},
         {"Champ", "Directions calculees vers l'objectif", {.3F, .9F, .85F}, false}}};

} // namespace rgn_editor
