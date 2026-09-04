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

## Écarts produit encore ouverts

La présence d'une brique dans le noyau ne signifie pas encore que la façade Engine l'orchestre au
niveau d'un middleware fini. L'audit du 4 septembre distingue donc explicitement les écarts
restants :

| Capacité Mercuna publique | État BeyondTheStars | Écart concret à fermer |
|---|---|---|
| Requêtes toujours asynchrones avec objet de chemin mis à jour | Partiel | Le scheduler natif est asynchrone et annulable, mais `NavigationEngine::navigate` reste synchrone. Il faut un handle de requête Engine unique pour Ground, Surface et Volume, avec événements et publication atomique. |
| Recalcul automatique des chemins touchés par un rebuild ou une cible mobile | Partiel | `NavigationNavigator` le fait pour les snapshots Volume ; le lifecycle Engine multi-provider/Ground ne souscrit pas encore aux révisions des régions. |
| Jobs de build/query priorisés et time-slicés | Insuffisant | Ground affine en arrière-plan et les queries Volume ont une file prioritaire, mais il manque un ordonnanceur commun avec budgets de frame, dépendances et priorités agent/corridor. |
| Quadtree détaillé + polymesh Ground | Différent | Ground utilise aujourd'hui polymesh, BV-tree et tuiles/portails. Il n'a pas encore l'équivalent du quadtree Mercuna pour compacter la représentation détaillée et les requêtes spatiales. |
| Sélection automatique du meilleur graphe selon la taille de l'agent | Partiel | Les providers valident la clearance, mais l'Engine ne classe pas encore plusieurs régions compatibles pour sélectionner automatiquement la meilleure résolution. |
| LOD spatial superposé | Partiel | Les builds coarse/full et les résolutions multiples existent, sans politique Engine où une petite région haute résolution surcharge automatiquement une grande région basse résolution. |
| Obstacles arrêtés temporairement intégrés au graphe | Partiel | Occlusion dynamique, modifiers et avoidance existent séparément ; il manque le service de promotion `obstacle immobile -> delta local -> repath`, puis de retrait quand il repart. |
| Multi-waypoints continus au niveau Engine/ABI | Partiel | `NavigationNavigator::moveThrough/appendDestination` existe en C++, mais n'est pas encore exposé par la façade Engine et les bindings Java. |
| Grande distance sans perte de précision | Partiel | Les repères mobiles/rebasables existent, mais Ground et l'ABI exposent encore des coordonnées `float`; l'intégration doit construire en coordonnées locales et publier un repère d'origine explicite. |
| Archives et deltas directement pilotés par Engine | Partiel | `NavigationWorldArchive` sait sérialiser chunks et deltas, mais cette capacité n'est pas encore un workflow unifié de la façade multi-domaine. |
| Outil de test interactif générique | Partiel | Minecraft possède preview, debug draw et rapports rejouables ; il manque encore un outil engine-agnostic équivalent aux testing actors, capable de déplacer les extrémités et d'afficher les mises à jour en direct. |

Les trois priorités structurantes sont donc : (1) rendre la requête asynchrone native de première
classe dans Engine/ABI, (2) unifier build, invalidation et repath sous un ordonnanceur de jobs, puis
(3) ajouter la sélection automatique résolution/provider/LOD. Les autres écarts deviennent alors
des politiques branchées sur ce lifecycle au lieu de nouveaux systèmes parallèles.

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
