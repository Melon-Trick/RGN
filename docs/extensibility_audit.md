## Réparation de routes — ABI 1.58, 21 septembre 2026

Le service natif mono-Volume et les trois budgets/options partagent leurs valeurs
et leurs diagnostics avec C/Java. Les résultats sont possédés ; les callbacks Java
en échec libèrent leur résultat avant propagation. Actions et captures de providers
restent explicitement refusées par ce service mono-Volume.
[Contrat](route_repair.md), [preuves](../test/benchmarks/reports/replan-api-20260921/README.md).

Suite : services spatiaux/tactiques/sémantiques, suivi autonome et extensions des
providers hôtes, puis audit des consommateurs. Les limites PUB-001, SEM-001,
SURF-001, KIN-001 et le comparatif REG-002 restent distincts et ouverts.

## Services directs des providers — ABI 1.57, 21 septembre 2026

Les métadonnées, capacités, inspection, estimations et oracles retenus passent
par le provider réel. Les connexions guidées Java empruntent l’oracle natif sans
upcalls par segment. Windows 161/161, minimal 100/100, Linux 137/137, Java complet
sur les deux hôtes ; [preuves](../test/benchmarks/reports/provider-services-20260921/README.md).

Suite : réparation autonome, services spatiaux/tactiques/sémantiques et suivi
autonome, extensions d’inspection/oracle des providers hôtes, revue des consommateurs.
La révision de cache d’un provider immuable peut être zéro ; sa génération de monde
est distincte. Ground construit son oracle dans MotionPlan avec ses paramètres de
support ; le port direct sans ces paramètres reste explicitement indisponible.
Les paragraphes datés plus anciens conservent leur périmètre historique.

## Occlusion autonome — ABI 1.56, 21 septembre 2026

Le propriétaire temporaire, son ledger et les primitives partagent leurs contrats
natifs avec Engine et avoidance ; C/Java conservent leurs durées de vie et refus.
Windows 160/160, minimal 99/99, Linux ARM64 136/136. Le budget reste local au
propriétaire ; PUB-001 n’est pas fermé. [Preuves](../test/benchmarks/reports/occlusion-api-20260921/README.md).

Suite courante : métadonnées/inspection/oracle directs des providers, réparation
autonome de routes, puis revue des services spatiaux, tactiques et sémantiques.
L’inventaire doit porter sur tous les services publics C++, pas uniquement les
propriétaires Engine ou les fonctions déjà présentes dans l’ABI.

## Modificateurs partagés — ABI 1.55, 21 septembre 2026

Le magasin, ses snapshots, son historique et ses politiques sont exposés C/Java.
Le filtre historique Volume et la politique spatiale commune partagent les mêmes
règles ; les générations restent natives dans les pipelines Java. Parité :
284 fonctions et 15 familles. [Contrat](navigation_modifiers.md),
[preuves](../test/benchmarks/reports/modifiers-20260921/README.md).

Restent le propriétaire autonome d’occlusion, les accès directs aux métadonnées,
à l’inspection et aux contraintes des providers retenus, puis la revue finale des
consommateurs. Les mentions « prochaines migrations » des lots datés ci-dessous
sont historiques ; ce paragraphe donne l’état courant.

## Résolution régionale — ABI 1.54, 21 septembre 2026

Le runtime C++ est exposé en C/Java avec builders, métadonnées, régions et
providers immuables retenus. Le padding Volume est partagé entre création,
Engine et résolution. Parité contrôlée sur 268 fonctions et 13 familles.
[Contrat](regional_resolution.md), [preuves](../test/benchmarks/reports/regional-resolution-20260918/README.md).
Prochaine migration : modificateurs, puis propriétaire autonome d'occlusion.

## Vue Volume partagée — ABI 1.53, 18 septembre 2026

Le port conserve le `NavigationProvider` existant et réutilise la vue de plugins
pour les lectures. Aucune copie mutable n'est exposée. Captures avant/après
édition, fermeture, aller/retour, scopes Java et refus Surface sont vérifiés.
[Contrat](immutable_volume_views.md). Le runtime de résolution et les
modificateurs restent les prochaines migrations, puis l'occlusion autonome.

## Streaming Surface — ABI 1.52, 18 septembre 2026

Le runtime Surface est maintenant exposé en C/Java : loader de géométrie retenu,
résidence, reconstruction, projection, requêtes et générations de tuiles sous le
contrat provider commun. Invokers et transfert de triangles réutilisent les
conversions existantes. Configurations/builders Surface et transitions inclus
dans la garde de parité : 257 fonctions et 11 familles.
[Contrat](surface_streaming.md). Restent résolution, modificateurs et audit du
propriétaire autonome d'occlusion ; cette livraison ne clôt pas ARCH-001.

## Audit complémentaire et runner — 18 septembre 2026

Le runner consomme les modèles natifs intégrés/personnalisés ; scènes, popup,
chronologie, rendu des axes et rapports utilisent leurs valeurs communes.
[Contrat](editor_dynamics.md), [preuves](../test/benchmarks/reports/runner-dynamics-20260918/README.md).

L'inventaire des fonctions C couvertes en Java ne démontre pas la couverture de
l'ensemble des classes C++. La nouvelle revue identifie ces ports encore ouverts :

| Contrat C++ existant | État C/Java / prochaine action |
| --- | --- |
| `SurfaceNavigationRuntime`, `SurfaceTileDescriptor` | Port livré en ABI 1.52 ; [contrat](surface_streaming.md). |
| `NavigationResolutionSystem` | Livré ABI 1.54 : régions, budgets, construction et volumes retenus. |
| `NavigationModifierSystem`, snapshot et filtre | Livré ABI 1.55 ; SEM-001 porte leur extensibilité sémantique. |
| `NavigationDynamicOcclusion` | Vérifier le propriétaire autonome face aux opérations Engine déjà exposées ; les deux durées de vie ne sont pas identiques. |

Ces contrats empêchent de clore ARCH-001. Les rubriques datées ci-dessous décrivent
les lots précédents ; leurs listes de suites ne remplacent pas cet inventaire.

## Topologie commune, ABI 1.51

Le graphe de connectivite et les routes de chunks sont exposes en C/Java,
avec portails partages, copie independante et generations. Parite : 242 fonctions.
Le consommateur de modeles physiques du runner reste a raccorder.
[Contrat](coarse_routing.md), [preuves](../test/benchmarks/reports/coarse-routing-20260917/README.md).

## Archives et frontieres, ABI 1.50

Les codecs, limites, deltas, preparation et donnees de chunks natifs sont exposes
sans reimplementation Java. Parite : 228 fonctions C et neuf configurations.
Restent le routage grossier C/Java et le consommateur de modeles physiques du runner.
[Contrat](world_archives.md), [preuves](../test/benchmarks/reports/world-archives-20260917/README.md).
Les lots ci-dessous conservent leur perimetre historique.

## Loaders Volume, ABI 1.49

Les loaders C/Java consomment le streaming natif et le même sink d’événements.
206 fonctions C et huit configurations contrôlées. Restent les archives,
les données de frontières, le routage grossier et le runner. Un chunk natif
contient des Volumes ; le loader Surface relève du contrat distinct
`SurfaceTileDescriptor` / `SurfaceNavigationRuntime`, encore à exposer.
[Contrat](volume_streaming.md).

## Ports hôtes au 17 septembre 2026, ABI 1.48

Observation retenue, pipelines compilés Volume, flux scheduler/registre,
coûts pente/action et construction/capture complètes de Path sont exposés
en C/Java. Parité : 191 fonctions C. Les lots datés ci-dessous gardent leur
périmètre historique ; les ports encore ouverts sont les loaders/archives
et le consommateur de modèles physiques du runner.
[Path complet](path_data.md), [coûts](traversal_costs.md).

# Extensibilité transversale — ARCH-001

Revue actualisée le 17 septembre 2026. La demande concerne toutes les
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

## Suite et validation

### Résultat de la revue des cinq propriétaires

| Propriétaire | Frontière et durée de vie vérifiées | Contrôles rejoués | Écart concret restant |
| --- | --- | --- | --- |
| `world` | `GeometryProvider` emprunte les triangles pendant la visite ; builds et snapshots possèdent leurs données. Volume et maillage ne sont pas des représentations interchangeables. | build-ownership, world/volume, publications, corpus édité | Loaders/archives portés ; le budget de bout en bout reste PUB-001. |
| `navigation` | Chaque backend possède son profil de capacités et sa topologie ; l'Engine compose les profils. Inspection/corridor gardent source et génération. | inspection, corridor-geometry, Surface, Ground, corpus et budgets | Surface ne certifie pas encore un corps de rayon positif (SURF-001). |
| `planning` | Une `QueryPathPolicy` commune porte l'identité de cache ; le contrôle d'exécution et les objets de politiques restent séparés. Les profils ne créent pas de dépendance Ground → Volume. | registry-pipeline, query-scheduler, multi-domain, query-scratch-memory, ABI/FFM | Contexte spatial et ports C/Java des politiques disponibles ; providers hôtes exposés avec le writer de points ; planners hôtes et registre générationnel exposés en 1.41 ; services d'invocation des politiques/observateurs exposés en 1.42 ; résultat Path complet et propriétaire d'observer Java encore à exposer. |
| `motion` | Fitter/oracle, plans, intentions et état de suivi communs. Action : état par exécution, annulation/timeout ; modèle physique : objet stateless partagé. | trajectory, path-following, mouvement, actions, steering, avoidance, catalogues éditeur | Stratégies hôtes de points exposées C++/C/Java ; modèles physiques et registres désormais exposés C/Java. Contact complet hors du contrat géométrique (KIN-001). |
| `engine` | Handles générationnels, annulation composée, orchestration, cache et publication possédés. Adaptateurs de repère transmettent les capacités du provider réel. | engine, navigator, service, publications, plugin, C/Java, complet/minimal | Loader externe et extension de provider/planner non exposés intégralement en C/Java ; admission globale distincte. |

La revue distingue la parité des **177 fonctions C existantes** de l'exposition
de **toutes les interfaces C++**. La première est contrôlée par
`check_java_api_parity.py`, les layouts et les tests FFM ; la seconde n'est pas
terminée. Un test natif de plugin ne prouve pas un callback Java. Les scènes JSON
de l'éditeur ne remplacent pas le contrat binaire d'archive du monde.

Les ajouts de ce lot retirent les blocs d'annotation de vitesse dupliqués et les
refus de callbacks répétés. Les algorithmes de recherche, stockages et intégrateurs
propres à chaque domaine restent spécialisés. PMD, jscpd et les corps AST sont
croisés avec les sources ; les petits adaptateurs délégants ne justifient pas
une abstraction supplémentaire. Aucune garantie de zéro code mort global.

### Providers hôtes et révisions vérifiées

L'ABI 1.40 crée des providers C/Java retenus et les inscrit dans l'Engine via le
même adaptateur que les plugins. Les configurations de valeur, erreurs, capacités
et durées de vie sont contrôlées. Le contrat `queryRevision()` traverse caches,
repères mobiles et gardes de publication ; la révision locale et le déplacement
du repère invalident désormais leurs entrées. Le writer complet, l'invocation des
politiques et les autres ports restent ouverts.
[Contrat](host_navigation_providers.md), [preuves](../test/benchmarks/reports/provider-host-20260917/README.md).

### Planners hôtes, registre et snapshot Volume

Le lot ABI 1.41 expose les cinq recherches intégrées, les callbacks et les registres
générationnels en C/Java. Le contrat d'invocation et le writer des providers sont
réutilisés ; les plugins utilisent le même adaptateur. Une vue Volume empruntée
lit un snapshot immuable et Java refuse les accès hors thread/durée du callback.
Les anciens tokens ne désignent pas les nouvelles inscriptions. Les helpers de
transfert d'ownership, registre et copie de noms sont partagés avec les modèles
physiques. [Contrat et limites](host_navigation_planners.md),
[preuves](../test/benchmarks/reports/planner-host-20260917/README.md).

### Services de politiques et observation

ABI 1.42 / plugins 1.4 : un même service emprunté invoque les propriétaires
attachés à la requête. Déclarations explicites, échecs transactionnels et
provenance d'observation testés ; les opérations voxels gardent leur snapshot
Volume. Le port Java expose les invocations, pas encore la création d'un
observer attachable. [Contrat](query_services.md),
[preuves](../test/benchmarks/reports/query-services-20260917/README.md).

### Conservation des résultats natifs

L'ABI 1.43 fournit un transfert complet d'un Path natif vers le writer partagé
providers/planners. Le résultat copie ses données et retient les captures de
topologie après fermeture de la source ; les générations Volume périmées et les
écritures mélangées sont refusées. Ce port ne crée pas un constructeur arbitraire
de toutes les métadonnées C/Java. Les oracles physiques ne sont pas des champs
Path ; ils appartiennent aux plans et à leurs contraintes.
[Contrat et limites](host_path_results.md).

### Prochaines migrations identifiées

Le contrat des plugins 1.2 transmet les 32 valeurs de la politique native (30
champs C communs, pente/action séparés), plus les métadonnées de providers.
Quatre refus sont corrigés, avec preuves avant/après. Ce lot précédent ne créait aucun port
Java de provider/planner et n'expose pas encore tout `Path` au writer ; les
propriétaires sans déclaration de service restent refusés ; les services sont
disponibles depuis 1.42.
[Contrat](plugin_query_contract.md), [preuves](../test/benchmarks/reports/plugin-query-20260917/README.md).

Contexte spatial de recherche migré : [politiques communes](query_policies.md),
filtres/coûts/heuristiques Ground/Surface/Volume, C/Java et ownership en file.
Contrats, lissage, repères, coûts nuls et interruptions vérifiés dans le
[lot dédié](../test/benchmarks/reports/query-policy-20260916/README.md).

1. Exposer les extensions manquantes des providers/planners
   et loaders/archives dans une ABI hôte stable ; conserver les plugins C++ et actions
   externes existants. Un enum de capacités seul ne comble pas ces ports.
2. Terminer séparément PUB-001, SEM-001 et SURF-001 pour leurs garanties de
   mémoire, identités extensibles et corps Surface. Les contrats communs ne
   rendent pas ces fonctionnalités implicitement disponibles.

La matrice des options et cette revue transversale sont disponibles ; ARCH-001
reste ouvert pour ces migrations concrètes. [Preuves du lot](../test/benchmarks/reports/capabilities-20260916/README.md).

Le [lot du 16 septembre](../test/benchmarks/reports/navigation-modes-20260915/README.md)
passe le rejeu comparatif global après récupération WSL, en plus des cartes et
variantes comfort, des appels Java et de la revue de duplication. Les échecs
antérieurs restent conservés ; cette validation ne termine pas l'inventaire.

Migrer un périmètre à la fois avec ses consommateurs. Retirer les chemins
remplacés après découverte de leurs appels, CMake, CI, scripts et tests.

Chaque migration conserve modes historiques, contraintes et budgets. Couvrir
cas externes et synthétiques, routes inversées, monde modifié, erreurs, ABI et
sérialisation selon le périmètre. Exécuter le framework de non-régression pour
les changements de routes, ressources ou performances. Cette règle architecturale
ne constitue pas une garantie universelle de sûreté ou de physique complète.
