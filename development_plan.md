# Development Plan — BeyondTheStars

## 0. Objectif du plan

Ce document décrit **comment développer le projet proprement**, indépendamment du plan d'architecture navigation.

Le but est d'éviter :

- un prototype impossible à maintenir
- des intégrations de libs trop tôt
- des optimisations sans benchmarks
- une API publique qui change chaque semaine
- du code dépendant d'un moteur
- du multi-plateforme prématuré

Le projet démarre comme :

```text
C++20/23
Linux x86_64
engine-agnostic
library-first
tests + benchmarks dès le début
```

## État d'implémentation — 2026-08-28

Le runtime de production décrit plus bas est implémenté : snapshots immuables,
pool `std::jthread`, priorité, annulation coopérative, échéances, attente maximale,
métriques de file et budgets de recherche. Les mutations d'occupation mettent à
jour localement la hiérarchie et peuvent être persistées sous forme de deltas
ordonnés dans des archives versionnées et vérifiées par checksum.

Le streaming par chunks/invokers alimente un graphe de connectivité global. Les
modificateurs de coût/usage, `MoveTo`/waypoints/tracking avec replan automatique,
actions de transition réservables, diagnostics bornés, contraintes cinématiques
3D, reachability depuis des seeds, génération coarse-to-full, crowd steering et
ABI C stable sont également intégrés dans la cible unique.

Le SDK de plugins natifs est également intégré. Sa frontière binaire est une
ABI C versionnée et header-only, distincte de l'API C++ du runtime. Les plugins
peuvent enregistrer géométrie, planners, coûts, contraintes, heuristiques,
providers et actions. Le chargement est transactionnel ; le déchargement retire
les registries immédiatement puis conserve une lease de bibliothèque pour les
pipelines et adapters encore utilisés.

La cible produit unique est désormais composée de cibles objet privées pour
Foundation, World, Planning, Registries, Providers, Observability, Runtime et
l'ABI C. Ground et avoidance sont chacun séparés entre adapter détenu et
backend intégré. Un contrôle CMake inspecte les includes et refuse les
dépendances ascendantes interdites ; le package installé demeure exclusivement
`BeyondTheStars::Native`.

Validation courante : 28 tests full-stack, 26 tests du core minimal, fuzzing
déterministe des archives, consumer du package installé, ASan/UBSan, job TSan,
benchmark `native-performance` et soak hebdomadaire à 1000 agents. Les prochains
jalons ne doivent plus ajouter un deuxième framework de navigation ; ils portent
sur les adapters externes, le profiling matériel et la stabilisation de l'ABI.

La génération de chunks est également centralisée : les partitions deviennent
des chunks via `NavigationChunkBuilder`, puis l'archive prépare un lot complet
avec extraction des frontières et sélection globale des portails. Le pipeline
est transactionnel et ne modifie jamais ses chunks sources ; l'ancienne
construction manuelle paire par paire a été supprimée pour éviter les topologies
partielles lorsqu'un chunk possède plusieurs voisins.
La cuisson utilise un hash spatial monde avant ses validations géométriques
exactes, puis distribue ces validations par lots bornés. Zéro worker configuré
sélectionne automatiquement la concurrence matérielle, tandis qu'une valeur
explicite rend les benchmarks reproductibles. Le tri reste local à chaque voxel
et un test compare les archives mono-worker et multi-worker octet par octet.
Les statistiques exposent le nombre effectif de workers, de buckets et de
paires candidates, afin de détecter une dégradation algorithmique sans dépendre
uniquement du temps mur de la machine de benchmark. Sur cinq runs WSL Release à
256 chunks, la médiane passe de 58,28 ms avec un worker à 21,05 ms avec les 16
workers automatiques (2,77×), sans changer les 51 000 validations exactes.

Le rebaking incrémental accepte des remplacements identifiés, calcule l'union
des voisinages des anciennes et nouvelles bornes, puis publie une génération
transactionnelle. Un anneau de contexte garantit que la sélection top-N voit
tous les voisins géométriques, tandis que seuls les chunks affectés sont
publiés ; les chunks éloignés conservent leur ownership partagé. La parité avec
un rebuild complet est vérifiée octet par octet, y compris lorsqu'un chunk
change de zone.
Sur cinq runs WSL Release à 256 chunks, un remplacement central évalue 5 chunks,
en rebâtit 3 et en réutilise 253 : médiane 1,703 ms contre 23,068 ms pour le
rebuild complet, soit 13,7×, avec 800 paires candidates au lieu de 51 000.

---

# 1. Structure du repository

```text
/
├── CMakeLists.txt
├── native/
│   ├── include/beyond_the_stars/  # API C++ publique
│   ├── src/                     # implémentation du produit
│   ├── internal/                # contrats privés et backends intégrés
│   ├── tests/
│   └── cmake/
├── README.md
├── third_party.md
├── plan.md
└── development_plan.md
```

Règle :

`native/include/beyond_the_stars/` contient uniquement l'API stable consommable.
Le header d'entrée réduit est `<beyond_the_stars/beyond_the_stars.h>` et le point
d'entrée CMake public est unique : `BeyondTheStars::Native`. L'agrégateur
`<beyond_the_stars/navigation/navigation.h>` est réservé aux applications qui
veulent explicitement toute la surface runtime. L'ABI C autonome s'inclut via
`<beyond_the_stars/native_api.h>`.

Tout le code produit, les backends intégrés, les tests et la composition CMake
restent sous le même root `native/`. Les futurs bindings seront des packages
frères et ne modifieront pas ce contrat C++.

---

# 2. Build system

Utiliser :

```text
CMake
```

Cible initiale :

```text
Linux x86_64
Clang
```

Compiler aussi avec GCC en CI si cela ne complique pas le projet.

Modes :

```text
Debug
Release
RelWithDebInfo
ASan
UBSan
```

Pas de support officiel Windows/macOS avant que le core soit stable.

---

# 3. Gestion des dépendances

Éviter d'ajouter des projets arbitrairement dans le repo.

Stratégie retenue :

```text
sources intégrées par domaine dans native/backends, depuis des commits upstream épinglés
```

Chaque snapshot provient d'un clone puis perd son dossier `.git`. Conserver :

```text
URL + SHA + licence + manifeste de nettoyage
```

Le build reste hors ligne. Les références de branche comme `main` sont interdites. RVO2-3D et Recast
sont construits par notre CMake local ; le CMake amont n'est pas exécuté.

Pour les grosses libs :

```text
option BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE
option BEYONDTHESTARS_NATIVE_ENABLE_GROUND
```

Chaque intégration doit pouvoir être désactivée.

Le core SVO/pathfinding ne doit dépendre d'aucune grosse lib externe obligatoire.

---

# 4. Conventions de code

## Version C++

```text
C++20 minimum
```

Passer à C++23 uniquement pour des fonctionnalités réellement utiles.

## Style

Choisir un style unique :

```text
clang-format
```

et l'appliquer automatiquement.

## Analyse statique

Utiliser :

```text
clang-tidy
```

progressivement.

## Warnings

Objectif :

```text
-Wall
-Wextra
-Wpedantic
```

et zéro warning dans le code du projet.

Ne pas imposer ces flags aux dépendances externes.

---

# 5. Types fondamentaux

Avant Nav3D, définir les types génériques du framework.

Minimum :

```cpp
Vec2
Vec3
Quat
Mat3
Transform
AABB
Ray
Triangle
Sphere
Capsule
```

Décider explicitement :

- float ou double
- unités
- handedness
- convention des axes
- epsilon numérique

Recommandation initiale :

```text
float
mètres
right-handed
Z-up ou Y-up choisi une fois
```

L'API ne doit jamais dépendre des types d'un moteur externe.

---

# 6. ADR — Architecture Decision Records

Toute décision structurante doit être écrite dans :

```text
docs/adr/
```

Exemples :

```text
0001-cpp-core.md
0002-coordinate-system.md
0003-svo-representation.md
0004-threading-model.md
0005-public-api-stability.md
0006-path-cost-model.md
```

Format simple :

```text
Context
Decision
Consequences
Alternatives
```

Cela évite de rediscuter les mêmes choix six mois plus tard.

---

# 7. Phase 1 — Core minimal compilable

Objectif :

avoir une bibliothèque vide mais saine.

Livrables :

- CMake
- target `BeyondTheStars::Native`
- includes publics
- tests
- benchmark executable
- clang-format
- clang-tidy
- sanitizers
- CI
- exemple minimal

Critère de sortie :

```text
clone
cmake
build
test
```

fonctionne proprement sur Linux.

---

# 8. Phase 2 — Geometry abstraction

Créer :

```cpp
class IGeometryProvider;
```

avec accès à :

- triangles
- bounds
- transforms
- dynamic/static flags

Ajouter un provider simple :

```text
TriangleSoupGeometryProvider
```

pour les tests.

Créer également des scènes de test synthétiques :

```text
empty room
corridor
maze
stairs
multi-floor
cave
tunnel
large open volume
moving obstacle
```

---

# 9. Phase 3 — Implémentation du SVO informée par Nav3D

Objectif :

étudier les idées utiles de Nav3D puis les réimplémenter derrière les contrats du noyau.

Ordre recommandé :

1. structures SVO
2. insertion / construction
3. voisinage
4. spatial queries
5. A*
6. Theta*
7. Lazy Theta*
8. chunking
9. dynamic updates
10. tactical features

Ne pas compiler le plugin UE amont ni construire des stubs de types Unreal. Toute reprise de code
doit être isolée, attribuée conformément à la licence MIT et débarrassée de son modèle d'ownership moteur.

Maintenir ce domaine dans :

```text
native/src/navigation
```

sans aucune dépendance moteur.

Critère de sortie :

```text
triangle soup
   ->
SVO
   ->
path query
   ->
valid 3D path
```

---

# 10. Phase 4 — Test suite géométrique

Créer des tests déterministes.

Exemples :

```text
path in empty cube
blocked corridor
small agent passes
large agent blocked
vertical tunnel
diagonal shortcut
multi-floor connection
dynamic obstacle insertion
dynamic obstacle removal
```

Chaque bug de navigation doit créer un test de régression.

Règle :

```text
bug corrigé sans test = correction incomplète
```

---

# 11. Phase 5 — Benchmarks de référence

Créer un benchmark suite dès que le SVO fonctionne.

Mesurer séparément :

```text
SVO build time
memory usage
node count
path query latency
nodes expanded
dynamic update latency
path smoothing latency
```

Datasets :

```text
tiny
small
medium
large
stress
```

Toujours enregistrer :

- commit hash
- compiler
- flags
- machine
- dataset
- paramètres agent

Ne jamais dire "plus rapide" sans benchmark reproductible.

---

# 12. Phase 6 — Path object stable

Créer une représentation de chemin indépendante du planner.

```cpp
struct NavPathPoint
{
    Vec3 Position;
};

struct NavPath
{
    std::vector<NavPathPoint> Points;
    float TotalCost;
};
```

Puis étendre progressivement :

```text
clearance
semantic tags
domain
action
estimated time
```

Le gameplay ne doit jamais recevoir directement des nodes SVO.

---

# 13. Phase 7 — Cost / Constraints API

Implémenter la couche définie dans `plan.md`.

Créer :

```cpp
INavigationConstraint
INavigationCostTerm
NavigationPreferenceProfile
NavSearchContext
```

Premiers coûts :

```text
DistanceCost
ClearanceCost
TurnCost
VerticalCost
SemanticCost
```

Premières contraintes :

```text
AgentRadiusConstraint
AgentHeightConstraint
DomainConstraint
SemanticRestrictionConstraint
```

---

# 14. Phase 8 — HumanNatural

Créer le premier profil comportemental complet :

```text
HumanNatural
```

Benchmark qualitatif sur des scènes spécialement conçues :

```text
wide corridor vs narrow shortcut
straight route vs zigzag shortcut
stairs vs flat detour
centered passage vs wall hugging
door/corridor route vs odd geometric shortcut
```

Le framework doit pouvoir produire :

```text
Shortest
HumanNatural
HumanFastest
HumanSafe
```

sur la même scène.

---

# 15. Phase 9 — Path smoothing

Ajouter dans cet ordre :

1. line-of-sight shortcutting
2. clearance-aware shortcutting
3. spline optionnelle
4. curvature constraints optionnelles

Chaque smoothing doit garantir :

```text
collision-free
clearance-valid
constraint-valid
```

Ne jamais modifier silencieusement un chemin au point de violer le planner.

---

# 16. Phase 10 — Path follower de référence

Même si le framework n'est pas un moteur, fournir un follower de référence.

Il sert :

- aux examples
- aux tests
- à l'avoidance
- à valider les trajectories

Interfaces :

```cpp
DesiredMotion Follow(
    const AgentState& Agent,
    const NavPath& Path,
    float DeltaTime
);
```

Pas de dépendance à une physique externe.

---

# 17. Phase 11 — RVO2-3D

Intégrer ORCA derrière une interface :

```cpp
class ILocalAvoidance
{
public:
    virtual Vec3 ComputeVelocity(...) = 0;
};
```

Le backend RVO2-3D devient :

```text
ReciprocalAvoidanceBackend
```

Tests :

```text
head-on
crossing
corridor
swarm
bottleneck
100 agents
1000 agents
```

Mesurer :

```text
frame cost
collisions
deadlocks
average delay
```

---

# 18. Phase 12 — Dynamic navigation

Formaliser trois niveaux :

```text
LocalAvoidance
PartialReplan
FullReplan
```

Définir les règles de déclenchement.

Ajouter des tests :

```text
door closes
moving wall
temporary crowd
corridor permanently blocked
```

Ne pas ajouter D* Lite avant de mesurer les limites du replan existant.

---

# 19. Phase 13 — Semantic navigation

Ajouter :

```text
NavSemantic
NavAreaMetadata
NavAction
```

Supporter :

```text
Door
Stairs
Water
Road
Air
Vent
Cover
Danger
Restricted
```

Le semantic layer doit être indépendant du SVO.

---

# 20. Phase 14 — Recast adapter

Seulement une fois l'API publique suffisamment stable.

Créer :

```text
GroundNavigationProvider
```

qui produit le même :

```text
NavPath
```

que Nav3D.

But :

```text
caller
   |
   v
INavigationProvider
   |
   +-- SVOProvider
   +-- GroundProvider
```

---

# 21. Phase 15 — Multi-domain planner

Créer un graphe haut niveau de providers.

Exemple :

```text
ground
  ->
ladder
  ->
surface
  ->
jump
  ->
volume
```

Implémenter :

```text
NavDomain
NavTransition
NavAction
```

Le planner haut niveau choisit :

- provider
- transition
- ordre des segments

---

# 22. Phase 16 — Surface navigation

Évaluer d'abord TileNav.

Décision après prototype :

```text
adapter
fork
rewrite
```

Tests :

```text
wall
ceiling
curved surface
gravity transition
surface -> volume
```

---

# 23. Phase 17 — OMPL / FCL

Intégrer uniquement après que le framework de base fonctionne.

Créer une interface :

```cpp
ITrajectoryPlanner
```

OMPL devient un backend optionnel.

Utiliser pour :

- véhicules
- rayons de braquage
- orientation contrainte
- cinématique complexe

FCL est intégré derrière la validation d'état / collision.

Ne jamais imposer OMPL à un simple humain ou drone libre.

---

# 24. Threading model

Décider explicitement :

```text
sync API
async job API
```

Exemple :

```cpp
NavPath FindPath(...);

NavQueryHandle FindPathAsync(...);
```

Règles :

- aucune callback appelée sous lock interne
- ownership explicite
- données read-only partagées
- updates spatialement localisés
- profiler contention

Commencer simple.

Ne pas créer un job system maison si `std::jthread` / pool minimal suffit.

---

# 25. Memory strategy

Mesurer avant d'optimiser.

Mais prévoir :

- contiguous storage
- stable IDs
- pools pour nodes fréquents
- éviter les allocations dans la boucle A*
- allocateur injectable plus tard

Ne pas exposer les pointeurs internes dans l'API publique.

---

# 26. Error handling

Pour le core :

```text
exceptions désactivables
```

Préférence API publique :

```cpp
Result<T, NavError>
```

ou équivalent léger.

Erreurs explicites :

```text
InvalidStart
InvalidGoal
NoPath
UnsupportedCapability
OutOfMemory
Cancelled
InvalidGeometry
```

---

# 27. Logging / diagnostics

Créer une abstraction simple :

```cpp
ILogger
```

Niveaux :

```text
Trace
Debug
Info
Warning
Error
```

Ajouter un mode debug query donnant :

```text
expanded nodes
final cost
cost breakdown
chosen domains
rejected constraints
timings
```

C'est essentiel pour comprendre pourquoi un agent a choisi un chemin.

---

# 28. Visual debugging

Créer un format de debug indépendant du renderer :

```cpp
DebugLine
DebugPoint
DebugBox
DebugText
```

Le framework produit les primitives.

L'application décide comment les dessiner.

Visualisations :

- SVO
- occupied/free
- clearance
- expanded nodes
- final path
- semantic areas
- cost heatmap
- ORCA velocity
- replans

---

# 29. API stability policy

Pendant :

```text
0.x
```

l'API peut changer.

À partir de :

```text
1.0
```

garantir :

- semantic versioning
- changelog
- deprecation period
- public headers clairement identifiés

Ne pas promettre la stabilité trop tôt.

---

# 30. Versioning

Utiliser :

```text
SemVer
```

Exemple :

```text
0.1.0 core math + build
0.2.0 SVO
0.3.0 pathfinding
0.4.0 cost/constraints
0.5.0 avoidance
0.6.0 semantics
0.7.0 ground navigation backend
0.8.0 multi-domain
0.9.0 stabilization
1.0.0 stable public API
```

Ces versions sont des jalons, pas des dates.

---

# 31. Git workflow

Simple :

```text
main
feat/*
fix/*
docs/*
refactor/*
build/*
```

Pas besoin de GitFlow lourd.

Les commits suivent Conventional Commits :

```text
feat(scope): description
fix(scope): description
docs(scope): description
test(scope): description
perf(scope): description
refactor(scope): description
build(scope): description
ci(scope): description
chore(scope): description
```

Une rupture utilise `type(scope)!:` et un pied `BREAKING CHANGE:`. Une mise à jour de dépendance est
isolée dans un commit `build(deps): ...`.

Chaque PR doit idéalement contenir :

- description
- tests
- benchmark si performance
- documentation si API publique
- ADR si décision structurante

---

# 32. CI

Minimum :

```text
build Debug
build Release
unit tests
integration tests
ASan
UBSan
format check
```

Optionnel plus tard :

```text
GCC
Windows
TSan
coverage
```

Le CI ne doit pas devenir un projet à lui seul.

---

# 33. Testing pyramid

## Unit

- maths
- coûts
- contraintes
- SVO helpers

## Integration

- geometry -> SVO
- SVO -> path
- path -> smoothing
- follower -> avoidance

## Scenario

- scènes complètes
- agents multiples
- dynamic updates

## Regression

- chaque bug réel

## Performance

- benchmark suite séparée

---

# 34. Fuzzing

À ajouter lorsque les parsers / geometry ingestion deviennent stables.

Bonnes cibles :

- triangle input
- pathological AABBs
- invalid geometry
- cost callbacks
- graph topology

Option :

```text
libFuzzer
```

---

# 35. Profiling

Choisir au moins :

```text
perf
Tracy
```

ou équivalent.

Instrumenter :

```text
SVO build
neighbor queries
A*
Theta*
smoothing
dynamic update
ORCA
OMPL
```

Toute optimisation importante doit citer :

```text
avant
après
dataset
```

---

# 36. Documentation

Minimum :

```text
README.md
plan.md
development_plan.md
docs/architecture/
docs/api/
examples/
```

Le README doit répondre en moins de deux minutes à :

```text
qu'est-ce que c'est ?
comment compiler ?
comment trouver un chemin ?
comment ajouter un coût custom ?
```

---

# 37. Examples

Créer de petits exécutables indépendants.

```text
example_basic_3d
example_human_preferences
example_dynamic_obstacle
example_avoidance_swarm
example_multi_domain
example_vehicle_ompl
```

Les examples servent aussi de tests manuels.

---

# 38. Définition de "Done"

Une feature n'est terminée que si :

- code compilé
- tests présents
- API documentée si publique
- benchmark si sensible aux performances
- debug visualization si pertinent
- aucun TODO critique caché

---

# 39. Roadmap de développement condensée

```text
M0  Repository / CI / types
 |
M1  Geometry abstraction
 |
M2  volumetric SVO foundation
 |
M3  A* / Theta* / Lazy Theta*
 |
M4  Tests + benchmarks sérieux
 |
M5  Cost / constraints / HumanNatural
 |
M6  Smoothing + follower
 |
M7  reciprocal avoidance
 |
M8  Dynamic updates / replanning
 |
M9  Semantic navigation
 |
M10 ground navigation provider
 |
M11 Multi-domain planner
 |
M12 Surface navigation
 |
M13 OMPL + FCL
 |
M14 Stabilisation / profiling
 |
M15 1.0 API
```

---

# 40. Ordre de priorité réel

Ne pas suivre la roadmap aveuglément.

À chaque milestone :

```text
implement
   |
   v
test
   |
   v
benchmark
   |
   v
profile
   |
   v
decide next step
```

Si Nav3D est déjà excellent sur un besoin :

```text
ne pas le réécrire
```

Si une lib existante fait mieux :

```text
l'adapter
```

Si le coût d'intégration dépasse le gain :

```text
ne pas l'ajouter
```

---

# 41. Plateformes

Objectif initial :

```text
Linux x86_64 only
```

Cela permet de se concentrer sur le framework.

Le code doit éviter les dépendances OS inutiles, mais aucune promesse de compatibilité immédiate.

Plus tard :

```text
Windows x86_64
```

si utile.

macOS / ARM / consoles / mobile :

```text
hors scope tant qu'il n'y a pas un besoin réel
```

---

# 42. Stratégie "universelle"

Universalité ne signifie pas :

```text
compiler partout dès le jour 1
```

Universalité signifie :

```text
core sans moteur
API propre
adapters
providers interchangeables
costs custom
constraints custom
bindings possibles
geometry abstraction
movement abstraction
```

C'est ce qui permettra ensuite d'utiliser le framework dans :

- jeu custom
- simulateur
- robotique
- serveur
- outil offline
- moteur maison
- bindings Python/Rust/C#

sans réécrire le cœur.

---

# 43. Décision langage

Décision initiale recommandée :

```text
C++20/23
```

Motif principal :

la majorité des systèmes que nous voulons assembler sont déjà en C++.

Le core reste une bibliothèque indépendante.

Plus tard, exposer une frontière stable :

```text
C ABI
```

si des bindings deviennent nécessaires.

Cela donne :

```text
                  C++ Core
                     |
       +-------------+-------------+
       |             |             |
      C API        Python         Rust/C#
       |           binding        binding
       |
   moteur custom
```

Ne pas créer les bindings avant d'avoir une API C++ suffisamment stable.

---

# 44. Premier sprint technique

Ordre concret :

1. créer le repo CMake ;
2. définir `Vec3`, `AABB`, `Triangle` ;
3. créer `IGeometryProvider` ;
4. créer trois scènes synthétiques ;
5. documenter les invariants SVO observés dans Nav3D ;
6. implémenter le SVO propre derrière `IGeometryProvider` ;
7. faire une première query A* ;
8. ajouter un test ;
9. ajouter un benchmark ;
10. visualiser le résultat dans un petit outil debug.

Le premier vrai milestone est :

```text
triangle mesh
    ->
engine-agnostic SVO
    ->
3D path
```

Avant toute intégration supplémentaire.
