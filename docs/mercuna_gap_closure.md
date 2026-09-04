# Fermeture des écarts fonctionnels du noyau

État vérifié le 4 septembre 2026. Cette matrice compare les capacités du noyau
engine-agnostic de BeyondTheStars aux catégories publiques de Mercuna. Elle ne
prétend pas remplacer les années de validation terrain d'un produit commercial.

| Domaine | Contrat BeyondTheStars | Preuve native |
|---|---|---|
| Mouvement physique | Registry de modèles remplaçables, ABI de plugin C, modèle véhicule avec traction, freinage, rapports, drag et risque de basculement ; modèle 6-DoF avec poussée, lift, drag, stall, inertie et gravité configurable | `spatial-runtime`, `plugin-host`, `advanced-runtime-benchmark` |
| Trajectoires | Courbes cubiques continues validées contre le volume, table de longueur d'arc, courbure, vitesse sûre, retargeting et détection automatique des déviations/cibles mobiles | `trajectory-shape` |
| Formes | Sphère, capsule et boîte orientée ; rayons de support directionnels dans context steering et ORCA ; obstacles cinématiques externes | `trajectory-shape`, `avoidance` |
| Mondes mobiles | Providers attachés à des repères versionnés, prédiction linéaire/angulaire, chemins relatifs rebasables et invalidation déterministe | `spatial-runtime` |
| Liens spéciaux | Transitions de proximité, sauts balistiques résolus et validés, contraintes vitesse/durée/gravité/directions, parcours guidés par points | `spatial-runtime` |
| Requêtes spatiales | Projection simple/batch, navigabilité batch, sampling déterministe, distance de chemin batch, points atteignables et échantillonnage régulier d'un chemin | `spatial-runtime` |
| Surface | Providers triangulaires, projection avec normale, activation locale COW, tuiles streamées par invokers, budgets, reconstruction runtime et liens automatiques | `surface-navigation` |
| Avoidance | ORCA et context steering, contraintes murales, formes directionnelles, exclusions dirigées, groupes, obstacles stationnaires/cinématiques et récupération de blocage | `avoidance` |
| Résolution | Régions non chevauchantes possédant chacune leur taille de voxel, assemblées dans une seule requête multi-volume | `spatial-runtime` |
| Produit | ABI C/C++, plugins, simulateur et diagnostics renderer-independent. L'outil interactif de validation visuelle constitue l'étape suivante explicitement séparée | `core-api`, `c-api`, `plugin-host`, `production-runtime` |

## Techniques publiques suivies explicitement

Cette liste est le contrat de couverture du projet. Une optimisation Ground ne
doit jamais faire disparaître silencieusement une autre famille :

| Technique exposée ou discutée | Oracle de correction | Mesure dédiée |
|---|---|---|
| Hybride recherche spatiale hiérarchique + polymesh | `ground`, `ground-streaming` | `ground-navigation`, `ground-streaming` |
| Régions/tuiles persistantes, streaming, fusion et retrait | `ground-streaming`, `spatial-runtime` | `ground-streaming`, `world-state` |
| Rebuild local des zones sales et de leurs bordures | `ground-streaming` | `ground-streaming` |
| Graphe hiérarchique de portails entre régions | `ground-streaming`, `multi-domain` | `multi-domain`, `ground-streaming` |
| Publication grossière puis affinage atomique | `ground-streaming` | `ground-streaming` |
| Routes partielles arrêtées au vrai frontier | `ground`, `multi-domain` | `ground-scenarios` |
| Steps, sauts diagonaux, gaps, drops et liens automatiques | `ground` | `ground-scenarios`, `ground-navigation` |
| Filtres de requête et coûts configurables | `pathfinding`, `ground`, `plugin-host` | `navigation-pipeline`, `registry-pipeline` |
| SVO/octree sparse, plusieurs rayons et plusieurs résolutions | `pathfinding`, `spatial-runtime` | `volume-query`, `runtime-scalability` |
| Seeds de navigation et pruning des composantes inaccessibles | `volume`, `pathfinding` | `volume-query` |
| Invokers et génération bornée autour des agents/corridors prioritaires | `surface-navigation`, intégration Minecraft | `surface-navigation`, `ground-streaming` |
| Chunks précalculés, chargement/fusion/retrait et deltas runtime | `spatial-runtime`, `ground-streaming` | `production-runtime`, `world-state` |
| Un même graphe pour plusieurs tailles d'agent via clearance | `clearance`, `pathfinding` | `clearance`, `navigation-pipeline` |
| Ground ↔ Surface ↔ Volume et transitions spéciales | `multi-domain`, `surface-navigation` | `multi-domain`, `navigation-engine` |
| Obstacles dynamiques, ORCA et context steering | `avoidance`, `spatial-runtime` | `avoidance`, `advanced-runtime` |
| Trajectoires lissées, look-ahead et anticipation | `trajectory-shape`, `movement-controller` | `trajectory`, `advanced-runtime` |
| Chemins légers immuables interrogeables depuis les workers | `navigator`, ABI C/Java | `production-runtime`, `navigation-engine` |
| Cibles mobiles, direction d'arrivée et retargeting sans reconstruction globale | `trajectory-shape`, `navigator` | `trajectory`, `advanced-runtime` |
| Repères/mondes mobiles et retargeting | `spatial-runtime`, `trajectory-shape` | `advanced-runtime` |
| Requêtes asynchrones, annulation, deadlines et budgets | `navigator`, `spatial-runtime` | `production-runtime` |
| Déterminisme des builds et des routes | `ground`, `ground-streaming`, `pathfinding` | `ground-scenarios`, `snapshot-cow` |
| Diagnostics geometry → heightfield → regions → contours → polymesh → detail → links → query | `ground`, ABI Java | `ground-navigation`, `ground-streaming` |
| Mémoire compacte, snapshots COW et chemins légers thread-safe | `world-state`, `snapshot-cow` | `snapshot-cow`, `production-runtime` |

## Orchestration désormais portée par Engine

La présence d'une brique dans le noyau ne suffit pas : la façade Engine doit en posséder le
lifecycle. Le patch du 4 septembre ferme les sept contrats d'orchestration prioritaires sans les
réimplémenter dans Java ou dans Minecraft :

| Capacité Mercuna publique | État BeyondTheStars | Écart concret à fermer |
|---|---|---|
| Requêtes Engine asynchrones et annulables | Fermé | `NavigationEngineRequest` est un handle natif copiable, observable et annulable. Les requêtes mono- et multi-waypoints existent en synchrone et asynchrone ; l'ABI C et Java exposent le lifecycle nécessaire aux intégrations. |
| Recalcul automatique des chemins touchés | Fermé avec contrat hôte explicite | L'Engine invalide les caches qui intersectent les bounds modifiés, marque les routes concernées puis les recalcule depuis la prochaine position observée. L'hôte reste responsable de fournir le nouveau snapshot géométrique : le noyau ne peut pas deviner un changement Minecraft. |
| Ordonnancement commun build/query priorisé autour des agents | Fermé pour le lifecycle Engine | Les requêtes et reconstructions locales Ground partagent la même file stable et bornée. La distance aux agents augmente la priorité des zones locales. Le raffinement interne coarse-to-fine d'un stream reste un détail d'implémentation du provider, pas une seconde API publique. |
| Quadtree détaillé + polymesh Ground | Différent | Ground utilise aujourd'hui polymesh, BV-tree et tuiles/portails. Il n'a pas encore l'équivalent du quadtree Mercuna pour compacter la représentation détaillée et les requêtes spatiales. |
| Sélection automatique du meilleur graphe selon l'agent | Fermé | `NavigationRegionPolicy` borne les rayons compatibles, associe un niveau de détail et un facteur de coût ; le provider managé classe automatiquement les régions superposées pour chaque requête. |
| LOD spatial superposé | Fermé | `buildGroundLod` construit plusieurs streams persistants sous des politiques distinctes. La façade Java propose le même contrat avec `GroundLodLevel` et `GroundLodPolicy`. |
| Obstacles arrêtés temporairement intégrés au graphe | Fermé | Les observations stables sont promues en occlusions Volume et en géométrie Ground locale ; un déplacement ou retrait annule la promotion, invalide le cache et déclenche le repath. |
| Multi-waypoints continus au niveau Engine/ABI | Fermé | `navigateThrough` et `appendDestination` utilisent une `DestinationQueue` partagée par Engine et Navigator. Ils sont exposés en C++, ABI C et Java ; C++ fournit aussi l'appel multi-waypoints asynchrone direct. |
| Grande distance sans perte de précision | Partiel | Les repères mobiles/rebasables existent, mais Ground et l'ABI exposent encore des coordonnées `float`; l'intégration doit construire en coordonnées locales et publier un repère d'origine explicite. |
| Archives et deltas directement pilotés par Engine | Partiel | `NavigationWorldArchive` sait sérialiser chunks et deltas, mais cette capacité n'est pas encore un workflow unifié de la façade multi-domaine. |
| Outil de test interactif générique | Partiel | Minecraft possède preview, debug draw et rapports rejouables ; il manque encore un outil engine-agnostic équivalent aux testing actors, capable de déplacer les extrémités et d'afficher les mises à jour en direct. |

Les écarts qui restent ne sont donc plus ces sept lifecycles. Ils concernent surtout le passage
à l'échelle extrême : coordonnées Ground locales avec origine rebasable, archives/deltas pilotés
directement par Engine, véritable hiérarchie de LOD à plus de deux niveaux et banc visuel générique.
Les opérations d'Engine sont volontairement sérialisées lors de leur publication afin de conserver
un snapshot atomique ; l'asynchronisme retire le travail du thread hôte mais n'autorise pas deux
mutations concurrentes du même monde.

Les fichiers de baseline acceptent désormais des invariants exécutables (`==`,
`<=`, `>=`). Une simple mesure historique reste une télémétrie ; elle ne peut
plus être confondue avec une preuve de correction. Le benchmark
`ground-scenarios` exécute notamment 54 scénarios sur une matrice de résolutions
et de rayons, avec montée, descente, refus, résultat partiel, déterminisme et
validation de l'enveloppe physique.

Références publiques vérifiées : [Ground Navigation Features](https://mercuna.com/ground-navigation/features/),
[UE5 User Guide](https://mercuna.com/documentation/unreal-user-guide/),
[Any Surface Navigation User Guide](https://mercuna.com/documentation/any-surface-navigation-ue-user-guide/) et
[Mercuna 3.6](https://mercuna.com/mercuna-navigation-v3-6/). Elles documentent
notamment le graphe hybride quadtree/polymesh, le streaming, l'octree sparse,
les invokers, le look-ahead, les modifiers, les liens de drop automatiques, les
filtres et les vues intermédiaires de build. Elles ne documentent pas leur
pipeline interne de tests ; les oracles de rejeu ci-dessus sont donc notre
propre exigence d'ingénierie, pas une affirmation sur leur QA privée.

## Limites assumées

Les modèles physiques fournis sont des références déterministes destinées à la
prédiction et aux tests. Un moteur hôte peut enregistrer son propre modèle de
pneus, rigid bodies, aérodynamique ou vaisseau sans modifier le pathfinder.
L'éditeur, les composants spécifiques Unreal/Unity et les adaptateurs BT/EQS ne
font pas partie du noyau : leurs équivalents se brancheront sur les registries,
événements, snapshots et diagnostics existants.

La prochaine phase produit est un banc visuel connecté au simulateur. Il devra
afficher simultanément volumes/résolutions, surfaces, trajectoires, contraintes
ORCA, repères mobiles et transitions cinématiques, puis enregistrer les scénarios
et leurs métriques pour détecter les régressions.
