# Extensibilité transversale — ARCH-001

État du 21 septembre 2026, ABI 1.60. La parité contrôlée porte sur **336 fonctions C**
et **21 familles de configuration** ; elle ne prouve pas l'exposition de tous les
services publics C++. Les anciennes listes de « prochaines migrations » ont été
retirées : les rapports et Git conservent les preuves de chaque lot.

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
| Providers | `planning/core/i_navigation_provider.h` | Requêtes et déclaration `QueryCapabilities` communes Ground/Volume/Surface, streaming et repères ; Java partage `QueryableNavigation` et le marshalling de ses sources/Engine. [Options effectives et refus](query_capabilities.md), ABI 1.38. |
| Régions | `engine/navigation_engine_runtime.h`, registre de providers ; `navigation/foundation/navigation_inspection.h` | Politique Engine commune de sélection/cache. Inspection commune des régions Recast, composantes Surface et cellules libres Volume ; identités source/génération. Leurs topologies gardent leurs sémantiques et ne certifient pas le passage d'un corps. |
| Corridors | `planning/core/navigation_corridor.h` | Ground/Surface/Volume partagent cellules/sommets/faces, géométrie typée, source/révision et repère/révision jusque C/Java. Capture volumique bornée du trajet retenu et transformations des snapshots validées. Un volume de passage n'est pas un certificat corporel ; admission globale de mémoire/scratch encore ouverte. [Contrat](navigation_corridors.md). |
| Recherche, coût, heuristique | `planning/core/query_options.h`, `planning/search/` | 26 groupes déclarés C++/C/Java ; validation des refus partagée Ground/Surface. Budget d'expansion Ground et coût fixe corrigés. Politiques spatiales communes, callbacks C/Java et adaptateurs historiques Volume ; [contrat](query_policies.md). |
| Lissage et certification | `motion/trajectory/navigation_trajectory.h`, `world/geometry/trajectory_constraint.h` | Fitter et oracle partagés ; modes linear/rounded/comfort, budgets et bindings validés dans le lot du 16 septembre. Comfort compare deux courbes certifiées avec le même objectif. Le port `SmoothingStrategy` expose les propositions hôtes bornées via C/Java, avec le même fitter/oracle ; [contrat](smoothing_strategies.md). |
| Suivi et contrôle | `motion/following/`, `motion/control/`, `motion/trajectory/motion_plan.h` | Observation, plan retenu, progression et résultats partagés. Calcul de direction/courbure/vitesse consolidé pour les trois providers. Tests path-following, movement-controller, volume-motion et runner rejoués. Contact/support physique reste KIN-001. |
| Actions et modèles physiques | `motion/actions/navigation_action_system.h`, `motion/models/navigation_motion_model.h` | `INavigationActionHandler` produit un état isolé par exécution ; C/Java utilisent les actions externes possédées, acquittées avec support d'arrivée. `INavigationMotionModel` est stateless ; modèles intégrés/personnalisés et registres retenus sont exposés C++/C/Java (ABI 1.39), avec validation et adaptateur de plugin partagés. [Contrat](motion_models.md). Le runner éditeur consomme maintenant ce registre ; les contacts restent KIN-001. |
| Avoidance | `motion/intent/steering_agents.h`, `motion/avoidance/avoidance_settings.h`, solveurs ORCA/Context | Port d'intention C++ commun, handle C et propriétaire Java partagés ; politiques typées et paramètres transmis. Tests FFM et contrôle de parité ajoutés. L'intégration libre ORCA et l'intégration sur Volume de Context restent différentes ; ORCA expose un plan de vitesse par agent, utilisé par le suivi Ground et testé en Java ; la physique de contact complète reste distincte. |
| Streaming et publication | `engine/streaming/`, `engine/world/` | Snapshots, générations et handles communs ; budgets de résidence et reconstruction spécialisés. Ground a un port Engine C/Java. Loaders Volume/Surface et archives exposés en ABI 1.49/1.50/1.52. Admission globale PUB-001 et jonctions STREAM-001 distinctes. |
| Debug, rapports, éditeur | `navigation/foundation/navigation_inspection.h`, `INavigationProvider::inspect` | Snapshots, capacités, limites, primitives et adaptateurs communs Ground/Volume/Surface, Engine, streaming et repères mobiles ; C/Java, rendu et rapports partagés. [Contrat et limites](navigation_inspection.md). Corridors ABI 1.34, régions natives Volume/Surface et quotas locaux de travail/scratch ABI 1.35. Le cache de triangles propre à Ground est supprimé. |

## Ports complémentaires livrés

| Famille | Contrat et limites |
| --- | --- |
| Providers et planners hôtes | [Providers](host_navigation_providers.md), [planners](host_navigation_planners.md), [services de callbacks](query_services.md), [résultats possédés](host_path_results.md), [Path complet](path_data.md). Les callbacks d'inspection/oracle hôtes restent à compléter. |
| Observation, pipelines et coûts | [Observation](query_observers.md), [coûts](traversal_costs.md) ; marshalling commun, ownership natif et garde de parité. |
| Monde et streaming | [Loaders Volume](volume_streaming.md), [archives](world_archives.md), [streaming Surface](surface_streaming.md), [connectivité](coarse_routing.md), [vue Volume](immutable_volume_views.md), [résolution](regional_resolution.md). |
| Modificateurs et occlusion | [Politiques de modificateurs](navigation_modifiers.md), [occlusion autonome](dynamic_occlusion.md) ; captures et ledger locaux retenus. |
| Services de providers | [Métadonnées, capacités, inspection, estimation et oracle](provider_services.md). Le port Ground direct sans paramètres de MotionPlan et l'oracle Surface restent explicitement indisponibles. |
| Réparation | [Réparation mono-Volume](route_repair.md), budgets communs, résultats possédés, refus des actions/corridors de providers. |
| Sémantique | [Zones et générations](semantic_areas.md) : filtre/coût commun Ground/Surface/Volume, métadonnées et annotations C/Java ; identité des dix catégories inchangée. |
| Consommateur de modèles | [Runner éditeur](editor_dynamics.md), scène, propriétés, chronologie, rapports et exécution partagent les modèles natifs. |

## Ports encore manquants

Ces services publics C++ sont distincts des façades Engine déjà exposées. Ne pas
cocher la parité d'une famille à partir du seul nombre de fonctions C.

| Service public | Travail restant |
| --- | --- |
| `world/query/navigation_spatial_query.h` | Projection, lots de positions, tests de navigabilité et échantillonnage ; rayon, quotas, graine et scratch. La lecture `VolumeQueryView` ne fournit pas ces opérations. |
| `planning/queries/navigation_reachability_query.h` | Échantillonnage connecté à une origine, longueurs de routes par lots et échantillonnage le long du Path ; réutiliser les politiques de requête et le service spatial existants. |
| `world/raycasting/` | Résultat exact du rayon, parcours de voxels, identités des Volumes et cônes multi-chunks ; quotas et troncature. L'oracle booléen ne remplace pas ces résultats. |
| `planning/tactical/` | Génération tactique, régions/visibilité, budgets, classement et diagnostics ; conserver les refus de révision périmée. |
| `motion/trajectory/navigation_trajectory_tracker.h` | Suivi autonome, changement de cible, projection et décision de recalcul ; paramètres et état possédés. |
| `engine/agents/navigation_navigator.h` | Orchestration autonome sur registre/scheduler, file de destinations, suivi de cible, regard, arrêt, notifications et budgets. Comparer les opérations à celles de l'Engine avant de créer un deuxième chemin d'exécution. |
| Extensions des providers hôtes | Permettre les captures d'inspection et d'oracle via les mêmes ports que les providers C++ ; les lectures directes d'un provider natif ne créent pas ces callbacks. |
| Consommateurs | Revue finale des options applicables dans l'éditeur, persistance et rapports. Un algorithme ou un paramètre non pris en charge doit être refusé explicitement. |

Les helpers de composition ou de stockage ne nécessitent pas chacun un handle
public. Pour chaque cas, vérifier les fonctionnalités et invariants réellement
accessibles, sans créer une interface par classe ni assimiler des domaines
incompatibles. Les post-traitements consomment les mêmes politiques de requête ;
leur façade autonome doit être distinguée des options déjà disponibles dans le pipeline.

## Preuves et obligations distinctes

Dernier lot : Windows **164/164**, minimal **103/103**, Linux ARM64 **137/140** ; campagne Linux refusÃ©e ;
Java complet sur les deux hôtes et minimal Windows, layouts, Spotless/Javadoc,
clang-tidy ciblé et audits de duplication. [Preuves](../test/benchmarks/reports/spatial-api-20260921/README.md).
Les rapports conservent leurs refus initiaux et leurs limites de couverture.

Le comparatif historique **20/21** reste sous REG-002 ; aucune mesure isolée ne le
remplace. LINT-002 conserve ses diagnostics globaux. PUB-001, SEM-001, SURF-001,
STREAM-001 et KIN-001 couvrent respectivement les garanties de mémoire, identités
extensibles, corps Surface, jonctions et contacts physiques. Ces garanties ne
sont pas acquises par l'unification d'un contrat.

Pour chaque migration : préserver modes, unités, valeurs, erreurs et durées de vie ;
rejouer les contrats historiques, corpus externes, mondes modifiés et directions
inversées selon le périmètre. Les modifications de comportement ou performance
des benchmarks passent par le framework de non-régression.
