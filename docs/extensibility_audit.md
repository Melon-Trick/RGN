# Extensibilité transversale — ARCH-001

Inventaire initial du 15 septembre 2026. La demande concerne toutes les
fonctionnalités, pas seulement le lissage, les régions et les corridors. Cette
lecture des contrats ne certifie ni un pourcentage d'uniformité, ni une parité
exhaustive des bindings.

## Règle

Partager les entrées, résultats, erreurs, budgets et invariants pertinents d'une
fonctionnalité. Les stratégies portent les différences algorithmiques ; les
adaptateurs portent celles des domaines. La validation et l'orchestration communes
ne sont pas recopiées pour ajouter un mode.

Une interface virtuelle n'est pas obligatoire : fonction, politique ou type de
résultat commun peuvent suffire. Un header partagé ou un enum ne prouve pas la
substituabilité. Une capacité absente doit être identifiable et son option ne
doit pas être silencieusement ignorée.

Les modes publics et paramètres doivent traverser C++, C ABI et Java, avec les
mêmes valeurs et unités dans les builders, la sérialisation, les rapports et
l'éditeur. Sélectionner un mode intégré et fournir un algorithme personnalisé
par callback sont deux capacités distinctes à vérifier.

## Contrats observés et écarts

Les chemins abrégés partent de `native/include/beyond_the_stars/`.

| Famille | Contrat observé | Vérification / migration restante |
| --- | --- | --- |
| Données du monde | `world/geometry/geometry_provider.h`, `world/volume/volume.h` | Ingestion triangulaire et stockage volumique ont des responsabilités différentes. Auditer adaptateurs, révisions et budgets sans imposer une représentation unique. |
| Providers | `planning/core/i_navigation_provider.h` | Requêtes communes Ground/Volume/Surface ; Java partage `QueryableNavigation` et le marshalling de ses sources/Engine. Vérifier les options honorées et les refus par domaine. |
| Régions | `engine/navigation_engine_runtime.h`, registre de providers ; `navigation/foundation/navigation_inspection.h` | Politique Engine commune de sélection/cache. Inspection commune des régions Recast, composantes Surface et cellules libres Volume ; identités source/génération. Leurs topologies gardent leurs sémantiques et ne certifient pas le passage d'un corps. |
| Corridors | `planning/core/navigation_corridor.h` | Ground/Surface/Volume partagent cellules/sommets/faces, géométrie typée, source/révision et repère/révision jusque C/Java. Capture volumique bornée du trajet retenu et transformations des snapshots validées. Un volume de passage n'est pas un certificat corporel ; admission globale de mémoire/scratch encore ouverte. [Contrat](navigation_corridors.md). |
| Recherche, coût, heuristique | `planning/core/query_options.h`, `planning/search/` | Politiques regroupées, mais callbacks de coût liés à `Volume`/`Int3`. Vérifier applicabilité par domaine et parité C/Java. |
| Lissage et certification | `motion/trajectory/navigation_trajectory.h`, `world/geometry/trajectory_constraint.h` | Fitter et oracle partagés ; modes linear/rounded/comfort, budgets et bindings validés dans le lot du 16 septembre. Comfort compare deux courbes certifiées avec le même objectif. Le helper interne `smoothKnots` n'est pas un registre public de plugins. |
| Suivi et contrôle | `motion/following/`, `motion/control/`, `motion/trajectory/motion_plan.h` | Observation commune ; vérifier progression, refus et dynamique de chaque mode. Une courbe valide ne garantit pas son exécution. |
| Actions et modèles physiques | `motion/actions/navigation_action_system.h`, `motion/models/navigation_motion_model.h` | Interfaces `INavigationActionHandler` et `INavigationMotionModel`. Auditer enregistrement, durée de vie, annulation, support d'arrivée et callbacks C/Java. |
| Avoidance | `motion/intent/steering_agents.h`, `motion/avoidance/avoidance_settings.h`, solveurs ORCA/Context | Port d'intention C++ commun, handle C et propriétaire Java partagés ; politiques typées et paramètres transmis. Tests FFM et contrôle de parité ajoutés. L'intégration libre ORCA et l'intégration sur Volume de Context restent différentes ; ORCA expose un plan de vitesse par agent, utilisé par le suivi Ground et testé en Java ; la physique de contact complète reste distincte. |
| Streaming et publication | `engine/streaming/`, `engine/world/` | Runtimes spécialisés. Auditer génération, échec, annulation, invalidation, cache et mémoire sans fusionner leurs stockages. |
| Debug, rapports, éditeur | `navigation/foundation/navigation_inspection.h`, `INavigationProvider::inspect` | Snapshots, capacités, limites, primitives et adaptateurs communs Ground/Volume/Surface, Engine, streaming et repères mobiles ; C/Java, rendu et rapports partagés. [Contrat et limites](navigation_inspection.md). Corridors ABI 1.34, régions natives Volume/Surface et quotas locaux de travail/scratch ABI 1.35. Le cache de triangles propre à Ground est supprimé. |

## Suite et validation

Le [lot du 16 septembre](../test/benchmarks/reports/navigation-modes-20260915/README.md)
passe le rejeu comparatif global après récupération WSL, en plus des cartes et
variantes comfort, des appels Java et de la revue de duplication. Les échecs
antérieurs restent conservés ; cette validation ne termine pas l'inventaire.

1. Compléter la matrice des modes, paramètres et capacités C++/C/Java pour chaque
   famille ; vérifier que les options influencent effectivement le bon composant.
2. Traiter topologie/corridors et inspection, puis les écarts de recherche,
   avoidance et lifecycle identifiés ici.
3. Migrer un périmètre à la fois avec ses consommateurs. Retirer les chemins
   remplacés après découverte de leurs appels, CMake, CI, scripts et tests.

Chaque migration conserve modes historiques, contraintes et budgets. Couvrir
cas externes et synthétiques, routes inversées, monde modifié, erreurs, ABI et
sérialisation selon le périmètre. Exécuter le framework de non-régression pour
les changements de routes, ressources ou performances. Cette règle architecturale
ne constitue pas une garantie universelle de sûreté ou de physique complète.
