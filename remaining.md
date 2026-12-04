# Travail restant — refonte depuis zéro

État du 20 novembre 2026. Les **27 points** du périmètre précédent
sont qualifiés. Les cinq lots du streaming régional sont validés. U30 reste
ouvert. Theta* et Lazy Theta* sont qualifiés en Volume. Le suivi
adaptatif optionnel est qualifié en C++ et en Java.
Le [cahier des charges](cahier_des_charges.md) définit les exigences.
L'[objectif](objectif.md) expose le lot d'implémentation courant.
Les liens vers le snapshot de Git conservent les preuves et décisions des lots
qualifiés. L'usage courant du framework est dans les guides [C++](docs/cpp/README.md)
et [Java](docs/java/README.md).

## Streaming régional sous quotas

- [x] Référence synchrone et demande de détail observable.
  [Contrat et mesures de référence](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#regional-detail-observation).
- [x] Résidence partagée, révisions, emprunts et éviction sous plafond.
  [Contrats et comparaison froid/chaud](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#regional-geometry-residence).
- [x] Streaming automatique, regroupement des demandes et budget partagé par frame.
  [Contrats natifs et comparaison par frame](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#regional-frame-streaming).
- [x] Mises à jour regroupées, annulation, admission et reprise au changement de région.
  [Barrière, arrêt observé et comparaison des edits](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#regional-streaming-revisions).
- [x] Qualification Ground/Volume/mixte, intégration DSL et projection JNI ciblée.
  [Composition mixte](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#regional-streaming-mixed),
  [JNI et JAR local](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-regional-streaming) et
  [parcours Studio comparés](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-streaming).

Le [plan d'implémentation](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#regional-streaming-plan)
définit les critères de sortie et les extensions à évaluer sur preuves
après ces lots. Le résumé topologique, les foules à destination partagée,
les coûts et requêtes tactiques 3D, l'auto-tuner et la voxelisation accélérée
restent des candidats à évaluer. Theta* et Lazy Theta* sont requis à la suite
du socle de streaming.

## Recherche any-angle en Volume

- [x] Theta* dans le registre et le DSL, avec raccords physiques validés.
  [Noyau et comparaison A/B](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#theta-star-volume) ·
  [DSL Java et JAR local](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#theta-star-java).
- [x] Lazy Theta* dans le même registre, avec validation différée et correction.
  [Contrat et mesures](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#lazy-theta-star-volume-plan) ·
  [DSL Java et JAR local](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#lazy-theta-star-java).

Le [plan any-angle](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#any-angle-search-plan) fixe
les préconditions de source et la comparaison avec A* suivi du lissage.

## Steering automatique sur trajet

- [x] Activer le suivi adaptatif optionnel depuis le profil C++ et Java.
  [Comparaison au suivi fixe](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#adaptive-steering-plan) ·
  [Paquets JNI et JAR local](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#adaptive-following-java).

## Machine d'états générique et missions Robot

- [x] Conditions natives à trois valeurs, XOR, branchements
  `ifThen`, `elseIf`, `otherwise` et traitement de l'indéterminé.
  [Contrat et régressions du steering](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#mission-conditions).
- [x] Graphe générique C++, états et transitions, ordre déterministe,
  événements et faits typés, choix par valeur, mémoire et limites par
  instance. [Contrat et résultats Windows/Linux](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#mission-state-machine).
- [x] États hiérarchiques, historique de reprise, minuteries et
  sous-machines avec entrées et sorties explicites.
  [Contrats et résultats Windows/Linux](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#mission-hierarchy).
- [x] Actions typées, résultats corrélés, annulation confirmée,
  compositions séquentielles et parallèles, reprise et arbitrage des
  ressources sous quotas.
  [Contrats et résultats Windows/Linux](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#mission-actions).
- [x] Builder `Robot` composant le profil, les observations de l'hôte
  et les actions RGN via la session et l'autorité de mouvement existantes.
  [Contrats et résultats Windows/Linux](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#mission-robot).
- [x] Projection Java du contrat C++, inspection et rejeu bornés.
  [Conditions et décisions JNI](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#mission-decisions-java) ·
  [Graphe typé, historique et minuteries JNI](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#mission-machine-java) ·
  [Actions et sous-machines JNI](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#mission-actions-java) ·
  [Parité C++/Java et rejeu Java](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#mission-robot-java) ·
  [JAR local qualifié sur Windows et Linux x64](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#mission-robot-maven-local).

## Nouvelles capacités

- [x] U26 — Découvrir et inspecter les franchissements physiques proposés.
  [Inspection native et Studio](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#departure-link-inspection).
- [x] U27 — Filtrer et classer les destinations candidates sous quotas.
  [Classement C++ des états canoniques](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#canonical-destination-ranking).
  [Positions Ground, Volume et mixtes dans le DSL](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#ranked-navigation-destinations).
  [Classement et sélection Java](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#ranked-destinations-java).
  [Classement et sélection dans Studio](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-ranked-destinations).
  [Qualification et montée en charge Volume](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#volume-destination-ranking-scale).
- [x] U28 — Préparer, exposer et reprendre un trajet partiel autorisé.
  [Reprise observée en C++](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#partial-navigation-resume),
  [Java](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#partial-navigation-java) et
  [Studio](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-partial-navigation).
  [Mesures natives, traversées JNI et frames](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#partial-navigation-scale).
- [x] U29 — Choisir la préférence de corridor et préserver la marge après lissage.
  [Objectifs natifs et extension C++](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#corridor-route-objectives).
  Les modes intégrés sont exposés par Java et
  [Studio](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-corridor-preferences). L’hôte de planning
  Java peut fournir le dégagement et sélectionner un score personnalisé.
  Le [banc natif croissant](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#corridor-scale-benchmark)
  couvre jusqu'à 512 sections. Le [banc JNI à trajet identique](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#corridor-jni-callback-cost)
  et le [chronométrage du modèle Studio](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-corridor-preferences)
  isolent le coût du scorer Java et le traitement des frames.

## Qualification transversale

- [ ] U30 — Qualifier les produits installés C++, C et JNI sur Windows,
  Linux et macOS, en x64 et ARM64. La [matrice native](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#native-platform-matrix)
  décrit les preuves et les cibles en attente d'exécution.

- [x] U07 — Mesurer les parcours représentatifs du produit selon le
  [protocole de ressources et de performance](cahier_des_charges.md#5-ressources-mesures-et-critères-dacceptation).
  La [qualification T180](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#u07-performance-qualification)
  couvre le sol et le volume, les modifications du monde, la longue
  distance, la coordination multi-agent, les traversées Java/JNI et le
  temps de frame Studio. Elle relie les optimisations aux profils et
  documente les limites des mesures.

## Qualification de la refonte

- [x] Retirer l’ancien moteur, les bindings et les automatismes obsolètes ;
  vérifier la préservation du steering utilisateur, des fixtures et du profilage.
  [Preuve ciblée](test/benchmarks/reports/refoundation-20261103/README.md) :
  cinq contrôles Windows/Linux, six tests bootstrap Linux et rendu SVG FlameGraph.
- [x] Valider l’organisation des produits Gradle et propriétaires C++ :
  [accord utilisateur et alternatives sourcées](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md).
  [Stratégies et backends séparés](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#séparation-des-stratégies-et-de-leur-backend--d54) :
  `.cpp` concrets sous `algorithms/`, mécanismes communs sous `detail/`, registres
  et composition à la racine des familles, avec régressions ciblées qualifiées.
- [x] Qualifier le [socle Gradle/CMake](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md) : consommateur C++20 et
  package autonome sur deux OS, incrémentalité, refus sans perte et clean borné.
- [x] Qualifier les contrats d’exécution, de ressources et d’extensions des
  propriétaires. Le builder compose la configuration, les providers, la
  recherche et la validation physique. La session conserve son autorité
  et les reçus pendant une réparation. Les tests vérifient refus de révision,
  quotas, durées de vie et reprise observée en Ground et Volume.
  [Clôture T173 et preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#navigation-owner-qualification).
- [x] Qualifier la première tranche native Ground marche/saut/dash : génération,
  recherche partagée, corps validé, commandes physiques et arrivée observée,
  perturbations/interruption et ressources. [Fin de T09](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#observed-execution) :
  dix-huit variantes, seize CTests par OS, quinze catégories ASan/UBSan,
  consommateurs installés et profil réel. Physique de test limitée, pas Minecraft/Studio.
- [x] Qualifier le parcours Ground de Studio : scène 3D, corps observé,
  aller/retour/interruption, édition admise après arrêt et nouvelle demande,
  refus/révisions/quotas et profil conservé. [Fin de T10](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#scene-edits),
  dans l'hôte coplanaire ; pas de qualification Volume/vol, Minecraft ou multi-agent.
- [x] Qualifier la première tranche native Volume : détour 3D sous gravité,
  commandes et observations, interruption sans support, maintien après arrivée/
  arrêt, révisions et quotas. [Composition commune](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#navigation-composition)
  et [hôte physique qualifié](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#free-control-native), avec leurs limites
  de force/gravité/corps explicites. La [scène Volume visible](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#volume-studio)
  a sa qualification séparée ; pas de physique Minecraft ou de multi-agent qualifié.
- [x] Qualifier le parcours Volume de Studio : provider substituable, détour 3D,
  aller/retour, interruption/maintien réels, éditions, cadres translatés et ressources.
  [Fin de T12](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#volume-studio), mêmes propriétaires et services que
  Ground. Fenêtre Windows/D3D11 et modèle CPU Windows/Linux, avec limites physiques
  et de repères déclarées ; ni navigation multi-domaine ni naturalité qualifiée.
- [x] Qualifier le DSL C++ et sa façade Java, les durées de vie, les
  callbacks et les garanties de parité du périmètre U25. Les mêmes
  propriétaires servent le chaînage et les entrées avancées. Le
  paquet JNI autonome remplace le chemin Java C/FFM. Le paquet C
  indépendant alimente les consommateurs Rust depuis ses en-têtes
  installés. La matrice précise les capacités réservées au C++ et les
  entrées Java directes. [Clôture T172](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#binding-dsl-milestone),
  [couverture](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#binding-contract-coverage),
  [ajout d’un langage](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md#binding-language-adoption).
- [x] Réaliser et qualifier configuration commune/profils/requêtes et mouvements
  hôtes selon l'ordre approuvé dans [D05](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md) ; préciser les champs
  surchargeables, la fusion et l'application des changements.
  [Résolution des sections de navigation qualifiée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#navigation-composition) :
  remplacement typé, autorisations, provenance et instantanés immuables. Catalogue
  commun des déclarations/capacités : sélection explicite et principes de
  surcharge/version/quotas approuvés dans T13. Le [catalogue immuable](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#movement-catalogue)
  et la [résolution native des profils/requêtes](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#movement-profile-resolution)
  sont qualifiés. [Studio migré et ancien registre retiré](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#movement-profiles) :
  fin de T13, dans les services Ground/Volume existants. Les futures familles
  conservent leurs propres contrats ; ce catalogue n'est pas un property bag.
- [x] Remplacer les factories publiques walk/jump/dash/flight par les builders
  et déclarations hôtes, interprétés/composés par des primitives génériques.
  Corriger les démonstrations pour consommer cette API ; supprimer les alias,
  fichiers et enregistrements remplacés. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#declarative-movement) :
  premier interpréteur à une portion, pas la composition multi-phase complète.
- [x] Composer plusieurs phases de mouvement déclarées, leurs conditions et
  jonctions complètes, sans duplication de physique ni perte des garanties de corps.
  [Préparation](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#movement-phases), [autorité d'exécution, jonctions
  non stationnaires et interruption](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#sequence-authority) qualifiées
  sur l'hôte supporté de test. L'[arrêt aérien](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#free-control-native)
  dispose ensuite de sa qualification native ; les modèles physiques d'autres
  hôtes et Studio multi-phase restent à qualifier.
- [x] Qualifier les builders C++ de composition : corps, géométrie/requêtes hôtes,
  mouvements, configuration et choix des services réels, sans option factice.
  [Première surface native qualifiée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#navigation-composition) pour
  les services Ground/Volume/A* existants et sources avancées. Les futurs services
  de smoothing/steering/évitement et les autres recherches gardent leurs propres
  contrats/qualifications ; ils ne sont pas annoncés disponibles par ce builder.
  Le [consommateur Studio Ground](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#shared-composition) utilise cette
  composition et son autorité de séquence ; son pipeline dupliqué est retiré.
- [x] Livrer et qualifier les stratégies demandées Dijkstra, A*, LPA*, D* Lite,
  D*, avec contrats de mises à jour et mémoire incrémentale explicites.
  [A* et Dijkstra sélectionnables](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#dijkstra) sont qualifiés dans
  le noyau statique partagé. LPA* dispose du raccord natif à sources fixes
  décrit ci-dessous ; [D* original est réalisé](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#original-dstar)
  avec sa récurrence propre. [Audit final T15](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#incremental-family) :
  cinq stratégies réelles, contrats de ressources/versions et raccords natifs
  dans leurs domaines déclarés ; aucun remesh ou multi-agent qualifié par cette ligne.
  Fractionner advance ne qualifie pas une réparation après modification du monde.
  [Contrat T15 approuvé](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#incremental-family) : graphe révisable, sessions isolées et lots
  partagés. [Contrat de graphe et lots natifs qualifiés](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#search-changes) ;
  [session LPA* native](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#lpa-session) testée sur graphes et package,
  avec cycles nuls et limites numériques explicites. Les [vues physiques natives
  Ground/Volume](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#movement-graph) partagent une source canonique fixe :
  blocage/réouverture, réparation et arrivée physiquement observée sont testés.
  [D* Lite enregistré et qualifié](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#dstar-lite) répare depuis un
  départ canonique mobile sur graphes dirigés, avec clés/km exacts. Les quatre
  parcours physiques Ground/Volume passent dans le builder ; le
  [départ physique mobile](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#mobile-navigation) est désormais raccordé :
  ID/état complet, changement seul ou combiné au snapshot, arrêt observé puis
  réparation et arrivée native, autorité existante conservée. Remesh reste ouvert ;
  D* original utilise les mêmes contrats et le même propriétaire de composition.
  Les preuves flottantes générales ne sont
  pas déduites des oracles finis.
  [Assemblage physique commun](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#path-preparation) extrait et testé
  avec chemins statiques/réparés, sans recopier leur préparation ou inventer des
  correspondances d'IDs. La qualification native fixe ne ferme pas toute la famille.
  [Accès entrant Volume optimisé et mesuré](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#volume-incoming-variants) :
  suppression d'une réénumération entre variantes, sans cache retenu, mêmes
  propositions/chemins et physique ; sa preuve de performance est distincte du raccord.
  [Frontières snapshots/autorité caractérisées](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#snapshot-authority) :
  admission périmée, interruption observée, reçus, isolation et vies sur graphe
  physique de test. Le propriétaire public haut niveau P09–P12 est ensuite approuvé
  et réalisé dans T15, dans le périmètre natif décrit ci-dessous.
  Les [ressources incrémentales de configuration](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#incremental-configuration)
  sont résolues dans les couches existantes et qualifiées ; le service haut niveau
  est désormais [raccordé au solveur et à l'autorité existante](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#navigation-session) :
  cinq catégories natives avec snapshots, profils, reçus inconnus et interruptions
  observées sont qualifiées. Le départ mobile a sa qualification ciblée ci-dessus ;
  remesh et autres familles restent ouverts.
  [Domaine additif commun qualifié](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#additive-cost) : coûts d'arcs
  binary64 sommés exactement dans A*/Dijkstra/LPA* et préparation physique,
  résultats publics arrondis une fois. Il remplace la métrique d'accumulation
  arrondie et ses anciennes gardes de terminaison, retirées du code.
  Oracles indépendants, refus numériques/PMR et surcoûts mémoire/CPU mesurés ;
  Les garanties générales hors des contrats/scopes déclarés restent ouvertes.
- [x] Qualifier les mêmes contrats en 2D, 2,5D et 3D, y compris repères, corps,
  relief/niveaux, capacités et transitions de domaine supportées. Les tests Ground
  [sur paliers superposés](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-physical-levels) qualifient
  une descente physique au bord et un repère translaté à verticale −Z.
  Les essais de [rampe et de marche](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-physical-relief)
  isolent les limites de génération et de profil, avec montée observée.
  Le [parcours mixte Ground–Volume](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-volume-transitions)
  qualifie les liens physiques explicites, les vitesses aux jonctions et une
  seule autorité sous translation. Le [parcours 2D](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#planar-physical-navigation)
  qualifie les détours pour deux empreintes fixes et le refus hors plan.
  [T93](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#dimensional-ground-binding) qualifie en C et Java
  les mêmes validations d'ancres et de balayage, les supports superposés,
  la montée sur une rampe et l'arrivée sous une autorité par corps.
  La [matrice T148](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#dimensional-qualification) relie les preuves
  des trois dimensions. Rampe et marche conservent leurs observations
  natives en +Y et −Z translaté. C et Java observent la même durée de
  rampe dans ces repères et refusent un passage physiquement obstrué.
  Le [raccord cardinal](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#mixed-frame-movement) qualifie la
  conversion des poses et vitesses des sources aux axes différents.
  Le [raccord non cardinal T60](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#noncardinal-movement-frames)
  qualifie un trajet Ground–Volume–Ground, une fenêtre régionale et
  les limites d'erreur distinctes pour les positions et les vitesses.
  [T94](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#rotated-mixed-binding) transporte ces repères et
  les vitesses aux deux ports dans les bindings C et Java.
  Le [trajet mixte Studio](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-mixed-journey) relie les deux
  providers, la physique, l'édition et la fenêtre Windows. La
  [reprise aérienne](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-mixed-resume) repart de la pose
  observée, dans le Volume ou via un raccord déclaré. Le
  [parcours coordonné T80](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-mixed-group-transactions) exerce
  le calendrier et les jonctions sol–vol–sol sous une autorité par corps,
  avec un second corps en maintien. Le [lissage T81](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-mixed-smoothing)
  compose deux passes entre les ports d'un guide individuel et qualifie
  la réception sur appui ainsi que la conservation du guide après refus.
  Le [suivi T82](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-mixed-following) adapte la vitesse
  entre les ports du même trajet et vérifie l'arrêt sur refus.
  Le [lissage coordonné T84](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-coordinated-mixed-smoothing)
  compose les passes avant l'admission du calendrier mixte et vérifie
  les refus sur quota, horizon et séparation. Le
  [calendrier T85](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-mixed-itineraries) vérifie deux
  itinéraires mobiles sérialisés, les maintiens et les reçus à leur horloge
  commune. Le [créneau T86](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-joint-mixed-itineraries)
  réunit deux itinéraires aux phases alignées avec ports propres, séparation
  continue et repli séquentiel. La
  [coordination T87](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-staggered-mixed-calendar)
  exerce les jonctions décalées, le maintien d'une arrivée anticipée
  et le repli séquentiel en cas de conflit dans Studio. Le
  [lacet T62](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-yaw-planned-journeys) qualifie
  les empreintes tournantes sur une carte, en Ground ou Volume.
  [T174](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#oblique-movement-ports) qualifie aussi les deux ports
  dans un repère oblique et la [rotation physique sur un axe oblique](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#oblique-body-attitude)
  en Volume avec collision intérieure et arrivée observée. La
  [clôture dimensionnelle](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#physical-dimensions-qualification)
  vérifie la pose hôte aux deux ports, le balayage et la libération de
  l'autorité. Studio refuse le profil mixte et orienté avant effet ;
  la réalisation de cette combinaison dépend d'un actionneur compatible.
- [x] Classer les 126 entrées steering et définir les compositions compatibles.
  Le [catalogue](tools/test/steering_coverage.csv) recense 31 entrées natives,
  67 composées et 28 responsabilités hôtes. La [matrice des rôles](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#steering-role-compatibility)
  précise les combinaisons, les refus et les conditions physiques à l'admission.
  T175 passe 14 contrats C++ ciblés et [trois contrats Java](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-steering-passive-recipe)
  sur Windows et Linux pour la compatibilité de la roue libre. Les
  limitations physiques et les données requises restent décrites par famille.
  [Classement exhaustif](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#steering-composition) disponible ;
  [premier lot natif](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-preferences) `stop/seek/arrive`,
  composition pondérée, quotas et configuration/profils qualifiés. La réalisation
  physique hôte réutilise préparation et autorité existantes sur support/en vol.
  [Cibles cinématiques T16e.1](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-kinematic-targets) qualifiées
  en calcul/configuration/builder : quatre primitives supplémentaires
  flee/match-velocity/pursue/evade, snapshots et paramètres explicites sous quotas.
  Leur [réalisation physique/visuelle T16e.2](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-realization)
  est qualifiée sur l'hôte holonome de forces : huit scènes, cinq catégories par
  OS et sous instrumentation Linux, traces identiques sur ce corpus. La poursuite
  oscille encore ; stabilité/naturalité générales restent ouvertes,
  sans qualification Studio interactive ou Minecraft par ces figures. La
  [régulation relative T16f](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-relative-range) ajoute
  maintain-range/maintain-band et FOLLOW, avec douze parcours physiques à trois
  pas et limites de bande souple explicites. La [garde de distance T175](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-distance-guard)
  relie poursuite et suivi sous la même autorité au sol et en volume, avec
  refus avant acquisition lorsque la référence n'est plus courante.
  La [couverture par intention](tools/test/steering_coverage.csv)
  distingue les préférences natives, les recettes composées, les
  responsabilités hôtes et les capacités différées. [D66](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-multi-axis)
  qualifie le calcul de STRAFE et FACE_TARGET avec la distance et les limites
  résolues par profil. [D67](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-oriented-execution)
  qualifie leur réalisation simultanée sur une phase locale au sol et en
  volume, avec contrôle continu du corps et reçus sous l'autorité existante.
  [D68](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-guide-junctions) vérifie trois phases
  orientées au sol et en volume sous la même autorité, avec pose finale
  fixée et refus avant publication si le corps touche un obstacle.
  [D69](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#oriented-path-following) qualifie le builder C++ de
  suivi orienté et la recette CIRCLE_STRAFE sur un arc au sol et en volume.
  [D70](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#owner-oriented-following) qualifie la sélection
  par profil et l'admission par Plan/Session, avec monde courant distinct,
  révision du guide, repère et refus sans transfert. Les autres recettes
  d'orbite restent à qualifier.
  [D71](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#velocity-facing) ajoute FACE_VELOCITY au registre,
  avec projection, freinage sans direction et arrêt/reprise sous la même
  autorité. [D72](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#predicted-facing) qualifie LOOK_AHEAD
  avec prévision hôte bornée, refus périmé et validation du corps
  entier sur les arcs d'essai via Plan et Session.
  [T24a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#independent-facing-orbit) ajoute la cible de regard
  indépendante au même suivi orienté. ORBIT_WHILE_FACING conserve la
  trajectoire linéaire de l'arc fourni et contrôle le corps tournant.
  [T24b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#adaptive-independent-facing) raccorde le regard
  indépendant au choix de vitesse du suivi adaptatif. Le guide fourni
  est qualifié en Ground et Volume. [T24c](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#oriented-following-avoidance)
  combine l'évitement avec ce suivi sous attestation de couverture du
  corps tournant et contrôle des permis. Le replanning de la cible de
  translation reste ouvert.
  [T24d](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#moving-frame-steering-target) qualifie MOVE_TO_OFFSET
  sur une cible instantanée d'un repère mobile en Ground et Volume.
  [T24e](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#relative-pose-steering) qualifie MAINTAIN_RELATIVE_POSE
  avec lacet au sol, roulis en volume et refus par balayage orienté.
  La prévision de pose et le balayage en rotation 3D arbitraire restent ouverts.
  [T24f](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#direct-steering-avoidance) qualifie SEEK_WHILE_AVOIDING
  sur une phase locale Ground et Volume avec acteur indépendant, refus et
  permis. [T24g](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#planar-avoidance) qualifie la sélection de
  vitesse dans un plan hôte pour l'approche directe et le suivi guidé.
  [T24h](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#reachable-avoidance) qualifie la sélection sous
  une borne de variation de vitesse en plan et en volume, avec contrôle
  de l'extrémité résolue, survitesse et budget.
  [T24i](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#local-steering-continuation) qualifie l'enchaînement
  sous la même autorité dans l'hôte d'essai, avec repli physique et
  règlement par reçus. [T24j](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#local-force-steering)
  raccorde les phases de translation et leur repli au banc de forces
  de Studio. [T24k](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#local-steering-desktop) expose les
  observations et la cible dans la fenêtre, avec freinage et révocation
  distingués. Les rotations et contacts mixtes locaux restent ouverts.
  [T24l](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-plane) ajoute la correction normale
  composable sur un plan hôte, avec consignes signées, profils et
  refus physique hors support.
  [T24m](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#direct-steering-setpoints) ajoute les consignes
  directes de direction et de vitesse au registre. La réalisation et
  le freinage sont observés en Ground et Volume, avec évitement et
  refus hors support.
  [T24n](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-acceleration) compose les consignes
  d'accélération dirigées et vectorielles avec les autres axes, puis
  vérifie leur réalisation, le maintien de vitesse et les refus.
  [T24o](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-brake) ajoute une décélération de
  steering, avec repos observé et refus avant effet en cas de collision
  ou de couverture insuffisante.
  [T24p](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-coast) ajoute une translation passive
  attestée par l'hôte, observée au sol et en volume dans le banc
  analytique, avec refus sur dynamique ou couverture insuffisante.
  [T24q](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-terminal-speed-limit) ajoute un
  plafond terminal par intention, avec contrôle du domaine atteignable,
  de l'évitement et de l'état terminal résolu par l'hôte.
  [T24r](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#vertical-steering) compose montée, descente,
  altitude et profondeur avec un datum et un axe hôte, en conservant
  la translation tangentielle et les contrôles physiques.
  [T24s](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#hover-under-gravity) qualifie le maintien d'un
  point 3D et le retour dans sa bande sous gravité dans le banc de
  forces Studio, avec référence datée et reçus d'une même autorité.
  [T24t](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#anchor-boundary) qualifie la récupération
  radiale et la limite continue autour d'une ancre, appliquée
  jusqu'au freinage et au reçu dans l'hôte de forces Ground et Volume.
  [T24u](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-region-target) choisit une cible
  dans une région hôte et qualifie l'approche sur support et en
  volume, le maintien sur place et les refus physiques.
  [T24v](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#spatial-avoidance) qualifie l'éloignement
  d'un point, la sortie d'une zone de consigne et le détour hôte
  autour d'un volume exclu, avec arrêt observé en Ground et Volume.
  [T24w](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#waypoint-cursor) compose la patrouille et
  l'aller-retour avec les arrivées observées Ground et Volume.
  Un refus de trajet conserve le point courant.
  [T24x](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-exploration) compose la dérive bornée,
  le confinement et le tirage de destinations avec les contrôles
  Ground et Volume, sur une graine et des crédits explicites.
  [T24y](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#local-flock) compose séparation, cohésion et
  alignement à partir du voisinage partagé. Le groupe filtre la
  préférence, et l'évitement continue de considérer les autres corps.
  [T159](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#flock-preference-binding) expose ce calcul en C
  et Java et qualifie la preuve de trajectoire face à un voisin hors groupe.
  [T160](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#batched-flock-binding) partage l'encodage de la table
  Java sur un lot et compare les coûts jusqu'à 128 corps observés.
  [T24z](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#formation-reference) résout le centre et les
  emplacements d'une formation révisée. Le suivi physique qualifie
  la réaffectation et le refus d'approche en Ground et Volume.
  [T158](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#observed-formation-center-binding) expose le centre
  cinématique en C et Java et le raccorde à la préparation physique.
  [T25a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#local-queue) compose le suivi du prédécesseur,
  l'écart entre gabarits et la limite terminale. Les reçus qualifient
  le freinage, l'attente et la reprise sur support et en volume.
  [T161](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#local-queue-binding) expose la paire de file
  en C et Java et raccorde sa limite au préparateur physique.
  [T25b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#observed-yield) compose cession, refuge et
  attente jusqu'à libération. Ground et Volume reprennent sous la
  même autorité après preuve de couverture et règlement du reçu.
  [T162](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#observed-yield-binding) expose ces décisions en
  C et Java, y compris le maintien dû à un voisin hors interaction.
  [T25c](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#passing-side) compose les côtés de passage
  et le maintien latéral avec le guidage. Ground et Volume franchissent
  l'obstacle du côté demandé et refusent le côté obstrué.
  [T163](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#lateral-steering-binding) rend la correction
  normale directement composable en C et Java.
  [T25d](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-guide-sections) qualifie le suivi
  longitudinal, le recentrage et le passage entre sections de couloir
  sous la même autorité. L'hôte contrôle le corps entier et le repli.
  [T164](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#section-steering-binding) expose la cible
  datée et la correction de section en C et Java.
  [T25e](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#traffic-steering) qualifie le dépassement d'un
  corps plus lent et l'insertion entre deux corps observés. Ground et
  Volume ajustent la vitesse, vérifient les marges et règlent le repli.
  [T165](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#observed-traffic-binding) expose les cinq
  étapes en C et Java avec preuve face au voisin indépendant.
  [T25f](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#steering-fields) partage un champ de destination
  sur un graphe borné et compose des champs hôtes datés avec le suivi
  tangent. Le découpage en tuiles et la réparation du champ restent ouverts.
  [T166](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#host-field-surface-binding) expose les
  échantillons de champ et de surface en C et Java.
  [T167](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-shared-destination-field) partage aussi la table
  Ground/Volume en C/Java, avec copies, révisions, quotas et préparation
  physique propre au lecteur sur Windows/Linux x64.
  [T25g](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#surface-steering) qualifie le maintien d'une
  distance signée, la garde sur une pente et la progression en contact
  continu sur une paroi fixe. Les transitions de contact restent ouvertes.
  [T25h](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#angular-steering) qualifie l'attitude fixe,
  le suivi d'une rotation observée et le taux seul, en lacet sur
  support et en roulis en volume sous la même autorité.
  [T25i](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#facing-while-moving) qualifie l'approche,
  le retrait, le recul et la translation indépendante avec regard
  sur support et en volume, jusqu'au repli après expiration.
  [T25j](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#circular-orbit) qualifie le rayon projeté et
  la progression autour d'un point fixe en Ground et d'une cible
  mobile sur un plan incliné en Volume, avec refus et repli observés.
  [T25k](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#variable-radius-orbit) qualifie la contraction
  et l'expansion datées du rayon, le passage à la borne en cours de
  phase et la poursuite sous la même autorité.
  [T25l](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#elliptic-orbit) qualifie un tour complet en
  Ground et sur plan incliné en Volume, la réduction au cercle, le
  refus d'une phase bloquée et le repli après expiration du centre.
  [T25m](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#moving-frame-orbit) qualifie le transport
  d'une orbite circulaire sur support et d'une ellipse en Volume,
  avec translation et rotation du repère, refus et repli observés.
  [T25n](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#bounded-interception) qualifie le calcul
  à horizon borné, une rencontre observée sur support et en Volume,
  le refus physique et le repli si la cible expire.
  [T25o](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#accelerated-target-lead) qualifie la position
  et la vitesse prévues sous accélération bornée, les phases Ground
  et Volume et le freinage si le modèle accéléré expire.
  [T25p](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#moving-target-rendezvous) qualifie la réduction
  conjointe des écarts de position et de vitesse, le déplacement commun
  sous la même autorité en Ground et Volume, et le repli après expiration.
  [T25q](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#moving-target-follow-offset) qualifie le maintien
  d'un décalage local sur un repère mobile par composition, avec refus
  d'une continuation expirée ou bloquée et freinage sous la même autorité.
  [T152](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#lead-and-escort-steering) qualifie LEAD et ESCORT
  par décalage observé devant la cible ou du côté demandé, en Ground et Volume.
  [T153](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#anchor-and-guard-steering) qualifie ANCHOR et GUARD
  dans les deux domaines, avec maintien au repos, dérive et retour dans le rayon.
  [T154](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#formation-ring-placement) qualifie SURROUND et ENCIRCLE
  en C++ avec occupation observée, affectations révisées et anneau coordonné.
  [T155](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#formation-slot-binding) expose la sélection et la
  résolution des affectations en C et Java, avec quotas et préparation
  physique d'une cible attribuée. [T156](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#coordinated-formation-binding)
  qualifie l'anneau coordonné de trois corps en Ground et Volume via Java.
  [T157](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#constant-formation-lookup) supprime la copie du
  roster lors de la résolution, avec un coût de transport constant
  jusqu'à 128 corps vérifiés.
  [T25r](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#observed-target-trail) qualifie la cible à distance
  curviligne dans la trace hôte bornée et son suivi au virage en Ground et
  Volume, avec refus physique et repli après expiration.
  [T150](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#damped-elastic-steering) qualifie en C++ le
  ressort amorti et le suivi radial élastique, avec terme tangent,
  observations Ground et Volume et refus avant publication.
  [Shortcuts physiques T16b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#physical-shortcuts) qualifiés :
  permissions/version d'entrée, passages obligatoires, corps/dynamique/coût exact,
  quatre parcours natifs et cinq régressions Studio Volume.
  [Chaînes T26a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#smoothing-chains) qualifiées en C++ avec
  ordre par profil, jonctions remappées, ressources partagées et publication
  Plan/Session. [Catmull–Rom T26b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#catmull-rom-smoothing)
  qualifie le raccord par nœuds internes, l'exécution Volume seule et en
  chaîne, et la conservation de l'entrée sur refus. Le
  [gradient projeté T26c](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#projected-gradient-smoothing)
  qualifie le déplacement borné et l'exécution Volume, seul et avec
  Catmull–Rom. [Sélection Studio T26d](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-smoothing-selection)
  qualifiée pour la clé unique, la chaîne, l'édition et les permissions,
  avec arrivée observée en Volume. Les autres passes de U24 restent ouvertes.
  La [spline cubique naturelle T171](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#natural-cubic-smoothing)
  qualifie ses conditions C² réalisées sous tolérance publique, les nœuds libres
  bornés, Ground/Volume, refus et ressources. Le [transport C/Java](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#natural-cubic-binding)
  qualifie sélection/réglages typés, profils, inspection, emprunt contraint,
  réalisation physique et paquets isolés Windows/Linux. T171 est close pour
  ce périmètre ; Studio et les autres familles de U24 ne le sont pas.
  Le [lissage adaptatif optionnel et la B-spline cubique](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#adaptive-smoothing)
  sont qualifiés en C++ et en Java sous Windows et Linux x64, avec régressions
  des chaînes fixes, protections, quotas et parcours régionaux.
  [JAR Maven Local](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#adaptive-smoothing-maven-local).
  Le [Funnel Ground](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-funnel-smoothing) est qualifié
  sur corridors plans en C++ et Java, avec validation physique, jonctions
  protégées et crédits explicites. [JAR Maven Local](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#ground-funnel-maven-local).
  [Publication par les owners T16c.1](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#owner-smoothing) qualifiée :
  transaction de proposition, rapports canoniques conservés, admission/autorité
  existantes, refus/epochs/retrait et ressources bornés.
  [Consommation Studio T16c.2](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-smoothing) qualifiée : profils/
  permissions, proposition inspectée puis transférée, refus sans repli, éditions,
  parcours physiques sol/vol et scénarios desktop Windows, prolongés par le
  raccord du steering de suivi décrit ci-dessous.
  [Raccord physique T16d.1](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#phase-admission-policy) qualifié :
  proposition de vitesse aux frontières des phases, observation réelle, validation
  physique, événements/epochs/reçus et ressources. Le [service natif T16d.2](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#path-following-native)
  et son builder sont qualifiés sur l'hôte de forces : cible bornée, permissions,
  famille de vitesses et continuation physique, arrivées sol/3D et quotas.
  Le [raccord profils/owners T16d.3](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#owner-following) est qualifié :
  section commune/profil/requête, poids partagés sous quotas, admission explicite
  du dernier guide dans Plan/Session ; huit parcours natifs et leurs refus/epochs/
  ressources passent sur l'hôte déclaré. Le [modèle Studio du suivi](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-following-model)
  est raccordé : sept parcours physiques positifs et cinq catégories CPU, avec
  portées de génération distinctes des capacités et refus physique conservé.
  Formulaire compilé ; [huit scénarios graphiques avec suivi](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-following-braking-and-return)
  passent (aller/retour/interruption/édition sol et vol), avec captures inspectées
  et correction physique d'un freinage sous-résolution du temps. Les
  [clics du formulaire](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#formulaire-du-suivi--t16d41) sont vérifiés
  au sol à la largeur par défaut ; [mesures et FlameGraph du pipeline](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#profil-du-pipeline-suivi-et-fin-de-t16d4)
  conservés sur les deux parcours, avec limites explicites de déroulage des piles.
  T16d.4 est qualifiée dans ce périmètre ; cela ne clôt pas cette famille complète.
  Le [raccord local T28a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#guide-recovery) reprend un
  guide Ground ou Volume depuis la frontière réellement observée
  sous la même autorité. La [reprise après arrêt T28b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#stop-replanning)
  qualifie le départ canonique ou hors graphe dans une vue
  résidente. Le [raccord régional T28c](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-frontier-recovery)
  qualifie le renouvellement du permis sous la même autorité.
  Le [recalcul régional T28d](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-stop-replanning)
  reprend après un arrêt dévié jusqu'à la destination initiale par
  un autre port. La [reprise locale Studio T28e](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-deviation-recovery)
  qualifie le raccord, le freinage et la relance Ground et Volume.
  La [reprise mixte T83](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-mixed-automatic-recovery)
  raccorde le vol sans changer d'autorité ou repart d'un arrêt observé
  sous les crédits cumulés. Elle couvre la descente perturbée, l'annulation
  et le refus de couverture ou de travail.
  La [reprise régionale T78](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-resumption-after-world-edit)
  ajoute l'adoption d'une révision physique après l'arrêt, avec un
  connecteur validé et un pic de détail stable sur 4 et 12 régions.
  Le [banc régional de forces](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-force-handoff)
  qualifie le permis, le repli et le détour physique après l'arrêt.
  Le [scénario régional Studio](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-recovery-desktop)
  qualifie sous Windows et Linux la fermeture, l'arrêt, le détour physique
  vers le même but, l'annulation et le plafond de résidence. T28e est close
  pour les parcours de développement décrits.
  Les comportements que fournit l'hôte et les capacités qu'il déclare
  déterminent les parcours physiquement réalisables. La coordination entre
  corps a ses critères de séparation, de reçus et de ressources propres.
- [x] Préparer et qualifier la composition multi-agent : observations/corps,
  résultats/validité temporelle, limites individuelles et partagées, état isolé,
  évitement et admission des commandes sous une autorité par corps. Cette cible
  réaffirmée guide les tranches actuelles ; les tests de requêtes intercalées
  ne sont pas une qualification de coordination. Pas de moteur par provider.
  Le [rejeu T176](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#multi-agent-qualification-baseline) vérifie
  le goulet, l'attente, les sous-groupes, le voisin autonome et la résidence
  jusqu'à 32 passages sur Windows et Linux. Le [croisement 2D](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#planar-coordinated-crossing)
  exerce l'admission continue et l'arrivée avec attente. Les cinq
  [catégories JNI installées](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#multi-agent-installed-java) complètent
  la qualification des autorités, des observations et des ressources du corpus.
  Le [premier service de voisinage observé](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#observed-neighbors)
  partage un snapshot immutable et interroge les enveloppes sous quotas, avec
  refus de couverture/troncature et lectures concurrentes qualifiées. T17a est
  terminée : diagnostic dense conservé, essai d'inlining rejeté pour ses compromis.
  Le [backend privé de projection](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#velocity-projection) prépare
  T17b : cinq catégories natives/instrumentées, résidus sous tolérance explicite
  et oracle indépendant. Le [calcul ORCA par paire](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#orca-pair-constraints)
  est qualifié pour les sphères initialement séparées à vitesses constantes.
  Le [raccord de population D57](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#orca-population) qualifie la
  sélection locale, la couverture complète et la prédiction externe sous borne
  de déplacement déclarée. Le [contrôle continu D58](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#avoidance-admission)
  s'exécute avant commande avec la trajectoire physique préparée. Deux phases
  positives sol/volume et un refus malgré une proposition D57 sont vérifiés.
  Le [raccord D59](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#following-avoidance) active l'évitement par
  profil et consomme les snapshots successifs dans Plan/Session. Deux parcours
  observés sur support et en volume qualifient la première tranche T17b en
  responsabilité entière. [L'admission ordonnée D60](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ordered-coordination)
  qualifie des croisements sur support et en volume contre une phase déjà
  appliquée, sous garantie de suivi et d'horloge par l'hôte. Le
  [permis D61](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-permits) qualifie l'application et
  les reçus liés au permis, ainsi que l'arrêt après libération d'une phase
  dépendante sur l'hôte synchronisé. La [contingence D62](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-contingency)
  qualifie un freinage préparé et le maintien à l'arrêt, avec preuve des
  deux branches jusqu'à la fin de la phase dépendante. Le
  [goulet D63](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-corridor) qualifie un échange à
  cinq créneaux prescrits avec refuge et le refus sans dégagement.
  [D64](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-group) qualifie le départ et les pas
  simultanés sur l'hôte synchronisé, avec observations et reçus individuels.
  [D65](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-group-lifecycle) qualifie l'abandon avant
  effet et la demande d'arrêt en cours de phase avec règlement à l'endpoint
  au repos. La tranche T17c est qualifiée sur l'hôte synchronisé. La
  [sélection bornée D97](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-slot-search) choisit
  les cinq créneaux du goulet pour les deux rôles de refuge. Le
  [curseur D98](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-slot-replay) lie ces créneaux
  aux observations et aux reçus avant de passer au suivant. T20a est
  qualifiée pour les routes déclarées et les créneaux sérialisés.
  Le [freinage D99](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-group-braking) vérifie la
  bascule anticipée de tout le groupe, son maintien et les reçus à une
  frontière commune sur l'hôte synchronisé. Le
  [retrait D100](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-permit-revocation) ferme une
  offre et conserve la protection déjà engagée jusqu'à son endpoint
  observé. Le [freinage mixte D101](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-mixed-braking)
  maintient les membres arrêtés pendant les avances des autres jusqu'à
  la frontière commune. La [fenêtre D102](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-switch-window)
  protège plusieurs frontières déclarées sous le même permis. Les
  [protections simultanées D103](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordination-simultaneous-permits)
  composent deux échéances et les branches communes, avec retrait et
  règlement individuels sur l'hôte synchronisé. Les intervalles continus
  de bascule et les autres hôtes restent ouverts.
  Le [modèle Studio D104](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#coordinated-volume-model) qualifie
  deux corps dans le même Volume sous Windows et Linux. Le
  [raccord de la reprise et des éditions D106](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#coordinated-volume-edits)
  conserve les deux hôtes et leur horloge. La
  [fenêtre coordonnée D107](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#coordinated-volume-desktop)
  qualifie T21a sur deux agents Volume. Le [parcours Ground T37](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#coordinated-ground-desktop)
  raccorde deux routes avec appuis observés au même conducteur et qualifie
  le maintien, l'arrêt de créneau, les refus avant effet et l'édition.
  La [reprise T38](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#coordinated-deviation-recovery) exerce
  le freinage groupé et le nouveau calendrier depuis les arrêts observés
  sous crédits cumulés. [T39](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#coordinated-braking-clock)
  qualifie le pas décimal pour l'arrêt de tous les corps, y compris
  près de la fin d'un créneau sur une horloge translatée. Le freinage
  décimal avec un pair en avance nominale et les raccords en mouvement
  restent ouverts. [T40](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-simultaneous-coordination)
  qualifie l'avance conjointe sous séparation et le retour aux avances
  individuelles en cas de conflit. Les [fenêtres T41](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-rolling-coordination)
  qualifient les trajets au-delà de l'horizon d'admission dans une
  scène fermée, sous crédits cumulés. Le [pilote CPU T50](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-three-agent-coordination)
  qualifie trois agents Ground et Volume avec contention, quota
  et reçu individuel différé. Le [sous-groupe T51](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-bounded-subgroups)
  ajoute des propositions explicites et qualifie l'avance de deux
  membres pendant le maintien du troisième. La [génération T52](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-automatic-subgroups)
  propose les sous-groupes sous plafond et retrouve deux créneaux
  sur le banc Volume. Le [partage T53](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-slot-input-reuse)
  réduit les préparations répétées. Le [lot T54](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-single-pass-neighborhood)
  réduit le coût du voisinage dans ces preuves en conservant
  les balayages. Le [pilote T55](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-larger-physical-groups)
  qualifie quatre et cinq corps Volume sous quotas, avec
  maintien et reçu différé. Le [banc Ground T56](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-larger-ground-recovery)
  qualifie quatre corps, le maintien sous appui, les reçus
  différés et la reprise après arrêt observé. T176 précise l'enveloppe
  régionale mesurée. L'échelle de production dépend des limites et de
  la couverture de chaque hôte. La
  [preuve sur une trajectoire hôte D108](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#external-avoidance-trace)
  prépare l'évitement d'un voisin indépendant. Le
  [transport C et Java T108](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-external-avoidance)
  expose cette preuve et les refus de fraîcheur, de couverture et de quota.
  Le [banc Paper](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-external-avoidance) prouve
  chaque pas avant publication avec le corps d'un voisin immobile
  observé et règle les reçus des deux autorités. Le
  [voisin mobile T149](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-mobile-neighbor) avance
  sous une borne hôte et une hitbox observée. Le banc qualifie les
  arrivées et les refus avant effet sur conflit ou dépassement de
  borne, avec libération des autorités après constat du repos. Le
  [raccord physique D109](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#external-force-admission)
  exerce le détour, le freinage et le refus avant effet dans le banc
  Studio. Le [voisin régional T59](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-external-actor)
  qualifie trois corps coordonnés et un voisin autonome en Volume,
  avec interception, perte ou révocation de couverture et freinage
  confirmé sous une nouvelle preuve. Le [repli D110](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#external-nominal-fallback)
  rejoint le point d'arrêt déjà prouvé si la borne reste valide.
  La [fenêtre Volume D111](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#external-volume-desktop)
  qualifie T21b sur trois scènes de passage, de conflit et de perte
  d'observation. Le [détour T36a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#external-departure-detour)
  reprend le même but après un refus avant effet, sous la même observation
  et les grants restants. Le [détour T36b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#external-transition-detour)
  attend l'arrêt confirmé après un préfixe appliqué, puis repart au même
  instant depuis la pose observée. [T138](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#external-shifted-stop)
  qualifie l'arrivée, l'annulation, le quota épuisé et la perte d'observation
  après un arrêt qui change la pose et l'heure. Le filtre couvre le voisin
  affine de Studio. Les autres hôtes et modèles de voisin restent ouverts.
- [x] Fixer les objectifs mesurables : mémoire, CPU, échelle multi-agent,
  très longue distance, précision et domaine de la première tranche.
  L'[enveloppe T88](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#measured-navigation-envelope) fixe les
  plafonds déterministes du corpus et caractérise les temps Debug sur
  les deux OS. Elle couvre 2 044 unités en natif, deux corps en mixte
  et jusqu'à 16 corps sur le banc régional Studio. Le FlameGraph et
  les mesures répétées sont archivés avec leur périmètre.
  [T89](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#studio-force-trajectory-bounds) réduit le temps du
  rejeu mixte Debug à crédits, octets et résultat physique constants.
  Les [seuils T63](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#reference-performance-thresholds)
  vérifient les coûts par propriétaire du corridor à 512, de deux trajets
  régionaux à 2 044 unités et de trois corps sur huit passages.
  Les temps répétés et les cas de refus accompagnent ces seuils de corpus.
  Le [banc T64](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-population-scale)
  exécute 3, 8 et 16 corps sur Ground et Volume et isole les
  crédits de séparation. Le détail reste partagé. Les fenêtres
  individuelles Ground représentent la plus forte résidence mesurée.
  Le [partage Ground T65](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-ground-shared-samples)
  réduit les fenêtres de 1 955 328 à 10 752 octets à 16 corps
  dans le même banc, avec la table et l'index sous le quota partagé.
  [T131](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-long-regional-group) qualifie huit corps
  sur 32 passages Ground et Volume, avec pics de détail et de fenêtres
  stables, reçu différé et arrêt au repos sur plafond de travail Ground.
  [T133](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-compact-span-count) retire deux parcours
  du détail Ground et économise 616 869 crédits sur les 32 passages.
  [T134](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-watershed-updates) réemploie les cases
  consommées du watershed et économise 1 215 192 crédits de plus.
  [T135](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-raster-span-pool) retire le chaînage
  anticipé des spans raster. Le quota standard atteint 29 passages
  et le parcours complet revient à 32 886 515 crédits.
  [T136](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-equivalent-regional-detail) partage le
  détail des deux fenêtres finales. Le parcours Ground complet
  revient à 32 001 756 crédits et les tickets restent indépendants.
  [T137](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-local-topology-reuse) partage la
  topologie locale sous égalité exacte des entrées. Les huit
  corps terminent les 32 passages sous le plafond standard, à
  4 646 500 crédits, avec les mêmes preuves et les mêmes reçus.
  La [référence Ground/Volume](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#long-distance-baseline) mesure
  des trajets préparés jusqu'à 512 unités de portée et isole les coûts de
  recherche, de construction et de validation. L'[index local Ground](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-proposal-index)
  réduit les crédits de recherche à 512 de 69,6 % et conserve la validation
  physique. [T132](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#ground-proposal-gap-threshold) réduit
  de 16 à 20 % le temps isolé des offres sans ajouter d'octets ni
  modifier les crédits. La [fenêtre régionale](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-movement-window)
  charge deux sources et prépare un passage physique sous quota. Le
  [raccord à l'exécution](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-movement-execution)
  libère les régions après reçu résolu et mesure une résidence stable sur
  les fenêtres d'essai. La [rotation native au repos](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#native-regional-rolling)
  maintient le pic PMR sur 4 et 12 fenêtres Ground ou Volume. Le
  [relais en mouvement](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#moving-regional-handoff) conserve
  le propriétaire dans le corpus analytique avec repli hôte et quota
  cumulé. Les [relais natifs](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#native-moving-regional-handoff)
  exécutent les détours courbes Ground et Volume sous la même autorité,
  mesurent un pic stable sur 4 et 12 fenêtres et vérifient le freinage
  après révocation du permis. Le [raffinement de la destination locale](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-local-destination)
  charge une seule région et peut prolonger le même trajet jusqu'à
  l'ancre intérieure. La [sélection abstraite des ports](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-route-topology)
  réutilise A*/Dijkstra et raffine les itinéraires natifs jusqu'à l'arrivée.
  Le pic physique reste stable entre 4 et 12 fenêtres, avec une mesure
  séparée des résumés. Le [recalcul après refus de raffinement](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-route-repair)
  sélectionne un port parallèle après un `noPath` local établi et conserve
  l'autorité en mouvement. Le [banc de portée et précision](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-route-scale)
  sépare les budgets sur 188, 508 et 2 044 unités, avec un pic physique
  stable. Il exerce une grande translation représentable et le refus d'une
  ancre hors tolérance. Le [relais entre domaines et la couverture perdue](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-mixed-coverage)
  qualifient Ground–Volume–Ground sous la même autorité et un freinage
  après 32 passages confirmés. La [reprise T46](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-availability-recovery)
  exerce le retour d'une région Ground ou Volume sur une nouvelle
  révision, sans fenêtre ni recherche résidente pendant l'attente.
  Le [pilote Studio T47](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-availability)
  attend cette publication après le reçu d'arrêt et reprend vers
  le même but dans le scénario Volume.
  Le [parcours glissant T48](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-rolling-regional-detail)
  règle les deux corps avant l'attente, puis reprend les deux
  itinéraires Ground ou Volume quand le détail natif est publié.
  Le [prêt de détail T49](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-rolling-detail-handoff)
  évite six reconstructions sur huit passages avec attente,
  sous le même pic régional dans les deux domaines.
  Le [banc intercalé T29](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#shared-regional-residence)
  mesure la résidence de deux corps sur 12 fenêtres chacun, avec
  détail commun, arrêt sélectif et refus sous plafond. Les objectifs
  de performance du produit et l'admission conjointe à cette échelle
  restent ouverts. Le [transfert T30a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordinated-regional-transfer)
  lie les permis régional et coordonné au même reçu et conserve
  les fenêtres jusqu'au règlement. Le [goulet T30b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#coordinated-regional-passage)
  sélectionne un ordre physiquement admissible pour deux corps,
  confirme leurs arrivées et règle un reçu inconnu ou un retrait.
  Le [transfert sous forces T31a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-coordinated-regional-force)
  vérifie la trajectoire réelle et le maintien du pair avant les
  deux permis. Le [scénario Studio T31b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-passage)
  qualifie les deux traversées sous forces avec l'ordre déterminé
  par le calendrier, et le règlement du reçu inconnu et du retrait.
  Le [pas régional commun T32](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-pair-step)
  conserve les deux corps, leurs reçus et les protections après un
  refus de préparation. Le [règlement T33a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-pair-decline)
  permet aux deux autorités de proposer leur interruption ordonnée.
  Le [freinage T33b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-pair-stop) vérifie
  un arrêt et un maintien sous une horloge commune dans le banc hôte.
  Le [repli Studio T33c](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-pair-fallback)
  règle le permis après les deux reçus et mesure le travail depuis
  le refus nominal. Le
  [premier corpus T34a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-course)
  enchaîne deux puis huit passages sur un Volume Studio partagé,
  avec résidence des fenêtres stable et résumés séparés.
  Le [détail natif T34b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-native-course) est
  chargé à la demande, partagé et compté sous le même plafond que les fenêtres
  sur les deux longueurs. Les refus, le reçu inconnu et la restitution sont
  qualifiés dans ce corpus Volume. Le [filtrage partagé T35](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-box-index)
  réduit le travail du détail et du contrôle physique en présence de solides
  éloignés, avec un coût d'index mesuré séparément. Le
  [parcours Ground T42](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-ground-course)
  enchaîne deux puis huit passages coordonnés au sol, charge le détail
  Ground partagé sous quota et exerce le reçu retardé et le freinage.
  La [reprise T43](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-closure) exerce une
  fermeture de port avec arrêt conjoint et détour Ground ou Volume.
  La [publication de collision T79](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-collision-publication)
  adopte la nouvelle révision après l'arrêt et la restitution du détail.
  Le créneau commun qualifie les raccords, la traversée jusqu'aux buts
  d'origine et le refus avant départ si un raccord est bloqué.
  La [transaction conjointe T44](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-joint-transaction)
  exerce le calendrier régional simultané sur deux et huit passages
  Ground et Volume, avec retour à l'ordre individuel en cas de conflit.
  Le [rattachement T57](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-group-binding)
  qualifie une transaction physique à trois sur deux fenêtres par
  corps, avec maintien et reçu inconnu. Le [pilote T57](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-group-course)
  enchaîne les créneaux complets à trois sur deux puis huit passages Volume.
  La résidence des tuiles reste celle de la paire. Les [créneaux partiels T57](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-partial-course)
  qualifient la séparation, les maintiens locaux, les reçus et la
  résidence sur Ground et Volume. Le [freinage partiel T58](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-partial-brake)
  qualifie la fermeture après transfert, le maintien, le refus atomique
  par grant et la reprise dans ces deux domaines.
  Le [freinage régional T45](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-regional-joint-brake)
  qualifie l'arrêt des deux corps pendant le créneau commun, le
  règlement des baux et la reprise depuis les deux états observés.
  L'échelle multi-agent,
  le monde hôte dynamique et les objectifs de production restent ouverts.
- [x] Implémenter et qualifier la première tranche verticale choisie ensemble,
  avec trois à cinq catégories ciblées et mesures CPU/mémoire pertinentes.
  Parcours demandés : marche/dash/sauts entre plateformes et vol avec obstacles
  3D. [Contrats approuvés](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md), [Ground et Volume qualifiés](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#volume-studio)
  dans l'hôte de développement ; aucun objectif global de performance déduit.
- [x] Reprendre les bases du Studio de test existant sur ce nouveau socle,
  qualifier ses deux parcours initiaux dans le périmètre Windows/D3D11.
  [Première tranche réalisée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md) : fenêtre/docking, inspection et
  capture bornée sous Windows, puis [preview Ground 3D](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#ground-preview)
  qualifiée en rendu/quotas et [parcours Ground observé](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#ground-journey)
  avec aller/retour/interruption, contrôles, profil CPU et ressources qualifiés.
  [Éditions Ground](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#scene-edits) et [vol éditable](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#volume-studio)
  qualifiés, modèles CPU sur Windows/Linux.
- [x] Qualifier l'intégration Minecraft ; les bindings gardent leur action
  dédiée ci-dessus.
  Le [banc Paper T23a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-ground-probe) compile et
  vérifie son contrat de terrain hors serveur sur Windows et Linux x64.
  Le [banc Ground sur serveur](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-ground-server)
  qualifie l'arrivée, le refus sur mur et l'arrêt sous Windows x64.
  La [réparation Paper T75](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-ground-terrain-repair)
  vérifie la fermeture et la réouverture sur la même source D* Lite,
  puis l'arrivée du corps depuis l'observation du départ.
  La [fermeture en mouvement T76](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-ground-closure-in-motion)
  qualifie l'arrêt observé sous le grant engagé quand le terrain change.
  La [reprise T77](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-ground-resumption-after-reopening)
  confirme le raccord depuis cet arrêt hors graphe et l'arrivée
  après réouverture sur les serveurs Windows et Linux.
  Le [départ coordonné T95](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-coordinated-ground)
  qualifie deux corps sur support, avec refus avant effet sur croisement,
  voisin indépendant, observation périmée et quota. Le
  [freinage groupé T96](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-coordinated-braking)
  ajoute l'arrêt progressif, le maintien, le reçu retardé et le refus
  avant interruption. Le [parcours Volume T97](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-volume-server)
  qualifie le détour, le refus et l'arrêt d'un mannequin à gravité
  neutralisée sur les deux plateformes. Le [guide mixte T98](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-mixed-server)
  qualifie le décollage, la réception et les refus avant effet sur
  les deux plateformes. Le [calibrage T99](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-connected-flight)
  mesure les commandes de vol du joueur connecté, le neutre et la
  révocation. Le [vol déclaré T100](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-connected-native-flight)
  qualifie une trajectoire du joueur sous l'autorité native,
  les refus pour collision et couverture et le reçu inconnu.
  La [recherche de traces T101](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#sampled-movement-search)
  qualifie le détour et ses jonctions dans le noyau C++.
  Le [raccord C/Java T102](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#sampled-search-binding)
  qualifie le même détour, les quotas et la durée de vie du plan.
  Le [détour connecté T103](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-connected-flight-route)
  qualifie le trajet direct ou en trois phases, les refus avant
  effet et le reçu inconnu après repos. La
  [capture T104](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-partial-volume) qualifie
  les composantes de dalle et d'escalier en Volume ainsi que le
  passage et le refus avant effet sur une dalle réelle.
  Le [contrat Ground T105](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-partial-ground)
  qualifie la montée et l'arrêt d'un joueur connecté sur une dalle
  et sur la marche basse d'un escalier droit, ainsi que le refus
  sans effet sous plafond ou avec une hauteur de marche réduite.
  Le [trajet T106](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-mode-boundaries)
  qualifie les trois phases sol–vol–sol du joueur sous une
  autorité native, les refus avant effet et le reçu inconnu
  après retour au repos. Les [gabarits T107](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-body-profiles)
  qualifient un passage admis ou refusé sur la même géométrie
  et l'invalidation avant effet après agrandissement.
  [U23](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#player-input-and-gaze) dispose d'un
  [banc Studio T27a](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#player-directional-input)
  pour les diagonales et le déplacement relatif à la caméra, avec
  reçus observés sur support. [T27b](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#anticipatory-player-gaze)
  qualifie le regard anticipé avec un saut Ground et un parcours
  mixte en Studio. [T27c/P02](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-input-contract)
  qualifie la remise au neutre et les actions sur les classes du client
  26.1.2. [T27c/P03](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-transport) compile
  les adaptateurs Fabric/Paper et exerce la corrélation hors connexion.
  Le [banc connecté](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-connected-client) observe
  l'avance, le déplacement latéral, la diagonale et l'arrêt demandé sur Paper.
  La [révocation en mouvement](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-revocation)
  confirme la libération du port et l'arrêt du joueur sur Paper. Les
  [mesures des deux horloges](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-kinematics)
  corrèlent les positions Paper aux applications clientes, même regroupées.
  Le [modèle de sol plat](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-ground-state)
  reconstruit la vitesse horizontale des paires concordantes. Le
  [binding de séquence déclarée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#ground-declared-sequence)
  expose la préparation et l'autorité existantes à l'hôte. Un
  [pas natif et son interruption](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-native-phase)
  passent sur le joueur connecté. Les
  [cas négatifs](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-native-faults) qualifient
  le refus pour collision et la révocation du port après une avance
  dont le reçu reste inconnu. Le [saut sous consigne du banc](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-jump-observation)
  qualifie le regard avant l'appel, la réception et le repos sur
  Paper. Le [modèle de trace hôte](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#sampled-host-movement)
  raccorde les états discrets au builder et à l'autorité C++. Le
  [binding C et Java](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#ground-sampled-sequence) prépare
  et exécute des séquences mixtes sous la même autorité. La
  [prédiction Minecraft](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-jump-prediction)
  concorde avec 24 ticks Paper sur sol plat. Le [saut admis et sa réception obstruée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-native-jump)
  ferment T27c pour le sol uniforme. Le [franchissement T27d](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-native-gap)
  qualifie deux appuis coplanaires, le refus sur obstacle et le
  refus hors de portée sur Paper. Les [réceptions T27e](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-native-height)
  qualifient un bloc de différence vers le haut ou le bas et
  le refus d'une face trop haute. T104 à T107 complètent le
  corpus de référence Paper/Fabric 26.1.2 avec les formes
  partielles sèches, les changements de mode et les deux gabarits.
- [x] Qualifier le desktop Studio Linux avec ses prérequis X11/GL.
  Le [lanceur Gradle et le binaire produit](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#desktop-linux-t23b)
  passent sous Xvfb avec Mesa logiciel. Dix contrôles de fenêtre et cinq
  parcours graphiques, avec inspection des captures. La qualification
  des pilotes matériels et les interactions manuelles restent distinctes.

Les actions de conception sont des portes de décision, pas huit fonctionnalités
équivalentes. Aucun pourcentage de maturité n’est déduit de cette liste.
Ce fichier porte le backlog global. [objectif.md](objectif.md) décrit uniquement
la tâche en cours ; les [réalisations](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/developpement.md) sont documentées
dans `docs/`. Les anciennes pages de tickets, dettes, stratégie et passation
ne sont pas recréées.
