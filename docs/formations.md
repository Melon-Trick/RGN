# Affectation des formations

`NavigationFormation` (C++) et `FormationJob` (Java) calculent les cibles d'un
groupe, avec affectation de coût total minimal par l'algorithme hongrois
rectangulaire. Ils ne déplacent pas les agents. Les emplacements peuvent venir
d'un motif natif ou du monde hôte. L'ABI C 1.74 transporte les mêmes réglages,
corps, coûts, résultats et demandes d'annulation.

L'ABI 1.90 expose aussi la génération des places avant le calcul des coûts :
`generateFormationLayout` en C++, `bts_navigation_formation_layout` en C,
`formationLayout` en Java avec la même chaîne `FormationSetup`.
[Consommateur Studio, exemples et limites](studio_formations.md).

## Configuration et utilisation

```cpp
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
using namespace beyond_the_stars;

NavigationFormation formation(NavigationFormationSettings{}
    .layout(NavigationFormationShape::wedge)
    .separation(1.5F)
    .passageWidth(1.1F)
    .reassignmentCost(2.0));
const bool accepted = formation.add(NavigationFormationAgent{}
    .identity(1).at({0, 0, 0}).bodyRadius(.3F).speed(2));
if (accepted && formation.execute()) {
    const auto* result = formation.result();
    if (result->status == PathStatus::success) {
        // Route each assignment.position using the agent's actual capabilities.
    }
}
```

```java
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.coordination.FormationAgent;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;

// sdk is an open BeyondTheStars runtime.
try (var formation = sdk.formation(config -> config
        .shape(FormationShape.WEDGE).spacing(1.5f)
        .corridorWidth(1.1f).switchPenalty(2))) {
    formation.add(FormationAgent.configure(agent -> agent
            .id(1).position(new Vec3(0, 0, 0)).radius(.3f).maximumSpeed(2)));
    if (formation.execute(0).status() == PathResultStatus.SUCCESS) {
        var targets = formation.result().assignments();
        // Supply targets to routing and reservations before moving the agents.
    }
}
```

Les tests Java et C++ exercent ces chaînes. Les neuf paramètres sont issus du
[schéma commun](configuration_reference.md) : plafonds d'agents, d'emplacements
et d'évaluations, motif, colonnes, espacement, largeur disponible, marge et coût
de réaffectation. Aucun `build()` terminal n'est nécessaire.

## Motifs, repère et corps

| Motif | Cibles |
| --- | --- |
| `line` / `LINE` | Ligne latérale centrée |
| `column` / `COLUMN` | Colonne derrière l'origine |
| `grid` / `GRID` | Rangées ; dernière rangée centrée |
| `wedge` / `WEDGE` | Chevron, meneur puis suiveurs alternés |
| `circle` / `CIRCLE` | Cercle dont les cordes respectent l'espacement |
| `custom` / `CUSTOM` | Emplacements fournis en coordonnées du monde |

Le repère est le `NavigationTransform` existant : origine, avant et haut. Il
permet aussi des dispositions orientées dans un monde 3D. Les motifs sont
planaires dans ce repère ; les emplacements personnalisés peuvent être 3D.
La largeur est fournie par l'appelant : ce service ne la mesure pas sur le terrain.
Un motif trop large se resserre en grille ou colonne. Un corps trop large produit
`noPath`. Le résultat indique le motif obtenu, le resserrement et les colonnes
(zéro lorsque cette notion ne s'applique pas).

Les motifs utilisent le rayon maximal du groupe. L'espacement effectif vaut au
moins deux fois ce rayon plus la marge configurée. Chaque emplacement personnalisé
déclare son rayon de capacité ; les sphères de capacité doivent être strictement
disjointes. Un agent n'est admissible que si son rayon tient dans la capacité.
Cette règle garantit la séparation des corps aux cibles acceptées, pas pendant
les trajets. Les coordonnées arrondies qui font coïncider des cibles sont refusées.

## Coûts et stabilité

Par défaut, un coût est la distance euclidienne divisée par la vitesse de
l'agent. Une matrice optionnelle remplace ces coûts : lignes dans l'ordre des
agents ajoutés, colonnes dans l'ordre des emplacements. Pour les motifs natifs,
les colonnes suivent leurs identifiants croissants à partir de 1.
Les valeurs doivent être positives ou nulles ; `+infini` interdit une paire.
La matrice est copiée, et une matrice vide rétablit le coût par défaut.

L'appelant peut calculer les coûts avec les [flow fields](incremental_routes.md)
ou les chemins fins, en tenant compte des capacités et du terrain. Le corpus
Recast utilise effectivement les coûts du graphe LPA*, puis vérifie les routes
retenues. Un optimum d'affectation n'est pas un optimum de trajectoires conjointes.

Un identifiant d'emplacement précédent non nul ajoute `switchPenalty` à tout
changement. Pour reformer le groupe, créer une nouvelle requête en fournissant
les positions actuelles et les anciennes affectations. À entrées identiques,
les identifiants ordonnent les égalités ; les résultats conservent l'ordre des
agents d'entrée. La pénalité favorise la stabilité sans imposer une paire devenue
inaccessible.

## Cycle de vie et limites

La requête s'exécute une fois. Un délai invalide ne la démarre pas. Les mutations
après démarrage sont refusées ; `result()` n'est disponible qu'après terminaison.
L'annulation peut chevaucher l'exécution ; les autres opérations et la destruction
doivent être sérialisées. Java fournit cette sérialisation et copie le résultat
hors de la ressource native.

L'affectation hongroise coûte O(N²M), N agents et M emplacements. Les buffers de
travail sont préparés avant les augmentations ; la boucle ne les agrandit pas.
Les plafonds bornent les cardinalités et le travail, avec délai et annulation.
Ce ne sont pas encore des plafonds globaux de mémoire en octets. Tout résultat
incomplet, annulé ou en dépassement de budget reste vide.

Engine et [Studio](studio_formations.md) évaluent les places avec les chemins fins
et leur durée physique, puis publient les objectifs et réservations du groupe
atomiquement. La forme finale est atteinte ; la conservation de cette forme en
mouvement et la coordination par [CBS](multi_agent_planning.md) restent ouvertes.

## Routes avec actions — ABI 1.107

`navigateFormation` conserve ses chaînes de configuration C++/Java. Une observation
peut fournir `.prediction(...)`, comme pour le recalcul réservé. La matrice utilise
alors la prévision complète de la route candidate, avec ses actions ; l'admission
finale utilise le même modèle. Un callback pur peut être appelé simultanément pour
plusieurs places : il doit être déterministe et thread-safe, sans réentrer dans
l'Engine ni modifier le monde, la table ou un corps réel. Java transporte le
callback ; aucun algorithme n'est recopié dans le binding.

L'ABI ajoute `bts_navigation_engine_formation_playback`, avec tableaux de
prédicteurs/contextes, observations modèles et buffer de récupération commun.
Les prédicteurs nuls conviennent aux membres continus d'un groupe mixte.
Un refus de prévision ou d'admission préserve les routes et réservations actives.
Les anciennes entrées C restent compatibles. Une action engagée ne peut pas être
remplacée ; les combinaisons dynamique/action et le freinage en action restent
explicitement refusés.

Référence de l'affectation : H. W. Kuhn, [The Hungarian method for the assignment
problem (1955)](https://doi.org/10.1002/nav.3800020109).
