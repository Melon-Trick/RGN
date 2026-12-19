# Sources du cahier des charges

Consultations des 3 et 4 novembre 2026. Les groupes P01–P06 du
[ancien cahier des charges](https://github.com/Melon-Trick/RGN/blob/add744c82935bff27a5f5852b4f323439969cd96/cahier_des_charges.md) sont des propositions de synthèse ;
le périmètre retenu est dans [les contrats approuvés](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md).
Une source prouve seulement les faits indiqués.
Les références ne constituent pas une décision d’intégration de bibliothèque.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S01 | Reynolds, [Steering Behaviors for Autonomous Characters, 1999](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) | Séparation sélection/steering/locomotion et composition ; pas une preuve de naturalité pour tous les jeux. |
| S02 | Pivtoraiko, Knepper, Kelly, [State Lattices, 2009](https://publications.ri.cmu.edu/differentially-constrained-mobile-robot-motion-planning-in-state-lattices) | Enchaînement de mouvements selon état et dynamique ; la discrétisation et le modèle conditionnent les garanties. |
| S03 | OMPL, [State Validity Checking](https://ompl.kavrakilab.org/stateValidation.html) | Validation d’état et de mouvement fournie par l’intégration ; l’échantillonnage peut manquer une collision. |
| S04 | OMPL, [Optimization Objectives](https://ompl.kavrakilab.org/core/optimizationObjectivesTutorial.html) | Objectifs de coût séparés du planificateur ; ne définit pas notre héritage de configuration. |
| S05 | van den Berg, Guy, Lin, Manocha, [Reciprocal n-body Collision Avoidance](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf), §§4–5 | Obstacle de vitesse tronqué, responsabilité partagée et projection de la préférence. Sphères et vitesses linéaires compatibles pendant l'horizon. |
| S06 | RVO2, [Parameter Overview](https://gamma-web.iacs.umd.edu/RVO2/documentation/2.0/params.html) | Voisinage, horizons et paramètres par agent ; tronquer trop le voisinage compromet la sécurité. |
| S07 | Detour, [dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) | Capacité explicite de nœuds et requêtes fractionnées ; pas une preuve de mémoire constante ni un algorithme incrémental équivalent à D* Lite. |
| S08 | Koenig, Likhachev, [D* Lite, 2002](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) | Réutilisation d’informations entre recherches ; état conservé à mesurer et hypothèses de graphe à respecter. |
| S09 | Botea, Müller, Schaeffer, [Near Optimal Hierarchical Path-Finding, 2004 — copie auteur indexée](https://webdocs.cs.ualberta.ca/~mmueller/ps/hpastar.pdf) | Abstraction de régions et réduction de recherche sur grilles ; compromis de qualité et de prétraitement, pas de garantie directement transposable aux mouvements hôtes. **Accès direct non revalidé : 404 après redirection**, comme l'ancien lien CiteSeerX et les copies auteur essayées. Notice/résumé identifiés dans l'index de recherche, pas de relecture intégrale ; obtenir une copie primaire lisible avant de fonder une nouvelle décision longue distance sur ce papier. |
| S10 | Dergachev, Yakovlev, [Reciprocal Collision Avoidance and Locally Confined MAPF, 2021](https://arxiv.org/abs/2107.00246) | Met en évidence des blocages locaux et étudie une résolution supplémentaire ; n’impose pas MAPF/CBS à RGN. |
| S11 | Detour, [dtQueryFilter](https://recastnav.com/classdtQueryFilter.html) | Sépare exclusion et coût ; les conditions du planificateur restent à respecter. |
| S12 | Detour, [dtNavMesh](https://recastnav.com/classdtNavMesh.html) | Géométrie tuilée avec ajout/retrait ; ne fournit pas à lui seul la recherche hiérarchique globale proposée. |
| S13 | Nav3D, [dépôt officiel](https://github.com/darbycostello/Nav3D) | Référence d’organisation volumique sparse et de navigation ; les performances annoncées ne sont pas une comparaison à RGN. |
| S14 | Gregg, [FlameGraph](https://github.com/brendangregg/FlameGraph) | Visualisation de piles échantillonnées ; à distinguer du temps de bout en bout et des mesures mémoire. |
| S15 | Gradle, [Multi-Project Builds](https://docs.gradle.org/current/userguide/multi_project_builds.html) | Racine et sous-projets déclarés ensemble ; ne définit pas les frontières métier de RGN. |
| S16 | CMake, [Buildsystem](https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html) et [string(JSON)](https://cmake.org/cmake/help/latest/command/string.html#json) | Cibles natives et dépendances/usage requirements ; lecture de formats de développement au configure. GET convertit les booléens en ON/OFF ; les noms générés restent contrôlés. Un seul projet/source indépendante, pas deux ; ne prouve pas que Gradle doit le piloter ni un format runtime. |
| S17 | Ninja, [manuel officiel](https://ninja-build.org/manual.html) | Séparation entre générateur et exécution incrémentale ; candidat de backend, pas dépendance retenue à ce stade. |
| S18 | Stroustrup/Sutter et contributeurs, [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) | Interfaces explicites, ressources, headers et dépendances sans cycles ; pas une architecture clé en main ni une garantie du compilateur équivalente à Rust. |
| S19 | Rust, [Ownership](https://doc.rust-lang.org/book/ch04-01-what-is-ownership.html) | Vérifications d’ownership par le compilateur sans ramasse-miettes ; ne fixe pas le pic mémoire des données d’un solveur. |
| S20 | Rustonomicon, [FFI](https://doc.rust-lang.org/nomicon/ffi.html) | Frontière native et obligations de sûreté du wrapper ; un pont externe n’est pas automatiquement sûr. |
| S21 | Recast/Detour, [dépôt officiel](https://github.com/recastnavigation/recastnavigation) | Sources C++ et séparation génération/requête/streaming ; référence de conception, aucune dépendance ajoutée. |
| S22 | RVO2, [dépôt officiel](https://github.com/snape/RVO2) | Implémentation C++ d’ORCA ; référence possible pour revue/intégration, pas une promesse de sûreté pour nos futurs mouvements. |
| S23 | CXX, [documentation officielle](https://cxx.rs/) | Possibilité d’un pont Rust/C++ généré dans un périmètre typé ; outil non retenu, une telle frontière resterait à maintenir. |
| S24 | Oracle, [JNI Design Overview](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) | Références, threads, chargement et exceptions du transport Java/natif ; contrat distinct des algorithmes de navigation. |
| S25 | Oracle, [Foreign Function and Memory API](https://docs.oracle.com/en/java/javase/25/core/foreign-function-and-memory-api.html) | Autre frontière Java/native et jextract ; version minimale, callbacks et durées de vie à qualifier avant choix. |
| S26 | Recast, [licence source](https://raw.githubusercontent.com/recastnavigation/recastnavigation/main/License.txt) | Réutilisation possible sous conditions d’origine, de modifications et de conservation de la notice ; pas d’effacement de licence en closed source. |
| S27 | Apache Software Foundation, [Apache-2.0](https://www.apache.org/licenses/LICENSE-2.0) | Conditions de licence, redistribution, modifications et NOTICE ; vérifier les obligations du code réellement repris. |
| S28 | Open Source Initiative, [MIT](https://opensource.org/license/mit) | Conservation du copyright et du texte de permission ; la visibilité privée d’un dépôt ne modifie pas ces conditions. |
| S29 | Gradle, [C++ Library Plugin](https://docs.gradle.org/current/userguide/cpp_library_plugin.html) | Alternative de build C++ direct et de variantes natives ; ne pas compter ce chapitre comme un troisième projet indépendant avec deux autres pages Gradle. |
| S30 | Gradle, [Compatibility Matrix](https://docs.gradle.org/current/userguide/compatibility.html) | Compatibilité des outils à distinguer du JDK minimal des futurs bindings ; la distribution locale 9.7.1 est vérifiée par son exécutable, sans revendiquer le contenu d’une page versionnée inaccessible. |
| S31 | GCC, [C++ Standards Support](https://gcc.gnu.org/projects/cxx-status.html) | État du support des standards ; les compilateurs réellement utilisés restent à tester sur nos consommateurs. |
| S32 | Projet de norme C++, [span.overview](https://eel.is/c++draft/span.overview) | Vue contiguë non propriétaire ; ne remplace pas un contrat de durée de vie ni une limite de mémoire globale. |
| S33 | Sokol, [sources et documentation](https://github.com/floooh/sokol) | Cycle de fenêtre/graphics ; le contrat exact est relu dans les headers du snapshot local épinglé, sans suivre automatiquement la branche amont. |
| S34 | Dear ImGui, [sources et documentation](https://github.com/ocornut/imgui) | Interface immédiate et backend distinct ; aucun calcul de navigation. Le port utilise le snapshot déjà conservé. |
| S35 | Gradle, [How to Share Outputs Between Projects](https://docs.gradle.org/current/userguide/how_to_share_outputs_between_projects.html) | Artifacts de projet avec producteur explicite, pour partager un package natif sans copie ni chemin deviné. L'ancien chemin cross_project_publications répond encore HTTP 200 mais n'affiche plus le chapitre ; documentation courante à confronter à la distribution locale avant d'utiliser une nouvelle API. Même projet que S15/S29/S30. |
| S36 | Brewer, [3D Flight Navigation Using Sparse Voxel Octrees, Game AI Pro 3, chap. 21](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter21_3D_Flight_Navigation_Using_Sparse_Voxel_Octrees.pdf) | Structure adaptative pour le vol et alternatives ; les heuristiques pondérées décrites peuvent sacrifier l'optimalité. L'article et son application Nav3D ne sont pas deux preuves indépendantes du même résultat. |
| S37 | OMPL, [StatePropagator](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html) | Prédire l'effet d'un contrôle et d'une durée ; l'intégration des équations appartient à l'implémentation, pas à un simulateur universel implicite. Même projet que S03, pas un fondement indépendant supplémentaire. |
| S38 | Detour, [dtOffMeshConnection](https://recastnav.com/structdtOffMeshConnection.html) | Endpoints et identité d'un lien ; cette description n'établit pas la validité physique de la trajectoire. Même projet que S07/S12/S21. |
| S39 | OMPL, [StateSpace](https://ompl.kavrakilab.org/classompl_1_1base_1_1StateSpace.html) | L'espace définit représentation, interpolation, distance et opérations d'état ; ne pas identifier tous les états à une position. Même projet que S03/S37. |
| S40 | CMU, [Search and Games — cours 15-281](https://www.cs.cmu.edu/~15281/coursenotes/search/) | Définition état/actions/transitions/coûts/but et conditions des heuristiques A*. Cours institutionnel, pas le papier original ; ne prouve pas l'optimalité d'une implémentation RGN. |
| S41 | Godot, [Large world coordinates](https://docs.godotengine.org/en/stable/tutorials/physics/large_world_coordinates.html) | Perte de précision avec l'éloignement et compromis des coordonnées doubles ; les coûts annoncés dans Godot ne sont pas des mesures RGN. |
| S42 | Epic, [Large World Coordinates](https://dev.epicgames.com/documentation/en-us/unreal-engine/large-world-coordinates-in-unreal-engine-5) | Frontières de précision double/float dans un moteur ; aucune dépendance Unreal ni garantie de précision illimitée pour RGN. |
| S43 | Projet de norme C++, [numeric_limits members](https://eel.is/c++draft/numeric.limits.members) | Capacités numériques et epsilon à distinguer des tolérances physiques configurées ; le type double ne suffit pas à qualifier une distance universelle. |
| S44 | Projet de norme C++, [midpoint](https://eel.is/c++draft/numeric.ops.midpoint) | Milieu arithmétique sans débordement de la somme intermédiaire ; même travail que S43, pas un troisième fondement indépendant. |
| S45 | Projet de norme C++, [memory resources](https://eel.is/c++draft/mem.res) | Contrat standard d'allocation/libération et d'égalité de ressource ; l'adaptateur de quota mesure les octets demandés, pas les métadonnées du système. Même travail que S43/S44. |
| S46 | Projet de norme C++, [thread storage duration](https://eel.is/c++draft/basic.stc.thread) | Un objet distinct par thread ; ne prouve pas à lui seul la réentrance ni la sûreté des données d'un backend. Même travail que S43–S45. |
| S47 | Recast 1.6.0, [allocations à la révision retenue](https://github.com/recastnavigation/recastnavigation/blob/6dc1667f580357e8a2154c28b7867bea7e8ad3a7/Recast/Source/RecastAlloc.cpp) | Callbacks globaux sans userdata dans l'amont ; le kernel emploie son pont privé borné et n'intègre pas ces setters. Même projet que S21, pas une source indépendante supplémentaire. |

Les trois sources de chaque proposition désignent des travaux/projets distincts.
Les deux références suivantes complètent la comparaison des contrôles de parcours :

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S48 | Boost.Graph, [Depth-first search](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/traversal/depth_first_search.html) | Marquage des états parcourus et coût O(V+E) : alternative explicite avec stockage par sommet ; RGN n'intègre pas Boost et n'implémente pas un DFS pour tracer ses contours. |
| S49 | MIT OCW, [6.006 — DFS et détection de cycles](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-fall-2011/resources/lecture-14-depth-first-search-dfs-topological-sort/) | Contrôle des parcours/cycles ; la borne locale de quatre états orientés par span est démontrée sur le modèle Recast, pas fournie directement par ce cours. |

Pour les primitives et leur couverture continue (aucune de ces bibliothèques
n'est ajoutée au build) :

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S50 | Pharr, Jakob, Humphreys, [PBRT 4 — Curves](https://pbr-book.org/4ed/Shapes/Curves) | Représentation cubique Bézier, enveloppe et subdivision ; des bornes de rendu ne certifient pas la physique d'un hôte. |
| S51 | Patrikalakis, Maekawa, Cho, [MIT — Definition of Bézier curve and its properties](https://web.mit.edu/hyperbook/Patrikalakis-Maekawa-Cho/node12.html) | Endpoints/tangentes, dérivées Bézier, convexité et invariance géométrique. Les propriétés réelles demandent un traitement des arrondis dans l'implémentation double. |
| S52 | Boost.Numeric.Interval, [Rounding policies](https://www.boost.org/doc/libs/latest/libs/numeric/interval/doc/rounding.htm) et [guide/bissection](https://www.boost.org/doc/libs/latest/libs/numeric/interval/doc/guide.htm) | Arrondis dirigés, inclusion et raffinement par bissection. RGN utilise un petit calcul local par nextafter pour ses opérations élémentaires, sans intégrer Boost ni transposer sa garantie à une physique complète. Même projet général que S48, mais travail distinct ; ne pas les compter deux fois dans une décision. |
| S53 | Epic, [Automatic Navigation Link Generation](https://dev.epicgames.com/documentation/en-us/unreal-engine/automatic-navigation-link-generation) | Exploration des bords du navmesh et réglages de saut/hauteur/distances ; méthode spécifique de génération de liens, pas preuve des modèles RGN ni code intégré. |
| S54 | Mercuna, [Ground Navigation User Guide](https://mercuna.com/documentation/ground-nav-ue4-user-guide/) | Liens automatiques entre bords/surfaces et choix de paramètres ; référence produit distincte, aucune dépendance ni réutilisation de sources propriétaires. |
| S55 | ROS 2, [Actions](https://design.ros2.org/articles/actions.html) | Requête, retours de progression, résultat et annulation explicites ; ne rend pas les effets physiques transactionnels et ne fournit pas un transport RGN. |
| S56 | ros2_control, [Controller Manager](https://control.ros.org/rolling/doc/ros2_control/controller_manager/doc/userdoc.html) | Lecture d'état, mise à jour des contrôleurs et écriture de commandes, gestion de l'accès aux interfaces matérielles. Même écosystème que S55 : ne pas les compter comme deux fondements indépendants. Aucun framework ROS intégré. |
| S57 | Box2D, [Simulation](https://box2d.org/documentation/md_simulation.html) | Corps, forces/impulsions, pas et contacts ; déplacer un transform n'est pas appliquer une dynamique. Référence 2D, pas un moteur repris ni une preuve du banc 3D RGN. |
| S58 | MuJoCo, [Computation](https://mujoco.readthedocs.io/en/stable/computation/index.html) | Dynamique, actionnement, intégration et résolution des contacts ; le banc RGN est un cas analytique beaucoup plus restreint, sans dépendance MuJoCo. |
| S59 | X.Org, [gluPerspective reference](https://xorg.freedesktop.org/archive/X11R6.9.0/doc/html/gluPerspective.3.html) | Matrice perspective OpenGL, aspect, plans et précision de profondeur ; mathématiques de référence, pas une dépendance GLU ni un appel à cette API ancienne. |
| S60 | Microsoft, [Projection Transform](https://learn.microsoft.com/en-us/windows/win32/direct3d9/projection-transform) | Frustum, FOV, convention de profondeur et limites du near/far ; D3D9 de référence, pas le backend D3D11 retenu. Le contrat exact du helper Sokol est lu localement (S33). |
| S61 | Laine/Karras, [Efficient Sparse Voxel Octrees, I3D 2010](https://research.nvidia.com/sites/default/files/pubs/2010-02_Efficient-Sparse-Voxel/laine2010i3d_paper.pdf) | Descripteurs compacts, enfants contigus et références par indices ; travail de rendu GPU, pas une preuve de navigation ou de physique. Aucune source de cette implémentation n'est intégrée. |
| S62 | Hornung et al., [OctoMap, Autonomous Robots 2013](https://www.arminhornung.de/Research/pub/hornung13auro.pdf) | Occupation multi-résolution, distinction libre/occupé/inconnu et mémoire des octrees. RGN ne reprend ni bibliothèque, ni estimation probabiliste ou capteur. La version Wurm 2010 est le même travail, pas une source indépendante supplémentaire. |
| S63 | Samet, [Neighbor Finding in Images Represented by Octrees, 1989](https://www.cs.umd.edu/~hjs/pubs/SameCVGIP89.pdf) | Voisinage par faces/arêtes/sommets entre tailles différentes, parcours d'arbres et limites des relations spatiales. Ni pointeurs ni algorithme du papier ne sont repris automatiquement ; choix d'adjacence à qualifier pour RGN. |
| S64 | GCC, [Optimize Options — rounding math](https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html#index-frounding-math) | Les optimisations ordinaires supposent round-to-nearest ; le changement dynamique n'est pas complètement garanti par le drapeau expérimental. Volume exige le mode numérique documenté, sans modifier l'environnement hôte. |
| S65 | Dijkstra, [A Note on Two Problems in Connexion with Graphs, 1959](https://ir.cwi.nl/pub/9256/9256D.pdf) | Recherche de plus court chemin par distances croissantes ; hypothèses de graphe/coûts à respecter. Une borne A* nulle peut partager son mécanisme, mais ne prouve pas un service Dijkstra public déjà qualifié. |
| S66 | Koenig, Likhachev, Furcy, [Lifelong Planning A*](https://idm-lab.org/bib/abstracts/papers/aij04.pdf) | Réparation après changements de coûts/sommets, réutilisation d'état et limites selon les modifications. Sections 4 et 9.2 : cohérence de l'heuristique, accès aux prédécesseurs/successeurs, coûts de leur indexation. La preuve utilise la croissance stricte des distances ; ne pas transposer silencieusement aux cycles de coût nul. Travail lié à S08, pas une expérience indépendante supplémentaire pour garantir les performances de RGN. |
| S67 | Stentz, [Optimal and Efficient Path Planning for Partially-Known Environments, 1994](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/stentz_anthony__tony__1994_1/stentz_anthony__tony__1994_1.pdf) | Algorithme D*, mises à jour lors de découverte de terrain ; distinct de D* Lite. Ni implémentation intégrée ni preuve qu'il convient sans adaptation à tous les modèles de mouvement. |
| S68 | MuJoCo, [XML Reference — actuation](https://mujoco.readthedocs.io/en/stable/XMLreference.html#actuator) | Paramètres déclaratifs d'actionnement interprétés par un moteur avec sémantique physique définie ; ne déduit pas un mouvement arbitraire depuis son nom. Même projet que S58, aucune dépendance MuJoCo/XML imposée à RGN. |
| S69 | Spring Boot, [Externalized Configuration](https://docs.spring.io/spring-boot/reference/features/external-config.html) | Ordre explicite des sources et configuration structurée ; référence de composition, sans dépendance Spring ni import de ses règles de fusion ou formats dans le kernel. |
| S70 | ROS 2, [Parameter API design](https://design.ros2.org/articles/ros_parameters.html) | Propriété, validation et groupes de paramètres mis à jour atomiquement ; proposition de conception, pas un contrat RGN ou un runtime repris. Même écosystème que S55/S56, à compter une seule fois dans une décision. |
| S71 | MIT OCW, [8.01SC — Newton's Laws](https://ocw.mit.edu/courses/8-01sc-classical-mechanics-fall-2016/pages/week-2-newtons-laws/) | Somme des forces et accélération, sous hypothèses de mécanique classique ; ne définit pas le contrôleur, le solveur de contact ou la stabilité numérique de RGN. |
| S72 | ROS 2, [Introduction to Real-time Systems](https://design.ros2.org/articles/realtime_background.html) | Séparation préparation/boucle/libération, risques des allocations et intérêt de bornes connues. Synthèse historique ; aucune garantie temps réel dur ni choix d'allocateur pour RGN. Même écosystème que S55/S70, à compter une seule fois par recommandation. |
| S73 | Protocol Buffers, [C++ Arena Allocation Guide](https://protobuf.dev/reference/cpp/arenas/) | Granularité des allocations et durée de vie de l'arène ; reset à synchroniser avec tous les utilisateurs. Référence d'ownership, pas un quota, une dépendance Protobuf ou une preuve de gain pour RGN. |
| S74 | WG21, [constructeurs shared_ptr](https://eel.is/c++draft/util.smartptr.shared.const), [allocate_shared](https://eel.is/c++draft/util.smartptr.shared.create) et [constructeurs dans le brouillon C++20 N4861](https://timsong-cpp.github.io/cppwp/n4861/util.smartptr.shared.const) | Allocateur copié/rebindé et nettoyage lors d'un échec de construction. L'alias conserve le groupe propriétaire, pas automatiquement le pointeur stocké ni ses dépendances. Ces sections d'un même travail normatif comptent une seule fois ; le brouillon courant peut décrire des ajouts postérieurs au C++20 ciblé. Ne fournit pas le quota ni la synchronisation RGN. |
| S75 | Boost.Graph, [Dijkstra's Shortest Paths et contrat compare/combine/zero](https://www.boost.org/doc/libs/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/dijkstra_shortest_paths.html) | Poids non négatifs, relaxation et extraction par distance cumulée ; ordre et addition explicités dans le contrat générique courant, sans ancien miroir redondant. Pas une preuve de l'adaptation LPA* à une distance composée, dépendance ou implémentation copiée. Sa complexité publiée ne qualifie pas le tas à entrées périmées et la table de hachage de RGN. Même projet que S48/S52, à compter une seule fois par choix. |
| S76 | Boost.Heap, [Concepts and Interface — Mutability](https://www.boost.org/doc/libs/latest/doc/html/heap/concepts.html#heap.concepts.mutability) | Une clé modifiée exige un rétablissement immédiat de l'ordre ; handles/itérateurs ont des invalidations propres à chaque conteneur. Référence pour les futurs tests du tas indexé, sans importer Boost. Même projet que S75, jamais une preuve indépendante supplémentaire dans un même groupe. |
| S77 | David Goldberg, [What Every Computer Scientist Should Know About Floating-Point Arithmetic](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html), réimpression autorisée du travail ACM de 1991 | Représentation, arrondis, non-associativité et overflow. Justifie de distinguer opérations double et addition exacte ; aucune preuve de LPA* ou garantie que comparer des clés flottantes conserve un ordre algébrique exact. |
| S78 | Boost.Graph, [BidirectionalGraph (1.85)](https://www.boost.org/doc/libs/1_85_0/libs/graph/doc/BidirectionalGraph.html) | Capacité entrante distincte de l'incidence sortante et coût de stockage à considérer. Son accès O(1) n'est pas promis par nos énumérateurs implicites ; cette documentation ne prouve pas leurs complexités. Même projet que S75/S76, compté une seule fois par décision. La page latest essayée renvoyait 404 ; version primaire historique relue, pas une dépendance intégrée. |
| S79 | Protocol Buffers, [Application Note: Field Presence](https://protobuf.dev/programming-guides/field_presence/) | Présence explicite distincte d'une valeur scalaire égale au défaut ; comparaison des conséquences sur merge et mise à jour. RGN conserve son remplacement typé et son nullopt = héritage, sans importer le format Protobuf ni son algorithme de merge. Même projet que S73, à compter une seule fois par choix. Relu le 5 novembre pour P12 avec S18 I.4/I.5 et S70. |
| S80 | Radford M. Neal, [Fast Exact Summation Using Small and Large Superaccumulators (2015)](https://www.cs.toronto.edu/~radford/ftp/xsum.pdf) | Somme exacte de binary64 et arrondi final, indépendance de l'ordre ; plage d'exposants finie. RGN n'intègre ni son code ni ses accumulateurs 67/4096 chunks, et ne transpose pas ses mesures à un label de graphe. |
| S81 | Jonathan R. Shewchuk, [Adaptive Precision Floating-Point Arithmetic and Fast Robust Geometric Predicates (1997)](https://www.cs.cmu.edu/~quake/robust.html) | Exactitude adaptative : payer la précision nécessaire plutôt qu'un stockage maximal permanent. Les prédicats géométriques ne sont pas un solveur de chemin ou une preuve de notre représentation entière. Notice auteur lue ; lien PostScript direct non exploitable par l'outil web. Aucun code intégré. |
| S82 | Nav2, [Velocity Smoother](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/configuring_velocity_smoother/) | Consignes, feedback observé et bornes publiques de vitesse/accélération ; composant distinct du planner. RGN ne reprend ni boucle ROS, valeurs par défaut, hypothèse open-loop ni code. Même écosystème que S55/S72 ; compter une fois. |
| S83 | Berscheid/Kröger, [Jerk-limited Real-time Trajectory Generation with Arbitrary Target States, RSS 2021](https://arxiv.org/abs/2105.04830), [texte v2](https://arxiv.org/html/2105.04830v2) | État cinématique complet et génération sous bornes de vitesse/accélération/jerk. Relecture du texte v2, introduction, sections III et IV : état complet, bornes et durées pas toutes réalisables. RGN n'intègre ni Ruckig ni ses garanties d'optimalité/jerk. Une vitesse préférée ne remplace pas un générateur ni une validation du corps. |
| S84 | Recast/Detour, [dtPathCorridor](https://recastnav.com/classdtPathCorridor.html) | Sépare corners, visibilité locale et transitions off-mesh ; limites des corrections locales et besoin possible de replanning. Même travail que les sources Recast déjà cataloguées ; aucun code Detour intégré pour ce lot. Ne prouve pas un shortcut physique Ground/Volume RGN. |
| S85 | Kunz/Stilman, [Time-Optimal Trajectory Generation for Path Following with Bounded Acceleration and Velocity, RSS 2012](https://www.roboticsproceedings.org/rss08/p27.pdf) | Chemin géométrique versus trajectoire temporelle ; blends et contraintes de dynamique. Hypothèses de coordonnées et de chemin différentiable précisées ; ni leur retiming, ni optimalité, ni preuve robotique ne sont importés dans RGN. Papier et introduction/limites relus. |
| S86 | Yuksel/Schaefer/Keyser, [Parameterization of Catmull–Rom Curves](https://www.cemyuksel.com/research/catmullrom_param/) | Effet du paramétrage et garantie locale de l'option centripète dans cette famille. La notice auteur ne prouve ni collisions/corps, ni trajectoire chronométrée ou limites dynamiques ; alternative étudiée, non implémentée/importée. |
| S87 | David Abrahams, [Exception-Safety in Generic Components (copie primaire Boost 1.31)](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) | Garanties basic/strong/no-throw conditionnées aux contrats des types clients ; injection de chaque erreur utile. La strong guarantee sur des objets ne rollback ni crédits ni effets physiques. Aucun code repris. L'URL communautaire moderne redirigeait vers une page dont le corps était absent pour le lecteur ; version primaire historique consultée. Même projet Boost que S52, une seule fois par décision. |
| S88 | R. Craig Coulter, [Implementation of the Pure Pursuit Path Tracking Algorithm, CMU-RI-TR-92-01, 1992](https://publications.ri.cmu.edu/storage/publications/pub_files/pub3/coulter_r_craig_1992_1/coulter_r_craig_1992_1.pdf) | Dérivation géométrique et look-ahead d'un véhicule terrestre ; séparation choix de cible/commande de courbure. Pages de description/dérivation et propriétés consultées. Comparaison pour T16d, aucune courbure automobile transposée à une translation 3D générique, aucun code importé. S40 est aussi CMU : ne pas en faire une troisième source indépendante du présent groupe. |
| S89 | Macenski/Singh/Martin/Gines, [Regulated Pure Pursuit for Robot Path Tracking, 2023](https://arxiv.org/abs/2305.20026) et [documentation officielle Nav2](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/controller_plugins/configuring_regulated_pp/) | Abstract et paramètres/horizons de contrôle/validation consultés : régulation de vitesse, look-ahead et empreinte testée sous hypothèses robot/costmap. L'URL historique de configuration renvoie 404 ; nouvelle page primaire consultée. Le rolling ajoute d'autres variantes, non reprises ici. Même famille Nav2/ROS que S55/S72/S82 ; pas une source indépendante supplémentaire par page ou variante. Aucun plugin ni garantie de collision/temps réel importé. |

S05 et S06 ne comptent donc jamais ensemble comme deux fondements indépendants
d’une même proposition. Un même résultat mathématique doit être relu au niveau
du papier avant de revendiquer sa garantie dans un futur contrat RGN.

**Confrontation du suivi après T16d.1.** La [démonstration auteur de Reynolds](https://www.red3d.com/cwr/steer/PathFollow.html)
complète S01 : direction du parcours, cible en avant et limites aux changements
de direction trop brusques. Ce n'est pas une seconde source indépendante.
S03 distingue à nouveau validité d'un endpoint et du mouvement entier ; S83
III–IV montre pourquoi une durée et un état terminal arbitraires peuvent être
incompatibles. Ces trois groupes motivent une sélection de préférence séparée
de sa réalisation, pas une garantie de suivi générique issue des citations.
La [notice CMU de Dynamic Window, Fox/Burgard/Thrun 1997](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance)
est consultée comme alternative : robot synchro-drive, espace des vitesses et
dynamique spécifique. Le téléchargement de son PDF primaire a échoué ; aucune
garantie détaillée de ce papier n'est adoptée ni comptée comme relecture complète.
La sélection bornée de candidats RGN reste à confronter à nos modèles avant code,
sans nommer DWA une simple interpolation de vitesses terminales.

**Mémoire du suivi natif.** Après la première mesure, S45 est complétée par
[WG21 N4861, mem.res.pool](https://timsong-cpp.github.io/cppwp/n4861/mem.res.pool)
(overview/options/constructeurs). Les pools servent des classes de tailles,
renouvellent des chunks et libèrent leurs allocations à destruction ; les
options n'imposent pas un nombre exact d'octets à toute STL. S18/Per.6 et
S73/granularité des arènes complètent le mécanisme normatif par méthode de
mesure et vies. Ce sont trois travaux, pas trois pages du standard. Aucun code
importé ni gain de Protobuf transposé ; la réduction RGN exige ses mesures
comparables et ses contrôles de ressources/arrivées propres.

Les choix du support, du transport et du générateur de bindings restent **ouverts** :
ces arbitrages sont dans le cahier des charges, à revoir avant réalisation.
Aucun outil n’est sélectionné sans comparaison dédiée et trois sources pertinentes.
La [proposition de steering archivée](https://github.com/Melon-Trick/RGN/blob/6a492ecfc347a1b9636f717c672a273e97aa8b5d/docs/edgn/steering.txt)
définit les intentions de l'utilisateur. Leur qualification figure dans le
[catalogue de couverture](steering_coverage.csv).

Relecture du 4 novembre pour l'autorité composée : S02 (continuité d'état),
S03 (revalidation d'un mouvement), S18 (ownership/contrats) et S55 (progression,
annulation et résultat) restent quatre travaux distincts. La transition sous
un même propriétaire et les reçus bornés sont une synthèse RGN, qualifiée par ses
tests ; ces références ne rendent pas une exécution physique transactionnelle.

Relecture T13 du 4 novembre : S69 distingue remplacement des listes et fusion des
maps ; ce n'est pas une obligation de fusion pour RGN. S70 propose des groupes de
paramètres validés atomiquement et une durée de vie possédée ; sa description
d'implémentation est historique. S18 motive immutabilité et ownership, pas un
quota mémoire automatique. S03 et S68 rappellent respectivement validité hôte et
sémantique déclarative connue. Ces cinq travaux appartiennent à des projets
distincts ; S55 et S70 restent un seul écosystème pour compter les fondements.
Le contrat T13 et ses alternatives sont dans objectif.md tant que la tâche est
active ; son état d'implémentation/qualification est dans docs/kernel.md. Les
sources seules ne prouvent aucune capacité disponible.

Recommandations T13 après accord de principe utilisateur : R1 s'appuie sur
S69/S70/S18 (collections, validation atomique et interfaces typées) ; R2 sur
S03/S11/S68 (validité hôte, exclusion/coût et limites d'actionnement) ; R3 sur
S18/S55/S03 (immutabilité, annulation explicite et validité du monde) ; R4 sur
S18/S72/S73 (ownership, bornes/préparation et vies des allocations). Chaque groupe
réunit trois travaux de projets distincts. Les quatre recommandations sont une
synthèse RGN : aucune source ne prescrit leur combinaison ou ne prouve ses quotas.
Relecture de S69 : les listes sont remplacées, les maps peuvent fusionner ; ne pas
attribuer à Spring une règle universelle de remplacement par blocs. S03 souligne
que des états intermédiaires peuvent échapper à une validation discrète grossière.
S55 distingue annulation acceptée et terminée, sans garantir un arrêt physique.
S73 ne rend pas un objet hôte concurrent par le seul partage d'une arène.

### Relecture T15 demandée par l'utilisateur

Relecture primaire des fondements P01–P08 avant leur réalisation. Les sources
suivantes ont été rouvertes et leurs passages pertinents confrontés au contrat :
S01/S03/S05, S08/S18, S66/S67, S70/S72/S73/S74/S75 et S76. Ce n'est pas une
revue exhaustive des 76 références du projet ni une certification du futur code.

| Sujet | Vérification et conséquence pour RGN |
| --- | --- |
| Hypothèses algorithmiques | S66 section 2 : coûts strictement positifs ; section 4 : borne cohérente. S67 suppose aussi des coûts positifs. S08 est différent de D* et lié à LPA*, compté avec S66. A* supportant une borne admissible incohérente ne permet pas de promettre la même chose pour LPA*. Le couple coût/transitions reste une adaptation RGN à prouver et qualifier, pas une garantie citée du papier. |
| Propriété et erreurs | S18 R.20/R.21/R.30 : propriétaire explicite, partage seulement quand il est utile. S74 : allocateur copié/rebindé, nettoyage en cas d'échec ; ne pas supposer une allocation unique comme garantie normative. S73 : libération d'arène à synchroniser avec tous ses utilisateurs. Le lot immuable partage ses données ; aucune PMR locale au builder ne peut lui survivre par pointeur nu. |
| File mutable | S66 demande mise à jour/retrait de file ; S76 avertit qu'une clé modifiée sans rétablir l'ordre corrompt le tas. Les futures positions/index, augmentations et diminutions seront testés ; la complexité d'une autre bibliothèque n'est pas une preuve pour RGN. S75/S76 restent un seul projet pour compter les sources. |
| Validité et concurrence | S03 distingue état et mouvement, dépendants de l'intégration. OMPL exige ses validateurs thread-safe et possède un défaut AllValid : aucun de ces deux choix n'est importé silencieusement dans RGN. Les callbacks RGN restent sur leur thread propriétaire ; une validation absente ne devient pas un succès physique. |
| Publication et temps réel | S70 décrit validation atomique de paramètres, sans promettre rollback de l'exécution physique. S72 est une synthèse historique, sans garantir notre temps réel dur. Les quotas restent coopératifs ; un appel hôte bloqué n'est pas préempté. Avant/après acceptation d'un update sont des phases aux garanties différentes. |
| Composition multi-agent | S01 sépare choix/steering/locomotion ; S05 repose sur la réciprocité des acteurs et ses contraintes de mouvement. Un agent inconnu ou non coopératif ne justifie pas d'appliquer aveuglément une demi-responsabilité ORCA, ni de déformer un saut/dash engagé. Aucun évitement ou multi-agent qualifié n'est déduit du partage d'un lot de données. |

Les décisions de propriété du premier lot natif s'appuient sur S18/S73/S74 ;
les données de changement sur S66/S67/S75. Pas de Protobuf, Boost ou nouvelle
dépendance de production ; code RGN original et mécanismes standard conservés.

**Relecture pendant la réalisation de la session.** S66 sections 2/4 et
S75/S76 ont été reconfrontés aux clés/relaxations et au tas indexé, S18/S74
aux propriétaires et aux refus ; S77 complète l'analyse numérique. La
propriété exacte requise n'est pas obtenue en citant simplement un contrat
générique : l'addition flottante peut fusionner deux coûts de préfixe distincts
après un grand suffixe. Le couple double/transitions n'est donc pas un monoïde
ordonné isotone général. Il ne garantit pas le minimum global de transitions
parmi tous les chemins dont le total arrondi final coïncide. Un test natif
expose cette différence ; l'oracle entier et ce cas numérique ont des objectifs
distincts. S77 ne transforme pas ce constat en preuve générale de l'adaptation.
Les sections de docs/kernel.md distinguent qualification sur graphes,
contrats hôtes et raccords physiques dans leur périmètre qualifié. Aucun résultat de bibliothèque
citée n'est présenté comme mesure de notre implémentation.

Relecture pour l'optimisation des variantes entrantes : S18 Per.6 demande des
mesures pour les affirmations de performance ; S78 motive la capacité entrante
distincte et le compromis de stockage, S03 maintient la validation physique.
La réutilisation du slot entre variantes de même position est un invariant
analysé/testé dans RGN, pas un théorème emprunté à ces références. Les captures
Debug comparables ne qualifient ni une Release ni l'ensemble du produit.

### Audit transversal des références avant composition haut niveau — 4 novembre

**Portée vérifiée.** Les 78 entrées S01–S78 et leurs 80 liens ont été inventoriés :
accessibilité HTTP, destination et titre HTML lorsque disponible. S09 signale
l'indisponibilité du papier : CiteSeerX et copies auteur essayées sont en erreur.
S35 remplace un chapitre retiré dont l'URL répondait encore 200 avec la seule
navigation du site. Au contrôle final, 79 liens répondent 200 et S09 reste en 404 ;
ce bilan HTTP seul ne démontre pas le contenu ou la qualité de chaque référence.
Le titre Mercuna a évolué, mais le guide Ground et ses réglages sont toujours là.
S75 expose désormais aussi compare/combine/zero dans sa page courante : retrait
du miroir ancien redondant. S74 ajoute N4861 pour distinguer le C++20 ciblé du
brouillon vivant. Aucun outil ou code tiers n'est mis à jour par cet audit.

Le contrôle des liens n'est pas une relecture intégrale de 78 publications.
Relecture des passages utiles au lot courant : S01/S03/S05/S08/S18,
S55/S66/S67/S70/S72/S73/S74/S75/S76/S77/S78 ; contrôle de la page de remplacement
S35 et de la notice/résumé auteur S09. La preuve bornée conserve méthode,
constats HTTP et périmètre dans [source-review.zip](../../docs/evidence/source-review.zip).
Les pages courantes décrivent leur version propre, pas nécessairement les outils
locaux ou les snapshots de sources intégrés. Le PDF HPA* et sa notice auteur
restent identifiés dans l'index web ; leurs accès directs ont échoué. Aucune
preuve détaillée n'en est déduite. P06 du cahier des charges reste une proposition
longue distance : relire ce papier ou substituer un travail primaire pertinent
avant d'adopter un algorithme hiérarchique, sans compter une référence inaccessible
comme une nouvelle vérification positive.

| Bonne pratique confrontée aux sources | Conséquence et limite pour la suite RGN |
| --- | --- |
| Interfaces et ownership, S18 R.20/R.21/R.30/R.37, S74, S73 | Emprunt pour l'usage local ; propriétaire explicite pour les objets retenus. Le partage du contrôle ne rend ni le pointeur aliasé ni les callbacks sûrs. Le mesh/Volume, sampler, programme hôte et PMR doivent survivre aux vues et résultats qui les empruntent. Un shared_ptr non nul peut même avoir un groupe propriétaire vide ; le type seul n'atteste pas une propriété transitive. |
| Planning et validité physique, S01/S03/S55 | Un chemin réparable reste une proposition. Une vue immuable de planning ne devient pas le monde observé d'exécution. Ni constructeur de snapshot polymorphe générique ni revalidation du monde réel par sa seule révision. Les propriétaires actuels doivent rendre ces dépendances explicites avant le raccord haut niveau. |
| Annulation et publication, S55/S03/S18 ; S70 en complément ROS | L'état CANCELING de ROS distingue demande acceptée et terminaison ; ce n'est pas une preuve d'arrêt du corps. Conserver l'autorité existante, ses reçus et l'interruption observée ; une mise à jour du planning ne remplace pas une commande engagée. S70 ne justifie aucun rollback physique. |
| Hypothèses du solveur, S66/S67/S75, arrondis S77 | Coûts positifs dans les deux papiers incrémentaux ; poids non négatifs dans Dijkstra. Le traitement RGN des cycles nuls et des doubles reste une adaptation avec limites et oracles propres. Ne pas convertir trois citations en preuve de validité générale ou en minimum global de transitions sous arrondis. |
| Prédécesseurs et file, S66/S67/S75 ; S76/S78 complémentaires Boost | Incidences dirigées originales, sans inverser la physique ; restaurer immédiatement le tas après une modification de clé. L'accès O(1) du concept Boost ne vaut pas pour l'énumération implicite RGN. Un cache inverse augmente la résidence ; sa nécessité se mesure. |
| Quotas et concurrence, S18/S72/S73 | Scratch/résidence et durée de vie des ressources sont distincts. Les allocations thread-safe d'une arène n'autorisent pas son reset pendant l'usage. Les appels RGN restent sur leur thread propriétaire ; un quota coopératif ne préempte pas un callback bloquant et ne promet pas du temps réel dur. |
| Multi-agent, S01/S03/S05 | ORCA suppose une réaction réciproque compatible avec son modèle. Il ne certifie ni un acteur inconnu, ni un mouvement hôte arbitraire, ni l'arrivée globale. Aucune coordination n'est déduite d'un catalogue ou d'un graphe partagé. |

**Indépendance.** Compter une seule fois par choix OMPL, Recast/Detour,
ORCA/RVO2, Gradle, Boost, ROS, MuJoCo et les sections du même travail WG21.
S08/S66 appartiennent à la même famille de travaux ; S13/S36 ne constituent
pas deux validations indépendantes du même résultat Nav3D/SVO. Le regroupement
est conservateur : trois fondements pertinents étayent une synthèse, sans
remplacer la démonstration de son adaptation, les tests ou les mesures RGN.

**Validation de cette unité documentaire.** Scope foundation uniquement pour
liens locaux, entrées et préservation ; aucune modification du runtime, campagne
native, nouveau score de navigation ou case restante cochée. T15 reste ouverte
sur la composition haut niveau et ses limites déjà déclarées.

Relecture pour la terminaison LPA* informée : S66 ne remplace pas une addition
réelle par une succession d'arrondis sans réexamen de sa borne ; S75 explicite
un contrat algébrique dont les doubles ne possèdent pas toutes les propriétés,
S77 explique la perte d'associativité. Le témoin natif à cinq états utilise une
borne réellement cohérente, mais g+h ne borne pas son total scalaire calculé
par additions en avant. La garde de frontière, ses alternatives mémoire et ses
limites sont documentées dans [le kernel](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#informed-rounding).
Ces trois travaux motivent l'analyse RGN, sans prouver cette réalisation ou
transformer le corpus d'oracle en démonstration numérique générale.

La relecture statique confronte également S40 (critère du but, A* et
réouverture), S75 (distances/relaxation) et S77 (arrondis) au noyau partagé
A*/Dijkstra. Le témoin réel cohérent réussit avec Dijkstra mais expose l'arrêt
prématuré A* pour le coût double publié. La phase candidate et la garde de
préfixes sont une adaptation RGN documentée dans [le kernel](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#static-rounding),
sans second solveur ou revendication sur les sommes réelles exactes. Les
références ne garantissent ni les quotas, ni la qualité ou le coût CPU de cette
adaptation ; leurs hypothèses ne sont pas remplacées par un simple compte de citations.

Pour D* Lite T15, S08 figure 3 et section D* Lite, S67 sections 2–3 et S75
compare/combine/zero sont relus avant codage ; S77 complète le domaine numérique.
S08/S66 restent une famille, distincte de S67 et du groupe Boost. D* Lite RGN
réalise une recherche vers le but et km/clés différées ; le partage de workspace
avec LPA* ne transforme pas D* original en un alias. Les coûts nuls, quotas et
commits sont des adaptations RGN qualifiées par leurs oracles/refus propres.
Sources et décisions n'attestent ni les triples de borne hôte non visités ni
le raccord physique d'un départ déplacé : [périmètre livré](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#dstar-lite).

Raccord du départ physique T15 : S08 direction/départ relu, S03 State Validity
Checking, S18 R.1/R.34 et I.23, S55 actions/CANCELING/CANCELED reconfrontés à la
composition. Trois groupes indépendants par frontière : recherche/validité/
propriété pour l'état canonique ; propriété/validité/autorité pour adoption et
exécution. L'intention d'annulation ne prouve pas l'arrêt réel ; un shared_ptr
ne reconstitue pas un snapshot déjà muté. Aucun import d'OMPL/ROS ou transposition
de leur thread safety. Contrats, alternatives et preuves propres à RGN :
[NavigationSession mobile](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#mobile-navigation).

D* original T15 : S67 section 2.2 (PROCESS-STATE/INSERT/MODIFY-COST) et
section 3 relues. Sa notation c(X,Y) est le coût de Y→X, à traduire vers nos arcs
from→target ; la propagation conserve les actions physiques originales.
S08/S66 distinguent l'alternative D* Lite ; S75 donne l'algèbre d'ordre/addition
et la comparaison statique ; S77 motive D08. S67, S08/S66 et Boost sont trois
groupes indépendants, complétés par S18 pour les propriétaires. Ni ces lectures
ni le pilote Fraction ne prouvent le programme C++ ou l'extension aux coûts nuls :
raisonnement/adaptation, corpus indépendants, mesures et limites dans
[le lot original](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#original-dstar) et [l'audit T15](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#incremental-family).

### Formatage natif demandé par l'utilisateur

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S90 | LLVM, [ClangFormat](https://clang.llvm.org/docs/ClangFormat.html) et [options de style](https://clang.llvm.org/docs/ClangFormatStyleOptions.html) | Style de fichier et options du formateur. Deux pages du même outil, une seule source. Le dépôt épingle l'exécutable 22.1.8 réellement vérifié ; la documentation vivante peut évoluer. Le formatage ne prouve pas l'équivalence sémantique. |
| S91 | Google, [C++ Style Guide — Formatting](https://google.github.io/styleguide/cppguide.html#Formatting) | Cohérence de présentation et usage d'outils ; ne pas importer automatiquement leurs choix d'indentation ou de langage. RGN conserve son style LLVM à quatre espaces déjà défini. |

S18/Core Guidelines NL complète S90 et S91 : trois travaux distincts pour une
présentation lisible et cohérente. Aucune dépendance de production nouvelle,
aucun import de code ; clang-format est un outil local de développement.

### Organisation des implémentations de stratégies

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S92 | Boost.Graph, [A* Heuristic Search](https://www.boost.org/doc/libs/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html) | Algorithme identifiable et contrats génériques de graphe, coûts et comparaison ; exemple concret de séparation algorithme/mécanismes. Ne prescrit ni un `.cpp` par stratégie ni l'organisation RGN. Même travail que S75, compté une seule fois. Anciennes URLs astar_search.html essayées renvoyaient 404 ; page courante relue. |

Pour ce rangement, S18/Core Guidelines SF.3/SF.5/I et S91/Google File Names/
Names and Order of Includes complètent S92 : trois travaux indépendants.
Leurs apports motivent la synthèse dans architecture.md, pas une preuve de
performance ou d'équivalence du futur découpage. Aucun code Boost repris.

Relecture pour D34 : S66/LPA* et S08/D* Lite pour leurs équations apparentées
(un groupe), S67/Stentz pour la récurrence D* originale, S18/Core Guidelines T/SF
pour les interfaces et la sélection statique. Trois groupes indépendants, avec
S91/S92 pour la lisibilité. Ni CRTP, ni coût mémoire ou préservation des budgets
ne sont garantis par ces lectures : alternatives, mesures avant/après et limites
du découpage sont dans architecture.md. Aucun code externe nouveau intégré.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S93 | Steven M. LaValle, [Planning Algorithms — chapitre 12, Planning Under Sensing Uncertainty](https://lavalle.pl/planning/ch12.pdf) | État imparfait et modèles d'incertitude bornée explicites. Motive de distinguer génération et capacités physiques ; aucune formule de réserve universelle ou preuve de notre suivi n'est déduite. Ouvrage de 2006, pas du code repris. |
| S94 | WG14, [N1570 §7.12.11.3 nextafter](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf), avec le synopsis C++ cmath | Valeur représentable adjacente dans une direction donnée. Une seule source normative pour ces deux langages, aucune promesse sur l'intégration physique ou l'absence d'arrondis. Relu pour D40 avec S77/Goldberg et S71/MIT Newton. |

Pour D40, [LaValle chapitre 13](https://lavalle.pl/planning/ch13.pdf) complète
S93 sur les modèles différentiels et l'intégration. Même ouvrage, jamais une
source indépendante supplémentaire du chapitre 12. Ni ces sources ni nextafter
ne prouvent notre contrôleur ; les preuves rouges/vertes restent nécessaires.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S95 | W3C WAI, [Labeling Controls](https://www.w3.org/WAI/tutorials/forms/labels/) | But visible et association label/contrôle. Référence web, pas une certification d'accessibilité du canvas natif ImGui. |
| S96 | Microsoft, [Combo box and list box](https://learn.microsoft.com/en-us/windows/apps/develop/ui/controls/combo-box) | Sélection compacte et en-tête lisible ; conseils Windows natifs, sans imposer WinUI ou qualifier notre rendu. |
| S97 | Dear ImGui, [FAQ, ID Stack](https://github.com/ocornut/imgui/blob/master/docs/FAQ.md) | Identités stables avec ##/PushID et labels visibles séparés ; API primaire relue pour D41, sans modification du code tiers. |
| S98 | Linux perf, [perf-record(1)](https://www.man7.org/linux/man-pages/man1/perf-record.1.html), manuel du projet reproduit par man7 | Événement/fréquence, piles DWARF et limite de taille. La version exécutée est identifiée séparément ; le plafond par collecte n'est pas une limite dure à l'octet. Aucune garantie de piles complètes ou d'exactitude de notre mesure. |
| S99 | Google Benchmark, [User Guide](https://google.github.io/benchmark/user_guide.html) | Répétitions, compteurs et distinction temps CPU/écoulé ; référence méthodologique, bibliothèque non importée. Les mesures RGN Debug/WSL ne deviennent pas un benchmark de produit Release. |

Relecture D42 : S01/Reynolds seek/flee, pursuit/evasion et combinaison ;
S05–S06/RVO2 Using (positions/vitesses observées, préférence avant simulation) ;
S82 complété par [l'API primaire Nav2 Controller rolling](https://api.nav2.org/nav2-rolling/html/classnav2__core_1_1Controller.html)
(pose/vitesse courantes séparées du chemin/but). Trois projets indépendants.
L'API rolling actuelle a cinq arguments de calcul : ni dépendance RGN ni contrat
copié de ROS. Prédiction linéaire = hypothèse explicite, pas borne d'incertitude
ou preuve d'évitement d'un acteur inconnu.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S100 | ros2_control, [control_toolbox::Pid](https://control.ros.org/rolling/doc/api/classcontrol__toolbox_1_1Pid.html), complété par [PID Controller](https://control.ros.org/rolling/doc/ros2_controllers/pid_controller/doc/userdoc.html) | Erreur/temps/dérivée explicites, feedforward, saturation et état intégral. Un seul projet pour ces deux pages ; aucun contrôleur ou type ROS importé. Ne prouve ni stabilité ni gains adaptés à nos phases hôtes. |
| S101 | WPILib, [Combining Feedforward and PID Control](https://docs.wpilib.org/en/stable/docs/software/advanced-controls/controllers/combining-feedforward-feedback.html), avec [Common Control Loop Tuning Issues](https://docs.wpilib.org/en/stable/docs/software/advanced-controls/introduction/common-control-issues.html) | Séparer anticipation et correction ; prendre en compte saturation et windup. Deux pages du même projet, une source indépendante de Reynolds et ros2_control. Documentation de mécanismes moteurs, pas preuve de notre régulation relative. |

Relecture T16f/D46 : S01 décrit explicitement les dépassements/retours de seek
et les compositions arrival/leader following. S100 et S101 aident à comparer
une correction relative sans état à PD/PID. Aucune formule RGN n'est qualifiée
par ces lectures. La récurrence échantillonnée D46a est une déduction RGN à
vérifier contre une intégration indépendante, avec hypothèses et exclusions.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S102 | van den Berg, Snape, Guy, Manocha, [Reciprocal Collision Avoidance with Acceleration-Velocity Obstacles, ICRA 2011](https://gamma-web.iacs.umd.edu/AVO/AVO.pdf) | Prend en compte une dynamique d'accélération avec réponse exponentielle de vitesse et hypothèses de réciprocité. Ce modèle n'est pas notre rampe constante par phase ; ne pas recopier ses garanties. Famille liée à ORCA, comptée conservativement comme un groupe avec S05/S06. |
| S103 | Nav2, [Collision Monitor Node](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/collision_monitor/configuring_collision_monitor_node/) | Source timeout, repères et corrections temporelles explicites. La documentation a changé de chemin ; lien rolling vérifié. Pas une garantie sur nos observations ni un algorithme ORCA ; aucun code ROS importé. |

Relecture T17a/D48 : trois groupes S01/Reynolds, S05–S06–S102/ORCA–RVO–AVO,
S103/Nav2. La présence de voisins est une entrée de perception, pas une preuve
de séparation future. Le paramètre de voisinage tronqué peut invalider les
hypothèses de sécurité ; une autorité d'exécution observée ne prouve pas qu'un
autre acteur respecte une responsabilité réciproque.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S104 | Pharr, Jakob, Humphreys, [PBRT 4 — Bounding Volume Hierarchies](https://pbr-book.org/4ed/Primitives_and_Intersection_Acceleration/Bounding_Volume_Hierarchies) | Partitions de primitives sans duplication, aplatissement et compromis de construction. Les partitions égales peuvent être de qualité moindre que SAH ; référence de rendu, pas preuve de notre voisinage ou de sa latence. Aucun code repris. |
| S105 | CGAL, [AABB Tree User Manual](https://doc.cgal.org/latest/AABB_tree/index.html) | Requêtes d'intersection d'objets 2D/3D et IDs distincts de la géométrie. Distingue ces requêtes de la recherche de tous les couples ; aucune bibliothèque CGAL importée. |
| S106 | Boost.Geometry, [Spatial Indexes Introduction](https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/spatial_indexes/introduction.html) | Alternatives R-tree, recouvrement et compromis construction/requêtes/données. Les chiffres publiés ne sont pas des mesures RGN ; pas de dépendance Boost introduite. |

T17a/D49 compare d'abord les ensembles/structures sur un prototype borné,
puis les deux configurations du même noyau natif. Ces trois projets sont
indépendants ; aucun ne désigne les médianes comme meilleur index universel.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S107 | GCC, [Inline](https://gcc.gnu.org/onlinedocs/gcc/Inline.html) et [Optimize Options](https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html) | Visibilité d'une petite fonction, élimination possible des appels et propagation de constantes ; coût de taille et décision finale du compilateur. Un seul projet, pas deux sources indépendantes. Ni inline forcé ni preuve de gain RGN. |
| S108 | Kennelly, Abseil, [Fast 75 — How to microbenchmark](https://abseil.io/fast/75) | Micro-mesures comme outil de décision, avec corpus et limites de représentativité. Ne remplace pas un profil applicatif ni une mesure sur tous les hôtes. |

T17a/D53 : S18/Core Guidelines F.5, S107/GCC et S108/Abseil motivent l'essai
de visibilité des six comparaisons AABB inchangées, après mesure optimisée.
Trois groupes indépendants ; aucune réorganisation du BVH ou nouvelle garantie
de performance déduite de ces textes. Les résultats natifs tranchent l'essai.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S109 | Seidel, [Small-Dimensional Linear Programming and Convex Hulls Made Easy](https://people.eecs.berkeley.edu/~jrs/meshpapers/SeidelLP.pdf) | Réduction de dimension après ajout d'une contrainte. La borne espérée dépend de l'ordre aléatoire et de la dimension fixe ; elle ne justifie pas une borne linéaire pour notre ordre déterministe. Pas de code repris. |
| S110 | Boyd/Vandenberghe, [Convex Optimization](https://web.stanford.edu/~boyd/cvxbook/bv_cvxbook.pdf), chapitres 2, 4 et 5 | Séparation objectif/ensemble convexe, projection et conditions de validité. La boule de vitesse est une contrainte convexe ; un candidat numérique n'est pas un certificat de déplacement physique ou d'optimalité exacte. |
| S111 | Shewchuk, [Adaptive Precision Floating-Point Arithmetic and Fast Robust Geometric Predicates](https://www.cs.cmu.edu/~quake/robust.html) | Erreurs de signe près des dégénérescences et nécessité de vérifier les bornes. Long double et epsilon caché ne prouvent pas la robustesse. Aucun code/arithmétique arbitraire importé ; les intervalles communs RGN vérifient seulement les résidus déclarés. |
| S112 | CGAL, [Linear and Quadratic Programming Solver](https://doc.cgal.org/latest/QP_solver/index.html) | Statuts, exactitude et certificats distincts. Alternative documentaire pour objectif quadratique avec contraintes linéaires ; la boule n'est pas directement une contrainte linéaire de cette API. Pas de bibliothèque CGAL intégrée. |

T17b/D55 : S109, S110 et S111 sont trois travaux indépendants. Ils motivent le
backend de projection fixe, sa complexité pessimiste et le contrôle numérique,
pas la certification d'ORCA ou d'un corps. L'énumération d'ensembles actifs sert
d'oracle indépendant sur corpus finis ; elle n'est pas le calcul natif.

T17b/D56 s'appuie sur trois travaux indépendants. S05 donne le modèle de
l'obstacle de vitesse et la construction réciproque. S110, §3.7 et exercice
2.26, motive la séparation par une borne de support. S111 motive la vérification
du signe près des tangences. RGN combine ces idées dans sa propre construction,
avec une normale rentrée dans le cône polaire et une vérification par intervalles.
Les garanties pour une rampe d'accélération et pour un corps non sphérique
nécessitent leur propre modèle et leur propre validation.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S113 | Althoff et Dolan, [Online Verification of Automated Road Vehicles Using Reachability Analysis](https://publications.ri.cmu.edu/online-verification-of-automated-road-vehicles-using-reachability-analysis) | Les occupations futures sont des ensembles déterminés par les incertitudes du modèle, comparés sur tout l'intervalle. Le modèle routier est distinct du noyau. RGN dérive ici sa propre enveloppe isotrope à partir d'une borne de déplacement. |

T17b/D57 associe S05 pour la composition d'un obstacle de vitesse avec un
ensemble de réponses possibles, S104 pour réutiliser l'index d'enveloppes,
S113 pour la portée d'une prédiction ensembliste et S111 pour les bornes
numériques. Les quatre travaux sont indépendants. La portée locale et le
support de la boule grandissante sont dérivés dans le noyau et vérifiés par
des oracles sur le modèle déclaré.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S114 | Redon, Kim, Lin, Manocha, [Fast Continuous Collision Detection for Articulated Models](https://gamma-web.iacs.umd.edu/ARTICULATE/) | Leur pipeline utilise des bornes par intervalles avant les tests fins. RGN reprend le principe de séparation par enveloppes, avec des sphères et des trajectoires de référence fournies par le modèle. Aucun calcul de premier contact ni code importé. |

T17b/D58 relie trois travaux indépendants, S03 sur la validation continue,
S113 sur les occupations bornées et S114 sur l'élimination par enveloppes.
S102 compare l'alternative à accélération proportionnelle et ne certifie pas
les programmes physiques des hôtes RGN.

T17b/D59 s'appuie sur S01 pour séparer préférence et locomotion, S05 pour la
projection d'une préférence sous contraintes de voisinage, S113 pour la
validation continue sous occupations bornées et S103 pour les données
temporelles et repères nécessaires à un filtre de mouvement. Le passage
explicite d'un snapshot emprunté par tentative est une décision d'ownership
RGN. L'adoption simultanée du modèle S05 reste une condition distincte.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S115 | Čáp, Novák, Kleiner, Selecký, [Prioritized Planning Algorithms for Trajectory Coordination of Multiple Mobile Robots](https://arxiv.org/abs/1409.2399) | Des trajectoires horodatées de priorité supérieure guident les admissions suivantes. La planification par priorité est généralement incomplète. RGN vérifie une phase déjà engagée et ne reprend pas les planificateurs de l'article. |
| S116 | Gray et Lamport, [Consensus on Transaction Commit](https://arxiv.org/abs/cs/0408036) | La préparation locale et l'accord de plusieurs participants sont deux étapes distinctes. Les états inconnus imposent des conditions de progression. Le protocole d'une base distribuée ne fournit pas une capacité d'arrêt ou d'atomicité physique à RGN. |

T17c/D60 combine S115 pour l'ordre d'admission, S113 pour l'inclusion des
occupations futures et S114 pour la séparation par intervalles. S116 éclaire
l'alternative d'une décision de groupe. La preuve RGN dépend aussi du reçu,
de l'horloge et de l'engagement physique que l'hôte maintient.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S117 | Gray et Cheriton, [Leases](https://web.stanford.edu/class/archive/cs/cs240/cs240.1106/readings/89-leases.pdf) | L'émetteur protège un engagement pendant son usage. Un lease de cache peut expirer à l'horloge. En simulation RGN, le franchissement de la borne exige aussi la fin observée de la phase dépendante. |
| S118 | Slagel et al., [A Formal Verification Framework for Runtime Assurance](https://ntrs.nasa.gov/citations/20230017350) | La transition vers le contrôleur de sécurité doit conserver ses préconditions. Un freinage physique demande sa propre preuve si son occupation diffère de celle déjà vérifiée. |

T17c/D61 utilise S117 pour les obligations de l'hôte, S116 pour distinguer
permis, application et reçu inconnu, S113 pour l'occupation continue et S118
pour la limite d'une interruption physique. La simulation synchronisée
conserve le programme tant qu'il sert de preuve. L'alternative d'une
occupation de contingence pourrait autoriser une divergence plus tôt, sous
réserve de pouvoir borner et vérifier ce mouvement supplémentaire.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S119 | Kousik et al., [Bridging the gap between safety and real-time performance in receding-horizon trajectory design](https://doi.org/10.1177/0278364920943266), §5.3.1 | Une exécution de repli doit rester dans un ensemble dont la sûreté est déjà établie. Leurs hypothèses portent sur une famille paramétrée, un horizon et une dynamique déclarés. |
| S120 | Herbert et al., [FaSTrack](https://arxiv.org/abs/2102.07039) | La borne de suivi dépend du modèle et du contrôleur qui la maintient. Une marge fournie à RGN reste une obligation de l'hôte et ne résulte pas d'un calcul de type Hamilton–Jacobi dans le noyau. |

T17c/D62 applique S119 à une branche de freinage et de maintien au repos
pendant la phase dépendante. S120 et S118 motivent la liaison de cette branche
au même état physique et à un instant admissible. Le contrôle des deux
occupations est distinct, en suivant la logique d'inclusion de S113. La
bascule à instant fixe réduit le nombre de cas à couvrir. Une fenêtre de
bascule étendrait le contrat aux états intermédiaires possibles.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S121 | Andreychuk et al., [Multi-Agent Pathfinding with Continuous Time](https://arxiv.org/abs/1901.05506) | Les créneaux peuvent tenir compte de conflits en temps continu et de durées différentes. Les garanties du solveur de l'article dépendent de son modèle d'actions et d'occupation. |
| S122 | Okumura et al., [Priority Inheritance with Backtracking](https://arxiv.org/abs/1901.11282) | La priorité locale règle des conflits adjacents sous hypothèses de graphe. La garantie de progression s'appuie sur des cycles et ne s'étend pas à un couloir sans dégagement. |
| S123 | Preiss et al., [Downwash-Aware Trajectory Planning for Large Quadrotor Teams](https://arxiv.org/abs/1704.04852) | Le plan discret et la réalisation continue ont des responsabilités séparées. Le corps, le suivi et le domaine physique conditionnent la validation de la trajectoire. |

D63 isole le choix des créneaux dans le pilote et les vérifie avec les
contrats physiques existants. S121 et S122 motivent les comparaisons
temporelles et topologiques. S123 motive la validation du corps et de la
trajectoire à partir des créneaux. Le maintien observé et les reçus viennent
des contrats D60–D62.

D64 utilise S116 pour séparer préparation, publication et observation
des reçus. S121 motive la vérification continue des paires. S122
explique pourquoi un ordre fixe ne résout pas toutes les dépendances
entre destinations. S123 distingue un horaire choisi des trajectoires
réalisées. Le protocole D64 est une transaction locale de simulateur
sérialisé, avec un même hôte et une horloge commune.

D65 sépare le refus de préparation et son règlement par des reçus
individuels selon S116. S118 et S119 motivent l'arrêt à un état admissible
et la nécessité de borner tout freinage alternatif. La poursuite jusqu'à
la frontière au repos conserve les occupations déjà vérifiées selon S113.

| ID | Source primaire | Apport et limite |
| --- | --- | --- |
| S124 | Shoemake, [Animating Rotation with Quaternion Curves](https://www.cs.cmu.edu/~kiranb/animation/p245-shoemake.pdf) | Les quaternions unitaires représentent et interpolent une rotation complète. Un cap seul exprime une direction de visée et laisse le roulis indéterminé. |
| S125 | Baraff, [Physically Based Modeling, Rigid Body Simulation](https://www.cs.cmu.edu/~baraff/sigcourse/notesd1.pdf) | La vitesse angulaire et la vitesse linéaire décrivent des effets distincts. Une rotation transforme les points du corps même si son centre reste fixe. |
| S126 | LaValle, [Planning Algorithms, §5.3.4](https://lavalle.pl/planning/ch5.pdf) | La validation d'un segment entier peut s'appuyer sur une borne de déplacement des points du corps qui inclut la rotation. Des poses isolées, même sans collision, laissent des intervalles non vérifiés. |
| S127 | Catto, [Box2D Collision, Time of Impact](https://box2d.org/documentation/md_collision.html) | Le temps d'impact approximatif de Box2D peut manquer certaines collisions en rotation. Le contrat hôte de RGN doit donc demander la couverture conservatrice du mouvement qu'il exécute. |
| S128 | Kapitanyuk, Proskurnikov et Cao, [Guiding Vector Field for Path Following](https://arxiv.org/abs/1610.04391) | La correction vers la courbe et la tangente peuvent être calculées séparément. Leurs garanties supposent un modèle cinématique et une loi précis. |
| S129 | Coulter, [Implementation of the Pure Pursuit Path Tracking Algorithm](https://www.ri.cmu.edu/publication_view.html?pub_id=278) | Un point d'anticipation du trajet définit la courbure d'un véhicule. Ce repère de suivi n'est pas une consigne de rayon autour d'une cible. |
| S130 | Nešić et Laila, [Input-to-state stabilization for nonlinear sampled-data systems](https://eprints.soton.ac.uk/203207/) | Le transfert de garanties entre un modèle discret approximatif et le système observé exige des conditions explicites. La validation de D69 mesure son cas fini. |
| S131 | Yao, García de Marina, Lin et Cao, [Singularity-free Guiding Vector Field](https://arxiv.org/abs/2012.01826) | Les champs conventionnels ont des obstructions de convergence globale sur des courbes fermées. Cette analyse, d'un groupe en partie commun à S128, borne les revendications de la recette circulaire. |

D66 applique S01 à la composition de préférences. S124 motive la
distinction entre visée et orientation complète. S125 motive un résultat
angulaire distinct et la vérification physique du corps orienté à la
réalisation. La régulation actuelle prolonge T16f sur un axe fixe, avec
des limites de vitesse et d'accélération propres à chaque espace.
