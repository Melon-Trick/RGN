# Plan — Navigation 3D Open Source (port fondé sur Nav3D)

## Objectif

Construire une stack de navigation 3D open source complète, avec un **port SVO fondé sur le clone
Nav3D**, puis ajouter uniquement les briques qui apportent un gain mesuré.

Décision ferme : ce dépôt n'est pas un projet Unreal. Nav3D est cloné comme base et ses structures utiles
sont portées ; aucun code dépendant d'Unreal n'entre dans le noyau compilé.

Le projet final s'appelle **BeyondTheStars**. Dans ce plan, le terme fonctionnel
`volume SVO` désigne le domaine volumétrique situé sous `native/src/navigation` ;
ce n'est ni un dépôt séparé, ni une dépendance, ni une seconde API. Le package
C++ est `native`, son API est sous `native/include/beyond_the_stars` et sa cible
CMake unique est `BeyondTheStars::Native`.

Le but final est de couvrir :

- navigation volumétrique 3D
- vol
- nage
- zéro-G
- navigation au sol
- murs / plafonds / surfaces arbitraires
- obstacles dynamiques
- avoidance multi-agent
- gros mondes / streaming
- agents de tailles différentes
- contraintes cinématiques
- véhicules
- trajectoires lissées
- replanification dynamique
- tactical navigation / visibilité / cover
- API commune pour tous les agents

## État consolidé — 2026-08-28

Les sept fondations de runtime prévues pour rapprocher le noyau d'un middleware
de production sont maintenant intégrées dans la cible unique
`BeyondTheStars::Native` :

- snapshots SVO réellement immuables, avec manifeste de révisions ;
- ordonnanceur `std::jthread` prioritaire, annulable et borné ;
- réparation locale de la hiérarchie et remplacement d'occupation par chunk ;
- streaming automatique sous budgets mémoire/nombre de chunks, piloté par invokers ;
- A* cinématique dont l'état contient position et orientation ;
- context steering avec contraintes statiques/dynamiques et récupération de blocage ;
- simulateur déterministe et benchmark Release de la stack assemblée.
- archives monde versionnées avec deltas locaux, graphe global de chunks et
  reconstruction coarse-to-full ;
- modificateurs runtime, `MoveTo`/waypoints/tracking et replanification automatique ;
- exécution réservée des links/actions, diagnostics structurés et debug renderer-agnostic ;
- limites 3D de pitch/virage/vitesse verticale, freinage/jerk et reachability par seeds ;
- ABI C stable pour les futurs bindings, fuzzing des archives, TSan et soak de foule.

Cela termine la surface fonctionnelle du cœur décrite par ce plan. La parité
produit complète avec un middleware commercial reste conditionnée par les soak
tests longue durée, les profils sur grands mondes et les adapters des moteurs
consommateurs ; ces éléments ne doivent pas être confondus avec le core natif.

---

# 1. Base principale : clone Nav3D, port SVO engine-agnostic

Repo :

- `darbycostello/Nav3D`

Éléments à étudier :

- représentation volumétrique du monde
- Sparse Voxel Octree
- pathfinding 3D
- multi-volume
- chunking
- dynamic updates
- World Partition
- tactical regions
- visibilité
- sélection de positions
- séparation entre les idées algorithmiques et leur intégration Unreal

Algorithmes déjà présents :

- A*
- Theta*
- Lazy Theta*

Le module propre `VolumeSVO` doit devenir le **global spatial planner** de la stack. Il peut reprendre des
idées de Nav3D avec provenance documentée, mais pas ses types Unreal.

Il ne faut pas essayer de lui faire gérer directement :

- la physique
- l'avoidance local
- les contraintes cinématiques complexes
- le déplacement précis de l'agent

Architecture :

```text
World Geometry
      |
      v
   VolumeSVO
      |
      v
Global 3D Path
```

---

# 2. Ajouter RVO2-3D / ORCA

Projet :

- `snape/RVO2-3D`

Rôle :

- local avoidance 3D
- évitement agent-agent
- crowd / swarm
- correction locale des vitesses

Pipeline :

```text
VolumeSVO
  |
  v
Global Path
  |
  v
Path Follower
  |
  v
Desired Velocity
  |
  v
RVO2-3D / ORCA
  |
  v
Collision-free Velocity
  |
  v
Movement Component
```

## Gain

`VolumeSVO` trouve le chemin global.

ORCA empêche les agents de se rentrer dedans sans refaire un pathfinding global à chaque interaction.

À intégrer très tôt.

---

# 3. Path follower custom

Créer une couche entre `VolumeSVO` et l'adapter de mouvement.

Responsabilités :

- suivre le chemin produit par `VolumeSVO`
- choisir un lookahead point
- calculer la vitesse désirée
- gérer accélération / décélération
- anticiper les virages
- éviter les oscillations
- envoyer la vitesse souhaitée vers ORCA
- détecter si le chemin devient invalide
- déclencher un replan

Interface approximative :

```cpp
struct FNavDesiredMotion
{
    FVector DesiredVelocity;
    FVector DesiredDirection;

    float DesiredSpeed;
    float RemainingDistance;
};
```

---

# 4. Path smoothing / trajectory smoothing

Theta* donne déjà des chemins plus directs que A*, mais il faut ajouter une vraie couche de smoothing.

Possibilités :

- funnel-like smoothing adapté au volume
- line-of-sight shortcutting
- Catmull-Rom
- Bézier
- B-splines
- clothoids pour véhicules
- optimization par clearance

Pipeline :

```text
Raw VolumeSVO Path
      |
      v
Line-of-Sight Reduction
      |
      v
Spline / Curve
      |
      v
Trajectory
```

Important :

ne jamais lisser un chemin sans refaire des tests de collision / clearance.

---

# 5. Clearance / distance field

Ajouter une notion de distance aux obstacles.

But :

```text
"le voxel est libre"
```

devient :

```text
"le voxel est libre ET possède 180 cm de clearance"
```

Utilités :

- agents de tailles différentes
- éloignement naturel des murs
- chemins plus sûrs
- drones avec envergure
- gros monstres
- véhicules
- smoothing fiable
- coûts de navigation plus intelligents

Option simple :

- stocker un clearance approximatif dans les nodes du SVO

Option avancée :

- ESDF / Euclidean Signed Distance Field

---

# 6. Recast / Detour pour le sol

Ne pas remplacer Recast pour les humanoïdes classiques.

Pour un agent strictement terrestre :

```text
Recast / Detour
```

reste souvent plus efficace qu'un SVO.

Utiliser :

```text
Ground Agent
    |
    v
Recast

Flying Agent
    |
    v
VolumeSVO
```

Puis exposer la même API au gameplay.

---

# 7. Unified Navigation Layer

Créer une abstraction commune.

Exemple :

```cpp
enum class ENavDomain
{
    Ground,
    Volume3D,
    Surface,
    Vehicle,
    Custom
};
```

```cpp
struct FAgentCapabilities
{
    bool Walk;
    bool Fly;
    bool Swim;
    bool Climb;
    bool CrawlOnWalls;

    float Radius;
    float Height;

    float MaxSlope;
    float MaxStep;

    float MaxSpeed;
    float MaxAcceleration;

    float MinTurnRadius;
};
```

API :

```cpp
FNavPath FindPath(
    FVector Start,
    FVector Goal,
    const FAgentCapabilities& Agent
);
```

Le système choisit automatiquement le planner.

```text
                  FindPath()
                      |
          +-----------+-----------+
          |           |           |
          v           v           v
   GroundMesh     VolumeSVO     OMPL
       Ground       Volume     Constrained
```

---

# 8. Surface navigation : murs / plafonds

`VolumeSVO` sait traverser un volume, mais ce n'est pas identique à :

```text
"cet agent doit rester collé à une surface"
```

Cas concernés :

- araignées
- aliens
- robots magnétiques
- créatures qui marchent sur les plafonds
- gravity surfaces

Deux pistes :

### Option A

Adapter / moderniser :

- `darbycostello/TileNav`

### Option B

Créer un graphe de surface depuis la géométrie.

Chaque node contient :

```cpp
struct FSurfaceNavNode
{
    FVector Position;
    FVector Normal;
    float Clearance;
};
```

Connexion seulement si :

- continuité géométrique
- changement de normale acceptable
- clearance suffisante
- capacités agent compatibles

---

# 9. OMPL pour les agents contraints

Projet :

- Open Motion Planning Library

Ne pas utiliser OMPL pour tous les NPC.

L'utiliser seulement lorsque le simple path spatial devient insuffisant.

Exemples :

- voiture
- avion
- drone avec contraintes physiques
- véhicule sous-marin
- agent avec rayon de braquage
- robot articulé
- agent avec contraintes d'orientation

`VolumeSVO` peut trouver un corridor grossier.

OMPL affine à l'intérieur.

```text
VolumeSVO
 |
 v
Broad Corridor
 |
 v
OMPL
 |
 v
Physically Valid Trajectory
```

Espaces intéressants :

- SE(2)
- SE(3)
- Dubins
- Reeds-Shepp
- Dubins 3D
- espaces custom

---

# 10. FCL pour collision avancée

Projet :

- Flexible Collision Library

À ajouter surtout avec OMPL.

Rôle :

- collision mesh-mesh
- primitives
- convexes
- octrees
- distance queries
- continuous collision detection

Pipeline :

```text
OMPL
 |
 v
Candidate State
 |
 v
FCL
 |
 +--> valid
 |
 +--> collision
```

Pas nécessaire pour remplacer toutes les collisions Unreal.

Utiliser FCL uniquement lorsque ça apporte quelque chose au planner.

---

# 11. Replanification dynamique

`VolumeSVO` devra gérer des mises à jour dynamiques du monde via des snapshots cohérents.

Ajouter une couche permettant de distinguer :

### Petit obstacle temporaire

Ne pas refaire le chemin global.

Utiliser :

- ORCA
- steering
- local detour

### Corridor réellement bloqué

Déclencher :

```text
partial replan
```

### Gros changement de monde

Déclencher :

```text
full replan
```

Plus tard, étudier :

- D* Lite
- Lifelong Planning A*
- Anytime D*
- incremental search

Seulement si le profiling montre que les replans complets coûtent trop cher.

---

# 12. Hiérarchical pathfinding

Pour les très gros mondes :

```text
Fine SVO
   |
   v
Chunk Graph
   |
   v
Region Graph
```

Faire d'abord :

```text
Region A
   ->
Region B
   ->
Region C
```

Puis raffiner uniquement les morceaux nécessaires.

Pipeline :

```text
Start
 |
 v
High-level Region Graph
 |
 v
Relevant Chunks
 |
 v
VolumeSVO Fine Search
 |
 v
Final Path
```

Très important pour :

- open world
- longues distances
- gros volumes aériens
- grandes maps spatiales

---

# 13. Navigation costs

Ne pas limiter le pathfinding à :

```text
cost = distance
```

Ajouter :

```text
cost =
    distance
  + danger
  + exposure
  + obstacleProximity
  + energy
  + slope
  + turnCost
  + altitudeCost
  + semanticCost;
```

Exemples :

Un drone peut préférer :

- rester bas
- éviter les zones visibles
- éviter les plafonds bas

Un NPC peut préférer :

- cover
- chemins silencieux
- zones sûres

---

# 14. Tactical navigation

Nav3D contient des idées tactiques intéressantes à étudier avant de concevoir les briques propres.

À exploiter :

- tactical regions
- visibility
- spatial queries
- candidate position selection

Ajouter progressivement :

- cover
- exposure score
- line-of-fire
- flank score
- escape routes
- ambush positions
- reachable safe positions

Ne pas créer un second système de navigation tactique si `VolumeSVO` peut fournir les primitives spatiales.

---

# 15. Navigation semantics

Ajouter des metadata dans la navigation.

Exemple :

```cpp
enum class ENavSemantic
{
    Normal,
    Water,
    Air,
    Vacuum,
    Lava,
    Dangerous,
    Cover,
    Door,
    Vent,
    Jump,
    Ladder,
    Teleporter
};
```

Le planner peut filtrer en fonction de :

```text
AgentCapabilities
```

---

# 16. Off-mesh / semantic links

Créer un système commun de links.

Exemples :

```text
door
jump
ladder
elevator
teleporter
launch pad
airlock
gravity transition
```

Structure :

```cpp
struct FNavLink
{
    FVector Start;
    FVector End;

    ENavAction Action;

    float Cost;

    CapabilityMask RequiredCapabilities;
};
```

---

# 17. Multi-domain paths

Un même agent peut changer de domaine.

Exemple :

```text
walk
  |
  v
jump
  |
  v
fly
  |
  v
land
  |
  v
walk
```

Le système final doit permettre :

```text
Recast Path
     |
     v
Transition Link
     |
     v
VolumeSVO Path
     |
     v
Transition Link
     |
     v
Recast Path
```

Créer un graphe haut niveau reliant les différents planners.

---

# 18. Architecture finale visée

```text
                         Gameplay AI
                              |
                              v
                   Unified Navigation API
                              |
              +---------------+---------------+
              |               |               |
              v               v               v
        GroundMesh        VolumeSVO      Surface Nav
           Ground            SVO        Wall/Ceiling
              |               |               |
              +---------------+---------------+
                              |
                              v
                     High-Level Graph
                              |
                              v
                     Corridor / Raw Path
                              |
                 +------------+------------+
                 |                         |
                 v                         v
         Simple Agent                 Complex Agent
                 |                         |
                 |                         v
                 |                       OMPL
                 |                         |
                 +------------+------------+
                              |
                              v
                       Path Smoothing
                              |
                              v
                        Path Follower
                              |
                              v
                         RVO2-3D
                              |
                              v
                      Movement / Physics
```

---

# 19. Ordre d'intégration recommandé

## Phase 1 — Noyau SVO propre

Objectif :

avoir un système volumétrique fonctionnel.

Faire :

- étudier Nav3D et tracer les idées réutilisables
- construire le SVO derrière `IGeometryProvider`
- tester A*
- tester Theta*
- tester Lazy Theta*
- tester agents de tailles différentes
- tester gros volumes
- tester dynamic updates
- profiler

---

## Phase 2 — Path follower propre

Créer :

- lookahead
- steering
- accélération
- décélération
- orientation
- waypoint skipping
- line-of-sight shortcuts

---

## Phase 3 — RVO2-3D

Ajouter :

- avoidance agent-agent
- preferred velocity
- collision-free velocity
- groupes d'agents

Tester :

- 10 agents
- 100 agents
- 1000 agents

---

## Phase 4 — Clearance

Ajouter :

- distance obstacle
- marge selon taille agent
- obstacle penalty

Comparer :

```text
shortest path
```

contre :

```text
safest path
```

---

## Phase 5 — Recast

Utiliser Recast uniquement pour les agents ground.

Créer le premier :

```text
UnifiedNavigationProvider
```

---

## Phase 6 — Multi-domain

Créer des transitions :

```text
ground -> fly
fly -> ground
water -> ground
surface -> volume
```

---

## Phase 7 — Surface navigation

Ajouter :

- murs
- plafonds
- gravity surfaces

Évaluer TileNav avant de réécrire.

---

## Phase 8 — Hierarchical graph

Pour grosses maps :

- region graph
- chunk graph
- portal graph

---

## Phase 9 — OMPL

Seulement pour :

- véhicules
- drones contraints
- avions
- agents nécessitant un state-space complexe

---

## Phase 10 — Advanced replanning

Seulement après profiling :

- D* Lite
- LPA*
- incremental replanning

---

# 20. Ce qu'il ne faut PAS faire au début

Ne pas commencer par :

- remplacer entièrement Recast
- intégrer OMPL partout
- créer un moteur physique custom
- créer plusieurs octrees concurrents dans le noyau
- ajouter OctoMap sans besoin précis
- implémenter D* Lite avant d'avoir benchmarké A*
- faire du ML pathfinding
- faire du GPU pathfinding avant profiling

Commencer par exploiter les idées validées de Nav3D sans importer son couplage moteur.

---

# 21. Stack recommandée

## Core

```text
VolumeSVO (code propre, engine-agnostic)
```

## Ground

```text
Recast / Detour
```

## Local avoidance

```text
RVO2-3D / ORCA
```

## Complex trajectory planning

```text
OMPL
```

## Collision planning

```text
FCL
```

## Arbitrary surfaces

```text
TileNav
ou
custom Surface Graph
```

## Dynamic replanning

```text
VolumeSVO snapshots / mises à jour locales
puis éventuellement D* Lite / LPA*
```

---

# 22. Priorités

### Très haute priorité

- VolumeSVO
- path follower
- RVO2-3D
- clearance
- profiling
- API unifiée

### Haute priorité

- Recast integration
- multi-domain links
- hierarchical navigation
- tactical costs

### Moyenne priorité

- surface navigation
- OMPL
- FCL
- D* Lite

### Faible priorité tant que non nécessaire

- OctoMap
- GPU pathfinding
- ML planning
- custom physics planner

---

# 23. Résultat final recherché

L'objectif n'est pas de faire :

```text
un meilleur A*
```

L'objectif est de construire :

```text
            UNIVERSAL NAVIGATION SYSTEM

                 Spatial Planning
                       |
       +---------------+---------------+
       |               |               |
    Ground          Volume          Surface
  GroundMesh      VolumeSVO       SurfaceGraph
       |               |               |
       +---------------+---------------+
                       |
                 Global Graph
                       |
                       v
                Path / Corridor
                       |
                       v
               OMPL if needed
                       |
                       v
                 Path Smoothing
                       |
                       v
                 RVO2-3D / ORCA
                       |
                       v
              Movement / Physics
```

`VolumeSVO` reste le cœur volumétrique.

Les autres systèmes sont ajoutés uniquement lorsqu'ils font mieux que `VolumeSVO` sur un problème spécifique.

---

# 24. Premier objectif concret

Commencer uniquement par :

```text
VolumeSVO
  +
Path Follower
  +
RVO2-3D
```

Cette combinaison donne déjà :

- pathfinding volumétrique
- any-angle paths
- dynamic navigation
- navigation gros volumes
- agents de tailles différentes
- crowd avoidance 3D
- steering runtime

Ensuite profiler avant d'ajouter quoi que ce soit.

---

# 25. Étape suivante recommandée

Étudier précisément l'architecture interne de la base Nav3D importée :

```text
Source/
 |
 +-- SVO generation
 +-- chunking
 +-- node representation
 +-- pathfinding
 +-- dynamic updates
 +-- tactical systems
 +-- UE navigation integration
```

Puis implémenter les frontières propres :

```text
IGeometryProvider -> VolumeSVO
  -> Unified Path
  -> Path Follower
  -> RVO2-3D
  -> Movement Component
```

C'est le meilleur point de départ avant d'ajouter Recast, OMPL ou autre chose.


---

# 26. Navigation intent — contraintes, préférences et logique d'agent

Le framework ne doit jamais supposer que :

```text
meilleur chemin == chemin géométriquement le plus court
```

Le pipeline doit séparer :

```text
Navigabilité
    |
    v
Hard Constraints
    |
    v
Candidate Paths
    |
    v
Soft Preferences / Agent Intent
    |
    v
Global Path Scoring
    |
    v
Path Optimization / Smoothing
```

## Hard constraints

Une contrainte rend une transition impossible.

Exemples :

- passage trop étroit
- pente trop forte
- agent incapable de nager
- porte verrouillée
- plafond trop bas
- rayon de virage impossible
- zone interdite
- orientation impossible

```cpp
struct NavConstraintResult
{
    bool Traversable;
};
```

## Soft preferences

Une préférence modifie le coût sans rendre le passage impossible.

Exemples :

- préférer les couloirs larges
- éviter de frôler les murs
- préférer les chemins plats
- éviter les escaliers
- éviter les foules
- préférer le couvert
- éviter les zones exposées
- rester à faible altitude
- préférer les routes

---

# 27. NavigationPreferenceProfile

Fournir des profils configurables, mais ne pas figer une formule unique.

```cpp
struct NavigationPreferenceProfile
{
    float DistanceWeight = 1.0f;
    float ClearanceWeight = 0.0f;
    float TurnWeight = 0.0f;
    float VerticalMovementWeight = 0.0f;
    float NarrowPassageWeight = 0.0f;

    float DangerWeight = 0.0f;
    float ExposureWeight = 0.0f;
    float NoiseWeight = 0.0f;
    float CrowdWeight = 0.0f;
};
```

Le système réel doit permettre des modules de coût custom :

```cpp
class INavigationCostTerm
{
public:
    virtual float Evaluate(
        const NavTransition& Transition,
        const NavSearchContext& Context
    ) const = 0;
};
```

Exemple :

```text
HumanNatural
 |
 +-- DistanceCost
 +-- ClearanceCost
 +-- TurnCost
 +-- NarrowPassageCost
 +-- SemanticHumanCost
```

```text
CombatSoldier
 |
 +-- DistanceCost
 +-- ExposureCost
 +-- CoverCost
 +-- DangerCost
```

```text
Vehicle
 |
 +-- DistanceCost
 +-- TurnRadiusCost
 +-- SlopeCost
 +-- RoadPreference
```

---

# 28. Presets humains

## HumanNatural

Objectif : produire un chemin qui semble naturel à un humain, pas seulement optimal géométriquement.

Préférer :

- bonne clearance
- peu de virages
- faible zigzag
- passages évidents
- couloirs
- portes
- trajectoire continue
- faible variation verticale inutile
- centre approximatif des passages

Éviter :

- passages inutilement serrés
- rasage des murs
- raccourcis absurdes
- successions de petits virages
- escaliers inutiles

## HumanFastest

Priorise fortement :

- temps estimé
- distance
- vitesse de traversée

Accepte davantage :

- passages serrés
- escaliers
- raccourcis
- virages

## HumanSafe

Priorise :

- clearance
- faible exposition
- faible danger
- cover
- zones connues / sûres

---

# 29. Scoring du chemin entier

Le coût ne doit pas être uniquement local à chaque edge.

Il faut pouvoir prendre en compte :

- nombre total de virages
- angle cumulé
- courbure
- zigzag
- oscillations verticales
- changements de domaine
- durée estimée
- confort / naturel du trajet

Exemple :

```text
PathScore =
    DistanceCost
  + ClearanceCost
  + TurnCost
  + CurvatureCost
  + SemanticCost
  + DangerCost
  + DomainTransitionCost
```

Deux options :

1. intégrer une partie de l'historique dans l'état du planner ;
2. générer plusieurs candidats puis faire un second passage de scoring/optimisation.

Pour un framework général, supporter les deux.

---

# 30. Navigation sémantique

Le monde ne doit pas être limité à :

```text
free
occupied
```

Ajouter des tags / metadata :

```text
Room
Corridor
Door
Stairs
Sidewalk
Road
Water
Air
Vent
Ladder
Elevator
Cover
Danger
Restricted
Entrance
Exit
```

Exemple humain :

```text
Room
 ↓
Door
 ↓
Corridor
 ↓
Stairs
 ↓
Lobby
 ↓
Exit
```

peut être préféré à un raccourci géométriquement plus court mais incohérent.

API indicative :

```cpp
enum class NavSemantic
{
    Normal,
    Room,
    Corridor,
    Door,
    Stairs,
    Road,
    Water,
    Air,
    Cover,
    Dangerous,
    Restricted,
    Entrance,
    Exit
};
```

---

# 31. Le framework doit être customisable par requête

Exemple :

```cpp
NavRequest Request;

Request.Start = Start;
Request.Goal = Goal;

Request.Capabilities = HumanCapabilities;
Request.Profile = HumanNatural;

Request.AddCostTerm(MyCustomGameplayCost);
Request.AddConstraint(MyCustomConstraint);
```

Ou un callback totalement custom :

```cpp
Request.CustomCost =
    [](const NavTransition& Transition,
       const NavSearchContext& Context)
    {
        return MyCost(Transition, Context);
    };
```

Le framework fournit des presets, jamais des comportements obligatoires.

---

# 32. SVO-first et engine-agnostic

Le framework final ne doit pas dépendre d'Unreal Engine.

Nav3D sert de base de provenance et de conception pour :

- son SVO
- son chunking
- ses algorithmes de recherche
- ses mises à jour dynamiques
- ses idées tactiques

La première grosse étape technique est donc une réimplémentation des frontières et des structures
nécessaires, pas une extraction mécanique du plugin :

```text
Base Nav3D importée (base MIT)
      |
      +-- documenter algorithmes et invariants
      |
      +-- réimplémenter via IGeometryProvider
      |
      +-- publier des snapshots SVO immuables
      |
      +-- exposer des chemins sans nodes internes
```

Le core ne doit connaître que des types simples :

```cpp
Vec3
Quat
AABB
Triangle
Transform
AgentShape
```

Jamais :

```text
UObject
AActor
UWorld
Blueprint
WorldPartition
```

Interface d'entrée de géométrie :

```cpp
class IGeometryProvider
{
public:
    virtual void QueryTriangles(
        const AABB& Bounds,
        TriangleSink& Output
    ) const = 0;
};
```

Ainsi chaque moteur ou application fournit son propre adapter.

---

# 33. Choix de langage recommandé

Pour cette stack, le meilleur choix pragmatique est :

```text
C++20/23 pour le core
```

Pourquoi :

- Nav3D est en C++
- Recast/Detour est en C++
- OMPL est en C++
- RVO2-3D est en C++
- FCL est en C++
- SIMD, mémoire custom et multithreading sont faciles à contrôler
- aucun moteur n'est imposé
- facile à exposer ensuite via une API C ou des bindings

Le but n'est pas de supporter toutes les plateformes immédiatement.

Cible initiale recommandée :

```text
Linux x86_64
```

Puis éventuellement :

```text
Windows x86_64
```

seulement quand le core est stable.

Le framework doit rester portable par conception, sans faire du multi-plateforme un objectif de la v0.x.

Architecture de distribution possible :

```text
C++ Core
   |
   +-- C ABI optionnelle
   |
   +-- Python bindings
   |
   +-- Rust bindings
   |
   +-- C# bindings
   |
   +-- adapters moteurs
```

Rust reste une bonne option pour un rewrite complet, mais ferait perdre beaucoup de valeur au départ à cause du coût FFI / wrappers autour des bibliothèques C++ existantes.

Conclusion :

```text
C++ pour le noyau.
Bindings pour l'universalité.
Pas Unreal.
Pas de multi-plateforme forcé au début.
```
