# Audit d'architecture — BeyondTheStars Native

> Archive historique non normative. L'architecture cible, l'état courant vérifié et les critères
> de sortie de dette sont maintenus dans [`strat.md`](../../strat.md).

Date : 28 août 2026  
Périmètre : `native/include`, `native/internal`, `native/src`, `native/backends`, CMake, tests, benchmarks, provenance et licences.  
Nature : audit statique d'architecture et de duplication. Ce document n'est pas un avis juridique ni un audit de sécurité offensif.

## Suivi d'implémentation

État final au 29 août 2026 : **refonte architecturale clôturée**. Les constats
ci-dessous sont conservés comme historique de décision ; toutes les tranches
correctives et tous les critères de réussite de la section 9 sont satisfaits.
Le système de plugins stable constitue le prochain chantier et ne fait pas
partie de cette refonte.

Les tranches correctives suivantes sont désormais intégrées :

- `NavDomain` et `NavAction` ont été descendus dans `Foundation` et sont désormais des identifiants nommés ouverts, ce qui coupe le cycle direct entre `Runtime/AgentProfile` et `Providers` sans imposer une taxonomie de jeu ;
- des handles générationnels fortement typés empêchent la confusion entre planners, providers, coûts, contraintes et heuristiques ;
- cinq registries spécialisés partagent uniquement un stockage privé et ne sont pas regroupés dans un service locator global ;
- `NavigationQueryCompiler` résout les registries une fois et produit un `CompiledQueryPipeline` autonome ;
- les registries et le pipeline sont compilés dans deux cibles objet internes, tout en conservant `BeyondTheStars::Native` comme unique produit installé ;
- un test dédié couvre les handles périmés, la réutilisation générationnelle, les contraintes et l'indépendance du pipeline compilé ;
- un benchmark Release sépare le coût de compilation du coût réel de recherche ;
- les volumes de snapshot sont `const` de bout en bout, sans `const_pointer_cast` dans le registre, le coordinateur ou les raycasts multi-volumes ;
- occupation statique, occlusion dynamique, hiérarchie et champ de distance partagent une génération COW lors de la capture ;
- un test dédié prouve qu'aucune mutation statique ou dynamique ultérieure ne fuit dans deux générations déjà capturées ;
- le champ de distance se clone directement au détachement au lieu d'être reconstruit depuis tous les obstacles ;
- l'occupation statique utilise des pages COW de 8×8×8 voxels et les tableaux denses de propagation utilisent eux aussi des pages COW ;
- les compteurs d'occlusion dynamique et les maps de hiérarchie SVO sont désormais paginés selon le même modèle ;
- `OccupancyDelta` est désormais l'unique transaction qui coordonne changements statiques/dynamiques, invalidation, distance, hiérarchie et révision ;
- un test transactionnel couvre les sources dynamiques superposées, la superposition statique/dynamique et les batchs sans effet ;
- le registre publie désormais volumes, index ID, BVH spatial et graphe via un `WorldState` immuable unique ; les chunks multi-volumes entrent et sortent en une transaction de génération ;
- la topologie coarse possède désormais des nœuds génériques, des portails orientés typés et des routes versionnées ; le coordinateur consomme ces routes sans réimplémenter A* ni calculer ses propres portails AABB ;
- la composition multi-volume conserve les coûts de segments et de transitions, les diagnostics ainsi que l'identité, les données applicatives et l'index d'entrée de chaque portail traversé ;
- le streaming résout les connexions de voxels de frontière sérialisées en portails monde exacts, puis publie volumes et topologie en une génération ; son registre n'est plus mutable depuis l'extérieur ;
- les codecs volume, chunk et monde partagent un unique lecteur/writer little-endian borné ;
- `VolumeHierarchy` possède désormais les pages, rebuilds et mises à jour incrémentales de la hiérarchie spatiale ;
- `VolumeClearanceField` possède le fallback exact, le cache, la propagation, les gradients, les invalidations et leur télémétrie ;
- hiérarchie et clearance consomment une même `VolumeOccupancyView` sans interface virtuelle, et les calculs géométriques de grille ne sont plus dupliqués ;
- `VolumeTraversalQuery` possède la traversabilité, les voisinages et la recherche du voxel libre sous une vue verrouillée unique ; `VolumeReachability` réutilise ce contrat et ne renvoie qu'une analyse à la transaction de `Volume` ;
- occupation statique, compteurs dynamiques, hiérarchie, clearance, révision et télémétrie dérivée appartiennent désormais à une seule génération interne `Volume::State` ; un snapshot partage cette génération et le premier write la détache en une opération ;
- `VolumeMutation` possède désormais le détachement COW, l'application des deltas, les invalidations, les rebuilds et les mises à jour incrémentales ; `Volume` ne fait plus que valider, verrouiller et déléguer ;
- les anciens bits hétérogènes de capacité sont remplacés par deux espaces d'identifiants fortement typés et extensibles : domaines de navigation et actions de transition ; les presets `ground`, `volume` et `surface` ne ferment pas le modèle ;
- les domaines et actions applicatifs sont filtrés par des sets génériques, les actions sont routées comme links puis exécutées par le registre de handlers avec capacité, timeout et annulation ; les tests couvrent un domaine zéro-gravité, une téléportation et une action custom jusqu'à son exécution.
- les alias et façades de transition `NavigationData*` ont été supprimés ; les contrats fondamentaux vivent sous `Foundation`, les réglages de génération sous `Volume`, l'occlusion dynamique sous `Runtime` et la matrice inter-volumes sous `Topology` ;
- la recherche directe possède désormais une seule façade `NavigationPlanner` ; l'interface virtuelle, l'alias `Pathfinder`, la pseudo-library, le coordinateur public et les quatre wrappers d'algorithme ont été retirés. Les stratégies restent privées et sont choisies par `QueryOptions` ou compilées par les registries.

Validation cumulée : 24/24 tests du core minimal, 26/26 tests full-stack, consumer du package installé et benchmarks Release. Sur cinq runs d'un monde explicite à 256 volumes et 255 portails, la publication atomique a une médiane de 0,217 ms, la capture immuable de 0,174 ms et une route traversant les 255 portails de 5,38 ms. Sur cinq runs de la topologie à 256 nœuds, la reconstruction a une médiane de 0,158 ms et 1 000 routes complètes une médiane de 13,93 ms. Sur six runs du `WorldState` à 128 volumes, la publication transactionnelle a une médiane de 49,9 µs contre 3,42 ms pour 128 publications progressives, soit 68,5× moins ; la recherche spatiale médiane mesure 91,2 ns et la capture complète 121 µs. Sur huit runs du cas de référence à 8 192 voxels occupés, la capture directe de 20 000 snapshots a une médiane de 197 ns ; le premier write partagé a une médiane de 0,98 ms en statique et 0,62 ms en dynamique, contre 7,3–8,7 ms avant pagination. Une comparaison contrôlée de l'extraction `VolumeMutation`, sur cinq paires Release alternées avec son commit parent dans la même session WSL, mesure respectivement 290 contre 304 ns pour la capture, 1,419 contre 1,478 ms pour le write statique et 0,703 contre 0,752 ms pour le write dynamique : aucune régression n'est observée malgré la variation de charge absolue. Sur 21 952 échantillons de clearance, le run d'extraction mesure 183,45 ns/requête à froid, 76,31 ns à chaud et 81,08 ns après mise à jour dynamique locale. La capture d'un snapshot runtime mono-volume complet est passée de la baseline historique de 5,00 ms à 0,0035 ms sur le run full-stack de référence. Sur la recherche locale de référence, la vue verrouillée unique mesure 12,30 µs contre 14,40 µs pour la baseline reprenant le verrou par voxel, soit 1,17× plus rapide ; le pruning d'un volume 32³ séparé en deux prend 19,05 ms.

## 1. Verdict initial — historique

BeyondTheStars dispose déjà d'une base fonctionnelle large et utile. Il ne faut pas jeter la stack ni lancer un rewrite intégral. En revanche, la structure actuelle n'est pas encore assez modulaire pour devenir sereinement une bibliothèque native stable, puis servir de base à des bindings Java.

Le principal problème n'est pas le nombre de fonctionnalités. C'est leur composition : une cible CMake unique contient encore la majorité du produit, des algorithmes et quatre backends intégrés ; plusieurs couches publiques se dépendent dans les deux sens ; `Volume` et `QueryOptions` concentrent trop de responsabilités ; le COW des snapshots est encore au grain du volume entier ; enfin, plusieurs façades conduisent au même moteur de pathfinding.

Décision recommandée : **rewrite ciblé et progressif des frontières et du modèle de données**, derrière des tests de caractérisation. Conserver les algorithmes et backends qui fonctionnent, puis remplacer les zones problématiques par strangulation. Le risque d'un rewrite total est supérieur à son bénéfice.

### Niveau de préparation actuel

| Axe | Évaluation | Motif principal |
|---|---:|---|
| Couverture fonctionnelle | Bonne | SVO, ground, surface, multi-domain, avoidance, runtime, streaming, cinématique et diagnostics sont présents. |
| Découpage physique | Moyen | Les dossiers sont lisibles, mais presque tout compile dans `beyond_the_stars_native`. |
| Découplage logique | Faible à moyen | Cycles `Runtime` / `Pathfinding` / `Providers` et types fondamentaux placés trop haut. |
| Évolutivité de l'API | Faible | API C++ très large, agrégateur massif, `QueryOptions` monolithique, C ABI trop étroite et non extensible par taille de structure. |
| Snapshots et concurrence | Avancé | État volume paginé et `WorldState` publié atomiquement, y compris pour les chunks multi-volumes ; budgets de contention à mesurer sous charges longues. |
| Testabilité | Moyenne | Bonne couverture de scénarios, mais peu d'unités fines et beaucoup de tests exécutables monolithiques. |
| Provenance | Correctement documentée | Commits et licences sont répertoriés, mais cela interdit de supprimer les notices tant que le code dérivé reste présent. |

## 2. Méthode et limites

L'audit a couvert :

- l'inventaire des sources et des cibles CMake ;
- le graphe des includes entre domaines ;
- les responsabilités des types centraux ;
- une recherche de blocs de code normalisés répétés et de duplications sémantiques ;
- les chemins de snapshot, de sérialisation et de planification multi-volume ;
- la surface des APIs C++ et C ;
- les mentions de provenance et les textes de licence embarqués.

Le dépôt contient environ 29 000 lignes de code C/C++ dans le périmètre natif, dont une part importante provient des backends intégrés. Les cinq plus gros fichiers sont des sources ground issues de Recast/Detour ; leur taille ne doit pas être attribuée au code produit BeyondTheStars.

Une analyse statique ne peut pas prouver qu'aucune duplication conceptuelle n'existe. Les duplications listées ci-dessous sont celles confirmées par le code, et non une promesse d'exhaustivité mathématique. Aucun changement fonctionnel n'avait été appliqué pendant la phase d'observation initiale ; le suivi en tête de document décrit les tranches réalisées ensuite.

## 3. Constats prioritaires

### P1 — Snapshots : défaut de capture corrigé, granularité COW encore insuffisante

État initial observé :

- `Volume::immutableSnapshot()` acquiert le verrou, alloue un nouveau `Volume`, recopie les ensembles, les maps et la hiérarchie, puis reconstruit le champ de clearance ;
- `VolumeRegistry::captureSnapshot()` convertit ensuite le `shared_ptr<const Volume>` en `shared_ptr<Volume>` avec `std::const_pointer_cast` ;
- `NavigationSnapshot` stocke donc des volumes mutables, même si l'instance est exposée via un pointeur const.

Conséquences initiales :

- coût de capture proportionnel à la taille totale du monde ;
- pic mémoire à chaque snapshot ;
- reconstruction de clearance pendant la capture ;
- immutabilité non garantie par les types ;
- streaming et requêtes asynchrones difficiles à faire monter en charge.

Correction déjà appliquée : la capture partage désormais en O(1) l'état du volume et son champ de distance, et toutes les APIs de lecture transportent des `shared_ptr<const Volume>`, sans cast retirant `const`. Les tests couvrent l'isolation des obstacles statiques, de l'occlusion dynamique et des révisions.

Correction supplémentaire appliquée : l'occupation statique est répartie en pages COW de 8×8×8 voxels. Les cellules et bits d'occupation du champ de distance propagé sont également paginés ; une copie de génération ne duplique donc plus leur stockage dense. Le coût du premier write mesuré a été divisé par environ quinze.

Correction finale de cette tranche : les maps de hiérarchie et les compteurs de sources dynamiques sont eux aussi paginés. L'ensemble de l'état navigation d'un volume partage maintenant ses pages non modifiées entre générations. Les pointeurs COW auparavant séparés et les compteurs atomiques externes ont ensuite été réunis dans une génération `Volume::State` unique : occupation, propagation de distance, hiérarchie et révision ne peuvent plus provenir de générations différentes. Le test COW caractérise aussi la stabilité de la clearance et de la hiérarchie après mutation du volume live.

La publication monde atomique est désormais appliquée : index ID, BVH spatial,
graphe de connectivité et volumes proviennent de la même génération immuable.
Le cache de lectures reste mutable et synchronisé en interne pour ses
statistiques et ses échantillons, même si cette mutabilité n'affecte pas la
sémantique de navigation du snapshot. Sa séparation éventuelle en cache
éphémère par lecteur est une optimisation de contention, pas une correction de
cohérence.

### P1 — `Volume` est un objet central surchargé

Après les extractions réalisées, `Volume` conserve actuellement :

- repères et conversions monde/voxel ;
- façade publique de lecture de l'occupation, de la hiérarchie et de la clearance ;
- validation des commandes publiques et acquisition du verrou de génération ;
- production de snapshots ;
- synchronisation.

Le codec de persistance, la hiérarchie spatiale, le champ de distance, les recherches locales, l'analyse de reachability et l'orchestration transactionnelle sont maintenant extraits. `VolumeMutation` constitue la frontière unique de commit : il possède le COW, les deltas statiques et dynamiques, la clearance, la hiérarchie et la révision. `Volume` délègue les requêtes à une vue interne cohérente sous un verrou unique, puis transmet les commandes validées au mutateur. Le fichier d'implémentation est descendu à environ 310 lignes et tout son état navigation appartient à une génération interne unique. Une nouvelle subdivision de `Volume` n'est plus prioritaire tant que la façade publique reste stable ; le prochain gain architectural doit viser le moteur de recherche commun et la composition multi-volume.

### P1 — Composition multi-volume et topologie coarse corrigées

État initial observé : le coordinateur maintenait sa propre recherche coarse et
déduisait ses transitions des AABB. Ce chemin pouvait diverger du graphe monde
et ne transportait aucun contrat de portail explicite jusqu'au résultat final.

État au 29 août 2026 : `PathComposer` additionne sans recalcul destructeur les
coûts détaillés, compteurs, corridors, clearances et diagnostics des segments.
La recherche coarse est centralisée dans `NavigationConnectivityGraph`, avec
des `NavigationPortal` orientés contenant sortie, entrée, coût additionnel et
donnée applicative. `NavigationPathCoordinator` reçoit une `NavigationRoute`
versionnée et conserve dans le `Path` chaque portail réellement traversé ainsi
que l'index du point d'entrée final. Les tests couvrent le choix de la route
orientée la moins chère, le coût applicatif, la donnée opaque, la composition
et le rejet transactionnel d'un portail invalide.

Correction finale de cette tranche : l'assembleur privé du streaming résout les
connexions sérialisées `ChunkBoundaryVoxel` vers les volumes chargés, vérifie
que les deux voxels sont des frontières traversables et que leur écart respecte
le budget du streaming, puis produit les positions monde exactes.
`VolumeRegistry::publishWorld()` valide et publie simultanément
la liste complète des volumes et des portails. Une connexion sans réciproque
reste directionnelle ; un chunk sans métadonnée reste déconnecté. Le test utilise
un portail volontairement décentré afin de prouver qu'aucun centre d'AABB n'est
réintroduit. Le déchargement retire les volumes et portails en une génération,
tandis qu'un snapshot antérieur conserve sa route.

Complément du 29 août 2026 : la production de ces métadonnées est désormais
centralisée dans `NavigationChunkBuilder`. Le builder travaille sur des copies,
extrait les frontières de toutes les partitions, accumule les candidats de tous
les chunks avant le tri et applique une seule limite globale par voxel. Il
supprime ainsi la faille de l'ancien helper paire par paire, qui effaçait les
connexions déjà calculées lorsqu'un troisième chunk était traité. L'archive
expose `addGeneratedChunks()` comme transaction complète ; `addChunk()` conserve
sa sémantique brute pour les archives décodées ou les topologies explicitement
créées. Les tests prouvent le cas gauche-centre-droite, l'absence de mutation
sur échec, les partitions internes, le round-trip archive et un trajet runtime
sans préparation manuelle.

### P1 — Les dépendances de couches forment des cycles conceptuels

Cycles confirmés :

- `Runtime` dépend de `Pathfinding` pour les chemins, le follower, les filtres et le coordinateur ;
- l'implémentation `pathfinding/search` dépend de `Runtime/NavigationDiagnostics` ;
- `providers/multi_domainPlanner` dépend de `Runtime/AgentProfile` ;
- `Runtime/AgentProfile` dépend de `Providers/INavigationProvider` uniquement pour obtenir `NavDomain` ;
- `Runtime` dépend ensuite de `providers/multi_domainPlanner` via l'action system et le système unifié.

Une arborescence ne constitue pas une architecture si les dépendances la traversent dans les deux sens. Les types `NavDomain`, `NavAction`, identifiants, chemins, statuts, budgets et interfaces d'observation doivent descendre dans un module `model`/`contracts` sans dépendance vers le runtime.

### P1 — Une seule cible CMake masque les modules

`BeyondTheStars::Native` est actuellement la seule bibliothèque produit. Les options ground/avoidance ajoutent ou retirent simplement des listes de sources dans cette cible. Les backends distance, spatial, avoidance et ground partagent donc l'unité de livraison et une partie de la configuration de compilation du produit.

Conséquences :

- frontières non vérifiées par l'éditeur de liens ;
- temps de compilation et d'indexation plus élevés ;
- impossible de tester facilement un module isolé ;
- visibilité de symboles et licences plus difficiles à contrôler ;
- optionalité essentiellement préprocesseur/source-list.

La contrainte « une seule stack et une seule API » n'impose pas une seule cible interne. Il faut garder **une façade publique installable**, mais composer plusieurs bibliothèques privées.

### P2 — `QueryOptions` mélange au moins six responsabilités

Le même struct contient :

- choix de l'algorithme et de l'heuristique ;
- forme/taille de l'agent ;
- modèle de coût et filtre ;
- options hiérarchiques ;
- post-traitement, corridor et trajectoire ;
- cinématique ;
- budget, deadline et annulation ;
- observer de diagnostics.

Cela rend la validation, le cache, la sérialisation, la compatibilité ABI et les tests combinatoires difficiles.

Découpage proposé :

- `AgentShape` ;
- `SearchPolicy` ;
- `TraversalPolicy` ;
- `KinematicLimits` ;
- `PostProcessPolicy` ;
- `QueryBudget` ;
- `QueryControl` pour annulation/deadline ;
- `QueryTraceSink` injecté séparément.

### P2 — Plusieurs façades publiques représentent la même opération

La recherche volumétrique est exposée à travers :

- `INavigationPathfinder` ;
- `NavigationVolumePathfinder` ;
- l'alias `Pathfinder` ;
- `NavigationPathLibrary` ;
- `NavigationAStar`, `NavigationThetaStar`, `NavigationLazyThetaStar` et `NavigationKinematicAStar` ;
- des méthodes de commodité dans le registre et le snapshot.

Les classes spécifiques sélectionnent souvent un enum puis rappellent `NavigationVolumePathfinder`. Cela multiplie la surface publique sans ajouter de capacité.

Correction cible : une seule interface publique de requête (`INavigationService` ou `NavigationContext`), et des stratégies d'algorithme privées. Garder éventuellement une API experte dans un composant séparé, pas dans l'entrée principale.

### P2 — Plusieurs index et graphes pouvaient diverger

État initial : `VolumeRegistry` coexistait avec un
`NavigationVolumeIDSystem` public et le streaming exposait son graphe de chunks
comme une seconde autorité de navigation. Les opérations de streaming
publiaient en outre les volumes d'un même chunk un par un.

État au 29 août 2026 : `NavigationVolumeIDSystem` est supprimé. Le
`WorldState` interne possède dans une génération la table d'identifiants, les
métadonnées, le BVH spatial, la connectivité et les volumes. Les mutations par
lot sont validées avant une unique publication atomique ; un chunk de plusieurs
volumes ne peut plus être observé partiellement. Le graphe des descripteurs de
streaming reste un catalogue légitime de chunks éventuellement non chargés,
mais il n'est plus exposé comme état du monde : seule l'opération explicite
`routeRegisteredChunks()` est publique.

### P2 — La surface publique est trop large

`<beyond_the_stars/beyond_the_stars.h>` inclut à la fois l'ABI C et un agrégateur C++ qui inclut presque tous les sous-systèmes. Plusieurs headers publics incluent des implémentations concrètes : par exemple `i_navigation_provider.h` dépend de `NavigationPathLibrary.h`.

Correction cible :

- `BeyondTheStars/Native.h` : façade C++ minimale ;
- `beyond_the_stars/native_api.h` : ABI C autonome ;
- headers experts explicites par composant ;
- implémentations concrètes et détails de recherche en privé ;
- politique de symbol visibility explicite, sans dépendre de `WINDOWS_EXPORT_ALL_SYMBOLS` à terme.

### P2 — L'ABI C n'est pas encore prête pour une évolution longue

L'ABI C est proprement opaque pour les volumes et chemins, mais elle ne couvre que la création d'un volume simple et une recherche basique. Les structs publics n'ont pas de champ `struct_size`/version et les erreurs ne fournissent pas de diagnostic structuré.

Avant les bindings Java, introduire un contexte opaque unique, des handles de snapshot et de requête, des descripteurs versionnés par taille, une récupération d'erreur par contexte et des fonctions d'annulation. L'ABI C doit appeler la façade d'application, pas instancier directement le modèle interne.

### P3 — Bruit de manifeste et cohérence de nommage

- `Navigation.cpp` et `pathfinding/core/INavigationPathfinder.cpp` ne contiennent qu'un include ;
- les lecteurs conservent les anciens magics uniquement pour la compatibilité des archives historiques ; les nouvelles archives utilisent `BTSVOL01`, `BTSCHK01` et `BTSWLD01` ;
- les namespaces sont presque entièrement plats (`beyond_the_stars`) malgré les domaines physiques ;
- le mot « backend » est approprié pour une implémentation privée, mais les noms hérités visibles dans les guards, commentaires et formats doivent être confinés aux adapters ou codecs de compatibilité.

Ces éléments ne justifient pas un rewrite, mais ils doivent être nettoyés pendant la migration.

## 4. Duplications confirmées

### 4.1 Boucles de recherche A* / Theta* / Lazy Theta*

Les trois implémentations répètent la même orchestration : initialisation, pop de queue, interruption, fermeture, visite des voisins, filtrage du corridor, filtre de requête, contrôle diagonal, contrôle de révision et finalisation. Theta* et Lazy Theta* partagent en plus une grande partie de la relaxation par parent.

Action : créer un moteur de recherche commun privé avec politiques de relaxation/réparation. Les variantes ne doivent définir que leur règle algorithmique. Ne pas rendre ce moteur public.

### 4.2 Codec binaire

`writeU32`, `writeU64`, `readU32`, `readU64` et les conversions float sont redéfinis dans :

- `NavigationData.cpp` ;
- `NavigationDataChunk.cpp` ;
- `runtime/navigation_world_archive.cpp`.

Action : `serialization::BinaryReader`, `BinaryWriter`, `Crc32` et lecture bornée commune. Tous les parsers doivent partager les mêmes contrôles d'overflow, de taille maximale et d'endianess.

### 4.3 Pipeline de mutation d'occupation

La mise à jour du champ de clearance, la construction de `hierarchyChanges`, la mise à jour de hiérarchie et la révision sont répétées entre `NavigationData.cpp` et `navigation_dynamic_occlusion.cpp`, avec plusieurs variantes dans `NavigationData.cpp`.

Action : une transaction `OccupancyDelta` validée, puis un unique `applyOccupancyDelta()` qui publie ensemble occupation, distance, hiérarchie et révision.

### 4.4 Façades de pathfinding

Les wrappers d'algorithme, la bibliothèque statique, le pathfinder concret, l'interface et les méthodes de commodité ne dupliquent pas forcément des corps de fonction, mais dupliquent la responsabilité publique. C'est une duplication d'API et de maintenance.

Action : façade unique, stratégies privées et compatibilité temporaire via wrappers dépréciés.

### 4.5 Façade multi-domain

État initial : `UnifiedNavigationSystem` déléguait presque toutes ses méthodes à
`MultiDomainPlanner`, sauf l'application des capacités de l'agent avant
`findPath`.

État au 29 août 2026 : la façade dupliquée est supprimée. L'application possède
et configure un unique `MultiDomainPlanner`. `AgentRoutePlanner` en reçoit une
référence const et ne possède aucun registre ; son composant privé
`AgentRoutePolicyCompiler` intersecte domaines et actions et applique le rayon
effectif. Les tests de routage agent et de contrôle du mouvement sont désormais
deux exécutables séparés. L'ancien nom `UnifiedNavigationSystem` n'est pas
conservé comme alias afin de ne pas maintenir deux contrats publics concurrents.

### 4.6 Graphes et recherches de volume

État initial : la sélection du meilleur volume par containment/taille
apparaissait dans le registre et le coordinateur. La connectivité coarse et la
recherche de route étaient maintenues à plusieurs endroits.

État au 29 août 2026 : `WorldSpatialIndex` choisit le volume, le `WorldState`
route par identifiants dans une topologie de la même génération et le
coordinateur consomme cette route. Le streaming réutilise le même graphe typé
pour son catalogue distinct. Il ne subsiste plus de seconde boucle A* coarse ni
de calcul de portail AABB dans le coordinateur.

### Ce qui n'est pas une duplication à supprimer

- les conversions de types à la frontière d'un backend sont des adapters légitimes ;
- les sources Recast/Detour, RVO2-3D, dynamicEDT3D et libmorton ne doivent pas être « nettoyées » comme du code produit ;
- des algorithmes réellement différents peuvent partager un moteur sans être fusionnés fonctionnellement.

## 5. Architecture cible

Le root produit reste `native/`. Les futurs bindings seront des packages frères. La stack conserve une API installable unique, mais son implémentation devient une composition de modules vérifiables.

```text
native/
├── include/beyond_the_stars/
│   ├── Native.h                  # façade C++ stable et minimale
│   └── native_api.h               # ABI C stable
├── src/
│   ├── model/                    # Vec3, Aabb, IDs, Path, erreurs, domaines
│   ├── contracts/                # interfaces sans dépendance runtime
│   ├── world/
│   │   ├── snapshot/             # état immuable, générations, COW
│   │   ├── occupancy/            # deltas et transactions
│   │   ├── spatial/              # SVO, index spatial, clearance
│   │   └── serialization/        # codecs et formats versionnés
│   ├── planning/
│   │   ├── search/               # moteur commun + stratégies
│   │   ├── hierarchy/            # coarse route, régions, portails
│   │   ├── trajectory/           # post-process et cinématique
│   │   └── multidomain/          # composition de providers
│   ├── providers/
│   │   ├── volume/
│   │   ├── ground/
│   │   └── surface/
│   ├── motion/
│   │   ├── following/
│   │   ├── steering/
│   │   └── avoidance/
│   ├── runtime/
│   │   ├── scheduler/
│   │   ├── streaming/
│   │   ├── actions/
│   │   └── navigation_service/
│   ├── observability/            # traces, métriques, debug primitives
│   └── c_api/                    # traduction ABI vers NavigationService
├── internal/                     # headers privés partagés entre modules
├── backends/                     # snapshots upstream privés, inchangés
├── tests/
│   ├── unit/
│   ├── component/
│   ├── contract/
│   ├── integration/
│   ├── regression/
│   └── fuzz/
├── benchmarks/
└── tools/
```

### Graphe de dépendances autorisé

```text
model
  ↑
contracts ───────────────┐
  ↑                      │
world ← backends spatial │
  ↑                      │
planning ← providers ← backends ground
  ↑
motion ← backend avoidance
  ↑
runtime
  ↑
public facade / C API / futurs bindings
```

Règles :

1. `model` ne dépend d'aucun autre module produit.
2. `contracts` dépend seulement de `model`.
3. Un backend upstream n'est jamais inclus depuis un header public.
4. `planning` ne dépend jamais de `runtime` ; il émet des événements via un contrat bas niveau.
5. `runtime` orchestre, mais ne possède pas les algorithmes.
6. Les bindings ne voient que l'ABI C.
7. Les dépendances interdites sont testées en CI par cibles CMake distinctes.

### Cibles CMake internes proposées

```text
bts_model
bts_contracts
bts_world
bts_planning
bts_providers
bts_motion
bts_runtime
bts_observability
bts_backend_spatial
bts_backend_distance
bts_backend_ground       # optionnel
bts_backend_avoidance    # optionnel
bts_c_api
beyond_the_stars_native  # façade installable
BeyondTheStars::Native   # alias public conservé
```

Les backends peuvent être des cibles `OBJECT` ou `STATIC` privées. Le choix doit être guidé par la visibilité des symboles, le packaging et le temps de link, pas par la volonté d'afficher plusieurs produits aux consommateurs.

## 6. Stratégie de rewrite

### À réécrire en priorité

1. snapshot/world state, pour obtenir de la vraie immutabilité et du partage structurel ;
2. transaction de mutation d'occupation ;
3. codecs binaires communs et formats versionnés ;
4. contrats fondamentaux et découpage de `QueryOptions` ;
5. moteur commun de recherche ;
6. route coarse/portails et composition des coûts multi-domain ;
7. façade publique et ABI C versionnable.

### À conserver et encapsuler

- logique mathématique et géométrique déjà testée ;
- SVO et requêtes spatiales dont le comportement est caractérisé ;
- algorithmes A*/Theta*/Lazy Theta*/cinématique, après extraction de leur moteur commun ;
- ground, surface, avoidance, steering, streaming et scheduler tant que les contrats les isolent ;
- tests de scénario et benchmarks comme oracle de non-régression.

### À ne pas réécrire maintenant

- les sources upstream simplement pour changer leurs noms ;
- Recast/Detour ou RVO2-3D sans preuve de limite mesurée ;
- tout le produit en une branche longue sans jalons compilables.

## 7. Licences et provenance

Un rewrite ne fait **pas automatiquement** disparaître une licence. Renommer des classes, déplacer des fichiers, reformater, changer les namespaces ou réorganiser un algorithme dérivé ne transforme pas le code en œuvre indépendante.

État constaté :

- la base porte encore un copyright Nav3D dans le `LICENSE` racine ;
- les sources avoidance indiquent explicitement être dérivées de RVO2-3D et portent Apache-2.0 ;
- le champ de distance indique explicitement être dérivé de dynamicEDT3D et porte BSD-3-Clause ;
- les sources ground conservent le copyright Recast/Detour et la licence zlib ;
- le spatial intégré contient une licence MIT libmorton.

Obligations textuelles pertinentes :

- MIT exige de conserver le copyright et la permission dans les copies ou portions substantielles : <https://opensource.org/license/mit> ;
- Apache-2.0 section 4 impose notamment la copie de la licence, l'indication des fichiers modifiés et la conservation des notices pertinentes dans les sources dérivées distribuées : <https://www.apache.org/licenses/LICENSE-2.0.html> ;
- BSD-3-Clause impose la conservation du copyright, des conditions et du disclaimer dans les redistributions source : <https://opensource.org/license/BSD-3-clause> ;
- zlib interdit de présenter une version altérée comme l'originale et interdit de retirer la notice d'une distribution source : <https://www.zlib.net/zlib_license.html>.

Conclusion opérationnelle :

- **ne supprimer aucune licence actuellement** ;
- conserver les backends et leurs notices dans des frontières identifiables ;
- pour remplacer un composant par une implémentation réellement indépendante, définir une spécification comportementale, faire écrire le nouveau code sans copier le code source, tracer la provenance des auteurs/commits et faire une comparaison seulement par tests black-box ;
- supprimer la notice d'un composant uniquement après disparition de tout code et de toute portion substantielle dérivée de cette origine, avec revue juridique si l'objectif commercial le justifie ;
- l'idée générale d'un algorithme peut être réimplémentée, mais ce constat ne permet pas de déclarer automatiquement une implémentation indépendante.

La meilleure architecture n'est pas celle qui cache les origines. C'est celle qui rend leur périmètre précis, remplaçable et auditable.

## 8. Plan de migration recommandé

Chaque étape doit rester compilable, testée et benchmarkée. Les commits suivent Conventional Commits.

### Étape 0 — Baseline et garde-fous

- figer les résultats actuels de tous les tests et benchmarks ;
- ajouter tests de caractérisation du coût multi-volume, des snapshots et de la sérialisation ;
- ajouter une matrice de dépendances autorisées ;
- supprimer seulement les unités de traduction vides.

Exemples : `test(architecture): characterize snapshot and route composition`, puis `chore(native): remove empty translation units`.

### Étape 1 — Extraire `model` et `contracts`

- déplacer les types fondamentaux, IDs, domaines, actions, statuts et DTOs ;
- introduire `QueryBudget`, `QueryControl`, `SearchPolicy`, `KinematicLimits` et `PostProcessPolicy` ;
- déplacer le sink de diagnostics hors du runtime ;
- couper les cycles d'include.

Critère : `bts_model` et `bts_contracts` compilent seuls et ne dépendent d'aucun runtime/backend.

### Étape 2 — Réécrire le world state et les snapshots

- pages/chunks immuables ;
- copy-on-write des seules régions touchées ;
- index ID, spatial et graphe publiés dans la même génération ;
- aucun `const_pointer_cast` ;
- benchmark mémoire/latence de capture avant/après.

Critère : coût de capture quasi constant hors chunks modifiés et aucun objet mutable atteignable depuis un snapshot.

État au 29 août 2026 : capture partagée, const-correctness, occupation statique/dynamique paginée, distance paginée, hiérarchie paginée et isolation multi-générations sont terminées. La transaction `OccupancyDelta` garantit une publication locale cohérente. Une génération volume unique possède sources, structures dérivées et révision ; le premier write après snapshot détache cette génération une seule fois. Le registre publie désormais un unique `WorldState` immuable contenant volumes, métadonnées, index par ID, BVH spatial et graphe de connectivité. Les lecteurs chargent cet état une seule fois ; une capture reconstruit le même ensemble avec des volumes const figés. Les mutations structurelles par lot et les chargements/déchargements de chunks multi-volumes publient une seule génération. Un test concurrent vérifie qu'aucune génération déchirée ou aucun chunk partiel n'est observable.

Mesures Release WSL sur six runs à 128 volumes : médiane de 49,9 µs pour une publication transactionnelle contre 3,42 ms pour 128 publications progressives, soit 68,5× moins. La recherche spatiale sans allocation a une médiane de 91,2 ns et la capture immuable complète de 121 µs. La publication inclut volontairement la reconstruction des index et du graphe : le coût est payé par l'écriture afin de garder le chemin de lecture sans verrou global.

### Étape 3 — Unifier mutation et persistance

- `OccupancyDelta` transactionnel ;
- mise à jour unique occupation/clearance/SVO/révision ;
- reader/writer binaire commun ;
- nouveau magic BeyondTheStars, avec lecteur de compatibilité isolé pour l'ancien format ;
- tests fuzz et limites centralisés.

État au 28 août 2026 : la transaction d'occupation est unifiée dans `VolumeMutation` et le codec d'archive volume a été extrait de `Volume` vers le module interne `Persistence`. Le mutateur détache une génération partagée, applique les sources, puis met à jour sélectivement clearance, hiérarchie et révision. Les mutations de compteur sans changement d'occupation ne déclenchent aucun travail dérivé ; les tests le caractérisent explicitement. Volume, chunk et monde utilisent désormais un unique lecteur/writer little-endian borné. Les nouveaux magics sont `BTSVOL01`, `BTSCHK01` et `BTSWLD01`; les lecteurs acceptent encore les trois formats historiques. Aucune primitive binaire n'est dupliquée dans les codecs natifs. La hiérarchie spatiale est extraite dans `VolumeHierarchy`. Le calcul de clearance complet est extrait dans `VolumeClearanceField`, qui possède cache, propagation, fallback exact, gradients et invalidations. Les composants consomment `VolumeOccupancyView` sans callback virtuel ; `VoxelGridGeometry` centralise les formules de repère, la conversion monde/voxel et les directions cardinales. `VolumeTraversalQuery` regroupe traversabilité, voisinages et closest-free sous une vue verrouillée unique. `VolumeReachability` produit une analyse pure que `Volume` transmet ensuite au mutateur. Une suite dédiée caractérise les connectivités, les budgets exacts, les entrées invalides, l'absence de mutation sur échec et le pruning d'une composante déconnectée.

### Étape 4 — Unifier le moteur de planification

- moteur de recherche commun privé ;
- stratégies A*, Theta*, Lazy Theta* et cinématique ;
- graphe de portails explicites ;
- agrégation correcte du coût, corridor, clearance et diagnostics ;
- disparition progressive des façades redondantes.

État au 29 août 2026 : le provider Surface ne contient plus la soudure de
géométrie, la construction du graphe et A*. Ces responsabilités vivent dans
trois composants internes purs, tandis que la façade publie des générations de
graphe immuables partagées. Les lectures ne recopient plus tous les patches à
chaque requête ; les changements locaux publient une nouvelle génération. Le
contrat d'exécution Surface couvre désormais annulation et deadline, et un
benchmark Release dédié caractérise 8 192 patches et 50 requêtes répétées.
Le context steering est également séparé en construction du voisinage spatial,
résolution des vitesses et intégration de la récupération. Les structures et
lookups chauds restent privés et sans dispatch dynamique ; la façade publique
ne contient plus l'algorithme de foule monolithique.
Le benchmark Release de référence après extraction conserve 200 agents et 10
steps, produit le checksum déterministe 407.158 et termine la foule en 91,87 ms.
Le planner multi-domaines est désormais une façade opaque sur un store qui
publie des générations de graphe immuables. La recherche de route utilise un
index des transitions sortantes par provider, respecte annulation, deadline,
budgets de transitions et d'expansions, puis délègue l'assemblage et la
préservation des diagnostics à un composant séparé. Les actions restent des
identifiants applicatifs : les tests opposent notamment `test.climb` et
`test.phase-shift`, ainsi qu'un lien intra-provider de téléportation, sans aucun
cas spécial dans le moteur. Le benchmark Release à 256 providers et 255
transitions construit le graphe en 6,89 ms et résout 50 chaînes complètes en
6,37 ms, soit 127 µs par route, avec checksum `76650`.
La route coarse multi-volume est désormais portée par un module `Topology`
indépendant du runtime. Ses nœuds sont génériques et ses portails dirigés sont
des valeurs typées ; les publications explicites sont validées avant échange de
génération. Le coordinateur planifie les segments selon cette route et le
composeur remappe les métadonnées de portail après fusion des points. Le
benchmark Release à 256 nœuds mesure une médiane de 0,158 ms pour reconstruire
le graphe et 13,93 ms pour 1 000 routes complètes.
Le streaming consomme désormais les connexions de frontière persistées au lieu
de reconstruire des liens géométriques entre chunks chargés. L'assemblage reste
un composant privé sans dispatch virtuel ; la seule transaction publique est
`VolumeRegistry::publishWorld()`. Sur cinq runs Release à 256 volumes et 255
portails, les médianes sont de 0,217 ms pour la publication, 0,174 ms pour la
capture et 5,38 ms pour une route traversant les 255 portails.
La génération en amont est maintenant mesurée séparément. Le hash spatial privé,
partitionné par orientation de face, réduit la médiane de cinq runs WSL Debug à
32 chunks de 65,24 à 47,93 ms, soit 1,36×, en ne soumettant que 6 200 des
3 211 264 paires possibles aux validations exactes (99,8 % rejetées au broad
phase). Avant la parallélisation, cinq runs Release à 256 chunks donnaient une
médiane de 73,34 ms pour 14 336 voxels de frontière et 24 480 connexions ;
51 000 paires seulement étaient testées sur 205 520 896 possibles. Les tests
couvrent aussi des coordonnées négatives et des volumes adjacents de résolutions
différentes.

État au 29 août 2026 : la validation exacte des candidats est maintenant
parallélisée par lots bornés, avec un nombre de workers configurable et un mode
automatique plafonné. Le tri et la troncature restent locaux à chaque voxel ; un
test sérialise les résultats à un et quatre workers et exige une égalité octet
par octet. Les échecs d'allocation ou de démarrage d'un worker restent confinés
à la copie de préparation. Sur cinq runs WSL Release à 256 chunks, la médiane
mono-worker est de 58,28 ms et celle du mode automatique à 16 workers de 21,05
ms, soit 2,77× plus rapide. Les deux modes testent exactement 51 000 candidats
et produisent 14 336 voxels de frontière et 24 480 connexions.

Le rebaking local est désormais une opération distincte dans le module
`Streaming`, et non une responsabilité ajoutée à l'archive. Une liste typée de
remplacements est validée globalement, puis l'algorithme reconstruit l'union des
voisinages géométriques anciens et nouveaux. Il réutilise directement les
chunks éloignés et évalue un anneau de contexte afin que chaque voxel rebâti
classe tous ses candidats avant la troncature top-N. Les chunks de contexte ne
sont pas publiés. L'archive ne publie les nouveaux records et estimations de
mémoire qu'après réussite complète. Les tests vérifient les identités de
`shared_ptr`, la disparition des anciens IDs, un déplacement entre deux zones,
l'absence de mutation sur erreur et la parité binaire avec un rebuild complet.
Sur cinq runs WSL Release à 256 chunks, le remplacement central évalue 5 chunks,
en rebâtit 3, en réutilise 253 et teste 800 candidats. La médiane est de 1,703 ms
contre 23,068 ms pour le rebuild complet, soit un gain de 13,7×.

### Étape 5 — Composer les vraies cibles internes

- créer les targets par module ;
- rendre les backends privés et optionnels ;
- appliquer warnings/lint par cible ;
- vérifier que le core minimal compile sans ground/avoidance ;
- conserver `BeyondTheStars::Native` comme unique contrat consommateur.

État au 29 août 2026 : terminé. Les sources explicites sont classées une seule
fois dans les cibles objet `bts_foundation`, `bts_world`, `bts_planning`,
`bts_registry`, `bts_providers`, `bts_observability`, `bts_runtime` et
`bts_c_api`. Ground et avoidance séparent leur adapter détenu de leur backend
intégré. Les warnings stricts s'appliquent par cible détenue, les backends
restent privés et `BeyondTheStars::Native` est le seul produit installé. Une
validation CMake interdit les dépendances ascendantes Foundation/World/Planning/
Providers. Les 27 tests full-stack, les 25 tests minimaux et un consommateur
recompilé depuis le package installé passent après cette séparation.

### Étape 6 — Stabiliser façade et ABI

- `NavigationContext`/`INavigationService` comme façade C++ ;
- handles C pour contexte, snapshot, query et path ;
- structs C extensibles via taille/version ;
- annulation et diagnostics structurés ;
- test d'un consumer installé et préparation des bindings Java, sans les créer maintenant.

État au 29 août 2026 : `NavigationNavigator` est maintenant une façade à
implémentation opaque, non copiable et transférable. Son header public ne
stocke plus le scheduler, les snapshots, la file de destinations, le contrôleur
ni les drapeaux de transition. Le pipeline privé `NavigatorQueryPipeline`
compose les filtres, capture les générations et soumet les requêtes ; la machine
d'état privée `NavigatorStateMachine` gère le cycle de vie sans dispatch
dynamique par frame. Un test dédié couvre validation, événements, waypoints,
look target, annulation idempotente, reset, tracking/replan, stop et move. Les
27 tests full-stack, les 25 tests minimaux et un consumer du package installé
passent ; aucun header `runtime/navigator` privé n'est installé.

Clôture de l'étape : le contrat de requête est découpé en valeurs de politique
nommées et validées indépendamment. `<beyond_the_stars/beyond_the_stars.h>` ne
réexporte plus le runtime complet ni l'ABI C : il contient uniquement le noyau
de construction et de recherche directe. L'agrégateur complet et
`native_api.h` sont des choix explicites. L'ABI C 1.1 expose sa version et ses
capacités ; ses nouvelles requêtes utilisent des structures initialisées avec
`struct_size`/`struct_version`, acceptent une extension en fin de structure et
conservent les anciens points d'entrée comme adaptateurs de compatibilité. Les
tests C couvrent les deux générations du contrat, les structures étendues et
le rejet des tailles invalides.

## 9. Critères de réussite

La refonte est terminée lorsque :

- aucun cycle de dépendance n'existe entre les modules ;
- aucun backend upstream ne fuit dans les headers publics ;
- les snapshots sont immuables par type et partagent les données non modifiées ;
- une mutation publie atomiquement une génération cohérente ;
- les coûts multi-volume conservent tous leurs composants ;
- les codecs primitifs n'ont qu'une implémentation ;
- les variantes de recherche utilisent un moteur commun ;
- `QueryOptions` n'est plus un objet fourre-tout ;
- l'API C++ principale tient dans une façade réduite ;
- l'ABI C peut évoluer sans casser un ancien binding ;
- le core minimal, le full build et chaque backend optionnel disposent de tests propres ;
- les benchmarks démontrent que la refonte snapshot/mutation n'a pas régressé ;
- toutes les obligations de provenance restent satisfaites.

## 10. Résultat final

La refonte architecturale de BeyondTheStars est **terminée** sans rewrite
aveugle des algorithmes éprouvés ni perte de provenance.

La trajectoire exécutée a été : contrats bas niveau → snapshots immuables/COW →
mutations et codecs → moteur de recherche commun → composition multi-domain
correcte → cibles CMake internes → façade/ABI stable.

La stack est désormais un produit modulaire, vérifié dans ses configurations
full-stack et minimale, installable par CMake, consommable de l'extérieur et
prêt à recevoir une couche de plugins versionnée dans un chantier séparé.

## 11. Extension mouvement et monde dynamique — 29 août 2026

La modularité a été conservée pendant l'ajout des capacités avancées :

- `Foundation` porte uniquement les valeurs géométriques génériques
  `NavigationShape` et `NavigationTransform` ;
- `World` porte la projection, les tests de navigabilité et l'échantillonnage
  spatial déterministe, sans dépendre du pathfinder ;
- `Planning` compose séparément les requêtes atteignables et construit des
  trajectoires continues validées segment par segment contre le volume ;
- `Providers` génère, valide, budgète et déduplique les transitions proches ;
- `Runtime` encapsule les providers locaux dans des repères mobiles versionnés
  et invalide les chemins lorsque leur repère change ;
- l'avoidance accepte des formes directionnelles et distingue les agents
  intégrés des obstacles cinématiques contrôlés par l'application.

La validation CMake a effectivement rejeté une première dépendance `World ->
Pathfinding`. La requête concernée a été divisée en service spatial pur et
service de planification, plutôt que d'élargir les dépendances autorisées. Les
tests `trajectory-shape` et `spatial-runtime` couvrent la collision continue,
le retargeting, les budgets, les formes, les repères, l'invalidation, les
transitions automatiques et leur déduplication. Le benchmark dédié mesure la
construction et l'échantillonnage de trajectoires longues avec un checksum
stable. Après intégration, les 30 tests full-stack et les 28 tests du package
minimal sans ground ni avoidance passent sous WSL.

## 12. Fermeture des écarts fonctionnels avancés — 29 août 2026

Le mouvement physique est un point d'extension typé avec deux références
déterministes (véhicule et 6-DoF), et non une branche conditionnelle dans le
contrôleur. Les trajectoires se maintiennent face aux cibles mobiles ; les
chemins de plateformes se rebasent depuis leur transform de capture. Les liens
balistiques conservent leur solution physique et les liens guidés leurs points.

La résolution régionale compose des volumes non chevauchants à tailles de voxel
différentes. Le runtime surface charge et décharge des tuiles par invokers,
reconstruit une tuile par publication atomique et régénère ses transitions.
L'occlusion dynamique rasterise les formes génériques. Le backend ORCA emploie
désormais les supports directionnels des capsules et boîtes plutôt que leur
seule sphère englobante. La matrice de couverture active est maintenant maintenue dans
[`strat.md`](../../strat.md).
