Les anciens bancs externes Minecraft/Paper et C/Rust de `platform-test/` ont
été retirés. Les commandes et mesures qui les concernent dans ce journal sont
des références historiques. Les contrats natifs et JNI restent disponibles.

<!-- Scope : guides utilisateur -->

Exécuter `python -B tools/test/development.py --scope foundation` pour
contrôler les liens et les entrées de référence. Compiler et lancer
l'[exemple C++](../../docs/cpp/getting-started/README.md) et lancer
l'[exemple Java](../../docs/java/getting-started/README.md) sous JDK25 avec
`-Xcheck:jni`. Réutiliser le SDK et le JAR natifs de la plateforme.
Ces exemples doivent publier une phase de coût 2 et de durée 2.

<!-- Scope : Funnel Ground -->

Construire `rgn.smoothing-contracts`, `rgn.navigation-smoothing-contracts`,
`rgn.navigation-profile-contracts` et `rgn.native-regional-contracts`.
Cibler `rgn.smoothing-*`, `rgn.navigation-smoothing-*`, les compositions
de profil et `rgn.native-regional-{scale-ground,streaming-revision-barrier,streaming-recovery-volume}`.
Les cinq catégories Funnel couvrent la géométrie aller/retour, les portails
non admissibles, le refus physique, les jonctions protégées en composition
et les quotas. Lancer `testGroundFunnelJava` avec JDK25 et `-Xcheck:jni`
pour exercer la sélection DSL et la publication sur un plan et une session
Ground. Rejouer les contrats de spline naturelle et de lissage adaptatif
ainsi que l'inventaire des exports JNI sur les deux plateformes.

<!-- Scope : Robot et mouvement en Java -->

Cibler `:rgn-java-bindings:testJniMissionRobot{Journey,Interruption,Following,Resources,Isolation}Package`.
Les contrats exercent les reçus observés, la preuve d'arrêt, une
admission de suivi réelle, les plafonds et deux corps distincts.
Rejouer les contrats directs de session et de suivi ci-dessous pour
les conversions partagées. Utiliser `-Xcheck:jni`.
Construire `rgn.navigation-session-contracts` et cibler `rgn.robot-*`
pour les régressions natives. `python -B tools/test/mission_parity.py`
compare les traces C++ et JNI avec les options `--kernel-build`,
`--java`, `--jni`, `--classes`, `--jar`. Utiliser les artefacts
locaux du même lot et le répertoire de classes `bindingContract`.
Pour le drone, ajouter `--drone` ou `--shared-flight`. La première option
compare 357 effets sous plafond et la seconde 938 effets sur la carte partagée.
Les contrôles négatifs exigent une recherche terminée sans chemin pour le
corps bloqué. Exécuter `python -B tools/test/test_mission_parity.py` pour
vérifier le refus des traces tronquées ou altérées.
Pour les contrôles planaires, construire `rgn.planar-controls-contracts`,
cibler `rgn.planar-controls-*` et ajouter `--controls` à la commande de parité.
Elle compare 2 520 décisions sur trois repères, trois cadences et deux modes.

<!-- Scope : actions et ports des missions Java -->

Cibler `:rgn-java-bindings:testJniMissionAction{Schemas,Receipts,Composition,Bindings,Mounts}Package`
et les contrats du graphe et des décisions ci-dessous avec `-Xcheck:jni`.
Les cas couvrent schéma et quotas, reçus et reprise, composition et
conflits, transition avec action, et montage avec résultat typé.

<!-- Scope : graphe de mission en Java -->

Cibler `:rgn-java-bindings:testJniMissionMachine{Schema,Transitions,Hierarchy,Resources,Ownership}Package`
avec `-Xcheck:jni` et les cinq régressions des décisions ci-dessous.
Les cas vérifient les valeurs typées, les transitions et l'observation,
l'historique et les échéances, les quotas et le partage de définition.

<!-- Scope : décisions de mission en Java -->

Cibler `:rgn-java-bindings:testJniMissionDecision{Logic,Order,Branches,Resources,Ownership}Package`
sur les paquets Windows et Linux x64. Chaque contrat utilise `-Xcheck:jni`.
Les cas vérifient la logique à trois valeurs, l'ordre de lecture,
les issues conditionnelles, les quotas et les durées de vie JNI.

<!-- Scope : Robot et autorité de navigation -->

Construire `rgn.navigation-session-contracts` et les quatre cibles de
mission ci-dessous. Cibler `rgn.robot-*`, `rgn.mission-*`,
`rgn.navigation-context-execution`, `rgn.navigation-session-authority`
et `rgn.navigation-restart-authority`. Le Robot réutilise l'hôte
physique des scénarios de session.

<!-- Scope : actions de mission -->

Construire `rgn.mission-action-contracts` puis cibler
`rgn.mission-action-*`. Les cinq catégories couvrent les schémas et
reçus, l'annulation corrélée, les séquences et la reprise, le parallélisme
avec conflits, et les quotas. Au raccord aux transitions, rejouer aussi
les quinze tests du graphe, de la logique et de la hiérarchie ci-dessous.

<!-- Scope : hiérarchie des missions -->

Construire `rgn.mission-hierarchy-contracts`, puis les deux cibles de
régression ci-dessous. Cibler `rgn.mission-hierarchy-*`,
`rgn.mission-state-machine-*` et `rgn.mission-condition-*`. La hiérarchie
exerce les références et cycles, les priorités et historiques, l'ordre
et l'annulation des minuteries, les ports imbriqués de sous-machine et
les refus avant publication.

<!-- Scope : graphe d'états du DSL de mission -->

Construire `rgn.mission-state-machine-contracts` et
`rgn.mission-condition-contracts` dans l'arbre Release. Cibler les tests
`rgn.mission-state-machine-*` et `rgn.mission-condition-*`. Les cinq cas
de machine couvrent définition, priorités, isolement, valeurs et quotas.
Le cas `resources` mesure aussi le dispatch sur un graphe sparse et la
mémoire retenue par instance. Rejouer la portée steering ci-dessous si la
validation des arbres partagée change.

<!-- Scope : conditions du DSL de mission -->

Pour la référence de steering, construire `rgn.steering-guard-builder-contracts`
et `rgn.steering-program-contracts` dans l'arbre Release. Exécuter les cinq
tests `rgn.steering-guard-builder-*` et les catégories
`distance`, `distance-refusals`, `distance-resources`, `query-order` et
`query-validity` du programme. Rejouer ce périmètre au changement des
gardes partagées. Le lot mission ajoute ses propres cas de logique à
trois valeurs, court-circuit, sélection ordonnée, intégrité et quotas.
Construire `rgn.mission-condition-contracts`, puis cibler
`rgn.mission-condition-*` avec les dix régressions ci-dessus.

<!-- Scope : steering adaptatif optionnel -->

Reconstruire `rgn.path-following-contracts`, `rgn.oriented-following-contracts`
et `rgn.navigation-following-contracts`. Cibler
`rgn.path-following-adaptive-*` et `rgn.oriented-following-adaptive-guide-*`.
Les régressions directes couvrent les deux familles de suivi, le suivi via
navigation et les deux compositions `rgn.navigation-recovery-policy-configuration`
et `rgn.navigation-profile-following-consumers`. Le mode `adaptive-corner`
compare le suivi fixe et adaptatif sur les mêmes observations au sol.
Cibler les paquets `testFollowingAdaptivePackage`,
`testFollowingRegistryJourneysPackage`, `testFollowingRegistryResourcesPackage`
et `testProfileProgramPackage` avec `-Xcheck:jni`.

<!-- Scope : Lazy Theta* natif en Volume -->

Reconstruire `rgn.volume-movement-contracts`, `rgn.navigation-contracts`,
`rgn.search-contracts` et `rgn.volume-search-contracts`. Cibler
`rgn.volume-movement-lazy-theta-*` et `rgn.navigation-lazy-theta-volume`,
puis les régressions directes A*, Dijkstra et Theta*. Vérifier les priorités
après confirmation, le rejet du corps et la révision dans un callback.
Les modes `lazy-theta-actions` et `lazy-theta-volume` émettent les
mesures appariées. Rejouer `testVolumeLazyThetaPackage`,
`testVolumeThetaPackage`, `testVolumeProfilePackage` et
`testVolumeIntegratedSmoothingPackage` sur les paquets Java.

<!-- Scope : Theta* natif en Volume -->

Reconstruire `rgn.volume-movement-contracts`, `rgn.volume-search-contracts`,
`rgn.search-contracts` et `rgn.navigation-contracts` dans l'arbre Release.
Cibler `rgn.volume-movement-theta-*` et `rgn.navigation-theta-volume`, puis
les régressions de recherche statique et des sources Volume. Lancer
`rgn.volume-movement-contracts theta-actions` pour comparer les actions,
coûts, crédits et pics du même trajet. Les deux modes revalident leurs
actions avant de vérifier le coût final.
Pour la projection par clé du registre, cibler `:rgn-java-bindings:testVolumeThetaPackage`,
`testVolumeProfilePackage` et `testVolumeIntegratedSmoothingPackage` avec
le paquet local de chaque système. Le profil composé sélectionne par nom.
Pour les consommateurs régionaux directs, cibler
`rgn.native-regional-{availability-volume,resident-volume,streaming-recovery-volume}`
et `rgn.joined-movement-regional-{relay,streamed}`.

<!-- Scope : raccord du streaming au parcours régional Studio -->

Reconstruire `rgn.studio-force-regional` et `rgn.studio` dans l'arbre
Release existant. Cibler `rgn.studio-force-regional-(streaming-|rolling-detail-|availability-|handoff-detail-quota|native-details|course-locality|ground-course-residence)`.
Exécuter `rgn.studio-force-regional streaming-ground` et `streaming-volume`
directement pour lire les comparaisons à trajet identique. La mesure
`wait_ns` inclut la cadence de collecte du banc. Pour le desktop, utiliser
`--scenario regional-passage-streaming --simulation-delta 0.125 --frames 260`
en Ground et Volume, puis le témoin `regional-passage-availability`.

<!-- Scope : streaming régional JNI122 -->

Cibler `testRegionalStreaming{Frames,Revisions,Resources,Mixed}Package`
dans `:rgn-java-bindings`, puis rejouer `testRegionalRoutePackage`,
`testJniRegionalPlan{Consumers,Resources}Package` et la compatibilité JNI.
Vérifier partage, pression et publication partielle pendant le travail
des workers, rejet d'une révision retirée, retour de l'enveloppe après
refus et trajectoire Ground–Volume–Ground via le fournisseur résident.
Un plan déjà admis conserve les baux physiques après fermeture du stream.

<!-- Scope : diagnostic régional JNI121 -->

Cibler `:rgn-java-bindings:testRegionalRoutePackage`,
`testJniRegionalPlanConsumersPackage`, `testJniRegionalPlanResourcesPackage`
et `testJniCompatibilityJava`. Vérifier la deuxième région manquante du
guide direct et la première région manquante de la vue réparable. Une
limite de transfert ou un port abstrait absent garde un diagnostic
sans demande de détail. Rejouer avec `-Xcheck:jni` via les tâches de test.

<!-- Scope : composition publique du streaming régional -->

Reconstruire `rgn.joined-movement-contracts` et
`rgn.native-regional-contracts` dans les arbres existants. Cibler
`rgn.joined-movement-regional*` et les catégories natives
`streaming-*`, `resident-*` et `availability-*`. Vérifier le détail
Ground à froid et le détail Volume en vol, l'arrivée et la révocation
avec les mêmes mouvements, puis la sélection du catalogue. Exécuter
`rgn.joined-movement-contracts regional-streamed` pour les compteurs du
trajet et `regional-relay` et `regional-revoked` pour les issues de
référence.

<!-- Scope : révisions du streaming et reprise observée -->

Recompiler `rgn.native-regional-contracts` dans l'arbre existant.
Cibler `streaming-{edits,revision-barrier,revision-leases,recovery-ground,recovery-volume}`,
les autres `streaming-*`, `resident-*`, `shared-*`, `availability-*`,
`repair-revisions`, `restart-*`, `moving-revoked` et `renew-revoked`.
Exécuter le binaire avec `streaming-edits` pour imprimer le comparatif à
zéro et deux frames de consolidation. Contrôler les versions refusées,
le maintien des baux, la limite d'octets et le départ confirmé uniquement
après l'arrêt observé et la publication de la région rouverte.

<!-- Scope : streaming automatique et budget par frame -->

Reconstruire `rgn.native-regional-contracts` dans l'arbre existant. Cibler
`streaming-{priority,withdrawal,pressure,worker}`, `resident-*`, `shared-*`
et `availability-*`. Vérifier la priorité et la déduplication, la publication
hors ordre sous plafond, le retrait et la saturation, puis le chargement
Ground et Volume pendant qu'un worker séparé reste en attente. Pour le
banc froid apparié, lancer
`python -B tools/test/regional_streaming_profile.py <exécutable> --frames --repetitions 21`.
Comparer les contrôles de région, le travail, la mémoire et les temps
sur le même binaire Release. Le banc crée son thread pour chaque cas worker.

<!-- Scope : résidence régionale sous plafond -->

Construire `rgn.native-regional-contracts` dans l'arbre Release existant.
Exercer `resident-{identity,pressure,refusals,ground,volume}`, les trois
cas `shared-*` et les deux cas `availability-{ground,volume}`. La pression
couvre la saturation des entrées et celle des octets avec une case libre.
Contrôler le dernier bail après destruction du cache et la distinction
entre réserve refusée et échec de l'allocateur.
`python -B tools/test/regional_streaming_profile.py <exécutable> --residence --repetitions 21`
compare deux parcours identiques privés, cache froid et cache chaud.

<!-- Scope : demande de détail et référence de streaming régional -->

Reconstruire uniquement `rgn.native-regional-contracts` dans l'arbre Release
existant. Cibler `rgn.native-regional-availability-{ground,volume,refusals}`,
`rgn.native-regional-repair-{refusals,revisions}`, `rgn.native-regional-resources`
et `rgn.native-regional-scale-{ground,volume}`. Vérifier que le port abstrait
indisponible, l'épuisement et une sélection obsolète ne fournissent aucune
demande de région. Exerciser le premier et le second chargement manquants
ainsi que l'attente physique avec publication du détail à un pas fixé.
`python -B tools/test/regional_streaming_profile.py <exécutable> --repetitions 21 --windows 12 128`
imprime la référence synchrone sans fichier de rapport.

<!-- Scope T180 : cadre actif du parcours Volume -->

Rejouer les contrats du parcours Volume ci-dessous. Vérifier que deux
niveaux de subdivision sont visités dans l'ordre canonique sous quota
dynamique nul. Le refus d'une allocation de parent ou du dernier crédit
ne certifie aucune enveloppe partielle. Reprofiler les allocations du
suivi Volume, du régional Volume et de la réparation qui l'utilise.

<!-- Scope T180 : ascendance compacte d'une cellule Volume -->

Rejouer `rgn.volume-{queries,precision,resources}` avec localisation et
résolution par ID. Comparer le parcours compact, la frontière de 21 à
22 octants et la profondeur de 1 000. Exercer un plafond dynamique nul
sur les chemins courts et longs, puis l'échec d'allocation lors du spill.
Rejouer les consommateurs Volume du parcours et profiler à nouveau les
allocations du régional long et du suivi Volume.

<!-- Scope T180 : parcours de l'octree Volume -->

Cibler `rgn.volume-{construction,queries,precision,validity,resources}`,
`rgn.volume-search-*` et les chemins Volume de préparation et d'exécution
régionales. Vérifier les ID et les boîtes des enfants, la précision aux
extrêmes, les changements de mode d'arrondi, la couverture inconnue et les
refus en cours de visite. Comparer `rgn.native-regional-contracts profile
volume <32|128>` en Release avec budgets et sorties identiques.

<!-- Scope T180 : mesures des frames du desktop Studio -->

Cibler `rgn.studio-settings`, qui vérifie la sélection et le plafond du
relevé. Exécuter `tools/studio/tests/desktop_smoke.py` avec un dossier
de sortie temporaire neuf. Vérifier les quatre métriques, le nombre
de frames, le mode par défaut et la coexistence avec la capture. Tester
le desktop optimisé sur les scènes Ground, Volume et mixte. Conserver les
résumés de temps uniquement, en distinguant cadence et intervalles CPU.

<!-- Scope T180 : produit des intervalles de collision -->

Cibler `rgn.movement-{numerics,physical,world-pose}` et les bornes des
consommateurs ORCA et force. Le contrat numérique compare les bornes,
les refus et le zéro signé à un oracle à quatre coins. Rejouer les
parcours régionaux Ground et Volume, la collision courbe et les transitions
de couverture. Comparer les pilotes Release appariés avant/après en
alternant l'ordre des deux exécutables sur les mêmes scénarios.

<!-- Scope T180 : projection Java du rapport de plan -->

Cibler `JniPublicPlanContract` (composition, contracts, ownership),
`PartialNavigationContract` (policy, journey, refusals), les consommateurs
Ground, Volume et régionaux du même propriétaire, le transfert et la
compatibilité JNI 120 sous `-Xcheck:jni`. Comparer les rapports lus après
un avancement, une annulation et un transfert effectif, y compris la
couverture du préfixe. Rejouer le pilote `profile-report` hors
instrumentation avec les mêmes états et phases, puis échantillonner les
allocations de projection séparément.

<!-- Scope T179 : trajet partiel explicite -->

Cibler `rgn.{search,dijkstra}-prefix-{selection,availability,resources}`
et `rgn.navigation-partial-{configuration,preparation,coverage,refusals}`.
Vérifier la priorité du but complet, le départage exact, le maintien validé
et observé, le résultat sous couverture incomplète, puis les refus de quota,
de révision et de réentrance. Rejouer les chemins exacts, les préparations
réparées et les objectifs de corridor qui partagent le même assembleur.

Pour les données manquantes, ajouter
`rgn.{search,dijkstra}-prefix-coverage-gap` et
`rgn.navigation-partial-{coverage-gap,volume-coverage,frames}`.
Exercer le rejet atomique des arcs d'une expansion incomplète, le trajet
complet sur une branche couverte, le but Volume absent ou bloqué, et
la projection du but dans un repère mixte oblique.

Pour la reprise observée, cibler `rgn.navigation-partial-resume` et
`rgn.navigation-partial-resume-refusals`. Rejouer le maintien jusqu'au reçu
final, publier une nouvelle révision, ouvrir avec un connecteur puis
confirmer l'arrivée initialement impossible. Vérifier les refus avant
observation, de révision, de modification du but, de budget et de réemploi
d'autorité. `rgn.navigation-partial-frames` couvre également la reprise sur
ancrage Volume local et le refus d'un repère qui déplacerait le but.
Rejouer les tests directs d'exécution, de séquence et de reprise existante.

Pour JNI 119, cibler `:rgn-java-bindings:testPartialNavigationPolicyJava`,
`testPartialNavigationJourneyJava` et `testPartialNavigationRefusalsJava`.
Exercer la sélection de politique et la propriété du modèle capturé, le
maintien observé en Volume suivi d'une nouvelle couverture, puis les
refus de budget et d'observation. Rejouer
`testStopRestart{Proof,Ownership,Journeys,Resources,Epochs}Java`,
`testSectionRequestJava`, `testSourceComposition{Frames,RankedJourney}Java`
et `testJniCompatibilityJava` sous `-Xcheck:jni`.
Exercer aussi `testJniRawQuery{Composition,Resources,Failures}Java`
pour les projections de recherche régénérées.

Pour Studio, cibler `rgn.studio-journey-partial-{ground,volume,mixed,mixed-air,refusals}`.
Exercer les ordres de l'interface avant et après le reçu, l'arrêt sur support
ou en vol, la publication d'un nouveau Volume, le but initial malgré une
édition de destination, les refus de support, de modèle et de crédit.
Rejouer les trajets ordinaires, le classement, le corridor et les éditions
qui partagent `SceneJourney`. Construire `rgn.studio` pour l'interface.

Pour les mesures U28, exécuter `rgn.navigation-contracts profile-partial`
avec `disabled`, `exact` et `missing-data`, de 16 à 256 états, puis
`rgn.studio-journey profile-partial-frames` avec `disabled` et `missing-data`.
Utiliser `rgn.PartialNavigationContract <bibliothèque JNI> profile-report 21`
pour isoler la projection Java. Garder les timings Release hors
instrumentation et profiler séparément. Les commandes et compteurs sont
dans la [preuve U28](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#partial-navigation-scale).

<!-- Scope T178 : classement de destinations canoniques -->

Cibler `rgn.destination-ranking-{routes,exact,refusals}` et
`rgn.movement-graph-destination-ranking`. Comparer arcs orientés, coûts nuls,
égalité après arrondi, coûts applicatifs, classification des cibles et refus
atomiques sous quotas. En Ground et Volume, comparer chaque coût à Dijkstra
sur la même géométrie et inclure un obstacle qui rend la destination inaccessible.
Les tests physiques journalisent expansions, crédits et pic PMR par stratégie.
Rejouer les régressions directes `rgn.{search,dijkstra}-{paths,identities,resources,invalidation,composition}`,
`rgn.incremental-destination-{routes,resources}` et `rgn.movement-graph-flow-field`.

Pour les positions du DSL C++, cibler `rgn.navigation-destination-{ground,volume,frames,resources}`.
Vérifier un trajet passant par un autre candidat, la couverture Volume,
les repères mixtes, le transfert unique de source et le refus après
changement de révision. Rejouer `rgn.navigation-source-*` et
`rgn.volume-search-*` pour la composition et les ancrages existants.

Pour l'index Volume, cibler `rgn.volume-search-port-index` et
`rgn.volume-movement-ports-{values,incidence,routes,resources,epochs}`.
Vérifier les identifiants opaques, les doublons, les limites exactes,
les refus de publication et l'égalité des arcs dans les deux sens.
Le pilote Release `rgn.movement-graph-contracts profile-volume-ranking
<clustered|spread> <cibles> <répétitions>` compare les coûts indépendants
sur la même source. Mesurer avec 8, 32 et 64 cibles. La sortie standard
inclut les microsecondes, les crédits, les expansions, le pic PMR et
les allocations par méthode puis les octets retenus par la source.

Pour U27 en Java, cibler
`:rgn-java-bindings:testSourceCompositionRanked{Journey,Ownership,Resources,Callbacks}Java`
et rejouer `:rgn-java-bindings:testSourceCompositionFramesJava`,
`:rgn-java-bindings:testJniPublicAgentRequestOwnershipJava` et
`:rgn-java-bindings:testJniCompatibilityJava`. Vérifier le résultat immuable
et l'ordre natif, le transfert du plan et du budget malgré la fermeture des
poignées, les refus d'entrée, de PMR et de publication, la cause hôte et
la réentrance. Rejouer le tampon de 1 024 lignes sous `-Xcheck:jni`.

Pour le consommateur Studio, cibler `rgn.studio-journey-rank-{ground,volume,mixed,resources}`.
Comparer le coût de trajet et le coût terminal, suivre le trajet sélectionné,
vérifier les repères déplacés, les refus de crédit et l'invalidation après
édition. Rejouer les trajets ordinaires, mixtes, et les contrôles de corridor
qui emploient la même préparation. Construire `rgn.studio` pour le panneau.

<!-- Scope T177 : inspection des franchissements -->

Cibler `rgn.planar-movement-{links-geometry,links-stop,links-limits,route,plane}`.
Comparer les offres échantillonnées, les arcs admis et le refus sur le
balayage d'un obstacle. Vérifier l'arrêt et la révision sous crédit cumulé.
Cibler aussi `rgn.studio-journey-{links,controls,journeys}` pour la
demande explicite, l'affichage des mesures et les trajets usuels.

Pour les préférences, cibler `rgn.navigation-{route-modes,route-custom,route-refusals,route-smoothing,route-incremental,validity,configuration}`.
Comparer le temps et la marge des deux corridors, le compromis configuré,
le score hôte et le coût de la séquence. Exercer les refus avant publication,
la conservation du corridor après lissage et le score de la session LPA*.

Pour la projection Java des modes intégrés, cibler
`:rgn-java-bindings:testProfileCompositionJava`,
`:rgn-java-bindings:testSectionRequestJava` et
`:rgn-java-bindings:testJniCompatibilityJava`. Vérifier l'héritage commun et
profil, la demande autorisée, la collision de sections, les valeurs refusées
et l'ouverture physique avec et sans la capacité de dégagement.
Le même contrat de composition compare les trajets physiques en mode rapide
et en mode dégagement avec un hôte Java. Il vérifie l'expiration de la vue,
les données manquantes, la dépense du crédit natif et la cause d'une exception
d'hôte. `:rgn-java-bindings:testProfileRequestJava` couvre directement les
mondes de planning et d'exécution réutilisés par ce raccord.
Pour le score personnalisé, vérifier dans `testProfileCompositionJava`
l'héritage et l'autorisation du remplacement, l'identité du scorer dans
la réparation, le trajet après fermeture des profils, la borne des
contrôles du callback et les refus de score, de budget et d'exception.
Sous Windows, ajouter le dossier du compilateur MinGW configuré au PATH
de la commande pour compiler la sonde C de compatibilité.
La [référence Release](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#référence-locale-avant-la-projection-du-corridor)
conserve le pilote et les compteurs avant la projection.

Pour la mesure et le sélecteur Studio, cibler
`rgn.studio-journey-{corridor-geometry,corridor-journeys,corridor-edit,links,journeys,compound-body}`.
Comparer la borne de séparation, le quota d'obstacles, les trois
objectifs exécutés sur sol ou en vol et la publication atomique d'une
préférence. Construire aussi `rgn.studio` pour vérifier le consommateur UI.

En Release, le pilote opté `rgn.navigation-contracts profile-corridor
<model|fastest|clearance> <sections> <répétitions>` compare les mêmes
choix physiques répétés au sein d'un graphe de taille croissante. Les
modes `model` et `fastest` doivent produire le même trajet. Vérifier la
durée et le score de chaque préparation avant de relever les mesures.

Pour isoler le passage JNI, le pilote opté `rgn.ProfileCompositionContract`
accepte `<bibliothèque Release> profile-corridor <échauffement> <séries>
<plans par série>`. Comparer toutes les phases et les deux scores de durée.
Pour la réutilisation des métadonnées, vérifier les publications révisées
avec `SectionRequestContract` et `GroundSessionContract`. Rejouer aussi
`TrajectoryContract` (`boundaries`, `resources`, `consumers`) et
`JniSmoothingContract ownership` avec `-Xcheck:jni`.
La mesure de frame Studio utilise `rgn.studio-journey profile-corridor-frames
<model|clearance> <paires>` et les ordres normaux de planning puis lecture.

<!-- Scope T176 P01 : goulet et coordination régionale -->

Cibler `rgn.corridor-{pass,denied,handoff,resources}` et
`rgn.coordination-schedule-corridor` pour le choix des créneaux,
l'échange sous séparation et le refus lorsque le refuge est absent. Dans Studio, cibler
`rgn.studio-force-regional-{joint-course-scale-ground,joint-course-scale-conflict,external-course}`.
Relever les arrivées, les refus avant effet, la séparation et les
reçus, ainsi que les pics mémoire et crédits par propriétaire.
Réutiliser les plafonds des bancs et les exécutables ciblés.

<!-- Scope T176 P02–P03 : attente, résidence et paquet Java -->

Dans le même binaire Studio, cibler `passage-order`, `joint-course-partial`
et `joint-course-long-{ground,volume,ground-work-limit}`. Vérifier les deux
ordres d'attente, les sous-groupes, la résidence à 8 et 32 passages et
l'arrêt au repos sous plafond. Depuis le paquet Java installé, cibler
`testJniCoordinationReplayConsumersPackage`, `testJniCoordinationReplayResourcesPackage`,
`testJniGroupStartContractsPackage`, `testJniGroupStopConsumersPackage` et
`testJniHostNeighborContractsPackage`.

<!-- Scope T176 P04 : admission commune sur un plan 2D -->

Cibler `rgn.planar-movement-{crossing-ordered,crossing-conflict,crossing-resources,route,plane}`.
Le croisement exerce la séparation continue, l'attente sous une horloge
commune, les reçus par corps et le refus sans effet à crédit nul. Les
contrats voisins `rgn.planar-movement-dimensions` et
`rgn.steering-execution-planar-{avoidance,endpoint}` restent les témoins
du gabarit et de la projection de vitesse déjà ciblés.

<!-- Scope T175 P03 : composition passive et compatibilités d'axes -->

Cibler les cinq catégories `rgn.steering-recipe-{axes,ownership,validity,resources,composition}`.
Cibler aussi `rgn.steering-axes-{linear-base,plane-composition,normal-velocity-composition,coast-composition,speed-limit-composition}`
et `rgn.steering-execution-{coast-realization,coast-contracts,coast-coverage,speed-limit-realization}`.
Vérifier la roue libre orientée et le plafond terminal, le refus statique
avant validation des corrections incompatibles, la décision dynamique
des extensions et les refus de capacité ou de collision à l'admission.
Rejouer `testSteeringRecipeJava`, `testSteeringCompositionJava` et
`testJniSteeringExecutionConsumersJava`.

<!-- Scope T175 P02 : garde de distance du steering -->

Cibler `rgn.steering-program-{distance,distance-refusals,distance-resources,query-order,query-validity}`.
Vérifier la borne inclusive, la validation de la distance et de l'époque,
le calcul paresseux, les crédits et l'acquisition unique. Réutiliser les
arbres noyau configurés.
Pour la transition physique, cibler
`rgn.steering-execution-{distance-ground,distance-volume,distance-stale,owned-program,continuation-refusals}`.
Relever le changement de branche au reçu, la même autorité, la vitesse
relative et l'arrêt après péremption avant résolution physique.
Pour la façade Java, cibler `testSteeringProgramJava`,
`testSteeringProgramPhaseJava` et `testSteeringCompositionJava` avec JNI,
puis le contrat `rgn.java-jni-exports`.
Vérifier la recopie de la borne, la sélection autonome et les refus avant
callback, ainsi que le passage au second mouvement sous le même propriétaire.

<!-- Scope T175 P01 : contrats des recettes de steering -->

Cibler `rgn.steering-recipe-{axes,ownership,validity,resources,composition}`
dans les arbres noyau existants. Vérifier le mélange des axes, les emprunts
de données, les refus de paramètres, les plafonds et la composition imbriquée.
Rapprocher les résultats des preuves du [catalogue](steering_coverage.csv)
avant d'élargir aux parcours physiques de la famille concernée.
Pour le témoin PURSUE documenté, cibler `rgn.steering-realization-`
avec les catégories `realization`, `composition`, `refusals`, `authority`
et `resources`. Comparer les distances, inversions et limites observées
avec le corpus de forces existant avant de modifier la poursuite.

<!-- Scope T174 P03 : capacités physiques des jonctions dans Studio -->

Cibler `rgn.studio-yaw-journey-{ground,volume,refusals}` ainsi que
`rgn.studio-mixed-{journeys,refusals}` dans les arbres Studio existants.
Relever la validation de la pose, la libération après reçu et les refus
des profils ou transitions hors capacité physique.
Cibler aussi la sélection P01 du noyau. Le trajet oblique avec pose hôte
vérifie son identité aux deux ports et le refus du balayage sous obstacle.

<!-- Scope T174 P02 : corps tournant autour d'un axe oblique -->

Cibler `rgn.steering-execution-relative-pose-{ground,volume,refusals}` et
`rgn.steering-execution-attitude-{align,match}` avec l'exécutable existant.
Comparer l'attitude et la position obtenues, le refus d'un contact intérieur
avec des extrémités libres et le reçu final du parcours dégagé.

<!-- Scope T174 P01 : repères et transitions dimensionnelles -->

Cibler `rgn.planar-movement-dimensions`, `rgn.planar-movement-frame`,
`rgn.ground-levels-frame`, `rgn.ground-levels-relief` et
`rgn.joined-movement-noncardinal` dans les arbres noyau existants. Vérifier
les comparaisons de corps, les observations sur relief et les reçus aux ports.
Relier la sélection à la matrice T148 avant d'ajouter un nouveau témoin.
Pour le repère Volume oblique, cibler aussi `rgn.joined-movement-noncardinal-errors`,
`rgn.joined-movement-rotated`, `rgn.joined-movement-regional-noncardinal` et
`rgn.navigation-source-frames`. Vérifier les deux ports après reçus, l'arrivée
libérée et le refus sur obstacle dans le repère oblique, sans augmenter les limites.

<!-- Scope T173 P04 : qualification de la composition des propriétaires -->

Cibler les cinq cas `rgn.navigation-agent-{composition,ownership,validity,resources,execution}`
dans les arbres noyau existants. Relier cette sélection aux preuves des
providers, du planning, de la préparation physique et de l'autorité observée.

<!-- Scope T173 P03 : validation des politiques de phase -->

Cibler les cinq cas `rgn.phase-policy-{composition,barriers,authority,resources,integration}`
dans les arbres noyau existants. Vérifier les requêtes de trajectoire et les
refus mémorisés avant la politique, les crédits et l'absence de commande.
Rejouer aussi `rgn.steering-execution-standalone-continuation` et
`rgn.steering-execution-direct-avoidance-permit` pour les suites de validation
orientées, avec et sans évitement.

<!-- Scope T173 P02 : frontière des extensions de mouvement -->

Dans les arbres noyau Windows et Linux existants, cibler
`rgn.movement-extensions`, `rgn.movement-physical`, `rgn.movement-validity`,
`rgn.movement-resources` et `rgn.movement-world-pose`. Utiliser
`rgn.movement-contracts` et vérifier le modèle hôte, la révision du monde,
les ressources cumulées et les validations du corps.
Dans `validity`, faire avancer la révision pendant la lecture de la gravité.
Vérifier la prédiction et la validation évitées, le statut et le travail consommé.
Rejouer `rgn.navigation-session-stop-connector` comme consommateur direct
de la préparation physique, avec le noyau relinké.

<!-- Scope T173 P01 : reprise physique et autorité de session -->

Pour le connecteur après arrêt, exécuter `rgn.navigation-session-stop-connector`,
`rgn.navigation-session-stop-reopened`, `rgn.navigation-session-stop-refresh`,
`rgn.navigation-session-mobile-authority` et `rgn.navigation-restart-epochs`.
Le témoin hôte de `stop-connector` publie une révision pendant la résolution
de l'état, la description du connecteur ou sa validation. Vérifier les rappels
évités, l'épisode conservé, la preuve d'arrêt et le travail effectivement visité.

Dans les arbres noyau Windows et Linux, cibler uniquement les CTests
`rgn.navigation-agent-execution`, `rgn.navigation-session-mobile-authority`,
`rgn.navigation-session-mobile-resources`, `rgn.navigation-session-stop-refresh`
et `rgn.navigation-restart-epochs`. Réutiliser `rgn.navigation-session-contracts`
s'il est déjà à jour. Exiger cinq cas présents et vérifier les reçus, les
refus avant effet, les crédits et l'admission après une révision.

<!-- Scope T172 P46 : registre de recherche du calendrier installé -->

Cibler `testJniCoordinationScheduleCompositionPackage` sous Linux. Ce cas
sélectionne une factory hôte, retient son registre tant que la requête vit,
puis lit les créneaux après sa fermeture.

<!-- Scope T172 P46 : en-têtes JNI après un retrait de classe -->

Exercer `publishJniHeaders` avec un ancien en-tête présent dans l'arbre
du compilateur et son dossier publié. Vérifier sa disparition des deux
inventaires, les dates des en-têtes identiques et `rgn.java-jni-exports`.
Rejouer la compatibilité et un consommateur du paquet sur le build courant.

<!-- Scope T172 P46 : qualification des paquets après le lot recherche -->

Rejouer le périmètre `bindings` avec les arbres existants. Pendant la
compilation Java sous Linux, les commandes natives Windows de ce périmètre
peuvent vérifier séparément les exports, l'autorité C++ et les consommateurs
Rust des paquets C d'exécution et de session. Les commandes Gradle Java
s'exécutent par plateforme en séquence avec les caches existants.

<!-- Scope T172 P46 : résultats de recherche et d'états Java sous quota -->

Cibler les catégories `ResourcesPackage` de `testJniRawQuery`,
`testJniSearchFactories` et `testJniIncrementalFactories` ainsi que
`testJniRawQueryFailuresJava` et `testJniSearchFactoriesFailuresJava`.
Vérifier la réponse absente
après refus de travail ou de scratch, l'erreur de contrat sous quota
disponible, l'absence de chemin et le retrait des états et de leurs prêts.
Le périmètre `bindings` sélectionne les trois témoins installés.

<!-- Scope T172 P46 : lissage direct et contrôle des créneaux sous quota -->

Cibler `testVolumeHostSmoothingPackage`, `testJniSmoothingResourcesJava`,
`testJniSmoothingContractsJava`, `testJniCoordinationScheduleResourcesPackage`
et `testJniCoordinationScheduleOwnershipPackage`. Vérifier le refus sur
retour absent, les causes hôtes et l'expiration des prêts, ainsi que la
révision de lissage et l'absence de créneau sélectionné après refus.
Le périmètre `bindings` sélectionne le lissage Volume et les ressources du calendrier.

<!-- Scope T172 P46 : acquisitions de steering et contingence sous quota -->

Cibler `testJniChoiceCompositionResourcesPackage`,
`testJniSteeringExecutionResourcesPackage`, `testJniSteeringExecutionContractsJava`,
`testJniCoordinatedResourcesPackage` et `testJniContingencyResourcesPackage`.
Vérifier le résultat absent après refus de crédits, de recette ou de scratch,
la cause réellement levée par l'hôte et l'absence de préférence, de nouvelle
autorité ou de commande de déplacement après refus.
Le périmètre `bindings` sélectionne les trois témoins qui reproduisent le défaut.

<!-- Scope T172 P46 : refus du modèle, de la trajectoire et du monde de mouvement -->

Cibler `testPreparedMovement{Resources,Contracts,Ownership}Package`,
`testTrajectoryResourcesPackage` et `testJniFollowingResourcesPackage`.
Exercer le résultat absent après refus du travail ou du scratch en prédiction,
échantillonnage, enveloppe, validation et observation. Vérifier les causes
hôtes, les prêts expirés et l'absence de candidat ou d'avance après refus.
Le périmètre `bindings` sélectionne la préparation et le suivi installés.

<!-- Scope T172 P46 : résultats de lissage, de suivi et d'échantillonnage Ground -->

Cibler `testSmoothingRegistry{Contracts,Resources}Package`,
`testJniFollowingResourcesPackage`, `testJniGroundConsumersPackage` et
`testJniCompositionResourcesPackage`. Exercer un retour nul après refus
du scope, la conservation de la cause hôte, le retrait du prêt et la
non-publication du plan, de sa révision lissée ou d'une commande.
Les trois témoins qui reproduisent le défaut sont sélectionnés par le
périmètre `bindings`.

<!-- Scope T172 P46 : ordre des refus des rappels de préparation et de steering -->

Cibler `testGenericPreparation{Resources,Contracts}Package`,
`testSteeringRegistry{Resources,Contracts}Package` et
`testSteeringPhaseRegistryResourcesPackage`. Exercer lecture d'extrémité,
calcul et validation du steering, refus de travail ou scratch avant
lecture du retour, conservation de l'exception hôte et absence de
plan ou préférence sous refus.

<!-- Scope T172 P46 : ordre des refus des rappels MovementSource -->

Cibler `testMovementSource{Resources,Contracts,Publication}Package` et
`testJniRegionalPlan{Consumers,Resources}Package`. Exercer les refus
travail par état, énumération et description, le scratch, la cause
hôte et la nouvelle demande explicite. Rejouer la publication réparable
et les sources profilées installées.
Le cas `MovementSourceResources` rejoint le périmètre commun `bindings`.

<!-- Scope T172 P46 : ordre des refus des fournisseurs Ground et Volume -->

Cibler `testJniComposition{Resources,Consumers}Package`,
`testVolumeProvider{Resources,Contracts}Package` et
`testJniRegionalPlanResourcesPackage`. Vérifier le refus de ressources
face à un résultat nul, la préservation des véritables causes hôtes,
l'expiration des prêts et la reprise lors d'une nouvelle requête.
Le périmètre `bindings` sélectionne les cas `Resources` des deux familles.

<!-- Scope T172 P46 : causes de refus lors de l'acquisition régionale -->

Cibler `testJniRegionalPlan{Contracts,Ownership,Resources,Consumers}Package`
et `testJniCompatibilityJava`. Exercer le retour invalide après refus de
travail ou scratch, le refus scratch non intercepté, la cause réelle hôte,
le retrait des prêts et de la résidence, puis les acquisitions valides.

<!-- Scope T172 P46 : domaine et durée de vie des sources régionales installées -->

Cibler `testJniRegionalPlan{Contracts,Ownership,Resources,Consumers}Package`.
Vérifier le domaine fixe avant acquisition, le contrat de profil réparable
après fermeture du profil source, le refus d'une seconde région incompatible
et la libération du premier chargement et des emprunts. Les cibles
`Resources` et `Consumers` rejoignent le périmètre `bindings` sur les deux OS.

<!-- Scope T172 P46 : témoins installés du DSL et des familles avancées -->

Cibler `testMovementRequestPackage`, `testProfileCompositionPackage`,
`testJniPublicPhaseConsumersPackage`, `testJniCoordinationReplayConsumersPackage`
et `testRegionalRoutePackage`. Vérifier le modèle effectif et ses plafonds,
le builder et la phase publique sur profil, la poursuite physique de phase,
le rejeu sous registre avec reçus, puis la fenêtre et le freinage coordonné.
Contrôler l'isolation du JAR et les exports JNI. Vérifier que le périmètre
`bindings` sélectionne exactement ces témoins sur chaque plateforme hôte.

<!-- Scope T172 P46 : sorties disjointes des copies de session C -->

Réutiliser le paquet C installé et le banc `rgn_session_rust`. Cibler
`path_copy`, `path_copy_work`, `mixed` et `layout`, et le contrôle des
exports C. Vérifier le recouvrement avant rapport, copie ou débit,
les refus sous capacité et crédits, la provenance du trajet et les ports.
Le périmètre `bindings` inclut ces bancs et les deux cibles Java qui
exercent le tableau vide et la révision des ports après réparation.

<!-- Scope T172 P46 : copie bornée des ports de composition -->

Cibler les bancs JNI `testSourceCompositionRepairJava`,
`testJniSessionCompositionJava`, `testJniPublicSessionCompositionPackage`
et le banc Rust `mixed` du paquet C
existant, avec l'inventaire des exports C/JNI et `test_session_generation.py`.
Vérifier la capacité exacte et courte, les sorties intactes sur refus, la
révision après réparation, les sources sans composition, le rejet de l'alias
des sorties C et le rejet de la dérive de signature du span natif.

<!-- Scope T172 P46 : résolution commune des références de modèle -->

Dans l'arbre natif existant, construire `rgn.movement-selection-contracts`
et cibler `rgn.movement-selection-(resources|ownership)`. Côté Java, lancer
`testStopRestart{Resources,Epochs}Java`, `testJniPublicPhaseConsumersPackage`
et `testMovementRequestPackage`. Vérifier le débit à la longueur, la révision
courante avant prise de référence, les plafonds et l'absence d'effet sous
refus, puis les consommateurs publics de la même sélection résolue.

<!-- Scope T172 P46 : capture du modèle effectif -->

Cibler `testMovementRequestPackage`,
`testJniProfile{Contracts,Resources,Consumers}Java`,
`testJniProfileSetupConsumersJava`, `testJniPublicCatalogueConsumersJava`
et `testJniCompatibilityJava`. Vérifier sélection/révision, refus sous
plafonds, durée de vie et utilisation physique après fermeture du profil,
ainsi que la correspondance des exports JNI installés.

<!-- Scope T172 P46 : lecture par indice et origines des mouvements -->

Cibler `testMovementRequestPackage`, `testJniProfileResourcesJava`,
`testJniPublicMovementRequestCompositionJava`,
`testJniPublicSectionsRequestCompositionJava` et `testJniCompatibilityJava`.
Vérifier les origines de définition, d'objectif et de génération sur
la vue effective, le parcours par indice en planification et réparation,
les plafonds exacts et l'accord avec le catalogue et les phases natives.

<!-- Scope T172 P46 : inspection de la sélection de mouvements résolue -->

Cibler `testMovementRequestPackage`, `testMovementCatalogueResourcesPackage`,
`testJniProfileFacadeConsumersPackage` et `testJniCompatibilityJava`.
Vérifier les valeurs effectives après surcharge, les statuts et les plafonds
exacts du lookup, ainsi que l'accord entre l'entrée inspectée et les phases
physiques. Rejouer la projection du catalogue et la réutilisation des profils.

<!-- Scope T172 P46 : progression du rejeu générée pour C/Rust -->

Réutiliser le noyau et les outils Windows ou Linux déjà présents. Construire
`rgn_replay_rust` dans l'arbre dédié de la plateforme. Cibler l'ouverture
et le règlement des reçus, les prêts d'autorités, les plafonds et les sorties,
ainsi que la génération d'un en-tête C strict et de ses déclarations Rust.
Rejouer `testJniCoordinationReplayConsumersPackage` et comparer Java/Rust
avec `platform-test/bindings-generation/replay/compare.py`.

<!-- Scope T172 P46 : progression à l'ouverture du rejeu Java -->

Cibler `testJniCoordinationReplayCompositionPackage`,
`testJniCoordinationReplayContractsPackage`,
`testJniCoordinationReplayResourcesPackage`,
`testJniCoordinationReplayConsumersPackage` et `testJniCompatibilityJava`.
Vérifier la copie du seul préfixe sous le crédit initial, les refus
d'état, de capacité, de crédit et de mémoire, et conserver le vrai
parcours jusqu'aux reçus après un changement de monde.

<!-- Scope T172 P46 : inspection publique de la population d'évitement -->

Cibler `testJniPopulationContractsPackage`, `testJniPopulationOwnershipPackage`,
`testJniPopulationResourcesPackage`, `testJniPopulationConsumersPackage`
et `testJniCompatibilityJava`. Vérifier les réglages propres à chaque
préparation, la même inspection de source par alias, les lectures sans
dépense, le plafond exact d'un alias public et la survie à la fermeture. Rejouer le suivi et
l'évitement physiques qui consomment la population.

<!-- Scope T172 P46 : correspondance d'une commande et d'un permis Java -->

Cibler `testJniPermitProtectionCompositionPackage`,
`testJniPermitProtectionContractsPackage`, `testJniPermitProtectionOwnershipPackage`,
`testJniPermitProtectionConsumersPackage` et `testJniCompatibilityJava`.
Vérifier la correspondance sur une avance réelle avant le reçu, avant et
après révocation, sans dépenser ni libérer la protection. Rejouer les
refus d'observation, d'autorité, de séquence et de fil, puis le règlement.

<!-- Scope T172 P46 : registre de recherche du calendrier Java -->

Cibler `testJniCoordinationScheduleCompositionPackage`,
`testJniCoordinationScheduleContractsPackage`, `testJniCoordinationScheduleResourcesPackage`,
`testJniCoordinationReplayConsumersPackage` et `testJniCompatibilityJava`.
Vérifier le choix d'une clé personnalisée, la durée de vie du solveur,
le chemin et les refus de copie, les quotas de clé et le rejeu physique
jusqu'aux deux reçus après fermeture du registre.

<!-- Scope T172 P46 : domaines des sources régionales hôtes en Java -->

Cibler `testJniRegionalPlanConsumersPackage`, `testRegionalRoutePackage`,
`testSourceCompositionDomainsJava` et `testJniCompatibilityJava`.
Vérifier les sources Ground et Volume, le refus avant rappel et dépense,
les régions Ground–Volume sous politique combinée et le refus d'une
contradiction sans résidence. Rejouer la source profilée réparable,
les reprises, les quotas et la composition locale avec le lecteur d'enum commun.

<!-- Scope T172 P46 : adoption de la topologie du guide réparable Java -->

Cibler `testJniRegionalPlanConsumersPackage`, `testRegionalRoutePackage`,
`testJniRegionalRouteQueryJava` et `testJniCompatibilityJava`.
Vérifier le coût fixe sous le crédit existant, l'invalidation du chemin,
le retrait d'une exclusion après adoption et la reprise explicite. Rejouer
la reprise combinée et le refus d'adoption sans crédit ou sans révision neuve.

<!-- Scope T172 P46 : freinage régional après révocation sur le paquet Java -->

Cibler `testRegionalRoutePackage`, `testJniGroupStopContractsPackage`,
`testJniGroupStopConsumersPackage` et `testJniPermitProtectionConsumersJava`.
Exercer la révocation en mouvement, la séparation du freinage et du
maintien au même temps, puis le règlement sous les deux reçus.
Vérifier le maintien de la protection après un reçu inconnu ou hors
séquence et la restitution de la dernière fenêtre après confirmation.

<!-- Scope T172 P46 : preuve conjointe et transfert avec pair en maintien -->

Cibler `testRegionalRoutePackage`, `testGroupTraceGeometryPackage`,
`testGroupTraceResourcesPackage`, `testGroupTraceOwnershipPackage`
et `testJniCompatibilityJava`. Vérifier deux autorités réellement
appliquées, le refus d'intersection et de pair périmé avant effet,
les refus de crédits et d'ordre avant les rappels, le maintien au
temps commun et la restitution des fenêtres. Rejouer la preuve de
trace indépendante après ajout de la projection de preuve conjointe.

<!-- Scope T172 P46 : transfert régional coordonné Java -->

Cibler `testRegionalRoutePackage`, `testJniRegionalPlanConsumersPackage`,
`testJniPermitProtectionContractsJava`, `testJniAvoidingExecutionContractsPackage`
et `testJniCompatibilityJava`. Exercer le transfert Ground et Volume,
le plafond de préparation, les deux permis sur la frontière, le
renouvellement, le reçu inconnu, la révocation et l'arrêt observé.
Rejouer les utilisateurs du décodeur commun et le transfert ordinaire.

<!-- Scope T172 P46 : inspection directe d'un port sous profil -->

Cibler `testRegionalRoutePackage`, `testJniRegionalRouteQueryJava`,
`testJniRegionalPlanConsumersPackage` et `testJniCompatibilityJava`.
Exercer les ports sélectionnés Ground et Volume avant chargement, la
lecture déclarative, le refus de clé, révision, durée et mémoire, le
crédit cumulé et le rejet d'un changement de profil sur guide réparable.
Rejouer les chargements, transferts et reprises après inspection.

<!-- Scope T172 P46 : résidence publique du monde régional -->

Cibler `testRegionalRoutePackage`, `testJniRegionalPlanOwnershipPackage`,
`testJniRegionalPlanResourcesPackage` et `testJniRegionalPlanConsumersPackage`.
Exercer deux fenêtres résidentes, leur restitution individuelle, le refus
sous cap agrégé et la lecture confinée pendant et après la vie du monde.
Rejouer les fenêtres réparables et les parcours de 4 et 12 fenêtres.

<!-- Scope T172 P46 : retrait de l'ouverture brute du guide réparable -->

Cibler `testJniRegionalPlanConsumersPackage`, `testRegionalRoutePackage`,
`testJniRegionalRouteQueryJava` et `testJniCompatibilityJava`. Rejouer la
preuve d'exclusion exacte, la reprise et l'arrivée sur le même grant,
les refus contrôle/rapport et le monde retenu depuis la fabrique
publique. Exercer les seuils exacts de plan, fournisseur et rappel,
la limite de charge du plan et la génération des en-têtes JNI.

<!-- Scope T172 P46 : registre public de recherche du guide régional -->

Cibler `testRegionalRoutePackage`, `testJniRegionalRouteQueryJava`,
`testJniRegionalPlanConsumersPackage` et `testJniCompatibilityJava`.
Exercer la sélection nommée en direct et en réparation, son crédit de
clé, les refus avant rappel, la lecture du chemin, la révision suivie
d'une reprise, la séparation du raffinement physique et la fermeture
du registre retenu. Rejouer A*/Dijkstra et la reprise de source profilée.

<!-- Scope T172 P46 : ouverture publique d'un monde régional hôte vivant -->

Cibler `testJniRegionalPlan{Composition,Contracts,Ownership,Resources,Consumers}Package`
et `testRegionalRoutePackage`. Vérifier la lecture de la révision hôte
pendant la préparation, le refus d'une ancienne révision, la reprise avec
le même monde après arrêt, la fermeture avec des dépendances, et le
plafond agrégé nul sans charge retenue. Rejouer les mondes fixes.

<!-- Scope T172 P46 : lecture publique du chemin régional par pages -->

Cibler `testRegionalRoutePackage` et `testJniRegionalRouteQueryJava`.
Vérifier les pages A* et Dijkstra, le refus avant résultat, la fin vide,
l'offset hors plage, le plafond de copie et la révocation lors d'une
nouvelle révision. La première page débite la matérialisation et les
pages suivantes ne débitent que les lignes copiées. La copie intégrale
rejoue le même contrat. Rejouer le consommateur de reprise régionale.

<!-- Scope T172 P46 : reprise avec un port et un connecteur profilés -->

Cibler `testJniRegionalPlanConsumersPackage` et `testRegionalRoutePackage`.
Rejouer les départs de source hôte en direct et sur guide réparable, avec
un port et un connecteur référencés. Exercer le refus des révisions et
durées invalides, le budget de résolution du connecteur, le crédit cumulé
et la réutilisation du monde à sa nouvelle révision. Vérifier en séquence
le connecteur, la transition de source et le port, puis l'arrivée au but.

<!-- Scope T172 P46 : source régionale sous sélection de mouvements -->

Cibler les cinq catégories de `JniRegionalPlan`, `testRegionalRoutePackage`,
les contrats de source locale ressources/ownership et la compatibilité JNI.
Exercer une source sous sélection explicite avec guide direct et réparable,
le refus d'un fournisseur
ordinaire, les clés absentes, les modèles périmés, les durées et distances
hors limites, ainsi que la réutilisation de la source lors du pilotage.
Vérifier que les plafonds du guide et du monde restent en vigueur.

<!-- Scope T172 P46 : reprise régionale avec un MovementSource hôte -->

Sur `testJniRegionalPlanConsumersPackage`, exercer le départ direct et
réparable avec une source hôte. Vérifier les refus avant rappel sur arrêt
non confirmé, mauvais ancrage ou but, monde révisé sans connecteur et
crédit partagé épuisé. Après un arrêt hors ancre, vérifier le connecteur
sur la pose observée, le maintien du but et l'arrivée sous l'autorité
suivante. Rejouer les quatre autres catégories régionales, le parcours
`testRegionalRoutePackage` et la garde de compatibilité. Contrôler les exports.

<!-- Scope T172 P46 : retrait de l'ouverture régionale locale de banc -->

Cibler les cinq catégories de `JniRegionalPlan`, le parcours
`testRegionalRoutePackage`, les catégories ressources/ownership de source
locale `testJniMovementSource{Resources,Ownership}Java`, la garde de
compatibilité et l'inventaire JNI. Les fenêtres publiques doivent préserver
le refus numérique avant chargement, la mutation du monde, le refus
physique, les rappels expirés, le confinement et les quotas. Le banc
réparable exerce le contrôle exact du fournisseur et vérifie que le
chargement ne démarre pas sous un crédit épuisé. Régénérer et vérifier
les projections de contrôle après retrait des valeurs du banc.

<!-- Scope T172 P46 : transferts de fenêtres avec MovementSource public -->

Sur `testJniRegionalPlan{Composition,Contracts,Consumers}Package`, transférer
quatre et douze fenêtres `refineSource`, vérifier le refus à un octet de
moins, les reçus inconnus, le renouvellement depuis la pose observée,
l'arrivée et la restitution du quota. Rejouer le rejet entre deux mondes
de même révision et la préparation d'un port qui saute une région.
Cibler les consommateurs JNI de session et de steering qui refusent
l'adoption de la fenêtre, `testJniPublicPlan{Contracts,Consumers}Java`
pour l'annulation et le transfert publics, et `testRegionalRoutePackage`.
Rejouer aussi `testJniRegionalPlan{Ownership,Resources}Package` avec
le catalogue de fixture partagé.

<!-- Scope T172 P46 : fournisseur MovementSource pour une fenêtre régionale publique -->

Cibler `testJniRegionalPlan{Composition,Contracts,Ownership,Resources,Consumers}Package`,
`testRegionalRoutePackage`, la garde de révision et l'inventaire des exports.
Vérifier un départ, une traversée et un arrêt issus de la source hôte, avec
le catalogue partagé et la libération des prêts du rappel. Exercer le refus
de transfert avant rappel, le dépassement de scratch et de travail, la
révision étrangère et le refus d'un profil exigeant ses propres mouvements.
Rejouer `testMovementSourceOwnershipPackage` et
`testMovementCatalogueOwnershipPackage` pour les captures hors guide.

<!-- Scope T172 P46 : quota agrégé public du monde régional -->

Cibler `testRegionalRoutePackage`, les tests régionaux JNI de ressources
et de consommateurs, et la garde de compatibilité. Ouvrir un monde avec
un plafond explicite, vérifier qu'une fenêtre tient seule et qu'une autre
est refusée tant que la première occupe le quota. Exercer l'arrêt et la
libération du monde, puis le chargement suivant sous le même plafond.
Rejouer les transferts déclarés, Ground et Volume sur un monde borné.

<!-- Scope T172 P46 : retrait de la copie dédiée du guide régional -->

Cibler `testJniRegionalPlan{Composition,Contracts,Ownership,Resources,Consumers}Package`,
`testRegionalRoutePackage`, la garde de révision et l'inventaire d'exports JNI.
Vérifier l'identité de l'hôte capturé, les identifiants complets, le refus
avant chargement et l'arrêt confirmé après fermeture du guide public.
Rejouer `rgn.native-regional-{route-search-owner,route-refusals,resources}` pour
le plafond exact et moins un octet, le cache partagé, le travail et le scratch.
Vérifier la génération des contrôles après retrait de la projection du lien brut
et rejouer `testJniRawQuery{Composition,Ownership,Resources}Java`.

<!-- Scope T172 P46 : retrait de l'ouverture régionale brute sur guide vivant -->

Cibler `testJniRegionalPlan{Composition,Contracts,Ownership,Resources,Consumers}Package`,
`testRegionalRoutePackage`, `testJniCompatibilityJava` et l'inventaire JNI.
Dans le parcours sur guide vivant, vérifier les compteurs de travail à la
première fenêtre et à la suivante, le crédit physique nul avant rappel, la
révision périmée, le transfert sous la même autorité et l'arrêt observé après
fermeture du guide. Garder les seuils de contrôle du fournisseur et le crédit
déjà consommé dans le contrat brut qui utilise le même préparateur.

<!-- Scope T172 P46 : emprunt du guide vivant et coût de matérialisation public -->

Dans `testRegionalRoutePackage`, exercer le refus avant résolution, tenter
de fermer ou réviser le guide depuis le rappel de chargement, puis comparer
le débit de la première fenêtre et celui d'une fenêtre suivante. Conserver
la mesure séparée du plafond de transfert. Rejouer également le consommateur
`testJniRegionalPlanConsumersPackage` pour la source brute et son transfert.

<!-- Scope T172 P46 : consolidation des fenêtres régionales déclarées et géométriques -->

Exercer les fenêtres publiques avec plafond exact et un octet de moins,
révisions périmées, listes hôtes effacées, dépassement de crédit, exceptions
et fermeture du guide. Mesurer les coordonnées et poses Ground, Volume et
mixtes après placement. Rejouer les cinq catégories de `JniRegionalPlan`
sur le paquet installé, `testRegionalRoutePackage`, la compatibilité de
chargement et l'inventaire d'exports JNI. Les sources brutes gardent leurs
tests d'emprunt, de transferts et de ressources.

<!-- Scope T172 P46 : ouvertures de profil et retrait des raccourcis JNI de reprise -->

Exercer le profil publié Ground, Volume et mixte, les refus avant rappel,
les quotas, la fermeture des captures et le suivi orienté. Rejouer
`testJniProfileFacade{Composition,Contracts,Ownership,Resources,Consumers}Package`
et les consommations publiques orientées mixtes et Volume. Les tâches
`testSearchLayerPublicationPackage` et `testRepairLayerPublicationPackage`
exercent les factories personnalisées via le contexte capturé. Rejouer
la reprise déclarée et géométrique du banc par `refinePhysical`, avec
le but d'origine, le refus précoce et les contrôles physiques préservés.
Rejouer `testRegionalRoutePackage`, les contrats et ressources du banc
régional JNI, l'inventaire d'exports et la garde de révision JNI.

<!-- Scope T172 P46 : déclaration commune de réparation dans ProfileRouting -->

Rejouer `testRepairLayer{Composition,Contracts,Resources,Ownership,Publication}Package`
et `testProfileCompositionPackage`. Exercer la déclaration commune typée et
littérale depuis la sous-chaîne, son remplacement via le builder parent,
les limites exactes de clés et les surcharges du profil et de la demande.
Les consommateurs doivent conserver le diagnostic natif et ouvrir une vraie
session avec la stratégie sélectionnée.

<!-- Scope T172 P46 : audit du terminal fluide AgentPlanRequest -->

Comparer les méthodes de la demande C++ et de la façade Java, puis rejouer
`testProfileRecovery{Values,Ownership,Journeys,Resources,Epochs}Package`.
Vérifier le choix du profil, les mondes et domaines des extrémités, l'ouverture
de plans et sessions, la reprise et les refus sous quotas. L'audit vise la
demande créée par le contexte ; les fabriques de profil sont examinées à part.

<!-- Scope T172 P46 : reprise après arrêt sur le guide réparable Java -->

Exercer le premier ancrage, le but et le monde du guide réparable après un
arrêt confirmé. Vérifier le crédit cumulatif, le refus avant chargement,
les fournisseurs Ground/Volume et l'arrivée observée sous la nouvelle
autorité. Rejouer la reprise directe et les contrats Java du guide réparable,
les cas régionaux C++ de reprise et l'inventaire/compatibilité JNI.

<!-- Scope T172 P46 : raccord régional par catalogue après arrêt -->

Rejouer le paquet régional Java Ground et Volume et la reprise depuis un arrêt
confirmé. Vérifier clé et révision, durée de la sélection, limites de transfert
et de préparation, refus physique et arrivée réelle sous une nouvelle autorité.
Vérifier les régressions directes C++ de fenêtre, de catalogue et d'arrêt, puis
la compatibilité et l'inventaire des exports JNI.

<!-- Scope T172 P46 : génération des terminaux C de commande et d'interruption -->

Comparer l'en-tête et les exports du paquet C avant et après génération. Dans
le banc `test_session_generation.py`, refuser la dérive de l'emprunt constant
et du contrat `noexcept`, puis vérifier la disparition des symboles désélectionnés
dans les déclarations C, dans le raccord généré et dans les déclarations Rust.
Réinstaller le paquet existant et rejouer les scénarios Rust `repair`,
`ownership`, `cancel_planning`, `stopped_departure` et `layout`.

<!-- Scope T172 P46 : clés des mouvements régionaux Java -->

Exercer les références de modèle résolues depuis le profil dans les régions et
les ports. Vérifier les refus par clé, révision et quota, le parcours direct
multifenêtre et le raffinement réparable. Rejouer les déclarations historiques,
les contrôles des régions natives et l'inventaire des exports JNI.

<!-- Scope T172 P46 : sélection de catalogue des fenêtres C++ -->

Vérifier les sources Ground et Volume ouvertes à partir du profil, le refus
des fournisseurs historiques et des ports d'un autre modèle ou d'une durée
hors sélection. Vérifier la provenance sur le transfert et la conservation
du trajet réparable. Rejouer les contrats régionaux C++ et le paquet Java
régional, dont le refus de sa projection déclarée avec un catalogue.
Rejouer les transactions et l'autorité du lissage C++ et le contrat Java
de spline naturelle.

<!-- Scope T172 P46 : sélection du registre de recherche régional -->

Vérifier le choix du registre statique pour les fenêtres directes et réparables,
la séparation avec la recherche du trajet global, et le refus d'une clé absente
avant la résolution du trajet ou le chargement de géométrie. Exercer la fermeture
du registre pendant une capture, la libération de cette capture avec la requête,
et le parcours Ground/Volume avec le registre intégré. Rejouer les contrats
régionaux ciblés du noyau, la compatibilité et l'inventaire d'exports JNI.

<!-- Scope T172 P46 : génération des rapports de session C -->

Exécuter `python -B tools/bindings/test_session_generation.py --generated <arbre C>/generated`
avec Clang 22, bindgen et rustc. Le test change la largeur d'`advance` dans
une copie de la déclaration native et vérifie sa propagation vers le header C,
son raccord compilé et Rust.
Vérifier le refus d'une méthode native retirée tant qu'elle est sélectionnée,
puis le retrait des sorties et de l'export après désélection. Comparer
l'empreinte et les exports du paquet normal. Réinstaller le paquet C existant
et rejouer `repair`, `ownership`, `stopped_departure`,
`host_model_engagement`, `host_model_retarget_arrival` et `layout` en Rust.

<!-- Scope T172 P46 : domaines des fenêtres régionales -->

Vérifier les filtres Ground/Volume sur les deux régions d'une fenêtre,
le refus des sources sans domaine sous filtre, la remise des ressources
en cas de refus et le contrôle de la politique lors d'un transfert.
Rejouer le paquet Java régional et la réparation typée jusqu'à l'arrivée
sous la même autorité. Rejouer les cas natifs `domain-policies`,
`routed-ground`, `routed-volume` et `repair-revisions`.
Vérifier les exports JNI du paquet.

<!-- Scope T172 P46 : profil commun dans le raffinement régional -->

Rejouer le paquet régional Java, les limites du profil et de la fenêtre,
le refus d'un domaine filtré avant consultation du trajet et la capture
immuable utilisée après fermeture du profil Java. Rejouer le raffinement
réparable Ground et Volume, ses exclusions et le transfert sous la
même autorité. Reprendre avec le profil après un arrêt confirmé.
Vérifier la compatibilité et les exports JNI, ainsi que les refus et
parcours régionaux directs du noyau.

<!-- Scope T172 P46 : travail de résolution des étapes régionales -->

Rejouer le paquet Java régional déclaré, Ground et Volume, son propriétaire
de recherche JNI et les reprises sur limite ou refus. Vérifier les crédits
de résolution sur cache et sur port manquant, le rapport cumulatif du
plan réparable, ses exclusions et le transfert final à l'autorité. Rejouer
les catégories natives `repair-revisions`, `availability-refusals`,
`routed-ground` et `routed-volume`. Contrôler les exports JNI.

<!-- Scope T172 P46 : qualification des paquets de bindings -->

`python -B tools/test/development.py --scope bindings --jobs 2` enchaîne
contrats publics JNI du paquet, compatibilité et exports, autorité/reprise
du noyau, puis génération et exécution Rust à partir du paquet C installé.
`--plan` liste les commandes sans écrire, `--offline` réutilise le cache
Gradle. Fournir JDK 25, CMake, Ninja, Clang, Rust et bindgen adaptés à la
plateforme. Sous MinGW, garder le compilateur et son runtime dans le PATH,
ainsi que le libclang utilisé par bindgen. Les deux arbres natifs Gradle et
le banc C/Rust de la plateforme sont réutilisés sous `build/`.

<!-- Scope T172 P46 : arrêt de session confirmé pour la reprise en C -->

Générer et réinstaller le paquet C. Rejouer en Rust `stopped_departure`
avec LPA* et D* Lite, sur le graphe et via un raccord. Vérifier l'absence
avant confirmation ou après remplacement de l'autorité, la copie du reçu
appliqué, le budget inchangé et le départ depuis l'observation copiée.
Rejouer l'arrivée d'une exécution autonome, le layout Rust, l'inventaire
C, les départs arrêtés natifs et les contrats Java d'arrêt et de reprise.

<!-- Scope T172 P46 : lecture C de l'autorité engagée -->

Régénérer le paquet C installé et les consommateurs Rust `execution` et
`session`. Rejouer les faits du reçu et l'enveloppe de référence, le refus
pendant un reçu inconnu et après remplacement du reçu ou interruption,
le confinement et les sorties intactes en cas d'absence. Vérifier les crédits
et le rappel de modèle avec un coût refusé puis accepté à la limite. Rejouer
l'annulation de session et le règlement, les contrôles de layout et
de génération à partir de l'en-tête C, puis les contrats Java
`Engagement` et la séparation native de l'arrêt coordonné.

<!-- Scope T172 P46 : annulation publique de la planification d'une session -->

Rejouer contrats, confinement et consommateurs de `JniPublicSession`.
Vérifier l'annulation avant et après préparation, l'impossibilité de
publier le chemin annulé, l'idempotence et le refus depuis un autre
thread ou un callback. Régler un reçu inconnu puis arrêter l'autorité
existante sans renouveler son crédit. Rejouer les contrats C++ de session
`authority` et `resources` et les cas Rust `repair`, `cancel_planning`,
`ownership`, `path_copy`, `path_copy_work` et `layout` contre le paquet C
réinstallé. Vérifier les exports des deux paquets et la compatibilité JNI.

<!-- Scope T172 P46 : dernier banc C/FFM historique -->

Rejouer les contrats JNI Ground, Volume, mixte, dimensions, sections
et runtime, dont le paquet installé. Vérifier aussi la spline naturelle
et les refus de lissage. Comparer les trois corpus de parité Java aux exécutables C++
du noyau. Vérifier le chargement JNI avec la révision actuelle, un
fixture à révision ancienne et un fixture sans révision, et exercer
l'engagement dans le source set JNI. Rejouer les cas Rust du paquet C
installé sur Volume, chemins Ground/mixte, mise à jour des sessions et
effets d'exécution. Vérifier les exports, le JAR et l'absence de tâches,
cibles ou sources FFM du banc retiré.

<!-- Scope T172 P46 : contextes, demandes d'agent et preuves d'arrêt C -->

Rejouer les cinq catégories JNI des contextes intégrés, des demandes
d'agent et de reprise après arrêt. Vérifier les plafonds de plan et de
session depuis la fabrique Volume. Vérifier les trajets mixtes, leurs ressources, repères et
sélection de domaines, ainsi que les transferts de gravité et leurs
refus. Vérifier les refus par révision, la preuve d'arrêt sans crédit
de préparation et l'ouverture avec ou sans raccord. Rejouer les
terminaux C directs de plan, de section et de session encore actifs,
les cas Rust de réparation et de départ arrêté du paquet C installé,
les dispositions FFM restantes et les inventaires d'exports.

<!-- Scope T172 P46 : registres injectés dans les contextes C de test -->

Rejouer les cinq catégories JNI de capture statique, de délégation, de choix
statique par couche, de capture incrémentale et de choix de réparation par
couche. Vérifier neuf combinaisons domaine/stratégie au seuil exact de crédit
et le refus de capture depuis un autre thread avant tout travail. Rejouer le
refus JNI d'un registre d'implémentation étrangère. Cibler les parcours du
banc C encore actifs sur les trois constructeurs intégrés, les régressions
d'arrêt liées au contexte et les contrôles de layout et chargement FFM.

<!-- Scope T172 P46 : recherche statique C/FFM autonome -->

Rejouer les cinq catégories JNI de chacune des requêtes statiques, du registre,
de la délégation et de la capture en contexte. Rejouer le banc Rust installé
pour la parité, l'expiration du prêt, les quotas, la copie atomique, l'annulation
et le contrat de source. Vérifier les contextes et compositions C qui utilisent
toujours la capture de registre statique ou incrémental. Générer les projections
FFM restantes et vérifier le layout, le chargement et le rejet d'un vrai
registre C par JNI. Contrôler les exports, le formatage et le nommage.

<!-- Scope T172 P46 : requêtes incrémentales C autonomes et lots historiques -->

Rejouer les catégories publiques JNI des requêtes, stratégies enregistrées
et lots de changements. Vérifier les refus, la conservation de l'épisode et
la copie périmée sans chemin publié. Rejouer les tests Rust de lot, de
réparation et de copie depuis le paquet installé. Vérifier les contextes C
qui gardent leur registre injecté et les cinq catégories de recherche
statique partageant le scope. Vérifier les layouts FFM restants, le
chargement, le refus du registre C sur JNI et la capture du registre
statique dans les contextes FFM. Contrôler les exports et le formatage/nommage.

<!-- Scope T172 P46 : valeurs géométriques et contrôles planaires historiques -->

Rejouer les valeurs géométriques JNI dans leurs cinq catégories, les rotations
cardinales et quaternion, les placements mixtes et les contrôles planaires.
Vérifier les six repères après grande translation et les axes d'une vue
inclinée. Après retrait du C autonome, rejouer les placements C et les
parcours Ground/Volume, l'ABI FFM restante, les exports et le formatage/nommage.

<!-- Scope T172 P46 : registre et recettes de steering historiques -->

Rejouer les cinq catégories du registre public JNI et les cinq catégories
JNI internes, la recette autonome, la recette physique et la composition de
profil. Vérifier la validation à poids nul, la contradiction de clé avant
callback, la durée de vie des emprunts et les quotas sans renouvellement.
Après retrait du C historique, rejouer ses profils et sections encore actifs,
le layout et le chargement FFM, l'inventaire des exports, le formatage et le
nommage des sources touchées.

<!-- Scope T172 P46 : guide et admission du suivi historiques -->

Rejouer les cinq catégories JNI du registre de suivi, la parité JNI interne
et les parcours publics Ground/Volume sur plan et session. Vérifier le guide,
la péremption de révision/épisode, le rapport de politique, les limites avant
effet et la durée de vie des callbacks pendant l'exécution. Rejouer au paquet
C installé les quatre contrats Rust de suivi/reciblage. Vérifier les bancs C
Ground, Volume et registre, les projections FFM du registre encore actif,
l'inventaire des exports et le formatage/nommage.

<!-- Scope T172 P46 : séquences déclarées et captures d'engagement historiques -->

Rejouer les préparations JNI publiques déclarées, échantillonnées et mixtes :
coût et crédit exact, limites réduites, absence de validation en préflight,
lifetime des entrées et exécution sur reçus. Rejouer Dimension avec un
balayage hors plan et un obstacle dans les deux repères. Vérifier les cinq
catégories d'engagement public, dont captures successives, confinement et
quotas. Après retrait, rejouer les contrats C de dimension, Ground, suivi,
Volume et mixte qui partagent le plan, ainsi que les layouts FFM, les exports
et le formatage/nommage ciblés.

<!-- Scope T172 P46 : retrait du modèle échantillonné autonome historique -->

Vérifier le rapport public du modèle JNI, la fermeture sur le thread
propriétaire, les refus de trace et les plafonds exacts ou réduits. Consommer
la trace dans une séquence mixte après fermeture des captures. Rejouer les
contrats Ground, dimension et engagement C qui gardent les traces décrites,
les layouts et le chargement FFM, puis comparer les trois inventaires
d'exports. Formater et auditer le nommage des unités touchées.

<!-- Scope T172 P46 : retrait du modèle hôte C historique -->

Rejouer le catalogue hôte et les 26 contrats Session Rust installés.
Vérifier les plafonds exacts, le doublon, le conflit hôte/gravité et la
libération unique. Rejouer les contrats JNI de modèle, d'engagement et de
composition ainsi que les bancs C échantillonnés, de capture et de gravité.
Régénérer jextract et vérifier les layouts C64, les exports retirés,
l'empreinte JNI et le formatage/nommage ciblé.

<!-- Scope T172 P46 : reciblage hôte par le suivi du paquet C -->

Rejouer Session Rust depuis le paquet installé. Vérifier l'admission de
suivi et ses refus de révision et de quotas, le suffixe appliqué et
l'arrivée à l'échéance, le refus d'un modèle avec arrêt confirmé, et le
reçu inconnu sans resoumission ni renouvellement de grant. Rejouer les
contrats natifs de reciblage et JNI NaturalCubic. Contrôler C11, les
exports, le format et le nommage.

<!-- Scope T172 P46 : lissage de session dans le paquet C -->

Rejouer Session Rust sur le paquet installé. Vérifier la publication et
l'exécution d'une spline naturelle, la continuité physique C0/C1/C2,
la référence incohérente ou absente et la conservation de la proposition
en cas de révision, de quota ou de transfert protégé. Rejouer le contrat
JNI NaturalCubic, l'intégration native du lissage, C11 et les exports.
Contrôler le format et le nommage des unités touchées.

<!-- Scope T172 P46 : modèle opaque du catalogue C -->

Installer le paquet C et rejouer le banc Session depuis Rust. Vérifier les
refus au quota exact, la révision et le thread, la durée de vie par catalogue,
profil et session, puis les rappels de prédiction, d'enveloppe et de pose avec
les mêmes crédits. Vérifier le refus de la requête physique imbriquée et le
règlement de l'arrivée. Rejouer Execution depuis Rust, les scénarios Java
`hostJourney` et `hostRefusals` et les cinq contrats JNI Foundation.
Vérifier C11, les exports, le formatage et le nommage des unités touchées.

<!-- Scope T172 P46 : dépendances du générateur C installé -->

Sur l'arbre C existant, comparer les six headers et leurs codecs avant et
après le changement, puis vérifier les entrées transitives et l'invalidation
sélective d'une famille sans modification d'ABI. Rejouer un build identique,
les exports et C11, les tests de génération concernés et les contrats du banc
Rust Session qui importe le paquet. Garder les arbres et outputs existants.

<!-- Scope T172 P46 : copie de trajet C et retrait historique -->

Installer le paquet C et vérifier la taille et la provenance au refus,
le plafond exact et un octet de moins, le tampon entier et le grant
retenu. Rejouer la péremption Ground, les sessions directes et mixtes,
les copies JNI publiques et le banc Volume restant. Contrôler C11,
FFM, les exports, le format et le nommage ciblé.

<!-- Scope T172 P46 : session Ground/Volume du paquet C -->

Rejouer la composition mixte depuis Rust et le SDK C installé. Vérifier
le transfert et les repères, l'admission avec arrivée, les ports bornés
et stables après réparation, ainsi que les refus de quotas et de rotation.
Rejouer les régressions directes Ground/Volume, le contrat natif de
composition, la compilation C11 et l'inventaire des exports.

<!-- Scope T172 P46 : statistiques et ports de composition -->

Vérifier le coût et les plafonds natifs exacts de composition via le JNI
public, puis la copie courte, la provenance et les IDs après réparation.
Rejouer aussi le parcours JNI des trois réparateurs injectés. Après retrait,
relier les catégories C restantes, contrôler FFM et les exports, puis
formater et auditer le nommage des unités modifiées.

<!-- Scope T172 P46 : départ et changement de graphe, retrait C historique -->

Rejouer le départ canonique Ground sur but atteint, le refus du départ
physique Volume, la réparation combinée avec graphe périmé, obstacle et
reçu en attente. Vérifier l'arrivée C de session et la publication des
mondes. Rejouer les bancs C Ground/Volume restants, l'inventaire des exports
et les contrôles FFM directs. Formater et auditer le nommage des unités touchées.

<!-- Scope T172 P46 : retrait de l'ancien réancrage sur reçu d'arrêt -->

Rejouer le banc C Volume restant, les contrôles de disposition et de chargement
FFM, la reprise installée Rust et l'inventaire JNI/exports C. Vérifier que
jextract ne produit plus le type historique. Formater et auditer les unités
C et C++ touchées.

<!-- Scope T172 P46 : réancrage et reprise dans le paquet C -->

Installer le paquet C et rejouer Session depuis Rust. Vérifier la provenance
et les crédits, le départ canonique mobile, l'atomicité changement/départ,
la preuve d'arrêt et son éventuel connecteur, et l'admission explicite.
Rejouer les régressions natives mobiles et stop, ainsi que les contrats JNI
publics de révisions, de propriété et de ressources. Vérifier les exports et
les headers C11 installés, le format et le nommage des unités touchées.

<!-- Scope T172 P46 : dépendances de la génération Rust -->

Reconstruire le banc Rust Session dans son arbre existant. Vérifier
qu'un changement horodaté de `ground.h` installé relance bindgen sans
modifier `session.h`, puis qu'un build identique ne régénère rien.
Rejouer la session Ground et la disposition des types générés.

<!-- Scope T172 P46 : Ground dans le paquet C -->

Relier et installer la cible C existante. Vérifier depuis Rust le
maillage Ground, l'ouverture avec un profil partagé et des états
échantillonnés, la réparation sous topologie fixe et l'admission.
Vérifier les limites, les refus hôtes, l'expiration des ports d'appel
et la régression Volume. Compiler les headers installés ensemble en
C11 strict, contrôler les exports, formater et auditer le nommage.

<!-- Scope T172 P46 : copie C détaillée du chemin historique -->

Relier seulement les bancs Ground et Volume de session et exécuter
leurs contrats directs. Vérifier les capacités et octets temporaires,
les sentinelles, les révisions et la présence de l'action entrante.
Rejouer les scénarios JNI publics de contrats et de ressources. Comparer
les exports C et JNI. Formater et auditer les unités touchées.

<!-- Scope T172 P46 : raccord Ground au contrat C de session commun -->

Relier `rgn_java_contract`. Exécuter les contrats Ground C et l'inventaire
JNI. Rejouer les cinq catégories de `JniPublicSession` sur le paquet.
Régénérer les déclarations FFM et vérifier les layouts et les deux
exports supprimés. Formater et auditer le nommage des unités touchées.

<!-- Scope T172 P46 : session Volume dans le paquet C -->

Relier et installer le paquet C existant. Exécuter les six catégories
Rust de `rgn/session.h` (réparation LPA*, D* Lite et D*, admission et
règlement d'un reçu, copie entière, possession et réentrance, limites
et dispositions, catalogue et profil partagés). Vérifier les headers
en C11 strict et les exports du paquet. Rejouer les parcours natifs
`navigation-session-native`, `navigation-session-native-dstar`,
`navigation-session-native-original`, `navigation-session-authority` et
`navigation-session-resources`, puis les bancs Rust de Volume,
changements et exécution directement réutilisés. Formater et auditer
le nommage des unités C++ touchées.

<!-- Scope T172 P46 : Volume dans le paquet C -->

Relier et installer `rgn_c_bindings`, puis générer les déclarations
Rust depuis `rgn/volume.h` installé. Vérifier les cinq catégories du
banc Volume (cellules et repère, ressources, défauts et versions hôtes,
portées, dispositions C). Compiler les headers installés en C11 strict.
Vérifier sur une copie temporaire qu'un champ ajouté au rapport C++ change
le header, son empreinte et la déclaration Rust. Rejouer l'inventaire d'exports, les scénarios
Rust d'exécution et les parcours C++ de session Volume ciblés.
Formater et contrôler le nommage des unités C++ modifiées.

<!-- Scope T172 P46 : adaptation C du monde de mouvement -->

Relier `rgn_c_bindings` et vérifier `rgn.c-bindings-exports`, puis
installer dans le préfixe réutilisé. Rejouer ownership, settlement,
resources, arrival et layout du client Rust d'exécution. Comparer le
header installé et les exports avant/après. Formater et auditer les
unités C++ touchées avec l'arbre du paquet.

<!-- Scope T172 P46 : contrôle des exports du paquet C -->

Relier `rgn_c_bindings` dans l'arbre existant et exécuter
`rgn.c-bindings-exports`. Faire la même comparaison sur la bibliothèque et
les headers installés dans le préfixe existant. Vérifier qu'un header qui
ajoute ou retire un nom déclenche le diagnostic correspondant. Rejouer
`rgn.java-jni-exports` pour le lecteur de table partagé et les trois
bancs Rust du paquet installé. Sous Windows, fournir à bindgen le
`LIBCLANG_PATH` de l'installation locale de Clang pour le test de dérive.

<!-- Scope T172 P46 : rapport de sélection planaire et retrait C72 -->

Sur le paquet sans jextract, exécuter `testPlanarControlsFramesPackage`
et `testPlanarControlsDiagnosticsPackage`. Garder la régression
`testGeometryValuesFramesJava` pour les projections Java de réglage et de
direction. Rejouer `testPlanarControlsWireJava` pour la comparaison du
rapport C et JNI, les champs bruts et l'effacement des octets. Relier
le banc C Ground et le banc de valeurs géométriques. Comparer les exports
et exécuter `testNativeAbiJava` et `testBindingRuntimeFfmJava`.
Formater et auditer les unités touchées.

<!-- Scope T172 P46 : recette intégrée JNI et registre C direct -->

Exécuter `testSteeringRecipePackage` (axes, possession, validité, ressources
et composition), `testSteeringRecipePhasePackage`, `testProfileSteeringPackage` et
les cinq catégories du registre JNI. Rejouer `testSteeringJava` pour
le lecteur des termes intégré. Relier les bancs C du registre et
des sections, vérifier la copie des clés, les entrées brutes, les profils
qui empruntent une recette et leurs quotas. Rejouer les quatre catégories
`testSteeringRegistryFfm*Java`, `testNativeAbiJava` et l'inventaire
des exports. Formater et contrôler le nommage des unités touchées.

<!-- Scope T172 P46 : retrait des raccourcis C de l'assemblage de profil -->

Sur le paquet Java, rejouer `SourceCompositionContract` pour `domains`,
`gravity`, `gravityRefusals`, `hostJourney` et `hostRefusals`. Exécuter
`testSearchLayerPublicationPackage`. Relier les trois exécutables C du
contexte, de la composition et des sections, puis exécuter les catégories
`context-*`, `composition-*` et `section-request-*`. Comparer les
inventaires C et JNI et exécuter `testNativeAbiJava`,
`testBindingRuntimeFfmJava` et `testSearchFfmContractsJava`. Formater et
auditer le nommage des unités touchées avec les arbres en place.

<!-- Scope T172 P46 : autorité d'exécution C installée -->

Compiler le paquet C et son client Rust depuis le préfixe existant.
Vérifier l'ABI, les portées de validation, les limites et la fermeture,
la perte de reçu, l'interruption et la confirmation d'arrivée. Comparer
les exports, compiler les headers en C11 strict, rejouer la génération
d'un diagnostic natif et les deux autres clients Rust installés. Exécuter
les cas JNI `ownership`, `resources` et `consumers` sur le paquet Java
existant. Formater et contrôler le nommage des unités touchées.

<!-- Scope T172 P46 : recherche C installée et callbacks hôtes -->

Compiler le paquet C existant, vérifier les exports dérivés et les deux
en-têtes en C11 strict, puis recompiler les seuls clients Rust recherche
et changements depuis le préfixe installé. Vérifier parité A*/Dijkstra,
compatibilité et disposition, hôte et durées de vie, quotas et publication.
Rejouer la dérive des signatures et le scénario Java de parité recherche
sur les générations existantes. Formater et auditer le nommage des unités
touchées. Se limiter aux arbres du pont et du consommateur installés.

<!-- Scope T172 P46 : unification de l'assemblage C de profils -->

Rejouer les cas C du contexte incrémental et des registres et les cas de
composition de domaines, réparation et extensions hôtes. Comparer les
inventaires C et JNI. Côté Java, vérifier les cinq catégories de la couche
de réparation, les domaines et les bancs ABI, runtime FFM et propriétaires
C de profils. Appliquer le format et l'audit de nommage aux unités touchées
dans l'arbre natif existant.

<!-- Scope T172 P46 : retrait des ouvertures de profils Volume et mixte -->

Exécuter les paquets `testVolumeProfilePackage`, `testMixedProfilePackage`
et `testRepairLayerPublicationPackage`, ainsi que
`testSourceCompositionDomainsJava`. Vérifier les refus avant rappel, le
quota exact et les ports aux réparations. Recompiler les bancs C direct
Ground, Volume et mixte, la composition de sources et les cas du contexte
qui ouvrent une réparation. Rejouer `testNativeAbiJava` et
`testBindingRuntimeFfmJava`, comparer les exports, le format et le nommage.

<!-- Scope historique T172 P46 : retrait de la création configurée et de l'ouverture Ground -->

Exécuter `testProfileCompositionPackage`, `testNaturalCubicPackage` et
`testSectionRequestPackage`. Vérifier la validation de la spline côté
profil, le plafond de recherche à zéro et l'arrivée observée après
fermeture du profil. Recompiler les bancs C des sections, Ground et mixte.
Comparer les exports et rejouer `testNativeAbiJava` et
`testBindingRuntimeFfmJava` avec les formats conservés.
Utiliser le formateur épinglé et contrôler le nommage des unités modifiées.

<!-- Scope historique T172 P46 : retrait du résolveur C des demandes de profil -->

Rejouer `testProfileRequestPackage`, `testProfileCompositionPackage`,
les cinq catégories `testJniPublicProfileRequest*Java` et celles du banc C
des sections. Vérifier les valeurs héritées, le
plafond de chemin à zéro, la provenance commune facultative, les conflits
de révision et le budget exact de réparation. Le banc C doit piloter
le plan après écrasement des clés et fermeture du profil. Comparer les
exports et les projections jextract, puis lancer `testNativeAbiJava`
et `testBindingRuntimeFfmJava`. Appliquer le format et l'audit de nommage
aux unités touchées en réutilisant les arbres configurés.

<!-- Scope historique T172 P46 : retrait du résolveur C des demandes de mouvement -->

Exécuter `testMovementRequestPackage` sur le paquet JNI et vérifier ses cinq
catégories. Rejouer les bancs C de profil et de sections qui conservent
`ResolveRequest`. Comparer les exports, compiler les projections jextract
et exécuter `testNativeAbiJava` et `testBindingRuntimeFfmJava`. Contrôler
le format et le nommage des unités modifiées dans les arbres existants.

<!-- Scope historique T172 P46 : retrait du catalogue C autonome -->

Vérifier les cinq catégories `testMovementCatalogue*Package`, dont les caps
de capture et la fermeture du dernier prêt. Rejouer la préparation publique
`testGenericPreparation{Ownership,Consumers}Java` pour la composition d'une
trace et le rappel d'un modèle capturé après fermeture du catalogue.
Reconstruire les bancs C directs du modèle et de la composition de source.
Comparer les exports et les enregistrements de tests, puis régénérer jextract.
Exécuter `testNativeAbiJava` et `testBindingRuntimeFfmJava`. Vérifier le
formateur épinglé et le nommage des unités modifiées sur les arbres existants.

<!-- Scope historique T172 P46 : retrait de l'assemblage C de catalogue et de réparation -->

Sur Windows et Linux, exécuter les cinq catégories `testMovementCatalogue*Package`
et `testRepairLayer*Package`. Rejouer les six régressions `testSectionRequestPackage`,
`testProfileCompositionPackage`, `testMovementRequestPackage`,
`testProfileRequestPackage`, `testSourceCompositionSelectionPackage` et
`testSearchLayerPublicationPackage`. Vérifier le choix et la propriété des
modèles dans les deux instantanés, les quotas et les trajets avec rappel hôte.
Reconstruire les cibles C sections, requêtes profil/mouvement, composition,
contexte, catalogue et modèles. Exécuter `jni-exports`, `section-request-*`,
`profile-request-*`, `movement-request-*`, `movement-catalogue-*`,
`movement-model-*`, `context-{registry,incremental}-*` et `composition-*`.
Comparer les exports C et JNI. Régénérer jextract et exécuter `testNativeAbiJava`,
`testBindingRuntimeFfmJava`, `testIncrementalFfmContractsJava` et
`testMovementCatalogueFfm{Composition,Contracts,Resources,Ownership}Java`.

<!-- Scope T172 P46 : retrait du résolveur C des sections avec stratégies -->

Vérifier les permissions, les valeurs, la possession, les ressources et les
trajets du paquet JNI avec `testSectionRequestPackage` et les cinq catégories
`test{Search,Repair}Layer{Composition,Contracts,Resources,Ownership,Publication}Package`.
Rejouer les axes et révisions sur `testProfileRecovery{Values,Epochs}Package`,
la résolution commune sur `testProfileCommonPermissionsPackage`, et les
régressions directes `testProfileRequestPackage` et `testMovementRequestPackage`.
Reconstruire les bancs C encore liés aux profils et valider leurs catégories
sections, couches de réparation, contextes enregistrés et sources mixtes
incrémentales conservées. Comparer les exports C et JNI aux headers, puis
rejouer `testIncrementalFfmContractsJava`, `testNativeAbiJava` et
`testBindingRuntimeFfmJava`.

<!-- Scope T172 P46 : paquet C SearchChangeSet et consommateur Rust -->

Construire la cible `RGN::CBindings` depuis le noyau existant, installer son
préfixe de test, puis configurer le consommateur Rust avec ce seul préfixe
et le toolchain natif. Contrôler le header en C11, la liste exacte des
exports et les dispositions bindgen. Vérifier l'accord de contrat, le
refus d'une autre empreinte, le partage après fermeture et les refus de
quota sans publication. Rejouer la mutation de déclaration depuis C++
et comparer le résultat de la page Rust à celui du paquet JNI existant.
[Commandes](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#search-change-java-rust-probe).

<!-- Scope T172 P46 : retrait des vues d'inspection C61 -->

Sur Windows et Linux, vérifier les valeurs, la possession et les ressources
des profils de récupération et communs sur leurs tâches `Package`. Vérifier
aussi les parcours et les révisions du profil de récupération. Vérifier
aussi la permission et le parcours physique du profil commun, la provenance
des stratégies de réparation, puis les fabriques de recherche et de
réparation jusqu'à l'exécution. Rejouer `testNaturalCubicPackage` et
`testProfileCompositionPackage` pour le lissage et les profils possédés.
Reconstruire les bancs C sections, contexte et couches de réparation. Rejouer
`section-request-*`, `repair-layers-*`, `context-registry-{keys,journeys}`,
`context-repair-layers` et `jni-exports`.
Vérifier `testIncrementalFfmContractsJava`, `testNativeAbiJava` et
`testBindingRuntimeFfmJava`. Contrôler les exports C61, JNI et l'inventaire
jextract. Garder la disposition partagée du rapport de lissage en comparant
les quotas du registre sur `testSmoothingRegistryResourcesPackage`.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#profile-inspection-c-abi-retirement).

<!-- Scope T172 P46 : sections de profil et choix de stratégies C60 -->

Sur Windows et Linux, exécuter `testSectionRequestPackage`,
`testProfileCompositionPackage` et les cinq catégories
`test{Search,Repair}Layer{Composition,Contracts,Resources,Ownership,Publication}Package`.
Sur les requêtes de stratégie, réutiliser les mesures JNI de conversion, de
travail et de rapport. Refuser le budget exact moins un et vérifier l'absence
de publication. Vérifier la provenance séparée de la recherche et de la
réparation, et les fabriques hôtes jusqu'à la fin de leur usage.
Reconstruire les bancs sections, contexte et couches de réparation.
Rejouer `section-request-*`, `context-registry-keys`,
`repair-layers-{composition,contracts,resources}` et `jni-exports`.
Régénérer le seul jeu de tests FFM, puis exécuter
`test{Search,Incremental}FfmContractsJava`, `testNativeAbiJava` et
`testBindingRuntimeFfmJava`. Comparer les exports C60 aux 181 entrées C59 et
vérifier les exports du paquet JNI installé.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#profile-section-request-c-abi-consolidation).

<!-- Scope T172 P46 : lissage intégré C59 transféré au paquet JNI -->

Sur Windows et Linux, exécuter les trois `test{Volume,Mixed,Section}IntegratedSmoothingPackage`.
Vérifier les permissions périmées après réparation et départ, le règlement du
reçu encore engagé, les jonctions protégées, les essais contraints et l'arrivée
après fermeture des profils. Rejouer `testVolumeHostSmoothingPackage` et
`testMixedOrientedPackage` pour les autres formes de la même chaîne.
Rejouer les contrats Volume et sections complets pour les refus à l'ouverture
et la composition du profil autour du plan conservé.
Reconstruire les bancs Volume, Mixte, contexte et sections. Exécuter
`rgn.java-{volume-contract,mixed-contract,context-values,section-request-resolution,section-request-resources,section-request-integration,jni-exports}`.
Régénérer le banc FFM et vérifier ses contrats d'ABI et de chargement. Comparer
les exports C59 à C58 et vérifier les symboles JNI du paquet installé.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#integrated-smoothing-c-abi-retirement).

<!-- Scope T172 P46 : dispositions wire communes au paquet JNI et au banc C -->

Dans les arbres Windows et Linux existants, reconstruire `rgn_java`,
`rgn_java_c_contract`, `rgn_java_profile_layout` et `rgn_java_abi_mismatch`.
Comparer les dispositions de l'ancien header et du header courant avec
`clang-22 -x c -std=c11 -ffreestanding -fsyntax-only -Xclang -fdump-record-layouts-complete`
sur `x86_64-unknown-linux-gnu` et `x86_64-w64-windows-gnu`. Vérifier dans les
dépendances Ninja du paquet JNI l'absence de `src/main/cpp/transport/`.
Rejouer `testDestinationFieldPackage`, `testSteeringFieldPackage`,
`testSteeringGuidePackage`, `testSteeringCompositionPackage` et
`testSmoothingRegistryResourcesPackage` sur les bibliothèques installées.
Régénérer les projections de test et exécuter `testNativeAbiJava` et
`testBindingRuntimeFfmJava`. Contrôler les exports du C privé et du JNI installé.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#binding-shared-wire-layout).

<!-- Scope T172 P46 : registre et passes de lissage C58 -->

Sur Windows et Linux, exécuter les cinq `testSmoothingRegistry…Package`
et `testVolumeHostSmoothingPackage`. Vérifier les plafonds d'inscription,
le curseur périmé, les refus réentrants, les essais contraints sans publication
et l'arrivée physique après une passe hôte seule ou suivie d'un raccourci.
Relier les bancs C Volume, Mixte et sections qui utilisent encore les passes
intégrées. Vérifier l'ouverture des plans et sessions, les layouts C/FFM,
les crédits calculés pour le registre JNI et les exports des deux binaires.
[Résultats C58](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#smoothing-registry-c-abi-retirement).

<!-- Scope T172 P46 : prêt de trajectoire C57 transféré au paquet JNI -->

Sur Windows et Linux, exécuter les cinq `testTrajectory…Package`. Vérifier
la reprise du même crédit après un rappel imbriqué, l'expiration de la vue,
les refus de couverture, les capteurs hébergés et les propriétaires physiques.
Relier les seuls bancs C qui déclarent `RgnValidatePhase` et exercer leurs
parcours de validation, de réentrance et de budget. Vérifier aussi les bancs
de layouts et de chargement C/FFM (`testNativeAbiJava` et
`testBindingRuntimeFfmJava`) et les exports de la bibliothèque JNI.
Contrôler l'absence des quatre exports retirés et des trois records générés.
[Résultats C57](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#trajectory-c-abi-retirement).

<!-- Scope T172 P46 : fermeture d'une autorité, consommateurs Java et Rust -->

Configurer le banc C/Rust dans `binding-probe/execution` avec le paquet CMake
RGNKernel, Clang, bindgen et rustc déjà locaux. Lancer ses seuls CTest de
propriété, règlement, ressources, layouts, dérive et exports. L'environnement
de configuration et de build C/Rust doit fonctionner sans JDK. La dérive
modifie une copie du header sous le dossier généré et vérifie les sorties
C, Rust et Java sans réécrire un codec ou une signature.
Relancer les cinq catégories de `rgn.generated.probe.ExecutionContract` dans
les arbres Java SWIG existants. Cibler `ownership` et `consumers` dans
`JniExecutionContract` et `JniStaticExecutionContract`, et vérifier les exports
JNI. Réutiliser les outils, bibliothèques et paquets en place.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#generated-execution-rust-parity).

<!-- Scope T172 P46 : mondes et pose du transport historique, C56 -->

Sur Windows et Linux, exécuter les six `testOrientedContext…Package` et
`testMixedOrientedPackage`. Vérifier les rôles distincts des rappels, la pose
intermédiaire, les révisions, les crédits et la réparation avec reçu.
Relier les bancs C Ground, Volume, Mixte, contexte et sections dans leurs
arbres configurés. Exécuter les contrats de contexte, de suivi linéaire, de
composition de sections et d'exports JNI, plus `testNativeAbiJava` et
`testBindingRuntimeFfmJava`. Contrôler l'absence de `rgnAgentRequestBindWorld`
et la présence des deux setters C, de l'ouverture mixte et du prêt générique.

<!-- Scope T172 P46 : ouvertures de suivi orienté Ground/Volume, C55 -->

Exécuter `testFollowingOwnersPackage` et les six `testOrientedContext…Package`.
Vérifier la pose intermédiaire, la publication des observations, le refus
physique, les crédits et les reçus. Les scénarios de contexte vérifient la
distinction entre le sampler de planning et le monde courant.
Relier les bancs C Ground, Volume, Mixte et contexte dans les arbres existants.
Cibler `rgn.java-{ground,volume,mixed}-contract`,
`rgn.java-following-shared-driver`, `rgn.java-steering-registry-following`,
`rgn.java-context-{values,ownership,journeys,resources,epochs}` et
`rgn.java-jni-exports`. Exécuter `testNativeAbiJava` et
`testBindingRuntimeFfmJava`. Vérifier l'absence des deux ouvertures C
orientées et la présence des terminaux C de contexte et de suivi commun.
[Résultats C55](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#standalone-oriented-c-abi-retirement).

<!-- Scope T172 P46 : prêt de trajectoire générique, C54 -->

Exécuter les cinq `testTrajectory{Values,Boundaries,Contracts,Resources,Consumers}Package`
avec le seul paquet JNI. Relier `rgn_java_trajectory_contract`, `rgn_java_contract`,
`rgn_java_volume_contract` et `rgn_java_navigation_context_contract`. Cibler
`rgn.java-trajectory-*`, `rgn.java-ground-contract`, `rgn.java-volume-contract`,
`rgn.java-context-journeys` et `rgn.java-jni-exports`. Exécuter `testNativeAbiJava`
et `testBindingRuntimeFfmJava`. Vérifier l'absence des deux anciens exports
et la présence des quatre opérations génériques dans la bibliothèque C54.
[Résultats C54](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#trajectory-borrow-c-consolidation).

<!-- Scope T172 P46 : retrait des phases C et snapshots, C53 -->

Sur le paquet JNI Windows et Linux, couvrir les cinq `testJniPublicPhase…Package`
et les cinq `testJniAvoidingExecution…Package`. Exécuter aussi
`testSteeringPhasePackage` et `testProfileSteeringPackage`. Vérifier préparation,
continuité, refus physique ou avant effet, quotas, permis et reçus de transition.
Relier les seuls bancs C Ground, Volume, contexte orienté, prêts de trajectoire
et engagement. Cibler `rgn.java-ground-contract`, `rgn.java-volume-contract`,
`rgn.java-context-journeys`, `rgn.java-trajectory-*`,
`rgn.java-engagement-consumers` et `rgn.java-jni-exports`.
Exécuter `testNativeAbiJava` et `testBindingRuntimeFfmJava`. Vérifier les 15
exports C absents ainsi que les deux anciens bancs de phase et leurs catégories.
[Résultats C53](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#steering-phase-c-abi-retirement).

Les commandes des lots précédents qui appellent les bancs C de phase directe
ou de phase par profil sont historiques à partir de C53.

<!-- Scope T172 P46 : génération des signatures du pont de changements -->

Exécuter `test_changes_generation.py` avec bindgen local. Le test fait varier
la largeur de l'index dans une copie du prototype, compile le header en C11
strict et le pont en C++, fait vérifier le type par rustc et contrôle le refus
d'un index signé.
Relier `rgn_changes_rust` dans l'arbre existant et cibler ses deux CTest.
Comparer le scénario paritaire Java/Rust avec le paquet JNI installé.
Vérifier les manifestes des producteurs qui partagent le lecteur Clang.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#change-probe-native-signatures).

<!-- Scope T172 P46 : raccord Rust des trois bancs de génération -->

Réutiliser les arbres WSL `binding-probe/{changes,search,replay}`. Construire les
trois cibles Rust et exécuter leurs seuls CTest, avec les inventaires d'exports.
Comparer les headers C, codecs, exports et déclarations Rust aux octets
antérieurs. Refaire un build ciblé et vérifier l'absence de travail redondant.
Les scénarios vérifient les changements partagés, les rappels de recherche,
le rejeu, les layouts et la propagation d'une modification C++.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#rust-binding-probe-build).

<!-- Scope T172 P46 : preuves de groupe, retrait C52 -->

Cibler les cinq `testJniGroupStart…Package`, les cinq
`testJniGroupStop…Package`, `testGroupPackage` et les trois
`testGroupTrace{Geometry,Resources,Ownership}Package`. Ils couvrent les preuves
directes et partagées, les limites, les reçus, les prêts et le refus avant effet.
Préserver le snapshot C et relier le banc `rgn_java_profile_steering_contract`.
Cibler `rgn.java-profile-steering-{physics,continuation,resources}` et
`rgn.java-jni-exports`. Vérifier les six exports retirés et l'absence de l'ancien
`rgn.java-group-contract`. Les commandes historiques de ce banc restent des
preuves des lots précédents. Exécuter `testNativeAbiJava` et
`testBindingRuntimeFfmJava` avec jextract local.
[Résultats C52](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#group-proof-c-abi-retirement).

<!-- Scope T172 P46 : retrait du propriétaire C de programme, C51 -->

Sur le paquet JNI, exécuter `testProfileProgramPackage`,
`testSteeringProgramPackage` et les cinq `testFollowingRegistry…Package`.
Exécuter aussi `SteeringRegistryContract composition` avec la bibliothèque
installée. Couvrir le choix par profil et par requête, la composition, le
suivi conditionnel avec rappels et les refus avant effet.

Relier les bancs C de profil et de sections, de composition et de contexte,
du catalogue de mouvement, de réparation et de registre. Cibler les clés
explicites et leurs refus, l'assemblage par domaine, l'admission fixe avec
registre et les layouts C/FFM. Avec jextract local, exécuter `testNativeAbiJava`,
`testBindingRuntimeFfmJava`, `testMovementCatalogueFfmCompositionJava`,
`testSearchFfmContractsJava` et `testIncrementalFfmContractsJava`. Vérifier
l'absence des 13 exports et des 11 cas CTest retirés. Les deux anciens bancs
de programme documentés dans les lots précédents sont historiques.
Relier `rgn_java_contract` et cibler `steering-registry-following` et
`following-shared-driver` pour les admissions C avec et sans registre fourni.
[Résultats C51](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#steering-program-owner-c-abi-retirement).

<!-- Scope T172 P46 : phases par programme et registre, retrait C50 -->

Sur le paquet JNI, exécuter les cinq `testSteeringPhaseRegistry…Package`,
`testSteeringProgramPhasePackage` et `testSteeringRecipePhasePackage` avec
jextract absent. Cibler réalisation Ground/Volume, refus physiques, rappels
et fermetures, quotas et continuation de l'autorité engagée. Sous WSL,
réutiliser le paquet et les classes existants sous `-Xcheck:jni`.

Relier `rgn_java_steering_phase_contract`, `rgn_java_profile_steering_contract`
et `rgn_java_profile_steering_program_contract`. Vérifier les phases C directes,
les cinq catégories de phases par profil et le refus du contournement d'un
programme configuré. Vérifier les exports C50, les exports JNI et l'absence
des dix CTest de l'ancien banc programme. Avec jextract local, exécuter
`testNativeAbiJava` et `testBindingRuntimeFfmJava`. Le banc C49 décrit à la
suite est historique pour les phases source et registre retirées.
[Résultats C50](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#steering-program-phase-c-abi-retirement).

<!-- Scope T172 P46 : acquisition des programmes, retrait C49 -->

Avec jextract absent, exécuter `testSteeringProgramPackage`,
`testSteeringProgramPhasePackage` et `testProfileProgramPackage`. Sous WSL,
utiliser le paquet installé et les trois classes de contrat sous `-Xcheck:jni`.
Vérifier les exports JNI avec `rgn.java-jni-exports`.

Relier les bancs `rgn_java_steering_program_phase_contract`,
`rgn_java_steering_program_contract` et `rgn_java_profile_steering_program_contract`.
Exécuter leurs catégories CTest `steering-data-source-phase`,
`steering-registered-phase`, `steering-program` et `profile-steering-program`.
Elles couvrent la réalisation/continuation, les refus, les prêts et les quotas.
Vérifier que CTest ne liste plus `steering-program-phase` et que l'inventaire
C49 retire les cinq signatures tout en gardant les cinq entrées source.
Avec le jextract local, relancer `testNativeAbiJava` et `testBindingRuntimeFfmJava`.
Les références au banc `steering-program-phase` dans les anciens lots
décrivent les validations historiques.
[Résultats C49](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#steering-program-observation-c-abi-retirement).

<!-- Scope historique T172 P46 : steering autonome, retrait C48 -->

Depuis [C71](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#steering-recipe-shortcuts-retirement), utiliser
le scope recette JNI et registre C en tête de ce document.

Avec un chemin jextract absent, lancer `testSteeringCompositionPackage`,
`testSteeringRecipePackage` et `testSteeringProgramPackage`. Sous WSL,
exécuter les trois contrats correspondants sur le paquet installé avec
`-Xcheck:jni`. La composition couvre les valeurs, les refus, les quotas,
les sélections et les extensions. Les recettes et programmes vérifient
leurs propriétaires et consommateurs.

Relier les bancs `rgn_java_steering_recipe_contract` et
`rgn_java_steering_program_contract`. Exécuter les catégories de recette
`axes` et `composition`, puis `acquisition` pour le programme. Vérifier
les vitesses et la révision à partir des paramètres des scénarios.
Relier et exécuter `rgn.java-steering-phase-contract`, qui conserve
les mêmes structures C de sélection. Avec jextract local, exécuter
`testNativeAbiJava` et `testBindingRuntimeFfmJava`. Vérifier l'absence des
sept exports et de l'ancien cas CTest ainsi que la présence des opérations
enregistrées, des recettes et des programmes.
Les commandes des lots précédents qui citent `rgn_java_steering_contract`
ou `rgn.java-steering-contract` documentent les validations historiques.
[Résultats C48](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#standalone-steering-c-abi-retirement).

<!-- Scope T172 P46 : cibles autonomes, retrait C47 -->

Avec un chemin jextract absent, exécuter
`testSteeringTargets{Prediction,Frame,Collections,Exploration}Package` et
`testSteeringGuidePackage`. Sous WSL, utiliser le cache Gradle existant et
lancer `SteeringContract` sur le paquet JNI installé avec `-Xcheck:jni`,
les catégories `targets-{prediction,frame,collections,exploration}` et
`guides`. Vérifier les quotas logiques, leur ordre, les valeurs datées
et le curseur du tirage rejeté.

Relier `rgn_java_steering_contract` et `rgn_java_navigation_context_contract`
et exécuter `rgn.java-steering-contract` et `rgn.java-context-values`.
Relier `rgn.steering-target-contracts` pour `offset-frame`, `region-selection`,
`wander-sampling`, `random-point-sampling` et `trail-contracts`.
Avec le jextract local, exécuter `testNativeAbiJava` et
`testBindingRuntimeFfmJava`. Vérifier l'absence des huit exports retirés,
et la présence des compositions et du suivi orienté toujours utilisés.
[Résultats C47](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#autonomous-targets-c-abi-retirement).

<!-- Scope T172 P46 : flock et formations, retrait C46 -->

Avec un chemin jextract absent, exécuter
`testSteering{FlockPreferences,FlockBatch,FormationCenter,FormationPlacement,FormationMember}Package`.
Sous WSL, utiliser le cache Gradle existant `build/gradle/root/cache`, puis
lancer `SteeringContract` avec `-Xcheck:jni` et les catégories
`population-{flock-preferences,flock,formation-center,formation-placement,formation-member}`
sur le paquet installé. Vérifier les budgets de table et de scratch du flock,
la sélection couverte, la révision et la lecture indexée sous quota.

Relier `rgn_java_group_contract` pour la preuve de groupe et
`rgn_java_steering_contract` pour les cibles C qui partagent le convertisseur.
Exécuter ces deux bancs et les catégories de `rgn.steering-target-contracts`
`flock-preferences`, `flock-limits`, `formation-center`, `formation-slots`
et `formation-revisions`. Avec le jextract local, exécuter `testNativeAbiJava`
et `testBindingRuntimeFfmJava`. Vérifier les cinq exports absents et la
présence des entrées de preuve et de cible encore consommées.
[Résultats C46](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#flock-formation-c-abi-retirement).

<!-- Scope T172 P46 : préférences de circulation, retrait C45 -->

Avec un chemin jextract absent, exécuter
`testSteering{Queue,Yield,Overtake,Merge,TrafficAdmission}Package`.
Sous WSL, utiliser le cache Gradle existant `build/gradle/root/cache`,
puis lancer `SteeringContract` sur le paquet JNI installé avec les catégories
`population-{queue,yield,overtake,merge,traffic-admission}` et `-Xcheck:jni`.
Le banc couvre le freinage derrière un prédécesseur proche, le maintien
et la levée de priorité, les étapes du dépassement, les refus d'insertion
et la preuve du corps avant admission.

Relier `rgn_java_group_contract` et exécuter `rgn.java-group-contract` pour les
preuves et préférences C restant sur le snapshot partagé.
Relier `rgn.steering-target-contracts` et exécuter
`rgn.steering-target-(queue-order|queue-braking|yield-decisions|yield-clearance|overtaking-stages|merge-openings)`.
Avec le jextract local, exécuter `testNativeAbiJava` et
`testBindingRuntimeFfmJava`. Vérifier les quatre exports retirés et la
présence des entrées C de flock et de formation.
[Résultats C45](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#traffic-steering-c-abi-retirement).

<!-- Scope T172 P46 : guides latéraux et sections, retrait C44 -->

Avec un chemin jextract absent, exécuter `testSteeringGuidePackage` et
`testSteeringFieldPackage`. Sous WSL, relier puis installer le JNI et réutiliser
le JAR et les classes `bindingContract/Linux`. Lancer `SteeringContract` pour
`guides` et `fields` avec `-Xcheck:jni`. Les guides vérifient les valeurs datées,
les limites exactes et réduites, le passage entre sections et la collision du
corps. Garder le banc `rgn.java-steering-phase-contract` pour Ground et Volume.
Relier `rgn.steering-target-contracts` et exécuter les catégories natives
`side-preferences`, `side-validity`, `lane-guidance` et `section-contracts`.

Avec le jextract local, exécuter `testNativeAbiJava` et
`testBindingRuntimeFfmJava`. Vérifier les cinq exports retirés et les deux
exports de manoeuvres de trafic conservés dans les bibliothèques du banc.
[Résultats C44](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#steering-guide-c-abi-retirement).

<!-- Scope T172 P46 : préférences autonomes de champ, retrait C43 -->

Avec un chemin jextract absent, exécuter `testSteeringFieldPackage` et
`testDestinationFieldPackage`. Sous WSL, réutiliser le JAR et les classes
`bindingContract/Linux` après installation du JNI. Lancer `SteeringContract`
avec la catégorie `fields`, puis `DestinationFieldContract` sur le paquet,
avec `-Xcheck:jni`. Relier `rgn_java_steering_phase_contract` et lancer son
seul scénario C qui conserve les guides et la phase. Relier
`rgn.steering-target-contracts` et exécuter
`rgn.steering-target-(field-samples|surface-guidance|climbing-support)`.

Avec le jextract local, cibler `testNativeAbiJava` et
`testBindingRuntimeFfmJava`. Vérifier l'absence des cinq exports retirés et
la présence des entrées C de guide encore utilisées par le test de phase.
[Résultats C43](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#field-steering-c-abi-retirement).

<!-- Scope T172 P46 : tables et champs de destination, retrait C42 -->

Avec un chemin jextract absent, exécuter les cinq `testDestinationTable…Package`,
`testDestinationFieldPackage` et les cinq `testJniRawQuery…Java`. Sous WSL,
relier puis installer le JNI, réutiliser le JAR et les classes de `bindingContract`
et lancer les catégories de table, le champ et les requêtes brutes avec `-Xcheck:jni`.
Relier dans le noyau `rgn.incremental-contracts` et `rgn.movement-graph-contracts`.
Cibler `rgn.incremental-destination-(routes|resources)` et
`rgn.movement-graph-(ground|volume|resources|validity|flow-field)`.

Avec le jextract local, exécuter `testNativeAbiJava`, `testBindingRuntimeFfmJava`
et `testSearchFfmContractsJava`. Vérifier les neuf exports de destination
retirés, les trois projections jextract et les dix cas CTest de destination.
[Résultats C42](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#destination-fields-c-abi-retirement).

<!-- Scope T172 P46 : mouvement hôte, profil source et retrait C41 -->

Avec un chemin jextract absent, cibler les cinq `testMovementSource…Package`,
les cinq `testSourceProfile…Package` et les cinq `testJniMovementSource…Java`.
Sous WSL, réutiliser les classes `bindingContract/Linux`, le JAR et le JNI
installé pour exécuter ces catégories avec `-Xcheck:jni`.

Avec le jextract local, exécuter `testNativeAbiJava`, `testBindingRuntimeFfmJava`
et `testMovementCatalogueFfm{Composition,Contracts}Java`. Relier le catalogue C
`rgn_java_movement_catalogue_contract` et la source déclarée du noyau
`rgn.declared-source-contracts`, puis cibler `rgn.java-movement-catalogue-*`
et `rgn.declared-source-*`. Vérifier l'absence des trois exports retirés,
des quatre structures, des trois types de rappel projetés et du banc CTest.
[Résultats C41](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#host-movement-source-c-abi-retirement).

<!-- Scope T172 P46 : sélection commune des registres de contexte et retrait C40 -->

Exécuter les cinq `testJniRegistrySelection…Java`, les contrats et l'ownership
de `SearchFfm`, les contrats de `IncrementalFfm`, `testNativeAbiJava`,
`testBindingRuntimeFfmJava` et `testJniContextCRegistryComparisonJava`. Sous
Linux, réutiliser les classes `bindingContract/Linux` et `ffmContract/Linux`,
le JAR et les bibliothèques reconstruites. Cibler les classes correspondantes
avec `-Xcheck:jni`, le jextract local et la catégorie demandée.

Relier `rgn_java_navigation_context_contract` et `rgn_java_source_composition_contract`.
Cibler `rgn.java-context-registry-(journeys|ownership|resources|epochs|keys)`,
`rgn.java-context-(journeys|ownership|resources|repair-layers)` et
`rgn.java-composition-(registry|journeys|ownership|resources|repair-layers|domains)`.
Vérifier l'absence des six exports historiques et la présence des trois
entrées `WithRegistries` dans les deux binaires C et leurs projections.
[Résultats C40](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#context-registry-c-abi-consolidation).

<!-- Scope T172 P46 : géométries résidentes sur JNI et retrait C39 -->

Cibler les cinq `testSharedGeometry…Package`, `testGeometryConsumersPackage`
et `testGeometryValuesConsumersPackage` avec un chemin jextract absent.
Rejouer la topologie `testGeometryTopologyPackage` ou lancer son équivalent
direct sur le paquet, avec la catégorie `topology` de `GeometryResourceContract`.
Sous WSL, réutiliser le JAR et les classes de `bindingContract/Linux`,
installer le JNI depuis l'arbre configuré puis lancer les mêmes catégories
avec `-Xcheck:jni`. Rejouer `rgn.navigation-context-(composition|ownership|resources|execution)`
dans le noyau existant.

Relier les trois cibles C encore consommées, `rgn_java_geometry_value_contract`,
`rgn_java_navigation_context_contract` et `rgn_java_source_composition_contract`.
Cibler `rgn.java-geometry-values-(vectors|bounds|frames|contracts)`,
`rgn.java-context-(journeys|ownership|resources)` et
`rgn.java-composition-(journeys|ownership|resources|frames|domains)`.
Régénérer le C/FFM avec le jextract local et vérifier `testNativeAbiJava`,
`testBindingRuntimeFfmJava` et `testJniContextCRegistryComparisonJava`.
Inventorier les six exports retirés, les six projections et les huit
enregistrements CTest de ressources qui dépendaient du chemin résident.
[Résultats C39](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#resident-geometry-c-abi-retirement).

<!-- Scope historique T172 P46 : consultations Ground et retrait C38 -->

Cibler les cinq catégories `testJniPublicGround…Package` avec
`testGeometryTopologyPackage`, `testGroundImportOwnershipPackage`
et `testSharedGeometryJourneysPackage`. Sous Windows, passer un
chemin jextract inexistant. Sous WSL, relier le JNI dans l'arbre
existant puis installer et lancer les classes de `bindingContract/Linux`
sur le JAR et le JNI du paquet avec `-Xcheck:jni`.

Vérifier le noyau avec `rgn.ground-{generation,precision,resources}`.
Pour C38, relier les trois cibles de géométrie, contexte et
composition source. Exécuter `rgn.java-geometry-{topology,resources,ownership,consumers}`
et `rgn.java-composition-resident-{journeys,branches,resources}`.
Avec le jextract local, vérifier le layout C/FFM, le runtime FFM
et le rejet du registre C par JNI. Contrôler les quatre exports supprimés
et les projections d'inspection et de pagination.
[Résultats C38](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#ground-query-c-abi-retirement).

<!-- Scope historique T172 P46 : import Ground et requêtes Volume C37 -->

Avec JDK25 et un chemin jextract absent, cibler les cinq catégories
`testGeometryValues…Package`, les cinq `testGroundImport…Package` et les
cinq `testJniVolume…Java`. Vérifier notamment `NUMERIC_RANGE` avec détail
`PRECISION_LOSS` et sommet 0, les quotas d'import et les trajets avec
une géométrie importée. Côté noyau, cibler `rgn.ground-import-*`.

Sous WSL, un lancement direct après installation du JNI réutilise
le JAR Linux et les classes `bindingContract/Linux`. Passer le
chemin JNI, le JAR et la catégorie aux deux classes de paquet.
`JniVolumeContract` reçoit le chemin JNI et la catégorie.

Pour le transport résiduel C37, régénérer les projections avec le jextract
local. Vérifier `testNativeAbiJava`, `testBindingRuntimeFfmJava` et
`testJniContextCRegistryComparisonJava`. Relier seulement le JNI,
`rgn_java_c_contract`, les sondes ABI et les cibles C de géométrie,
valeurs, contexte et composition. Exécuter les catégories C
`rgn.java-geometry-{topology,resources,ownership,consumers,values-consumers}`
et `rgn.java-composition-resident-{journeys,branches,resources}`.
Vérifier les exports et l'absence des quatre cas CTest retirés.
[Résultats C37](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#geometry-query-c-abi-retirement).

<!-- Scope historique T172 P46 : diagnostics et retrait du fournisseur externe C36 -->

Sur Windows/Linux, avec JDK25 et un chemin jextract absent, lancer les
catégories de `testGeometry…Package`, `testSharedGeometry…Package` et
`testVolumeProvider…Package`. Ajouter `testJniVolumeCallbacksJava`,
`testJniPublicVolumeResourcesPackage` et `testJniExternalVolumeContractsPackage`.
Sous WSL, relier seulement `rgn_java` dans l'arbre existant avant les tâches
Gradle qui installent le paquet. Vérifier avec `-Xcheck:jni`.

Pour C36, utiliser le jextract local et cibler `testNativeAbiJava`,
`testBindingRuntimeFfmJava` et `testJniContextCRegistryComparisonJava`.
Relier les cibles `rgn_java_geometry_contract`,
`rgn_java_navigation_context_contract` et
`rgn_java_source_composition_contract`. Lancer les tests CTest
`rgn.java-geometry-{volume,resources,ownership,consumers}` et
`rgn.java-composition-resident-{journeys,branches,resources}`. Vérifier
l'absence des deux exports du fournisseur et des projections jextract
retirées. Cibler `rgn.volume-search-validity` pour le mode d'arrondi.
[Résultats du retrait C36](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#external-volume-c-abi-retirement).

<!-- Scope qualifié T172 P46 : contexte et Volume sur le paquet JNI -->

Avec JDK25, cibler les cinq catégories de chaque famille `JniPublicContext`,
`JniPublicVolume` et `JniExternalVolume` via `test<Famille><Catégorie>Package`
sur Windows/Linux. Utiliser `--offline -Prgn.jobs=2` et passer à
`-Prgn.jextract` un chemin inexistant. Vérifier le graphe réel des tâches,
sans exclure la génération FFM par un filtre Gradle. Sous WSL réutiliser
`--project-cache-dir build/gradle/root/cache`.

Avec un paquet Linux déjà construit, lancer directement les classes
`rgn.<Famille>Contract` avec `-Xcheck:jni --enable-native-access=ALL-UNNAMED`.
Le classpath contient `classes/java/bindingContract/Linux` et le JAR installé.
Passer dans l'ordre le JNI installé, le JAR et le nom de la catégorie.

Exécuter séparément `testJniContextCRegistryComparisonJava` avec le jextract
local et le runtime de compilation natif disponible dans le PATH. Ce scénario
charge C35 et JNI85 et exige le refus d'un registre C avant le rappel hôte.
Le lancement direct ajoute `classes/java/ffmContract/Linux` au classpath
et passe le JNI, `registry` et la bibliothèque C dans cet ordre. Réutiliser
les paquets, caches et bibliothèques existants.
[Résultats de contexte et de Volume](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-context-volume-package).

<!-- Scope qualifié T172 P46 : émission commune des valeurs C -->
Sous WSL, reconstruire les arbres existants `binding-probe/changes`,
`binding-probe/search` et `binding-probe/replay` avec `cmake --build`, puis
leurs seuls tests `ctest --test-dir <arbre> --output-on-failure`. Comparer les
SHA256 des en-têtes C, des sorties bindgen et des listes d'exports avant et
après régénération. Pour la dérive Java/C/Rust, exécuter
`test_changes_generation.py` et `test_search_generation.py` sous Linux avec
`--clang-java-home /usr/lib/jvm/java-25-openjdk-amd64 --bindgen <RGN_BINDGEN>`.
Lire `RGN_BINDGEN` dans le `CMakeCache.txt` du banc `changes`. Réutiliser le
noyau, les outils et les répertoires configurés.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#shared-c-binding-values).

<!-- Scope qualifié T172 P46 : inventaire des exports JNI -->
Reconfigurer les arbres existants du binding Java avec `BUILD_TESTING=ON`, puis
exécuter `ctest --test-dir <arbre> -R '^rgn\.java-jni-exports$' --output-on-failure`
sur Windows et Linux. Le test lit les headers `javac -h` et la bibliothèque JNI
construite. Pour le paquet installé dans le même arbre, exécuter
`check_jni_exports.py` depuis `tools/bindings` avec `pe` et le `CMAKE_OBJDUMP`
du build Windows, ou `elf` et `CMAKE_NM` sous Linux, puis le fichier natif
installé et le dossier de headers. Cibler aussi un export manquant et un
export étranger avec de petits binaires temporaires recréés dans le build.
Aucun banc C/FFM ni noyau à reconstruire pour ce contrôle.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-export-inventory).

<!-- Scope qualifié T172 P46 : parité Java/Rust du rejeu coordonné -->
Conserver le noyau construit et le paquet JNI85. Le banc indépendant sous
WSL couvre les effets et reçus, la durée du prêt, le crédit exact et réduit,
la sortie sans écriture en cas de refus et la régénération d'une largeur.
Vérifier aussi le layout bindgen et les exports. Comparer la même ligne
avec Java sous `-Xcheck:jni`, rejouer les catégories Java consommateurs
et ressources sur Windows/Linux, puis vérifier la comparaison SearchChangeSet
qui partage le lecteur de traces. Aucun build global.

Sous WSL, réutiliser le paquet noyau dans
`build/gradle/products/rgn-kernel/native/Linux`. Configurer la source
`platform-test/bindings-generation/replay` dans
`build/gradle/products/rgn-kernel/binding-probe/replay` avec Ninja et
`-DCMAKE_BUILD_TYPE=Release`. Donner le chemin absolu du paquet à
`-DRGNKernel_DIR` et rendre clang++-22, bindgen et rustc disponibles
sur le PATH ou via `RGN_CLANG`, `RGN_BINDGEN` et `RGN_RUSTC` dans CMake.
Construire `rgn_replay_rust` et exécuter `ctest --test-dir <banc> --output-on-failure`.
Côté Java, les tâches Gradle ciblées sont `testJniCoordinationReplayConsumersPackage`
et `testJniCoordinationReplayResourcesPackage`. Passer au script
`platform-test/bindings-generation/replay/compare.py` le JDK25 (`--java`),
le JAR et le JNI Linux x64 (`--jar`, `--jni`), les classes de contrat Linux
(`--classes`) et l'exécutable `rgn-replay-rust` (`--rust`).
[Résultats du rejeu](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#coordination-replay-java-rust).

<!-- Scope qualifié T172 P46 : autorités et reçus de rejeu coordonné -->
Paquets JNI85 Windows/Linux avec JDK25 et `-Xcheck:jni`. Cibler les
cinq catégories de rejeu, puis les régressions directes de calendrier,
de départ de groupe, de plan/session/exécution et de compatibilité.
Rejouer `rgn.coordination-schedule-(corridor|replay-stale|replay-receipts|replay-boundary|replay-authority)`
sur les deux noyaux. L'instance remplacée conserve l'adresse et la révision
publique dans le banc natif. Le banc Java règle les reçus originaux de deux
autorités physiques et vérifie le refus de fermeture pendant l'incertitude.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-coordination-replay).

<!-- Scope qualifié T172 P46 : sélection et lecture du calendrier de coordination -->
Paquet JNI avec JDK25 et `-Xcheck:jni` sur Windows et Linux. Cibler le cycle
sélection/relecture, le refus et la révision, la propriété et le prêt des
rappels, les quotas et les propositions de sous-groupes. Rejouer les cas
natifs de calendrier (`corridor`, `refusals`, `bounds`, `epochs`,
`subgroups`, `replay-boundary`) et les régressions Java directes de
recherche brute, coordination et compatibilité.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-coordination-schedule).

<!-- Scope qualifié T172 P46 : index de voisinage hôte -->
Paquet JNI avec JDK25 et `-Xcheck:jni` sur Windows et Linux. Vérifier la
composition de source, les révisions, les résultats mal formés, les limites
exactes, la portée des rappels et une vraie phase consommant l'index.
Rejouer les contrats natifs `rgn.neighbor-*` et les régressions directes
du voisinage public, de coordination et de compatibilité.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-host-neighbor-index).

<!-- Scope qualifié T172 P46 : voisinage observé public -->
Windows et Linux sur les paquets JNI82 avec JDK25 et `-Xcheck:jni`.
Vérifier les observations et métadonnées, les requêtes par enveloppe,
les refus de révision/couverture et l'écriture atomique, les quotas
de lecture/setup, les alias et la consommation par l'évitement.
Cibler les contrats natifs `rgn.neighbor-*` et les consommateurs Java
directs de population, de coordination, de protection et de steering.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-neighbor-snapshot).

<!-- Scope qualifié T172 P46 : contingences publiques des permis coordonnés -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Exercices sur le paquet JNI81
avec hôte générique. Cibler la branche, la fenêtre, la correspondance des
preuves et reçus appliqués, la durée des emprunts de rappel, les quotas et
le règlement. Rejouer le permis sans contingence, les contrats JNI internes
de contingence, l'enregistrement de protection et le refus ABI JNI80.
Banc natif `rgn.navigation-following-contracts`, catégories
`contingency-(execution|binding|window-execution|window-binding|window-resources)`.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-contingency).

<!-- Scope qualifié T172 P46 : précontrôle public de sélection des sources -->
Windows/Linux sur le paquet JNI80 et JDK25 avec `-Xcheck:jni`. Vérifier le
précontrôle statique et réparable avec les rôles Ground, Volume et les
transferts. Cibler le refus de rôle, de durée et de réparation avant les
appels hôtes, les budgets de travail/conversion/scratch et la durée de vie
du profil. Rejouer les parcours, la réparation, les refus hôtes et les
ressources du banc de composition Java, puis les contrôles natifs
`rgn.navigation-source-resources` et `rgn.navigation-source-domains` qui
exercent directement le sélecteur. Les exports JNI restent identiques.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-source-selection).

<!-- Scope qualifié T172 P46 : retrait des sept exports historiques C35 -->
Windows/Linux. Comparer la table C35 aux déclarations et à C34. Vérifier le
refus C34 avec `testNativeAbiJava`, le chargement C35 avec
`testBindingRuntimeFfmJava` et la régénération FFM sur le header. Cibler les
consommateurs C de modèles hôtes, de délégation incrémentale, d'assemblage
et de réparation. Vérifier sur le paquet JNI80 installé les appels de monde
et de pose du modèle, la délégation, les profils orientés et la géométrie
partagée Ground/Volume. Comparer le refus sans pose de snapshot et les
quotas déjà fixés. Réutiliser les arbres et ne relier que ces cibles.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#binding-advanced-parity-c35).

<!-- Scope qualifié T172 P46 : paquet JNI et bibliothèque C de vérification -->
Windows/Linux sous JDK25 et `-Xcheck:jni`. Sélectionner séparément
`rgn_java` et `rgn_java_c_contract` et vérifier leurs objets, leurs exports
et leurs dépendances, puis vérifier le paquet installé sans jextract.
Sous Linux, comparer les tables ELF complètes après filtrage et vérifier le
chargement JNI et C, les rapports de ressources et les comparaisons de wire.
Rejouer le chargement et le contrat agrégé du paquet pour Ground, Volume,
coordination, route régionale et steering, ainsi que les diagnostics de
révision. Cibler les bancs C/C++ de recherche, composition, ressources et
propriété. En FFM, vérifier le chargement C seul, les cinq familles directes,
les layouts seuls et les comparaisons JNI/C des rotations et commandes.
Pour chaque catégorie Java modifiée, utiliser sa vraie tâche Gradle ou
le classpath du source set et les mêmes arguments. Réutiliser l'arbre,
les objets actifs et les paquets existants. Nettoyer les anciens objets C
hors graphe et les exécutables de cette qualification après le dernier test.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#binding-separate-native-products).

<!-- Scope qualifié T172 P46 : séparation des tailles de protocole -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Comparer les sorties JNI du même JAR
sur la bibliothèque installée de référence puis la bibliothèque relinkée.
Cibler cinq familles : champs et tables de destination, lecture de graphe,
termes et composition de steering, préférences fixes et cibles de steering,
registre et inspection de lissage. Vérifier les refus aux plafonds dans les
cas `resources` et le maintien des exports du produit combiné. Exercer les
bancs C directs de steering, destination et lissage. Sur les deux OS, vérifier le
lien strict et les exports d'une bibliothèque temporaire issue des seuls
objets JNI, de leur support et du noyau. Exercer les mêmes consommateurs JNI
avant de retirer ce binaire. Réutiliser les classes et les arbres existants.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#binding-shared-wire-layouts).

<!-- Scope qualifié T172 P46 : gardes JNI et C indépendantes -->
Cibler `testJniCompatibilityJava`, `testBindingRuntimePackage`,
`testNativeAbiJava` et `testBindingRuntimeFfmJava` sur Windows/Linux sous
JDK25 avec `-Xcheck:jni`. Vérifier le paquet complet JNI80, les révisions
anciennes ou absentes en JNI et le refus C33 par le banc C34 sans chargeur
JNI. Rejouer les contrats FFM directs dont le chargeur change, avec les
mêmes arbres. Contrôler la publication des en-têtes après retrait d'une
méthode JNI, l'inventaire natif avant installation et la construction
du JAR sans jextract. Relier seulement `rgn_java`, les deux sondes de
compatibilité et le banc C de layout utilisé par `testNativeAbiJava`.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#binding-independent-revisions).

<!-- Scope qualifié T172 P46 : table générique de destination sur JNI -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Cibler les cinq catégories de
`DestinationTableContract`, la table C et les consommateurs physiques
Ground/Volume. Rejouer les contrats des callbacks, du graphe révisable et
des sources JNI qui partagent le dispatch. Comparer les compteurs de
travail, de wire et la révision avec le paquet JNI71. Vérifier le refus du
paquet précédent, les exports et le runtime du paquet installé.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-destination-table).

<!-- Scope qualifié T172 P46 : sélection et gardes autonomes sur JNI -->
Windows/Linux sous JDK25 et `-Xcheck:jni`. Comparer les quatre surcharges
avec la façade FFM installée, y compris le suffixe invalide, la branche
retenue après un refus, les plafonds exacts et le parcours de gardes
profondes. Exercer aussi la composition directe, les programmes et recettes,
les consommateurs physiques de gardes et le contrat C de sélection.
Vérifier la garde du paquet et le retrait des projections orphelines.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-steering-selection).

<!-- Scope qualifié T172 P46 : composition autonome directe sur JNI -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Exercer le banc de composition, le
ressort, les sélections et gardes encore en FFM, et les contrats de
registre et recette qui partagent les lecteurs de valeurs. Rejouer les
contrats C de composition et de ressort. Vérifier la compatibilité JNI,
les compteurs de ressources et les projections du paquet installé.
Comparer les mêmes 963 cas sur JNI et FFM par système.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-direct-steering).

<!-- Scope qualifié T172 P46 : évaluation autonome des termes sur JNI -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Vérifier `SteeringContract
standalone-terms` avec les deux surcharges contre les compteurs de référence
et le refus combiné des plafonds. Exercer les appels déjà intégrés depuis
le registre et son code de conversion texte, la composition et les recettes,
`SteeringRegistryFfmContract` et les contrats C/C++ des termes, du registre
et de la recette. Comparer exports, absence des deux appels FFM dans le JAR
et refus de la bibliothèque JNI68 avec le nouvel adaptateur.
Comparer 640 rapports complets de la façade avec le paquet FFM précédent
par système. Exercer le runtime du paquet installé avant de nettoyer les
exécutables de test relinkés.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-weighted-steering).

<!-- Scope qualifié T172 P46 : fournisseur natif commun du registre intégré -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Rejouer `SteeringContract
standalone-terms` sur le paquet de référence et la nouvelle bibliothèque.
Vérifier les contrats de recette et du registre JNI, ainsi que les
consommateurs C directs de steering, phase, recette et suivi. Vérifier
la garde et les exports sans régénérer les projections FFM.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#steering-builtin-registry).

<!-- Scope qualifié T172 P46 : retrait des populations Java FFM orphelines -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Exercer l'ownership et les refus
des snapshots étrangers, les traces, les variantes unitaires et par lots
du flock, les trois opérations de formation et les guidages de file,
yield et trafic. Vérifier aussi les contrats JNI de population et les
preuves de groupe. Contrôler l'inventaire et les dépendances des JAR
installés, ainsi que les consommateurs C directs de groupe et de steering
par profil. Réutiliser les bibliothèques JNI68/C34.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-ffm-population-retirement).

<!-- Scope qualifié T172 P46 : retrait du propriétaire C de protection des permis -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Vérifier les cinq catégories de
`JniPermitProtectionContract`, puis les contrats directs de coordination,
de proposition, de reprise et de preuves de groupe. Exécuter les bancs C
de groupe, de suivi partagé et d'intégration des sections. Comparer les
exports et les projections avec C33, vérifier le refus du vrai paquet C33
et qualifier les paquets JNI68/C34 installés.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#permit-protection-c-abi-retirement).

<!-- Scope qualifié T172 P46 : retrait des terminaux C orphelins de plan/exécution -->
Windows/Linux. Comparer les exports natifs et les projections jextract à C32
avant remplacement du paquet. Vérifier la garde du vrai paquet C32 et le
paquet runtime. C/C++ : routes Ground/Volume, sessions et smoothing, suivi
avec registre, propositions avec frontière et reçus. Java JDK25 avec
`-Xcheck:jni` : fabriques Ground/Volume, suivi orienté, préparation avec
évitement, rapport propriétaire et exécution coordonnée. Préserver le
raccord de réparation avec pose demandé par l'ouverture C de session mixte.
[Résultats](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#plan-execution-c-abi-retirement).

<!-- Scope T172 P46 : frontière d'exports des pilotes Rust -->

Reconstruire les arbres existants `binding-probe/changes` et
`binding-probe/search`. Sous Linux, CTest compare la table des symboles
dynamiques définis à chaque liste dérivée. Exécuter les contrats Rust des
deux pilotes et la comparaison Java/Rust de SearchChangeSet. Relancer les
deux tests de génération seulement si les émetteurs changent. Un PATH réduit
peut fournir `nm` par `-DCMAKE_NM=/chemin/vers/nm`.

<!-- Scope qualifié T172 P46 : lecture SearchChangeSet commune au pilote -->
C++ Windows/Linux : `rgn.search-change-*` pour les fenêtres, IDs uint64,
emprunts, quotas et refus sans publication. Java JDK25 et
`-Xcheck:jni` : catégories generation, collections, ownership, resources
et consumers de `JniChangesContract`. Vérifier aussi le générateur de la
famille sur les vrais headers, deux mutations de politique refusées et les
empreintes. Réutiliser les arbres et les JAR existants si les classes
générées sont identiques. Banc C/Rust sous WSL avec Java et javac absents du
PATH, contrôle C11, layouts de bindgen et parité du résultat avec JNI.
Éprouver l'ajout et le retrait d'un champ natif sur des copies des headers.
[Résultats et commandes](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#search-change-java-rust-probe).

<!-- Scope T172 P46 : retrait des propriétaires Java FFM sans fabrique -->
Windows/Linux, JDK25 et `-Xcheck:jni`, avec les bibliothèques JNI68/C32
existantes. Vérifier la composition et le suivi publics, la propriété des
plans/exécutions avec engagement et arrêt, les preuves de groupe brutes et
partagées, les consommateurs du registre de steering, puis le paquet et
les chemins directs C/FFM de géométrie/mouvements. Vérifier l'absence des
anciens propriétaires dans le JAR et conserver le plafond de l'allocateur
FFM de géométrie. Aucune recompilation native pour ce lot Java.
Vérifier aussi les contrats JNI de reprise et de ressources Volume.
[Preuves et trois échecs historiques](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-ffm-plan-owners-retired).

<!-- Scope qualifié T172 P46 : retrait des quatre terminaux C de recette -->
Windows/Linux, JDK25, -Xcheck:jni. Rejouer le scénario public complet de
recette, les cinq catégories de phase JNI, le choix de recette et les
consommateurs de steering autonome. C/C++ : phase de base, préparation et
continuation par profil, par programme et par registre, et source de programme.
Comparer les exports à C31 avant le remplacement du paquet. Vérifier la
garde C32, l'absence des quatre projections jextract et le paquet installé.
[Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#steering-recipe-phase-c-abi-retirement).

<!-- Scope qualifié T172 P46 : retrait de six ouvertures C de profils -->
Windows/Linux. Comparer les exports des bibliothèques avant remplacement du
paquet C30. Vérifier les six suppressions, les déclarations et sélecteurs
jextract, la garde C31 contre le paquet précédent et le paquet runtime.
Rejouer les contrats C Ground et suivi partagé, Volume, Mixed, la catégorie
intégration des sections et les catégories composition/publication du registre
de smoothing. Côté Java, vérifier les ouvertures publiques avec suivi orienté
et évitement, les consommateurs de profils et la composition mixte statique
et incrémentale, sous JDK25 et -Xcheck:jni.
[Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#profile-openings-c-abi-retirement).

<!-- Scope qualifié T172 P46 : migration des contrats d'ownership et de frames -->
`OwnerAccessContract`, `GroundContract` et `SourceCompositionContract`
(frames, journeys, ownership). Rejouer aussi les quatre catégories JNI
publiques directement concernées, demande contracts/ownership et façade de
plan/exécution contracts/ownership. JDK25 et `-Xcheck:jni`, avec les JAR
Windows/Linux déjà validés. Compiler uniquement les trois fixtures modifiées
dans les classes de contrat existantes. Le passage final ajoute ownership
de la composition aux 27 contrôles du retrait. Le lot réutilise les JAR et
bibliothèques installés. [Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-owner-snapshot-contracts).

<!-- Scope qualifié T172 P46 : retrait des adaptateurs Java FFM des profils -->
`JniProfileFacadeContract` et `SourceProfileContract`, cinq catégories chacun.
Ground, Volume et Mixed publics, `JniPublicGroundContract` et
`JniPublicVolumeContract` (ownership/consumers), et
`SourceCompositionContract` (journeys, frames, repair, chain).
Conserver les consommateurs protocolaires de ce lot, dont
`MovementSourceFfmContract` (composition) et `MovementCatalogueFfmContract`
(composition/publication). Vérifier aussi `NativeAbiContract`,
`BindingRuntimeContract` et `OwnerAccessContract`. Les deux erreurs reproduites
avant modification sont documentées avec leur cas exact.
Windows/Linux, JDK25 et `-Xcheck:jni` sur les JAR du produit. Le contrat ABI
consomme ses probes natifs de l'arbre de build existant. Vérifier
l'absence des classes orphelines y compris imbriquées, l'égalité des classes
FFM générées et l'identité des bibliothèques natives avant packaging.
[Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-ffm-profile-adapters-retired).

<!-- Scope qualifié T172 P46 : profil sur source physique -->
Cinq catégories de `SourceProfileContract` et de `MovementSourceContract`,
trois de `MovementSourceFfmContract`, composition/contrats/consommateurs de
`JniPublicMovementRequestContract` et `JniPublicProfileRequestContract`,
et les cinq catégories de `JniProfileFacadeContract`. Windows/Linux,
JDK25 et `-Xcheck:jni`. Vérifier aussi le contrat ABI et la garde JNI68
contre la bibliothèque de test et le vrai paquet précédent JNI67/C30.
Comparer les exports avant packaging et contrôler le paquet final.
[Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-source-managed-profile).

<!-- Scope qualifié T172 P46 : retrait C du profil Ground spécialisé -->
Rejouer `GroundContract`, `FollowingOwnersContract`, les cinq catégories
de `JniPublicGroundContract` et de `JniProfileFacadeContract`, ainsi que les
dix scénarios de `GroundParityContract`. Cibler les contrats C Ground, son
registre et son suivi, Mixed et la catégorie `integration` des sections de
profil, qui ouvrent les plans partagés conservés. Vérifier le refus de setup
sans crédit, la mutation des entrées hôtes après résolution, `NativeAbiContract`,
`JniCompatibilityContract`, le rejet de C29 sur JNI67, les exports, les
sources jextract et les paquets Windows/Linux.
[Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#specialized-ground-c-abi-retirement).

<!-- Scope qualifié T172 P46 : profil Ground spécialisé -->
`GroundContract` vérifie la résolution, les budgets de tentative avant rappel
hôte, l'encodage réentrant et la fermeture du profil après ouverture.
`FollowingOwnersContract` vérifie les options de suivi. Rejouer les cinq
catégories de `JniPublicGroundContract` et de `JniProfileFacadeContract`, puis
le corpus `GroundParityContract` avec sa seule cible C++ et le contrat runtime
du paquet local Windows/Linux. La compilation Java réutilise le natif JNI67/C29.
[Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-specialized-ground-profile).

<!-- Scope qualifié T172 P46 : retrait C de la préparation -->
Contrats directs Java PreparedMovementContract, GenericPreparationContract et
JniDeclaredPreparationContract, cinq catégories chacun, et GroundContract pour
l'absence de rapport de préparation sur un plan spécialisé. Vérifier candidats,
refus et quotas, captures hôtes et chaîne d'admission/reçus. Rejouer les tests
C/C++ Ground, dimensions, trajectoire, engagement et groupe des consommateurs
de la séquence déclarée fixe. Le noyau couvre le protocole, les jonctions,
observations, interruptions et ressources de cette séquence. Contrôler
NativeAbiContract, le rejet de C28, les sept exports retirés, les dix layouts de
préparation retirés, la régénération et le paquet existant sur Windows et Linux
avec `-Xcheck:jni`. [Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#preparation-c-abi-retirement).

<!-- Scope qualifié T172 P46 : ouvertures avec évitement et recherche échantillonnée C28 -->
FollowingOwnersContract, SampledSearchContract, JniSampledSearchContract (les
cinq catégories), JniPermitProtectionContract contracts/resources/consumers,
garde JNI, NativeAbiContract et BindingRuntimeContract. CTest Ground, Volume,
suivi et contexte C conservés, noyau adaptive-avoidance et sampled-search.
Vérifier la disparition des cinq exports et des trois types, jextract et
le rejet de C27 sous JNI67. [Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#avoiding-sampled-c-abi-retirement).

<!-- Scope qualifié T172 P46 : fabriques et captures du DSL Java -->
Sous Windows et Linux, JDK25 avec -Xcheck:jni. Rejouer les consommateurs
des fabriques modifiées, par capacités et refus, scopes et causes, bornes
exactes, fermeture/partage et aboutissement du trajet.

- Préparation et source. GenericPreparationContract, PreparedMovementContract,
  MovementSourceContract (leurs cinq catégories), SampledSearchContract.
- Recherche et publication. SearchRegistryContract, SearchDelegationContract,
  SearchContextContract, IncrementalRegistryContract, IncrementalQueryContract,
  IncrementalContextContract (leurs cinq catégories).
- Profils et requêtes. ProfileCommonContract (cinq catégories), ProfileOwnerContract,
  ProfileCompositionContract, ProfileProgramContract, ProfileRequestContract,
  MovementRequestContract, SectionRequestContract et ProfileSteeringContract.
- Contextes, commandes et reçus. NavigationContextContract (onze catégories),
  OrientedContextContract (six), GroundContract, VolumeContract, MixedContract,
  FollowingOwnersContract, GroupContract et CoordinationContract.
- Steering, modèles et permis. JniPublicChoiceContract, JniSteeringContract,
  MovementCatalogueContract, JniPermitProtectionContract (cinq catégories
  chacun), SteeringRecipeContract, SteeringProgramContract, leurs deux suites
  Phase, SteeringModesContract et SteeringCompositionContract.

Les cinq contrôles de génération sont vérifiés. Refaire les vérifications
d'ABI, de paquet et de nettoyage au retrait de symboles qui modifie le produit
assemblé. [Résultats et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-factory-cutover).

<!-- Scope qualifié T172 P46 : création du registre de steering public -->
JniPublicChoiceContract composition/contracts/ownership/resources/consumers,
avec création depuis SteeringRegistry.Limits, vraies extensions et recettes.
Régression directe JniSteeringContract cinq catégories. Windows/Linux,
-Xcheck:jni, gardes JNI40/39, trois catégories Gradle/JAR par OS,
format/naming ciblés et vérification des cinq familles générées.
Résultat : 20 catégories Windows/Linux, quatre gardes JNI40/39, trois catégories
Gradle/JAR par OS, zéro avertissement JNI. Producteur controls, 23 records/codecs ;
les cinq vérificateurs générés passent. Naming : 49 couverts/708 hors scope,
non-parsés [], aucun diagnostic ; format 757 fichiers et quatre sources Java.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-steering-registry-factory).
Prochain scope à fixer sur la composition publique des fabriques et captures
inventoriées dans objectif.md, avec leurs régressions directes.

<!-- Scope qualifié T172 P46 : GroupStop JNI et préparation commune -->
JniGroupStopContract : composition/contracts/ownership/resources/consumers.
Preuves brute et partagée sur les vrais engagements, refus avant callback,
bornes et charges de l'hôte, scopes, cause originale et reçus d'arrêt appliqués.
Régressions directes : JniGroupStartContract cinq catégories, GroupContract C25
entier. Windows/Linux avec -Xcheck:jni, gardes JNI39/38, trois catégories du JAR
par OS, format/naming ciblés et vérification des sorties générées.
Résultat : 22 exécutions Windows/Linux (20 catégories et deux fixtures C25),
quatre gardes JNI39/38, trois catégories Gradle/JAR par OS, zéro avertissement JNI.
Naming : 71 couverts/686 hors scope, non-parsés [], aucun diagnostic ; format
757 fichiers, six sources Java et cinq vérificateurs générés passent.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-group-stop).
Prochain scope à fixer après inventaire des captures effectives des fabriques
publiques. La bascule cohérente et le retrait C/FFM restent requis.

<!-- Scope qualifié T172 P46 : primitive native des traces d'arrêt -->
rgn.coordination-group endpoint-composition/endpoint-contracts/endpoint-ownership/
endpoint-resources/endpoint-consumers : vrais engagements, extrémités, inclusion,
clocks/durées, emprunts, refus avant callback, crédits et preuve continue.
Régressions directes : coordination-group brake-clock/brake-clock-range ;
GroupContract C25 entier et rgn.java-group-contract C entier, qui exercent GroupStop
et AvoidanceTrace, y compris les représentations du callback.
Windows/Linux ; seules cibles coordination-group, rgn_java et rgn_java_group_contract,
arbres/objets réutilisés.
Format/naming ciblés et cinq vérificateurs générés ; aucun SDK/campagne générale.
Résultat : 18 exécutions Windows/Linux (14 catégories natives, quatre
consommateurs C25). Naming : 77 couverts/677 hors scope, non-parsés [], aucun
diagnostic ; format 754 fichiers et cinq vérificateurs générés passent.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#native-endpoint-trajectories).
Prochain scope à fixer : les deux formes JNI de GroupStop et régressions GroupStart
pour le préflight et la capture partagés.

<!-- Scope qualifié T172 P46 : GroupStart JNI -->
JniGroupStartContract : composition/contracts/ownership/resources/consumers.
Vrais BEGIN et modèles, populations partagée/brute, même kernel de départ,
frames/epochs/keys, types effacés, callbacks/causes/réentrance, caps exacts/réduits,
absence d'effets puis règlements des reçus. Régressions : GroupContract C25 entier ;
JniDeclaredPreparationContract composition/resources/consumers ;
JniPopulationContract composition/contracts/ownership/resources/consumers.
La synthèse immuable du monde est calculée dans SourceState lors du décodage ;
une population mixte refuse même si l'acteur étranger est hors voisinage.
Natif : coordination-group
native-start-contracts/native-start-resources/native-start-consumers.
Windows/Linux JDK25/-Xcheck:jni, gardes, trois catégories Gradle/JAR par OS,
format/naming ciblés et vérificateurs générés ; aucun SDK/campagne globale.
Résultat : 34 exécutions Windows/Linux (32 catégories, deux fixtures C25),
quatre gardes JNI38/37, trois catégories Gradle/JAR par OS, zéro avertissement JNI.
Naming : 69 couverts/683 hors scope, non-parsés [], aucun diagnostic ; format
752 fichiers et cinq vérificateurs générés passent. [Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-group-start).
Prochain scope à fixer : les deux formes GroupStop avec vrais engagements et
traces hôtes, puis bascule cohérente des fabriques publiques et retrait C/FFM.

<!-- Scope qualifié T172 P46 : départ groupé natif commun -->
rgn.coordination-group native-start-composition/native-start-contracts/
native-start-ownership/native-start-resources/native-start-consumers.
Vrais pending BEGIN, même sweep continu, frames/indices/refus, emprunts sans
actuation, caps mémoire/travail exacts et réduits, application et reçus physiques.
Régressions directes : rgn.coordination-group rotation/conflicts/resources ;
GroupContract Java C25 entière (départ, arrêt, snapshots et mix Plan/Session).
Windows/Linux ; seules cibles coordination-group et rgn_java nécessaires.
Format/naming ciblés et vérificateurs générés ; aucun SDK ou campagne générale.
Résultat : 18 exécutions Windows/Linux (16 catégories natives, deux fixtures
Java C25), zéro avertissement JNI. Exact : 209 crédits/408 octets, un de moins
refusé. Naming : 69 couverts/682 hors scope, non-parsés [], aucun diagnostic.
Cinq vérificateurs générés et format 751 fichiers passent.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#native-coordinated-start).
Prochain scope à fixer : GroupStart JNI sur cette opération, ses deux formes
et consommateurs réels, puis GroupStop et la bascule cohérente des fabriques.

<!-- Scope qualifié T172 P46 : registration physique des permis JNI -->
JniPermitProtectionContract : composition/contracts/ownership/resources/consumers.
Vraie registration C++, offre/retrait/protection, clé de la vraie commande pending,
reçus nominaux et interruption, refus avant effets, scopes/caps exacts.
Régressions directes : JniCoordinatedContract composition/contracts/resources/consumers ;
JniPublicExecutionSnapshotsContract contracts/consumers ; CoordinationContract C25.
Natif : rgn.coordination-permits shared-window/incompatible-windows/receipts/clocks-quota ;
les préconditions de fin physique sont déplacées au noyau et retirées des deux ponts.
rgn.steering-execution direct-avoidance-permit/continuation-permits : refus natif
d'une complétion BEGIN réclamant pourtant l'endpoint, avec la vraie registration.
ground/volume/authority couvrent aussi l'hôte de test commun, qui attribue la
nouvelle version à l'observation physique avant sa complétion et publication.
Windows/Linux JDK25/-Xcheck:jni, gardes, trois catégories Gradle/JAR par OS,
controls dérivés et format/naming ciblés. Pas de campagne globale ou SDK.
Résultat : 42 exécutions ciblées Windows/Linux (40 catégories et deux fixtures
C25), quatre gardes JNI37/36, trois catégories Gradle/JAR par OS, zéro
avertissement JNI. Controls : 22 projections ; cinq vérificateurs passent.
Naming : 74 couverts/675 hors scope, non-parsés [], aucun diagnostic.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-permit-protection).
Prochain scope à fixer : GroupStart/Stop et leurs consommateurs réels, puis
bascule cohérente des fabriques publiques et retrait C/FFM.

<!-- Scope T172 P46 : ancrages des plans Ground avec profil JNI -->
JniProfileFacadeContract : composition/contracts/ownership/resources/consumers.
Vérifier les ancrages distincts/égaux, la validation des deux entrées avant le
premier callback, le coût fixe et le plafond restant, la première cause et
le refus d'une autre opération propriétaire pendant le callback. Régressions
directes : JniPublicPlanContract {composition,resources}, JniGroundContract
{geometry,resources}. JDK25 et -Xcheck:jni sur Windows et Linux, en
réutilisant les bibliothèques et classes des deux arbres.

<!-- Scope T172 P46 : admission des repères de suivi à l'ouverture -->
JniProfileFacadeContract {composition,contracts,ownership,resources,consumers}
et JniFollowingContract {contracts,consumers}. Vérifier l'absence et la
révision du repère avant la source, la séparation du snapshot et du live,
les plafonds de contrôle exacts, les appels JNI sans callbacks sur refus et
les commandes réelles après admission. Natif
`rgn.oriented-following-owner-{plan,session,world-pose,capability,epochs}`.
Deux OS, JDK25, -Xcheck:jni, génération des contrôles et garde 50/49.

<!-- Scope T172 P46 : stockage fixe des ouvertures par profil -->
Cibler les cinq catégories natives `rgn.navigation-context-*`, puis
`JniProfileFacadeContract` (composition, contracts, ownership, resources,
consumers), `JniContextContract` (resources, ownership) et
`JniPublicSessionContract` (ownership, consumers), ainsi que
`IncrementalContextContract` (ownership) dans le lot local des fabriques.
Vérifier le plafond total
conservé, la capture séparée au byte exact, le refus à un octet de moins,
la libération et le plan/la session orientés avec 1 024 octets d'entrée.
Les contrôles du profil sans composition gardent le plafond historique
de 4 096 octets. Cibler `JniProfileBuilderContract` (composition, resources),
puis réexécuter `FollowingOwnersContract` avec ce profil et sans modifier
la fixture historique. Deux OS, JDK25, -Xcheck:jni, contrôles dérivés et
garde 51/50.

<!-- Scope T172 P46 : stockage fixe de la capture de profil -->
Cibler `rgn.configuration-capture-{layers,lifetime,movements,resources,consumers}`
et les catégories resources/ownership du contexte natif. Vérifier le plafond
complet par défaut et le plafond d'inputs au byte exact avec partage de vie.
Cibler les profils JNI (composition, contracts, ownership, resources, consumers)
et le parcours orienté historique avec 4 096 octets de setup. Vérifier les deux
sens du garde JNI52/51 sur Windows/Linux avec JDK25, -Xcheck:jni et les contrôles
dérivés. La réconciliation C25 est un consommateur distinct.

<!-- Scope T172 P46 : reçus de permis historiques -->
Relancer `FollowingOwnersContract` avec les fabriques du lot. Vérifier le
reçu de début sans permis, avec permis incorrect, puis exact, et l'arrêt
vérifié sans permis, puis exact. Régression directe `JniPermitProtectionContract`
(composition, contracts, ownership, resources, consumers), JDK25/`-Xcheck:jni`
sous Windows/Linux. [Preuve et limite de ce scope](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#permit-receipt-fixture).

<!-- Scope T172 P46 : choix de mouvement sans catalogue -->
Cibler les cinq catégories de `JniContextContract`, resources et consumers
de `JniGroundContract`, et composition de `JniSessionContract`. La capture
sans profil ouvre un plan Ground Dijkstra et une session Volume LPA*.
Vérifier l'ordre à coût égal, la durée et la survie après fermeture des
modèles d'origine, puis les caps exacts et les refus à un octet et un
crédit de moins. JDK25/`-Xcheck:jni` sur Windows/Linux et garde JNI53/52.

<!-- Scope T172 P46 : ouvertures publiques statiques sans options -->
Cibler `GroundContract` et `VolumeContract` pour les ouvertures ordinaires,
les plafonds d'entrée exacts et le refus à un octet de moins, les callbacks
physiques, le thread propriétaire et la fermeture avec reçu en attente.
Régressions directes JNI : `JniContextContract` resources, `JniGroundContract`
consumers, `JniPublicPlanContract` ownership. Garde 54/53 sur Windows/Linux,
JDK25/`-Xcheck:jni`. Qualifier le parcours Volume avec la fabrique de profils
publiée dans main si les modifications locales échouent dès son setup.

<!-- Scope T172 P46 : options et ancres des ouvertures statiques -->
Cibler `GroundContract`, `VolumeContract` et `FollowingContract` avec ses
ouvertures directes. Vérifier les ancres gardées, l'admission au plafond
de suivi exact, le refus des réglages avant classification et les
permissions de lissage périmées avant toute lecture d'indice.
Régressions directes `JniContextContract` resources, `JniGroundContract`
consumers et `JniSmoothingContract` contracts/resources/ownership, sur les deux
OS avec JDK25/`-Xcheck:jni` et le garde JNI55/54.
[Validation](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-static-options).

<!-- Scope T172 P46 : orientation des plans directs -->
`OrientedFollowingContract.standalone` avec Ground et Volume publics,
pose en trajectoire, cible indépendante et prévision, observation périmée,
collision, reçus et cap d'ouverture exact/moins un avant callbacks.
Exécuter `JniFollowingContract` contracts/resources/consumers et
`JniPublicPlanContract` ownership. Comparer la taille logique au layout C25
pendant son retrait. Vérifier la génération FFM sans les sept entrées
statiques obsolètes et les gardes JNI56/55 sur Windows/Linux avec
JDK25/`-Xcheck:jni`. [Validation](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-oriented-static).

<!-- Scope T172 P46 : sessions directes incrémentales -->
`GroundSessionContract`, `VolumeContract` et
`OrientedFollowingContract.standaloneSessions`. Vérifier les trois stratégies,
la réparation avec un reçu en attente, les plafonds, le remplacement du
snapshot de pose, les lissages et la reprise après arrêt. Régressions
directes `JniPublicSessionContract` composition/resources/ownership et
`JniFollowingContract` contracts/consumers. Exécuter aussi les plans orientés
directs. Garde JNI57/56 et régénération FFM sur Windows/Linux, JDK25/`-Xcheck:jni`.

<!-- Scope qualifié T172 P46 : terminal sampled JNI -->
JniSampledSearchContract : composition/contracts/ownership/resources/consumers.
Vrai graphe/source, modèles et recherche natifs, grants/caps conservés, copies,
callbacks, plan et autorité communs. Régressions directes : SampledSearchContract
C25 ; JniDeclaredPreparationContract composition/resources/consumers ;
GenericPreparationContract jni:contracts/resources ; JniPublicPlanContract
composition/resources/consumers ; declared-source consumers/resources.
Windows/Linux, JDK25/-Xcheck:jni, gardes, trois catégories Gradle/JAR,
génération controls, format/naming ciblés. Pas de campagne globale ou SDK.
Résultat : 32 exécutions Windows/Linux (30 catégories et deux fixtures C25),
quatre gardes JNI36/35, trois catégories Gradle/JAR par OS, zéro avertissement JNI.
Controls : 21 projections ; cinq vérificateurs passent. Naming : 63 couverts/
684 hors scope, non-parsés [], aucun diagnostic. [Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-sampled-search).
Prochain scope à fixer : fabriques publiques et fermeture cohérente des captures
modèles/catalogues/profils/contextes, puis retrait des anciens consumers.

<!-- Scope qualifié T172 P46 : source de graphe de mouvements déclarée -->
declared-source : composition/contracts/ownership/resources/consumers (natif).
Entrées CSR, états/actions canoniques, ordre et arrêt du sink, partages et copies,
quotas exacts/réduits et recherche physique via NavigationBuilder existant.
Régressions directes C25 : SampledSearchContract (graphe/copies/refus/admission/reçus),
rgn.java-sampled-search route/refusals/resources, dont les représentations C
non canoniques refusées avant conversion des états.
Windows/Linux, seules cibles natives de cette source et rgn_java ; format/naming
ciblés. Le terminal JNI est l'étape suivante, pas une capacité déjà qualifiée.
Résultat : 10/10 catégories natives, 6/6 catégories C25 et la fixture Java
SampledSearchContract sur Windows/Linux (18 exécutions ciblées au total).
Naming : 50 couverts/696 hors scope, non-parsés [], aucun diagnostic.
[Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#declared-movement-source). Fixer le scope JNI et
ses régressions du plan commun avant son implémentation.

<!-- Scope qualifié T172 P46 : séquence déclarée cubic/sampled -->
JniDeclaredPreparationContract : composition/contracts/ownership/resources/consumers.
Modèles locaux partagés, séquences cubic/sample/mélangées, indices et états complets,
validation du corps, capture des entrées, limites exactes/réduites, même autorité.
Régressions directes : GenericPreparationContract jni:values/contracts/resources/consumers ;
JniProfileBuilderContract composition/resources/consumers pour la conversion cubic partagée ;
JniPublicPlanContract composition/resources/consumers ; JniPublicModelContract resources/consumers.
Windows/Linux JDK25/-Xcheck:jni, gardes, Gradle/JAR, contrôles dérivés et format/
nommage ciblés. Aucun SDK/campagne globale.
Résultat : 34/34 catégories Windows/Linux, quatre gardes JNI35/34, zéro
avertissement JNI. Controls : 20 projections ; cinq vérificateurs passent.
Naming : 62 couverts/681 hors scope, non-parsés [], aucun diagnostic.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-declared-preparation).
Prochain scope à fixer avant implémentation : recherche finie sampled et
ses consommateurs du plan commun, puis bascule de la fabrique complète.

<!-- Scope qualifié T172 P46 : séquence générique et plan commun -->
GenericPreparationContract jni:values/contracts/ownership/resources/consumers.
Même fixture comportementale pour les modèles/captures et les effets réels,
Goal/Endpoint/Query, pose/endpoints, rapports, limites, même PlanPeer et
MovementExecution, sampling/commandes/reçus et refus de fermeture engagée.
Régressions directes : GenericPreparationContract values/contracts/ownership/resources/consumers
pour le backend C25 de la fixture partagée ; JniPublicPlanContract composition/resources/consumers ;
JniPublicPreparedContract contracts/resources/consumers ; JniSmoothingContract resources ;
JniFollowingContract resources ; JniRegionalPlanContract resources/consumers ;
JniProfileBuilderContract resources ; JniPublicCatalogueContract resources/consumers ;
JniPublicModelContract ownership/consumers pour la capture de modèle publique.
Windows/Linux JDK25/-Xcheck:jni, gardes,
Gradle/JAR, contrôles générés et format/nommage ciblés. Aucun SDK/campagne globale.
Résultat : 50/50 catégories Windows/Linux ; quatre gardes JNI34/33, trois
catégories Gradle/JAR par OS, zéro avertissement JNI final. Génération : 19
projections, cinq vérificateurs passent ; naming 78 couverts/663 hors scope,
non-parsés [], aucun diagnostic. [Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-generic-preparation).
Prochain scope à fixer avant implémentation : séquences déclarées cubic/sampled
et recherche finie sampled, avec leurs consommateurs du plan commun.

<!-- Scope qualifié T172 P46 : préparation de candidat publique -->
JniPublicPreparedContract : composition/contracts/ownership/resources/consumers.
Propriétaire NativePrepared existant, entrée PreparedMovement.Request entière,
rapports et sampling bornés, modèle/monde capturés, aucune autorité créée.
Régressions directes : JniModelOwnersContract creation/captures/physics/resources/diagnostics ;
JniPublicModelContract ownership/resources/consumers ; JniProfileContract resources.
Windows/Linux JDK25/-Xcheck:jni, gardes, trois catégories Gradle/JAR ; génération
controls et format/naming ciblés. Aucun SDK ou campagne globale.
Résultat : 28/28 catégories Windows/Linux, quatre gardes JNI33/32 et trois
catégories Gradle/JAR par OS, zéro avertissement JNI. Contrôles dérivés : 18
projections ; cinq vérificateurs passent. Naming : 43 couverts, 697 hors scope,
non-parsés [], aucun diagnostic. [Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-prepared).
Prochain scope à fixer avant implémentation : les trois autres terminaux de
préparation générique et leurs consommateurs réels, puis la fabrique complète.

<!-- Scope qualifié T172 P46 : builder de profil entier -->
JniProfileBuilderContract : composition/contracts/ownership/resources/consumers.
Deux formes et sous-chaînes entières ; catalogue et sélection sous grant commun,
rapports réels, captures indépendantes, refus de collisions/permissions/caps,
callbacks/threads/réentrance, parcours physique et réparation des résultats.
Régressions directes : JniProfileFacadeContract composition/resources/consumers ;
JniProfileContract composition/contracts/resources ; JniCatalogueContract
composition/contracts/resources ; JniPublicCatalogueContract composition/resources ;
JniPublicChoiceContract ownership/resources. Windows/Linux -Xcheck:jni,
gardes, Gradle/JAR, génération controls, format/naming ciblés. Pas de campagne globale.
Résultat : 36/36 catégories Windows/Linux, quatre gardes JNI32/31, zéro
avertissement JNI ; Gradle/JAR composition/resources/consumers sur les deux OS.
Génération controls : 17 projections ; cinq vérificateurs de sorties passent.
Naming : 57 couverts, 683 hors scope, non-parsés [], aucun diagnostic.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-profile-builder).
Prochain scope à fixer avant implémentation : fermeture des fabriques globales
et de leurs consommateurs publics ; préparation générique/DSL et retrait C/FFM
restent requis par P46.

<!-- Scope qualifié T172 P46 : façade de profil entière -->
JniProfileFacadeContract : composition/contracts/ownership/resources/consumers.
Quatre résolutions natives, métadonnées fixes, Ground/Volume/composition statiques
et sessions, ancres/causes, orientation, ports réels, préparation de phase,
grant cumulé avec préfixe, captures indépendantes et refus avant effets.
Régressions directes : JniPublicContextContract composition/resources/consumers ;
JniPublicAgentRequestContract composition/resources/consumers ; JniPublicSessionContract
composition/ownership/consumers ; JniPublicProfileContract composition/resources/consumers ;
JniCompositionContract composition/resources. Windows/Linux JDK25/-Xcheck:jni,
gardes, Gradle/JAR et format/naming ciblés ; aucun SDK/campagne globale.
Résultat : 38/38 catégories Windows/Linux, quatre gardes JNI31/30, aucun
avertissement JNI ; Gradle/JAR composition/resources/consumers sur les deux OS.
Génération controls : 17 projections, dérive publique refusée ; autres sorties
inchangées après régénération de l'outil partagé. Naming : 76 couverts, 662 hors
scope, non-parsés [], aucun diagnostic. [Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-profile-facade).
Prochain scope à fixer avant implémentation : builder de profil public entier.

<!-- Scope qualifié T172 P46 : propriétaire de contexte public entier -->
JniPublicContextContract : composition/contracts/ownership/resources/consumers.
Ground/Volume construits et partagés, composition et source hôte, sampling réel,
grant de création cumulé, caps logiques et PMR distincts, refus/cause/fermeture,
registres indépendants, demandes/plans/sessions survivant à leurs entrées.
Régressions directes : JniContextContract composition/contracts/resources ;
JniGroundContract geometry/contracts/resources ; JniCompositionContract
composition/resources ; JniPublicAgentRequestContract composition/ownership/consumers.
Windows/Linux JDK25/-Xcheck:jni, génération controls, gardes et Gradle/jar ciblés.
Arbres/objets/classes réutilisés ; aucune campagne globale ou copie SDK.
Résultat : 32/32 catégories ciblées Windows/Linux, quatre gardes JNI30/29,
aucun avertissement JNI ; Gradle/JAR composition/resources/consumers sur les deux OS.
Génération controls : 15 projections ; naming 60 couverts, 676 hors scope,
non-parsés [], aucun diagnostic. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-context).

<!-- Scope qualifié T172 P46 : façade de demande et arrêt configuré -->
JniPublicAgentRequestContract : composition/contracts/ownership/resources/consumers.
Vrais plans/sessions, captures profil/monde, limites publiques agrégées et entrée,
rapports d'arrêt natifs, refus atomiques, scopes/causes, threading/réentrance.
Régressions directes : JniContextContract composition/contracts/resources ;
JniStopRecoveryContract composition/contracts/resources ; JniPublicSessionContract
composition/ownership/consumers ; JniPublicProfileContract resources/consumers.
Le décodeur/lookup de modèle partagé avec steering impose aussi
JniPublicPhaseContract composition/resources/consumers.
Le générateur controls modifié est couvert par test_controls_generation.py.
Windows/Linux JDK25,
-Xcheck:jni, gardes, Gradle/jar et format/naming ciblés ; mêmes arbres/classes,
aucun SDK/archive/campagne globale.
Résultat : 38/38 catégories Windows/Linux, quatre gardes JNI29/28 et zéro
avertissement JNI. Windows Gradle/jar composition/resources/consumers et Linux
Gradle/jar composition passent ; génération controls vérifiée sur 14 projections.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-agent-request).
Profils/contextes/fabriques publics et retrait C/FFM restent dans P46.

<!-- Scope qualifié T172 P46 : sections publiques sur le résolveur commun -->
JniPublicSectionsRequestContract : composition/contracts/ownership/resources/consumers.
Sections scalaires/variables, choix réels, clés extensibles, repair et mouvements
atomiques, provenance et rapports complets. Précontrôle agrégé avant copies,
caps exacts/réduits, thread/réentrance et exécution après fermeture des profils.
Régressions directes : JniPublicMovementRequestContract composition/resources/consumers ;
JniPublicProfileRequestContract composition/resources ; JniProfileContract
composition/contracts/resources ; JniPublicProfileContract composition/consumers ;
JniPublicChoiceContract resources.
Windows/Linux JDK25/-Xcheck:jni ; gardes, Gradle/jar, format/naming ciblés.
Mêmes arbres/objets/classes ; aucun SDK/archive/campagne globale.
Résultat : 32/32 catégories Windows/Linux, quatre gardes JNI28/27, zéro
avertissement JNI. Windows Gradle/jar composition/resources/consumers passe,
avec composition finale revérifiée. Linux Gradle/jar composition passe.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-sections-request).
Façade entière et fabriques/contextes/demandes/DSL restent dans P46.

<!-- Scope qualifié T172 P46 : MovementRequest data-only dans le profil -->
JniPublicMovementRequestContract : composition/contracts/ownership/resources/consumers.
Sélection, objectif et génération natives, physique préservée, révisions et
permissions, sélection vide/absente, report natif et refus atomiques. Grant
conversion/résolution cumulé, caps exacts/réduits, scopes, causes et fermeture.
Régressions directes : JniSelectionContract composition/contracts/resources ;
JniProfileContract composition/contracts/resources ; JniPublicProfileRequestContract
composition/resources/consumers ; JniPublicProfileContract consumers.
Windows/Linux JDK25/-Xcheck:jni ; gardes, Gradle/jar, format/naming ciblés.
Mêmes arbres/objets/classes ; aucun SDK/archive/campagne globale.
Résultat : 30/30 catégories Windows/Linux, quatre gardes JNI27/26, zéro
avertissement JNI. Windows Gradle/jar composition/resources/consumers passe ;
Linux Gradle/jar composition passe. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-movement-request).
Façade entière, sections, fabriques et DSL restent dans P46.

<!-- Scope qualifié T172 P46 : demandes et rapports fixes des profils -->
JniPublicProfileRequestContract : composition/contracts/ownership/resources/consumers.
NavigationRequest entier (search/path, repair revision, héritage), provenance et
partage natifs, absence explicite, request-on-request refusé, child indépendant,
grant et caps exacts/réduits, thread/réentrance/fermeture et préparation physique.
Régressions directes : JniProfileContract composition/contracts/resources ;
JniPublicProfileContract composition/resources/consumers ; JniPublicSessionContract consumers.
Windows/Linux JDK25/-Xcheck:jni ; gardes de génération et Gradle/jar ciblés.
Mêmes arbres/objets/classes, seules cibles JNI/mismatch, format/naming ciblés.
Aucun SDK/archive/campagne globale. Fabriques et façade complète restent dans P46.
Résultat : 24/24 catégories Windows/Linux, quatre gardes JNI26/25, aucun
avertissement JNI. Windows Gradle/jar composition/resources/consumers et Linux
Gradle/jar composition passent.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-profile-request). Aucun compteur
global clos par ce raccord.

<!-- Scope qualifié T172 P46 : session publique et mondes de requête communs -->
JniPublicSessionContract : composition/contracts/ownership/resources/consumers.
Vraie réparation, changement de départ, arrêt observé, copie complète et atomique
des sorties, épisode de smoothing, suivi orienté et autorité existante. Révisions,
refus de grants/caps, scopes/thread/réentrance, première cause et fermeture.
Régressions directes : JniSessionContract composition/contracts/resources ;
JniPublicPlanContract composition/ownership ; JniPublicProfileContract consumers ;
JniFollowingContract consumers ; JniSmoothingContract consumers.
JniPublicPhaseContract ownership/resources/consumers couvre l'extraction des
conversions de trajectoire communes aux mondes de phase et de requête.
Windows/Linux JDK25/-Xcheck:jni, gardes compatibles avec la révision effective,
Gradle/jar ciblé ; mêmes arbres/classes/objets, aucun SDK/archive ou campagne globale.
Résultat : 32/32 catégories Windows/Linux, quatre gardes JNI25/24, zéro
avertissement JNI. Windows Gradle/jar composition/resources/consumers et Linux
Gradle/jar composition passent.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-session).

<!-- Scope qualifié T172 P46 : captures de profils et préparation de phases publiques -->
JniPublicProfileContract : composition/contracts/ownership/resources/consumers.
Choix réellement capturés et adoptés avec toutes leurs méthodes, décodage de
métadonnées profondes sans récursion/sélection Java, source et modèle sélectionnés,
préparation et continuation physiques, quotas de lecture/conversion cumulés,
overflow de caps refusé, causes, thread/réentrance et fermeture des entrées.
Régressions directes : JniProfileContract composition/ownership/resources ;
JniPublicChoiceContract composition/ownership/resources/consumers ;
JniPublicPhaseContract cinq catégories ; JniSteeringExecutionContract resources/consumers.
Windows/Linux JDK25/-Xcheck:jni, gardes JNI24/23 deux sens, composition Gradle/jar.
Mêmes arbres/objets/classes, cibles rgn_java/mismatch, format/naming ciblés ; aucun
SDK/archive ou campagne générale. Le profil public entier et les fabriques/DSL
restent dans P46. Résultat : 38/38 catégories ciblées, quatre gardes JNI24/23,
compositions Gradle/jar Windows (composition/resources/consumers) et Linux
(composition), zéro avertissement JNI. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-profile-choice-phase).

<!-- Scope qualifié T172 P46 : recettes et programmes publics sur captures natives -->
JniPublicChoiceContract : composition/contracts/ownership/resources/consumers.
Création, captures dès when/otherwise, snapshots canoniques, share/fermeture,
composition intégrée/registre, acquisition native unique, causes/scopes et phases
physiques Ground/Volume. Caps logiques/PMR/retained/work exacts et réduits.
Régressions directes : JniChoiceContract cinq catégories ;
JniChoiceCompositionContract composition/ownership/resources ;
JniPublicPhaseContract composition/ownership/resources/consumers ;
JniSteeringAttemptContract composition/ownership. Windows/Linux JDK25/-Xcheck:jni,
gardes JNI23/22 deux sens et composition Gradle/jar ciblée. Arbres/objets/classes
réutilisés, cibles rgn_java/mismatch, format/naming ciblés ; aucun SDK/archive ni
campagne générale. Les fabriques/profils et le retrait C/FFM restent dans P46.
Résultat : 38/38 catégories ciblées, quatre gardes et les compositions Gradle/jar
passent, zéro avertissement JNI. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-choice).

<!-- Scope qualifié T172 P46 : phase publique et modèles déclarés sous le grant conservé -->
JniPublicPhaseContract : composition/contracts/ownership/resources/consumers.
Préparation sans effet, commandes/reçus réels, modèles sampled et cubic, sélection
native simple/guards, frontières confirmées, continuation sous le grant initial,
registre par tentative, révision du monde, scopes, causes, thread/réentrance et caps.
Régressions directes : JniModelOwnersContract creation/resources/diagnostics ;
JniStandaloneSteeringContract composition/resources ; JniSteeringAttemptContract
composition/ownership ; JniPublicSteeringHostContract cinq catégories.
Windows/Linux JDK25/-Xcheck:jni, gardes JNI22/21 deux sens, composition Gradle/jar.
Arbres/objets/classes existants, cibles rgn_java/mismatch uniquement ; format/naming
ciblés. Pas de SDK/archive ni campagne générale. Les fabriques publiques et autres
façades de choix/profils restent dans P46. Résultat : 34/34 catégories, quatre
gardes JNI22/21 et compositions Gradle/jar passent, zéro avertissement JNI.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-phase).

<!-- Scope qualifié T172 P46 : vues publiques plan/exécution et registre de steering -->
JniPublicPlanContract : composition/contracts/ownership/resources/consumers.
Vrais plans/sessions/phases, suivi intégré/registre explicite, smoothing sous ses
3 formes, commandes/références/reçus, coordination et transferts régionaux.
Quotas input/PMR/work distincts, causes, thread/réentrance, fermeture et compteurs.
Régressions directes : JniSteeringContract cinq catégories ;
JniChoiceCompositionContract composition/ownership/resources ;
JniSteeringAttemptContract composition/ownership ; JniFollowingContract consumers ;
JniRegionalPlanContract consumers. Deux OS JDK25/-Xcheck:jni, JNI21/20 gardes
2 sens et composition Gradle/jar par OS. Mêmes arbres/objets/classes, cibles
rgn_java/mismatch, déclarations modifiées seulement ; format/naming ciblés.
Pas de SDK/archive/campagne kernel/Studio/Paper. Fabriques et choix/phases/profils
publics restent dans P46 ; la qualification des vues ne clôture pas la migration.
Résultat : 34/34 catégories Windows/Linux, quatre gardes et les compositions
Gradle/jar passent, zéro avertissement JNI. [Preuves](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-plan-execution).

<!-- Scope qualifié T172 P46 : opérations régionales communes et plafond de sampling -->
JniRegionalPlanContract, JniExecutionContract, JniStaticExecutionContract et
JniSteeringExecutionContract : cinq catégories existantes par comportement.
Rejouer transferts/scopes/quotas/retrait des allocateurs sur la surface Owner
commune ; vrais refus de session et de phase locale, caps de sampling issus des
configurations natives et refus des faux owners. Régressions directes
JniFollowingContract consumers et JniAvoidingExecutionContract ownership/resources.
Deux OS JDK25/-Xcheck:jni, garde JNI20/19 deux sens et jar/Gradle ciblé par OS.
Mêmes arbres/objets/classes, cibles rgn_java/mismatch et déclarations modifiées
uniquement. Aucun SDK/archive/campagne kernel/Studio/Paper. Ce raccord ne bascule
pas les fabriques publiques et ne clôture pas P46. Inclure la composition
JniStandaloneSteeringContract pour les plafonds propres aux configurations locales.
Résultat : 48/48 catégories ciblées Windows/Linux, quatre gardes JNI20/19 et deux
compositions Gradle/jar passent ; zéro avertissement JNI.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-common-regional-execution).

<!-- Scope qualifié T172 P46 : guide, registre intégré et source publique de suivi -->
JniFollowingContract cinq catégories composition/contracts/ownership/resources/consumers,
guides natifs avant/après admission, épisodes/revisions exacts, registre intégré
retenu sous PMR, source PathFollowing.ProgramSource réelle et acquisition paresseuse.
Scopes/thread/réentrance, causes, caps exacts/réduits et refus ignorés latched ;
vraie exécution/réparation après fermeture des entrées. Régressions directes du
RecipeView partagé : JniChoiceCompositionContract composition/ownership/resources ;
JniSteeringAttemptContract composition/ownership ; JniStaticExecutionContract
composition/ownership/resources. Total attendu : 26 cellules ciblées Windows/Linux.
Deux OS JDK25/-Xcheck:jni, JNI19/18 gardes deux sens et jar/Gradle par OS.
Mêmes arbres/objets/classes, cibles rgn_java/mismatch, javac -h seulement déclarations
changées ; formatter/naming ciblés. Aucun SDK/archive/campagne kernel/Studio/Paper.
Résultat : 26/26 cellules ciblées, quatre gardes JNI19/18 et deux compositions
Gradle/jar passent ; zéro avertissement JNI. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-following-inputs).

<!-- Scope qualifié T172 P46 : formes intégrées/hôte et rapports publics de smoothing -->
JniSmoothingContract cinq catégories : mêmes plans/sessions physiques, trois formes
intégrée/hôte/registre, clé HOST commune, rapport public réel, absence de registre
JNI temporaire ou nouveau grant. Refus de permissions/source/physique, causes et
scopes, callback unique/thread/réentrance, budgets exacts/réduits et compteurs.
Régressions directes JniStaticExecutionContract et JniSessionContract composition/resources.
Deux OS JDK25/-Xcheck:jni, garde JNI18/17 dans les deux sens et un jar/Gradle par OS.
Seuls javac -h NativePlan/NativeSession/NativeLibrary, cibles rgn_java/mismatch,
arbres/objets/classes existants. Formatter/naming ciblés ; pas de SDK/archive/campagne
kernel/Studio/Paper. Le propriétaire public entier et la fabrique restent dans P46.
Résultat : 18/18 cellules ciblées étendues aux trois formes, quatre gardes JNI18/17
et deux compositions Gradle/jar passent ; zéro avertissement JNI. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-smoothing-forms).

<!-- Scope qualifié T172 P46 : registre public de smoothing et consommateurs JNI -->
JniSmoothingContract cinq catégories composition/contracts/ownership/resources/consumers :
adaptateur SmoothingRegistry entier, ajouts et métriques natifs, vrais plans/sessions,
clé Unicode/NUL, capacités étrangères refusées, thread/fermeture/réentrance et causes,
caps exacts/réduits et contrôle mesuré sans retry. Régressions directes
JniStaticExecutionContract composition/resources et JniSessionContract composition/resources.
Deux OS JDK25/-Xcheck:jni ; garde JNI17/16 dans les deux sens si signature ajoutée ;
une composition Gradle/jar par OS. Mêmes arbres/objets, cibles rgn_java/mismatch,
formatter/naming ciblés ; aucun SDK, archive ou campagne kernel/Studio/Paper.
La fabrique publique C25 ne bascule pas avant fermeture de ses consommateurs.
Résultat : 18/18 cellules ciblées, quatre gardes JNI17/16 et deux compositions
Gradle/jar passent ; zéro avertissement JNI. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-public-smoothing-registry).

<!-- Scope T172 P46 : bascule de la fabrique publique du registre de lissage -->

Exécuter les cinq catégories de `SmoothingRegistryContract` et les régressions
directes de `JniSmoothingContract` sur Windows et Linux avec JDK25/-Xcheck:jni.
Comparer création, ajout et inspection au paquet JNI78/C34 sur les préfixes,
les clés UTF-8 et les plafonds exacts. Conserver les bancs C du registre, le
chargement du paquet et les vérifications croisées JNI78/JNI79. Réutiliser
les arbres CMake et les paquets existants. Contrôler le retrait des projections
du JAR et la composition avec les plans et sessions Ground et Volume.

<!-- Scope qualifié T172 P46 : résolution de guide régional et origine d'arrêt -->
JniRegionalPlanContract cinq catégories, nouveaux guides A* réels/local/port et
origine après arrêt/transfert, capture avant FOUND/source étrangère/stale, callbacks/cause/
scope/thread/réentrance, caps guide/lookup/PMR/work exacts/réduits et
changement de révision pendant load. Guide capturé une fois sous le grant du query,
query fermé, puis guide fermé après préparation. Régressions JniRawQueryContract
composition/ownership/resources/failures/mutations ; JniStaticExecutionContract
composition/ownership/resources ; JniMovementSourceContract ownership/resources ;
JniPublicExecutionSnapshotsContract consumers ; JniExecutionContract,
JniSteeringExecutionContract et JniAvoidingExecutionContract composition/ownership
pour le scope technique mutualisé. Deux OS JDK25/-Xcheck:jni,
JNI16/C25 gardes deux sens et composition Gradle/jar par OS. Générateur controls :
mutations/drift/owners refusés, nouvelles projections réellement consommées ;
aucun nouveau frontend. Cibles rgn_java/mismatch, mêmes arbres/objets, pas de SDK,
archive ou campagne kernel/Studio/Paper. Formatter/naming ciblés.
Résultat : 44/44 cellules ciblées, quatre gardes et deux compositions Gradle/jar
passent. Guide : payload 96 octets, contrôle 432 ; plan 1 712 ; pic PMR partagé
des fenêtres 2 048 à 4/12 passages. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-regional-guide).

<!-- Scope qualifié T172 P46 : peers appliqués et grant explicite de conversion -->
JniAvoidingExecutionContract : composition/contracts/ownership/resources/consumers,
peers réels des trois owners, budgets exacts/un court séparés du grant physique,
mutation/fermeture/thread/réentrance, refus avant effet et métriques après refus.
JniCoordinatedContract cinq catégories : snapshots/branches/windows inchangés dans
préparation/continuation. Régressions directes JniExecutionContract,
JniStaticExecutionContract et JniSteeringExecutionContract composition/ownership ;
JniPublicExecutionSnapshotsContract consumers. Deux OS JDK25/-Xcheck:jni, JNI15/C25,
gardes deux sens, une composition Gradle/jar par OS. Cibles rgn_java/mismatch,
headers des seules déclarations changées, objets réutilisés. Aucun kernel,
Studio/Paper/SDK/archive ; formatter write/check et naming des TU affectées.
Résultat : 34/34 cellules ciblées, quatre gardes de compatibilité, deux compositions
Gradle et consommateurs des jars après nettoyage passent ; zéro avertissement JNI.
Le contrat supplémentaire pending-peer passe sur les deux OS. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-applied-peer-conversion).

<!-- Scope qualifié T172 P46 : exécution JNI commune aux trois owners -->
Huit opérations et propositions avec évitement affectées. Cinq catégories ciblées
composition/contracts/ownership/resources/consumers de JniExecutionContract,
JniStaticExecutionContract et JniSteeringExecutionContract : effets/reçus réels,
absent avant admission, budgets exacts/réduits, scope/thread/réentrance et causes,
interruption/fermeture. Régressions directes JniAvoidingExecutionContract cinq
catégories, JniPublicExecutionSnapshotsContract ownership/consumers,
JniRegionalPlanContract consumers et JniFollowingContract consumers. Ajouter le
refus d'un faux Owner aux defaults communs, fermeture réentrante pendant sampling,
et vérifier la conservation du grant distinct de session. Deux OS JDK25/-Xcheck:jni,
JNI14/C25 avec gardes deux sens. Cibles rgn_java/rgn_java_abi_mismatch, headers des
seules déclarations modifiées. Une composition Gradle/jar par OS. Aucun kernel,
Studio/Paper/SDK ou archive brute ; formatter/naming TU affectées et Java ciblé.
Avant suppression, inspecter CMake/CI/scripts/docs/fixtures pour les anciennes
entrées privées et retirer leurs déclarations/exportations ensemble.
Résultat : 48/48 cellules ciblées passent, quatre gardes de compatibilité et
exports effectifs vérifiés, deux compositions Gradle, zéro avertissement JNI. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-common-execution).

<!-- Scope qualifié T172 P46 : fenêtres régionales JNI réelles -->
JniRegionalPlanContract composition/contracts/ownership/resources/consumers :
chargement hôte d'une/deux régions et port avec modèles natifs, recherche physique,
transfert sous une autorité, refus/stale/missingData, causes et scopes expirés,
fermeture des entrées après capture, thread/réentrance, cap source/provider/plan
exact/un court et work/loadBytes réduits sans renouvellement, reçus inconnus puis
règlement et continuation. Régressions directes JniStaticExecutionContract
composition/ownership/resources et JniMovementSourceContract ownership/resources ;
JniPublicExecutionSnapshotsContract consumers. Générateur existant controls :
mutations de déclarations, projections scalaires inchangées, drift/owners inconnus
refusés et inventaire possédé. JNI13/C25 si nouvelles signatures, garde deux sens.
Deux OS JDK25/-Xcheck:jni, cible rgn_java et mismatch explicitement ; arbres/objets
réutilisés, aucun SDK/archive/campagne noyau/Studio/Paper. Format/naming ciblés,
Java tokens/imports/idempotence. Une composition Gradle/jar par OS après builds.
Résultat : 22/22 cellules directes, quatre gardes de compatibilité et deux
compositions Gradle passent. Pic partagé 2 048 octets à 4 et 12 fenêtres ;
contrôle du plan 1 688 octets. IDs joints hors 62 bits et mondes distincts refusés
avant effet. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-regional-plan).

<!-- Scope qualifié T172 P46 : captures minimales du plan JNI -->
JniStaticExecutionContract composition/contracts/ownership/resources/consumers :
fermer demande/profil/contexte avant le premier advance ; recherche custom et
retrait des registres, sources hôtes et Ground natif, admission/commandes/reçus,
snapshots après fermeture, handleBytes mesuré et cap exact/un octet court,
grant d'origine conservé. JniStopRecoveryContract composition : fermer preuve,
modèle de raccord, demande et contexte avant la préparation du plan statique,
puis parcours réel depuis l'arrêt. Régressions directes JniRegistrySelectionContract
ownership et JniPublicExecutionSnapshotsContract consumers. Deux OS JDK25/-Xcheck:jni,
cible rgn_java seulement, arbres existants ; aucun javac -h/SDK/archive/campagne
noyau/Studio/Paper. Formatter C++ write/check, nommage TU plan avec compilation
database existante ; Java formatage ciblé, tokens/imports/idempotence.
Exécuter ensuite seulement testJniStaticExecutionCompositionJava via le vrai
runner Gradle/jar sur chaque OS, compileJava/buildProduct/generateFfm exclus :
classes et bibliothèque de ce lot déjà construites, aucun SDK réinstallé.
Résultat : 16/16 cellules directes et deux compositions Gradle passent ; contrôle
2 192 → 1 632 octets/plan sur les deux OS. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jni-minimal-plan-captures).

<!-- Scope qualifié T172 P46 : engagements et preuves d'arrêt publics JNI -->
JniPublicExecutionSnapshotsContract composition/contracts/ownership/resources/consumers :
captures publiques plan/session/steering, bounds natifs après fermeture du parent,
facts après close, capacités non forgeables, thread/réentrance/causes et scopes,
contrôles exact/un court, travail/scratch explicitement bornés, puis commitment
coordonnée et nouvelle recherche après arrêt via les vrais owners existants.
Régressions directes JniExecutionContract ownership/resources, JniStopRecoveryContract
composition/ownership et JniCoordinatedContract consumers ; deux OS JDK25/-Xcheck:jni.
Java seulement : six sources produit nouvelles/modifiées et fixture ciblée,
bibliothèques/classes JNI12/C25 existantes, aucun javac -h/build natif/générateur,
SDK, kernel, Studio ou Paper. Format Java/tokens/imports/idempotence ; pas d'archive.

<!-- Scope courant T172 P46 : proposition avec évitement sous owner JNI existant -->
JniAvoidingExecutionContract composition/contracts/ownership/resources/consumers :
plan statique et session avec vrai suivi orienté/ORCA, Independent/Coordinated réels ;
refus natif conservé pour une phase directe sans politique. Refus de conversion
avant commande, scopes/thread/fermeture/réentrance/causes, engagements empruntés,
grant d'exécution exact/un court sans renouvellement, absence d'admission à zéro,
commandes/reçus inconnus puis règlement et arrêt confirmé. Régressions directes :
JniStaticExecutionContract et JniExecutionContract composition ; les cinq catégories
JniCoordinatedContract après paramétrage de sa fixture (valeurs par défaut conservées),
JniFollowingContract composition après ajout du paramètre de configuration de test,
JniSteeringExecutionContract resources ; JniChangesContract generation et
compatibilité JNI12 dans les deux sens. Deux OS, JDK25/-Xcheck:jni, cibles
rgn_java/rgn_java_abi_mismatch seulement. Formatter/naming TU nouvelle, compilation
des Java modifiés/consommateurs ciblés, aucun kernel/Studio/Paper/SDK ni archives.
Les fabriques publiques restent à basculer avec toutes leurs opérations, aucun
succès SDK déduit du lot.

<!-- Scope courant T172 P46 : callbacks physiques et valeurs publiques sur JNI -->
JniPublicSteeringHostContract composition/contracts/ownership/resources/consumers :
vrai SteeringPhase.Host/Boundary/Trajectory, champs/tolérances/contacts, commandes
et reçus publics appliqués, source/frame publiés, modèles/authority existants.
Refus de couverture/source/null/exception, clés de statut fermées et reçus non
représentables, expiration/thread/réentrance, débit host + queries natifs exact/
réduit, frontière/continuation et arrêt/reçu inconnu. Régressions directes :
JniStandaloneSteeringContract et JniSteeringExecutionContract cinq catégories,
JniExecutionContract composition et JniFollowingContract consumers. Deux OS,
JDK25/-Xcheck:jni ; Java seul, bibliothèques/classes JNI11/C25 existantes, aucun
buildNative/générateur/kernel/Studio/Paper ni copie SDK. Format Java et contrôles
tokens/imports/idempotence ; pas de rapport brut ou cache répété.

Complément build avant exécution : sept fixtures JNI récentes manquaient à
contractSources ; nouveau Host public ajouté au même inventaire. Catalogue de
familles/catégories commun aux includes et tâches existantes bindingTest.
Vérifier compileBindingContractJava Java seul sur Windows/Linux en excluant
: rgn-java-bindings:generateFfm et toute exécution native ; dry-run d'une tâche
par famille/catégorie ajoutée. Aucun lancement des autres campagnes. Le nouvel inventaire Jni*Contract.java est
un input Gradle même lorsqu'une fixture n'est pas encore déclarée : tester le
refus avec un fichier de probe temporaire, puis le supprimer et compiler le
source set sans natif. Exécuter seulement la composition Host via la vraie tâche
Gradle/jar sur les deux OS ; les autres scénarios restent dans la matrice directe.

<!-- Scope courant T172 P46 : registre et recette par tentative de steering -->
JniSteeringAttemptContract composition/contracts/ownership/resources/consumers :
registre fourni et initial avec la même clé mais résultats différents, recettes
liées nativement, absence de mutation retenue, recettes/programmes incompatibles,
refus avant endpoint/effet, callbacks/scopes/causes, fermeture et thread,
quotas exact/un court, reçus et continuation sous la même autorité/grant.
Régressions directes JniStandaloneSteeringContract et JniSteeringExecutionContract
(cinq catégories chacun), JniChoiceCompositionContract consumers,
JniFollowingContract et JniPopulationContract consumers, JniChangesContract generation,
compatibilité JNI11 deux sens. Deux OS, JDK25/-Xcheck:jni ; cibles rgn_java/rgn_java_abi_mismatch,
classes modifiées et leurs seuls consommateurs directs, pas de kernel/Studio/Paper
ou copie SDK. Formatter write/check, nommage TU request/execution avec bases
existantes, Java tokens/imports/idempotence, pas de sortie brute conservée.

<!-- Scope courant T172 P46 : phase physique independante sans profil factice -->
Kernel rgn.steering-execution-contracts : cinq categories standalone nouvelles
et regressions ground/volume/authority/resources/continuation-receipts,
owned-program, direct-avoidance-configuration, coast-contracts, continuation-permits.
Seule cible de test native modifiee reliee au rgn_kernel ; arbres Windows/Linux
existants, pas d'install/copie SDK/campagne generale.
JNI : JniStandaloneSteeringContract composition/contracts/ownership/resources/consumers,
JniSteeringExecutionContract cinq categories, JniChoiceCompositionContract consumers,
JniFollowingContract consumers, JniPopulationContract consumers ; JniChangesContract generation, compatibilite JNI10
chargeur dans les deux sens. JDK25/-Xcheck:jni ; compilation sources modifiees/
consommateurs directs, headers native modifiees et chargeur ; bibliotheques JNI seules.
Producteur commun : huit racines, entree generee depuis C++/capture Choice reelle,
drift scalaire/owner inconnu/derive publique refuses, verification Gradle deux OS.
Formatter et naming TUs modifies/headers atteints, scopes non parses explicites.
Les tests ne reduisent pas les exigences : ORCA, coasting, recus, interruption,
frontiere et absence de budget de recherche fabrique dans la phase locale.

<!-- Scope courant T172 P46 : composition des choix independants JNI -->
JniChoiceCompositionContract composition/contracts/ownership/resources/consumers :
cinq categories Windows/Linux JDK25/-Xcheck:jni ; branch native unique, recette
et programme, Axes paresseux/scopes expires/thread, refus sans fallback et cause,
consommation negative/ignoree, bornes exact/un court et cumul keys/work/bytes.
Regressions JniChoiceContract cinq categories, JniSteeringContract cinq categories,
JniSteeringExecutionContract consumers est imbrique dans le nouveau consumer,
sans JVM dupliquee ; JniChangesContract generation et garde
JNI9/C25 deux sens. Controls commun sept racines/public drift/unknown owner et
option scalaire refusees ; verifyGeneratedControls deux OS. Compilation seules
sources Java modifiees et consommateurs directs, headers des nouvelles declarations
et du chargeur ; cibles rgn_java/rgn_java_abi_mismatch. Formatter/naming scopes
modifies, pas de SDK/campagne/archives. Source/utilisateur steering.txt preservee.

<!-- Scope courant T172 P46 : projection generee des statistiques de profil -->
Producteur controls commun : records scalaires/copies optionnelles, evolution
C++ suivie par Java/codec, record public incompatible et owner inconnu refuses,
publication bornee/stale/retrait. verifyGeneratedControls Windows/Linux.
JniProfileContract et JniProfileSetupContract cinq categories chacun ;
JniProfileSmoothingContract resources/consumers ; JniMovementSourceContract
consumers ; JniChangesContract generation ; compatibilite JNI8/C25 deux sens.
JDK25/-Xcheck:jni ; javac declarations et tous leurs consommateurs directs
identifies par references NativeProfile, -h NativeProfile/NativeLibrary,
rgn_java/rgn_java_abi_mismatch seuls. Comparer phases presentes/absentes et
compteurs, faire passer les vrais owners/callbacks/quotas et DSL Ground/Volume.
Formatter C++/Java et naming TU modifiees ; ni SDK ni archives/campagne generale.

<!-- Scope courant T172 P46 : declarations smoothing partagees -->
JniProfileSmoothingContract composition/contracts/resources/ownership/consumers,
cinq categories Windows/Linux JDK25/-Xcheck:jni : Parameters + AlgorithmKey,
ordre/multicopie et familles, gradient/natural, refus avant lecture sous cap,
plafonds locaux et globaux exacts/un court, permissions avant conversion ;
vrais consumers smoothing physiques et DSL public. Regressions JniProfileContract
cinq categories, JniSmoothingContract composition/contracts/ownership/resources,
JniMovementSourceContract consumers, JniProfileAlgorithmContract resources.
Le consumer du nouveau lot execute JniSmoothingContract consumers et le banc
public ProfileCompositionContract ; ne pas dupliquer ces JVM dans la matrice. JniChangesContract
generation, compatibility/ancien loader dans les deux sens. javac modifies et
consommateurs directs ; headers NativeProfile/NativeLibrary, cibles rgn_java/
rgn_java_abi_mismatch uniquement, JNI7/C25. Controls cinq records : mutation
scalaire, owner inconnu refuse, publication bornee ; verifyGeneratedControls
Windows/Linux. Les tailles du profil viennent du C++, pas de constantes Java. Formatter/naming cible/Java imports.
Pas de SDK, executables kernel/Studio ni archives.

<!-- Scope courant T172 P46 : strategies et reparations differees par couche -->
JniProfileAlgorithmContract values/contracts/resources/ownership/consumers :
cinq categories etendues Windows/Linux JDK25/-Xcheck:jni. Root/profile/request
search et common/profile/request repair, provenance, permission avant conversion,
roles invalides, caps agreges et grant non renouvele. consumers inclut le banc
public ProfileCompositionContract et JniSessionContract consumers (root LPA* type).
Regressions JniProfileContract cinq categories ; JniProfileSetupContract
resources/consumers ; JniContextContract, JniMovementSourceContract et
JniFollowingContract consumers seulement. JniChangesContract generation et
compatibilite chargeur dans les deux sens. javac seuls fichiers modifies et
consommateurs directs ; headers NativeProfile/NativeLibrary, cibles rgn_java/
rgn_java_abi_mismatch, JNI6/C25. Formatter write/check, naming TU modifies,
Java tokens/imports. Pas de SDK/campagne generale/archives.

<!-- Scope courant T172 P46 : selection algorithmique commune au builder/JNI -->
JniProfileAlgorithmContract : values/contracts/resources/ownership/consumers,
cinq categories Windows/Linux JDK25/-Xcheck:jni. Builder public FFM conserve son
writer ; valeur differée sans FFM commune au profil JNI, enums/litteraux,
roles invalides, quotas key/work, consommation physique et provenance.
Regressions : JniProfileContract et JniProfileSetupContract cinq categories ;
ProfileCompositionContract categories confirmees dans sa main avant execution.
JniChangesContract generation et JniCompatibilityContract + ancien loader JNI4
pour la garde JNI5/C25. javac sources modifiees et headers NativeProfile/NativeLibrary ;
cibles rgn_java/rgn_java_abi_mismatch uniquement. Formatter/naming cible,
Java format/tokens/imports. Arbres reutilises, pas de SDK/campagne/archive.

<!-- Scope courant T172 P46 : selection et profil sous grant natif commun -->
JniProfileSetupContract composition/contracts/ownership/resources/consumers :
cinq categories Windows/Linux JDK25/-Xcheck:jni. Meme Input et resultats que
capture explicite + create ; quotas cumules exacts/un court/zero, cap selection
et conversion du profil ; refus double input, source fermee/thread/reentrance ;
choix steering partage, fermeture des setup/catalogue et vraie preparation.
Regressions directes : JniSelectionContract cinq categories, JniProfileContract
cinq categories, JniPublicCatalogueContract resources/consumers.
javac classes/fixtures modifiees, -h NativeProfile seulement ; cible rgn_java.
Formatter write/check, nommage TU modifies et headers, Java tokens/imports.
JNI4/C25 additifs, pas de nouveau SDK, executables kernel/Studio ou archives.

<!-- Scope courant T172 P46 : facades catalogue et selection -->
JniPublicCatalogueContract composition/contracts/ownership/resources/consumers :
cinq categories Windows/Linux JDK25/-Xcheck:jni. Creation/derive/share/inspect,
selection setup distincte du snapshot, caps nuls/exacts/un court et UTF-8,
copies immuables, absence/erreurs de type, close/thread/reentrance, vrais modeles,
capture de selection et profil sous quotas explicites. Regressions directes :
JniCatalogueContract et JniSelectionContract composition/contracts/ownership/resources/consumers ;
JniPublicModelContract consumers ; JniProfileContract ownership/consumers.
Producteur controls quatre records, drift scalaire/owner inconnu/publication,
verifyGeneratedControls Windows/Linux. Cible rgn_java uniquement, javac fichiers
modifies et -h NativeCatalogue/NativeSelection seulement, JNI4/C25 additifs.
Formatter write/check, naming TU modifies et headers; Java format/tokens/imports.
Arbres et bibliotheques reutilises, pas de SDK/campagne/archives.

<!-- Scope courant T172 P46 : projections catalogue JNI -->
JniCatalogueContract composition/contracts/ownership/resources/consumers :
5 categories Windows/Linux JDK25/-Xcheck:jni. Lectures/captures zero/exact/un
octet court, UTF-8 supplementaire/NUL/malforme, plafond entree+sortie cumulatif,
durations, absence sans owner, info copiee et retention physique independante.
Regressions directes JniPublicModelContract consumers et JniSelectionContract
ownership/consumers, JniModelOwnersContract creation/resources/diagnostics
pour le publisher Info commun. Producteur controls : quatre declarations C++,
derivee de champ, type opaque refuse, publication/stale ; verifyGeneratedControls
sur les deux OS. javac fichiers modifies + -h NativeCatalogue/NativeLibrary seulement, cible
native rgn_java et fixture rgn_java_abi_mismatch seulement. JniChangesContract
generation + JniCompatibilityContract sur chaque OS : JNI4/C25, ancien JNI3
refuse avant entree ABI C, chargement courant et refus repetes. Formatter C++ write/check, naming des TU modifies,
Java format/tokens/imports/idempotence. Pas de SDK, campagne generale ou archive.
Les anciennes fixtures qui passaient wire=0 pour ce champ ignore donnent
desormais une borne explicite ; les nouveaux refus zero sont testes.

<!-- Scope qualifie T172 P46 : modeles publics et controles partages -->
JniPublicModelContract : creation/ownership/resources/diagnostics/consumers,
cinq categories Windows/Linux JDK25/-Xcheck:jni. Traces et modeles Hosted reels,
rapports/caps, captures par preparations/catalogue/selection, close racine refuse,
retrait unique, causes et refus thread/reentrance/types. Regressions directes :
JniModelOwnersContract creation/captures/physics/resources/diagnostics ;
JniCatalogueContract et JniSelectionContract : composition/contracts/ownership/resources/consumers,
noms et branches confirmes. JniProfileContract ownership/consumers seulement
pour les captures qui consomment ces definitions. Producteur controls partage : derives trois records, type opaque
refuse, publication/stale ; verifier controls par OS. Ground/Volume resources
et consumers seulement, apres renommage outil/sortie commune. Cible rgn_java,
javac fichiers modifies et -h NativeModel seulement. Arbres/outils reutilises,
pas de SDK ni campagne generale. Formatter/naming cible/imports/tokens.
Ce lot ne bascule pas les fabriques publiques avant leurs consumers.

<!-- Scope qualifie T172 P46 : facade Volume partagee -->
JniPublicVolumeContract : geometry/contracts/resources/ownership/consumers,
cinq categories Windows/Linux JDK25/-Xcheck:jni. Vrais volumes natifs et externes,
quatre requetes, caps exacts/zero, callback visit cumulatif et refus ignore,
captures/contextes physiques et fermeture publique refusee, statuts/causes et
thread/reentrance. Regressions directes JniVolumeContract : geometry/contracts/ownership/resources/callbacks ;
JniExternalVolumeContract : geometry/contracts/ownership/resources/consumers ;
JniPublicGroundContract resources et consumers (producteur de controles partage).
Producteur geometry et verifier geometry sur les deux OS ; autres familles
inchangees. Javac classes touchees et -h NativeVolume seulement ; cible rgn_java
dans les arbres reutilises. Formatter/naming cible, imports/tokens Java.
Aucun SDK, campagne generale, rapport brut ou duplication de partition.

<!-- Scope qualifie T172 P46 : facade Ground partagee -->
Premier consumer GroundMesh complet : raster/import/reuse/inspection/pages et
capture reelle Ground dans NativeContext. JniPublicGroundContract : topology,
resources, ownership, consumers, contracts ; JniGroundContract (geometry/contracts/ownership/resources/consumers) et
JniContextContract (composition/contracts/ownership/resources/consumers). Producteur geometry controls :
derive record et codec des declarations, refuse types/champs non classes,
publisher borne/stale/retrait. Verifiers des seules dependances modifiees.
Javac des seuls fichiers modifies et -h NativeGroundMesh seulement ; rgn_java
dans les arbres Windows/Linux retenus, -Xcheck:jni. Aucun SDK/kernel/Studio,
pas de rapports bruts. Formatter/naming cible, controle imports/tokens Java.
Pas de bascule de fabrique publique avant ses consumers restants.

<!-- Scope qualifie T172 P46 : roles de registres dans les contextes JNI -->
Valeur C++ RegistrySelection, record/codecs generes, quatre fabriques de contexte
Ground/Volume/composition/source hote. Cinq categories composition/ownership/
resources/failures/consumers : registres distincts, roles absents, cle inconnue
sans fallback, captures apres fermeture interne et refus de close public,
type efface/ferme/thread/reentrance, controles reels et plans/sessions physiques.
Reutiliser les fixtures JNI ; regressions directes JniContextContract,
JniMovementSourceContract et JniCompositionContract, cinq categories/OS
composition/contracts/ownership/resources/consumers, noms et branches confirmes.
Lot propre : JniRegistrySelectionContract, composition/ownership/resources/failures/consumers.
Regression session : JniSessionContract composition/ownership seulement.
Outils : producteur search, verification search/incremental/raw/changes ; seuls
search et ses dependances generees changent, changes identique. Javac cible et
header NativeContext seulement ; unique cible rgn_java dans arbres existants.
Windows/Linux JDK25/-Xcheck:jni, pas de SDK/kernel/Studio ou rapports bruts.
Formatter C++ write/check, naming TU touches et Java format/tokens/imports.

<!-- Scope qualifie T172 P46 : raccord des contrats de registres sur JNI -->
SearchRegistryContract et IncrementalRegistryContract, cinq categories chacun
composition/contracts/resources/ownership/publication, selection de fabrique
interne au test pour JNI puis mode public FFM conserve ; attentes inchangees.
Captures custom et integrees, close refuse puis utilisable, quotas/retirements,
publication et mutations ; pas de fabrique publique alternative. Ajouter capture
de vrai contexte dans les fixtures JNI existantes pour verifier l'observation.
Regressions directes JniSearchFactoriesContract et JniIncrementalFactoriesContract,
cinq categories chacun/OS ; JniRawQueryContract si projection/header partage touche.
Windows/Linux JDK25/-Xcheck:jni, uniquement rgn_java/classes existants. Javac cible,
headers FactoryJni modifies seulement ; regeneration search puis incremental/raw
pour leurs entrees partagees, changes doit rester identique. Gardes producteurs
modifies, verifiers quatre familles ; format C++ write/check et nommage TU touches.
Aucun SDK/kernel/Studio, rapport brut ou nouveau protocole de handle/lifecycle.
Apres ecarts publics verifies : causes de creation sur owners echoues, premiere
cause de close par query et confinement du snapshot de delegate. Regressions
directes SearchQueryContract et IncrementalQueryContract JNI : contracts/ownership/
publication seulement, puis ownership de JniMovementSourceContract (capture reelle).
Call/publisher/NativeOwner restent inchanges ; la collecte de diagnostic de
retirement ne doit rien allouer apres liberation du peer et ne pas remplacer
une cause historique par celle d'une autre query.

84/84 executions ciblees passent Windows/Linux, plus compatibilite, verifiers,
gardes producteurs et nommage/style ; docs/build.md#jni-public-registry-adapters.
La preparation ne bascule pas les fabriques publiques ni leurs contextes C/FFM.

<!-- Scope qualifie T172 P46 : adaptateurs incrementaux des interfaces publiques -->
IncrementalQueryContract cinq categories search/contracts/resources/ownership/
publication, mode JNI explicite interne au test ; memes attentes publiques,
aucune fabrique publique alternative ou modification des attentes FFM custom.
NativeRawQuery et NativeChanges uniques, changements immuables sans recopie.
Regressions directes JniRawQueryContract et JniChangesContract, cinq categories
chacun Windows/Linux JDK25/-Xcheck:jni ; SearchQueryContract cinq categories si
projection publique commune extraite. Compiler seulement classes modifiees,
sorties changes et headers ChangesJni ; verifier les quatre familles sans SDK.
Seule cible rgn_java dans les arbres existants ; aucun kernel/Studio/package.
Producteur changes si sa projection change ; format C++ write/check, naming
TU touches, Java format/tokens/imports/idempotence. Tester caps de wire derives
du C++, refus avant adoption, mutations apres adoption, cause et garde croise.
Le meme IncrementalQueryContract est rejoue dans son mode public FFM conserve,
cinq categories par OS, regression directe de sa selection de fabrique de test.
50/50 categories passent Windows/Linux, plus compatibilite, quatre verifiers,
producteur changes et nommage cible ; docs/build.md#jni-public-incremental-adapters.
La preparation ne qualifie pas les fabriques publiques encore sur C/FFM.

<!-- Scope qualifie T172 P46 : facade publique SearchQuery vers JNI -->
SearchQueryContract existant, cinq categories search/contracts/resources/ownership/
publication, Windows/Linux JDK25/-Xcheck:jni, vrai rgn_java ; enrichir assertions
sur backend reel et metriques, conserver les attentes de securite et publication.
Le garde natif commun est extrait apres echec verifie FFM->JNI ; ajouter la
regression inverse JNI->FFM aux ownership publics. Valeurs pures/scopes et retour
a la progression normale couverts. Le header commun impose la recompilation des
TU dependants, mais seule la cible rgn_java est demandee ; pas de tests globaux.
Regressions directes : JniRawQueryContract cinq categories et SearchRegistryContract
cinq categories (custom FFM encore consomme), par OS. Aucun test global/SDK/Studio.
Generer raw/search/incremental explicitement apres modification de l'input public
SearchQuery.java ; outputs search/incremental doivent rester identiques hors
manifestes. Changes reste inchange. Verifier producteurs affectes si leurs
emissions changent, sinon raw derive seulement. Gradle/CMake verifiers 4 familles.
Javac -cp/-d sources Java modifiees + sorties raw ; javac -h seulement RawJni
nouvelle declaration. CMake --target rgn_java --parallel 2, liaison avant JVM.
Pas de compileJava global, buildNative, regenerateFfm ou campagne kernel.
Formatter write/check, naming TU raw modifies/CDB existante, Java format/tokens/
imports/idempotence ; stages/naming temporaires retires apres controle canonique.

30/30 categories passent Windows/Linux, plus compatibilite, quatre verifiers,
producteur raw et style/nommage cibles ; docs/build.md#jni-public-static-query.
Le raccord des autres facades, registres/contextes et le retrait C/FFM restent ouverts.

<!-- Scope qualifie T172 P46 : queries JNI brutes et sources hotes -->
Nouveau JniRawQueryContract : cinq categories composition/ownership/resources/
failures/mutations, Windows puis Linux JDK25/-Xcheck:jni ; vrai rgn_java seul.
Recherches A*/Dijkstra, reparations LPA*/D* Lite/D*, sources Java discretes,
registres integres/custom existants, copie complete, scopes et captures,
exception/null/refus, graphes immuables et grants candidats sans rollback fictif.
Regressions directes : JniSearchFactoriesContract et JniIncrementalFactoriesContract,
cinq categories chacun/OS. Aucun algorithme Java ni banc moteur supplementaire.
Generer raw.py explicitement avec SWIG local/Clang WSL ; verifier raw/search/
incremental/changes via Python/Gradle/CMake. Les sources des trois familles deja
qualifiees doivent rester identiques. Garde derive raw et compatibilite JNI3/C25.
Javac -cp/-d seulement pour NativeRawQuery et les quatre Java raw
generes (dont RawCallbacks, miroir manuel retire) ; javac -h seulement sur RawJni.java. Tests dans bindingContract/{OS}.
CMake --build native/{OS} --target rgn_java --parallel 2, liaison terminee avant
JVM distinctes. Pas de compileJava massif, buildNative, SDK, Studio ou kernel.
Formatter write/check et nommage des deux nouveaux TU/headers avec CDB existante.
Java tokens/imports/idempotence ; stages/naming temporaires retires apres controle.
30/30 categories distinctes passent, plus derive/publisher, compatibilite,
verifiers et nommage cible ; docs/build.md#jni-raw-queries. Facades publiques ouvertes.

<!-- Scope qualifie T172 P46 : factories incrementales generees et consommateurs -->
Nouveau JniIncrementalFactoriesContract, cinq categories composition/ownership/
resources/failures/mutations, Windows puis Linux JDK25/-Xcheck:jni, vrai rgn_java.
Delegation vers LPA*/D* Lite/D* natifs, graphes physiques, changements partages,
update/reanchor/refresh apres arret confirme, refus avant adoption et erreur
irreversible apres adoption ; scopes/workspaces, fermeture apres premiere erreur.
Reutiliser Fixture Session et Stopped, pas de solveur Java ni nouveau runner moteur.
Regressions directes : JniSearchFactoriesContract cinq categories et
JniSessionContract cinq categories par OS ; comparer sources changes inchangees.
Apres generation des trois familles : javac -cp/-d sur main/{OS} pour les seules
sources Java changees et cinq sorties Java incrementales ; javac -h uniquement
sur IncrementalJni.java pour son nouveau header. Les autres declarations native
ne changent pas, donc ne pas reemettre tous leurs headers. Verifier Gradle avec
verifyGeneratedChanges/verifyGeneratedSearch/verifyGeneratedIncremental --offline.
Puis cmake --build native/{OS} --target rgn_java --parallel 2 seulement. Liaison
terminee avant JVM distincte par categorie. Compiler les tests modifies avec
javac -cp/-d sur bindingContract reutilise ; pas de SDK, package, buildNative ou
executable kernel/Studio.
Outils : producteurs/derive des familles incrementale et statique, regression
changes ; verifier les trois manifestes Gradle/CMake, ABI et sorties possedees.
Formatter C++ epingle, naming avec bases configurees et TU modifies seulement,
Java tokens/imports/idempotence. Aucun lot entier suppose qualifie avant resultats.
30/30 categories distinctes passent Windows/Linux, plus gardes producteurs,
compatibilite, format et naming cible ; docs/build.md#generated-incremental-factories.

<!-- Scope qualifie T172 P46 : storage de factories commun, raccord incremental -->
Refactor runtime FactoryLifecycle.Storage<S extends AutoCloseable> utilise par
la vraie query statique, pas de nouveau protocole d'owner ou factory factice.
Retirement type Storage dans le descripteur JNI genere. Cinq categories
JniSearchFactoriesContract (composition/ownership/resources/failures/delegation),
avec null State/report, exception et retour de slot ; regressions directes
JniMovementSourceContract et JniContextContract, cinq categories chacune/OS.
Windows et Linux JDK25/-Xcheck:jni, meme rgn_java reutilise, pas de kernel/Studio.
Avant JVM : regenerer search.py, verifier search/changes, compiler SEULEMENT
FactoryLifecycle.java, FactoryContext.java et FactoryCallbacks.java genere avec
javac -cp/-d sur main/{OS}, puis les deux tests modifies sur bindingContract/{OS}.
Construire seulement rgn_java dans native/{OS}, attendre la liaison terminee.
Compiler Runtime MinGW au PATH du processus Windows seulement. Pas de SDK/archive.
Verifier derive/producteur si les emissions changent au-dela du descripteur de
retirement attendu ; signatures publiques restent identiques. Aucune preuve de
factory incrementale declaree par cette preparation runtime. P46 reste ouvert.
30/30 categories passent ; preuves : docs/build.md#binding-factory-storage.

<!-- Scope qualifie T172 P46 : registre/factory/query statiques JNI -->
Produit rgn_java reel, cinq categories JniSearchFactoriesContract : composition,
ownership, resources, failures, delegation ; Windows puis Linux JDK25/-Xcheck:jni.
Vrais contextes physiques MovementSource, profils custom, A*/Dijkstra natifs
delegues, scopes workspace/scratch/consumer, fermeture apres erreur create/report/
advance/copy/close et parent ferme. Caps publics, aucun reset/retry/fallback.
Regressions directes JniMovementSourceContract et JniContextContract, cinq
categories chacune par OS. Le publisher/Call commun reste inchange ; NativePlan
retient deja la premiere cause et refuse sa publication dans ce cas.
Outils : verifications de generation search/changes et tests de derive/producteur ;
sources changes doivent rester identiques. Compiler main Java/headers puis le
seul rgn_java, liaison terminee avant JVM. Aucun buildNative/package SDK, test
executable du kernel, campagne Studio ou copie de produit par essai.
30/30 categories passent sur les deux OS, plus compatibilite et gardes producteurs.
Preuves : docs/build.md#generated-search-factories. Factories incrementales, raw
queries publiques et retrait C/FFM restent requis ; P46 reste ouvert.

<!-- Scope qualifie T172 P46 : signatures natives avant factories custom -->
Changement du producteur seulement : cpp_callables.py, Frontend et garde de changes.
Commandes : test_cpp_callables.py --wsl ; test_changes_generation.py --wsl
--clang-java-home /usr/lib/jvm/java-25-openjdk-amd64 ; regeneration changes avec
outils epingles et verification des quatre empreintes qualifiees.
Quatre categories : interfaces et proprietes explicites, factories std::function
statiques/incrementales, derive des methodes/types, formes ambigues/non classees.
Regressions directes : test_cpp_values.py --wsl et gardes du producteur changes.
Verifications produit Python/Gradle/CMake Windows/Linux seulement si les quatre
sorties restent identiques ; aucun relink/JVM/campagne. Cette lecture n'est pas
une migration de factories, de workspace ou de delegation.
Quatre categories signatures, quatre regressions valeurs et producteur changes
passent ; sources generees identiques. Verifications Gradle/CMake Windows/Linux
passent sans compilation/relink. Preuves : docs/build.md#binding-cpp-callables.

<!-- Scope qualifie T172 P46 : lecture commune des valeurs avant registres custom -->
Changement d'outillage seulement : tools/bindings/cpp_values.py et son consumer
changes.py. Verifier les vrais records/enums de recherche statique et incrementale
sans JDK, les refus de formes C++ non classees, la derive de champs et les feuilles
explicitement selectionnees ; pas de records/signatures de production recopies.
Commandes : test_cpp_values.py --wsl ; regeneration changes.py avec les outils
epingles, puis test_changes_generation.py --wsl --clang-java-home
/usr/lib/jvm/java-25-openjdk-amd64 et changes.py --verify sur Windows et Linux.
Les quatre sources generees doivent conserver EXACTEMENT leurs empreintes
qualifiees. Si identiques : controles Gradle/CMake de verification seulement,
pas de relink, nouvelle JVM, campagne ou copie SDK. Si changement d'octets :
examiner le diff et qualifier les consumers affectes avant adoption.
Ce lot ne qualifie pas les factories custom, workspace, delegation ou Rust.
Quatre categories du lecteur et regressions du generateur passent ; quatre
SHA256 de sources produit strictement inchanges. Verification Gradle et CMake
Windows/Linux passent sans compilation/relink. Resultats : docs/build.md#binding-cpp-values.

<!-- Scope qualifie T172 P46 : generation produit des changements partages -->
Qualification a venir : cinq categories generation/collections/ownership/resources/consumers,
Windows puis Linux JDK25/-Xcheck:jni, vrai rgn_java uniquement. Types/DTO/signatures
issus des headers ; input modifie apres capture, IDs zero/bit haut, tri/dedup,
snapshots partages apres fermeture, pages vides/bornees, refus de publication,
revisions/caps/grants nuls, reparations Ground/Volume/source dans les sessions.
Regressions directes : JniSessionContract et JniExecutionContract, cinq categories
chacun par OS. Garde de revision JNI explicite et test d'ancien client refuse ;
verification de build Gradle/CMake, sorties perimees/inventaire retraite.
Pas de campagne, nouveau SDK, nouveau runner de navigation ou qualification globale.
Le SearchChanges public FFM reste consomme par ses propres owners ; aucun melange
de handles ou suppression d'export C25 encore utilise.
30/30 categories distinctes passent (15/OS), plus controles de compatibilite
dans les deux sens, derive/publisher et refus du vrai build sur sortie modifiee.
Preuves/limites : docs/build.md#generated-change-bindings. JNI3/C25, premiere
famille interne adoptee seulement ; migration publique et autres familles ouvertes.

<!-- Scope qualifie T172 P46 : fermeture generee d'autorite native -->
Avant execution : cinq categories generation/engagements/ownership/resources/settlement,
Windows puis Linux JDK25/-Xcheck:jni, meme banc et bibliotheque reutilises.
Vrai MovementExecution, hote physique Studio Ground/Volume, commandes/receptions/
perte de recu/exception apres effet puis reconciliation sans replay, garde JNI
requireReleased partage sans changement de condition. Close refuse conserve peer,
grants/captures/commande ; seul un reglement observe autorise destruction.
Regressions directes du garde : JniExecutionContract et JniStaticExecutionContract,
cinq categories chacun par OS, rgn_java seul. Rejouer les seules familles generees
affectees par le publisher/runner commun, sans SWIG sous Linux ni campagne globale.
Pas de nouvel SDK, writer ou executable natif ; aucun test de permis coordonne
suppose passe par cette preuve d'autorite simple.
60/60 categories distinctes passent (30/OS) : autorite generee, trois familles
generees en regression et deux familles JNI partageant le garde. Preuves et
limites : docs/build.md#generated-execution-probe. Aucun basculement SDK ou
fermeture de P46/backlog global par cette qualification ciblee.

<!-- Scope qualifie T172 P46 : vues du vrai profile builder et snapshots -->
Avant execution : banc generation profils, cinq categories generation/composition/
ownership/resources/consumers, Windows puis Linux JDK25/-Xcheck:jni.
Vrais Routing/build/snapshots, champs de quotas derives des headers, UTF-8 borne,
parent ferme et end identique, publication refusee sans reset, partage sans copie
de configuration et query C++ apres destruction du parent. Source commune du
fixture C++ seulement ; pas de nouveaux defauts du produit. Autorites et autres
sous-chaines restent hors qualification. Regressions directes budget et callbacks
(cinq categories chacune) si NativeOwner.View/publisher/values communs changent.
Une seule DLL par JVM ; pas de buildNative, nouveau SDK ou campagne generale.
30/30 categories distinctes passent (15/OS), dont budget et callbacks ; derive
refusee pour operation non classee et proxy devenu stateful. Preuves/limites :
docs/build.md#generated-profile-probe. Autorite engagee et autres sous-chaines
restent requises ; aucune adoption globale ou fermeture du jalon par ce lot.

<!-- Scope qualifie T172 P46 : callback genere MovementContingency -->
Avant execution : platform-test/bindings-generation/callbacks.py, cinq categories
generation/values/scopes/resources/consumers, Windows puis Linux JDK25/-Xcheck:jni.
Vrais headers/records/enum, description native figee et bounds virtuel herite ;
copie uint64/double/optional, contextes/vues expires, thread/reentrance, cause
exacte et refus ignores, consommateur C++ de l'interface sous grants explicites.
Si Call change : regressions directes JniModelOwners et JniCoordinatedContract,
cinq categories chacune par OS ; rejeu du premier banc owner/uint64 si son
runner/publisher commun change. Pas de campagne, nouveau SDK ou deux runtimes JNI.
20/20 categories distinctes passent (10/OS), callback et regressions owner.
Call/QueryScope/CallbackDispatch et produit rgn_java inchanges : pas de rejeu
des dix autres regressions conditionnelles, ni campagne. Preuves/limites :
docs/build.md#generated-callback-probe. Le prochain lot devra fixer son scope
avant execution ; ce compteur ne qualifie pas un DSL ou une autorite physique.

<!-- Scope qualifie T172 P46 : prototype SWIG owner/uint64 et support JNI prive -->
Avant execution : platform-test/bindings-generation/run.py, cinq categories
(generation,mappings,ownership,resources,consumers), Windows puis Linux, JDK25/-Xcheck:jni.
Vrai header WorkBudget, NativeOwner et Call partages ; sorties experimentales
hors SDK. Les callbacks/borrows restent a qualifier avant adoption de SWIG.
Changement de liaison rgn_java_support : regressions directes JniModelOwners
{creation,captures,physics,resources,diagnostics} et JniCoordinatedContract
{composition,contracts,ownership,resources,consumers}, JVMs directes et rgn_java seul.
Pas de campagne globale ni nouveau SDK. Exactement un runtime JNI par JVM du banc.
30/30 categories distinctes passent (15/OS), dont 10/OS de regressions directes.
Producteur SWIG Windows seulement, consommateurs Windows/Linux sur les memes sources.
Preuves/limites : docs/build.md#generated-owner-probe. Le prochain lot callbacks
doit fixer son scope exact avant ses propres executions, sans reutiliser ce
compteur comme qualification de directors/borrows/autorites.

<!-- Scope archive T172 P46 : etude de generation multilangue -->
Audit read-only Clang AST : vrais WorkBudget, MovementEngagement,
MovementContingency, CoordinationPermitRegistration. Capture JSON bornee en
memoire, aucun nouveau runtime/SDK/generateur ou fichier de preuve.
Le debut manuel de registration non qualifie est retire avec ses sorties propres ;
rgn_java Windows reconstruit seul, fin de liaison confirmee avant chargement.
Verification de restauration : JniCoordinatedContract
{composition,contracts,ownership,resources,consumers}, JVM directe JDK25/-Xcheck:jni,
classes et bibliotheque conservees. Ce replay ne qualifie aucun generateur.
Avant futur prototype : scope distinct de 3-5 categories avec valeurs/IDs,
owner/close, callback/scope, generation/derive et consumer reels ; pas de campagne globale.

<!-- Scope qualifie T172 P46 : inputs coordonnes/engagements/contingencies JNI -->
Avant execution : testJniCoordinated{Composition,Contracts,Ownership,Resources,Consumers}Java.
Cinq categories : vrais engagements apres BEGIN applique ; branches simples/fenetres
et bounds continus ; stale/ordre/coverage/permis ; captures, scopes expires,
Thread/reentrance et premiere cause ; caps pairs/branches/input/callback/grant ;
echo coordination, UNKNOWN et continuation avec population rafraichie.
Regressions directes : cinq JniPopulation et cinq JniSteeringExecution.
Windows puis Linux JDK25/-Xcheck:jni. Main modifie : compileJava/javac -h
sequentiel et rgn_java seul ; fixtures seules : javac/JVM directs sur les produits
retenus. Aucun SDK/archive/binaire de test natif supplementaire.
30/30 categories distinctes passent (15/OS) ; preuves/limites : docs/build.md#jni-coordinated-inputs.
Le DTO de permis ne remplace pas la future registration physique JNI ; les autres
terminaux et le basculement public restent requis pour P46. Pas de campagne globale.

<!-- Scope T172 P46 : façades publiques de coordination JNI -->
Exécuter les cinq catégories de JniGroupStartContract et de JniGroupStopContract
depuis GroupStart/GroupStop publics, les trois catégories independent-trace de
GroupContract et son parcours C25 avec la fabrique de préparation de main.
Vérifier les owners de plan/session/steering, le routage brut et partagé,
les caps avant lecture, listes séquentielles, incompatibilité des captures,
première cause, réentrance, commandes réelles et reçus. Windows/Linux JDK25
avec -Xcheck:jni, javac -h et rgn_java ciblés, garde en deux sens.

<!-- Scope T172 P46 : preuve de trace indépendante JNI -->
Exécuter GroupContract {independent-trace,independent-trace-resources,
independent-trace-ownership}. Vérifier trace brute et partagée sous les quotas
exacts et moins une unité, couverture, époque, erreur originale, thread,
réentrance et surconsommation du callback. Régressions des aides partagées :
JniGroupStartContract {resources}, JniGroupStopContract {contracts,ownership,resources}
et SteeringContract {population-traffic-admission} sur les deux owners.
Windows/Linux avec javac -h, rgn_java et garde ciblés, JDK25/-Xcheck:jni.
Réutiliser les produits déjà présents.

<!-- Scope T172 P46 : cibles de formation sur population JNI -->
Exécuter SteeringContract {population-formation-center,population-formation-placement,
population-formation-member} sur les deux fabriques. Vérifier l'époque, la
cinématique, la sélection, les refus, les plafonds exacts et le membre lu une
seule fois. Tester le vrai passage du résultat à la préparation physique.
Régressions directes : SteeringContract {population-flock-list,population-flock-ownership,
population-overtake} et JniPopulationContract {consumers}. Windows/Linux avec
javac -h, rgn_java ciblé, -Xcheck:jni et garde de révision. Réutiliser les produits.

<!-- Scope T172 P46 : flock JNI -->
Exécuter SteeringContract {population-flock,population-flock-list,population-flock-ownership}.
Comparer résultats et coûts en scalaire et batch pour les deux fabriques,
plafonds exacts et insuffisants, groupes uint64, parcours séquentiel et préfixe
immuable sous grant, exceptions et thread propriétaire. Régressions directes :
SteeringContract {population-queue,population-overtake} et JniPopulationContract
{contracts,consumers}. Windows/Linux avec javac -h, rgn_java ciblé et gardes
de révision sous -Xcheck:jni. Réutiliser les bibliothèques et classes existantes.

<!-- Scope T172 P46 : dépassement et insertion JNI -->
Exécuter SteeringContract {population-overtake,population-merge,population-traffic-admission}.
Vérifier étapes et guidages, refus d'observation/période, deux plafonds exacts
et moins une unité, puis physique et preuve de séparation indépendante C25.
Rejouer avec les deux fabriques. Régressions directes : SteeringContract
{population-queue,population-yield,population-ownership} et JniSteeringContract
{composition} pour le lecteur de repère partagé. Windows/Linux, javac -h,
rgn_java seul et garde ciblé, produits réutilisés avec -Xcheck:jni.

<!-- Scope T172 P46 : évaluateurs de file et priorité JNI -->
Exécuter SteeringContract {population-queue,population-yield,population-ownership}.
File : tailles 2/16/128, rang de tête, précédent inconnu, obsolescence et budgets.
Priorité : approche/refuge, attente/reprise, couverture et budgets. Vérifier
l'admission physique, les emprunts inter-thread, les fermetures et le partage.
Les mêmes fixtures de file et priorité passent avec les deux fabriques.
Régressions directes : JniPopulationContract {contracts,ownership,resources,consumers}.
Windows et Linux, javac -h, rgn_java et garde ciblé, -Xcheck:jni sur les produits
réutilisés. Pas de nouvelle campagne ni d'exécutable de test natif.

<!-- Scope T172 P46 : fabrique JNI des entrées publiques d'évitement -->
Exécuter JniPopulationContract {composition,contracts,ownership,resources,consumers}.
Vérifier la lecture des records publics, le refus de monde, le quota exact et
moins une unité, l'exception originale de la liste, la durée de vie et le vrai
consommateur de steering. Régressions directes : JniSteeringExecutionContract
{contracts,consumers}, JniCoordinatedContract {consumers}.
Windows puis Linux, javac -h, rgn_java seul, -Xcheck:jni et gardes 43/42.
Réutiliser les classes et les bibliothèques natives des scopes existants.

<!-- Scope qualifie T172 P46 : populations/index/queries et steering independent JNI -->
Avant execution : testJniPopulation{Composition,Contracts,Ownership,Resources,Consumers}Java.
Vrai NeighborSource et AvoidancePopulation, aliases PMR sans cycle/copie,
observations/knowledge/politiques explicites, queries native count/requiredCount,
absence de publication partielle, corps uint64/doubles, couverture/freshness,
credits setup partages et grants de lecture explicites, Thread/scopes/erreurs.
Consumer : vrai builder steering independent, parcours admis/refus natif sur
acteur independant et continuation sans remplacer autorite/grant. Engagements/
contingencies/permis coordonnes et autres terminaux restent requis en P46.
Regressions directes : cinq JniSteeringExecution (memes suffixes) et cinq
JniModelOwners (Creation,Captures,Physics,Resources,Diagnostics) pour les
conversions observation/geometry communes. Aucun autre lot/campagne generale.
Windows puis Linux, JDK25/-Xcheck:jni, javac -h sequentiel, rgn_java seul,
generateFfm/configureNative kernel exclus ; objets/classes/arbres reutilises.
Format CPP write/check/naming cible, Java format/tokens/idempotence/imports.
Aucun SDK/archive/profil/exe de test natif nouveau ou writer runtime.
Resultat : 30/30 categories distinctes, quinze par OS. Index 150/empty, closed
AABB/uint64, publication atomique et credit setup non renouvele ; vrais parcours
steering/continuation et projection contrainte. CPP 675 propres ; naming cinq
TU/68 fichiers, zero diagnostic, modifies non parses [], 607 hors scope ; six Java
format/tokens/idempotence/imports. Preuves : docs/build.md#jni-avoidance-population.
Cooperation/custom sources/autres consumers et cutover public restent ouverts.

<!-- Scope qualifie T172 P46 : terminaux steering/coasting/boundary JNI -->
Avant execution : testJniSteeringExecution{Composition,Contracts,Ownership,Resources,Consumers}Java.
Vrai builder et slot MovementExecution, six axes/callbacks natifs, composition,
programme/table/source et selections/guards, validation continue du corps,
modele passif selectionne et scopes enfants, boundary/echo/frontier/transition,
receipts/stop, captures fermees, erreurs et quotas sans nouveau grant.
Regressions directes : cinq categories de chacun des lots JniSteering, JniChoice,
JniExecution, JniSession, JniFollowing, JniStaticExecution (Composition,Contracts,
Ownership,Resources,Consumers), et cinq JniModelOwners (Creation,Captures,Physics,
Resources,Diagnostics) pour le scope supportsAdvance corrige. Aucun autre lot.
Windows puis Linux, JDK25/-Xcheck:jni, javac -h sequentiel, rgn_java seul ;
generateFfm/configureNative kernel exclus, objets/classes/arbres reutilises.
Format CPP write/check, naming cible et modifies non parses explicites ; Java
format/tokens/idempotence/imports. Aucun SDK/archive/profil/exe natif nouveau.
Les fixtures sans rotation refusent cette capacite : aucune preuve generale de
sweep tournant ni parite publique complete deduite. Avoidance/coordination ensuite.
ExecutionDriver doit echo les permis coordination/boundary dans les recus de
ses effets appliques ; les cas sans permis conservent exactement leurs valeurs.
Les lots JNI Execution/Following/StaticExecution couvrent les consumers directs
du meme driver. L'echo incorrect reste un vrai refus natif, sans contourner le check.
Resultat : 80/80 categories distinctes, 40 par OS. Corps et fallback continus
bornes, vrai modele passif et contexts masques/expires, continuation/permis/grant
conserves. CPP 669 propres ; naming 13 TU/84 fichiers, zero diagnostic, modifies
non parses [], 585 hors scope ; sept Java format/tokens/idempotence/imports.
Deux imports inutilises et commentaire Owner seuls corriges apres les tests.
Preuves/limites : docs/build.md#jni-steering-execution. P46 reste ouvert.

<!-- Scope qualifie T172 P46 : execution et suivi statiques JNI -->
Avant execution : testJniStaticExecution{Composition,Contracts,Ownership,Resources,Consumers}Java.
Vrai slot MovementExecution dans le plan, transfert unique, grant d'origine
distinct du grant de preparation follow, commandes/receipts/arrivee/arret,
permission/source/registre partages, capabilities physiques, close refuse si
pending/owned, premiere cause et limites work/input/control/PMR sans renouvellement.
Regressions directes : cinq testJniExecution...Java, cinq testJniFollowing...Java,
cinq testJniContext...Java, testJniSmoothingConsumersJava et testJniStopRecoveryConsumersJava
(conversions/sampling/contrat commandes communs, PlanPeer et helpers de fixture).
Windows puis Linux, javac -h sequentiel, JDK25/-Xcheck:jni, rgn_java seul ; arbres/
objets/classes existants, generateFfm/configureNative kernel exclus. Format CPP
write/check et naming cible, Java format/tokens/idempotence/imports. Aucun SDK,
archive, profil ou exe de test natif nouveau. Steering/coasting/boundary ensuite.
Resultat : 44/44 categories distinctes, 22 par OS ; vrais parcours Ground/Volume,
slot unique et budget d'origine non renouvele par follow. CPP 657 propres ; naming
neuf TU/70 fichiers, zero diagnostic, modifies non parses [], 587 hors scope ;
sept Java format/tokens/idempotence/imports. Preuves/limites : docs/build.md#jni-static-execution.

<!-- Scope qualifie T172 P46 : World et suivi physique JNI -->
Avant execution : testJniFollowing{Composition,Contracts,Ownership,Resources,Consumers}Java.
Suivi lineaire/custom et programme a acquisition de branche selectionnee, vraie
session/permissions/autorite/grant ; monde ordinaire vs capacites explicites,
snapshots observes et checks continus d'un corps a orientation constante,
versions/refus/cause originale, scopes expires et captures fermees, budgets
input/source/control/work, vrais begin/advance/receipts/arrivee ou interruption.
La fixture refuse les rotations qu'elle ne sait pas certifier ; aucune preuve
generale de sweep tournant ni qualification coasting/boundary deduite.
Regressions directes : cinq testJniSession...Java, cinq testJniExecution...Java,
cinq testJniModelOwners{Creation,Captures,Physics,Resources,Diagnostics}Java
(World polymorphe, preparation et sampling sous le meme proprietaire).
Ajouter les cinq testJniSmoothing...Java avant execution : le lecteur de
permissions phases/jonctions est commun, sans changement des calculs natifs.
Windows puis Linux, javac -h sequentiel, rgn_java seul, kernel/arbres/classes
reutilises, generateFfm/configureNative kernel exclus, -Xcheck:jni, format/naming
CPP et Java format/tokens/idempotence/imports. Aucun SDK/archive/exe natif nouveau.
Resultat : 50/50 categories distinctes, 25 par OS ; refus apres deplacement sur
une vraie jonction editable, causes/frames/quotas/receipts conserves. CPP 651
propres ; naming 16 TU/85 fichiers, zero diagnostic, modifies non parses [],
566 hors scope ; huit Java format/tokens/idempotence/imports. Commandes et
limites : docs/build.md#jni-following-world. Terminal statique et consumers
coasting/boundary restent ouverts ; aucune qualification generale deduite.

<!-- Scope qualifie T172 P46 : registre steering JNI et consumers profil -->
Avant execution : testJniSteering{Composition,Contracts,Ownership,Resources,Consumers}Java.
Vrais modes/registre/validateurs six axes, snapshot integral des options,
UTF8 opaque et termes 2D/3D, branche programme seule lue, builder profile et
provenance/captures fermees. Refus de types/axes/versions/reglages, causes originales,
Thread virtuel/reentrance/vues expirees, controles/setup/work/PMR/callback caps.
Regressions directes : cinq testJniProfile...Java et cinq testJniChoice...Java
(memes cinq suffixes ; convertisseurs de configuration et choices partages).
Windows puis Linux, javac -h sequentiel ; rgn_java seul et kernel/arbres/classes
reutilises, --offline --console=plain --continue '-Prgn.jobs=2', -x generateFfm
et -x :rgn-kernel:configureNative. JNI2/C25 additifs, -Xcheck:jni, CPP write/check
et naming cible, Java format/tokens/idempotence/imports. Pas de campagne globale,
noyau/Studio/Paper, SDK/archive/exe natif nouveau ou qualification de suivi deduite.
Complement de completude des diagnostics : statistiques natives work/peakBytes
distinctes des compteurs wrapper, absence avant entree native ; sharing sans
renouveler caps/counters de setup. Apres ajout au DTO interne nouveau, rejouer
seulement SteeringComposition/SteeringResources sur chaque OS, javac -h/relink
rgn_java avant JVM, autres categories deja passees et aucun changement de calcul.
Resultat : 30/30 categories distinctes, quinze par OS, plus complement de deux
categories deja comptees repassees sur chaque OS. Fixtures corrigees sans
affaiblissement des axes/conditions ; 643 CPP propres, naming six TU / 60 fichiers,
zero diagnostic, modifies non parses [], 583 hors scope ; trois Java format/
tokens/idempotence/imports. Preuves : docs/build.md#jni-steering-registry.

<!-- Scope qualifie T172 P46 : smoothing JNI -->
Avant execution : testJniSmoothing{Composition,Contracts,Ownership,Resources,Consumers}Java.
Registre natif/custom, UTF8 exact, chaines et snapshots, callbacks/reshape/courbes,
publication physique statique/session et permissions/protected junctions,
causes originales/vues expirees/Thread virtuel, refus work/conversion/setup,
strategies integrees puis admission et vrai trajet. Regressions directes : cinq
testJniSession...Java, cinq testJniExecution...Java, cinq testJniMovementSource...Java
(memes suffixes : convertisseurs/captures/fixtures partages). Pas de campagne globale.
Windows puis Linux, javac -h sequentiel, rgn_java seul et kernel/arbres/classes
reutilises ; --offline --console=plain --continue '-Prgn.jobs=2', -x generateFfm
et -x :rgn-kernel:configureNative. JNI2/C25 additifs, -Xcheck:jni, CPP write/check
et naming cible, Java tokens/idempotence/imports. Aucun SDK/archive/exe natif nouveau.
Resultat : 40/40 categories distinctes, vingt par OS. Quinze regressions Windows
passees ; cinq smoothing rejouees apres complements, puis vingt Linux sources
finales. 637 CPP propres ; naming quatre TU / 61 fichiers, zero diagnostic,
modifies non parses [], 576 hors scope ; sept Java format/tokens/idempotence/imports.
Preuves et limites : docs/build.md#jni-smoothing. Aucun SDK public complet deduit.

<!-- Scope qualifie T172 P46 : reprise observee JNI -->
Avant execution : testJniStopRecovery{Composition,Contracts,Ownership,Resources,Consumers}Java.
Vraies preuves et modeles captures apres fermeture ; afterStop statique/session,
reanchorFromStop LPA*/D* Lite/D*, connecteurs physiques et absence explicite,
fraicheur/body/epoch/identites, anciennes commandes preservees, erreurs et types
effaces, ressources/refus/grants conserves et parcours Ground/Volume/source hote.
Regressions directes : cinq testJniSession{Composition,Contracts,Ownership,Resources,Consumers}Java
(transfert de grant factorise), cinq testJniExecution{Composition,Contracts,Ownership,Resources,Consumers}Java
(helpers reutilises, preuve/autorite precedentes). Pas de campagne globale.
Windows puis Linux, javac -h sequentiel, rgn_java seul et kernel/arbres/classes
reutilises ; --offline --console=plain --continue '-Prgn.jobs=2', -x generateFfm
et -x :rgn-kernel:configureNative. JNI2/C25 additifs, -Xcheck:jni, CPP write/check
et naming cible, Java tokens/idempotence/imports. Aucun SDK/archive/exe natif nouveau.
Resultat : 30/30 categories distinctes, quinze par OS, sources finales.
633 CPP propres ; naming deux TU / 55 fichiers, zero diagnostic,
modifies non parses [], 578 hors scope ; quatre Java format/tokens/idempotence/imports.
Preuves et limites : docs/build.md#jni-stop-recovery.

<!-- Scope qualifie T172 P46 : execution JNI / preuves natives -->
Avant execution : testJniExecution{Composition,Contracts,Ownership,Resources,Consumers}Java.
Vraie admission sans effets, propositions/recus du noyau, inconnus/doublons/permits
et types effaces, intentions recovery distinctes du stop observe,
close refuse sous autorite/pending, sources fermees, Thread
virtuel, causes originales, captures engagement/stop scellees, bounds quotas,
sampling Pending independant, grants controles, parcours physiques Ground/Volume
et source hote, reparation pendant mouvement sans remplacement de l'autorite.
Regressions directes : cinq testJniSession{Composition,Contracts,Ownership,Resources,Consumers}Java
(controls/peer commun), cinq testJniModelOwners{Creation,Captures,Physics,Resources,Diagnostics}Java
(convertisseurs de refus/world partages). Pas de campagne globale ou Studio/Paper.
Windows puis Linux, javac -h sequentiel ; rgn_java seul et kernel/arbres/classes
reutilises, --offline --console=plain --continue '-Prgn.jobs=2', -x generateFfm
et -x :rgn-kernel:configureNative, JNI2/C25. -Xcheck:jni, CPP write/check/naming
cible, Java tokens/idempotence/imports. Aucun SDK/archive/exe natif nouveau.
Complement compatibilite : Controls garde le constructeur trois longs ; quota
admission lu par methode additive. Rejouer ExecutionResources/SessionResources
seulement sur chaque OS apres generation JNI/relink, plus preuve binaire ciblant
les anciens Controls issus de Git, sans copier de SDK.
Resultat : 30/30 categories distinctes, quinze par OS. Windows contracts seul
recompile/rejoue apres correction de revision repair dans la fixture recovery ;
Linux qualifie les quinze sources finales. 633 CPP propres, naming six TU / 60
fichiers, zero diagnostic, modifies non parses [], 573 hors scope ; six Java
format/tokens/idempotence/imports. Preuves : docs/build.md#jni-execution-authority.
Complement Controls passe : deux ressources repassees par OS ; ancienne session
compilee depuis 24c4772cd puis resources contre la nouvelle bibliotheque sur les
deux OS, 46527 octets sous cap 256 KiB. Probe retire apres qualification.
Assert de forme binaire dans ExecutionResources et TU Controls finale sans diagnostic.

<!-- Scope qualifie T172 P46 : sessions JNI / lots immuables -->
Avant execution : testJniSession{Composition,Contracts,Ownership,Resources,Consumers}Java.
Vraies sessions C++, LPA*/D* Lite/D*, presence/incoming, changement de depart,
obstacle ajoute/retire en Ground/Volume/source hote, deltas natifs partages,
IDs/actions uint64, planning/current distincts, fermeture des facades capturees,
causes hote, reentrance/thread virtuel, refus work/PMR/controles/copies et grants.
Regressions directes : cinq testJniContext...Java, cinq testJniMovementSource...Java,
cinq testJniComposition...Java (memes cinq suffixes). Conversions sequence/stats
partagees, RequestPeer enrichi ; pas de campagne noyau/Studio/Paper/ABI/FFM.
Windows puis Linux : javac -h, rgn_java seul, kernel/arbres/classes reutilises,
--offline --console=plain --continue '-Prgn.jobs=2', -x generateFfm et
-x :rgn-kernel:configureNative. JNI2/C25 inchanges, -Xcheck:jni. CPP write/check,
naming cible et Java format/tokens/idempotence ; aucun SDK/archive/exe natif cree.
Resultat : 40/40 categories distinctes, 20 par OS. Complements sessions seulement
apres diagnostic de creation incrementale et copie terminale, puis cinq repassees
par OS. 626 CPP propres ; naming six TU / 64 fichiers, zero diagnostic,
modifies non parses [], 562 hors scope ; derniere TU session reverifiee seule.
Six Java tokens/idempotence/imports. Preuves/limites : docs/build.md#jni-physical-session.

<!-- Scope courant : T172 P46, Ground JNI / dispatch commun -->
Complement de parite : GroundSampling.View inspect/vertex/polygon/corner sur vrai
mesh, credits par lookup, invalides sans donnees, epuisement ignore toujours refuse,
vue expiree et metadata copiee durable. Nouveau contrat callback non encore publie :
javac -h puis rgn_java et cinq Ground par OS ; les douze regressions directes
ont deja passe, leurs sources sont inchangees. Pas de comparaison C fake.
Complement Ground consumers : six frames cardinales et grande origine jusque
sequence physique WORLD, support absent refuse, et sink false/credits preserves
si l'hote ignore l'arret. Rejouer Ground uniquement pour ces changements de fixture.
Les fixtures initiales avaient repris un profil vol sans support ; corriger les
donnees (support requis et modele compatible), jamais StateSink natif.
Avant execution : testJniGround{Geometry,Contracts,Ownership,Resources,Consumers}Java.
Vrais raster/import/reuse/pages et GroundSampling multi-etats/QueryScope/sink ;
memes NativeContext/Agent/Plan, corps reel, callbacks source fermes/revisions/quotas.
Regressions directes extraction CallbackDispatch : cinq
 testJniModelOwners{Creation,Captures,Physics,Resources,Diagnostics}Java ; cinq
 testJniContext{Composition,Contracts,Ownership,Resources,Consumers}Java ;
 testGeometryValuesFramesJava et testGeometryValuesContractsJava (up/settings
partages). Aucun alias ad hoc ou campagne complete.
BuildProduct rgn_java uniquement, rgn_kernel inchange reutilise, javac -h,
Windows puis Linux -Xcheck:jni --offline '-Prgn.jobs=2', -x generateFfm/configureNative kernel.
Pas de buildNative, exe natif, SDK copie ou profil brut. Format C++ write/check,
naming TU modifiees avec headers finaux et non-parses explicites ; Java tokens/
idempotence/imports. Les replays ne s'ajoutent pas aux categories distinctes.

<!-- Scope courant : T172 P46, contextes/requetes/plans statiques JNI -->
Complement Java seul apres passage 30/30 : capture d'un profil deja ferme et
world setter jetant dans poseSampler, valeurs precedentes intactes. Recompiler
JniContextContract.java seul avec javac/JAR/classes retenus par OS, puis rejouer
ownership/consumers en JVM directe -Xcheck:jni. Main/headers natifs inchanges,
aucune regeneration inter-OS ni nouveau comptage de validations.
Avant execution : testJniContext{Composition,Contracts,Ownership,Resources,Consumers}Java.
Registres integres explicites, vrai NativeVolume -> Context -> AgentPlanRequest avec
NativeProfile/World -> NavigationPlan/sequence physique. A*/Dijkstra et egalite exacte,
phases preparees copiees, fermetures avant usages, requetes isolees, callbacks/Thread,
quotas peer/conversion/capture/plan/work exacts puis reduits, refus physique et stale.
Pas d'admission/commande ni bascule factory publique ; Ground/mixte/provider/custom
restent requis. Regressions directes : cinq testJniVolume{Geometry,Contracts,Ownership,Resources,Callbacks}Java
et cinq testJniProfile{Composition,Contracts,Ownership,Resources,Consumers}Java.
Windows puis Linux -Xcheck:jni, javac -h, buildProduct uniquement (rgn_java et kernel
reutilise inchange), --offline '-Prgn.jobs=2', -x generateFfm/configureNative kernel.
C++ formatter write/check ; naming cinq TU finales et nouveaux headers, non-parses
explicites. Java tokens/idempotence/imports. Aucun buildNative, test exe natif,
SDK copie ou campagne complete. Ne pas recompter les replays.

<!-- Scope courant : T172 P46, owner JNI du volume sparse -->
Complement Java seul apres passage 20/20 : null visitor et region inutilisee
apres refus work, dans Callbacks. Main/JAR/headers inchanges : javac explicite
JniVolumeContract.java seul dans bindingContract/OS retenu, puis JVM directe
-Xcheck:jni rgn.JniVolumeContract <DLL/SO> callbacks sur chaque OS. Ne pas recompter.
Avant execution : testJniVolume{Geometry,Contracts,Ownership,Resources,Callbacks}Java.
Vrai SparseVolumeBuilder et Volume, aucune factory native test/C handle.
Geometrie conservative/unknown/mixed et cadres locaux doubles ; requetes completees,
IDs revisions et limites fermees ; partage/fermeture/Thread/Thread virtuel ; quotas
mesures exacts puis reduits build et query ; premiere cause, null, credits hote,
annulation et reentrance, valeurs pures dans callbacks, nombreux frames locaux.
NativeVolume interne uniquement, pas de basculement public/provider externe.
Windows puis Linux -Xcheck:jni, buildProduct cible rgn_java et rgn_kernel reutilise,
javac -h, -x generateFfm et configureNative kernel (kernel inchange). Aucun
buildNative, executable de test natif, SDK copie ou campagne Studio/Paper.
Support commun inchange : cinq testJniProfile{Composition,Contracts,Ownership,Resources,Consumers}Java
comme regression directe du graphe JNI/loader/Call/publication. C++ formatter
22.1.8 write/check ; naming sur les deux TU finales et leurs nouveaux headers,
non-parses explicites. Java formatter tokens/idempotence/imports.

<!-- Scope courant : T172 P46, proprietaire JNI du profil -->
Complement types avant operations specialisees : ProfileContracts poids/String
mal types, SelectionContracts cle non String, CatalogueContracts duree non Double.
ClassCastException attendue sous -Xcheck:jni ; ne pas executer ces cas avant
les guards readText/Double. Rejouer les vingt categories courantes sur chaque OS
apres le guard commun ; les replays ne changent pas le total distinct du lot.
Final Linux : main/JAR/headers deja qualifies et inchanges par les guards.
cmake --build cible rgn_java seule, puis javac JDK25 explicite des trois
Jni{Profile,Catalogue,Selection}Contract.java dans bindingContract/Linux retenu
(classpath memes classes + JAR Linux), puis vingt JVM directes. Eviter un autre
javac main/Gradle inter-OS sans changement Java public ou signature JNI.
Avant execution : cinq testJniProfile{Composition,Contracts,Ownership,Resources,Consumers}Java.
Common/profile/requete et douze sections/origines, domaines et reparation,
patches objectifs/generation sous autorisation, refus de definitions nouvelles,
choix natifs captures/inspection sans owners caches. Sources fermees avant
utilisation, share, mauvais Thread/Thread virtuel, reentrance/cause d'hote.
Caps conversion/capture/composition/resolution/inspection/peer/work exactes et
reduites ; absence de metrique distinguee de zero mesure. Modeles resolus puis
prepares physiquement avec les owners JNI reels apres fermeture des entrees.
Regressions directes : cinq JniSelection, cinq JniCatalogue et cinq JniChoice
pour les mappings partages et la capture de choix commune. Main javac -h puis
buildProduct rgn_java, pas de campagne kernel/Studio/Paper/buildNative.
Windows puis Linux, -Xcheck:jni, objets/libs/outils retenus, aucun SDK ou rapport
brut ; ABI C25/JNI2 additive inchangee. Format C++ write/check et Java tokens/
idempotence/imports ; nommage sur DB ciblee apres headers/configuration finis.
Profil JNI interne ne qualifie pas encore le builder/DSL/contextes publics.
Completer Composition avec les douze surcharges profile, selection vide
explicite et reparation common -> profile -> request sous le seul droit
incremental. Pour ce dernier changement de test, javac du seul JniProfileContract
puis cinq JVM Profile/OS, libs/main/headers finaux inchanges. Aucun nouveau total
pour ces replays ; les quinze regressions deja passees ne changent pas de code.
Commandes de regression : les quinze JniSelection/JniCatalogue/JniChoice peuvent
utiliser directement JDK25, classes bindingContract/OS et JAR OS existants,
argument DLL/SO puis categorie ; memes entrees que leurs taches Gradle, sans
nouveau javac si les sources Java restent inchangees. Kernel : getter setup
status() seul ajoute, qualifie par refus de staging avant le decodage du choix
suivant (UTF-16 malforme), pas de campagne native pour un getter passif.

<!-- Scope courant : T172 P46, permissions natives des profils -->
Avant execution : quatre categories natives navigation-profile-request-{resolution,
permissions,lifetime,resources}, et navigation-{configuration,selection,validity,resources}
pour la primitive d'inclusion commune. Etendre les categories existantes avec
matrice des douze droits, grants internes distincts, heritage de reparation,
refus avant travail/callback/allocation et capture builder/copies ; aucune nouvelle
cible. Regression C directe : java-section-request-{resolution,permissions,resources,
lifetime,integration}, java-profile-request-{permissions,repair}, java-repair-layers-
{composition,contracts}. Java : testSectionRequestJava et testProfileRequestJava
pour les vrais consommateurs publics. Windows puis Linux, arbres retenus,
seuls rgn_kernel/rgn.navigation-profile-contracts/rgn.navigation-contracts et
rgn_java/rgn_java_section_request_contract/rgn_java_profile_request_contract/
rgn_java_repair_layers_contract ; aucun buildNative, Studio/Paper, SDK copie.
Java inchange : executer directement SectionRequestContract/ProfileRequestContract
avec JDK25 -Xcheck:jni --enable-native-access=ALL-UNNAMED, classpath bindingContract/OS
et JAR OS existants, argument unique DLL/SO reconstruite ; equivalence des deux
taches sans javac/JAR/SDK inutile. Aucun changement de layout ou generation FFM.
Format C++ write/check, nommage sur DB ciblees finales, non-parses explicites.
Ne pas compter les replays comme de nouvelles validations. Pas de qualification
du profil JNI ou du graphe public tant que le raccord de ses owners reste ouvert.

<!-- Scope courant : T172 P46, NativeChoice prerequis des profils JNI -->
Avant execution : testJniChoice{Composition,Contracts,Ownership,Resources,Consumers}Java,
avec vrais owners main recette/programme et selecteur C++, aucune factory native
parallele. Etats support/vitesse, arbre ALL/ANY/NOT et fallback ; programme garde
ses recettes apres fermeture des sources, caps exactes/reduites et mesures de
phase optionnelles ; parcours de profondeur elevee sous caps, sans recursion C++.
Getter status() des trois builders kernel : recompilation rgn_kernel seule,
aucune mutation algorithmique ; premier refus memoire avant conversion/travail
et avant get() du producteur. Pas de tests miroir du getter ou de campagne kernel.
Source mutable/reentrante, exception identique, Thread et Thread virtuel, share,
inspection copiee sans handles caches. select n'est ni steering compose ni preuve
physique ; registres personnalises/evaluation complete et profils/public restent ouverts.
Regressions : cinq testJniCatalogue{Composition,Contracts,Ownership,Resources,Consumers}Java
et cinq testJniSelection{Composition,Contracts,Ownership,Resources,Consumers}Java
pour Sequence commun extrait dans support ; testJniFoundationErrors.
Windows puis Linux -Xcheck:jni ; seuls
rgn_java/rgn_jni_foundation et kernel retenu, -x generateFfm/configureNative kernel.
Javac -h avant naming cible ; format C++ write/check et Java tokens/idempotence.
Pas de campagne kernel/Studio/Paper, sortie runtime, SDK copie ou rapport brut.

<!-- Complement du scope courant : DefinitionReader local par lot -->
Apres le premier passage 16/OS, rejouer les dix Selection/Catalogue sur chaque OS
pour le seul changement du classificateur commun ; ne pas augmenter le total.
Linux : Java/JAR/headers inchanges ; cmake --build cible rgn_java seule puis
/usr/lib/jvm/java-25-openjdk-amd64/bin/java -Xcheck:jni --enable-native-access=ALL-UNNAMED
-cp <classes/java/bindingContract/Linux>:<libs/rgn-java-bindings-linux-x64.jar>
rgn.JniSelectionContract ou rgn.JniCatalogueContract <librgn_java.so> <categorie>.
Les cinq categories restent composition/contracts/ownership/resources/consumers.
Utiliser les produits existants, aucune regeneration Java ou SDK copie necessaire.
Nommage final sur les cinq TU JNI ; filtre des changements avec chemins JNI exacts,
les transport/movement/model.* homonymes sont hors scope et non modifies.

<!-- Scope courant : T172 P46, selection JNI -->
Avant execution : testJniSelection{Composition,Contracts,Ownership,Resources,Consumers}Java.
Regressions : cinq testJniCatalogue{Composition,Contracts,Ownership,Resources,Consumers}Java
pour les conversions communes extraites, et testJniFoundationErrors pour exceptions.
Ajouter cinq testJniModelOwners{Creation,Captures,Physics,Resources,Diagnostics}Java :
creation declaree extraite en createDeclaredModel commun, admission inchangée.
Windows puis Linux avec -Xcheck:jni, main javac -h. Sources detruites/mutees,
UTF-8 exact, patches complets et inspection sans modele cache, quotas exacts/reduits,
threads virtuels/reentrance et premiere exception, vrais modeles prepares apres
fermeture de selection/catalogue/modeles d'entree ; aucune factory native de test.
Targets rgn_java et rgn_jni_foundation seulement ; kernel rgn_kernel reutilise,
-x generateFfm/-x :rgn-kernel:configureNative, aucun buildNative/campagne/SDK copie.
Formatter C++ write/check, Java tokens/idempotence, naming apres headers sur DB
filtrees retenues. Aucun resultat de ce lot ne clot profils/public ou P46.

<!-- Scope courant : T172 P46, selection possedee C++ -->
Avant execution : rgn.movement-selection-{capture,contracts,resources,ownership,consumers}
et rgn.configuration-capture-{layers,lifetime,movements,resources,consumers}.
Deux targets seuls : rgn.movement-selection-contracts et rgn.configuration-capture-contracts.
Windows puis Linux dans les arbres kernel retenus. Reconfigurer pour le nouveau
source/target ; aucun buildNative ou campagne globale. Source SSO/longue/durees
mutee ou detruite, opaque partage, donnees invalides gelees mais refus du resolveur,
selection vide explicite, quotas exacts/reduits et chaque allocation upstream,
profil/requete reels et interdiction d'elargir les permissions/physiques. L'extraction
CaptureWork/CapturedMovements conserve les calculs et la qualification existante.
Formatter C++ write/check puis nommage sur les quatre unites ciblees apres build.
Aucune qualification JNI, Studio/Paper ou produit ; la selection Java et le raccord
du profil restent requis. Pas de SDK/rapport brut ; conserver objets/libs/outils.

<!-- Complément avant exécution : révision JNI2 -->
Le paramètre natif de préparation change long -> objet ; JNI_REVISION passe à 2,
ABI C reste 25. Nouveau testJniCompatibilityJava : vrai chargeur courant accepté,
fixture JNI_REVISION-1 refusée dans un classloader isolé, deux fois, avant son
entrée ABI C qui lèverait AssertionError. Réutiliser rgn_java_abi_mismatch avec ses
exports C précédents inchangés ; seul target de fixture construit par
buildJniCompatibilityProbe, aucun profile_layout/ancien exécutable. Ajouter
JniValueIsolationJava et rejouer CatalogueConsumers/ModelOwnersCaptures sur JNI2,
Windows puis Linux. Total distinct du lot catalogue : 14 JVM/OS, 28 contrôles ; les
reruns ne changent pas ce compte. NativeLibrary et la fixture sont formatés, noms
sur base ciblée avec ce seul C ajouté ; aucune copie SDK ou ancien kernel requise.

<!-- Scope courant : T172 P46, catalogue JNI et captures communes -->
Avant exécution : testJniCatalogue{Composition,Contracts,Ownership,Resources,Consumers}Java,
Windows puis Linux, -Xcheck:jni. Snapshot réel, UTF-8 exact (NUL/supplémentaire et
surrogate refusé), descriptions complètes, dérivation/partage et captures après
fermeture ; refus atomiques, caps exactes/réduites, collections tentant close,
exceptions et threads virtuels ; vrais modèles hôtes/interpréteurs et préparation
physique après fermeture des catalogues/modèles sources. Aucun factory de fixture.
Les terminaux catalogue/sélection/profil publics restent à basculer ensemble.
Régressions : cinq testJniModelOwners{Creation,Captures,Physics,Resources,Diagnostics}Java
pour readPeer/NativePrepared commun ; testJniFoundationErrors pour les exceptions ;
testSteeringRecipeJava pour Utf8 partagé avec SteeringWire : douze tâches par OS.
Targets rgn_java/rgn_jni_foundation seulement ; kernel retenu, generateFfm et
:rgn-kernel:configureNative exclus ; pas de campagne ni SDK/archive supplémentaires.
Formats C++ write/check, Java tokens/idempotence, naming après headers sur DB ciblée.

<!-- Scope T172 P46 : retrait du catalogue et des modèles Java FFM -->

Exécuter les cinq catégories publiques de `MovementCatalogueContract` ainsi
que les cinq catégories de `JniCatalogueContract` sur Windows et Linux.
Exercer le banc C `rgn.java-movement-model-*` et les bancs directs
`MovementCatalogueFfmContract` et `MovementSourceFfmContract`. Leurs
propriétaires doivent être construits par le protocole qu'ils vérifient.
Vérifier les paquets installés, l'inventaire des projections du JAR et
l'identité de leurs bibliothèques JNI79/C34. Réutiliser les arbres et
relier uniquement le banc C du modèle s'il a été retiré.

<!-- Scope T172 P46 : génération FFM réservée aux bancs -->

Sur Windows et Linux, vérifier le graphe de `buildProduct`, `jar` et des
contrats installés. Compiler le JAR et tester le paquet avec un chemin
jextract inexistant. Contrôler le contenu du JAR et la résolution depuis
le classpath du paquet. Compiler ensuite `ffmContractClasses` avec le
jextract épinglé. Vérifier le runtime C/FFM, la recherche statique et
incrémentale, le catalogue ou la source physique et la géométrie ciblée.
Les lancements Java directs C/FFM ajoutent `classes/java/ffmContract/<OS>`
à la sortie habituelle des contrats purs et au JAR produit.
Réutiliser les bibliothèques JNI79/C34 et les deux paquets locaux.

<!-- Scope T172 P46 : contrôle précoce des sessions avec profil -->

Relier `rgn_java` seulement et compiler les contrats purs sans jextract.
Exécuter les cinq catégories de `JniProfileFacadeContract` avec
`-Xcheck:jni` sur Windows et Linux. Le cas contrats exige `UNSUPPORTED`,
zéro crédit et aucun appel hôte pour un profil statique en Ground,
Volume et Mixed. Rejouer `GroundSessionContract` avec l'argument
`profile` pour le refus du DSL public, puis `testBindingPackage`
avec la bibliothèque et le JAR installés.

<!-- Scope courant : T172 P46, propriétaires JNI modèles/préparation -->
Avant exécution : testJniModelOwners{Creation,Captures,Physics,Resources,Diagnostics}Java,
Windows puis Linux, -Xcheck:jni ; objets réels main JNI, interfaces de résultats et
monde publiques. Création déclarative/hôte/trace et pose indépendante, partage et
fermeture, trajectoire physique live/boundary/couverture/stale, caps exactes et
échecs ignorés, cause/statistiques. Façades publiques historiques NON basculées :
cette qualification interne ne clôt pas P46. Régressions directes :
testMovementCatalogue{Composition,Contracts,Resources,Ownership,Publication}Java
pour MovementDescription commun ; testJniFoundationErrors et testJniFoundationScopes
pour Call/Dispatch. Seuls targets rgn_java/rgn_jni_foundation et kernel retenu ;
-x generateFfm/-x :rgn-kernel:configureNative, pas de campagne ni nouveaux SDK.
Formatter C++ write/check, Java tokens/idempotence et naming DB ciblée après headers.

<!-- Scope courant : T172 P46, vrais adaptateurs JNI des modèles -->
:rgn-java-bindings:testJniFoundation, cinq catégories values/ownership/errors/
resources/scopes enrichies, Windows puis Linux sous -Xcheck:jni. Le banc consomme
les adaptateurs main HostMovementModel/PoseSampler, conversions et contexte réel,
et le main Java compilé sans duplication de support. javac -h main + fixture.
Seule cible rgn_jni_foundation et archive kernel retenue ; pas de transporteur C,
relink de tous les tests, campagne Studio/Paper, nouveau SDK ni archive brute.
Formatter C++ write/check et naming ciblé APRÈS génération des headers ; Java
formatter avec tokens/idempotence. Les terminaux publics du graphe restent à porter.

<!-- Scope courant : T172 P46, allocation native préalable aux propriétaires JNI -->
C++ rgn.movement-allocation-{composition,resources,lifetime,failures,consumers},
régressions rgn.movement-validity, rgn.movement-world-pose,
rgn.catalogue-resources et rgn.profile-resources : neuf CTests par OS.
Construire seulement rgn.movement-allocation-contracts, rgn.movement-contracts,
rgn.catalogue-contracts et rgn.profile-contracts dans les arbres kernel retenus.
Windows puis Linux ; formatter write/check et naming sur les seules unités modifiées.
Pas de campagne JNI/Java/Studio/Paper ni copie SDK : ce lot change le builder C++
et son allocation, sans modifier le transport ou ses callbacks.

<!-- Scope courant : T172 P46, valeurs et chargement JNI publics -->
GeometryValues cinq catégories (vectors/bounds/frames/contracts/consumers),
Rotation quatre (axes/values/wire/placements), PlanarControls trois
(frames/diagnostics/wire), JniValueIsolation, BindingRuntime, NativeAbi,
BindingRuntimePackage : 16 JVM par OS sous -Xcheck:jni, Windows puis Linux.
Compiler main avec javac -h ; une bibliothèque rgn_java avec objets JNI et C
transitoires, ABI25/JNI1. Seulement buildProduct kernel/binding et probes ABI.
Pas de full campaign, relink massif d'anciens tests, copie SDK ou collecte perf.
Anciennes opérations FFM Java retirées avec leurs derniers usages ; codecs de
placement/DTO C conservés s'ils servent encore. Formats/naming ciblés après headers.

<!-- Scope précédent : T172 P45, preuve JNI directe, hors livraison -->
P46 : même scope cinq catégories, consommant le support JNI commun réel ; retrait
des anciens Context/Scratch/Entry/Reference de fixture. Renforcer bulk et vues
dérivées MemorySegment, exceptions avec frame locale, libération de ref sur worker
attaché temporairement, suspension/reprise partageant les vrais crédits.
Seulement : :rgn-java-bindings:testJniFoundation, cinq catégories values,
ownership, errors, resources, scopes, Windows puis Linux, sous -Xcheck:jni.
Source set isolé jniFoundation et bibliothèque de test sans install/package ;
javac -h, kernel rgn_kernel retenu et seul target rgn_jni_foundation.
Aucune génération FFM ou relink des anciens exécutables, aucun SDK copié.
Monde vide de fixture : pas de qualification physique/actuation/Studio/Paper.
Formatter C++ épinglé et naming avec la seule DB JNI ; Java tokens/idempotence.

<!-- Scope précédent : T172 P44g, contextes des modèles hôtes -->
C prepared-movement cinq catégories enrichies : values/contracts/resources/ownership/consumers.
Régressions C movement-model ownership/consumers, movement-preparation ownership/consumers,
movement-catalogue ownership et composition host-table : 11 CTests par OS.
JVM PreparedMovement cinq catégories enrichies ; NativeAbi, TrajectoryConsumers,
EngagementOwnership, SourceCompositionHostJourney/HostRefusals,
GenericPreparationOwnership/Consumers, MovementCatalogueOwnership/Publication : 14 tâches par OS.
ABI25 : signatures physiques migrées vers le token réel, evaluateInWorld et deux exports ;
probes définition complètes, FFM local sous cap inchangé, aucun SDK copié.
Build rgn_java + prepared_movement/movement_model/movement_preparation/movement_catalogue/
source_composition contracts, profile_layout/abi_mismatch seulement.
Formatter/naming C++ ciblés ; Java formatter/tokens/idempotence/imports.
Compilation Java Windows puis Linux séquentielle. Pas de campagne générale/Studio/Paper.

<!-- Scope courant : T172 P44f, insertion commune Java et racines -->
JVM MovementCatalogue cinq catégories enrichies (composition/contracts/resources/ownership/publication),
SourceCompositionChain/HostJourney/HostRefusals, PreparedMovementOwnership,
GenericPreparationOwnership/Consumers, SteeringPhaseRegistryRealization/Continuation,
MovementSourceOwnership/Publication : 15 tâches par OS, Windows puis Linux. La catégorie GenericPreparationConsumers
réinsère une trace avant préparation/exécution après fermeture du modèle entrant.
Réinsertions de captures déclarées/traces/hôtes, prêts exacts/dédupliqués,
remplacements, profils/request/repair et commandes/reçus Ground/Volume/mixte.
Racines de disponibilité source distinctes de la sélection ; refus/fermetures.
ABI24/C/FFM inchangés : aucun rebuild/génération/CTest/campagne globale.
Formatter Java épinglé, tokens/idempotence/imports ; objets/classes réutilisés.

<!-- Scope courant : T172 P44f, prêts metadata des modèles -->
C movement-catalogue cinq catégories enrichies (composition/contracts/resources/ownership/publication)
et movement-model ownership/consumers. JVM NativeAbi, MovementCatalogueOwnership,
PreparedMovementOwnership, SourceCompositionChain et les cinq MovementCatalogueFfm
(ownership enrichi de vrais prêts Java), Windows/Linux : neuf tâches JVM par OS. ABI24 pour trois
exports, aucun record nouveau ; FFM local sous cap inchangé. Build rgn_java,
movement_catalogue/movement_model contracts, profile_layout/abi_mismatch uniquement.
Formatter/naming ciblés ; Java séquentiel par OS, sans SDK/campagne générale.

<!-- Ajustement P44e : défaut C découvert par la cause Java -->
C prepared-movement cinq catégories Windows/Linux : métadonnées invalides initiales
ne rappellent pas validate ; l'adaptateur déjà latched ne rappelle pas pose/validate.
Rebuild ciblé rgn_java + rgn_java_prepared_movement_contract, aucun ABI/génération.
Formatter/naming ciblés, puis scope Java 19 tâches par OS ci-dessous.

<!-- Scope courant : T172 P44e, façade Java individuelle -->
JVM PreparedMovement cinq catégories (values/contracts/resources/ownership/consumers),
Trajectory cinq, GenericPreparation cinq ; EngagementOwnership, MovementCatalogueOwnership,
SourceCompositionChain et NativeAbi : 19 tâches par OS. C/FFM ABI23 inchangés :
pas de génération/rebuild/relink ni CTest/campagne Kernel/Studio/Paper. Les records
communs migrés sont compilés avec leurs consommateurs ; les algorithmes restent natifs.
Formatter Java/tokens/idempotence, imports seuls ; Windows puis Linux séquentiels.

<!-- Scope courant : T172 P44e, candidat individuel C -->
C prepared-movement : values/contracts/resources/ownership/consumers ; C movement-
preparation et trajectory cinq catégories chacune, movement-model ownership/consumers.
JVM : NativeAbi et GenericPreparation cinq catégories. Windows/Linux ; ABI23,
probes des nouveaux champs, génération locale sous cap inchangé, sans SDK copié.
Seules cibles native rgn_java, prepared_movement/movement_preparation/trajectory/
movement_model contracts, profile_layout et abi_mismatch. Pas de campagne générale.
Formatter write/check et naming ciblé sur bases existantes. Java séquentiel par OS.

<!-- Scope courant : T172 P44d, façade Java générique -->
Java : GenericPreparation cinq catégories (values/contracts/resources/ownership/
consumers), Trajectory cinq, EngagementOwnership, MovementCatalogueOwnership,
SourceCompositionChain, SampledSearch et NativeAbi. Natif/généré ABI22 inchangés :
exclure buildNative/generateFfm ; pas de relink des anciens exes. Compiler/tester
Windows puis Linux séquentiellement (tmp Java partagé). Formatter Java avec
conservation tokens/idempotence ; pas de campagne Kernel/Studio/Paper/C générale.
Les nouveaux tests exercent les callbacks, roots après fermeture et reçus natifs.

<!-- Scope courant : T172 P44d, préparation C générique -->
C : movement-preparation cinq catégories ; régressions engagement ownership/consumers,
trajectory cinq catégories (codec partagé), ground-contract (séquences historiques).
JVM : NativeAbiJava et SampledSearchJava (helper de préparation historique partagé).
Windows/Linux ; compilations Java des deux OS séquentielles (les classes sont
séparées mais le tmp incrémental du task reste commun). Après compilation explicite
et sans modification de Java/généré, exclure compileJava/compileBindingContractJava
lors du seul lancement ciblé. Ne pas reconstruire le natif après un correctif Java
seul de la probe. Seules cibles rgn_java, movement_preparation/engagement/trajectory/
ground contracts, profile_layout et abi_mismatch dans les arbres actuels. Pas de
campagne Kernel/Studio/Paper ; modèles et physique C++ inchangés. FFM local puis
compilation Java sous cap jextract inchangé, sans copie SDK/package/install.
Nommer/formatter seulement le code possédé ; rapports de contrôle en mémoire et
PYTHONDONTWRITEBYTECODE=1, exes inactifs retirés après qualification.

<!-- Scope courant : T172 P44d, owner commun des modèles -->
Scope ciblé : rgn_java_movement_model_contract, cinq catégories valeurs/contrats/
ressources/ownership/consommateurs ; régressions C movement-catalogue (cinq),
composition-host-table et engagement ownership/consumers après destruction commune.
JVM : NativeAbi, MovementCatalogueOwnership, EngagementOwnership et
SourceCompositionChain et SampledSearch ; pas de campagne Kernel/Studio/Paper. Build ciblé rgn_java,
les quatre exécutables C de ces lots, profile_layout et abi_mismatch, arbres actuels.
Génération FFM locale sur les deux OS puis Java, sans package/install/copie SDK.
Le nouveau consommateur prépare une vraie séquence C++ trace + déclaration ;
les effets/reçus hôtes restent vérifiés par les régressions déjà concernées.

# Validation pendant la conception de la refonte

P44c façade et prêt : cinq Engagement{Values,Contracts,Resources,Ownership,Consumers}Java
Windows/Linux. Reçus réels, queries, captures avant/pending/après effets, after-close,
modèle hôte réellement conservé sans plan, refus de close du modèle puis libération,
thread/réentrance/erreur atomique, grants/wire/native caps exacts/réduits ; Ground,
Volume et mixte plans/sessions jusqu'aux reçus. Régressions directes : cinq
Trajectory{Values,Boundaries,Contracts,Resources,Consumers}Java (MovementStatus
partagé), testSourceCompositionChainJava, testMovementCatalogueOwnershipJava et
testNativeAbiJava. C : cinq engagement, cinq trajectory et steering-phase-contract,
comme scopes précédents, plus contrat de prêt natif dans engagement ownership.
Le getter inline model() ne change aucun algorithme ; pas de campagne Kernel.
Probe complet du HostMovementDefinition modifié, génération FFM ABI20 locale et
cap 65536 inchangé ; build Kernel archive puis seules cibles binding nécessaires.
Arbres réutilisés, pas de SDK ni archive ; naming ciblé, format C++ write/check et
Java tokens/idempotence. Coordination/trace gardent leur helper inchangé : ne pas
annoncer leurs campagnes globales qualifiées par ces seuls contrôles.

Pour P44c première unité C : cinq engagement-{values,contracts,resources,ownership,
consumers} par OS. Capture native après reçu, absence avant/pending/arrêt, bounds
sur intervalles et snapshots indépendants après avance/fermeture du plan, caps
capture et work exacts/réduits, sortie sans bounds sur refus, thread/CallGuard,
completion réelle et snapshots restant sans autorité. Modèle cubique natif de ce
corpus : aucune qualification de la rétention Java de modèles hôtes déduite.
Régressions directes du codec partagé : cinq trajectory-{values,boundaries,
contracts,resources,consumers} C et steering-phase-contract C. ABI 19 : probes de
chaque champ des deux nouveaux records, génération FFM locale sous cap inchangé,
testNativeAbiJava Windows/Linux (dont lib incompatible). Pas de campagne globale,
SDK ou archive brute. Les modèles hôtes et la façade Java auront leur scope exact
avant qualification ; P44c reste ouvert après cette première unité.

Pour P44b : trois quota-{limits,arenas,upstream} kernel, cinq trajectory-
{values,boundaries,contracts,resources,consumers} C et cinq TrajectoryContract
Java de mêmes catégories, Windows/Linux. Vérifier sample complet, intervalles,
native anchor-boundary/refus/couverture/source, tokens expirés/hors thread,
budgets/scratch ignorés et consommateurs Ground/Volume/mixte jusqu'aux reçus.
Régresser les scopes partagés : steering-phase-contract C,
profile-steering-{physics,resources} C, movement-source-contracts C ;
Java testSteeringPhaseJava (entrée phase seule), testSteeringProgramPhaseJava,
testSteeringRecipePhaseJava, testNavigationContextJourneysJava,
testSourceCompositionChainJava, testMovementSourceFfmCompositionJava,
testSearchQueryResourcesJava, testIncrementalQueryResourcesJava,
testVolumeProviderResourcesJava et testNativeAbiJava. Préciser tout nom de tâche
qui diffère de ce relevé avant exécution. Compiler les objets des fixtures C/C++
migrées au nouveau callback, sans relinker leurs exécutables hors scope.
Contrats P44b : ajouter le sample manquant d’un modèle opaque et une frontière
invalidSettings ignorés par le validateur ; les deux refus doivent rester terminaux.
Rejouer les cinq Trajectory et régressions directes après cette correction, sans
rejouer QuotaResource inchangé.
Pas de campagne globale ; formatter/naming sur les seuls C++/C possédés modifiés,
avec bases de compilation existantes et unités non parsées explicites.

Pour P44a, préalable de génération uniquement : inventaire des 381 tags de
records et quatre callbacks mal classés, puis comparaison en mémoire des noms
et SHA256 de tous les Java générés Windows/Linux (441 par OS avant changement).
Générer avec les outils et arbres existants, cap 65536 inchangé. Qualifier les
stubs obtenus : testNativeAbiJava, testSteeringProgramJava (callback d'acquisition),
testNavigationContextProgramSourceJava (frame/acquisition du suivi),
testJextractArguments. Ajouter testMovementCataloguePublicationJava et
testVolumeProviderConsumersJava sur les deux OS pour les typedefs conservés hors
des quatre callbacks reclassés. Refus generateFfm au cap mesuré moins un :
l'ancienne génération doit rester byte-identique, puis appel nominal incrémental. Cinq
catégories : catalogue typé, surface générée, refus/cap, ABI, consommateurs réels.
Pas de build natif, campagne algorithmique, nouveau SDK ou archive de preuves.

Pour P43f : cinq catégories geometry-values-{vectors,bounds,frames,contracts,
consumers} C et GeometryValuesContract Java Windows/Linux. Les consommateurs
préparent leurs positions/bornes/repères avec les résultats natifs, puis utilisent
une ressource et un parcours physique jusqu'au reçu. Régressions directes :
GroundImportContract values/consumers (conversion settings partagée), contrôles
planaires existants et NativeAbiContract (deux records, tous offsets, ABI 17).
Formatter/naming sur C++ possédé modifié ; format Java tokens/idempotence.
Arbres existants, cap jextract 65536 inchangé, pas de copie SDK ni campagne globale.

Pour P43a : cinq destination-table-{composition,contracts,resources,ownership,
publication} C/C++ ; régressions directes : cinq incremental-query-* (adaptateur
partagé), cinq search-query-* (codec de statistiques) et cinq destination-field-*
(builders physiques et propriétaire commun). Windows/Linux, builds existants.
Le kernel n'est pas modifié ; aucun nouveau test d'algorithme global n'est demandé.
Ensuite cinq DestinationTableContract Java mêmes catégories, DestinationFieldContract
physique et NativeAbiContract, puis IncrementalQueryContract resources et
SearchQueryContract resources pour les codecs partagés : neuf JVM par OS.
Fixer toute extension nécessaire de scope avant ses tests. Pas de campagne complète.

Pour P42b2 : cinq MovementCatalogueContract {composition,contracts,resources,
ownership,publication} Java par OS, dans les arbres existants. Versions et copie
bornée, descriptions complètes, sélection vide/patches, caps exacts et moins un,
fermeture catalogue/sélection avant terminal, builder abandonné/remplacé/échoué,
thread/réentrance et modèles hôtes refusant close jusqu'aux derniers dépendants.
Publication exerce Ground/Volume/mixte × plan statique/session réparable avec
commandes/reçus/arrivée via les intégrateurs existants. Régressions directes :
MovementRequestContract, SectionRequestContract, ProfileRequestContract,
ProfileCompositionContract, VolumeContract et SourceCompositionContract chain.
Pas de génération FFM, rebuild natif ou campagne globale sans modification de
leurs inputs ; les stubs/produits actuels sont qualifiés dans P42a/P42b1.
Format Java possédé, tokens/idempotence ; aucun changement C++ n'est prévu.

Pour P42b, commencer par la génération FFM et la compilation main/bindingContract
dans les arbres existants, cap jextract inchangé. Etendre le probe profile_layout
aux neuf nouveaux records du catalogue ; testNativeAbiJava sur Windows/Linux
vérifie tailles/alignment/offsets et refus ABI incompatible. Ajouter les appels
générés réels de catalogue avant d'annoncer leur qualification : composition,
contrats, ressources, ownership et publication. Aucun passage de stubs ne
qualifie une façade publique ou une nouvelle physique. Scope des consommateurs
Java à préciser avant leurs tests, selon les owners réellement modifiés.

Pour P42a, construire le transport et movement_catalogue_contract dans les arbres
existants. Cinq catégories {composition,contracts,resources,ownership,publication}
par OS, plus les profils consommateurs directs selon les branches effectivement
modifiées. Ajouter un parcours SourceComposition sous catalogue possédé si ce
constructeur est raccordé. Régressions : cinq repair-layers-*, cinq smoothing-registry-*,
volume-contract/mixed-contract et composition-{journeys,repair,catalogue}.
Pas de campagne générale ou génération Java dans ce lot C. Format épinglé et
naming sur les seules unités modifiées, non parsées explicites.


Pour P41b, générer FFM et compiler Java main/bindingContract avec les outils locaux,
arbres existants et cap jextract inchangé. Cinq SmoothingRegistryContract
{composition,contracts,resources,ownership,publication}, puis NaturalCubicContract,
VolumeContract, SectionRequestContract, ProfileCompositionContract et
SourceCompositionContract {chain} : 10 JVM par OS. Les trois domaines doivent
exercer réellement des callbacks de registre, plans/sessions et commandes/reçus.
Côté C++, reconstruire rgn_java et le contrat smoothing_registry ; cinq catégories
smoothing-registry-* plus volume-contract et mixed-contract : 7 CTests par OS.
Format épinglé et naming des seules unités C++ modifiées, non parsées explicites.
Pas de campagne incrémentale globale, copie SDK ou nouveau build tree.


Pour P41a, construire dans les arbres natifs existants la DLL/SO et le nouveau
rgn_java_smoothing_registry_contract. Cinq catégories {composition,contracts,
resources,ownership,publication} par OS. Régressions directes : rgn_java_volume_contract
(smoothing/host/repair et exécution), rgn_java_mixed_contract (jonctions protégées),
et les cinq repair-layers-* (profils à clés et ABI inchangée). Pas de campagne
globale, génération FFM/Java ou copie SDK ; celles-ci appartiennent au raccord
P41b. Format épinglé puis naming sur les seules unités C++ modifiées, avec les
bases existantes et signalement explicite des unités non parsées.


Pour P40c.5, compiler main/bindingContract hors ligne avec FFM et bibliothèques
existants. Cinq RepairLayerContract {composition,contracts,resources,ownership,
publication} ; régressions directes : cinq IncrementalContextContract, cinq
SearchLayerContract, cinq ProfileCommonContract et les mains SectionRequestContract
et ProfileCompositionContract (22 JVM par OS). L'assemblage unique remplace aussi
les branches transferts/modèles/domaines/programmes : ajouter les six catégories
SourceCompositionContract {gravity,gravityRefusals,hostJourney,hostRefusals,domains,
chain}, soit 28 JVM par OS. Le lot vérifie couches/provenance,
permissions avant clé, quotas agrégés et parcours/réparations physiques par les
fixtures existantes. Aucun rebuild natif sans modification C++, nouvelle copie
SDK, téléchargement ou campagne globale.


Pour P40c.4, compiler main/bindingContract Java hors ligne, FFM existant, puis
cinq IncrementalContextContract {journeys,contracts,resources,ownership,publication}.
Régressions directes : cinq IncrementalRegistryContract, cinq SearchContextContract,
cinq NavigationContextContract {values,ownership,journeys,resources,epochs}, et
SourceCompositionContract {journeys,ownership,repair} : 23 JVM par OS. Vrais
LPA*/D* Lite/D* personnalisés, commandes/reçus/arrivée Ground/Volume/mixte et
réparation sous autorité engagée ; pins, diagnostics isolés, caps et refus sans
publication. Même bibliothèque/arbres/outils, pas de rebuild C++ sans changement
natif, campagne globale ou copie SDK. Couches communes/requête Java encore ouvertes.

Pour P40c.3, compiler main/bindingContract Java hors ligne avec FFM et bibliothèques
existants. Cinq IncrementalRegistryContract {composition,contracts,resources,
ownership,publication}, puis cinq de chaque IncrementalQueryContract,
IncrementalFfmContract, SearchRegistryContract, SearchDelegationContract,
SearchContextContract et SearchQueryContract : 35 JVM par OS. Le partage des owners
et callbacks justifie ces régressions directes. La correction du workspace
consumer reconstruit rgn_java_incremental_registry_contract et
rgn_java_incremental_query_contract, puis les cinq incremental-registry-* et
cinq incremental-query-* par OS ; format épinglé et naming des deux unités C++. Vrais trois solveurs délégués,
mutations/capacités, nesting, refus de fermeture, slots/leases, grants exacts et
copies atomiques. Aucun rebuild C++ sans changement natif, campagne globale,
téléchargement ou copie SDK. La capture incrémentale Java reste ensuite à faire.

Pour P40c.2, compiler Java main/bindingContract hors ligne, FFM existant, puis
cinq IncrementalQueryContract {search,contracts,resources,ownership,publication}.
Régressions directes : cinq IncrementalFfmContract, cinq SearchQueryContract et
cinq SearchFfmContract, soit 20 invocations JVM par OS. Vérifier graphes orientés,
batches partagés, vrais trois solveurs, update/reanchor/refresh, grants exacts,
quotas wire/callback, confinement/vues et publication. Pas de rebuild natif sans
modification C++, campagne globale ou copie de package ; mêmes arbres/outils.
Le registre/factories custom, les captures et couches Java restent le lot suivant.

Pour P40c.1, générer FFM puis compiler Java main/bindingContract hors ligne
avec les distributions JDK/jextract 25 existantes. Exécuter cinq
IncrementalFfmContract {search,contracts,resources,ownership,publication} et cinq
SearchFfmContract identiques plus NativeAbiContract : 11 invocations JVM par OS.
Vérifier vrais solveurs, graphes/batches/délégation et upcalls, ressources
originales, capacités, ownership et copie atomique. Les records capture/profils
sont générés mais aucune façade/parcours personnalisé Java n'est annoncé.
Pas de rebuild natif, package copié ou campagne globale ; classes/arbres existants.
Conserver le plafond d'arguments jextract et relever la taille réelle par OS.

Pour P40b.2b.2 (transport des couches), construire rgn_java_repair_layers_contract,
rgn_java_navigation_context_contract, rgn_java_source_composition_contract,
rgn_java_section_request_contract et rgn_java_incremental_registry_contract.
Cibler cinq java-repair-layers-*, context-repair-layers et composition-repair-layers.
Régressions directes : les 26 contrats du scope capture P40b.2 et les cinq
section-request-* : 38 contrats natifs par OS. Puis cinq SearchLayerContract,
cinq NavigationContextContract initiaux et SourceCompositionContract journeys/ownership
sur chaque nouvelle bibliothèque (classes existantes, anciennes ABI) : 50 exécutions
par OS. Trois clés/factories distinctes : priorité/provenance, permissions avant
lecture, ambiguïtés, caps agrégés/exacts, ownership et publication atomique.
Parcours Ground/Volume/mixte jusqu'aux commandes/reçus et réparation engagée pour
chacun des trois rôles ; aucune façade Java incrémentale nouvelle déduite de ce lot.
Windows/Linux, mêmes arbres ; formatter write/check puis naming par compdb des
seuls fichiers touchés. Aucun nouveau paquet SDK/campagne/profil/cache implicite.

Pour P40b.2b.1 (socle natif), construire seulement rgn.navigation-profile-contracts.
Cibler les cinq navigation-profile-repair-layers-{values,contracts,resources,lifetime,consumers}
et les dix-sept catégories principales navigation-profile-* existantes (sans
following-*, déjà distinctes). Windows/Linux, mêmes arbres ; formatter write/check
et naming des fichiers touchés avec les compdb existantes. Vérifier priorité,
provenance externe et snapshot interne distincts, validations des déclarations
surchargées, refus sans publication, budgets/keys exacts, propriété et vraie
préparation Ground par les trois factories natives. Ce sous-lot ne clôt pas le
transport par couche ni ses commandes/reçus C Ground/Volume/mixte ou sa façade Java.

Pour P40b.2 (capture), construire rgn_java_navigation_context_contract et
rgn_java_source_composition_contract, puis les sept context-incremental-* et
composition-incremental-{journeys,repair}. Régressions directes : cinq context-*
initiaux, cinq context-registry-*, composition-{journeys,ownership,repair,registry},
et les cinq incremental-registry-* (cible existante). Windows/Linux, mêmes arbres.
Qualifier les trois vrais backends, commandes/reçus, mutation en mouvement sous
grant explicite (candidat possédé C), refus de fermeture de registre, thread, clés absentes et budgets
exacts. Publication exerce le refus sur collision sans admission ni commande. Format épinglé et naming des
fichiers C/C++ touchés, avec les bases de compilation existantes.
Puis les cinq NavigationContextContract initiaux et SourceCompositionContract
journeys/ownership sur chaque bibliothèque reconstruite, classes existantes
et ancienne ABI inchangée : 26 contrats natifs + sept invocations JVM par OS.
Les clés de réparation commune/profil/requête et la façade Java restent ouverts.

Pour P40b.1, construire rgn_java_incremental_registry_contract,
rgn_java_incremental_query_contract et rgn_java_search_query_contract.
Cibler cinq rgn.java-incremental-registry-{composition,contracts,resources,ownership,publication},
les cinq rgn.java-incremental-query-* et les quinze rgn.java-search-{query,registry,delegation}-*.
Windows/Linux : 25 contrats natifs par OS ; puis les cinq SearchFfmContract
JVM sur chaque bibliothèque reconstruite (30 exécutions ciblées par OS).
Qualifier vraies factories/délégation vers LPA*/D* Lite/D*, imbrication,
changements/grants cohérents et contradictoires, caps, vues et copie atomique.
Pas de capture/Java incrémental annoncé. Arbres existants, format épinglé,
audit naming ciblé des fichiers touchés avec les compdb existantes.

Pour P40a, construire rgn_java_incremental_query_contract et la cible de
régression directe rgn_java_search_query_contract, dans les arbres existants.
Cibler les cinq rgn.java-incremental-query-{search,validity,resources,ownership,publication}
et les quinze rgn.java-search-{query,registry,delegation}-* : 20 contrats C par OS.
Tester réellement LPA*/D* Lite/D*, update/reanchor/refresh, batches immuables,
IDs/arcs entrants, refus de grants/révisions, tokens et copie atomique. Puis cinq
SearchFfmContract JVM sur la bibliothèque reconstruite (classes Java existantes,
ABI antérieure inchangée). Windows/Linux : 25 exécutions ciblées par OS ; format
épinglé write/check et naming des seuls fichiers touchés avec compdb existante.
Aucun registre personnalisé/Java ou parcours physique n'est déduit de ce lot C.

Pour P39.4b.2e, compiler Java/FFM hors ligne et cibler SearchLayerContract :
composition, contracts, resources, ownership, publication. Vérifier les clés
commune/profil/requête via le résolveur natif, origines/snapshots copiés, refus
STRATEGY avant décodage, caps de clé/wire/crédits et réparation inchangée.
Parcours délégués A*/Dijkstra Ground/Volume et mixte à deux corps jusqu'aux reçus,
avec refus physiques. Régressions directes : ProfileCommonContract (cinq),
SectionRequestContract, ProfileCompositionContract, ProfileProgramContract,
SearchDelegationContract (cinq), SourceCompositionContract journeys/ownership.
Windows/Linux : 20 invocations JVM par OS, arbres/bibliothèques existants ;
aucune reconstruction C++ ni campagne complète. Le DSL global reste ouvert.

Pour P39.4b.2d, générer FFM/compiler Java hors ligne et cibler les cinq catégories
SearchDelegationContract (composition/contracts/resources/ownership/publication),
avec commandes/reçus des parcours Ground/Volume/mixte et vraies factories
imbriquées vers A*/Dijkstra C++. Régressions directes : SearchFfmContract,
SearchRegistryContract, SearchContextContract (cinq chacune), SearchQueryContract
(cinq, emprunt direct modifié), SourceCompositionContract journeys/ownership.
Windows/Linux : 27 invocations JVM par OS, bibliothèques natives/arbres existants,
aucune reconstruction C++ ni campagne générale. Vérifier les six fonctions et
le record générés, quotas, vues/Entry, réentrance et publication atomique.
Les clés par couche et le DSL complet restent ouverts.

Pour P39.4b.2c, construire uniquement rgn_java_search_query_contract puis cibler
les cinq rgn.java-search-delegation-{search,validity,resources,ownership,publication}
et les dix rgn.java-search-{query,registry}-* de la même cible. Couvre délégation
intégrée/personnalisée, arbre borné, PMR/crédits communs, partition états/file,
tranche, IDs/tokens, retirement et copie atomique. Windows/Linux, format épinglé
et audit des unités touchées avec compdb existantes. Pas de campagne générale
ou qualification Java déduite : FFM/façade/parcours physiques restent à raccorder.

Pour P39.4b.2b, compiler Java hors ligne et cibler SearchContextContract :
journeys, contracts, resources, ownership et publication. Trajets physiques
Ground/Volume statiques et réparables, composition mixte à deux corps avec le
registre sélectionné et les solveurs C++ intégrés ; factories Java limitées aux
refus/lifetimes (ne qualifient pas leurs parcours physiques). Vérifier les causes
par plan, create partiel, slots, fermeture, GC/confinement/réentrance et retirement.
Régressions directes : cinq catégories SearchRegistryContract, les cinq catégories
initiales NavigationContextContract (journeys/ownership/resources/epochs/values),
SourceCompositionContract journeys/ownership et FollowingRegistryContract
callbacks/ownership (HostCallbacks partagé). Windows/Linux, arbres/bibliothèques
existants ; aucune reconstruction native ni campagne générale.

Pour P39.4b.2a, compiler Java et cibler SearchRegistryContract : composition,
contracts, resources, ownership et publication. Vérifier les états isolés,
snapshots cached, workspace/consumer/scratch, refus ignorés, create partiel,
destruction unique et causes de query/retirement distinctes. Régressions :
SearchQueryContract et SearchFfmContract (cinq catégories chacun). Bibliothèques
natives existantes, JDK/jextract locaux hors ligne, Windows/Linux. Ce lot direct
ne clôt pas le raccord aux contextes/profils et ses parcours physiques.

Pour P39.4b.1, compiler Java et cibler SearchQueryContract : search, contracts,
resources, ownership et publication. Vérifier la source publique et les vrais
A*/Dijkstra natifs, états/refus distincts, callbacks et scratch expirés, crédit
d'origine et copie possédée/atomique. Régressions directes : SearchFfmContract
(cinq catégories), SampledSearchContract et SectionRequestContract, consommateurs
du SearchWire existant. Windows/Linux, compilation hors ligne et bibliothèques
existantes ; aucune reconstruction native ni campagne générale. Le registre et
les parcours physiques publics personnalisés restent à réaliser.

Pour P39.4a, générer FFM puis compiler main/bindingContract hors ligne avec
jextract/JDK 25 existants. Cibler SearchFfmContract : search, contracts,
resources, ownership et publication. Exercer les solveurs natifs sur source
Java et le protocole create/advance/copy/cancel/destroy d'une extension à un
arc explicitement limitée. Régressions directes : les quatre catégories
SteeringRegistryFfmContract et NativeAbiContract (consommateurs de génération).
Windows/Linux, arbres existants, aucune reconstruction native ou campagne
Studio/navigation globale pour la seule génération et ses tests de protocole.
La façade publique et les parcours physiques de ses chaînes restent à qualifier.

Pour P39.3, construire rgn_java_navigation_context_contract,
rgn_java_source_composition_contract et rgn_java_section_request_contract.
Cibler les cinq rgn.java-context-registry-{journeys,ownership,resources,epochs,keys}
et rgn.java-composition-registry, puis les régressions directes
rgn.java-context-{journeys,ownership,resources,epochs,values},
rgn.java-composition-* et rgn.java-section-request-* présentes dans CTest.
L'extension de test délègue à A* natif par les vues de source C ; vérifier
les callbacks réels, les propriétaires, les clés commune/profil/requête,
les permissions et les commandes/reçus des parcours admis. Utiliser les
arbres Windows/Linux existants, format et audit ciblé. Ce raccord C ne
qualifie pas la façade Java des stratégies personnalisées.
La correction de CallGuard touche aussi les callbacks déjà exposés : rejouer
les dix rgn.java-search-{query,registry}-* et les cinq
rgn.java-steering-registry-* après reconstruction de leurs deux cibles.
Scope final : 39 tests C par OS ; pas de campagne kernel/Studio/JVM générale.

Pour P39.2, reconstruire rgn_java_search_query_contract et cibler les cinq
rgn.java-search-registry-{search,validity,resources,ownership,publication}
ainsi que les cinq rgn.java-search-query-* existants. Vérifier le vrai cycle
create/advance/copy/cancel/destroy, les vues de source natives, les refus
ignorés, la tranche d'expansion, la publication atomique, le nettoyage de
create partiel et la rétention des stubs via le registre. L'extension de test
est limitée aux étoiles à un saut ; elle refuse les autres graphes.
Rejouer le consommateur C rgn.java-steering-phase-contract (header étendu)
et les dix rgn.search-* / rgn.dijkstra-* du scope P39.1. Windows/Linux,
arbres et budgets existants ; pas de campagne Studio/navigation/JVM globale.
Le raccord aux contextes/profils et la façade Java restent des lots distincts.

Pour P39.1, construire rgn_java_search_query_contract et cibler les cinq
rgn.java-search-query-{search,validity,resources,ownership,publication}.
Le socle transporte SearchQuery/SearchSpace réels : A*/Dijkstra, source
complète/partielle, crédits/scratch, révisions, annulation, confinement,
réentrance et publication atomique du chemin. Rejouer seulement les
rgn.search-* et rgn.dijkstra-* du target kernel rgn.search-contracts.
Arbres Windows/Linux existants, format puis audit des unités modifiées.
Aucune campagne de navigation, Studio ou JVM nécessaire tant que
l'enregistrement de factories et la façade Java ne sont pas raccordés.
Ce socle direct ne qualifie pas ces extensions encore absentes.

Pour P38b.3b, construire les six cibles C concernées dans les arbres
Windows/Linux existants : steering_program_phase, steering_phase,
steering_registry, steering_recipe, steering_program et
profile_steering_program, avec les préfixes rgn_java_ et suffixes _contract.
Cibler les cinq rgn.java-steering-registered-phase-* et leurs régressions
programme/data-source/recette/registre/profil/phase simple : 37 tests par OS.
La fixture C vérifie l'ABI/protocole ; sa référence ne prouve pas un
actionneur indépendant. Côté JVM, SteeringPhaseRegistryContract cible
realization, validity, callbacks, resources et continuation, avec le
driver physique partagé. Ajouter SteeringRegistryContract (cinq catégories),
SteeringProgramPhaseContract, SteeringRecipePhaseContract,
SteeringRecipeContract, SteeringProgramContract et NativeAbiContract.
Génération FFM et compilation hors ligne, puis 15 invocations ciblées par OS.
Pas de campagne générale. Le scratch de la demande de test personnalisée
est explicitement configuré ; aucun agrandissement implicite du grant.

Pour P38b.3a, cibler `FollowingRegistryContract` journeys, admission,
callbacks, resources et ownership. Vérifier les huit trajets
Ground/Volume × plan/session × préférence/programme, les callbacks
réellement appelés, les commandes/reçus, la rétention/refus/remplacement
et le retrait lors d'une admission sans suivi autorisée. Le déplacement
du départ utilise D* Lite ; LPA* doit conserver son refus explicite.
Un suffixe terminal protégé conserve son mouvement ; le lot exige aussi
un suffixe où le nouveau calcul est réellement appelé. Régressions :
les cinq catégories de `SteeringRegistryContract`,
`FollowingOwnersContract` (inclut FollowingContract et OrientedFollowingContract),
`NavigationContextContract programSource`
et `OrientedContextContract program-facing`. Compilation et JVM ciblées
sur les deux OS, arbres et jextract existants. Aucune reconstruction
native ni campagne globale nécessaire pour ce seul raccord Java.

Pour la façade de registre P38b.2, cibler les cinq catégories de
`SteeringRegistryContract` : composition, metadata, contracts, resources,
ownership. Elles exercent recettes/programmes personnalisés, acquisition
choisie, toutes les variantes de drive et les blocs de callback,
confinement, scratch expiré et refus de quotas. Rejouer les quatre
catégories FFM ci-dessous et les six régressions directes
`SteeringRecipeContract`, `SteeringProgramContract`,
`SteeringProgramPhaseContract`, `SteeringCompositionContract`,
`NativeAbiContract` et `OrientedContextContract program-facing`.
Les tâches `testSteeringRegistry{Composition,Metadata,Contracts,Resources,Ownership}Java`
sont enregistrées dans `check`. Compilation/JVM locales ciblées, sans
reconstruction native globale. Le suivi personnalisé Java reste hors
de ce lot de préférences, même si la régression du suivi intégré passe.

Pour la génération FFM P38b.1, cibler les quatre catégories de
`SteeringRegistryFfmContract` : composition, contracts, resources et
ownership. Elles traversent les stubs générés, y compris la clé C par
valeur, la validation sans calcul à poids nul, les sorties malformées,
les crédits/scratch natifs et les jetons expirés. Utiliser jextract
local et `compileBindingContractJava` hors ligne ; exécuter les classes
contre la bibliothèque de l'arbre existant de chaque OS. Les tâches
`testSteeringRegistryFfm{Composition,Contracts,Resources,Ownership}Java`
sont aussi disponibles ; depuis P46 leur dépendance `buildProduct` construit
la bibliothèque seule. Le `buildNative` plus large appartenait au build historique. Régressions directes : `SteeringRecipeContract`,
`SteeringProgramContract`, `SteeringProgramPhaseContract`,
`OrientedContextContract program-facing` et `NativeAbiContract`.
Ce lot de transport ne qualifie pas la façade publique du registre.

Le scope historique P38 ciblait `rgn.java-steering-registry-*` pour les inscriptions,
callbacks, recettes/programmes et le suivi Ground réellement exécuté.
Ajouter les régressions directes `rgn.java-steering-recipe-*`,
`rgn.java-steering-program-*` et `rgn.java-profile-steering-program-*`.
Le filtre de programme inclut les phases. Construire aussi
`rgn_java_steering_program_phase_contract` avant CTest pour que les
exécutables de ces régressions correspondent à la bibliothèque courante.
Les appels directs sont couverts par `rgn.java-steering-contract` et le
driver partagé par `rgn.java-following-shared-driver`, sans lancer les
autres cas du contrat Ground regroupé.
Vérifier validation à poids nul, axes, épuisements ignorés, jetons expirés,
confinement et fermeture refusée tant que le suivi retient le registre.
Les choix intégrés doivent conserver leurs résultats et diagnostics.
Réutiliser les arbres Windows/Linux. La fondation C seule ne qualifie
ni une façade Java personnalisée ni toutes les phases physiques locales.

Pour P37c5, confronter les déclarations C++/C/Java et leurs consommateurs
avant d'actualiser le tableau de couverture. Cibler
`rgn.navigation-source-{chain,resources,ownership}`,
`rgn.navigation-profile-fluent-{consumers,permissions,resources}` et
`rgn.steering-guard-builder-logic`. Côté JVM, cibler
`SourceCompositionContract` chain, ownership, resources, domains et repair,
puis `OrientedContextContract program-facing`. Les tests ne qualifient
aucun registre personnalisé absent du transport. Réutiliser les arbres existants.

Pour P37c4, cibler `rgn.oriented-following-program-facing*`, les contrats
`adaptive-*`, `conditional-avoidance` et les régressions directes
`rgn.path-following-*`. Vérifier la branche choisie, la pose observée,
les jonctions protégées et les refus avant publication.
Ajouter `rgn.java-(profile-steering-program|section-request|context)-*`
pour les consommateurs C du profil et du contexte. Côté JVM, cibler
`OrientedContextContract` program-facing, values, journeys et epochs,
`NavigationContextContract programSource` et `NativeAbiContract`.
Les quatre parcours Ground/Volume plan/session utilisent le même profil
et les callbacks de pose existants. Vérifier le refus sur pose périmée,
les services live/snapshot absents et l'arrivée par reçus. Réutiliser
les arbres Windows/Linux.

Pour P37c3b, cibler `NavigationContextContract programSource` et
`chain-journeys`, `SourceCompositionContract chain`,
`SteeringProgramPhaseContract` et `NativeAbiContract`. Cibler les contrats
C `rgn.java-profile-steering-program-*` et `rgn.java-section-request-*`.
Vérifier l'admission, la durée de vie de la source, les refus, la limite
de transfert de l'observation et l'arrivée observée. Réutiliser les
arbres Windows/Linux et jextract local.

Pour P37c3a, cibler `rgn.path-following-*`, `rgn.navigation-source-chain`
et les contrats de suivi orienté et d’évitement directement concernés.
Vérifier l’acquisition de la branche sélectionnée, les refus d’époque
et de quota, le plafond terminal et le trajet observé. Arbres
Windows/Linux existants.

Pour P37c2a, sélectionner `rgn.path-following-*`,
`rgn.navigation-source-chain`, le suivi orienté et les contrats directs
d’évitement et de composition de profil. Vérifier la sélection par état
observé pendant l’exécution, les jonctions fixes, l’absence de cible
mobile implicite et les refus d’admission. Arbres Windows/Linux existants.

Pour P37c2b, cibler `rgn.java-profile-steering-program-*`,
`rgn.java-section-request-*`, `SourceCompositionContract chain`,
`SectionRequestContract` et `SteeringProgramPhaseContract`.
Vérifier les trois couches d’assemblage, les demandes, l’inspection
native et l’autorité au reçu sur Windows/Linux, avec jextract local.

Pour P37c1, sélectionner `rgn.navigation-source-*` et les catégories
`chain`, `journeys`, `repair`, `frames` et `domains` de
`SourceCompositionContract`. Le parcours mixte combine le profil fluent,
la réparation, les deux passes de smoothing, le refus de quota et de
révision, puis l'arrivée ou le freinage sous la même autorité. Rejouer
`SteeringProgramPhaseContract` pour la sélection conditionnelle locale.
Arbres Windows/Linux et bindings existants.

Pour P37b, sélectionner `rgn.navigation-source-*` et
`rgn.navigation-profile-fluent-*`. Couvrir les trois ensembles de
providers sur un seul contexte, la validation des permissions communes
et des surcharges, le préflight des clés actives, la réparation et
les IDs exportés, ainsi que les budgets de préparation. Rejouer les
contrats de requête de profil, de contexte et les cas régionaux joints.
Sous C, sélectionner `rgn.java-composition-*`, `rgn.java-context-journeys`
et les contrats directs Ground, Volume et mixte. Sous JVM, cibler
`SourceCompositionContract` (domains, frames, repair, resources,
gravity et modèles hôtes), `NavigationContextContract journeys` et
`MixedContract`. Memcheck cible le contrat C de domaines sous Linux.
Arbres existants Windows/Linux, jextract et JDK locaux.

Pour P37a, sélectionner `rgn.navigation-source-frames`,
`rgn.navigation-source-repair`, `rgn.java-composition-frames` et
`rgn.java-composition-repair`, puis les catégories JVM `frames` et
`repair` de `SourceCompositionContract`. Couvrir les tags explicites
et leurs défauts sur un contexte partagé, les repères Volume, le refus
précoce de domaine et la copie de la valeur. Rejouer les cinq contrats C
et JVM de contexte, ainsi que les régressions directes d’origine d’arrêt
qui réutilisent la préparation des extrémités. Arbres Windows et Linux
existants, FFM et JDK locaux.

Pour les capacités hôtes P36f5, rejouer `NaturalCubicContract` et
`NativeAbiContract` sur Windows et Linux. Le contrat cubique exerce une
référence exacte en origine décalée, les références absentes ou invalides,
l’autorisation du suffixe, ses refus, le reçu de reciblage et le prochain
pas sous la même autorité. Rejouer `FollowingOwnersContract`,
`NavigationContextContract chain-epochs` et `SourceCompositionContract`
`hostJourney` et `hostRefusals` pour les propriétaires et le fallback.
CTest cible `rgn.java-composition-host-table`, `rgn.java-composition-gravity-table`,
`rgn.java-composition-journeys`, `rgn.java-composition-repair`,
`rgn.java-context-journeys` et `rgn.java-mixed-contract`. Les cinq
`rgn.navigation-retarget-*` vérifient la sémantique native consommée.
Génération FFM locale et arbres existants uniquement.

Pour les modèles hôtes P36f4, sélectionner `rgn.java-composition-host-table`,
`rgn.java-composition-gravity-table`, `rgn.java-composition-journeys`,
`rgn.java-composition-repair`, `rgn.java-context-journeys` et `rgn.java-mixed-contract`.
Les catégories JVM `hostJourney` et `hostRefusals` de `SourceCompositionContract`
exercent la durée de vie des stubs, le programme, les effets observés, la
réentrance, le dépassement de travail et les enveloppes invalides. Rejouer
`gravity`, `journeys`, `NativeAbiContract`, `MixedContract` et
`NaturalCubicContract` et `OrientedContextContract journeys` pour les chemins
de phases et de catalogue affectés.
Arbres Windows et Linux existants, jextract et JDK locaux.


Pour le transport des transferts sous gravité, sélectionner
`rgn.java-composition-gravity-table` et les régressions
`rgn.java-composition-journeys`, `rgn.java-composition-repair`,
`rgn.java-context-journeys` et `rgn.java-mixed-contract`. Le contrat C vérifie
la structure de la table, les crédits exacts et le refus avant conversion.
Les tâches `testSourceCompositionGravityJava` et `testSourceCompositionGravityRefusalsJava`
exercent les effets jusqu’aux reçus et les refus de profil, de lancement et du
host. Ajouter `testNativeAbiJava`, `testMixedJava` et `testNaturalCubicJava`
pour les lecteurs des phases et des commandes. Utiliser les arbres Windows et
Linux existants ainsi que la génération FFM locale.


Pour P36f3, cibler les cinq C `^rgn[.]java-composition-` : journeys,
ownership, resources, frames et repair. Trois transferts dirigés, six ports,
deux corps/politiques, échantillons multiples, tables capturées, fermeture et
réentrance, erreurs de callbacks, quotas exacts/moins un, domaines uniques/mixte,
repères et réparation par IDs fournis par la session. Régressions directes :
les cinq `java-context-*`, `java-mixed-contract` et layout/ABI C/FFM ; puis les cinq JVM
`:rgn-java-bindings:testSourceComposition{Journeys,Ownership,Resources,Frames,Repair}Java`.
Inclure des reçus exécutés par le host et une autorité inconnue conservée pendant réparation. Arbres existants Windows/Linux,
aucune campagne générale, Studio/Paper ou nouvelle copie SDK.


Pour P36f2d, cibler C `^rgn[.]java-mixed-(contract|parity-native)$` et JVM
`:rgn-java-bindings:testMixedJava` / `testMixedParityJava`, puis cinq catégories
natives `navigation-source-*` directement consommées. Cinq catégories : parcours
raw/profil et lissage ; identités partagées/conflits et données possédées ; quotas
et grants exacts/moins un, overflow et tri épuisé ; frames ; physique/autorité.
Le contrat C réutilise son fixture pour deux transferts de même modèle/révision,
durées et horizons distincts, conflit de description avant callbacks, bornes
explicites de mémoire et de travail. Aucune campagne générale ni nouveau SDK.

Pour P36f2c, cibler `^rgn[.]java-mixed-(contract|parity-native)$`, les tâches JVM
`:rgn-java-bindings:testMixedJava` et `:rgn-java-bindings:testMixedParityJava`,
plus les cinq `navigation-source-*` du service natif consommé. Le contrat C garde
cinq catégories de comportement : parcours physiques/smoothing ; sélection et
refus ; frames ; ressources exactes/moins un et overflow ; ownership/réparation
et autorité. Vérifier le profil complet conservé, IDs fournis par le kernel,
callbacks distincts, fermeture de profil, octets et grants explicites. Le témoin
natif de parité utilise lui aussi composition(), sans graphe réassemblé. Pas de
campagne générale, nouveau paquet ou SDK ; le raw et la surface générale restent
ouverts jusqu'à migration effective.

Pour P36f2b, cibler `^rgn[.]navigation-source-` : composition, ownership,
resources, frames et repair. Le fixture physique existant JoinedMovement est
réutilisé : catalogue résolu, rôles/overrides, plus de deux transferts, acquisition
par corps, capture possédée, quotas exacts/moins un, poses de chaque domaine et
repères cardinal/général. Exercer le même builder statique/session, réparer sous
source stable et conserver l'autorité en cas de commande inconnue. Régressions
navigation/context/agent/restart et JoinedMovement directement touchées, plus
transport C Ground/Volume concerné après recompilation. Arbres existants des deux
OS ; aucun check global, campagne Studio/Paper ou nouveau paquet SDK. Ce lot natif
ne qualifie pas encore le raccord mixte C/Java, qui doit migrer vers ce service.

Pour P36f2a, étendre le générateur Volume commun avec cinq catégories
`^rgn[.]volume-movement-ports-(values|incidence|routes|resources|epochs)$`.
Vérifier les tables d'ancres possédées et états complets, toutes les incidences
entrantes/sortantes contre une énumération indépendante, les parcours physiques
avec plusieurs ports, les quotas exacts/moins un et les versions/réentrances.
Régressions directes `volume-search-*`, `volume-movement-*`, `joined-movement-*`
et les ouvertures navigation Volume directement concernées. Arbres Windows/Linux
existants, cibles explicites seulement ; aucune campagne générale, Java ou Studio.
Ce prérequis ne qualifie pas la composition des providers sous un profil résolu.

Pour P36d2, ajouter cinq catégories JVM NavigationContext : values, ownership,
journeys, resources, epochs. Setup Ground/Volume partagé, snapshot de profil après
fermeture, valeurs détenues, deux plans, fermetures/mutations refusées, exceptions
et réentrance, thread, remplacement borné des stubs, wire/grants exacts puis moins
un, versions/refus, trajets statiques et LPA* par intégration des commandes natives.
Rejouer les cinq C du contexte, le layout/ABI C/FFM et les seules régressions Java
NativePlan/session directement touchées, deux OS et arbres existants. Aucun test
Studio/Paper ni nouveau paquet par défaut ; ces preuves ne ferment pas tout U25.

Pour P36d1 côté C, cibler `^rgn[.]java-context-` : values, ownership, journeys,
resources et epochs. Créer les vrais NavigationContext/AgentPlanRequest natifs,
Ground/Volume, puis les RgnPlan existants ; tester partage du setup, fermeture de
profils, callbacks retenus et refus de destruction/mutation, confinement/réentrance,
préparation/exécution et grants exacts/insuffisants. Régressions Ground/Volume C
concernées seulement, arbres Windows/Linux réutilisés. Ces catégories ne prouvent
pas encore la façade Java ni afterStop/orientation dans la nouvelle chaîne.

Pour P36c4, cibler `^rgn[.]navigation-restart-` : values, authority, journeys,
resources et epochs. Qualifier capture/fermeture/entrées possédées, stop et
reçus inconnus, admission distincte, restart LPA* et nouveau contexte/source
sans mapping, connectors physiques Ground/Volume, budgets exacts/insuffisants
et fraîcheur. Régressions directes navigation-agent/context, following et
chemins régionaux qui partagent le contrôle de stop. Sélectionner les cibles
concernées Windows/Linux, sans campagne globale ni nouveau paquet SDK.

Pour P36c3, cibler `^rgn[.]navigation-retarget-` : journeys, capabilities,
receipts, resources et epochs. Tester les petites perturbations en phase sur
Ground/Volume, endpoint/deadline et continuité position/vitesse observées ; les
capacités, événements, refus physiques et budgets ; les reçus inconnus/refusés,
l'interruption et les versions modèle/monde/observation. Régressions directes
recovery-policy/following, ForceHost et transport de commande. Reprendre les
cibles correspondantes Windows/Linux dans les arbres existants ; option native
explicitement activée, aucun paquet SDK supplémentaire.

Pour P36c2, cibler `^rgn[.]navigation-recovery-policy-` : cinq catégories
configuration, junctions, refusals, resources et authority. Elles vérifient
la politique possédée par la chaîne native execution/recovery, les couches et
permissions existantes, les seuils petit/grand écart Ground/Volume, le refus
physique et les entrées périmées, les quotas et reçus jusqu'à l'arrêt observé.
Les intentions replan/wait ne prouvent pas un nouveau chemin ni une autorité.
Régressions directes : navigation-following, navigation-profile-following,
navigation-profile-fluent et navigation-session-stop-* ; Windows/Linux avec
les arbres réutilisés. Pas de campagne générale ni de nouveau paquet SDK.

Pour la première demande fluide T139, cibler
`^rgn[.]navigation-(configuration|selection|journeys|validity|resources)$` dans le noyau
et `^rgn[.]java-(ground-contract|volume-contract|mixed-contract|sampled-search-|steering-contract|steering-phase-contract)` dans le transport.
Rejouer `journeys` et `resources` avec `rgn.navigation-sanitized`
sous Linux. Côté JVM, cibler `:rgn-java-bindings:testGroundJava` et
`:rgn-java-bindings:testSteeringJava`, avec le transport recompilé et les
liaisons générées du même en-tête. `GroundContract` couvre la demande
incomplète, deux ouvertures et le callback hôte. `FollowingContract`
exerce via la chaîne Ground la publication du guide, le suivi, le
refus sous quota, la reprise locale et l'arrêt observé. Les contrats
Ground C et Java vérifient aussi l'annulation pendant la recherche et
après préparation, la stabilité du rapport et du travail consommé,
l'absence de callback après annulation et le refus après admission.
Pour le profil natif Ground, les mêmes contrats vérifient les clés
sélectionnées, les quotas propres à la préparation et à chaque plan,
la fermeture du profil pendant la vie des plans et leurs callbacks
indépendants. `FollowingContract` ouvre le plan depuis le profil résolu,
ferme le profil puis exerce le lissage, le suivi et l'arrêt observé.
Pour la comparaison directe, exécuter `rgn.java-ground-parity-native`
et `:rgn-java-bindings:testGroundParityJava` sur chaque plateforme. Les deux
utilisent `modules/rgn-java-bindings/src/test/fixtures/ground_parity.tsv`.
La tâche Java lance la sonde C++ du build courant et compare les traces
par scénario, sans exporter de fichier de résultat.
Le scénario `follow` compare la fusion de phases et la jonction protégée,
les refus sur ancien guide et budget nul, l'admission versionnée et
l'arrêt observé sous la politique de suivi linéaire.

Pour le profil commun T140, cibler `^rgn[.]java-(ground|volume|mixed)-contract$`
et les suites JVM `testGroundJava`, `testVolumeJava`, `testSteeringJava`
avec les liaisons régénérées sur les deux plateformes. Le contrat Volume
couvre deux mondes, un détour, la fermeture anticipée du profil, le
quota nul et le refus physique par la borne d'accélération.
Pour l'ouverture mixte depuis le profil T141, cibler les mêmes contrats C
et les suites JVM `testMixedJava`, `testGroundJava` et `testVolumeJava` avec FFM
régénéré. Le corpus mixte vérifie les jonctions et l'arrivée après fermeture
du profil dans trois repères, l'autorisation des clés et des durées, les
quotas avant callback et le refus physique sur une liaison. Le lissage
sur profil résolu protège les liaisons et fusionne les seules phases Volume
autorisées. Pour comparer les deux clients jusqu'au reçu d'arrivée, cibler
`rgn.java-mixed-parity-native` et `:rgn-java-bindings:testMixedParityJava` avec
`mixed_parity.tsv`.
Pour la comparaison directe, cibler `rgn.java-volume-parity-native`
et `:rgn-java-bindings:testVolumeParityJava` avec le corpus `volume_parity.tsv`.
Rejouer `rgn.java-ground-parity-native` et `:rgn-java-bindings:testGroundParityJava`
après toute modification du harnais partagé. Le corpus Volume vérifie
le reçu inconnu suivi du reçu appliqué sur la même commande et les
observations de jonction jusqu'à la libération finale.

Pour le profil incrémental T142, cibler
`^rgn[.]navigation-(configuration-incremental-(resolution|permissions|snapshot)|session-native(-dstar|-original)?|session-authority)$`
dans le noyau et `^rgn[.]java-(ground|volume|mixed)-contract$` dans le transport.
Les suites JVM `:rgn-java-bindings:testGroundSessionJava` et `:rgn-java-bindings:testVolumeJava`
exercent l'ouverture directe et via profil pour les trois stratégies,
la fermeture du profil, les quotas, la réparation sans remesh et le refus
d'une nouvelle source. Elles couvrent la conservation d'un reçu et
l'arrivée observée, avec reprise après arrêt sur Volume.
Pour la parité directe, reprendre `rgn.java-ground-parity-native`,
`rgn.java-volume-parity-native`, `:rgn-java-bindings:testGroundParityJava` et
`:rgn-java-bindings:testVolumeParityJava`. Dans chaque corpus, `repair-lpa`,
`repair-lite` et `repair-dstar` couvrent trois épisodes sur la même
source, un reçu inconnu suivi d'un refus et l'arrivée sous la
nouvelle admission. Les régressions statiques partagent ces tâches.

Pour la pose fournie par le monde T143, cibler
`^rgn[.](movement-(world-pose|extensions|physical|validity|resources)|navigation-session-(native(-dstar|-original)?|authority)|oriented-following-(owner-(plan|session|world-pose|profile|capability|epochs)|adaptive-avoidance-(plan|session|refusals)))$`.
Le modèle de catalogue commun sert deux vues physiques dans le contrat
`world-pose`. Le test vérifie les identités de pose, la révision,
les extrémités, l'erreur ignorée et le budget. Le cas
`owner-world-pose` exerce le suivi dans un plan et une session, avec
un échantillonnage orienté au runtime sur le monde courant.
Les tests `^rgn[.](catalogue|profile)-(lifetime|resources|integration)$`
rejouent les quotas et la rétention des modèles avec la déclaration étendue.
Rejouer `^rgn[.]java-(ground|volume|steering(-phase)?)-contract$` et
`:rgn-java-bindings:testSteeringJava` après recompilation du transport pour
qualifier les entrées directes de pose et d'évitement existantes.
Pour le profil orienté statique, reprendre ces suites avec
`rgn.java-mixed-contract`, `:rgn-java-bindings:testGroundSessionJava` et
`:rgn-java-bindings:testVolumeJava` après régénération FFM.
`OrientedFollowingContract` couvre la fermeture du profil, deux
bindings isolés, les refus de repère, quota et collision,
le suivi prédictif Volume et l'évitement du plan Ground résolu.
Pour le profil orienté des sessions, exécuter ces trois tâches JVM et
`^rgn[.]java-(ground|volume|steering(-phase)?)-contract$` dans le
transport. Le nouveau cas rejoue l'adoption d'une pose de planning
distincte dans Ground et Volume, le refus sans sampler et le quota
de réparation, la publication séparée du monde courant, puis
l'échantillonnage en direct d'une phase à pose fixe jusqu'à l'arrivée.
Pour le plan mixte orienté, cibler `:rgn-java-bindings:testMixedJava`,
`:rgn-java-bindings:testMixedParityJava`, `:rgn-java-bindings:testSteeringJava`
et `^rgn[.]java-mixed-(contract|parity-native)$`.
Le cas orienté vérifie les deux transferts sous translation seule et
sous deux rotations, les refus de liaison avant la géométrie et
l'arrivée après fermeture du profil. Le corpus de parité mixte
existant couvre les phases et les reçus de l'itinéraire de référence.
Pour la parité orientée, cibler `rgn.java-ground-parity-native` et
`:rgn-java-bindings:testGroundParityJava`. Le cas `look-proof-loss`
compare le changement de pose et de vitesse, le reçu ignoré, l'avancement
confirmé, le refus de la preuve périmée et le reçu qui libère l'autorité.
Pour les préférences conditionnelles T144, cibler
`^rgn[.]steering-axes-(conditional-|composition$|resources$)`,
`^rgn[.]java-steering-contract$` et `:rgn-java-bindings:testSteeringJava`.
Les cas vérifient l'ordre, le seuil inclusif, le support, le budget et
la conservation du refus de la branche choisie.
Pour la préparation physique T144, cibler
`^rgn[.]steering-execution-(conditional-|ground$|volume$|sweep$|authority$)`,
`^rgn[.]java-steering(-phase)?-contract$` et `:rgn-java-bindings:testSteeringJava`.
Les cas vérifient l'arrivée Ground, le repli Volume, le refus sur
obstacle, l'épuisement avant callbacks et l'arrêt sous reçu.
Pour l'ouverture avec frontière T145, cibler
`^rgn[.]java-steering(-phase)?-contract$`, `:rgn-java-bindings:testSteeringJava`
et le corpus de parité Ground. Les cas couvrent la preuve hôte,
l'entrée ABI qui transporte la révision, le reçu inconnu ou
incorrect, la rétention et le reçu d'arrêt.
Pour la continuation T145, ajouter
`^rgn[.]steering-execution-(continuation-|conditional-|ground$|volume$|sweep$|authority$)`
aux contrats C et Java ciblés. Vérifier la transition Ground jusqu'à
l'arrivée et la transition Volume avec renouvellement, le refus avant
conversion si un effet est en attente, le budget cumulé et le repli
après un refus de la deuxième phase.

Pour le graphe mixte révisable T146, cibler `^rgn[.]joined-movement-`
dans les arbres noyau existants et `^rgn[.]java-mixed-contract$` pour
le transport statique. Les trois nouveaux cas vérifient
l'identité des arcs entrants et sortants, l'index invalide ou sous quota,
la fermeture et la réouverture avec LPA*, D* Lite et D*, ainsi que la
conservation d'une commande en attente pendant la réparation.
Pour l'ouverture mixte révisable depuis le profil, rejouer
`^rgn[.]java-mixed-contract$`, `:rgn-java-bindings:testMixedJava`
et `:rgn-java-bindings:testMixedParityJava`. Vérifier les IDs dirigés,
les quotas, le refus de changement de source, la fermeture et la
réouverture, le remplacement de la pose de planning et l'arrivée
après règlement de l'ancien reçu.

Pour les gardes composables T147, cibler
`^rgn[.](steering-axes-(guard-|conditional-|composition$|resources$)|steering-execution-(guarded-phase$|conditional-))`.
Exercer la priorité, le court circuit, les erreurs de structure,
le débit des plafonds et le refus physique sans autre branche.
Rejouer `^rgn[.]java-steering(-phase)?-contract$` et
`:rgn-java-bindings:testSteeringJava` avec les signatures FFM régénérées.
Vérifier la conversion des gardes, la sélection à l'ouverture et
à la continuation, ainsi que le refus sous reçu non réglé.

Pour le transport du ressort T151, cibler les deux contrats C
`^rgn[.]java-steering(-phase)?-contract$`, `testSteeringJava` et
`testBindingPackage` sur Windows et Linux x64. Régénérer les
layouts FFM avec jextract local. Vérifier la préférence directe,
les choix simples et à gardes, les refus typés, le balayage,
et la continuation sous les gains retenus. Rejouer les entrées
précédentes dans les mêmes contrats.

Pour la topologie locale Ground T137, reprendre l'expression du
noyau de T133 et celle de Studio T136 sous Windows et Linux.
Rejouer `generation`, `precision` et `resources` avec
`rgn.ground-sanitized` sous Linux. Pour Studio instrumenté, cibler
`native-details`, `joint-course-long-ground`,
`joint-course-long-volume`, `joint-course-long-ground-work-limit`
et `joint-edit-ground`. Le scénario de limite teste l'arrivée
sous le plafond standard et le refus sous un grant inférieur.
Comparer les résultats avec et sans réemploi dans la sonde sur
les deux longueurs, l'édition et le refus sur collision.

Pour le détail régional partagé T136, cibler
`^rgn[.]studio-force-regional-(native-details|(ground-)?course-(residence|unknown|quota|fallback|locality|index-quota)|rolling-detail-(ground|volume|budget|cancel)|handoff-detail-quota|availability-(wait|early|cancel|budget)|joint-course-(ground|volume|partial|triple|quota|conflict|scale-(ground|volume|conflict)|long-(ground(-work-limit)?|volume))|joint-edit-(ground|volume|collision|quota|connector-refused))$`
sous Windows et Linux. Rejouer `native-details`,
`joint-course-long-ground`, `joint-course-long-volume`,
`joint-course-long-ground-work-limit` et `rolling-detail-volume`
avec `rgn.studio-force_regional-sanitized` sous Linux.
La sonde compare les deux derniers chargements à 8 et 32 passages,
les octets retenus et le quota standard. Le test direct vérifie
les deux ordres d'acquisition, le remplacement d'une case libérée,
l'indisponibilité, l'édition et le refus sous quota.

Pour les pages de spans T135, reprendre les expressions CTest
de T133 et les deux catégories instrumentées de T134. `aborts`
vérifie aussi la dernière case, le réemploi après fusion et le
refus de la prochaine page. Comparer les empreintes avant filtres,
les demandes de pages et les crédits du raster sur le parcours
Ground régional long, le relief et l'OBJ irrégulier. Exécuter
les parcours régionaux long et limité avec le binaire normal.

Pour les mises à jour du watershed Ground T134, reprendre les deux
expressions CTest de T133 sous Windows et Linux. Rejouer `generation`
et `aborts` avec `rgn.backend-sanitized` sous Linux. Les étapes et les
files sont mesurées avec la sonde temporaire sur les parcours de 8
et 32 passages, le relief et l'OBJ irrégulier. Comparer les empreintes
des régions produites et les preuves du parcours, puis exécuter
`joint-course-long-ground-work-limit` avec le binaire normal pour
mesurer la progression et la libération des fenêtres au quota standard.

Pour le comptage des spans Ground T133, cibler
`^rgn[.](backend-|ground-(generation|parameters|precision|resources|consumption($|-)|levels-relief$|proposal-shared$))`
dans le noyau et `^rgn[.]studio-force-regional-(joint-course-(long-ground(-work-limit)?|scale-ground)|rolling-detail-ground|joint-edit-(ground|collision)|ground-course-unknown)$` dans Studio
sous Windows et Linux. Rejouer `compact-range` et `aborts` avec
`rgn.backend-sanitized` sous Linux. Les trois fixtures OBJ, les niveaux,
le relief et la table partagée exercent le mesh et les refus de
ressources. Le banc régional vérifie les reçus, la limite standard et
les révisions d'édition. Attribuer crédits et CPU avec la sonde
temporaire de T133 sur les cas longs et le relief, puis restaurer les
sources et reconstruire les exécutables normaux.

Pour le parcours des propositions Ground T132, cibler
`^rgn[.](ground-proposal-|ground-levels-|movement-graph-(ground|repair|resources|validity)$|long-distance-ground$)` dans le noyau,
et `^rgn[.]studio-force-regional-joint-course-(long-(ground(-work-limit)?|volume)|scale-ground)$` dans Studio sous Windows et Linux.
Rejouer `parity`, `boundaries`, `resources`, `revisions` et `shared`
avec `rgn.ground-proposal-sanitized` sous Linux.
Mesurer séparément `rgn.ground-proposal-contracts profile` et
`rgn.studio-force-regional joint-course-long-ground`, cinq processus
par version et par plateforme, sans compilation ou mesure en parallèle.
Le premier mesure un puits sans validation et décompose les crédits
par géométrie de référence. Le second inclut la construction et la
validation physique. Conserver le même oracle et le même corpus.

Pour la résidence régionale T131, reconstruire `rgn.studio-force-regional`
et cibler `^rgn[.]studio-force-regional-(joint-course-(long-(ground(-work-limit)?|volume)|scale-(ground|volume|conflict)|quota)|rolling-detail-(ground|volume)|ground-course-unknown|course-residence)$`
sous Windows et Linux. Les deux cas longs comparent huit corps sur huit et
32 passages, avec un reçu inconnu à mi-parcours et les mêmes plafonds
physiques. Relever les octets de résumés, fenêtres, détail et pic PMR,
ainsi que les crédits de navigation et de preuve physique. Sous Linux,
rejouer `joint-course-long-ground`, `joint-course-long-volume`,
`joint-course-long-ground-work-limit` et `joint-course-scale-conflict`
avec `rgn.studio-force_regional-sanitized`.
Le refus au plafond Ground par défaut vérifie la dernière frontière
physique et la restitution des fenêtres.

Pour les traces à voisinage partagé T130, cibler `:rgn-java-bindings:testGroupJava`,
le paquet Windows et les contrats C `^rgn[.]java-(group|steering|steering-phase)-contract$`
sous Windows et Linux. Comparer les formes brute et empruntée sur le
détour, l'interception, le freinage, l'observation et le repère périmés,
les bornes manquantes ou mal formées, la couverture et les quotas.
Lancer les tests Python du lanceur puis le banc Paper groupé sous les
deux OS en série. Exiger un index par pas, deux preuves réussies par
index, les deux arrivées observées et le refus de l'époque divergente.

Pour le partage du voisinage T129, cibler `:rgn-java-bindings:testGroupJava`,
les cinq contrats C Ground, Volume, groupe, steering et phase steering,
ainsi que `^rgn[.]coordination-(crossing|geometry|receipts|epochs|resources|group-)`
sous Windows et Linux. Rejouer le paquet Windows. Comparer la forme brute et
la forme à instantané sur les mêmes observations d'un groupe mixte.
Exercer les limites propres à la tentative, les révisions, la couverture,
le refus physique, l'accès hors thread et le handle fermé. Mesurer quatre
preuves identiques par forme et inclure le coût de la construction unique.

Pour les preuves de groupe T128, cibler `:rgn-java-bindings:testGroupJava`,
le contrat C de groupe et les contrats C Ground, Volume et steering
qui utilisent le même transport d'exécution. Rejouer les régressions
natives `^rgn[.](coordination-(crossing|geometry|receipts|epochs|resources|group-)|execution-)`
sous Windows et Linux,
puis le paquet Windows. Exercer un Plan Ground avec une Session
Volume, la preuve de départ et de freinage, le monde physique révisé,
la commande et le reçu périmés, la couverture, les quotas et le
règlement des reçus inconnus sur la Session.

Pour la protection du permis T127, cibler les contrats C Ground,
Volume, groupe et steering et `:rgn-java-bindings:testSteeringJava`.
Rejouer sous Windows et Linux les contrats natifs
`^rgn[.](oriented-following-|navigation-following-|path-following-|coordination-(permit|protected-stop|revoke)|execution-)`.
Rejouer le paquet Windows. Vérifier l'offre, la séquence en attente, la révocation
après le premier effet et la clôture après l'avance terminale ou
le freinage vérifié. Exercer les quotas, les reçus incertains,
les échos incorrects et les refus à la seule échéance.

Pour les permis de phase T126, cibler les contrats C Ground, Volume,
groupe et steering, `:rgn-java-bindings:testSteeringJava` et les contrats natifs
`^rgn[.](oriented-following|navigation-following|path-following|coordination-permits|execution)-`
sous Windows et Linux. Rejouer le paquet Windows. Exercer la population
avec un pair engagé et un voisin indépendant, les quotas et la preuve
périmée, l'identité de coordination distincte des preuves régionales,
la réconciliation du reçu, les avances et l'arrêt observé.

Pour l'évitement partagé T125, cibler les contrats C Ground, Volume,
groupe et steering, `:rgn-java-bindings:testSteeringJava` et les contrats natifs
`^rgn[.](oriented-following|navigation-following|path-following|neighbor|orca|velocity-projection|coordination-permits|execution)-`
sous Windows et Linux. Rejouer le paquet Windows. Exercer la population
partagée sous deux autorités, les quotas et la fermeture, le voisin
indépendant, le plan de vitesse Ground et le balayage orienté, les
refus de couverture ou de fraîcheur et l'arrêt avec reçu.

Pour le suivi orienté T124, cibler les contrats C Ground, Volume et
steering, `:rgn-java-bindings:testSteeringJava` et les contrats natifs
`^rgn[.](oriented-following|navigation-following|path-following)-` sous
Windows et Linux. Rejouer le paquet Windows. Exercer le cap indépendant,
la prévision Volume, la référence et les reçus de pose, le refus sur
observation périmée ou collision intermédiaire, le quota du binding et
l'expiration et la non-réentrance du jeton de balayage.

Pour le suivi de guide T123, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testSteeringJava` et les 14 contrats natifs
`^rgn[.](navigation-following|path-following)-` sur Windows et Linux.
Rejouer le paquet Windows. Exercer la révision après lissage,
l'épisode de Session, les quotas, le raccord Ground et Volume sous
la même autorité, la clôture et le raccord bloqué jusqu'au reçu d'arrêt.

Pour la phase locale de steering T122, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testSteeringJava` et les contrats natifs
`^rgn[.]steering-execution-(ground|volume|sweep|authority|resources|relative-pose-ground|relative-pose-volume|relative-pose-refusals)$`
sous Windows et Linux. Rejouer le paquet Windows. Vérifier l'exécution
avec et sans support, le changement de pose et le reçu terminal.
Exercer la collision intermédiaire, la couverture partielle, les
révisions, les quotas, l'emprunt de trajectoire et l'interruption.

Pour les résolveurs de cibles T121, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testSteeringJava` et les 14 contrats natifs
`^rgn[.]steering-(target-(offset|trail|region|wander|random)|axes-(relative-pose|interception|lead))`
sous Windows et Linux. Rejouer le paquet Windows. Exercer la prédiction
et la pose, les traces et les régions sous quota, l'emploi d'une cible
possédée dans la composition et la reprise du même offset après refus.

Pour la composition étendue T120, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testSteeringJava` et les contrats natifs
`^rgn[.]steering-axes-` sous Windows et Linux. Rejouer le paquet Windows.
Exercer les six variantes de consigne, la roue libre et le plafond
terminal nul, la correction normale et le cap indépendant, les orbites
et le rendez-vous, ainsi que les refus de variante, d'époque et de quota.
Le même banc rejoue les entrées de T119.

Pour les préférences de steering T119, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testSteeringJava` et les contrats natifs
`^rgn[.]steering-(axes|range|target)-` sur Windows et Linux.
Rejouer le contrat Java depuis le paquet installé. Comparer les termes
pondérés, les axes distance/tangente/cap et le cap sur prédiction hôte
aux préférences natives. Exercer la cible périmée, l'axe incompatible
et les plafonds de termes, d'octets et de travail.

Pour la réparation de port régional T118, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testRegionalRouteJava` et les six contrats natifs
`^rgn[.]native-regional-(repair-|route-)` sous Windows et Linux.
Rejouer le contrat régional depuis le paquet Windows. Exercer le port
exact et les ports parallèles, le transfert Ground/Volume sous la même
autorité, le reçu observé, les refus de preuve et de ressources, ainsi
que la relance après révision avec le grant cumulé.

Pour le départ régional après arrêt T117, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testRegionalRouteJava` et les sept contrats natifs
`^rgn[.]native-regional-(restart-|availability-)` sous Windows et Linux.
Rejouer le contrat régional depuis le paquet Windows. Exercer le reçu
incertain, le corps et le but incompatibles, le départ canonique et
le raccord hors ancre dans un monde édité. Vérifier la collision du
raccord, la fraîcheur de la première commande et le reçu final.

Pour le renouvellement régional T116, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testRegionalRouteJava` et les sept contrats natifs
`^rgn[.]native-regional-(renew-|moving-)` sous Windows et Linux.
Le banc régional exerce un écart dans le reçu Ground et une observation
Volume plus récente, l'ancien permis, la révocation, l'écart hors de
portée, l'observation périmée et le reçu d'arrêt. Rejouer le contrat
régional depuis le paquet Windows.

Pour les providers régionaux T115, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testRegionalRouteJava`, `:rgn-java-bindings:testMixedJava` et le paquet
Windows. Sous Linux, rejouer aussi les contrats Java Ground et Volume.
Exercer le maillage Ground et l'arbre Volume dans des fenêtres placées,
la libération des callbacks de construction, les refus de révision,
de couverture et de mémoire, et l'arrivée observée après plusieurs
transferts sous le même plafond de détail.

Pour le transfert régional T114, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testRegionalRouteJava` et les trois contrats natifs
`^rgn[.]native-regional-moving-(ground|volume|revoked)$`.
Vérifier l'identité du monde, le refus sous quota et à une jonction
incompatible, deux transferts sous la même autorité, le permis au reçu
et la libération du détail précédent après règlement. Tester le scénario
régional depuis le paquet Windows après changement de version ABI.

Pour le guide régional T113, cibler `:rgn-java-bindings:testNative` et
`:rgn-java-bindings:testRegionalRouteJava` sous Windows et Linux x64 avec jextract 25.
Exercer A* et Dijkstra, les actions parallèles, la copie sous quota,
la résolution du seul pas demandé, la couverture et la révision périmée.
Le raffinement vérifie les deux régions chargées, les plafonds de transfert
et de fenêtre, l'usage du plan après fermeture du guide, le refus d'un reçu
avec une mauvaise révision et l'arrivée observée au pas intermédiaire.
Après le changement de version ABI, vérifier aussi `:rgn-java-bindings:testBindingPackage`
sur le paquet Windows.

Pour la passe hôte T112, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testVolumeJava`, `:rgn-java-bindings:testMixedJava` et
`:rgn-java-bindings:testGroundSessionJava` sous Windows et Linux x64.
Exercer l'emprunt expiré, la réentrée depuis la validation,
le quota du callback, le refus physique, la faute de callback,
la composition et l'arrivée. Ground exerce la passe hôte seule
dans une session.

Pour le lissage mixte T111, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testMixedJava` et `:rgn-java-bindings:testVolumeJava`
sous Windows et Linux x64 avec jextract 25. Exercer les repères
translaté, cardinal et non cardinal. Vérifier une traversée
raccourcie, l'identité des transferts, les frontières imposées
sous quota, les refus et l'arrivée observée.

Pour le lissage de session T110, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testVolumeJava` et `:rgn-java-bindings:testGroundSessionJava`
sous Windows et Linux x64 avec jextract 25. Le contrat Volume
réutilise une même révision sur deux épisodes, avant et après
réparation puis nouveau départ. Il vérifie le grant séparé,
le reçu conservé et l'arrivée après admission explicite.
Ground exerce la passe unique via le même propriétaire.

Pour le lissage C/Java T109, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testVolumeJava` et `:rgn-java-bindings:testGroundJava` sous
Windows et Linux x64 avec jextract 25 local. Le contrat Volume
exerce une chaîne sous quotas, une jonction protégée, les refus
avant publication et l'arrivée confirmée. Ground exerce une
passe de gradient seule et le refus de sa configuration incomplète.

Pour la preuve de séparation externe T108, cibler
`:rgn-java-bindings:testNative` et `:rgn-java-bindings:testGroupJava` sous Windows et Linux
x64 avec jextract 25 local. Les contrats exercent un détour, une
interception entre deux extrémités dégagées, un freinage, les refus
de fraîcheur/couverture et les limites du callback et des quotas.
Rejouer les scénarios groupés dans ces mêmes contrats, car ils
partagent l'adaptateur de bornes et la préparation du snapshot.
Pour son raccord Paper, lancer les tests Python du lanceur et
`run.py --check-contract --run-group-server` sur Windows et Linux
x64, en série dans le serveur isolé. Exiger `GROUP_EXTERNAL_PASS`
après les huit régressions groupées, avec 480 preuves et les deux
arrivées observées.

Pour le voisin mobile Paper T149, réutiliser ce même banc groupé et
le binding déjà assemblé. Exécuter les tests Python de `test_runner.py`
et `run.py --check-contract --run-group-server` sur Windows et Linux,
en série dans l'arène isolée. Vérifier le déplacement lu au serveur,
les deux arrivées après les preuves par tick, le refus sur voisin trop
proche et le refus sur déplacement hors borne. Les deux refus doivent
régler les propositions sans effet. Rejouer le voisin immobile et les
autres scénarios groupés dans le même lancement.

Pour les transitions Paper T98, cibler le protocole du lanceur et
`run.py --check-contract --run-mixed-server`. Rejouer les modes
Ground, groupe et Volume sur les deux systèmes, dans la même fixture
en série. Ils partagent les balayages, le port mannequin ou le pilote.

Pour Paper Volume T97, lancer les tests du lanceur et
`run.py --check-contract --run-volume-server` sous Windows et Linux
x64. Rejouer `--run-server` et `--run-group-server` sur le même
serveur isolé en série, car ils partagent la capture et le pilote.
Vérifier l'actuation, le contact, le détour, les refus et l'arrêt
en espace libre.

Pour le groupe Paper T95 et T96, lancer `python -B -m unittest discover -s
platform-test/minecraft -p test_runner.py`, puis lancer
le plugin avec `run.py --check-contract --run-group-server` dans le serveur
isolé existant. Rejouer `run.py --run-server` pour les six parcours Ground
directement touchés. Qualifier Windows et Linux x64 en série, sous le
verrou de la fixture et avec les JAR et runtimes épinglés déjà présents.
Le mode groupé couvre aussi le freinage à deux, le maintien avec reçu
retardé et le refus avant interruption pour observation, quota et terrain.

Pour les repères mixtes T94, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testMixedJava`, `:rgn-java-bindings:testGroundJava` et
`:rgn-java-bindings:testVolumeJava` sur Windows et Linux x64. Rejouer
`rgn.joined-movement-` dans les arbres kernel existants. Vérifier
les deux rotations, les vitesses observées aux ports, les limites
distinctes de conversion, les refus et la translation historique.

Pour les dimensions T93, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testDimensionJava`, `:rgn-java-bindings:testGroundJava`,
`:rgn-java-bindings:testGroundSessionJava`, `:rgn-java-bindings:testMixedJava` et
`:rgn-java-bindings:testVolumeJava` sur Windows et Linux x64. Rejouer les
catégories natives `rgn.planar-movement-`, `rgn.ground-levels-` et
`rgn.joined-movement-`. Vérifier les ancres à trajet nul, la collision
balayée, les supports superposés, la rampe et le repère translaté.

Pour les repères T148, cibler les familles natives `rgn.ground-levels-`,
`rgn.planar-movement-`, `rgn.volume-movement-` et `rgn.joined-movement-`.
Dans l'arbre natif des bindings, cibler les contrats C
`rgn.java-dimension-contract`, `rgn.java-mixed-contract` et
`rgn.java-volume-contract`. Rejouer `testDimensionJava`,
`testMixedParityJava` et `testVolumeParityJava` sur Windows et Linux x64,
ou leurs classes de test avec le binding déjà généré. Vérifier les
observations locales de rampe et de marche, la tangence en Java et C,
et le refus du passage fermé dans les deux repères.

Pour le freinage groupé T92, reprendre les contrats C et Java de T91
et les catégories natives `rgn.coordination-group-` et `rgn.execution-`
sur Windows et Linux x64. Le banc groupe couvre le freinage de deux
corps, le maintien d'un corps déjà au repos, les refus avant effet,
les limites des callbacks et le règlement des reçus inconnus.

Pour l'admission groupée T91, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testGroupJava`, `:rgn-java-bindings:testGroundJava`,
`:rgn-java-bindings:testVolumeJava`, `:rgn-java-bindings:testMixedJava` et
`:rgn-java-bindings:testGroundSessionJava` sur Windows et Linux x64 avec jextract 25
local. Rejouer les catégories `rgn.coordination-group-` et
`rgn.execution-` dans les arbres kernel existants. Les deux transports
comparent la publication synchrone, les reçus individuels, le conflit
continu, le voisin indépendant et les refus de fraîcheur ou de quota.

Pour le binding mixte T90, cibler `:rgn-java-bindings:testNative`,
`:rgn-java-bindings:testMixedJava`, `:rgn-java-bindings:testGroundJava`,
`:rgn-java-bindings:testVolumeJava` et `:rgn-java-bindings:testGroundSessionJava` sur
Windows et Linux x64 avec jextract 25 local. Comparer une seconde
génération `:rgn-java-bindings:generateFfm --rerun` dans chaque arbre existant.
Le contrat mixte couvre les ports et repères, l'arrivée observée,
l'arrêt avec reçu incertain, les refus hôtes et les quotas d'entrée.

Pour les bornes de trajectoire intégrée T89, reconstruire
`rgn.studio-force`, `rgn.studio-coordinated` et
`rgn.studio-force-regional` dans les arbres Studio Windows et Linux.
Cibler `^rgn[.]studio-(force-(trajectory-bounds.*|local-(ground|volume|fallback|revoked|brake-refusal)|mixed-|yaw-sweep-|compound-body)|coordinated-(mixed-|timeline-|ground-crossing$|crossing$)|force-regional-(joint-course-scale-(ground|volume|conflict)|joint-regional-(ground|volume|conflict)|joint-brake-(ground|volume|coverage)))`.
Sous ASan et UBSan Linux, rejouer `trajectory-bounds`,
`trajectory-bounds-extremes`, `local-ground`, `local-volume`,
`mixed-refusals` avec `rgn.studio-force-sanitized` et
`mixed-joint-timing` avec `rgn.studio-coordinated-sanitized`.

Pour le chronométrage Debug, rejouer neuf fois `mixed-joint-profile`
sur chaque plateforme avant et après. Reprendre le banc régional T88
sur huit passages et 3, 8 et 16 corps dans les deux domaines.
Rejouer 40 processus pour le profil Linux séparé, sous les limites
T88. Les commandes de validation et de compilation restent hors mesure.

Pour l'enveloppe T88, réutiliser les arbres Debug Windows/Linux
et reconstruire `rgn.long-distance-contracts`,
`rgn.native-regional-contracts`, `rgn.studio-coordinated` et
`rgn.studio-force-regional`. Mesurer les deux plateformes l'une
après l'autre, sans compilation ni profilage en parallèle.

- `rgn.long-distance-contracts profile <ground|volume> 3` donne
  trois mesures internes. Retenir les lignes à portée 512.
- `rgn.native-regional-contracts profile <ground|volume> 128`
  et `rgn.studio-coordinated mixed-joint-profile` se rejouent
  trois fois par processus indépendant.
- `rgn.studio-force-regional profile-course <ground|volume> <3|8|16> <2|8>`
  se rejoue trois fois pour les paires (3, 2), (3, 8), (8, 8) et
  (16, 8). Les arguments hors corpus sont refusés.

Sous Linux, relever temps écoulé, temps utilisateur et système avec
`/usr/bin/time -f 'wall_s=%e user_s=%U system_s=%S rss_kib=%M'`.
Sous Windows, chronométrer le processus avec `Stopwatch` et relever
`Process.TotalProcessorTime` après la sortie, en conservant son handle.
Le profil CPU séparé rejoue 40 fois `mixed-joint-profile` dans un
dossier temporaire borné. Voir
[l'enveloppe et le manifeste](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#measured-navigation-envelope).

Cibler les expressions CTest suivantes dans leurs arbres respectifs.

- Kernel `^rgn[.](long-distance-(ground|volume|coverage|resources)|native-regional-(scale-(ground|volume)|far-(precision|refused)|resources))$`.
- Studio `^rgn[.]studio-(coordinated-mixed-joint-(profile|timing|decimal|transaction|hold-conflict)|force-regional-joint-course-(scale-(ground|volume|conflict)|quota))$`.

Vérifier le code de sortie 2 de `profile-course ground 17 8` et
`profile-course volume 3 128`. Sous ASan et UBSan Linux, rejouer
`mixed-joint-profile` et `profile-course ground 3 2` avec les
cibles Studio instrumentées.

Pour le calendrier des guides mixtes décalés T87, reconstruire
`rgn.studio-coordinated`, `rgn.studio-force-regional`,
`rgn.studio-journey`, `rgn.studio-force` et `rgn.studio-settings`.
Cibler
`^rgn[.]studio-(coordinated-|force-regional-(joint-regional-|joint-brake-|bound-regional-group$|paired-stop$)|force-mixed-|mixed-|settings$)`
sur Windows et Linux. Sous ASan et UBSan Linux, rejouer
`mixed-joint-timing`, `mixed-joint-decimal`, `mixed-joint-hold-conflict`,
`mixed-joint-transaction`, `timeline-conflict`, `mixed-itineraries-reorder`
et `mixed-joint-crossing` avec `rgn.studio-coordinated-sanitized`.

Pour la transaction physique aux jonctions décalées T87, reconstruire
`rgn.studio-coordinated` et `rgn.studio-force-regional`, puis cibler
`^rgn[.]studio-(coordinated-|force-regional-(joint-regional-|joint-brake-|bound-regional-group$|paired-stop$))`
sur Windows et Linux. Rejouer `timeline-junction`, `timeline-conflict`,
`timeline-quota`, `timeline-clock`, `mixed-itineraries-reorder` et
`mixed-joint` avec `rgn.studio-coordinated-sanitized` sous ASan et UBSan
Linux.

Pour les départs mixtes simultanés T86, reconstruire
`rgn.studio-coordinated`, `rgn.studio-journey`, `rgn.studio-force`,
`rgn.studio-settings` et `rgn.studio`. Cibler
`^rgn[.]studio-(coordinated-|force-mixed-|mixed-|settings$)` sur
Windows et Linux. Sous ASan et UBSan Linux, rejouer les cinq catégories
`mixed-joint*` ainsi que `mixed-itineraries-reorder` et `mixed-smoothing`
avec `rgn.studio-coordinated-sanitized`. Le contrôle graphique direct
rejoue le profil historique mixte avec lissage et un corps mobile.

Pour les itinéraires mixtes T85, reconstruire `rgn.studio-coordinated`,
`rgn.studio-force`, `rgn.studio-settings` et `rgn.studio`.
Cibler `^rgn[.]studio-(coordinated-|force-mixed-|settings$)` sous
Windows et Linux. Sous ASan et UBSan Linux, rejouer les cinq catégories
`mixed-itineraries*`, ainsi que `mixed-passage` et `mixed-smoothing`
avec `rgn.studio-coordinated-sanitized`. Le scénario graphique direct
rejoue l'aller-retour du profil à un corps mobile avec
`--domain mixed --coordination on --smoothing on --scenario roundtrip
--simulation-delta 0.125 --frames 360`.

Pour le lissage avant calendrier mixte T84, reconstruire
`rgn.studio-coordinated`, `rgn.studio-smoothing`, `rgn.studio-following`,
`rgn.studio-journey`, `rgn.studio-settings` et `rgn.studio`.
Cibler `^rgn[.]studio-(coordinated-mixed-|smoothing-|following-|mixed-|resume-|settings$)`
sous Windows et Linux. Rejouer les quatre catégories `mixed-smoothing*`
avec `rgn.studio-coordinated-sanitized` sous ASan et UBSan Linux.
Le scénario graphique utilise `--domain mixed --coordination on --smoothing on
--scenario roundtrip --simulation-delta 0.125 --frames 360`.

Pour la reprise mixte T83, reconstruire `rgn.studio-following`,
`rgn.studio-journey`, `rgn.studio-force`, `rgn.studio-settings`,
`rgn.studio-smoothing`, `rgn.studio-coordinated` et `rgn.studio`.
Cibler `^rgn[.]studio-(following-|resume-|mixed-|force-mixed-|smoothing-mixed-|coordinated-mixed-|settings$)`
sous Windows et Linux. Sous ASan et UBSan Linux, rejouer
`mixed-recovery-local`, `mixed-recovery-replan`, `mixed-recovery-cancellation`
et `mixed-recovery-landing` avec `rgn.studio-following-sanitized`, puis
`resume-automatic-refusals` avec `rgn.studio-journey-sanitized`.
Le scénario desktop individuel utilise `--domain mixed --scenario recovery
--recovery-impulse .25 --simulation-delta 0.125 --frames 240`.

Pour le suivi physique mixte T82, reconstruire `rgn.navigation-contracts`
et `rgn.navigation-following-contracts` dans l'arbre kernel et cibler
`^rgn[.]navigation-(following-|configuration$|selection$|validity$|resources$)`.
Dans l'arbre Studio, reconstruire `rgn.studio-following`,
`rgn.studio-smoothing`, `rgn.studio-journey`, `rgn.studio-coordinated`
et le desktop `rgn.studio`. Cibler
`^rgn[.]studio-(following-|smoothing-mixed-|mixed-|coordinated-mixed-|resume-|settings$)`
sur Windows et Linux. Sous Linux, rejouer `mixed-journeys`,
`mixed-permissions`, `mixed-refusals` et `mixed-edits` avec
`rgn.studio-following-sanitized`.

Pour les chaînes mixtes et la réception physique T81, reconstruire
`rgn.studio-smoothing`, `rgn.studio-journey`, `rgn.studio-coordinated`,
`rgn.studio-force` et le desktop `rgn.studio`. Sous Windows et Linux, cibler
`^rgn[.]studio-(smoothing-|mixed-|coordinated-mixed-|force-mixed-|resume-|settings$)`.
Les catégories `mixed-chain`, `mixed-refusal` et `mixed-permissions`
de `rgn.studio-smoothing` couvrent respectivement le détour et ses ports,
le guide conservé jusqu'à un choix ou une publication et le refus d'une
permission sur un transfert. Rejouer ces trois catégories avec
`rgn.studio-smoothing-sanitized` sur Linux.

Pour l'assemblage mixte et les jonctions T80, reconstruire les cibles
`rgn.studio-journey`, `rgn.studio-coordinated` et `rgn.studio-force-regional`.
Cibler les tests `rgn.studio-mixed-*`, `rgn.studio-coordinated-mixed-*`,
les créneaux simultanés et les deux parcours régionaux conjoints. Rejouer
les catégories `mixed-*` de `rgn.studio-coordinated-sanitized` sous ASan et UBSan.
Pour le calendrier mixte, rejouer aussi `rgn.studio-settings` et les
créneaux roulants. Lancer le desktop avec `--domain mixed --coordination on
--scenario roundtrip --simulation-delta 0.125 --frames 360` sous Windows
et sous Xvfb/Mesa sur Linux.

Pour les raccords coordonnés T79, reconstruire `rgn.native-regional-contracts`
dans l'arbre kernel puis `rgn.studio-force-regional` dans l'arbre Studio.
Cibler `^rgn[.]native-regional-restart-` et
`^rgn[.]studio-force-regional-(joint-edit-|joint-brake-|joint-course-(ground|volume|scale-.*)$|closure-|native-details$|course-index-quota$)`
sur Windows et Linux. Rejouer `restart-stationary` et les cinq cas
`joint-edit-*` dans les exécutables ASan/UBSan correspondants.
Pour l'ordre de préparation des fenêtres, rejouer aussi
`^rgn[.]studio-force-regional-(availability-|rolling-detail-|handoff-detail-quota$)`.

Pour le cache de collision T79, reconstruire `rgn.studio-force-regional`
et cibler `^rgn[.]studio-force-regional-(native-details$|closure-|joint-brake-|availability-)`
sur Windows et Linux. Rejouer `native-details` sous ASan et UBSan.
Pour le fournisseur d'appuis, rejouer les cas de trajet, de parcours
mixte et de publication de scène de `rgn.studio-journey`.

Pour la transaction régionale conjointe T44, reconstruire
`rgn.studio-force-regional`, `rgn.studio-coordinated`,
`rgn.studio-settings` et `rgn.studio`. Cibler
`^rgn[.]studio-(force-regional-|coordinated-|settings$|help$)`
sur Windows et Linux. Sous ASan/UBSan, rejouer les quatre modes
`joint-course-*` dans `rgn.studio-force_regional-sanitized`.
Lancer le desktop en Ground et Volume avec
`--scenario regional-passage-joint --simulation-delta 0.125 --frames 180`.

Pour la fermeture T43, reconstruire `rgn.studio-force-regional`,
`rgn.studio-settings` et `rgn.studio` sur Windows et Linux. Cibler
`^rgn[.]studio-(force-regional-|settings$|help$)` et rejouer
`^rgn[.]native-regional-restart-`. Les quatre modes `closure-*`
du banc Studio sont aussi exécutés sous ASan/UBSan.
Lancer le desktop en Ground puis Volume avec
`--scenario regional-passage-closure --simulation-delta 0.125 --frames 288`.

Pour le raccord de raffinement T43, reconstruire
`rgn.native-regional-contracts` et `rgn.studio-force-regional` sur
Windows et Linux. Cibler `^rgn[.]native-regional-(restart-|repair-)`
et `^rgn[.]studio-force-regional-(ground-course-|course-|passage-|native-details$)`.
Sous ASan/UBSan, lancer `restart-refusals` dans
`rgn.native-regional-sanitized` et `ground-course-residence`,
`ground-course-unknown` dans `rgn.studio-force_regional-sanitized`.

T42 reconstruit `rgn.studio-force-regional`, `rgn.studio-coordinated`,
`rgn.studio-settings` et `rgn.studio` dans les arbres Windows et Linux.
Cibler `^rgn[.]studio-(force-regional-|coordinated-|settings$|help$)`.
Sous ASan/UBSan, lancer les quatre modes `ground-course-*` et
`course-residence` dans `rgn.studio-force_regional-sanitized`.
Dans le desktop, lancer `--domain ground --scenario regional-passage
--simulation-delta 0.125 --frames 180`, puis `regional-passage-unknown`
et `regional-passage-brake` avec les mêmes bornes.

T41 reconstruit `rgn.navigation-following-contracts`,
`rgn.regional-movement-contracts`, `rgn.studio-coordinated`,
`rgn.studio-settings` et le desktop sur Windows et Linux. Cibler
`^rgn[.](coordination-schedule-|regional-movement-passage-)` et
`^rgn[.]studio-(coordinated-|settings$|help$)`.
Sous ASan/UBSan, lancer `schedule-prefix` dans
`rgn.navigation-following-sanitized` et les quatre modes `rolling-*`
dans `rgn.studio-coordinated-sanitized`. Le desktop lance Ground et
Volume avec `--coordination simultaneous --coordination-window 2
--scenario forward --frames 560 --simulation-delta 0.05`, puis
`--scenario recovery --recovery-impulse 0.25` avec les mêmes bornes.

T40 reconstruit `rgn.navigation-following-contracts` et
`rgn.regional-movement-contracts`, puis les cibles Studio
`coordinated`, `force-regional`, `settings` et le desktop.
Cibler `^rgn[.](coordination-schedule-|regional-movement-passage-)` et
`^rgn[.]studio-(coordinated-|force-regional-passage-(order|unknown|revoked)$|settings$|help$)`.
Sous ASan/UBSan, lancer `schedule-simultaneous` et
`schedule-replay-receipts` dans `rgn.navigation-following-sanitized`,
puis les trois modes `simultaneous-*` dans `rgn.studio-coordinated-sanitized`.
Pour le desktop, lancer Ground et Volume avec `--coordination simultaneous
--scenario forward --frames 520 --simulation-delta 0.05`, puis
`--scenario recovery --recovery-impulse 0.25` avec le même plafond.

T39 reconstruit `rgn.coordination-group-contracts` et
`rgn.studio-coordinated` sur Windows et Linux. Cibler
`^rgn[.]coordination-group-(all-stop|stop-.*|early-brake|brake-.*|mixed-.*)$`
et `^rgn[.]studio-coordinated-`.
Sous ASan/UBSan, lancer `brake-clock`, `brake-clock-range` et
`mixed-braking` avec `rgn.coordination-group-sanitized`, puis
`recovery-decimal` et `recovery-refused` avec
`rgn.studio-coordinated-sanitized`.

T38 reconstruit les cibles Studio `coordinated`, `following`, `journey`,
`settings` et le desktop sur les deux OS.
Cibler `^rgn[.]studio-(coordinated-|following-recovery-|journey-(journeys|controls)$|settings$|help$)`.
Recompiler `rgn.coordination-group-contracts` et cibler
`^rgn[.]coordination-group-(rotation|epochs|receipts|mixed-.*)$`.
Sous ASan/UBSan, lancer les cinq modes `recovery-*` dans
`rgn.studio-coordinated-sanitized`. Pour le desktop, lancer Ground et Volume
avec `--coordination on --scenario recovery --recovery-impulse 0.25
--simulation-delta 0.05 --frames 520`.

T37 reconstruit `rgn.studio-coordinated`, `rgn.studio-journey`,
`rgn.studio-settings` et `rgn.studio` sous Windows et Linux.
Cibler `^rgn[.]studio-(coordinated-|journey-(journeys|controls)$|settings$|help$)`
et `^rgn[.]coordination-schedule-(corridor|replay-boundary)$` dans le kernel.
Sous ASan/UBSan, lancer `ground-crossing`, `ground-interruption`,
`ground-refusals`, `ground-edits` et `crossing` dans
`rgn.studio-coordinated-sanitized`. Dans le desktop, lancer
`--domain ground --coordination on --frames 440 --simulation-delta 0.05`
avec les scénarios `forward`, `interrupt` et `edit`.

T27c/P03 ajoute `--build-player-adapters` au contrat du banc Minecraft
avec Fabric Loader et Fabric API locaux vérifiés. Rejouer
`--check-client-input --check-contract --build-player-adapters`
sous Windows et Linux et le contrat de console avec `unittest discover`
sur `test_runner.py`. Le mode `--run-server` rejoue le serveur Ground
déjà qualifié dans son périmètre, après l'acceptation requise.

T27c/P02 cible le contrat C et le JAR Java Ground avec jextract local,
puis `run.py --check-client-input --check-contract` sur le client Mojang
épinglé et le cache Paperclip existant. Rejouer
`^rgn[.]studio-player-input-` sous Windows et Linux et ses cinq cas
sous ASan/UBSan Linux. Pour la liaison de la fixture physique, cibler
`^rgn[.](neighbor-composition|navigation-following-authority|coordination-group-(rotation|resources)|kernel-build-contract)$`
et `rgn.neighbor-sanitized composition`.

T27b reconstruit `rgn.studio-journey`, `rgn.studio-preview`,
`rgn.studio-settings` et `rgn.studio` sous Windows et Linux. Filtre
`^rgn[.]studio-(gaze-|mixed-(journeys|publication)$|journey-(journeys|controls)$|preview-(camera|precision)$|settings$|help$)`.
Sous ASan/UBSan, lancer `gaze-angles`, `gaze-journeys`,
`gaze-lifecycle` et `gaze-limits` dans `rgn.studio-journey-sanitized`.
Pour l'inspection visuelle Linux, utiliser `--domain ground --scenario forward
--player-view on --yaw 3.141592653589793 --pitch 0 --simulation-delta 0.05
--width 1200 --height 850` sous Xvfb, avec 40 puis 70 images et une
capture bornée par exécution.

T27a reconstruit `rgn.studio-player-input`, `rgn.studio-force`,
`rgn.studio-journey` et `rgn.studio-coordinated` sous Windows et Linux.
Filtre
`^rgn[.]studio-(player-input-|force-(stopping|capabilities|validity|resources)$|journey-(journeys|controls)$|coordinated-resources$)`.
Sous ASan/UBSan, lancer `directions`, `observations`, `arrival`,
`refusals` et `trajectory` dans `rgn.studio-player_input-sanitized`.
Le scénario observe le corps dans l'hôte Studio sans client Minecraft.

T26d reconstruit `rgn.studio-smoothing`, `rgn.studio-following`
et le desktop `rgn.studio` sous Windows et Linux. Cibler
`^rgn[.]studio-(smoothing-|following-)`. Sous ASan/UBSan,
lancer `curves`, `curve-permissions` et `curve-edits` dans
`rgn.studio-smoothing-sanitized`. Pour l'inspecteur et l'édition
desktop, utiliser `journey_desktop.py --domain volume --case edited`.

T26c reconstruit `rgn.smoothing-contracts` et
`rgn.navigation-smoothing-contracts` sous Windows et Linux,
avec le filtre `^rgn[.](smoothing-|navigation-smoothing-)`.
Sous ASan/UBSan, lancer `gradient-energy`, `gradient-limits`,
`gradient-refusals`, `gradient-physical` et `gradient-chain`
dans `rgn.smoothing-sanitized`. Pour le consommateur Studio,
cibler `^rgn[.]studio-smoothing-`.

T26b reconstruit `rgn.smoothing-contracts` et
`rgn.navigation-smoothing-contracts` sous Windows et Linux,
avec le filtre `^rgn[.](smoothing-|navigation-smoothing-)`.
Sous ASan/UBSan, lancer `catmull-geometry`, `catmull-degenerate`,
`catmull-refusals`, `catmull-physical` et `catmull-chain`
dans `rgn.smoothing-sanitized`. Pour le consommateur Studio,
cibler `^rgn[.]studio-smoothing-`.

T26a reconstruit `rgn.smoothing-contracts` et
`rgn.navigation-smoothing-contracts` sous Windows et Linux,
avec le filtre `^rgn[.](smoothing-|navigation-smoothing-)`.
Sous ASan/UBSan, lancer `chain`, `chain-failures`,
`chain-resources`, `chain-configuration` dans
`rgn.smoothing-sanitized`, puis `chain-owners` dans
`rgn.navigation-smoothing-sanitized`.
Pour le consommateur Studio, cibler `^rgn[.]studio-smoothing-`.

T25r reconstruit `rgn.steering-target-contracts`,
`rgn.steering-axes-contracts` et `rgn.steering-execution-contracts`.
Filtre noyau
`^rgn[.](steering-target-(trail-.*|region-.*|offset-.*|validity|resources)|steering-axes-(rendezvous-.*|validity|resources)|steering-execution-(trail-.*|rendezvous-.*|follow-offset-.*|continuation-.*|sweep|authority))$`.
Sous ASan/UBSan, exécuter `trail-geometry` et `trail-contracts`
dans `rgn.steering-target-sanitized`, puis `trail-ground`,
`trail-volume` et `trail-refusals` dans `rgn.steering-execution-sanitized`.

Pour le suivi élastique T150, reconstruire `rgn.steering-axes-contracts`,
`rgn.steering-execution-contracts` et `rgn.steering-range-contracts`.
Cibler les catégories `spring-*`, les régressions `rendezvous-*`,
`continuation-*`, `guard-*`, `axes`, `composition`, `validity`,
`sweep`, `authority` et les contrats de portée. Vérifier le bilan
implicite à deux intervalles, la correction radiale avec terme tangent,
la configuration, les deux domaines d'exécution et les refus.

T25q reconstruit `rgn.steering-execution-contracts` et réutilise les
cibles de composition, de géométrie et de réalisation de T25p.
Filtre noyau
`^rgn[.](steering-execution-(follow-offset-.*|rendezvous-.*|relative-pose-.*|continuation-.*|sweep|authority)|steering-axes-(rendezvous-.*|relative-pose.*)|steering-target-offset-.*|steering-realization-offset-.*)$`.
Sous ASan/UBSan, exécuter `follow-offset-ground`,
`follow-offset-volume` et `follow-offset-refusals` dans
`rgn.steering-execution-sanitized`.

Pour LEAD et ESCORT T152, cibler `steering-execution-follow-offset-*`
et les régressions rendez-vous, continuation, balayage et autorité.
Rejouer les cas offset du résolveur, les préférences rendez-vous et
la dynamique du ressort. Cibler `testSteeringJava` ou son entrée Java
avec le binding généré. Vérifier les décalages signés au repos,
la vitesse au virage, la co-motion et les refus avant commande.

Pour ANCHOR et GUARD T153, cibler les catégories natives
`steering-execution-(ground|volume|sweep|authority|continuation-*|follow-offset-*)`
et `steering-range-*`. Rejouer `testSteeringJava` ou son entrée Java
avec le binding généré. Vérifier le repos dans le rayon, la dérive
au centre et au bord, le retour depuis l'extérieur et les refus.

Pour les emplacements et l'anneau T154, reconstruire
`rgn.steering-target-contracts`, `rgn.neighbor-contracts` et
`rgn.coordination-group-contracts`. Cibler le voisinage,
les cas formation, flock et offset, puis les cas `rotation`,
`conflicts`, `epochs`, `early-brake` et `brake-refusals`.
Vérifier l'occupation fermée, la contention puis la révision,
la saturation et l'anneau Ground et Volume avec reçus.

Pour le binding de formation T155, cibler `rgn.java-group-contract`,
`rgn.java-steering-contract`, `rgn.java-steering-phase-contract`,
`testSteeringJava` et `testBindingPackage` sur Windows et Linux x64.
Le test C distingue contact, saturation après révision, couverture absente,
observation périmée et refus sous quotas. Le test Java raccorde la cible
attribuée à la préparation physique et vérifie le refus d'un balayage
obstrué. Rejouer les 17 contrats natifs du périmètre T154.

Pour l'anneau Java T156, cibler `rgn.java-group-contract`,
`rgn.java-steering-contract`, `rgn.java-steering-phase-contract`,
`testSteeringJava` et `testBindingPackage` sur Windows et Linux x64.
Comparer l'écart minimal et les phases au cas natif
`rgn.coordination-group-rotation`. Vérifier le croisement avant effet,
les refus de repère, de révision et de permis retenu, ainsi que les
crédits et octets des résolutions.

Pour la lecture d'affectation T157, cibler les cas noyau
`steering-target-formation-*`, `neighbor-*` et les trois régressions
de coordination rotation, conflits et epochs. Rejouer les contrats C
group, steering et steering-phase, puis `testSteeringJava` et
`testBindingPackage` sur Windows et Linux x64. Comparer la lecture
du tableau et la lecture scalaire, les refus et les quotas, les tailles
1, 3, 16 et 128 et les compteurs de l'anneau T156.

Pour le centre observé T158, cibler les mêmes onze tests du noyau,
les trois contrats C, `testSteeringJava` et `testBindingPackage`.
Comparer les moyennes des sous-ensembles, les révisions, les refus
pour indices, vitesse inconnue et quotas, puis la préparation d'une
phase Ground et Volume avec refus de collision sur Windows et Linux x64.

Pour le transport FLOCK T159, ajouter `steering-target-flock-preferences`
et `steering-target-flock-limits` au périmètre natif T158. Rejouer les
trois contrats C, `testSteeringJava` et `testBindingPackage`.
Comparer les termes et le mélange, le filtre de groupe, la capacité
de candidats et les quotas, puis la preuve de trajectoire avec un
voisin hors groupe sur Windows et Linux x64.

Pour le lot FLOCK T160, cibler `testSteeringJava` et
`testBindingPackage` sous Windows et Linux x64 avec le binding
natif déjà compilé. Comparer les appels individuels et groupés
pour 4, 16 et 128 acteurs, puis vérifier les statuts, la fermeture
du snapshot, le préfixe traité et les plafonds indépendants.

Pour la vue de file T161, ajouter `steering-target-queue-*` et
`steering-execution-speed-limit-*` aux treize tests natifs T159.
Rejouer les trois contrats C, `testSteeringJava` et `testBindingPackage`
sur Windows et Linux x64. Comparer la paire à l'ordre complet, mesurer
les octets pour 2, 16 et 128 corps et vérifier la limite transmise
au préparateur physique.

Pour la cession observée T162, ajouter `steering-target-yield-*` au
périmètre T161, ainsi que `studio-force-yield-*` sur le banc Studio.
Rejouer les trois contrats C, `testSteeringJava` et
`testBindingPackage` sous Windows et Linux x64. Vérifier le guidage
d'approche et de refuge, l'attente et la reprise avec et sans voisin
extérieur à l'interaction, les refus de couverture/fraîcheur et les
quotas. Faire vérifier le balayage du corps pour le guidage retourné.

Pour les préférences latérales T163, ajouter `steering-target-side-*`
au périmètre noyau T162 et cibler `studio-force-side-*` dans Studio.
Rejouer les trois contrats C, `testSteeringJava` et `testBindingPackage`
sur Windows et Linux x64. Comparer les deux faces des enveloppes,
le signe, le maintien, les refus de révision et les budgets. Composer
la correction avec le guidage longitudinal et vérifier le balayage.

Pour les sections T164, ajouter `steering-target-(lane-guidance|section-contracts)`
au périmètre T163. Cibler `studio-force-(lane-motion|corridor-handoff|corridor-blocked)`
dans Studio et rejouer les trois contrats C, `testSteeringJava` et
`testBindingPackage` sous Windows et Linux x64. Comparer le suivi,
le recentrage et le recouvrement, puis vérifier l'expiration de la
cible décodée, les quotas et le refus du balayage du corps.

Pour les manœuvres T165, ajouter `steering-target-(overtaking-stages|merge-openings)`
au périmètre T164. Cibler `studio-force-(overtaking-motion|merge-motion|merge-blocked)`.
Rejouer les trois contrats C, `testSteeringJava` et `testBindingPackage`
sous Windows et Linux x64. Comparer les cinq étapes, l'absence de
manœuvre et les refus d'indices, observations, révisions et quotas.
Faire vérifier la trajectoire choisie face à un voisin hors de l'ouverture.

Pour les échantillons T166, ajouter `steering-target-(field-samples|surface-guidance|climbing-support)`
au périmètre T165. Cibler `studio-force-(field-motion|surface-distance|terrain-clearance|climbing-motion)`.
Rejouer les trois contrats C, `testSteeringJava` et `testBindingPackage`
sous Windows et Linux x64. Vérifier zéro/couverture, projections
et distance signée, observations/support/modèle, quotas et valeurs
décodées. Faire contrôler le balayage des préférences Ground et Volume.

T25p reconstruit `rgn.steering-axes-contracts`,
`rgn.steering-range-contracts`, `rgn.steering-target-contracts`,
`rgn.steering-realization-contracts` et `rgn.steering-execution-contracts`.
Filtre noyau
`^rgn[.](steering-axes-(axes|composition|linear-base|validity|resources|relative-pose.*|look-ahead-.*|interception-.*|lead-.*|rendezvous-.*)$|steering-range-.*|steering-target-(configuration|geometry|validity|offset-.*)$|steering-realization-(realization|refusals|offset-.*)$|steering-execution-(rendezvous-.*|lead-.*|interception-.*|relative-pose-.*|continuation-.*|sweep|authority)$)`.
Sous ASan/UBSan, exécuter `rendezvous-geometry` et
`rendezvous-validity` dans `rgn.steering-axes-sanitized`, puis
`rendezvous-ground`, `rendezvous-volume` et `rendezvous-refusals`
dans `rgn.steering-execution-sanitized`.

T25o reconstruit `rgn.steering-axes-contracts`,
`rgn.steering-range-contracts`, `rgn.steering-target-contracts`,
`rgn.steering-realization-contracts` et `rgn.steering-execution-contracts`.
Filtre noyau
`^rgn[.](steering-axes-(axes|composition|linear-base|validity|resources|relative-pose.*|look-ahead-.*|interception-.*|lead-.*)$|steering-range-.*|steering-target-(configuration|geometry|validity|offset-.*)$|steering-realization-(realization|refusals|offset-.*)$|steering-execution-(lead-.*|interception-.*|relative-pose-.*|continuation-.*|sweep|authority)$)`.
Sous ASan/UBSan, exécuter `lead-geometry` et
`lead-validity` dans `rgn.steering-axes-sanitized`,
puis `lead-ground`, `lead-volume` et `lead-refusals`
dans `rgn.steering-execution-sanitized`.

T25n reconstruit `rgn.steering-axes-contracts`,
`rgn.steering-range-contracts`, `rgn.steering-target-contracts`,
`rgn.steering-realization-contracts` et `rgn.steering-execution-contracts`.
Filtre noyau
`^rgn[.](steering-axes-(axes|composition|linear-base|validity|resources|relative-pose.*|interception-.*)$|steering-range-.*|steering-target-(geometry|validity|offset-.*)$|steering-realization-(realization|refusals|offset-.*)$|steering-execution-(interception-.*|relative-pose-.*|continuation-.*|sweep|authority)$)`.
Sous ASan/UBSan, exécuter `interception-geometry` et
`interception-validity` dans `rgn.steering-axes-sanitized`,
puis `interception-ground`, `interception-volume` et
`interception-refusals` dans `rgn.steering-execution-sanitized`.

T25m reconstruit `rgn.steering-axes-contracts`,
`rgn.steering-range-contracts`, `rgn.steering-target-contracts`,
`rgn.steering-realization-contracts` et `rgn.steering-execution-contracts`.
Filtre noyau
`^rgn[.](steering-axes-(axes|composition|linear-base|validity|resources|relative-pose.*|orbit-.*|spiral-.*|ellipse-.*|moving-orbit-.*)$|steering-range-.*|steering-target-offset-.*|steering-realization-offset-.*|steering-execution-(relative-pose-.*|orbit-.*|spiral-.*|ellipse-.*|moving-orbit-.*|continuation-.*|sweep|authority)$)`.
Sous ASan/UBSan, exécuter `moving-orbit-geometry` et
`moving-orbit-validity` dans `rgn.steering-axes-sanitized`,
puis `moving-orbit-ground`, `moving-orbit-volume` et
`moving-orbit-refusals` dans `rgn.steering-execution-sanitized`.

T25l reconstruit `rgn.steering-axes-contracts`,
`rgn.steering-range-contracts` et `rgn.steering-execution-contracts`.
Filtre noyau
`^rgn[.](steering-axes-(axes|composition|linear-base|validity|resources|orbit-.*|spiral-.*|ellipse-.*)$|steering-range-.*|steering-execution-(orbit-.*|spiral-.*|ellipse-.*|continuation-.*|sweep|authority)$)`.
Sous ASan/UBSan, exécuter `ellipse-geometry` et
`ellipse-validity` dans `rgn.steering-axes-sanitized`,
puis `ellipse-ground`, `ellipse-volume` et `ellipse-refusals`
dans `rgn.steering-execution-sanitized`.

T25k reconstruit `rgn.steering-axes-contracts`,
`rgn.steering-range-contracts` et `rgn.steering-execution-contracts`.
La fixture analytique change dans le dernier exécutable.
Filtre noyau
`^rgn[.](steering-axes-(axes|composition|linear-base|validity|resources|orbit-.*|spiral-.*)$|steering-range-.*|steering-execution-.*)$`.
Sous ASan/UBSan, exécuter `spiral-schedule` et
`spiral-validity` dans `rgn.steering-axes-sanitized`,
puis `spiral-ground`, `spiral-volume` et `spiral-refusals`
dans `rgn.steering-execution-sanitized`.

T25j reconstruit `rgn.steering-axes-contracts`,
`rgn.steering-range-contracts` et `rgn.steering-execution-contracts`.
Filtre noyau
`^rgn[.](steering-axes-(axes|composition|linear-base|validity|resources|plane-.*|orbit-.*)$|steering-range-.*|steering-execution-(orbit-.*|plane-.*|facing-.*|continuation-.*|sweep|authority)$)`.
Sous ASan/UBSan, exécuter `orbit-geometry` et
`orbit-validity` dans `rgn.steering-axes-sanitized`,
puis `orbit-ground`, `orbit-volume` et `orbit-refusals`
dans `rgn.steering-execution-sanitized`.

T25i reconstruit `rgn.steering-axes-contracts` et
`rgn.steering-execution-contracts`. Filtre noyau
`^rgn[.](steering-axes-(axes|composition|linear-base|validity|facing-.*|drive-composition|drive-validity)$|steering-execution-(facing-.*|drive-(realization|constraint)|attitude-.*|continuation-.*|sweep|authority)$)`.
Sous ASan/UBSan, exécuter `facing-recipes` et
`facing-recipe-validity` dans `rgn.steering-axes-sanitized`,
puis `facing-radial-motion`, `facing-independent-motion` et
`facing-motion-refusals` dans `rgn.steering-execution-sanitized`.

T25h reconstruit `rgn.steering-axes-contracts` et
`rgn.steering-execution-contracts`. Filtre noyau
`^rgn[.](steering-axes-(axes|composition|attitude-targets|angular-rate-target|relative-pose.*|velocity-.*|look-ahead-.*)$|steering-execution-(attitude-.*|relative-pose-.*|guided-.*|continuation-.*|ground|volume|sweep|authority)$)`.
Sous ASan/UBSan, exécuter `attitude-targets` et
`angular-rate-target` dans `rgn.steering-axes-sanitized`,
puis `attitude-align`, `attitude-match` et `attitude-refusals`
dans `rgn.steering-execution-sanitized`.

T25g reconstruit `rgn.steering-target-contracts`,
`rgn.steering-axes-contracts`, `rgn.steering-execution-contracts`
et `rgn.studio-force`. Filtres noyau
`^rgn[.](steering-target-(surface-guidance|climbing-support|field-samples|section-contracts)$|steering-axes-plane-|steering-execution-(plane-|vertical-|continuation-))`
et Studio
`^rgn[.]studio-force-(surface-distance$|terrain-clearance$|climbing-motion$|field-motion$|lane-motion$|corridor-handoff$|local-)`.
Les entrées existantes de translation du catalogue sont revérifiées avec
`^rgn[.]steering-(axes|execution)-(drive-|acceleration-|brake-)`.
Sous ASan/UBSan, exécuter `surface-guidance` et `climbing-support`
dans `rgn.steering-target-sanitized`, puis `surface-distance`,
`terrain-clearance` et `climbing-motion` dans
`rgn.studio-force-sanitized`.

T25f reconstruit `rgn.search-contracts`, `rgn.incremental-contracts`,
`rgn.movement-graph-contracts`, `rgn.steering-target-contracts` et
`rgn.studio-force`. Filtres noyau
`^rgn[.](search-(paths|resources|invalidation)$|dijkstra-|incremental-destination-|movement-graph-(ground|volume|validity|flow-field)$|steering-target-(field-samples|composition|section-contracts)$)`
et Studio `^rgn[.]studio-force-(field-motion$|lane-motion$|corridor-handoff$|local-)`.
Sous ASan/UBSan, exécuter `destination-routes` et `destination-resources`
dans `rgn.incremental-sanitized`, `flow-field` dans
`rgn.movement-graph-sanitized`, `field-samples` dans
`rgn.steering-target-sanitized` et `field-motion` dans
`rgn.studio-force-sanitized`.

T25e reconstruit `rgn.steering-target-contracts`,
`rgn.steering-axes-contracts`, `rgn.steering-execution-contracts`
et `rgn.studio-force`. Filtres noyau
`^rgn[.](steering-target-(overtaking-|merge-|side-|queue-|lane-|section-|composition$)|steering-axes-plane-|steering-execution-continuation-)`
et Studio
`^rgn[.]studio-force-(overtaking-|merge-|side-|queue-|lane-|corridor-|local-|external-motion$)`.
Sous ASan/UBSan, exécuter `overtaking-stages` et
`merge-openings` dans `rgn.steering-target-sanitized`,
puis `overtaking-motion`, `merge-motion` et `merge-blocked`
dans `rgn.studio-force-sanitized`.

T25d reconstruit `rgn.steering-target-contracts`,
`rgn.steering-axes-contracts`, `rgn.steering-execution-contracts`
et `rgn.studio-force`. Filtres noyau
`^rgn[.](steering-target-(lane-|section-|side-|composition$)|steering-axes-plane-|steering-execution-(plane-|continuation-))`
et Studio `^rgn[.]studio-force-(lane-|corridor-|side-|local-|leash-)`.
Sous ASan/UBSan, exécuter `lane-guidance` et `section-contracts`
dans `rgn.steering-target-sanitized`, puis `lane-motion`,
`corridor-handoff` et `corridor-blocked` dans
`rgn.studio-force-sanitized`.

T25c reconstruit `rgn.steering-target-contracts`,
`rgn.steering-axes-contracts`, `rgn.steering-execution-contracts`
et `rgn.studio-force`. Filtres noyau
`^rgn[.](steering-target-(side-|queue-|composition$)|steering-axes-plane-|steering-execution-(plane-|continuation-))`
et Studio `^rgn[.]studio-force-(side-|avoid-region-|local-)`.
Sous ASan/UBSan, exécuter `side-preferences` et `side-validity`
dans `rgn.steering-target-sanitized`, puis `side-motion` et
`side-blocked` dans `rgn.studio-force-sanitized`.

T25b reconstruit `rgn.steering-target-contracts`, `rgn.orca-contracts`,
`rgn.steering-execution-contracts` et `rgn.studio-force`.
Filtres noyau
`^rgn[.](steering-target-(yield-|queue-|composition$)|orca-population-|steering-execution-(direct-avoidance-|continuation-))`
et Studio `^rgn[.]studio-force-(yield-|queue-|local-|flock-admission$)`.
Sous ASan/UBSan, exécuter `yield-decisions` et `yield-clearance`
dans `rgn.steering-target-sanitized`, puis `yield-motion` et
`yield-blocked` dans `rgn.studio-force-sanitized`.

T25a reconstruit `rgn.steering-target-contracts`,
`rgn.steering-execution-contracts` et `rgn.studio-force`.
Filtres noyau
`^rgn[.](steering-target-(queue-|formation-|flock-|composition$)|steering-execution-(speed-limit-|continuation-))`
et Studio `^rgn[.]studio-force-(queue-|formation-|local-|flock-)`.
Sous ASan/UBSan, exécuter `queue-order` et `queue-braking`
dans `rgn.steering-target-sanitized`, puis `queue-motion`
et `queue-blocked` dans `rgn.studio-force-sanitized`.

T24z reconstruit `rgn.steering-target-contracts`,
`rgn.steering-axes-contracts`, `rgn.steering-execution-contracts`
et `rgn.studio-force`. Filtres noyau
`^rgn[.](steering-target-(formation-|offset-|flock-|region-|composition$|resources$)|steering-(axes|execution)-relative-pose($|-))`
et Studio `^rgn[.]studio-force-(formation-|flock-|local-|avoid-region-)`.
Sous ASan/UBSan, exécuter `formation-center`, `formation-slots`
et `formation-revisions` dans `rgn.steering-target-sanitized`,
puis `formation-motion` et `formation-blocked` dans
`rgn.studio-force-sanitized`.

T24y reconstruit `rgn.steering-target-contracts`,
`rgn.neighbor-contracts` et `rgn.studio-force`. Filtres noyau
`^rgn[.](steering-target-(flock-|composition$|resources$)|neighbor-)`
et Studio `^rgn[.]studio-force-(flock-|local-|external-motion$)`.
Sous ASan/UBSan, exécuter `flock-preferences` et `flock-limits`
dans `rgn.steering-target-sanitized`, puis `flock-motion` et
`flock-admission` dans `rgn.studio-force-sanitized`. Vérifier
l'absence de résultat partiel et l'évitement d'un corps hors groupe.

T24x reconstruit `rgn.steering-target-contracts`,
`rgn.navigation-contracts` et `rgn.studio-force`. Filtres noyau
`^rgn[.](steering-target-(wander-|random-point-|region-|composition$|resources$)|navigation-(random-point-|waypoint-|journeys$))`,
et Studio `^rgn[.]studio-force-(wander-motion|roam-confinement|leash-|avoid-|local-)`.
Sous ASan/UBSan, exécuter `wander-sampling` et
`random-point-sampling` dans `rgn.steering-target-sanitized`,
`random-point-journeys` dans `rgn.navigation-sanitized`, puis
`wander-motion` et `roam-confinement` dans `rgn.studio-force-sanitized`.
Le test Studio instrumente son hôte. Les échantillonneurs
sont instrumentés par les deux cibles du noyau.

T24w reconstruit `rgn.navigation-contracts` sur Windows et Linux et
rejoue `^rgn[.]navigation-(waypoint-|journeys$|selection$|snapshot-(admission|interruption|receipts|isolation|lifetime)$)`.
Rejouer `waypoint-order`, `waypoint-receipts`, `waypoint-ground`
et `waypoint-volume` dans `rgn.navigation-sanitized` sous ASan/UBSan.
Vérifier les extrémités, les arrivées sans phase, les reçus inconnus
et le point courant après refus natif sur support et en volume.

T24v cible `^rgn[.]studio-(force-(avoid-|hover-|local-|leash-)|local-steering-)`.
Construire `rgn.studio-force` et `rgn.studio-local-steering` sur les
deux plateformes. Rejouer `avoid-point`, `avoid-region-exit`,
`avoid-region-detour` et `avoid-region-refusals` dans
`rgn.studio-force-sanitized` sous ASan/UBSan. Vérifier le point
coïncident, le départ intérieur, la séparation pendant le détour
et les refus avant effet.

T24u reprend le filtre noyau de T24l et les neuf régressions
CPU Studio de T24p. Sous ASan/UBSan, exécuter `region-selection`
et `region-contracts` dans `rgn.steering-target-sanitized`, puis
`region-realization` et `region-refusals` dans
`rgn.steering-execution-sanitized`. Vérifier le choix déterministe,
le quota, les régions disjointes, le maintien et le refus physique.

T24t reconstruit le noyau et cible
`^rgn[.]studio-(force-(leash-|hold-radius-|hover-|local-|stopping$|maintenance$)|local-steering-|volume-(journeys|interruption)$|mixed-(journeys|refusals)$)`.
Rejouer `hold-radius-recovery`, `leash-continuous`, `leash-interruption`
et `leash-refusals` dans `rgn.studio-force-sanitized` sous ASan/UBSan.
Le contrôle couvre la preuve continue, la profondeur et le quota,
la correction souple et la trace de freinage réellement admise.

T24s cible `^rgn[.]studio-(force-hover-|force-local-|local-steering-)`.
Construire `rgn.studio-force` et `rgn.studio-local-steering` sur les
deux plateformes. Rejouer `hover-stationary`, `hover-recovery`,
`hover-freshness` et `hover-refusals` dans `rgn.studio-force-sanitized`
sous ASan/UBSan. Vérifier la force de maintien, la correction observée,
les transitions sous la même autorité et les refus avant commande.

T24r reprend le filtre noyau de T24l et les neuf régressions CPU
Studio de T24p. Sous ASan/UBSan, exécuter `normal-velocity-composition`
et `normal-velocity-validity` dans `rgn.steering-axes-sanitized`, puis
`vertical-rate-realization`, `vertical-datum-realization` et
`vertical-refusals` dans `rgn.steering-execution-sanitized`.
Contrôler le signe et le datum dans deux repères, la translation
tangentielle, le cap, le plafond terminal et les refus hôtes.

T24q utilise le filtre noyau de T24l et les neuf régressions CPU
Studio de T24p. Sous ASan/UBSan, exécuter `speed-limit-composition`
dans `rgn.steering-axes-sanitized`, puis `speed-limit-realization`,
`speed-limit-passive`, `speed-limit-avoidance` et `speed-limit-refusals`
dans `rgn.steering-execution-sanitized`. Vérifier l'intersection des
bornes de vitesse et d'accélération, la dérive, l'évitement sur plan
et en espace, le refus avant effet et le plafond nul.

T24p reprend le filtre noyau de T24l et cible aussi
`^rgn[.]studio-(local-steering-|force-local-)` pour l'hôte de
forces et son raccord Studio. Sous ASan/UBSan, exécuter
`coast-composition` dans `rgn.steering-axes-sanitized`, puis
`coast-realization`, `coast-contracts` et `coast-coverage`
dans `rgn.steering-execution-sanitized`. Observer la vitesse
et le déplacement intégrés, la rotation indépendante et les
refus sur capacité ou couverture insuffisante.
Reconstruire aussi `rgn.compound-body-contracts` et rejouer
`^rgn[.]compound-body-` pour les contraintes et le balayage
de corps de la préparation commune.

T24o reprend le filtre noyau de T24l et les quatre régressions
CPU Studio du steering local. Sous ASan/UBSan, exécuter
`brake-input`, `brake-composition` et `brake-validity` dans
`rgn.steering-axes-sanitized`, puis `brake-realization` et
`brake-constraint` dans `rgn.steering-execution-sanitized`.
Vérifier la distance de freinage observée, le refus au mur et
la couverture de la trajectoire en présence d'un voisin.

T24n reprend le filtre noyau de T24l et les quatre régressions
CPU Studio du steering local. Sous ASan/UBSan, exécuter
`acceleration-input`, `acceleration-composition` et
`acceleration-validity` dans `rgn.steering-axes-sanitized`, puis
`acceleration-realization` et `acceleration-constraint` dans
`rgn.steering-execution-sanitized`. Vérifier les variations
observées avec et sans accélération, les refus et l'évitement.

T24m utilise le filtre noyau de T24l et les quatre régressions
CPU Studio du steering local. Sous ASan/UBSan, exécuter
`drive-input`, `drive-composition` et `drive-validity` dans
`rgn.steering-axes-sanitized`, puis `drive-realization` et
`drive-constraint` dans `rgn.steering-execution-sanitized`.
Vérifier le déplacement pendant le freinage et l'effet de
l'évitement sur la vitesse effectivement observée.

T24l cible la régulation normale et les consommateurs du steering.
Construire les exécutables `rgn.steering*-contracts` et
`rgn.navigation-contracts` dans les caches noyau Windows et Linux.
Filtre CTest `^rgn[.](steering-|navigation-configuration$)`.
Sous ASan/UBSan, rejouer `plane-distance`, `plane-composition` et
`plane-validity` dans `rgn.steering-axes-sanitized`, puis
`plane-realization` et `plane-capability` dans
`rgn.steering-execution-sanitized`. Reconstruire le consommateur
Studio et rejouer `^rgn[.]studio-local-steering-` pour vérifier
ses compositions existantes.

T24k cible [le steering local desktop](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#local-steering-desktop).
Construire `rgn.studio`, `rgn.studio-local-steering`, `rgn.studio-settings`,
ainsi que les exécutables `force`, `journey`, `volume`, `coordinated` et
`preview` dans les caches Studio existants. Filtre CTest ciblé :

```text
^rgn[.]studio-(settings|help|local-steering-.*|force-local-.*|journey-(journeys|clock)|mixed-journeys|edit-publication|coordinated-(crossing|controls)|volume-(journeys|external-.*)|preview-(geometry|camera|resources))$
```

Sous Linux, l'exécutable `rgn.studio-local_steering-sanitized` accepte
`ground`, `volume`, `signal-loss` et `revoked`.

Dans chaque build desktop, choisir `--local-steering retarget` pour
Ground et Volume, puis `signal-loss` et `revoked`. Pour reproduire
la fin automatiquement, utiliser `--frames 12 --simulation-delta 0.125`.
La capture est optée, avec `--width 900 --height 650 --capture <sortie.ppm>
--capture-bytes 2400000` dans un dossier de validation explicite.
Contrôler le résumé du reçu et l'image finale. Sous Linux, reprendre
l'affichage Xvfb/Mesa documenté dans T23b. Surveiller la différence
entre reçu inconnu et arrêt réglé. La régression graphique directe
utilise `journey_desktop.py --domain volume --case forward`.

T23b cible [le desktop Linux](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#desktop-linux-t23b) sous
Xvfb/Mesa. Exercer le lanceur, `desktop_smoke.py`, puis les cinq
cas sélectionnés de `journey_desktop.py` avec captures inspectées.

T23a/P02 prépare le [banc Paper](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-ground-probe)
et son contrat hors serveur avec `run.py --check-contract` dans
`platform-test/minecraft`. P03 y ajoute l'arrivée
en deux phases, l'interruption, les refus de tick et le règlement
d'un effet incertain avec le pilote du plugin. Tester le lancement
réel séparément dans le dossier de validation prévu, avec
`--run-server` après acceptation explicite de l'EULA.
P04 vérifie le [cache Paperclip](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-paper-runtime)
avec `--prepare-runtime`. Le mode s'arrête avant de démarrer Minecraft.
P05 étend `--check-contract` à deux hauteurs sous le même plafond
et au refus avant commande sur agrandissement de la hitbox observée.
P06 cible `test_runner.py` pour le contrôle de la
[séquence de fin Paper](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-console-evidence).

T27c/P03 cible le [client connecté](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-connected-client).
Exécuter les tests de contrat du lanceur avec
`python -B -m unittest discover -s platform-test/minecraft -p 'test_*.py'`.
Sous Linux x64 avec Xvfb et Mesa, reprendre les artefacts vérifiés
du banc Ground et du client Fabric, puis lancer depuis la racine
du dépôt. Donner les caches existants en lecture et omettre `--fetch`
lorsque les ressources du client sont déjà disponibles.

```sh
python3 -B platform-test/minecraft/connected.py \
  --jdk /chemin/jdk25 --library-root /chemin/minecraft/libraries \
  --asset-root /chemin/minecraft/assets
```

La qualification exige les cinq résultats physiques ordonnés
et la fin du serveur. Le dernier exerce la révocation pendant une
avance. `run.py --check-contract` couvre la corrélation de l'ordre,
la perte de confirmation et les observations périmées ou manquantes.
Le cas sans joueur reste non résolu.
Pour T99, ajouter `--flight` au lanceur connecté pour le vol Créatif et
le refus de mode. Rejouer les régressions ciblées avec
`--case transport --case phase --case jump-native --case jump-blocked`
pour partager la compilation et la vue des ressources vérifiées.
Utiliser `run.py --check-client-input --check-contract` pour les
contrats hors jeu. Ajouter les caches existants en lecture via
`--asset-root` et `--library-root` avant d'envisager `--fetch`.

Pour T100, le même `--check-contract` exerce le modèle de vol sur
Windows et Linux x64. Vérifier le retour au repos, le refus d'une
trace trop courte, l'admission native sans appui, l'obstacle sur
la dérive, l'obstacle hors balayage, la couverture et le grant.
Pour le port réel, cibler `connected.py --case flight-native
--case flight-blocked --case flight-missing --case flight-lost`
avec le même runtime vérifié. Le dernier cas perd la dernière
application, même si le port confirme sa libération et Paper
observe le repos. Le plan doit conserver l'autorité inconnue.

Pour T27c/P05, les cinq lignes contiennent les mesures des
[deux horloges](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-kinematics).
Le contrat simule deux applications traitées au même tick Paper,
avec déplacement, vitesses distinctes et désaccord de contact.
Pour T27c/P06, le [modèle de support plat](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-ground-state)
exerce le calcul horizontal et les refus pour support, changement de
friction ou hauteur et pas hors limites. Le banc connecté exige au
moins une estimation valide par phase active et vérifie sa borne
à chaque paire concordante. Il compte les paires ambiguës au neutre
et qualifie le repos avec les observations de fin de tick Paper.
Pour T27c/P08, ajouter `--native-phase` au même lanceur et vérifier
le [reçu d'avance et l'arrêt natifs](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-native-phase).
Le mode standard continue d'exercer le transport directionnel.
Pour T27c/P09, `--native-faults` couvre le [refus pour collision
et la confirmation perdue](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-native-faults)
dans deux mondes successifs. Vérifier le joueur encore connecté
au neutre, puis le déplacement réel dont le reçu reste en attente.
Pour T27c/P10, `--jump` exerce le [saut observé](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-jump-observation).
Vérifier le regard avant l'appel, l'appui retrouvé et la libération
du port. `run.py --check-contract --check-client-input --build-player-adapters`
couvre aussi le codec, le saut sur un seul tick et les refus si
le regard ou la réception n'ont pas été observés.
Pour T27c/P11, construire `rgn.sampled-movement-contracts` et
cibler `^rgn[.]sampled-movement-` avec CTest. Vérifier la couverture
du balayage, les refus d'état/source/collision, les intervalles
d'avance et le quota des traces. Les suites `rgn.movement-`,
`rgn.execution-` et `rgn.sequence-` couvrent les régressions directes.
Pour T101, cibler les sept cas de `^rgn[.]sampled-movement-` dans
les arbres existants sous Windows et Linux x64. Les trois cas
`search-*` vérifient le détour, les jonctions observées, les
refus de données et d'état, et les quotas de la publication.
Pour T102, cibler `^rgn[.]java-(sampled-search-|ground-contract$)`
dans le build natif du binding et `:rgn-java-bindings:testGroundJava`
avec jextract local sous Windows et Linux x64. Lire les phases
avant l'admission, puis régler les transitions et l'arrivée.
Le contrat Java vide les listes après l'ouverture et vérifie
que la recherche appelle toujours le validateur du plan.
Pour T103, cibler `connected.py --case route-direct --case route-detour
--case route-sealed --case route-missing --case route-lost` avec
les ressources locales déjà vérifiées. Rejouer aussi `--case flight-native`
pour l'autorité à une phase. `run.py --check-contract` exerce
les poses canoniques et les régressions de traces hors serveur.
Pour T104, `run.py --check-contract` exerce les formes partielles,
le toucher de face, le changement de forme et les quotas de
cellules et de boîtes. Cibler `connected.py --case slab-pass
--case slab-hit --case route-detour --case flight-native` sous
Xvfb avec les ressources locales existantes. Les deux scènes
de dalle vérifient aussi la capture d'un escalier réel.
Rejouer `run.py --run-volume-server` pour le classifieur et
l'exécution Volume sur blocs pleins.
Pour T105, `run.py --check-contract` cible les appuis partiels,
le pas montant déclaré et les refus de hauteur, de dégagement,
de couverture et d'appui ambigu. Rejouer `--run-server` pour
les appuis pleins et l'exécution Ground du serveur existant.
Cibler `connected.py --case step-stair --case step-ceiling
--case step-limited --case step-slab` avec les ressources locales
sous Xvfb. Le plafond et la capacité réduite doivent laisser
l'entrée neutre et le joueur sur l'appui de départ. Rejouer
`--case jump-native` si l'autorité partagée change.
Pour T106, cibler `connected.py --case mode-round-trip
--case mode-ceiling --case mode-no-capability --case mode-lost`
sous Xvfb. Rejouer `--case step-slab --case jump-native` pour
l'autorité partagée et `--case flight-native` pour le transport.
`run.py --check-contract` vérifie la préparation et les reçus
des trois phases, le plafond, l'encodage et les modes.
Pour T107, cibler `connected.py --case step-profile-low
--case step-profile-tall --case step-profile-changed --case step-slab`
sous Xvfb. `run.py --check-contract` exerce la même capture
avec deux corps et vérifie le refus dû au plafond.
Pour T27c/P12, `:rgn-java-bindings:testNative` et `:rgn-java-bindings:testGroundJava`
couvrent la [séquence mixte](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#ground-sampled-sequence)
avec jextract local. Vérifier les limites avant d'indexer le tampon,
le refus pour collision, la copie retenue après fermeture de l'arène
et la réception observée sous la même autorité.
Pour T27c/P13, `--jump` exerce la [prédiction par tick](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-jump-prediction)
après observation au neutre. Vérifier les états et les enveloppes,
le rejet d'une position ou d'un contact incohérent, et la corrélation
de tous les ticks prédits avec Paper.
Pour T27c/P14, `--native-jump` couvre le [saut admis et la réception obstruée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-native-jump).
Vérifier la visée avant l'appel, le freinage groupé, la libération
et l'arrivée observée. Le second monde doit refuser le balayage
pour collision avant toute commande. Les contrats hors serveur
exercent la fin d'ordre au neutre et le corps sous un surplomb.
Pour T27d, `--native-gap` cible le franchissement et la réception sur
un second appui Paper, puis les refus avant commande sur obstacle et
sur manque de portée. Un dernier monde rejoue le saut sur sol uniforme.
`run.py --check-contract --check-client-input` exerce la capture, les
appuis intermédiaires, les quotas et la validation native hors serveur.
Pour T27e, `--native-height` cible les [réceptions à une autre hauteur](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#minecraft-player-native-height).
Vérifier la réception un bloc plus haut et un bloc plus bas, le
refus sur une face trop haute avant commande et le franchissement
coplanaire. Le contrat hors serveur vérifie aussi la couverture
insuffisante et le balayage ordonné sous quota.

T22b/P03 exerce l'exécution Ground depuis le consommateur C et le
JAR Java 25. Cibler `:rgn-java-bindings:check` sous Windows et Linux x64 avec
jextract local. Vérifier arrivée observée, jonction, arrêt, reçu
inconnu et révision périmée. `-Prgn.measureGround=true` mesure
les appels du trajet simple après échauffement. Cibler aussi le
format et le nommage du transport C.

T27c/P07 couvre la [séquence déclarée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#ground-declared-sequence)
avec `:rgn-java-bindings:testNative` et `:rgn-java-bindings:testGroundJava`. Contrôler
l'absence de projection, la collision, les quotas, les durées de
phases distinctes, la vitesse de jonction et l'arrivée observée.

Pour T66, cibler `:rgn-java-bindings:testNative`, `:rgn-java-bindings:testGroundJava`
et `:rgn-java-bindings:testVolumeJava` sous Windows et Linux x64 avec jextract
local et `-Prgn.testRegex=^rgn[.]java-`. Comparer les lignes
`volume detour=` du banc Java et de `rgn_java_volume_contract`.
Vérifier les ancres et phases, la couverture, les quotas, les révisions,
les exceptions d'hôte et la fermeture.
Pour T67, réutiliser ces commandes et comparer aussi les lignes
`volume observed`. Vérifier les jonctions, l'arrivée, le freinage,
les références refusées et la fermeture avec un reçu incertain.
Pour T68, cibler `:rgn-java-bindings:testNative` et
`:rgn-java-bindings:testBindingPackage` sur Windows et Linux x64. Vérifier
les imports du paquet et les versions des symboles Linux. Rejouer
`BindingPackageContract` en passant le binaire de l'autre plateforme
en troisième argument. Comparer les empreintes de l'autre paquet et
du build natif avant et après `:rgn-java-bindings:cleanBindingPackage`.
Pour le premier lot de T69, cibler `:rgn-java-bindings:testNative` avec
`-Prgn.testRegex=^rgn[.]java-` sur les deux plateformes, puis les
régressions `:rgn-java-bindings:testGroundJava` et `:rgn-java-bindings:testVolumeJava`.
Vérifier le blocage, la réouverture, les refus de révision et de
budget, et la panne de callback après adoption du snapshot.
Pour le raccord d'exécution T69, ajouter les cas
`rgn.navigation-session-native` et `rgn.navigation-session-authority`
du noyau. Dans le banc C, vérifier que la réparation conserve le
reçu et le grant d'exécution, puis observer le freinage et l'arrivée.
Pour T70, cibler `:rgn-java-bindings:testNative`, `:rgn-java-bindings:testGroundSessionJava`
et `:rgn-java-bindings:testBindingPackage` sur Windows et Linux x64 avec jextract
local. Le dernier rejoue aussi les régressions Ground et Volume depuis
le paquet. Vérifier les révisions, les arènes de snapshots et le refus
de fermeture lorsque le reçu d'une commande manque.
Pour T71, cibler les deux contrats C, `:rgn-java-bindings:testGroundSessionJava`,
`:rgn-java-bindings:testVolumeJava` et le paquet des deux plateformes. Vérifier
le trajet local, le blocage/réouverture, les refus, le classificateur
emprunté pendant la construction et le reçu en attente.
Pour T72, rejouer ces mêmes contrats avec les trois stratégies.
Vérifier les refus de stratégie et de sortie, la provenance des
IDs, le départ mobile exact et l'admission après changement.
Pour T73, rejouer ce périmètre et les cas du noyau
`^rgn[.]navigation-session-stop-(canonical|connector|refresh)$`
sur Windows et Linux x64. Dans Volume, vérifier la copie bornée
des actions, les refus après arrêt incertain ou périmé, puis la
reprise avec ou sans connecteur jusqu'à l'arrivée observée.
Pour T74, garder les contrats C, Java et paquet et cibler
`^rgn[.]navigation-session-(mobile-(native|original|identities|resources|authority|composition)|authority)$`
sur Windows et Linux x64. Dans Volume, vérifier l'adoption conjointe,
les refus sans adoption, le maintien du reçu et du grant d'exécution,
les validateurs retirés et l'engagement depuis l'état observé exact.
Depuis un même checkout Windows/WSL, exécuter les deux builds Gradle
Java l'un après l'autre. Ils partagent les sorties de compilation Java,
même si les arbres natifs et les paquets sont distincts.
Pour T75, garder les contrats C et Java Ground et Volume ainsi que le
paquet installé, et cibler
`^rgn[.]navigation-session-(native|native-dstar|native-original|mobile-native|mobile-original)$`.
Vérifier la plage dense réelle, son absence pour Volume et les refus de
quota. Rejouer `test_runner.py` puis le `run.py` Minecraft avec
`--check-contract --run-server` dans le banc isolé déjà autorisé.
Vérifier le blocage sur un tick et l'arrivée physique après réouverture.
Pour T76, rejouer le protocole de console et le même
`run.py --check-contract --run-server` sur Windows et Linux x64.
Le banc de ticks conserve la clé d'un effet non réglé et refuse une
révision périmée. Le serveur ferme le passage après 32 avances et
vérifie que le tick suivant confirme le stop avant la convergence
de la réparation bloquée. Les quatre parcours précédents doivent passer.
Pour T77, cibler `^rgn[.]navigation-session-stop-(canonical|connector|reopened|refresh)$`,
les contrats C et Java Ground/Volume et le paquet, puis le banc Paper
Windows et Linux. Vérifier les refus inter-révisions, la première phase
du connecteur, l'horloge monotone, les jonctions et le reçu d'arrivée.

T22b/P02 exerce la préparation Ground depuis un consommateur C et
depuis le JAR Java 25. Cibler `:rgn-java-bindings:testNative` et
`:rgn-java-bindings:testGroundJava` sous Windows et Linux x64, avec
`-Prgn.jextract=<installation locale>`. Les deux appels réutilisent
l'export du kernel. Exercer le format et le nommage de
`modules/rgn-java-bindings/src/main/cpp` et `src/test/c`.

T22a qualifie la frontière native Java dans le banc autonome
`modules/rgn-kernel/tests/bindings`. Lier son CMake à l'export
du kernel existant, exécuter son unique test CTest puis `run.py`
avec JDK 25, JDK 21 et jextract 25 locaux. Exercer Windows et
Linux x64. `--measure` ajoute les mesures unitaires et groupées.
Voir la [reproduction](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-binding-probe).

T21b/D111 exerce le voisin indépendant dans le parcours Volume.
Cibler `^rgn[.]studio-(volume-(external-|journeys$|edits$)|force-external-|settings$|coordinated-crossing$)`
sous Windows et Linux. Rejouer `external-passage`, `external-conflict`
et `external-loss` dans `rgn.studio-volume-sanitized`. Vérifier les
trois scènes dans la fenêtre Windows avec `--domain volume --neighbor`,
`--scenario forward` et des pas de simulation de 0,125 s.

T36a ajoute `external-detour` et `external-no-detour` au binaire Volume.
Cibler `^rgn[.]studio-(volume-(external-|journeys$|edits$)|force-external-|force-regional-(paired-frontier|paired-stop|course-residence)$|following-recovery-|settings$|help$)`.
Rejouer les deux nouveaux cas et `external-loss` sous ASan/UBSan avec
`rgn.studio-volume-sanitized`, puis `external-motion` avec le binaire de
forces instrumenté. Le scénario desktop borné sous Xvfb utilise
`--domain volume --neighbor detour --scenario forward --simulation-delta 0.125 --frames 64`.

T36b étend le même scope à `external-transition-detour` et
`external-detour-cancel`. Rejouer ces deux cas avec le binaire Volume
instrumenté, ainsi que `external-detour`, `external-loss` et le cas
`external-motion` du binaire de forces instrumenté. Sous Xvfb, vérifier
`--domain volume --neighbor transition-detour --scenario forward --simulation-delta 0.125 --frames 128`.

Pour T138, cibler `^rgn[.]studio-volume-external-(transition-detour|detour-cancel|detour|no-detour|loss|shifted-stop|shifted-stop-limits)$`
sous Windows et Linux. Rejouer `external-shifted-stop`,
`external-shifted-stop-limits`, `external-transition-detour` et
`external-loss` dans `rgn.studio-volume-sanitized` sous Linux.
Le cas limité reprend le nombre de crédits effectivement utilisés
avant la reprise. Le cas de perte coupe l'observation à l'heure
du premier refus et vérifie que l'autorité initiale reste engagée.

T21b/D109–D110 raccorde la preuve au départ, aux pas et à l'arrêt
du simulateur avec un voisin indépendant. Cibler
`^rgn[.]studio-(force-(external-|stopping$|maintenance$|capabilities$|validity$|resources$|mixed-interruption$)|coordinated-(crossing|interruption)$|volume-journeys$)`
sous Windows et Linux. Rejouer `external-motion`, `external-stopping`,
`external-limits` et `external-fallback` dans `rgn.studio-force-sanitized`. Réutiliser
les arbres et le SDK Linux configurés. Vérifier format et nommage.

T21b/D108 couvre la vérification d'une trajectoire physique face
aux observations d'un voisin indépendant. Cibler
`^rgn[.](avoidance-(trace|admission)-|navigation-avoidance-(journeys|epochs)$|coordination-group-(rotation|conflicts|resources|early-brake|brake-separation|mixed-conflict|mixed-coverage)$)`
sous Windows et Linux. Rejouer `avoidance-trace-motion`,
`avoidance-trace-epochs` et `avoidance-trace-resources` dans
`rgn.phase-policy-sanitized`. Vérifier le format et le nommage ciblé.

T21a/D104–D107 couvre le modèle CPU du parcours Volume coordonné,
la progression des recherches par tranche et la publication d'une
nouvelle scène depuis les poses observées. `crossing` couvre aussi
l'aller-retour. `interruption` couvre le refus en vol, le refus
d'une édition dangereuse, la publication au repos et la reprise.
Cibler `^rgn[.]studio-(coordinated-|settings$|volume-(journeys|edits)$|journey-(controls|clock)$|force-(stopping|mixed-interruption)$)`
sous Windows et Linux. Rejouer `crossing`, `blocked`, `interruption`,
`resources`, `planning` et `controls` dans `rgn.studio-coordinated-sanitized`.
`controls` qualifie la file de commandes, le rendu des données
dans le repère monde, la pause et l'édition à la frontière observée.
Exercer aussi la fenêtre Windows avec `--domain volume --coordination on`
et les scénarios `roundtrip` et `edit`.
Réutiliser les arbres Studio et vérifier le format et le nommage ciblé.

T20f/D103 couvre les inscriptions simultanées et l'intersection des branches.
Cibler `^rgn[.](coordination-permits-|coordination-(revoke-|protected-stop$|schedule-corridor$)|contingency-window-|kernel-build-contract$)`
sous Windows et Linux. Rejouer les quatre catégories dans
`rgn.coordination-permits-sanitized` et `contingency-window-execution`
dans `rgn.navigation-following-sanitized`. Vérifier le format et le nommage ciblé.

T20e/D102 couvre les frontières de bascule vérifiées sous un même permis.
Cibler `^rgn[.](contingency-|coordination-(revoke-|protected-stop|permit-receipt|schedule-corridor)|coordination-group-(early-brake|mixed-braking)$|kernel-build-contract$)`
et `^rgn[.]studio-force-(stopping|mixed-interruption)$` sous Windows et
Linux. Rejouer les cinq `contingency-window-*`, `contingency-execution`
et `coordination-revoke-receipts` dans `rgn.navigation-following-sanitized`.
Réutiliser les SDK installés, vérifier le format et le nommage ciblé.

T20d/D101 couvre les pas groupés avec freinage, maintien et continuation.
Cibler `^rgn[.](coordination-group-|coordination-(protected-stop|schedule-corridor)$|contingency-(execution|binding)$|kernel-build-contract$)`
et `^rgn[.]studio-force-(stopping|maintenance|mixed-interruption)$` sur Windows
et Linux. Rejouer les cinq `mixed-*`, `early-brake` et `deferred-stop`
dans `rgn.coordination-group-sanitized`, puis `contingency-execution`
dans `rgn.navigation-following-sanitized`. Réutiliser les SDK installés.

T20c/D100 couvre le retrait d'un permis offert ou engagé et le règlement
des reçus. Cibler `^rgn[.](coordination-(revoke-|permit|permit-receipt|protected-stop|crossing|schedule-corridor)|contingency-|corridor-|kernel-build-contract$)`
et `^rgn[.]studio-force-(stopping|mixed-interruption)$` sur Windows et Linux.
Rejouer les cinq `coordination-revoke-*`, `coordination-protected-stop` et
`contingency-execution` dans `rgn.navigation-following-sanitized`.
Réutiliser les SDK installés. Vérifier le format et le nommage ciblé.

T20b/D99 couvre le freinage et le maintien d'un groupe engagé.
Cibler `^rgn[.](coordination-group-|contingency-|coordination-(protected-stop|schedule-corridor)$|avoidance-admission-|kernel-build-contract$)`
et `^rgn[.]studio-force-(stopping|maintenance|resources|mixed-interruption)$`
sous Windows et Linux. Rejouer `early-brake`, `brake-refusals`,
`brake-separation`, `brake-epochs` et `brake-resources` dans
`rgn.coordination-group-sanitized` et `contingency-execution` et
`contingency-binding` dans `rgn.navigation-following-sanitized`.
Réutiliser les SDK installés et vérifier le format et le nommage ciblé.

T20a/D98 couvre la lecture du calendrier et les frontières de publication.
Cibler `^rgn[.](kernel-build-contract$|coordination-schedule-|corridor-|coordination-(permit|permit-receipt|receipts|epochs)$|coordination-group-(rotation|conflicts|receipts)$)`
sous Windows et Linux. Rejouer `schedule-corridor`, `schedule-replay-stale`,
`schedule-replay-receipts` et `schedule-replay-boundary` dans
`rgn.navigation-following-sanitized`. Réutiliser les SDK existants.

T20a/D97 couvre la sélection de créneaux sérialisés sous horizon et quota.
Cibler `^rgn[.](kernel-build-contract$|coordination-schedule-|corridor-|coordination-(permit|permit-receipt|receipts|epochs)$|coordination-group-(rotation|conflicts|receipts)$)`
sous Windows et Linux. Rejouer `schedule-corridor`, `schedule-refusals`,
`schedule-bounds` et `schedule-epochs` dans `rgn.navigation-following-sanitized`.
Réutiliser les SDK installés et leurs consommateurs.

T19e/D96 couvre le relais mixte et la couverture perdue à distance.
Cibler `^rgn[.](joined-movement-|native-regional-(distant-unavailable|moving-|routed-|far-)|regional-movement-handoff)`
sous Windows et Linux. Rejouer `regional-relay` et `regional-revoked`
dans `rgn.joined-movement-sanitized`, puis `distant-unavailable` dans
`rgn.native-regional-sanitized`. Les mesures de portée D95 restent la
référence pour le chargement natif à résolution fixe.

T29 compare deux parcours régionaux intercalés avec et sans détail
partagé. Reconstruire `rgn.native-regional-contracts` et sélectionner
`^rgn[.]native-regional-(shared-|moving-(ground|volume)$|routed-(ground|volume)$|resources$|distant-unavailable$)`.
Les catégories `shared-ground` et `shared-volume` affichent les crédits
et pics PMR. Rejouer ces deux catégories et `shared-refusals` avec
`rgn.native-regional-sanitized` sous Linux.

T19e/D95 mesure la portée régionale à résolution fixe et le transport
des ancres à grande translation. Cibler
`^rgn[.](native-regional-|joined-movement-(rotated|frame-errors)$)` sous
Windows et Linux. Rejouer `scale-ground`, `scale-volume`, `far-precision`
et `far-refused` dans `rgn.native-regional-sanitized`.
Pour une mesure isolée, appeler `rgn.native-regional-contracts profile
<ground|volume> <12|32|128>`. Le pilote écrit uniquement sur stdout. Les
budgets, le tableau de mesures et la capture bornée sont décrits dans
[D95](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#regional-route-scale).

Pour T63, reconstruire les cibles `rgn.long-distance-contracts`,
`rgn.native-regional-contracts` et `rgn.studio-force-regional`.
Sur les deux OS, cibler
`^rgn[.](long-distance-|native-regional-(scale-(ground|volume)|far-(precision|refused)|resources)$)`
et `^rgn[.]studio-force-regional-joint-course-(ground|volume|triple|quota|partial)$`.
Pour les répétitions hors profilage, lancer `rgn.long-distance-contracts
profile <ground|volume> 3` et lancer trois fois chacun des deux
`rgn.native-regional-contracts profile <ground|volume> 128` ainsi que
`rgn.studio-force-regional joint-course-triple`. Chronométrer ces trois
derniers cas autour du processus. Le corridor chronomètre ses phases
internes. Exécuter les mesures séquentiellement hors compilation.
Les [seuils et la capture optée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#reference-performance-thresholds)
sont propres à ces bancs.

T19d/D94 couvre le recalcul régional après un refus physique établi.
Cibler `^rgn[.](kernel-build-contract$|native-regional-|regional-movement-|joined-movement-)`
sous Windows et Linux. Rejouer `repair-ground`, `repair-volume`,
`repair-refusals` et `repair-revisions` dans `rgn.native-regional-sanitized`.
Réutiliser les arbres des SDK installés et leurs consommateurs.

T19d/D93 couvre la sélection abstraite des ports et leur raffinement natif.
Cibler `^rgn[.](kernel-build-contract$|native-regional-|regional-movement-|joined-movement-)`
sous Windows et Linux. Rejouer `routed-ground`, `routed-volume`,
`route-selection` et `route-refusals` dans `rgn.native-regional-sanitized`.
Comparer sur stdout le pic des résumés, la copie du chemin et le pic
physique sur 4 et 12 fenêtres. Réutiliser les SDK et consommateurs existants.

T19d/D92 couvre l'arrivée locale, seule ou après relais en mouvement.
Cibler `^rgn[.](kernel-build-contract$|native-regional-|regional-movement-|joined-movement-)`
sous Windows et Linux. Rejouer `local-ground`, `local-volume`,
`local-refusals` et `local-observation` dans `rgn.native-regional-sanitized`.
Réutiliser les SDK installés et leurs consommateurs.

T19c/D91 couvre les fenêtres natives relayées à vitesse non nulle.
Cibler `^rgn[.](native-regional-|regional-movement-|joined-movement-(regional|rotated)$)`
sous Windows et Linux. Rejouer `moving-ground`, `moving-volume`,
`moving-revoked` et `curved-collision` dans `rgn.native-regional-sanitized`.
Les cas de 4 et 12 fenêtres écrivent le travail, le pic PMR total et la
résidence régionale cumulée sur stdout. Les binaires réutilisent les arbres
configurés existants.

T19c/D90 couvre le relais régional en mouvement sous la même autorité.
Cibler `^rgn[.](kernel-build-contract$|regional-movement-|native-regional-|joined-movement-|execution-|sequence-|navigation-following-|navigation-(journeys|snapshot-admission|session-native|session-authority)$|coordination-(receipts|permit-receipt)$)`
sous Windows et Linux. Rejouer les huit catégories régionales dans
`rgn.regional-movement-sanitized`, `ground` et `volume` dans
`rgn.native-regional-sanitized`, `regional` dans
`rgn.joined-movement-sanitized` et `protocol`/`interruptions` dans
les binaires instrumentés d'exécution et de séquence. Réutiliser les SDK
installés et leurs consommateurs.

T19c/D89 couvre la rotation de fenêtres à partir de fournisseurs natifs.
Cibler `^rgn[.](native-regional-|regional-movement-|joined-movement-(regional|rotated)$|long-distance-)`
sous Windows et Linux. Rejouer `ground`, `volume`, `coverage` et `resources`
avec `rgn.native-regional-sanitized`. Les cas `ground` et `volume` écrivent
les crédits, les phases et les pics PMR sur stdout. Les tailles des régions
et leurs résolutions restent fixes entre les deux longueurs. La capture
CPU Ground optée est dans `build/gradle/validation/native-regional-rolling`.

T19c/D88 couvre le transfert régional, les reçus et le renouvellement de la
fenêtre au repos. Cibler
`^rgn[.](kernel-build-contract$|regional-movement-|joined-movement-|execution-|sequence-|navigation-following-|navigation-(journeys|snapshot-admission|session-native|session-authority)$|coordination-(receipts|permit-receipt)$)`
sous Windows et Linux. Rejouer les cinq catégories de
`rgn.regional-movement-sanitized`, `regional` dans
`rgn.joined-movement-sanitized` et `protocol`/ `interruptions` dans les deux
binaires instrumentés `rgn.execution-sanitized` et `rgn.sequence-sanitized`.
Le cas `rolling` écrit le travail et le pic PMR sur stdout. Réutiliser les
consommateurs des deux SDK existants.

T19c/D87 couvre la possession d'une fenêtre régionale et la préparation du raccord.
Cibler `^rgn[.](kernel-build-contract$|regional-movement-|joined-movement-|navigation-(journeys|snapshot-admission)$)`
sous Windows et Linux. Rejouer `passage`, `coverage`, `revisions` et `resources`
avec `rgn.regional-movement-sanitized`, puis `regional` avec
`rgn.joined-movement-sanitized`. Réutiliser les SDK installés et leurs
consommateurs pour la nouvelle API publique.

T19b/D86 indexe les propositions Ground. Cibler
`^rgn[.](ground-proposal-|ground-levels-|long-distance-|movement-graph-(ground|repair|resources|validity)$|navigation-session-(native|native-dstar|native-original|mobile-native|mobile-original)$|joined-movement-(journey|rotated)$|navigation-(journeys|repaired-preparation)$)`.
Sous Linux, rejouer `parity`, `boundaries`, `resources` et `revisions` avec
`rgn.ground-proposal-sanitized`, `ground` avec `rgn.long-distance-sanitized`
et `ground`/`repair` avec `rgn.movement-graph-sanitized`. Comparer les compteurs
du pilote D85 par provider et par portée, avec trois répétitions par timing.
Les captures optées D86 résident dans `build/gradle/validation/long-distance-index`.

Pour T65, construire `rgn.ground-proposal-contracts`, `rgn.journey-contracts`,
`rgn.ground-levels-contracts` et `rgn.long-distance-contracts`, puis cibler
`^rgn[.](ground-proposal-|ground-levels-|long-distance-|journey-composition$)`.
Dans Studio, construire `rgn.studio-force-regional` et cibler
`^rgn[.]studio-force-regional-(passage-|course-|joint-course-|joint-brake-|partial-brake-course$|ground-course-|native-details$|course-locality$|course-index-quota$|closure-|external-course$|availability-|rolling-detail-|handoff-detail-quota$|bound-regional-group$)`.
Sous Linux, rejouer `shared`, `boundaries`, `resources` et `revisions`
dans `rgn.ground-proposal-sanitized`. Rejouer `joint-course-scale-ground`,
`ground-course-residence`, `rolling-detail-ground` et
`joint-course-scale-volume` dans `rgn.studio-force_regional-sanitized`.

T19a/D85 couvre le banc de longue distance à portes alternées.
Cibler `^rgn[.](long-distance-|ground-levels-(frame|relief)$|volume-movement-(routes|validity)$|navigation-(journeys|snapshot-admission)$)`
sur Windows et Linux. Rejouer `ground`, `volume`, `coverage` et `resources`
dans `rgn.long-distance-sanitized`. Le pilote `rgn.long-distance-contracts
profile <ground|volume> <2..5>` ajoute le cas 512 et écrit ses compteurs et
timings sur stdout. Les cartes sont générées en mémoire. Les captures optées
de référence résident dans `build/gradle/validation/long-distance-baseline`.

T18h/D84 couvre la reprise Studio à partir d'un maintien observé en vol.
Cibler `^rgn[.]studio-(resume-|mixed-|settings$|force-mixed-|journey-(journeys|controls)$|volume-(journeys|interruption)$|edit-publication$)`
sur Windows et Linux. Rejouer `resume-flight`, `resume-entry`,
`resume-refusals`, `resume-publication` et `mixed-journeys` dans
`rgn.studio-journey-sanitized`. Exécuter le scénario Windows `--domain mixed
--scenario resume` et le pilote `journey_desktop.py --domain mixed --case resumed`.

T18g/D83 couvre la recherche et l'exécution Studio à partir de Ground et Volume.
Cibler `^rgn[.]studio-(mixed-|settings$|force-mixed-|journey-(journeys|controls|profiles)$|volume-(geometry|journeys|interruption)$|edit-(admission|publication)$)`
sur Windows et Linux. Rejouer `mixed-journeys`, `mixed-refusals` et
`mixed-publication` dans `rgn.studio-journey-sanitized`, ainsi que `journeys`
dans ce binaire et dans `rgn.studio-volume-sanitized`.
Sous Windows, utiliser `journey_desktop.py --domain mixed` avec un répertoire
de sortie borné et les scénarios avant, retour, arrêt et édition choisis.

T18g/D82 couvre le régime mixte dans l'hôte physique Studio. Cibler
`^rgn[.]studio-(force-|journey-(journeys|controls)$|volume-(journeys|interruption)$|edit-admission$)`
sur Windows et Linux. Sous ASan/UBSan, rejouer `mixed-journey`,
`mixed-interruption` et `mixed-refusals` dans `rgn.studio-force-sanitized`,
`journeys` dans `rgn.studio-journey-sanitized` et `interruption` dans
`rgn.studio-volume-sanitized`. La qualification D82 porte la séquence
physique et ses refus. Le raccord des providers et la fenêtre restent T18g.

T18f/D81 couvre le transport cardinal du raccord Ground–Volume. Cibler
`^rgn[.](joined-movement-|ground-(generation|precision)$|ground-levels-(frame|relief)$|planar-movement-(route|frame|plane)$|navigation-snapshot-admission$)`
sur Windows et Linux. Rejouer `rotated`, `axes`, `frame-errors`, `frame`
et `revisions` dans `rgn.joined-movement-sanitized`. Vérifier format, nommage
et consommateurs des deux SDK installés. Le test `rotated` utilise des
origines et axes différents et refuse aussi le passage bloqué dans le monde.

T60 étend le raccord à une rotation non cardinale. Construire les cibles
`rgn.joined-movement-contracts`, `rgn.regional-movement-contracts`,
`rgn.native-regional-contracts`, `rgn.ground-levels-contracts` et
`rgn.volume-movement-contracts`. Cibler
`^rgn[.](joined-movement-|regional-movement-|native-regional-|ground-levels-frame$|volume-movement-(routes|validity)$)`.
Rejouer `noncardinal`, `noncardinal-errors`, `regional-noncardinal`,
`rotated`, `frame-errors` et `regional-relay` avec
`rgn.joined-movement-sanitized`. Réutiliser les deux préfixes SDK
et exécuter leurs consommateurs. Dans Studio, cibler
`^rgn[.]studio-(force-regional-|force-mixed-|journey-journeys$)`.

T61 ajoute `yaw-sweep-ground`, `yaw-sweep-volume`, `yaw-execution-ground`,
`yaw-execution-volume` et `yaw-execution-refusals` à `rgn.studio-force`.
Construire aussi `rgn.studio-force-regional` et cibler `^rgn[.]studio-force-`.
Rejouer les cinq cas T61, `compound-body` et `mixed-journey` avec
`rgn.studio-force-sanitized` sous Linux.
Reconstruire les cibles noyau `rgn.movement-contracts`,
`rgn.journey-contracts`, `rgn.catalogue-contracts`, `rgn.profile-contracts`,
`rgn.volume-movement-contracts` et `rgn.execution-contracts` et cibler
`^rgn[.](movement-physical|journey-composition|catalogue-integration|profile-integration|volume-movement-routes|execution-journeys)$`
pour vérifier les liens directs du monde de boîtes.

Pour T62, construire `rgn.studio-yaw-journey`, `rgn.studio-force`,
`rgn.studio-journey`, `rgn.studio-volume` et `rgn.studio`, puis cibler
`^rgn[.]studio-(yaw-journey-|force-yaw-|journey-|edit-|volume-|help$)`.
Sous Linux, rejouer `ground`, `volume`, `refusals`, `studio` et
`publication` avec `rgn.studio-yaw_journey-sanitized`. Ces cas couvrent
les variantes, la jonction, les quotas, la révision, la composition
`SceneJourney`, le cap transmis au rendu et la publication au repos.

T18e/D80 couvre le parcours physique dans un plan et le choix de passage
selon l'empreinte. Cibler
`^rgn[.](planar-movement-|ground-(generation|parameters)$|ground-levels-(relief|frame)$|joined-movement-(journey|frame)$|navigation-(journeys|snapshot-admission)$)`
sur Windows et Linux. Rejouer `route`, `dimensions`, `plane`, `frame`
et `resources` dans `rgn.planar-movement-sanitized`. Vérifier format et nommage
du corpus. L'essai passe par la construction Ground et l'autorité communes.

T18d/D79 couvre la composition physique Ground–Volume par liens explicites.
Cibler `^rgn[.](joined-movement-|ground-levels-|volume-movement-(routes|validity)$|navigation-(journeys|snapshot-admission)$)`
sur Windows et Linux. Rejouer `journey`, `frame`, `refusals`, `revisions`
et `resources` dans `rgn.joined-movement-sanitized`. La fixture du noyau
intègre le mouvement indépendamment de Studio et du modèle de prédiction.
Mettre à jour les deux SDK existants et vérifier leurs consommateurs pour le
nouveau header public et ses symboles. Vérifier format et nommage ciblés.

T18c/D77–D78 couvre les paliers superposés, les transferts physiques,
le relief, le repère cardinal et les ressources. Cibler
`^rgn[.](ground-levels-|ground-(generation|parameters|precision)$|movement-graph-ground$|navigation-journeys$)`
sur Windows et Linux. Rejouer `separation`, `transfer`, `frame`, `resources`
et `relief` dans `rgn.ground-levels-sanitized`. Le corpus utilise le builder Ground
natif et des observations intégrées indépendantes des échantillons du modèle.

T18b/D76 couvre la forme composée canonique de scène, le changement de
trajet et l'admission d'une édition. Cibler les binaires Studio `preview`,
`journey`, `volume`, `following`, `smoothing` et `force`.
Portée CTest Windows/Linux :
`^rgn[.]studio-(preview-(geometry|precision|admission|resources|compound-body)$|journey-(journeys|controls|compound-body)$|volume-|edit-|following-(journeys|edits)$|smoothing-(journeys|edits)$|force-(compound-body|resources)$)`.
Instrumenter les deux parcours `compound-body` dans `journey-sanitized`
et `volume-sanitized`, puis `edit-admission` et `edit-resources` dans
`journey-sanitized`. Rejouer `compound-body` dans `force-sanitized`.
La fenêtre Volume utilise la forme composée du catalogue. Une capture
Windows bornée via `journey_desktop.py --domain volume --case forward`
vérifie le même exécutable avec arrivée observée.
Pour les bornes partagées, rejouer les cinq régressions directes du noyau
`^rgn[.](movement-(physical|numerics)$|navigation-journeys$|volume-movement-(routes|validity)$)`.

T18b/D75 couvre le balayage partagé du corps à plusieurs boîtes dans l'hôte.
Studio Windows/Linux : `^rgn[.]studio-(force-|journey-journeys$|volume-(geometry|journeys|interruption)$|edit-admission$)`.
Sous ASan/UBSan, rejouer `compound-body`, `stopping`, `maintenance` et
`resources` dans `rgn.studio-force-sanitized`.
Régressions directes des fixtures du noyau :
`^rgn[.](movement-(physical|resources)$|navigation-journeys$|volume-movement-(routes|validity)$|profile-integration$|neighbor-(geometry|composition)$|journey-(composition|validity)$|execution-journeys$|movement-graph-(ground|volume)$|navigation-session-mobile-native$)`.
Le nouveau test compare préparation et trajectoire de force indépendante,
avec forme décalée, vide entre formes, proximité ambiguë et quotas.

T18a/D73–D74 couvre les corps composés en translation et en rotation. Cibler
`^rgn[.](compound-body-|navigation-(journeys|selection|snapshot-admission)$)`
sur Windows et Linux. Rejouer les cinq catégories `ground`, `volume`,
`constraints`, `revisions-quotas` et `rotation` dans `rgn.compound-body-sanitized`.
Vérifier format et nommage de l'unité ajoutée. Le corpus fixe la topologie
pour isoler les contraintes physiques. Les parcours natifs existants
restent une régression distincte.

T24j couvre le [steering local dans l'hôte de forces](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#local-force-steering).
Cibler `^rgn[.]studio-(force-|volume-(external-|journeys$)|following-(journeys|authority)$|coordinated-(crossing|interruption)$)`
et `^rgn[.]steering-execution-` côté noyau. Rejouer `local-ground`,
`local-volume`, `local-fallback`, `local-revoked` et
`local-brake-refusal` dans `rgn.studio-force-sanitized`.

T24i couvre l'[enchaînement de phases locales](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#local-steering-continuation).
Cibler `^rgn[.](steering-execution-|execution-|oriented-following-|coordination-permits-|navigation-(avoidance|following)-|joined-movement-regional|regional-movement-(handoff|rolling))`.
Rejouer les cinq catégories `continuation-*` dans
`rgn.steering-execution-sanitized`. Vérifier la direction après
transition, le même propriétaire et la clôture de chaque permis.

T24h couvre l'[évitement sous limite d'accélération](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#reachable-avoidance).
Cibler `^rgn[.](velocity-projection-|orca-|steering-execution-|oriented-following-|path-following-|navigation-(following|avoidance)-)`.
Rejouer `reachable-geometry` et `reachable-refusals` dans
`rgn.velocity-projection-sanitized`, puis `reachable-ground`,
`reachable-volume` et `reachable-endpoint` dans
`rgn.steering-execution-sanitized`.

T24g couvre l'[évitement dans le plan de locomotion](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#planar-avoidance).
Cibler `^rgn[.](velocity-projection-|orca-|steering-execution-|oriented-following-|path-following-|navigation-(following|avoidance)-)`.
Rejouer `planar-geometry` et `planar-refusals` dans
`rgn.velocity-projection-sanitized`, `planar-avoidance` et
`planar-endpoint` dans `rgn.steering-execution-sanitized`,
puis `adaptive-avoidance-planar` dans `rgn.oriented-following-sanitized`.

T24f couvre l'[approche directe avec évitement](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#direct-steering-avoidance).
Cibler `^rgn[.](steering-(axes|execution)-|oriented-following-|path-following-|navigation-(configuration|following|avoidance)-|coordination-permits-)`.
Rejouer les cinq catégories `direct-avoidance-*` dans
`rgn.steering-execution-sanitized` et `linear-base` dans
`rgn.steering-axes-sanitized`. Vérifier le déplacement d'un acteur
indépendant, l'admission continue, les quotas et l'échange du permis.

T24e couvre le [maintien de pose relative](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#relative-pose-steering).
Cibler `^rgn[.](steering-(target|realization|range|axes|execution)-|oriented-following-)`.
Rejouer `relative-pose` et `relative-pose-validity` dans
`rgn.steering-axes-sanitized`, puis `relative-pose-ground`,
`relative-pose-volume` et `relative-pose-refusals` dans
`rgn.steering-execution-sanitized`. Vérifier le mouvement observé,
le refus du roulis au sol et le contact pendant la rotation en volume.

T24d couvre la [cible de steering dans un repère mobile](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#moving-frame-steering-target).
Cibler `^rgn[.](steering-(target|realization|range|axes)-|oriented-following-)`.
Rejouer `offset-frame` et `offset-validity` dans
`rgn.steering-target-sanitized`, puis `offset-ground` et
`offset-volume` dans `rgn.steering-realization-sanitized`.

T24c couvre le [suivi orienté avec évitement](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#oriented-following-avoidance). Cibler
`^rgn[.](oriented-following-|steering-execution-|path-following-|navigation-(following|avoidance)-|coordination-(crossing|geometry|receipts|epochs|resources|permit|permit-receipt|protected-stop)$)`.
Rejouer les quatre cas `adaptive-avoidance-*` sous ASan/UBSan.
Vérifier l'effet d'un voisin indépendant, la couverture du corps
tournant, la couverture du voisinage et le reçu avec permis.

T24b couvre le [suivi adaptatif avec regard indépendant](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#adaptive-independent-facing).
Cibler `^rgn[.](oriented-following-|steering-(axes|execution)-|path-following-|navigation-(following|avoidance)-)`.
Rejouer `adaptive-facing-plan`, `adaptive-facing-session` et
`adaptive-facing-refusals` sous ASan/UBSan. Le corpus vérifie les
poids explicites, la jonction contrôlée et l'autorité observée.

T24a couvre la [cible de regard indépendante](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#independent-facing-orbit).
Cibler `^rgn[.](oriented-following-|steering-(axes|execution)-|path-following-)`.
Rejouer les cinq catégories `independent-*` sous ASan/UBSan.
Le corpus compare la trajectoire linéaire en cible commune et indépendante.

T16j/D72 couvre la visée sur un déplacement prévu. Cibler
`rgn.steering-axes-`, `rgn.steering-execution-` et `rgn.oriented-following-`.
Rejouer les deux cas de registre et les trois cas physiques
`look-ahead-*` sous ASan/UBSan. Vérifier format, nommage et SDK installé.

T16j/D71 couvre la visée selon la vitesse observée. Cibler
`rgn.steering-axes-`, `rgn.steering-execution-` et `rgn.oriented-following-`.
Rejouer les deux cas `velocity-*` du registre et les trois cas physiques
sous ASan/UBSan. Vérifier format, nommage et SDK installé.

T16i/D70 couvre le profil orienté et son admission par Plan/Session.
Cibler `rgn.oriented-following-`, `rgn.path-following-`,
`rgn.steering-execution-` et `rgn.navigation-(following|avoidance)-`.
Rejouer les cinq cas `owner-*` sous ASan/UBSan. Vérifier le
format, le nommage ciblé et les consommateurs CMake installés.

T16h/D69 vérifie le suivi orienté du builder sur un arc. Cibler
`rgn.oriented-following-`, `rgn.steering-execution-`, `rgn.path-following-`,
`rgn.phase-policy-` et `rgn.navigation-(following|avoidance)-`.
Rejouer les cinq cas d'arc sous ASan/UBSan et vérifier le SDK installé.

T16h/D68 couvre le raccord orienté à l'admission de jonctions du guide.
Cibler `rgn.steering-execution-`, `rgn.phase-policy-`,
`rgn.sequence-`, `rgn.execution-`, `rgn.path-following-` et
`rgn.navigation-(following|avoidance)-`. Rejouer les cinq cas
`guided-*` sous ASan/UBSan et vérifier les consommateurs du SDK.

T16g/D67 couvre la préparation orientée et le raccord à l'autorité.
Exécuter les cinq `rgn.steering-execution-` et les régressions directes
`rgn.steering-axes-`, `rgn.steering-realization-`, `rgn.execution-` et
`rgn.path-following-` dans les arbres configurés. Rejouer les cinq
nouveaux cas sous ASan/UBSan. Vérifier le format, le nommage ciblé et
les consommateurs CMake du SDK installé.

T16g/D66 couvre les préférences de distance, tangente et cap.
Cibler `rgn.steering-` et les régressions directes `rgn.path-following-`
et `rgn.navigation-(following|avoidance)-`. Rejouer les axes et le steering
de base/cible/range sous ASan/UBSan. Vérifier les consommateurs CMake
installés, le format et le nommage des unités touchées dans les arbres
existants.

T17c/D65 couvre l'abandon d'un départ et la fin d'une phase de groupe
après demande d'arrêt. Cibler `rgn.coordination-group-` et les régressions
de coordination, contingence, suivi, politique de phase et exécution.
Rejouer le groupe et le pilote de suivi sous ASan/UBSan, ainsi que les
cinq contrats `rgn.studio-force-` sur les deux OS. Vérifier le format
et le nommage des unités touchées dans les arbres existants.

T17c/D64 couvre l'adoption de phases et les pas synchronisés sur l'hôte
de forces. Cibler `rgn.coordination-group-`, les régressions de suivi,
d'exécution et d'évitement, puis les cinq contrats `rgn.studio-force-`.
Rejouer le groupe et le pilote de suivi sous ASan/UBSan. Vérifier
les consommateurs du SDK installé, le format et le nommage des unités
touchées. Réutiliser les arbres configurés.

T17c/D63 couvre l'échange physique dans un goulet avec ou sans refuge.
Cibler `rgn.corridor-` et les régressions de coordination, contingence et
suivi du même pilote. Rejouer cette portée sous ASan/UBSan. Le profil
opté `rgn.navigation-following-contracts profile-corridor 256` couvre les
échanges sur support et en volume. Réutiliser les arbres existants,
vérifier le format et le nommage de l'unité de test.

T17c/D62 couvre le freinage à une frontière d'horloge et le maintien à
l'arrêt. Cibler `rgn.contingency-` avec les régressions de coordination,
suivi, exécution et admission continue. Rejouer le pilote de suivi sous
ASan/UBSan, les cinq contrats directs `rgn.studio-force-` et les consommateurs
CMake installés. Réutiliser les arbres Windows/Linux et vérifier le format
et le nommage ciblé.

T17c/D61 : permis avant effet, reçu corrélé et arrêt différé sous dépendance.
Cibler `rgn.coordination-(permit|permit-receipt|protected-stop)`, les
régressions D60 et les suites directes de suivi, de politique de phase,
d'exécution et de projection/évitement. Rejouer le binaire de suivi sous
ASan/UBSan et vérifier le package installé sur les deux OS. Utiliser les
arbres existants et vérifier le format et le nommage des unités touchées.

T17c/D60 : engagement extrait d'un reçu et admission ordonnée de deux corps.
Cinq catégories `rgn.coordination-`, régressions directes de suivi,
évitation, phase et exécution sur Windows/Linux. Instrumenter le pilote de
coordination et suivi sous ASan/UBSan. Vérifier le package installé dans les
préfixes existants, le format et le nommage des unités touchées.
Profil opté `rgn.navigation-following-contracts profile-coordination 512`
sur les deux croisements et leurs contrôles sans engagement, avec capture bornée.

T17b/D59 : activation par profils, entrée de snapshot publique et raccord
ORCA au suivi. Cinq catégories `rgn.navigation-avoidance-` et régressions
directes suivi/phase/évitement/exécution sur Windows et Linux. Pilote
navigation-following et ORCA instrumentés sous Linux. Vérifier installation
et consommateur CMake dans les préfixes existants, format et nommage ciblés.

T17b/D58 : vérifier la trajectoire préparée contre les occupations du voisinage
dans la préparation de phase. Cinq catégories D58, régressions directes
`rgn.phase-policy-`, `rgn.path-following-`, `rgn.orca-`,
`rgn.velocity-projection-` et `rgn.execution-` sur Windows/Linux.
Instrumentation ASan/UBSan Linux du
pilote D58 et des régressions phase-policy. Ciblage CMake dans les arbres
existants, format/nommage des unités touchées, preuves bornées.
Profil optionnel `rgn.phase-policy-contracts profile-avoidance 4096` des deux
scènes D58. Capture CPU bornée et contrôles du pilote dans son scope.

T17b/D57 : composition ORCA sur NeighborSource. Cinq catégories ciblées
`rgn.orca-population-` (coverage, external, reciprocal, validity, resources)
sur Windows/Linux et ASan/UBSan. Rejouer les cinq catégories D56 et D55 dans
les mêmes configurations pour la borne de norme partagée et le terme
d'incertitude. Oracles de portée et de séparation indépendants. Format et
nommage des unités touchées. Arbres CMake existants, sorties bornées.

T17b/D56 : construction numérique ORCA d'une paire dans algorithms/orca.cpp,
consommation du projecteur D55 et d'un voisinage dans le pilote. Nouveau calcul
privé seulement : cinq `rgn.orca-` geometry/reciprocity/projection/validity/resources
Windows/Linux et mêmes cinq sous ASan/UBSan Linux. Oracles de support et collision
linéaire. La borne du produit scalaire D55 est partagée avec D56 et conserve
son calcul : rejouer les cinq catégories de projection sur les mêmes cibles.
Aucune API publique modifiée. Formatter/naming ciblé, sorties de preuves optées
bornées. La validation concerne les contrats numériques privés.

T17b/D55 : backend privé velocity_projection, nouveau calcul seulement. Cible
`rgn.velocity-projection-contracts`, cinq catégories geometry/dimensions/optimality/
validity/resources Windows/Linux ; mêmes cinq sous ASan/UBSan Linux. Pas de campagne
solveurs/Studio/providers ni installation SDK (aucune API publique changée).
Oracle indépendant par ensembles actifs, ressources et ordres ; formatter et
naming des seules sources nouvelles. T17b/ORCA et raccord physique restent ouverts.
Dernier ajout limité à resources : tailles 8/64/1024 sur plans redondants,
compteur d'allocations et même budget partagé. Rebuild des deux exécutables puis
rejouer resources seulement Windows/Linux et sous instrumentation Linux ; les
quatre autres catégories déjà passées restent inchangées.
Dernière correction du vérificateur : borner inférieurement la somme vitesse+
tolérance avant son carré pour ne pas élargir une permission par arrondi. Rejouer
les cinq projection Windows/Linux et les cinq instrumentés Linux après ce delta
numérique ; aucune autre famille touchée.

T17a.1/D54 : séparation des implémentations sous algorithms/ et helpers sous
detail/ ; classement A*/Dijkstra par fonction native immutable dans le même owner.
Construire seulement search/incremental/original-D*/D*Lite, steering/targets/range,
smoothing, neighbor et package. Scope CTest explicite de ces familles sur les
deux OS ; mêmes familles instrumentées Linux (hors package), pas de campagne
navigation/Studio graphique ou de tous les providers. Installer dans les SDK
existants, consommateur installé puis relink desktop Windows/help. Formatter ;
clang-tidy des fichiers déplacés/nouveaux et contrôle structurel des chemins,
includes et source lists. Relever toute variation de controlBytes/quotas.

T17a/D53 : déplacement inchangé de Aabb::overlaps en header après profil CPU.
Dans l'arbre Linux existant, mesurer les 54 lignes du pilote neighbor en
RelWithDebInfo AVANT le changement, puis mêmes lignes APRÈS, plus le profil dense
isolé et ses FlameGraph. Tester geometry/neighbor/Volume (5 catégories chacun)
et package, Windows/Linux ; Linux mêmes neighbor/Volume instrumentés. Installer
dans les SDK existants et vérifier consommateurs ; Studio preview (5) et Volume
(5), consommateurs directs des recouvrements, desktop Windows rebuild/help.
Restaurer Debug et reconstruire les seules cibles testées avant fin du lot.
Formatage et naming limités aux deux sources modifiées ; pas de campagne solveurs.

D52/nommage : analyse des déclarations C++ propres à RGN kernel/Studio avec
`tools/check_cpp_naming.py`, bases Linux et desktop Windows, couverture unifiée
explicite et cas de contrôle valides/invalides. Aucun test d'algorithme général.
Rebuild du kernel, quatre navigation-configuration, cinq profils, quatre Ground + package
sur les deux OS ; Studio desktop Windows/help et journey CPU sur les deux OS
(contrat de contrôle renommé). Formatter write/check. Protéger les références,
upstreams, clés persistées et l'édition utilisateur de steering.

T17a/D51 : ajout de `rgn.neighbor-contracts profile <leaf> <queries> <credits>`.
Construire seulement neighbor, vérifier ses cinq catégories Windows/Linux et
le refus des arguments/grants de ce pilote. Collecter perf hors oracle/tri de
boucle avec plafonds explicites. Linux : comparer Debug/RelWithDebInfo dans
l'arbre existant, cinq neighbor dans chaque configuration ; restaurer Debug et
reconstruire neighbor. Pas d'installation du SDK optimisé ni campagne de solveurs.

T17a/D49–50 : cinq catégories `rgn.neighbor-` data/geometry/ownership/composition/
resources. Nouveau service uniquement ; régressions directes du déplacement de
MovementObservation : cinq sequence et package, soit onze CTests par OS.
Scope `^rgn\.(neighbor-|sequence-|kernel-build-contract$)` ; mêmes dix catégories
hors package sous ASan/UBSan Linux. Installer dans les SDK existants et vérifier
les consommateurs installés. Pas de campagne steering/solveurs/Studio ; le
consommateur de tests réutilise les observations de l'hôte physique sans annoncer
un évitement. Comparaisons d'index bornées sur corpus identiques, sorties optées.
Mode explicite `rgn.neighbor-contracts measure` : 256/2048/8192 corps, trois
corpus, 32 requêtes et trois répétitions, feuilles 8 contre feuille unique ;
oracles complets hors chronométrage. Rebuild de cette seule cible après ajout
du pilote de mesure ; sortie stdout plafonnée à 64 Kio par le pilote opté.
Dernier ajout au consommateur : deux lecteurs asynchrones avec budgets/buffers
distincts dans composition ; rejouer seulement les cinq neighbor sur les deux
OS et sous instrumentation, puis le mode measure sur les deux OS.
Dernière correction du corpus : les variantes niveaux/volume utilisaient encore
les mêmes coordonnées ; niveaux espacés explicitement séparés du volume. Rejouer
seulement neighbor geometry Windows/Linux et ASan/UBSan après ce delta de tests.

T16f/D47 : cinq catégories `rgn.steering-range-` geometry/dynamics/configuration/
validity/resources. Étendre le consommateur physique existant (range/band,
Ground/Volume et plusieurs pas), mêmes cinq catégories steering-realization.
Régressions directes : steering/steering-target/path-following/navigation-following,
quatre navigation-configuration et package, soit 35 CTests par OS. Scope :
`^rgn\.(steering-|path-following-|navigation-following-|navigation-configuration($|-)|kernel-build-contract$)`.
ASan/UBSan Linux : cinq range, cinq steering, cinq steering-target, cinq
steering-realization et cinq path-following. Reconstruire seulement ces cibles,
installer dans les SDK existants et vérifier les consommateurs installés.
Header public changé : modèle Studio reconstruit/five following CPU sur les
deux OS, desktop Windows reconstruit/help ; pas de campagne graphique/incrémentale.
Captures range/band optées bornées et figures inspectées ; les anciens solveurs
et providers n'ont pas de nouvelle campagne par défaut.
Dernier delta limité à la garde numérique range/band : après le rouge subnormal,
rejouer seulement les dix range/steering-realization et package (11 par OS),
les dix instrumentés Linux correspondants ; actualiser SDK/consommateurs et
relink Studio/help Windows. Les quinze autres catégories instrumentées et les
régressions CPU Studio déjà passées ne sont pas relancées sans nouveau delta.
Propagation des deux nouveaux statuts : étendre seulement path-following selection
et rejouer cette catégorie sur les deux OS et sous instrumentation Linux.

T16e.2/D44–45 : nouveau consommateur `rgn.steering-realization-contracts`, cinq
catégories realization/composition/refusals/authority/resources. Construire cette
cible et jouer seulement `^rgn[.]steering-realization-` sur Windows/Linux ; Linux
mêmes cinq catégories instrumentées. Les algorithmes/owners restent inchangés :
pas de nouvelle campagne solveurs/Studio/SDK. Si un défaut runtime est corrigé,
élargir seulement à ses régressions directes. Traces optées des huit scènes,
plafond de lignes explicite, comparaison des sorties entre OS, figures inspectées.

T16e/D42 : `rgn.steering-target-contracts` couvre configuration/geometry/
composition/validity/resources. Régressions directes : les cinq steering,
cinq path-following, cinq navigation-following, configuration navigation et
ses trois variantes incrémentales, package/consommateur installé. Scope
`^rgn\.(steering-|path-following-|navigation-following-|navigation-configuration($|-)|kernel-build-contract$)`.
Windows/Linux ; Linux ajoute cinq steering-target et cinq steering instrumentés.
API/paramètres changés : reconstruire modèle Studio et desktop/help Windows,
modèle Linux avec cinq following (les modes Studio restent les trois existants).
Pas de campagne solveurs/providers ou relance de profilage du lot précédent
sans modification de charge à comparer. Réutiliser arbres/SDK/consommateurs.

T16/D41 : UI = build/help desktop Windows et clics des seuls contrôles de suivi
affectés à la largeur par défaut. Pilote profile = construire following sur
Windows/Linux, cinq catégories existantes + profil unitaire Ground/Volume et
refus des arguments invalides ; Linux cinq following instrumentées. Pas de
campagne kernel ou recopie SDK. Profilage Linux Debug opté : trois répétitions
non instrumentées/domaine, capture cpu-clock bornée et flamme inspectée, pas de
comparaison de gain avec d'anciens corpus ou d'affirmation de RSS depuis PMR.

T16/D40 freinage à durée sous-résolution : preuve rouge maintenance du ForceHost
avant modification, puis cinq `rgn.studio-force-*`, cinq following et cinq Volume
par OS (en-tête hôte partagé). Instrumentation Linux : cinq force et cinq
following. Recompiler aussi desktop Windows ; rejouer ses scénarios suivi.
Pas de changement kernel/ABI, donc pas de campagne solveurs ou réinstallation SDK.

T16d.4 activation desktop : seul parseur/settings, composition main et rapport
ScenarioDriver changent. Construire `rgn.studio-settings` sur Windows/Linux,
exécuter `^rgn[.]studio-settings$` ; construire desktop Windows et exécuter
`^rgn[.]studio-help$`. Scénarios graphiques explicites Ground/Volume avec suivi,
retour/interruption/édition, et contrôles absence/off de la surcharge. Pas de
nouvelle campagne des modèles/solveurs inchangés. Captures/profils et inspection
du formulaire restent une qualification distincte à réaliser dans ce lot.

Formatage C++ seul : `python tools/format_cpp.py --check` et second passage
idempotent, sans caractères non blancs modifiés. Recompiler kernel/package et
modèle Studio sur les deux OS, desktop/help Windows ; pas de campagne des
solveurs. Sources tierces/références/intégrations/templates/sorties exclues.
Le contrôle de caractères ne constitue pas une preuve sémantique générale.

Diagnostic targetChanged : reconstruire phase-policy/path-following/package ;
onze CTests par OS, plus les cinq phase-policy instrumentés Linux. Le nouveau
contrôle composition doit échouer avant le correctif d'alias, puis passer.
Ne pas réexécuter les solveurs ni qualifier Studio depuis ce seul scope.

T16d.4 modèle Studio du suivi : `rgn.studio-following` couvre cinq catégories
journeys/permissions/authority/edits/resources ; reconstruire aussi
`rgn.studio-journey`, `rgn.studio-volume`, `rgn.studio-smoothing`,
`rgn.studio-settings`. Scope `^rgn\.studio-(following-|journey-|edit-|volume-|smoothing-|settings$)` :
26 CTests par OS. Linux ajoute les cinq catégories following instrumentées ;
elles instrumentent le modèle Studio, le kernel installé a sa qualification
native séparée. Pas de nouvelle campagne des solveurs/providers inchangés.
Rendu/formulaire/scénarios desktop et FlameGraph seront qualifiés après le
raccord du modèle, dans ce même lot. Réutiliser les SDK et arbres configurés.

Rangement incrémental T16/D34 : cibles `rgn.incremental-contracts`,
`rgn.dstar-lite-contracts`, `rgn.navigation-session-contracts`,
`rgn.navigation-contracts`, `rgn.movement-graph-contracts`,
`rgn.search-contracts`, `rgn.kernel-build-contract`. Cinq catégories LPA*,
cinq D* Lite, cinq D* original, treize session haut niveau, navigation
repaired-preparation, graphe physique repair, deux invalidation statiques
(conversion de statuts extraite) et package : 33 CTests par OS, pas les autres
campagnes. Linux : quinze catégories des trois solveurs instrumentées et cinq
session (native/native-dstar/native-original/authority/resources). Comparer
ressources/parcours avec la baseline avant déplacement, et réutiliser les SDK/
consommateurs installés. Pas de nouvelle physique, de providers ou de desktop.

Rangement motion T16/D33 : reconstruire `rgn.steering-contracts`,
`rgn.smoothing-contracts`, `rgn.navigation-smoothing-contracts`,
`rgn.path-following-contracts` et `rgn.kernel-build-contract` ; sélectionner
`^rgn\.(steering-|smoothing-|navigation-smoothing-|path-following-|kernel-build-contract$)`.
Ces vingt-deux CTests couvrent les cinq catégories des deux familles et leurs
consommateurs directs (avec intégration native smoothing). Windows/Linux ;
Linux ajoute les dix catégories existantes steering/smoothing instrumentées.
Pas de nouvelle campagne de solveurs, providers ou Studio inchangés ; réutiliser
les SDK/consommateurs installés. Format write/check avant compilation ; inspecter
l'absence des anciens chemins CMake et de headers privés dans le SDK installé.

T16d.3 profils/owners du suivi : cinq catégories `configuration composition
transactions authority resources` dans `rgn.navigation-following-contracts`,
`^rgn[.]navigation-following-`, et même modèle ASan/UBSan Linux. Régressions :
cinq path-following (surface native unifiée), cinq navigation-smoothing et leur
native-integration (cible `rgn.smoothing-contracts` à reconstruire), navigation
configuration et ses trois configuration-incremental, profils resolution/lifetime/
integration, steering configuration, session selection/authority/resources et
package. Compiler ces seules cibles ; SDK/consommateurs existants réutilisés.
Le raccord d'admission consomme des parcours physiques natifs ; pas de campagne
solveurs/providers/desktop inchangés. Le desktop sera qualifié lors de son portage.

T16d.2 service natif de suivi : cinq catégories `selection physics authority
resources integration` via `rgn.path-following-contracts`, tests
`^rgn[.]path-following-`. Régressions directes de la règle de jonction partagée :
cinq phase-policy et cinq sequence ; registre consommé : steering composition/
validity/resources ; package installé. Soit 19 CTests par OS. Linux : les cinq
catégories `rgn.path-following-sanitized` et les cinq `rgn.phase-policy-sanitized`.
SDK/consommateurs et arbres existants réutilisés. Pas de campagne des solveurs,
providers ou du desktop tant que leur raccord n'est pas modifié. Cinq catégories
physiques/ressources n'annoncent pas les futurs profils/owners/Studio raccordés.

Pour T28a, reconstruire les cibles `rgn.path-following-contracts`,
`rgn.navigation-following-contracts` et les régressions directes
`rgn.phase-policy-contracts`, `rgn.execution-contracts`,
`rgn.sequence-contracts` et `rgn.oriented-following-contracts`.
Sélectionner `^rgn[.](path-following-|navigation-following-|phase-policy-|execution-|sequence-|oriented-following-)`.
Les catégories recovery, recovery-window et recovery-refusals du suivi,
ainsi que recovery de l'admission, couvrent le
[raccord du guide](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#guide-recovery).

Pour T28b, reconstruire `rgn.navigation-session-contracts`,
`rgn.incremental-contracts`, `rgn.dstar-lite-contracts`,
`rgn.execution-contracts`, `rgn.sequence-contracts` et
`rgn.navigation-following-contracts`. Cibler
`^rgn[.](navigation-session-|incremental-|dstar-|dstar-lite-|execution-|sequence-|navigation-following-)`.
Les catégories stop-canonical, stop-connector et stop-refresh
vérifient la [reprise depuis un arrêt confirmé](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#stop-replanning).

Pour T28c, reconstruire `rgn.native-regional-contracts`,
`rgn.regional-movement-contracts`, `rgn.execution-contracts`,
`rgn.sequence-contracts` et `rgn.path-following-contracts`. Sélectionner
`^rgn[.](native-regional-(renew-|moving-|repair-|distant-unavailable$)|regional-movement-(handoff|rolling)$|execution-|sequence-|path-following-)`.
Rejouer les quatre catégories `renew-*` sous Linux avec
`rgn.native-regional-sanitized`. Ground et Volume exécutent les raccords
sur 4 et 12 fenêtres. Les mesures excluent l'hôte, le RSS et les contrôles
hors PMR. Réutiliser les arbres configurés.

Pour T28d, reconstruire `rgn.native-regional-contracts`,
`rgn.regional-movement-contracts`, `rgn.execution-contracts`,
`rgn.sequence-contracts`, `rgn.navigation-contracts` et
`rgn.navigation-session-contracts`. Sélectionner
`^rgn[.](native-regional-(restart-|renew-|moving-|repair-|distant-unavailable$)|regional-movement-|execution-|sequence-|navigation-(journeys|validity|resources|snapshot-admission|snapshot-interruption)$|navigation-session-(stop-|authority$))`.
Rejouer `restart-ground`, `restart-volume` et `restart-refusals` avec
`rgn.native-regional-sanitized` dans l'arbre Linux existant.

Pour T78, reconstruire `rgn.native-regional-contracts` et
`rgn.navigation-session-contracts` sur Windows et Linux, puis cibler
`^rgn[.](native-regional-(restart-|availability-|repair-)|navigation-session-stop-(canonical|connector|reopened|refresh)$)`.
Rejouer les trois catégories `restart-*` sous ASan et UBSan.
Comparer la résidence physique et les résumés sur 4 et 12 régions
après édition, et les refus avant et après le premier chargement.

Pour T46, reconstruire `rgn.native-regional-contracts`,
`rgn.regional-movement-contracts` et `rgn.joined-movement-contracts`
sous Windows et Linux. Cibler
`^rgn[.](native-regional-|regional-movement-(coverage|revisions|resources|rolling|handoff.*)$|joined-movement-regional.*$)`.
Sous Linux, rejouer les trois catégories `availability-*` avec
`rgn.native-regional-sanitized` sous ASan et UBSan.

Pour le transfert à deux permis T30, reconstruire
`rgn.regional-movement-contracts` et `rgn.native-regional-contracts`.
Sélectionner
`^rgn[.](regional-movement-(handoff|coordinated-)|native-regional-(renew-|shared-|moving-revoked$))`.
Rejouer `coordinated-handoff`, `coordinated-pending` et
`coordinated-refusals` avec `rgn.regional-movement-sanitized` sous Linux.
Pour le goulet T30b, reconstruire `rgn.regional-movement-contracts`
et sélectionner `^rgn[.]regional-movement-`. Rejouer `passage-order`,
`passage-pending` et `passage-revoked` avec le même exécutable
instrumenté. Les trois catégories impriment les compteurs du goulet.

Pour T31a, reconstruire `rgn.studio-force-regional` et
`rgn.studio-coordinated` dans l'arbre Studio. Sélectionner
`^rgn[.]studio-(force-regional-|coordinated-(crossing|interruption|controls)$)`.
Rejouer `coordinated`, `coordinated-unknown` et
`coordinated-refusals` avec `rgn.studio-force_regional-sanitized`
sous Linux. Dans l'arbre kernel, reconstruire
`rgn.coordination-permits-contracts` et sélectionner
`^rgn[.]coordination-permits-` pour les régressions du registre hôte.

Pour T31b, reconstruire `rgn.studio`, `rgn.studio-settings`,
`rgn.studio-force-regional` et `rgn.studio-coordinated`.
Sélectionner
`^rgn[.]studio-(force-regional-|coordinated-(crossing|interruption|controls)$|settings$|help$)`.
Rejouer `passage-order`, `passage-unknown`, `passage-revoked`
et `passage-quota` avec `rgn.studio-force_regional-sanitized`.
En desktop, utiliser `--domain volume --frames 144 --simulation-delta 0.125`
avec `--scenario regional-passage`, `regional-passage-unknown` ou
`regional-passage-revoked`. Pour inspecter le reçu encore inconnu,
arrêter le deuxième scénario à 33 frames. Le code de sortie 1
signale cette exécution volontairement incomplète. Les captures
restent explicites et plafonnées avec `--capture-bytes`.

Pour T32, reconstruire `rgn.studio`, `rgn.studio-force-regional`,
`rgn.studio-coordinated` et `rgn.studio-force`. Sous Windows et Linux,
cibler
`^rgn[.]studio-(force-regional-|coordinated-|force-(stopping|maintenance|capabilities|validity|resources|mixed-interruption|external-stopping|local-ground|local-volume|local-revoked)$)`.
Sous ASan/UBSan, rejouer `paired-frontier`, `paired-refusals`,
`paired-unknown`, `passage-order` et `passage-unknown` avec
`rgn.studio-force_regional-sanitized`, puis `interruption` avec
`rgn.studio-coordinated-sanitized`. Rejouer les trois scénarios
desktop T31b sur le même corpus.

Pour le règlement des refus T33, reconstruire `rgn.studio-force-regional`
et `rgn.studio-coordinated`. Cibler
`^rgn[.]studio-(force-regional-(paired-|passage-|coordinated)|coordinated-(interruption|resources)$)`
sous Windows et Linux. Rejouer `paired-decline`, `paired-stop`
et `paired-refusals` sous ASan et UBSan avec
`rgn.studio-force_regional-sanitized`.

Pour le repli intégré T33c, reconstruire aussi le contrat noyau
`rgn.coordination-permits-contracts` et cibler
`^rgn[.]coordination-permits-`. Rejouer sous Windows et Linux
`^rgn[.]studio-(force-regional-|coordinated-|settings$|help$)`.
Sous ASan/UBSan, cibler `paired-stop`, `passage-fallback` et
`passage-fallback-refused`. En desktop, utiliser `--domain volume
--scenario regional-passage-brake --simulation-delta 0.125 --frames 48`.
À 41 frames, le reçu reste volontairement inconnu et le code de sortie
vaut 1. À 48 frames, les deux reçus sont réglés et l'arrêt est confirmé.

Pour T45, reconstruire `rgn.studio`, `rgn.studio-force-regional`,
`rgn.studio-coordinated` et `rgn.studio-settings`. Cibler
`^rgn[.]studio-(force-regional-|coordinated-|settings$|help$)`
sous Windows et Linux. Rejouer les quatre cas `joint-brake-*`
sous ASan et UBSan via `rgn.studio-force_regional-sanitized`.
En desktop, utiliser `--scenario regional-passage-joint-brake
--simulation-delta 0.125 --frames 288` en Ground et Volume.

Pour T34a, reconstruire le modèle Studio et cibler
`^rgn[.]studio-(force-regional-|coordinated-(crossing|interruption|controls)$|settings$|help$)`.
Rejouer `course-residence`, `course-fallback`, `course-quota` et
`passage-fallback` sous ASan/UBSan avec
`rgn.studio-force_regional-sanitized`. La résidence native reste
une régression séparée sous `^rgn[.]native-regional-shared-`,
avec `rgn.native-regional-contracts`.

Pour T34b, conserver ce scope et ajouter `rgn.studio-preview-*` pour le
classificateur commun de boîtes, ainsi que `rgn.cost-*` pour le déplacement du
quota PMR public. `native-details` vérifie partage, slot emprunté, restitution
et plafonds détail/combiné. Rejouer `course-residence`, `course-fallback`,
`course-quota`, `native-details`, `passage-fallback` et `passage-fallback-refused`
avec `rgn.studio-force_regional-sanitized` sous Linux. Le résumé desktop du
passage distingue `windows`, `detail`, `regional` et leurs pics ; aucun de ces
compteurs n'inclut la scène hôte entière. Réutiliser les arbres existants.

Pour T35, ajouter `box-index`, `course-locality` et `course-index-quota`
au scope régional. Le premier compare les feuilles, classifications et
balayages à un parcours exhaustif et exerce les refus sous budget. Le
deuxième croise deux longueurs et deux densités de géométrie distante.
Le troisième vérifie un refus de construction avant toute application.
Inclure `rgn.studio-force-(validity|resources|compound-body|mixed-refusals)$`
pour le consommateur physique des requêtes. Sous ASan/UBSan Linux,
rejouer ces trois catégories, `course-residence`, `course-fallback` et
`passage-fallback-refused`. Le profil comparatif réutilise 24 invocations
de `course-residence` sous les mêmes limites de capture que la référence.

Pour la reprise locale T28e, reconstruire `rgn.studio`, `rgn.studio-settings`,
`rgn.studio-following`, `rgn.studio-journey`, `rgn.studio-volume` et
`rgn.studio-coordinated` dans les arbres Studio existants. Sélectionner
`^rgn[.]studio-(following-|settings$|resume-refusals$|journey-(journeys|controls|clock|resources)$|edit-(admission|publication)$|volume-(journeys|interruption|external-loss)$|coordinated-controls$)`.
Rejouer les trois catégories `recovery-*` avec `rgn.studio-following-sanitized`
et `resume-refusals` avec `rgn.studio-journey-sanitized` sous Linux.
Le scénario desktop borné `--scenario recovery --recovery-impulse 0.25`
vérifie la branche arrêt et relance. Les bancs CPU exercent aussi le
raccord sous la même autorité, l'annulation et la perte de couverture.

Pour le relais de l'hôte T28e, reconstruire `rgn.studio`,
`rgn.studio-force-regional`, `rgn.studio-force`, `rgn.studio-following`,
`rgn.studio-local-steering` et `rgn.studio-coordinated`. Sélectionner
`^rgn[.]studio-(force-regional-|force-(stopping|maintenance|capabilities|validity|resources|mixed-interruption|external-stopping|local-ground|local-volume|local-revoked)$|following-recovery-|local-steering-|coordinated-(crossing|interruption)$)`.
Rejouer `handoff`, `revoked`, `brake-refusal`, `drift` et `restart`
avec `rgn.studio-force_regional-sanitized` sous Linux.

Pour la scène régionale desktop T28e, reconstruire `rgn.studio`,
`rgn.studio-settings`, `rgn.studio-force-regional`, `rgn.studio-following`,
`rgn.studio-coordinated`, `rgn.studio-local-steering` et `rgn.studio-preview`.
Sélectionner
`^rgn[.]studio-(force-regional-|settings$|help$|following-recovery-|coordinated-controls$|local-steering-(ground|volume)$|preview-(geometry|admission)$)`.
Lancer le binaire avec `--domain volume --scenario regional-recovery
--recovery-impulse 0.25 --frames 144 --simulation-delta 0.125
--width 1280 --height 900 --inspector-share 0.4`. Ajouter
`--capture <répertoire-de-validation>/regional.ppm --capture-bytes 6000000`
pour inspecter le port fermé, l'arrêt confirmé et le détour observé.

Pour T47, reconstruire `rgn.studio`, `rgn.studio-settings`,
`rgn.studio-force-regional` et `rgn.studio-coordinated`. Cibler
`^rgn[.]studio-(force-regional-|coordinated-|settings$|help$)`.
Rejouer les quatre catégories `availability-*` dans
`rgn.studio-force_regional-sanitized` sous Linux. Lancer Studio avec
`--domain volume --scenario regional-availability --recovery-impulse 0.25
--simulation-delta 0.125 --frames 144`. À 32 images, l'arrêt est confirmé
et le scénario attend encore l'événement, avec un code de sortie 1.

Pour T48, garder les mêmes cibles et filtre Studio que T47.
Rejouer les quatre catégories `rolling-detail-*` sous ASan
et UBSan. Lancer `--scenario regional-passage-availability
--simulation-delta 0.125 --frames 288` en Ground et Volume.

Pour T51, reconstruire `rgn.navigation-following-contracts`
et cibler `^rgn[.]coordination-schedule-`. Pour Studio, garder
le filtre et les cibles de T47. Rejouer `schedule-subgroups`
et `schedule-subgroup-limits` dans `rgn.navigation-following-sanitized`,
puis `subgroup` dans `rgn.studio-coordinated-sanitized`.

Pour T52, garder les mêmes cibles et filtres, et rejouer
`schedule-automatic-subgroups` et `subgroup` sous ASan/UBSan.
Le banc Studio compare les créneaux, le travail et la mémoire
des modes individuel, standard, déclaré et automatique sur la
même scène.

Pour T53, garder le filtre Studio de T47. Comparer `subgroup`,
`simultaneous-crossing`, `simultaneous-fallback` et
`simultaneous-unshared` sur `rgn.studio-coordinated`.
Rejouer `subgroup`, `simultaneous-crossing`,
`simultaneous-fallback`, `resources` et `planning` sous
ASan/UBSan.
Pour isoler le coût CPU, les modes `subgroup-shared N` et
`subgroup-unshared N` répètent seulement le même parcours
automatique. Ils écrivent les compteurs sur stdout. Une
capture perf reste optée et bornée dans l'arbre de test.

Pour T54, reconstruire `rgn.neighbor-contracts`,
`rgn.orca-contracts`, `rgn.regional-movement-contracts` et
`rgn.coordination-group-contracts`. Cibler
`^rgn[.](neighbor-|orca-population-|regional-movement-passage-|coordination-group-)`.
Rejouer `resources` et `passage-order` sous ASan/UBSan.
Dans Studio, cibler `^rgn[.]studio-(coordinated-|force-regional-)`
et rejouer `subgroup` sous ASan/UBSan pour la comparaison T53.

Pour T55, reprendre le filtre Studio de T47. Comparer les
groupes de quatre et cinq avec `rgn.studio-coordinated larger-groups`.
Rejouer `larger-groups`, `three-ground`, `three-contention`,
`recovery-volume` et `rolling-volume` sous ASan/UBSan Linux.

Pour T56, garder le filtre Studio de T47. Exécuter
`larger-ground`, `larger-ground-recovery` et
`larger-ground-refusals` avec `rgn.studio-coordinated`.
Rejouer ces trois catégories ainsi que `ground-crossing`
et `recovery-ground` sous ASan/UBSan Linux.

Pour T57, reconstruire `rgn.studio-force-regional`,
`rgn.studio-coordinated` et `rgn.studio-force`. Cibler
`^rgn[.]studio-(force-regional-|coordinated-|force-(stopping|validity|resources|mixed-interruption|mixed-refusals)$)`.
Rejouer `joint-course-partial`, `joint-course-triple`, `bound-regional-group`,
`joint-course-volume`, `joint-brake-ground` et `paired-refusals` dans
`rgn.studio-force_regional-sanitized` sous Linux.

Pour T58, garder ces cibles et ce filtre. Ajouter `partial-brake-course`
au binaire régional normal et au binaire instrumenté. Le nouveau cas
exerce Ground et Volume, un maintien pendant le freinage, le reçu retardé,
la reprise et un grant Volume à un crédit du succès.

Pour T64, reconstruire `rgn.studio-force-regional` sur Windows et Linux.
Cibler
`^rgn[.]studio-force-regional-(joint-course-|joint-brake-|partial-brake-course$|coordinated$|coordinated-unknown$)`.
Rejouer `joint-course-scale-ground`, `joint-course-scale-volume`,
`joint-course-scale-conflict` et `joint-course-partial` sous Linux avec
`rgn.studio-force_regional-sanitized`. Les cas d'échelle rapportent les
pics par propriétaire et les crédits du calendrier et de l'admission.

Pour T59, ajouter la cible `rgn.studio-volume` et les filtres
`^rgn[.]studio-force-external-(motion|stopping|limits|fallback)$`
et `^rgn[.]studio-volume-external-` aux régressions T58.
Exécuter `external-course` dans les deux binaires régionaux
(normal et instrumenté). Le banc compare la même scène Volume avec
et sans voisin autonome, puis exerce l'interception, la perte
d'échantillon au transfert, la révocation et l'arrêt sous preuve.

Pour T50, garder le filtre et les cibles Studio de T47.
Rejouer les cinq catégories `three-*` dans
`rgn.studio-coordinated-sanitized` sous Linux. Les scénarios
desktop à deux agents restent les régressions de présentation.

Pour T49, garder le filtre et les cibles Studio de T47.
Sous ASan et UBSan, rejouer `native-details`,
`handoff-detail-quota`, `joint-course-ground`,
`ground-course-residence` et `rolling-detail-ground`.
Les deux scénarios desktop T48 restent les régressions
du retour au même but après attente.

T16d.1 admission de phase : `^rgn[.]phase-policy-` couvre cinq catégories
`composition barriers authority resources integration` via
`rgn.phase-policy-contracts`, Linux `rgn.phase-policy-sanitized` mêmes catégories.
Régressions directes du propriétaire : `^rgn\.(execution-|sequence-|kernel-build-contract$)`.
Pas de campagne recherche/Studio inchangés ; SDK et consommateurs réutilisés.
Ajouter seulement `rgn.navigation-journeys` et `rgn.navigation-session-authority`
pour les deux propriétaires qui composent la valeur ExecutionReport modifiée.
Recompiler les exécutables sélectionnés avant CTest ; Linux ajoute les cinq
catégories instrumentées `rgn.sequence-sanitized` du protocole directement partagé.
Le modèle de forces de test existant réalise les corps ; ce lot n'annonce
ni service de suivi complet ni interface Studio raccordée.

T16c.2 Studio smoothing : `^rgn[.]studio-smoothing-` couvre cinq catégories
`journeys permissions authority edits resources` dans `rgn.studio-smoothing`.
Régressions directes : `^rgn[.]studio-(journey-|edit-|volume-)` (15 cas existants),
plus build/help du desktop Windows dont l'inspecteur consomme le nouveau rapport.
Linux : `rgn.studio-smoothing-sanitized`, mêmes cinq catégories ; contrôler aussi
les parcours/interruption/édition/ressources directement touchés du modèle
instrumenté existant, sans campagne des solveurs. Scénarios desktop bornés sol/vol,
arrivée/interruption/édition ; captures optées dans un dossier possédé, limites
explicites et retrait après inspection. Réutiliser arbres et SDK déjà qualifiés.
FlameGraph opté sur ce pipeline réel, sans comparaison de temps à charge différente.
Le transfert du plan vers un optional vide ajoute seulement les régressions
kernel `^rgn[.]navigation-smoothing-` et `rgn.kernel-build-contract`, avec leurs
SDK/consommateurs installés et l'intégration instrumentée concernée. Aucun test
de solveur inchangé n'est relancé.

T16c.1 owners smoothing : `^rgn[.]navigation-smoothing-` cible `composition
transactions authority resources integration`. Ajouter seulement les régressions
statiques `selection journeys validity resources` et session `selection ownership
authority resources mobile-authority mobile-composition`, ainsi que le package.
Cible nouvelle `rgn.navigation-smoothing-contracts`, modèle instrumenté Linux
`rgn.navigation-smoothing-sanitized`. Aucun solveur modifié, pas de campagne de
recherche. Réutiliser SDK/consommateurs ; qualifier Studio après son portage réel.
L'intégration native `rgn.navigation-smoothing-native-integration` réutilise
`rgn.smoothing-contracts owners` pour les quatre parcours Ground/Volume existants.
Les deux régressions directes du builder sont `rgn.smoothing-configuration` et
`rgn.smoothing-integration`. Linux instrumenté : les cinq catégories owner et
`rgn.smoothing-sanitized owners`. Le mode opté `profile-owners N` répète ces
quatre parcours sans les propositions alternatives du profil T16b ; ne pas
comparer leurs temps comme un gain d'algorithme.

T16b smoothing : `^rgn[.]smoothing-` sélectionne `composition validity resources
configuration integration` ; ajouter seulement `^rgn\.(phase-|navigation-configuration($|-)|kernel-build-contract$)`.
Cibles `rgn.smoothing-contracts`, `rgn.phase-contracts`, `rgn.navigation-contracts`,
`rgn.kernel-build-contract` ; Linux `rgn.smoothing-sanitized` dans les cinq mêmes
catégories. SDK/consommateurs et arbres existants, pas de campagne recherche ou
Studio inchangés. Les parcours natifs passent par builder et préparation physiques ;
le raccord desktop et l'admission persistante ne sont pas qualifiés implicitement.
Le raffinement de couverture SceneWorld exige aussi `^rgn[.]studio-volume-`
(cinq catégories et modèle instrumenté Linux) et `rgn.steering-configuration`,
régression directe du résolveur partagé. Pas de nouvelle campagne des solveurs.

T16a steering : `^rgn[.]steering-` sélectionne cinq catégories `composition
validity resources configuration integration`. Ajouter seulement
`^rgn\.(phase-|navigation-configuration|kernel-build-contract$)` pour les régressions directes
des phases/configurations et le linkage. Les cibles explicites sont
`rgn.steering-contracts`, `rgn.phase-contracts`, `rgn.navigation-contracts` et
`rgn.kernel-build-contract`. Linux : `rgn.steering-sanitized`, mêmes cinq
catégories ; réutiliser les deux SDK/consommateurs installés. Pas de campagne
recherche/Ground/Volume/Studio inchangée. La physique d'intégration passe par
l'hôte de forces existant sur support et en volume ; elle ne qualifie pas un
suivi de chemin, ORCA ou le smoothing de trajectoire, encore à réaliser.

Le moteur et les bindings anciens sont retirés. Le premier contrat de build C++
est disponible, sans navigation : `./gradlew :rgn-kernel:check` (Windows :
`gradlew.bat`). Ne pas exécuter les anciens scopes ou des binaires restés dans
un cache. Les arbres locaux et références Git ne sont pas effacés.
Le kernel compile sa géométrie et sa recherche partagée. Pour un lot recherche,
sélectionner seulement les cinq catégories A* et le contrat de package :
`./gradlew :rgn-kernel:check "-Prgn.testRegex=^rgn[.][ks]"` (Windows : wrapper `.bat`).
`^rgn[.]search-` sélectionne seulement les cinq catégories de recherche.
La cible Linux optée `rgn.search-sanitized` utilise les objets instrumentés
partagés ; exécuter `paths identities resources invalidation composition`.
Le contrôle d'épuisement d'une source partielle appartient à ces catégories,
sans relancer Ground/Volume/Studio pour ce changement du moteur commun.
Le filtre est transmis à CTest avec refus d'une sélection vide. Éviter `|` dans
un argument au wrapper batch Windows sans échappement propre au shell.
Les graphes de contrat ne qualifient pas encore Ground/Volume ni les mouvements.
Voir [la portée](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md).

Backend Ground privé : `^rgn[.]backend-` sélectionne ses cinq catégories.
Exécution observée : `^rgn[.]execution-` sélectionne protocole, parcours,
observations, interruptions et ressources. Le lot qui partage les gardes de
sampling et la scène utilise `"-Prgn.testRegex=^rgn[.][ejmk]"` : ces cinq tests,
cinq graphe de mouvements, cinq mouvements et package (seize). Aucun test
Ground/Studio/A* supplémentaire. Sous Linux, construire les trois cibles optées
`rgn.execution-sanitized`, `rgn.movement-sanitized`, `rgn.journey-sanitized`
dans le même arbre, puis leurs cinq catégories respectives. Elles partagent
les objets instrumentés du kernel.
L'hôte physique commun est maintenant dans `rgn-studio/src/simulation`, sans
GUI ; les fixtures kernel le consomment pour éviter deux implémentations. Cela
ne relie pas la bibliothèque kernel livrée à Studio. Les ancrages exacts sont
qualifiés dans les catégories de génération existantes, sous les mêmes quotas.
`rgn.execution-contracts journeys --capture <chemin>` écrit, sur demande,
les observations et prédictions des dix-huit variantes, plafonnées à 1 Mio ;
une erreur d'écriture/flush échoue. Le renderer
`tools/visualization/render_execution.py` exige une sortie, un cas, une limite
d'entrée et un contexte explicites. Il lit les faits natifs, sans recalculer
un mouvement. Ce banc d'application par forces n'est pas la physique Minecraft.
Graphe de mouvements : `^rgn[.]journey-` sélectionne lattice, composition,
validité, ressources et extensions. L'unité d'intégration utilise
`"-Prgn.testRegex=^rgn[.][jksm]"` : ces cinq tests, cinq mouvements, cinq A*
et package (seize), sans campagne Ground/Studio supplémentaire. La cible optée
Linux `rgn.journey-sanitized` partage les objets instrumentés ; exécuter
`lattice composition validity resources extensions`. Les cinq mouvements sont
aussi rejoués après un changement de leurs primitives communes.
Pour la seule transmission de complétude `MovementSource` → `MovementSearchSpace`,
utiliser `-Prgn.testRegex=^rgn[.][jsk]` : graphe de mouvements, recherche commune
et package (onze tests). Les catégories composition/validité/ressources incluent
frontière connue épuisée, données absentes, solution partielle connue, metadata
périmée/réentrante et crédit final. La cible `rgn.journey-sanitized` les couvre
avec ses cinq catégories existantes ; ne pas relancer mouvements/Studio/Volume
pour ce seul transfert sémantique.
Éviter des Gradle Windows/Linux concurrents sur le cache de projet partagé ;
après un refus d'E/S, attendre la fin confirmée des processus et diagnostiquer
le même cache/arbre. Ne pas créer un nouveau SDK pour contourner ce refus.
Mouvements : `^rgn[.]movement-` sélectionne extensions/profils, physique proposée,
numérique, validité et ressources (cinq tests). Le lot d'extraction du contexte
partagé utilise `"-Prgn.testRegex=^rgn[.][msk]"` : mouvements, cinq régressions A*
et package seulement (onze tests). Il ne qualifie pas un parcours appliqué.
Le modèle de vol contrôlé utilise les cinq mêmes catégories (registre/profil,
collision et poussée sous gravité, courbe 3D, capacités/validité, quotas) et le
package via `-Prgn.testRegex=^rgn[.][mk]`, soit six tests. Aucune recherche ou
exécution de vol qualifiée par ces seuls tests. Ses régressions marche/saut/dash
restent dans ces catégories ; ne pas relancer Ground/Studio pour ce modèle seul.
Le retrait des factories et le builder déclaratif utilisent `^rgn[.][ejmk]`
(mouvements, graphe Ground, exécution, package : seize tests), puis
`^rgn[.]volume-movement-` (cinq), soit vingt-et-un. Les quatre cibles optées
`rgn.movement-sanitized`, `rgn.journey-sanitized`, `rgn.execution-sanitized` et
`rgn.volume-movement-sanitized` couvrent vingt catégories. Le consommateur Studio
migré utilise seulement `^rgn[.]studio-[ej]` : dix parcours/éditions ; même scope
dans son modèle instrumenté Linux, avec kernel instrumenté séparément. Pas de
campagne des stratégies A*, backend, provider Volume, preview ou GPU inchangés.
L'ancienne surface `movement_models.h` n'est plus installée. Les SDK existants
de développement ont été mis à jour et leur seul header retiré vérifié contre
Git avant suppression ; ne pas créer une copie de SDK pour contourner sa migration.
La cible Linux optée `rgn.movement-sanitized` réutilise les objets instrumentés
du kernel ; exécuter `extensions physical numerics validity resources`, sans
campagne Ground/Studio supplémentaire. Pour WSL, transmettre les arguments
directement avec `--exec` (par exemple via `subprocess.run`), sans les faire
réinterpréter par un second shell. Conserver les codes de sortie de chaque cas.
Préparation multi-phase : `-Prgn.testRegex=^rgn[.][pjk]` sélectionne cinq phases,
cinq régressions directes du graphe de mouvements et le package, soit onze tests.
`^rgn[.]phase-` cible seulement composition/requêtes/validité/ressources/intégration.
La cible Linux optée `rgn.phase-sanitized` partage les objets instrumentés ;
exécuter `composition queries validity resources integration`, plus les catégories
existantes de `rgn.journey-sanitized` pour les correspondances de statuts modifiées.
Mettre à jour les deux SDK existants et leurs consommateurs publics ; pas de
campagne Ground/Volume/Studio/A* inchangée. L'intégration applique des forces avec
les contrôleurs existants, admis séparément aux jonctions stationnaires : elle ne
qualifie pas une autorité atomique de séquence ou ses interruptions.
`rgn.phase-contracts profile <répétitions>` répète explicitement des simulations
indépendantes de cette fixture à deux phases ; aucun fichier écrit par le binaire,
ni nouveau grant implicite pour reprendre une requête épuisée. Pilote, mesures et
FlameGraph bornés sont conservés dans `docs/evidence/movement-phases.zip`.

Autorité multi-phase : `^rgn[.]sequence-` sélectionne ses cinq catégories
`protocol junctions observations interruptions resources`. Ajouter uniquement
`^rgn[.][epk]` pour cinq exécutions, cinq préparations de phases et le package,
soit seize tests kernel sur deux invocations Windows sans pipe batch.
La cible Linux optée `rgn.sequence-sanitized` utilise les objets instrumentés
communs ; cinq catégories, avec celles d'exécution et de préparation pour leurs
régressions directes (quinze). Le consommateur Studio du protocole/hôte partagé
utilise `^rgn[.]studio-[ej]`, dix parcours/éditions, et les dix mêmes catégories
du modèle instrumenté. Aucun test des autres algorithmes, providers ou GPU.
La jonction mélangeant transfert sous gravité/contact et courbe contrôlée est
dans `sequence-junctions` ; un changement de cette seule fixture ne relance que
cette catégorie et son équivalent instrumenté. Les SDK installés existants
exercent les deux constructeurs de la même autorité. Le workload opté
`rgn.sequence-contracts profile <répétitions>` applique deux phases sous un même
propriétaire à vitesse de jonction non nulle ; chaque essai est indépendant,
sans rapport implicite ni reprise d'une requête épuisée. Preuves et pilote :
`docs/evidence/sequence-authority.zip`. Studio n'utilise pas encore ce parcours
multi-phase via son UI ; ses tests ci-dessus protègent les consommateurs actuels.

Builder commun/configuration : `^rgn[.][npk]` sélectionne cinq navigation,
cinq phases et le package ; ajouter `^rgn[.]sequence-` pour cinq régressions
directes d'autorité, soit seize. Linux utilise les mêmes catégories des cibles
optées `rgn.navigation-sanitized`, `rgn.phase-sanitized`, `rgn.sequence-sanitized`
(quinze). La seule modification d'un test de parcours ou de métrique du builder
ne relance que ses cinq catégories et le package si ses headers ont changé.
Consommateurs des deux SDK existants et compilation Studio seulement ; pas de
campagne Studio, recherche A*, providers, rendu ou des anciens modèles inchangés.
`rgn.navigation-contracts profile <paires>` répète explicitement un parcours
Ground et un détour Volume 3D sous gravité, avec recherche et forces réelles.
Ce n'est ni une interruption aérienne ni un test d'UI. Pilote, compteurs et
FlameGraph bornés : `docs/evidence/navigation-composition.zip`.

Pour le lot qui extrait la ressource mémoire partagée, utiliser
`./gradlew :rgn-kernel:check "-Prgn.testRegex=^rgn[.][bks]"` : backend,
régressions A* et package seulement (onze tests). Ces catégories ne qualifient
pas encore un builder public Ground ou une trajectoire physique.
Sous Linux/GCC ou Clang, la cible explicite `rgn.backend-sanitized` est exclue
du build par défaut. La construire dans l'arbre kernel existant avec CMake,
puis exécuter ses catégories `generation ownership aborts isolation contracts`
avec ASan/UBSan ; elle n'est pas enregistrée comme CTest avant compilation.
Conserver les erreurs initiales et les résultats finaux, sans nouveau SDK/tree.
La catégorie backend `generation` inclut les longs contours dans deux orientations,
cycles/arêtes incohérents et crédits insuffisants ; `aborts` injecte aussi les
allocations du pipeline à neuf trous qui fait croître le tableau de contours.

Ground public : `./gradlew :rgn-kernel:check "-Prgn.testRegex=^rgn[.]ground-"`
sélectionne sept tests regroupés en cinq catégories (génération, paramètres,
précision, ressources, consommation de trois corpus Recast). Ne pas utiliser
`^rgn[.][gk]` pour cette sélection : il inclut aussi la géométrie.
Le package installé exerce maintenant le builder et l'adaptateur Ground publics.
La cible Linux optée `rgn.ground-sanitized` réutilise les objets instrumentés
partagés avec `rgn.backend-sanitized`, hors build produit. Exécuter ses quatre
premières catégories puis `consumption <corpus.obj>` pour chaque corpus ; aucun
SDK supplémentaire. `profile <corpus.obj> <répétitions>` est réservé au pilote
de contrat de développement et inclut parsing, builds, oracle et A*.
`consumption <corpus.obj> <capture.txt>` écrit la capture géométrique uniquement
sur demande. Le rendu utilise `tools/visualization/render_ground_topology.py`,
avec chemin de sortie, taille d'entrée maximale et contexte de run explicites.

Provider Volume : `^rgn[.]volume-[cqpvr]` sélectionne ses cinq catégories
construction/requêtes/précision/validité/ressources, sans l'adaptateur de recherche.
Le lot de raccord A* utilise `./gradlew :rgn-kernel:check "-Prgn.testRegex=^rgn[.][vsk]"` :
dix Volume (cinq provider, cinq graphe), cinq recherche commune et le package,
soit seize. Aucun parcours Ground ou Studio relancé. La cible optée
Linux `rgn.volume-sanitized` partage les objets instrumentés du kernel ; exécuter
`construction queries precision validity resources`. Ces tests ne qualifient
ni une recherche Volume, ni un mouvement de vol ou son application physique.
`^rgn[.]volume-search-` sélectionne routes/ancrages/disponibilité/validité/ressources
du graphe. La cible `rgn.volume-search-sanitized` utilise les mêmes objets
instrumentés, catégories `routes anchors availability validity resources`.
La topologie de points n'est pas une qualification du vol d'un corps.
La source générique de mouvements Volume utilise cinq catégories
`^rgn[.]volume-movement-` : génération, routes, disponibilité, validité, ressources.
Son lot direct utilise `^rgn[.]volume-[sm]` (dix tests source + voisinage), puis
`^rgn[.][jk]` (cinq régressions du contrat commun Ground et package), soit seize
sur deux invocations Windows sans échappement de pipe. Sous Linux, le même scope
est `^rgn\.(volume-(search|movement)|journey|kernel)` en argument direct de CTest.
Les cibles optées `rgn.volume-movement-sanitized`, `rgn.volume-search-sanitized`
et `rgn.journey-sanitized` réutilisent les objets instrumentés : cinq catégories
de chaque, sans campagne des autres composants. Le renommage vers `MovementChoice`
requiert aussi la compilation du consommateur Studio existant, pas sa campagne.
La source consomme un contrat de modèle générique ; la migration des déclarations
du banc vers les builders haut niveau reste la priorité U19–U22. Ces tests ne
qualifient pas l'application des forces, le vol observé ou cette API haut niveau.
Le workload opté `rgn.volume-contracts profile <répétitions>` construit trois
fixtures et exerce localisation/identité/enveloppes ; aucune écriture de fichier
du binaire. Distinguer son profil de construction de celui d'un monde déjà résident.
`rgn.volume-search-contracts profile <répétitions>` construit une fois trois mondes
résidents puis alterne recherches aller/retour, copie du chemin et lecture de ses
positions. Aucun oracle dense dans ce workload ; aucune application physique.
Le pilote et le profil borné retenus sont dans `docs/evidence/volume-search.zip`.

Vérification ciblée de cette suppression, sans build, réseau ni rapport implicite :

```text
python tools/test/development.py --scope foundation --plan
python tools/test/development.py --scope foundation
```

Cinq catégories : retrait de l’ancien runtime, points d’entrée approuvés, identité des
matériaux conservés, liens des documents actifs et traçabilité des propositions.
La porte initiale de retrait est adaptée à l’organisation approuvée ; l’alias
`refoundation` est conservé pour rejouer les anciennes commandes documentaires.
Le manifeste de conservation sera remplacé explicitement lorsque des matériaux
seront portés, sans affaiblir leur protection contre les changements accidentels.
Le nettoyage Markdown explicitement demandé a son propre inventaire et instantané
`markdown-cleanup.json` ; le manifeste de retrait initial reste inchangé.

Contrats déjà existants du bootstrap FlameGraph, sous Linux/WSL uniquement :

```text
python3 tools/test/development.py --scope profiling-bootstrap --python-test test_analysis_bootstrap.py
```

Ces tests utilisent des outils factices, sans téléchargement ni installation.
Ils ne qualifient ni le fonctionnement de `perf` sur l’hôte, ni les performances
d’un nouveau moteur. Un skip Windows n’est pas une validation Linux.

Les futurs scopes seront ajoutés pour les composants effectivement implémentés.
Pas de sélection `auto`/`full`, pas de campagne des autres composants par défaut.

Dijkstra T14 : dix tests recherche (cinq A*, cinq Dijkstra), deux intégrations
builder sélection/parcours et package, soit treize par OS. CTest direct :
`^rgn\.(search-|dijkstra-|navigation-(selection|journeys)$|kernel-build-contract$)`.
Via le batch Windows, passer les regex séparés pour éviter les pipes.
Le même pilote accepte `paths identities resources invalidation composition`,
une catégorie par appel, et l'argument optionnel `dijkstra` ; la cible Linux
`rgn.search-sanitized` partage les objets instrumentés existants. Ajouter
`selection` et `journeys` de `rgn.navigation-sanitized`, sans campagne des autres
providers, mouvements ou Studio. Compiler Studio et les deux consommateurs SDK
existants ; aucune copie ou nouveau build tree. Le fractionnement advance
reste une recherche statique et ne qualifie pas une réparation incrémentale.

Studio : `./gradlew :rgn-studio:check` sélectionne ses vingt-huit contrats sans
affichage (cinq catégories Volume, cinq forces, cinq éditions, cinq parcours, cinq preview scène/caméra/précision/admission/
ressources, réglages, aide, vendors). Son kernel producteur est une dépendance de
build, sans relancer les tests kernel. Les essais graphiques sont optés : voir
[la commande et ses limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#lancer-et-vérifier).
Pour un lot rendu seulement, ne pas relancer les tests kernel inchangés.
`desktop_smoke.py` lance dix processus dans cinq catégories, dont deux layouts
et les refus des quotas GPU. `journey_desktop.py` est opté et rejoue six
scénarios réels (aller, retour, corps aérien, interruption, édition en attente et
arrivée après édition) dans un dossier neuf
explicitement choisi ; captures à inspecter. Aucun de ces scripts n'appartient
au runtime. Sous Linux sans prérequis graphiques, le même CMake accepte
`-DRGN_STUDIO_BUILD_DESKTOP=OFF` dans l'arbre canonique Studio ; vingt-sept contrats
sans GPU, sans aide d'un binaire non construit. Les lanceurs Gradle forcent `ON`.
La cible optée `rgn.studio-journey-sanitized` instrumente les mêmes sources du
modèle Studio et ses cinq catégories ; kernel importé non instrumenté, contrôlé
séparément par ses catégories ASan/UBSan. Le workload `rgn.studio-journey journeys`
inclut toute la composition CPU et la physique, sans GPU ; ne pas confondre son
profil avec celui de la fenêtre. Pas de nouvelle copie de SDK/graphes par essai.

Éditions Studio : `-Prgn.testRegex=^rgn[.]studio-edit-` sélectionne les cinq
catégories admission/publication/cycle/profils/ressources ; le filtre
`^rgn[.]studio-[ej]` ajoute uniquement les cinq parcours directs, pas la campagne
kernel ni les autres contrats Studio. Dans l'arbre Linux headless existant,
la même cible `rgn.studio-journey-sanitized` accepte `edit-admission`,
`edit-publication`, `edit-cycle`, `edit-profiles`, `edit-resources`. Ces tests
qualifient le modèle d'édition ; ils ne constituent pas une inspection graphique.
Le pilote `journey_desktop.py` accepte `--case` répétable pour ne rejouer que les
variantes touchées, et `--width`/`--height` pour le layout. Sans filtre : six
variantes. `--case edited --case editing` cible l'édition et son arrêt sur l'ancien
monde ; aucun clic de GUI n'est simulé par ce pilote.

Hôte physique partagé : `-Prgn.testRegex=^rgn[.]studio-force-` sélectionne cinq
catégories arrêt/maintien/capacités/validité/ressources. Pour le changement du
vérificateur commun de corps et des paramètres explicites, ses régressions
directes sont `^rgn[.]studio-[efj]` (quinze forces/parcours/éditions) et, côté
kernel, `^rgn[.][emnpk]` (vingt-et-un exécution/mouvements/navigation/phases/package)
puis `^rgn[.]sequence-` (cinq). C'est le lot ciblé, pas une campagne de tous les
providers, stratégies ou rendus. Après une modification limitée au freinage ou
au calcul stationnaire, rejouer seulement forces et `^rgn[.]navigation-journeys$`
si son intégration est touchée, sans répéter tout ce lot.

Sous Linux, la cible optée `rgn.studio-force-sanitized` accepte `stopping
maintenance capabilities validity resources`, une catégorie par invocation.
Les dix catégories parcours/éditions restent dans `rgn.studio-journey-sanitized`.
Kernel importé non instrumenté ; ses cinq catégories par composant exécution,
mouvements, navigation, phases et séquence utilisent les cibles instrumentées
existantes (vingt-cinq), sans test package instrumenté artificiel.
Le CLI `rgn.studio-force profile <répétitions-positives>` joue arrêt et quarante
ticks explicites par simulation, imprime les compteurs et n'écrit aucun fichier.
Pilote, limites, versions, mesures et FlameGraph de référence :
[preuve native](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#free-control-native). Aucun de ces tests
sans GPU ne qualifie la scène Volume visible ou un clic de son interface.

Migration du consommateur Studio vers NavigationBuilder : seulement
`-Prgn.testRegex=^rgn[.]studio-[ej]` (dix parcours/éditions), puis les dix catégories
de `rgn.studio-journey-sanitized` dans l'arbre Linux existant. Le kernel et l'hôte
physique inchangés ne demandent pas leur campagne. Compiler le renderer qui
consomme JourneyReport. Pour les effets visibles de cette migration, le pilote
`journey_desktop.py --case forward --case interruption --case edited` sélectionne
trois scénarios au lieu des six ; captures à inspecter. Profil et périmètre :
[composition commune](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#shared-composition).

Raccord Volume de Studio : cinq catégories `^rgn[.]studio-volume-`
(`geometry journeys interruption edits resources`) et réglages
`^rgn[.]studio-settings$`. Les régressions directes scène/parcours/éditions sont
`^rgn[.]studio-[ejp]` (quinze). En argument direct de CTest, le scope réuni est
`^rgn\.(studio-(edit|journey|preview|settings|volume))` (vingt-et-un).
Le partage de l'hôte renommé SceneWorld requiert aussi les cinq catégories
de chacun des consommateurs natifs `journey`, `execution`, `navigation`, `phase`
et `sequence` : vingt-cinq, sans campagne des autres providers/algorithmes.
Les mêmes vingt-cinq catégories kernel sont instrumentées sous Linux.
`rgn.studio-volume-sanitized` ajoute les cinq catégories Volume ; parcours/éditions
restent dans `rgn.studio-journey-sanitized`. Les objets du modèle instrumenté sont
partagés entre les trois exécutables Studio, pas recompilés dans chaque cible.
Ses cinq forces sont aussi rejouées après ce regroupement CMake, soit vingt
catégories du modèle, avec kernel importé instrumenté séparément.
Le CLI opté `rgn.studio-volume profile <répétitions-positives>` inclut scène,
provider, parcours réel et huit ticks de maintien vérifiés, sans écriture implicite.
Le même `journey_desktop.py` accepte `--domain volume` et filtre `--case` : cinq
scénarios Volume, six Ground par défaut. L'état d'édition Volume en attente est
couvert nativement, pas par une capture à frame fixe. Après un changement du cycle
de fenêtre seulement, cibler ces scénarios et `desktop_smoke.py` ; aucune campagne
kernel/modèle. Preuves et limites : [Volume Studio](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#volume-studio).

Pour le seul refus source avancée + mouvements distincts dans NavigationBuilder,
utiliser `^rgn[.]navigation-selection$` et `^rgn[.]kernel-build-contract$` si le header
est clarifié. La même catégorie `selection` de `rgn.navigation-sanitized` couvre
les deux ordres de setters et les choix vides/non vides ; aucun parcours ou
provider inchangé n'est relancé pour ce contrôle d'entrée.

Catalogue immuable T13 : `^rgn[.][cmk]`
sélectionne cinq catégories catalogue, cinq régressions de l'interpréteur et le
package (onze CTests). Les cinq catégories de `rgn.catalogue-sanitized` sont
optées sous Linux. Réutiliser les arbres Windows/Linux et SDK configurés ; aucun
parcours Studio ou campagne Ground/Volume complète pour ce propriétaire ajouté.
Le seul déplacement de MovementChoice de planning vers movement utilise
`^rgn[.][ck]` (cinq catalogue et package) puis les consommateurs installés, sans
nouvelle campagne physique puisque type, représentation et comportement restent identiques.

Résolution T13 : `^rgn\.(profile-|catalogue-|navigation-|kernel-build-contract$)`
en CTest direct ; via le batch Gradle Windows utiliser les expressions séparées
`^rgn[.]profile-`, `^rgn[.]catalogue-`, `^rgn[.]navigation-` et
`^rgn[.]kernel-build-contract$` (seize tests au total). La famille phase partage
l'initiale p : ne pas utiliser `^rgn[.][pcnk]`. Les cinq catégories profile sont
instrumentées sous Linux. Les tests Studio attendent leur migration réelle.
Sous Windows, CTest prépare le PATH des tests du noyau depuis le compilateur
configuré. Pour le consommateur de package lancé séparément, préfixer son
PATH avec le répertoire du compilateur. Passer `--timeout 30` à CTest.

Migration Studio T13 et retrait de MovementRegistry : seize tests Studio,
`^rgn\.(studio-(journey-|edit-|volume-|settings$))` en CTest direct : cinq
parcours, cinq éditions, cinq Volume et les réglages. Compiler aussi le renderer,
puis ses trois scénarios `forward`, `interruption`, `edited` pour chaque domaine.
Linux instrumente les dix catégories parcours/éditions dans
`rgn.studio-journey-sanitized` et les cinq Volume dans
`rgn.studio-volume-sanitized`. Le retrait natif utilise seulement
`^rgn\.(movement-|profile-|kernel-build-contract$)` (onze tests), avec les deux
SDK/consommateurs existants. Aucun autre algorithme/provider inchangé n'est testé.
Les allocations du profil persistent jusqu'à sa retraite ; les tests de refus
du planner comparent au stockage de ce profil, puis vérifient la libération à
la destruction de son propriétaire. Le grant de préparation du profil est public
et distinct du grant physique ; une édition ne renouvelle jamais ce dernier.

Première unité T15, contrats de graphe et lots immuables :
`^rgn\.(search-change-|kernel-build-contract$)` en CTest direct (six tests :
cinq canonicalisation/révisions/vies/ressources/isolation et package). La cible
Linux optée `rgn.search-change-sanitized` accepte `canonical revisions lifetime
resources isolation`, une catégorie par appel. Réutiliser les arbres et SDK,
compiler/exécuter les deux consommateurs installés. Pas de campagne recherche,
providers ou Studio inchangés. Ce scope ne qualifie pas encore LPA* ou la
coordination ; le prototype Python reste une expérience de conception séparée.

Session LPA* T15 : cinq `^rgn[.]incremental-`, cinq `^rgn[.]search-change-`,
package et les seules invalidations A*/Dijkstra pour leur map de refus partagée,
soit treize tests. CTest direct :
`^rgn\.(incremental-|search-change-|kernel-build-contract$|(search|dijkstra)-invalidation$)`.
Linux : `rgn.incremental-sanitized` accepte `repair updates resources validity
composition`, plus `invalidation` de `rgn.search-sanitized` avec/sans `dijkstra`.
Ne pas qualifier providers/mouvements/Studio par ces tests de planning. Réutiliser
les SDK et consommateurs installés ; les campagnes des composants inchangés
restent exclues.

Préparation commune T15 :
`^rgn\.(navigation-(selection|journeys|validity|resources|repaired-preparation)$|kernel-build-contract$)`
en CTest direct (six tests). Linux instrumente ces cinq catégories navigation
avec `rgn.navigation-sanitized`. Le cas réparé exerce LPA* puis le même
préparateur physique sur une fixture à IDs fixes ; pas une qualification des
adaptateurs révisables Ground/Volume. Recompiler les consommateurs installés
dans leurs SDK/arbres existants. Pas de campagne des composants inchangés.

Incidence/native MovementSearchGraph T15 : cinq `rgn.movement-graph-` catégories
`ground volume repair resources validity`. Régressions directes : trois journey
`lattice composition validity`, trois volume-movement `generation validity
resources`, volume-search `anchors`, navigation `selection repaired-preparation`,
package ; soit quinze CTests par OS. Regex direct :
`^rgn\.(movement-graph-|journey-(lattice|composition|validity)$|volume-movement-(generation|validity|resources)$|volume-search-anchors$|navigation-(selection|repaired-preparation)$|kernel-build-contract$)`.
Linux instrumente les cinq catégories de `rgn.movement-graph-sanitized`.
Réutiliser SDK/consommateurs/arbres. Les versions partagent une même source
canonique ; les tests ne prouvent aucune correspondance après remesh.

Optimisation des variantes de prédécesseurs Volume T15 : trois catégories
graphes `volume repair resources`, trois `volume-movement` `generation validity
resources` et package, soit sept tests par OS :
`^rgn\.(movement-graph-(volume|repair|resources)$|volume-movement-(generation|validity|resources)$|kernel-build-contract$)`.
Linux instrumente les trois catégories graphes correspondantes. Avant mesure,
enrichir l'oracle de propositions avec V=1/2/4, hostState/vitesses distincts et
horizons de génération différents ; conserver les mêmes fixtures compilées
pour les deux captures comparables de `repair`. Pas de nouveau cache retenu,
de rebuild provider ou de SDK copié. Les sorties exactes/actions/états/coûts,
mémoire et crédits se comparent séparément du timing Debug et des flammes.

Frontières snapshots/autorité avant le raccord public T15 : cinq catégories
`rgn.navigation-snapshot-admission`, `rgn.navigation-snapshot-interruption`,
`rgn.navigation-snapshot-receipts`, `rgn.navigation-snapshot-isolation`,
`rgn.navigation-snapshot-lifetime` dans le binaire navigation existant. Scope :
`^rgn[.]navigation-snapshot-`, puis les mêmes cinq arguments de
`rgn.navigation-sanitized` sous Linux. Tests uniquement : pas de réinstallation
de SDK, de campagne des providers/Studio inchangés ou de nouveau profil CPU.
Ces scénarios caractérisent les contrats actuels avec un graphe physique de
test à IDs stables et l'hôte appliquant des forces ; ils ne livrent ni l'API
NavigationSession proposée ni une coordination multi-agent ou un remesh.

Arrondis et bornes non nulles LPA* T15 : reproduire d'abord le témoin dans
`rgn.incremental-validity`, puis les cinq `^rgn[.]incremental-` après correction
du noyau. Régressions directes h=0 : `rgn.movement-graph-repair` et
`rgn.navigation-repaired-preparation`, plus package, soit huit CTests par OS.
Linux instrumente les cinq catégories incremental existantes, sans campagne des
générateurs/Studio inchangés. Réutiliser SDK/consommateurs seulement si le runtime
ou ses contrats installés changent ; aucune copie de SDK ou collecte implicite.

Terminaison A* statique sous arrondis T15 : reproduire d'abord le témoin dans
`rgn.search-paths`, avec Dijkstra comme contrôle. Après correction du noyau
BestFirst partagé : cinq search, cinq dijkstra, navigation selection/journeys et
package, soit treize CTests par OS. Les adaptateurs natifs Ground/Volume et les
graphes de mouvements déclarent h=0 ; pas de campagne de génération ou Studio.
Linux instrumente les cinq catégories search pour chaque stratégie. Réutiliser
arbres et SDK/consommateurs installés ; conserver le refus initial et les
comparaisons h=0 avant/après, sans promesse de performance CPU.

Section de ressources incrémentales P12 T15 : trois catégories navigation
`configuration-incremental-resolution`, `configuration-incremental-permissions`,
`configuration-incremental-snapshot`. Régressions directes : navigation
`configuration` et `selection`, profils `resolution lifetime integration`, package.
Soit neuf CTests par OS, regex CTest direct :
`^rgn\.(navigation-(configuration(-incremental-(resolution|permissions|snapshot))?|selection)$|profile-(resolution|lifetime|integration)$|kernel-build-contract$)`.
Linux instrumente les quatre catégories de configuration avec
`rgn.navigation-sanitized` et les trois profils avec `rgn.profile-sanitized`.
Réutiliser les arbres, SDK et consommateurs installés. Aucune campagne des
solveurs, physique, providers ou Studio inchangés ; ce lot ne qualifie pas encore
buildSession ni les refus du service incrémental en l'absence de cette section.

Raccord haut niveau T15 : cinq catégories `rgn.navigation-session-`
`native selection ownership authority resources`, sur le builder effectif,
Ground/Volume et l'hôte physique. Régressions directes : navigation configuration,
selection, validity, resources, repaired-preparation, cinq snapshot, profils
integration, package ; soit dix-sept CTests par OS. Regex CTest direct :
`^rgn\.(navigation-(session-|configuration$|selection$|validity$|resources$|repaired-preparation$|snapshot-)|profile-integration$|kernel-build-contract$)`.
Linux instrumente les cinq catégories du raccord et les cinq snapshots, avec
le même kernel instrumenté. Les inputs possédés des plans statiques nécessitent
leurs contrôles validity/resources, sans campagne des solveurs/providers inchangés.
Réutiliser arbres/SDK/consommateurs. Ce scope ne qualifie pas le remesh, les
départs mobiles LPA*, D* Lite/D*, une coordination ou la physique Minecraft.
Le CLI opté `rgn.navigation-session-contracts profile <répétitions-positives>`
répète le lot native : fixtures/providers, génération, trois épisodes et arrivée
observée Ground/Volume, avec copie du chemin. Ne pas l'annoncer comme un timing du
solveur seul. Une capture FlameGraph bornée et trois timings natifs servent de
référence de composition, sans gain comparatif revendiqué.

Domaine additif T15 avant D* Lite : quatre catégories privées `rgn.cost-`
arithmetic/order/range/resources. Régressions directes : cinq search, cinq
dijkstra, cinq incremental, cinq phases, cinq navigation-session, navigation
selection/journeys/repaired-preparation/validity/resources, cinq snapshot et package,
soit 40 CTests par OS (les snapshots consomment aussi la fixture Line étendue).
Regex direct : `^rgn\.(cost-|((search|dijkstra)-(paths|identities|resources|invalidation|composition)$)|incremental-|phase-|navigation-session-|navigation-(selection|journeys|repaired-preparation|validity|resources)$|navigation-snapshot-|kernel-build-contract$)`.
Linux instrumente les mêmes propriétaires numériques/physiques touchés : quatre
cost, dix search/dijkstra, cinq incremental, cinq phases, cinq session et les trois
navigation ciblées, complétées par validity/resources et les cinq snapshots.
Réutiliser SDK/consommateurs et arbres existants. Oracle
indépendant basé sur bitset et Bellman-Ford, témoin Python Fraction ; pas de
campagne des providers ou du rendu. Ce lot ne livre pas encore D* Lite.

D* Lite T15 : cinq catégories `rgn.dstar-lite-` repair/moving-start/updates/
resources/composition. Régressions du propriétaire partagé : cinq incremental,
navigation-session native/native-dstar/selection/resources, navigation repaired-preparation
et package, soit seize CTests par OS. Linux instrumente les cinq D* Lite,
cinq incremental et les cinq navigation/session directement touchés.
SDK et consommateurs existants réutilisés. Pas de campagne entière, pas de
qualification du départ physique mobile par les seuls tests du solveur.

Départ mobile NavigationSession T15 : cinq catégories `mobile-native`,
`mobile-identities`, `mobile-resources`, `mobile-authority`, `mobile-composition`
dans le binaire session existant. Régressions : ses six catégories antérieures,
D* Lite moving-start/updates/resources, navigation repaired-preparation et package,
soit seize CTests par OS. Linux instrumente les quinze catégories hors package.
Pas de campagne providers/Studio ou des solveurs statiques inchangés ; réutiliser
arbres/SDK/consommateurs. Les parcours natifs doivent réellement progresser,
réparer depuis un autre état complet puis exécuter, sans projection de pose.

D* original T15 : cinq catégories `rgn.dstar-` repair/moving-start/updates/
resources/composition dans le binaire incrémental de comparaison existant.
Régressions : cinq incremental, cinq dstar-lite, trois parcours session
native-dstar/native-original/mobile-original, mobile-native,
session selection/ownership/resources et package, soit 23 CTests par OS.
Linux instrumente les 22 hors package.
Les essais D* doivent ajouter actions parallèles, présence/suppression et lots
locaux complets ; oracle exact indépendant, pas simple comparaison à D* Lite.
Réutiliser arbres/SDK/consommateurs ; pas de campagne providers/Studio/statique.


Pour le transport du champ de destination T167, construire
`rgn_java_destination_field_contract`, `rgn_java_steering_contract` et
`rgn_java_steering_phase_contract` dans les arbres Windows/Linux existants.
Cibler `^rgn[.]java-(destination-field-|steering(-phase)?-contract)`.
Les cinq catégories nouvelles sont Ground, Volume, durée de vie, validité
et ressources. Les parcours imposent plusieurs actions dirigées à coût nul,
comparent la préférence au déplacement de chaque action et font lire une
seule table par deux corps compatibles. Les refus couvrent les observations
et mondes périmés, les données manquantes, la déconnexion physique, les quotas
de construction et les crédits propres aux lecteurs. Fermer le premier
handle avant de lire le second. Rejouer `rgn.movement-graph-flow-field` pour
le service natif consommé. Compléter ce scope C avec les contrats JVM
ci-dessous pour qualifier la préparation physique.

Pour la façade T167, cibler :rgn-java-bindings:testDestinationFieldJava et
:rgn-java-bindings:testDestinationFieldPackage sur Windows/Linux x64, avec
FFM régénéré depuis l'en-tête courant et le transport recompilé. La seconde
tâche réutilise le précontrôle de BindingPackageContract et exécute uniquement
DestinationFieldContract. Cinq catégories : Ground, Volume, propriétaires/
callbacks, validité/ressources et préparation physique des deux gabarits.
Le cas stationnaire distingue le changement de vitesse d'une arrivée.
Cibler aussi ^rgn[.]incremental-destination-(routes|resources)$ pour les oracles
natifs exacts. Les tests de préparation n'appliquent aucune commande.


Portée historique T168, avant le retrait C66. Le banc utilisait
`rgn_java_profile_request_contract` et les contrats transport
Ground/Volume/mixte avec
`^rgn[.]java-(profile-request-|ground-contract$|volume-contract$|mixed-contract$)`
dans les arbres Windows/Linux existants. Cinq catégories et trois régressions.
JVM : `:rgn-java-bindings:testProfileRequestJava` et
`:rgn-java-bindings:testProfileRequestPackage`, avec FFM régénéré et transport
recompilé. Le paquet exécute seulement ce lot après son précontrôle. Les helpers
Volume/mixte/orienté sont appelés sans lancer leurs campagnes entières depuis
cette tâche. Pour le créateur commun modifié, ajouter les régressions directes
`testGroundJava`, `testVolumeJava`, `testMixedJava`, `testGroundSessionJava`,
`testSteeringJava`. Pas de campagne Studio/Paper ni des autres produits.


Portée historique du transport de mouvements T169, avant le retrait C65.
Le banc autonome utilisait les cibles
`rgn_java_movement_request_contract`, `rgn_java_profile_request_contract`,
`rgn_java_contract`, `rgn_java_volume_contract`, `rgn_java_mixed_contract`.
Cibler `^rgn[.]java-(movement-request-|profile-request-|ground-contract$|volume-contract$|mixed-contract$)`
dans les arbres Windows/Linux, puis `^rgn[.]profile-` dans le noyau.
Cinq nouvelles catégories, cinq régressions T168, trois domaines et cinq
contrats natifs : 18 CTests par OS. Cette portée C ne valide pas encore la
façade Java/DSL ni le paquet installé de T169.


Pour terminer T169 côté Java, cibler `:rgn-java-bindings:testMovementRequestJava`
et `:rgn-java-bindings:testMovementRequestPackage` sur Windows/Linux x64,
FFM régénéré. Cinq catégories : sélection, objectifs/physique, génération,
ressources/propriété, compositions. Le paquet ne lance que ce lot après son
précontrôle. Les helpers des corpus Volume/mixte/orienté sont réutilisés ;
les vues planning/live et leur publication restent distinctes dans les trois
réparations. Régressions directes du profil/erreur communs :
`testProfileRequestJava`, `testGroundJava`, `testVolumeJava`, `testMixedJava`,
`testGroundSessionJava`, `testSteeringJava`. Le générateur se qualifie avec
`-Prgn.jextractArgumentBytes=1` (refus attendu), puis sans cette limite réduite
avec le même SDK local ; conserver toute la sélection FFM. Aucun téléchargement
n'est effectué par le task et aucun autre produit n'est inclus dans cette portée.


Pour le raccord C des sections T170, construire rgn_java_section_request_contract
et les contrats directs T168/T169/Ground/Volume/mixte. Cinq catégories :
resolution, permissions, resources, lifetime, integration. La lecture publique
inspecte valeurs/provenance sans pointer sur un rapport local ; ses clés/poids
restent empruntés au profil. Cibler
`^rgn[.]java-(section-request-|profile-request-|movement-request-|ground-contract$|volume-contract$|mixed-contract$)`.
Réutiliser les deux arbres existants. Cette portée C ne qualifie ni les records
Java à venir ni tous les parcours de suivi orienté/évitement ; T170 reste ouverte.


Pour le raccord Java T170, cibler testSectionRequestJava et testSectionRequestPackage
sur Windows/Linux après génération FFM depuis le même en-tête. Cinq catégories :
permissions, valeurs/propriété, ressources, effets physiques, compositions/réparation.
Réutiliser les helpers Volume/mixte/orienté ; leurs appels ciblés ne lancent pas
leurs campagnes entières. Régressions directes : testProfileRequestJava,
testMovementRequestJava, testGroundJava, testVolumeJava, testMixedJava,
testGroundSessionJava et testSteeringJava. Les plafonds de copies de rapport
sont distincts du wire d'entrée et des quotas de tables natives ; un refus
après résolution doit détruire le fils et conserver le travail natif.
Pas de campagne Studio/Paper ni de solveurs hors des réparations directement
affectées. Le paquet installé rejoue uniquement le nouveau contrat et son
précontrôle, avec les mêmes produits installés réutilisés.

Pour le dernier raccord T170 des phases locales depuis profil, cibler les
cinq catégories `^rgn[.]java-profile-steering-` et les deux contrats
`^rgn[.]java-steering(-phase)?-contract$`, ainsi que les cinq
`^rgn[.]java-section-request-`. Vérifier le modèle sélectionné, les réglages
résolus, l'effet d'une population courante, les refus physiques/quotas,
la fermeture du profil, la réentrance et les continuations de l'autorité
existante. Reprendre ensuite les tâches JVM ciblées correspondantes avec
les déclarations FFM régénérées ; aucune campagne Studio/Paper globale.

Pour le noyau de spline naturelle T171, cibler les cinq catégories
`^rgn[.]smoothing-natural-(geometry|numeric|physics|resources|composition)$`,
puis les régressions directes `^rgn[.]smoothing-(catmull-|gradient-|chain|validity|configuration)`
et `rgn.navigation-smoothing-native-integration`. Vérifier les dérivées
réalisées et conditions de bord, le déplacement minimal borné, les refus du
corps/modèle, les quotas et le rollback. Pas de campagne entière du kernel
ou Studio. Le transport C/Java est une unité ultérieure de T171, non qualifiée
par ces seuls tests C++.

Pour le [lissage adaptatif](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#adaptive-smoothing), relier
`rgn.smoothing-contracts`, `rgn.navigation-smoothing-contracts`,
`rgn.navigation-profile-contracts` et `rgn.native-regional-contracts`.
Les cinq cas `^rgn[.]smoothing-adaptive-` couvrent la B-spline, les coûts,
la sélection, la protection physique et les limites de composition. Le
périmètre complet du lot utilise ce filtre CTest.

```text
^rgn[.](smoothing-|navigation-smoothing-|navigation-profile-.*compos|native-regional-(scale-ground|streaming-revision-barrier|streaming-recovery-volume)$)
```

Exécuter `:rgn-java-bindings:testAdaptiveSmoothingJava`,
`:rgn-java-bindings:testNaturalCubicJava`,
`:rgn-java-bindings:testProfileCompositionJava` et le contrat CTest
`rgn.java-jni-exports`. Le nouveau contrat exerce le builder composé et
les quatre sélections depuis le plan natif. Les chaînes fixes et le terrain
régional font partie des régressions directes.

Pour le transport naturel T171, cibler les cinq catégories du nouveau contrat
C/Java naturel (mathématiques/réalisation, refus, profils, ressources, composition),
puis les régressions C section-request, Ground/Volume/Mixed et leurs façades
Java directes concernées. Vérifier aussi la surcharge contrainte d'emprunt.
Les mêmes scénarios Java doivent passer via les paquets installés Windows/Linux,
avec le rejet explicite d'une version d'ABI incompatible avant toute navigation.
La mise à jour du kernel installé réutilise les arbres/paquets existants ; pas
de campagne globale Studio/Paper ni nouvelle copie de SDK à chaque essai.

T171 transport qualifié : `:rgn-java-bindings:testNaturalCubicJava` et
`:rgn-java-bindings:testNaturalCubicPackage` exercent les cinq catégories,
`:rgn-java-bindings:testNativeAbiJava` le rejet de l'ancienne version dans une
VM distincte (fixture `rgn_java_abi_mismatch`, jamais installée).
Régressions : `testSectionRequestJava`, `testSectionRequestPackage`,
`testVolumeJava` ; CTest :
`^rgn[.]java-(section-request-|ground-contract$|volume-contract$|mixed-contract$)`.
Après construction ciblée explicite de `rgn_kernel`, `rgn_java`,
`rgn_java_abi_mismatch`, `rgn_java_contract`, `rgn_java_volume_contract`,
`rgn_java_mixed_contract` et `rgn_java_section_request_contract`, les tâches JVM
peuvent exclure `:rgn-kernel:buildNative` et `:rgn-java-bindings:buildNative`
pour éviter la compilation globale. Exclure `generateFfm` seulement après sa
régénération jextract 25 réussie pour le header courant. Pour Linux simultané
avec Windows : `--project-cache-dir build/gradle/root/cache` (cache existant).

Pour la première unité T172 de gardes natives possédées, cibler les cinq
rgn.steering-guard-builder-{logic,validity,ownership,resources,composition},
puis ^rgn[.]steering-axes-(guard-|conditional-). Les contrats de transport
^rgn[.]java-steering(-phase)?-contract$ et les tâches Java steering ne sont
rejoués que si le format de garde ou sa consommation change.
Vérifier parenté/arité, scopes incomplets, faute mémorisée, publication unique,
survie après builder, grant exact et un crédit/octet de moins.
Une branche sélectionnée ne constitue pas une admission physique.

Le lot P01–P03 de T172 passe dans le binaire
`rgn.steering-guard-builder-contracts` et `rgn.steering-axes-contracts` :
`^rgn[.](steering-guard-builder-|steering-axes-(guard-|conditional-))`.
Onze CTests par OS, dans les arbres existants. L'argument resources affiche les
crédits/pics demandés de 5/16/32 nœuds ; pas de profilage runtime ou test Studio.
Le déplacement de la validation dans detail/ conserve son contenu logique et
le format filaire ; ne pas déclarer un nouveau contrat Java qualifié par ce lot.

Pour P04–P06 de T172, cibler cinq catégories
^rgn[.]steering-recipe-(axes|ownership|validity|resources|composition)$
et les régressions ^rgn[.]steering-guard-builder- et
^rgn[.]steering-axes-(axes$|composition$|validity$|guard-|conditional-).
Tester les sept pointeurs possédés, absence d'allocation de liaison, nouvelle
époque, rejet des clés/axes remplacés, travail/octet exacts, garde puis registre.
Aucun format ABI n'est modifié par la seule unité native ; les bindings et
parcours physiques d'ensemble restent à qualifier dans T172.

P04–P06 raccord physique : rgn.steering-execution-guarded-phase utilise les
gardes possédées et deux recettes/liasons locales jusqu'à la préparation, puis
détruit ces objets avant les effets observés. Vérifier Ground, Volume et refus
du balayage intérieur. Rejouer aussi les quatre conditional-* du même binaire.

P04–P06 sont qualifiés avec les cibles rgn.steering-recipe-contracts,
rgn.steering-guard-builder-contracts, rgn.steering-axes-contracts et
rgn.steering-execution-contracts dans les arbres existants. Scope final :
`^rgn[.](steering-recipe-|steering-guard-builder-|steering-axes-(axes$|composition$|validity$|guard-|conditional-)|steering-execution-(guarded-phase$|conditional-))`.
Vingt-quatre CTests par OS. resources/ownership du binaire recette affichent
les octets/crédits et la taille inline ; ce n'est pas du temps CPU ou du RSS.
Pas de qualification Java de recette déduite de cette unité native.

Les validations historiques P07–P09 ciblaient cinq catégories C/Java des
recettes : axes/valeurs, ownership/thread, validité/fraîcheur, ressources
exactes, composition multi-axes/spring. Tester refus des clés contradictoires
ou malformées, bloc manquant, travail/octet de moins et survie des inputs.
Scopes CTest : ^rgn[.]java-steering-recipe- et régression
^rgn[.]java-steering(-phase)?-contract$. Java : testSteeringRecipeJava et
testSteeringRecipePackage, puis testSteeringJava. Réutiliser arbres et paquets
Windows/Linux ; régénérer FFM pour les ajouts ABI. La préférence seule ne
qualifie pas les phases/profils physiques, qui restent au lot suivant.

P07–P09 transport qualifié via rgn_java_steering_recipe_contract (C++ consommant
l'ABI C, dont thread étranger), cinq CTests et les deux régressions C existantes
par OS ; testSteeringRecipeJava/Package + testSteeringJava Windows/Linux.
Pas de nouveau scope physique tant que cette recette n'atteint pas preparePhase.

P10–P12 : nouveau SteeringRecipePhaseContract, cinq catégories (physics,
validity, ownership, resources, continuation), Java direct et paquet sur
Windows/Linux. Réutiliser ExecutionDriver et les fixtures de profil ; intégrer
les accélérations, conserver les reçus de frontière et tester le grant restant.
Cibler testSteeringRecipePhaseJava/Package ; régressions testSteeringRecipeJava,
testProfileSteeringJava/Package, testSteeringJava et CTests
^rgn[.]java-(steering(-recipe-.*|-phase-contract|-contract)|profile-steering-.*)$.
Pas de campagne Studio/Paper ; ni sélection durable de recettes annoncée.

P10–P12 qualifié : testSteeringRecipePhaseJava/Package passe cinq catégories
sur les deux OS. Les quatre nouvelles entrées C sont exercées par ces appels
FFM ; 12 CTests vérifient les consommateurs de transport existants. Les
régressions Java ciblées ci-dessus passent aussi. Le scénario de continuation
périmée s'arrête depuis un reçu de freinage indépendant ; ce n'est pas une
tentative automatiquement renouvelée. Evitement testé sur son plan déclaré,
pas de garantie ORCA non planaire ou de qualification Studio/Paper.

T172 P13 organisation Java, première unité : BindingRuntimeContract, cinq
catégories chargement/ABI, statuts, valeurs, durée de vie, contrôles natifs.
Cibler testBindingRuntimeJava/Package et testNativeAbiJava, puis régressions
testSteeringRecipePhaseJava et testDimensionJava (valeurs/transports communs).
Qualifier le consommateur client PlayerInputContract hors serveur. Vérifier
l'absence de rgn/PlanarControls.class et la présence de son nouveau package
dans chaque JAR ; pas de build natif global ou campagne serveur/Studio.

P13 premier lot qualifié : testBindingRuntimeJava/Package, testNativeAbiJava,
testSteeringRecipePhaseJava et testDimensionJava passent Windows/Linux.
Le runner Minecraft --check-client-input passe ses cinq catégories par OS ;
build_connected_client compile aussi Fabric avec les JAR locaux vérifiés,
sans serveur. Vérifications structurelles : ancien type absent du classpath/
JAR, corps loader/huit conversions et vingt associations C inchangés.
Ces contrôles ne terminent pas la migration des 63 autres fichiers racine.

P14 valeurs communes : compiler tous les consommateurs Java actifs ; cibler
testBindingRuntimeJava/Package (cinq catégories et absence des anciens types),
testNativeAbiJava, testDimensionJava, testGroundParityJava/testVolumeParityJava/
testMixedParityJava et testSteeringRecipePhaseJava/Package sur Windows/Linux.
Ce sont les valeurs, conversions et leurs parcours directs, pas une campagne
SDK/Studio entière. Les probes natifs de parité existants sont réutilisés.
Minecraft : --check-client-input et compilation Fabric ciblée ; contrat de
transport Paper hors serveur si ses sources consomment les types déplacés.
Aucun ajout de test pour recopier les accesseurs des records.

P14 qualifié : les tâches ci-dessus passent sur les deux OS, dont parité
Java/C dans les trois domaines et absence des six anciennes classes dans
les paquets. --check-client-input --check-contract --build-player-adapters
valide les consommateurs Minecraft modifiés, hors serveur. Huit fichiers
formatés en mode Java ; cinq composantes de records et vingt noms/ordre
de statuts préservés, codec triangle inchangé. Pas de nouvelle campagne native.


T172 P15 : organisation smoothing, Contact/MovementPhase et adaptations internes.
Cibler testNaturalCubicJava/Package, testSectionRequestJava/Package,
testBindingRuntimeJava/Package, testGroundParityJava, testVolumeParityJava,
testMixedParityJava et testSteeringRecipePhaseJava/Package, Windows/Linux.
La compilation des source sets actifs détecte les frontières de package.
Conserver les essais existants de pass emprunté, erreur callback, reentrance et
quotas ; vérifier les anciennes classes absentes du JAR. Minecraft hors serveur
si ses types de phase/contact changent. ABI C inchangée, pas de build natif global.


P15 qualifié : ces onze tâches passent sur les deux OS. NaturalCubic vérifie
aussi le borrow depuis un autre thread ; BindingRuntime constate les anciens
noms absents et le refus de contact inconnu. Les contrats Minecraft hors serveur
et compilation Paper/Fabric passent aussi. Constructeur/opérations du pass
emprunté conservés par comparaison normalisée ; onze fichiers Java formatés.
Aucun calcul ou ABI C modifié, donc pas de nouvelle campagne native.


T172 P16 organisation steering : compiler main/bindingContract ; cibler
testSteeringCompositionJava/Package, testSteeringRecipeJava/Package,
testSteeringRecipePhaseJava/Package, testProfileSteeringJava et
testBindingRuntimeJava/Package sur Windows/Linux. Gardes : choix composés,
profondeur/quota, valeurs, validité et effets natifs. Recettes : cinq catégories
existantes, nouveau refus de recette externe et absence des anciens noms.
Les intégrations Minecraft concernées sont compilées/vérifiées hors serveur.
Aucun changement C/ABI ou campagne native globale.

Le runner SteeringComposition réutilise les assertions existantes de
SteeringContract et les cibles directement affectées par le codec ; il n'ouvre
pas les campagnes Following/OrientedFollowing/formation du point d'entrée
SteeringJava. Cinq catégories composition : valeurs/axes, validité, ressources,
gardes, extensions. Le runner direct et paquet sont explicites dans Gradle.


P16 qualifié : neuf tâches ciblées distinctes par OS, dont les variantes
composition/recette/phase/runtime en paquet. Quatre tâches composition/runtime
relancées après la dernière simplification. Recette étrangère refusée avant
callbacks, branches de garde immuables, anciens noms absents des JAR.
Corps de conversions et de création/inspection/cleanup conservés par comparaison
normalisée ; 24 codes d'issues identiques. Contrats Minecraft hors serveur et
compilation Paper/Fabric passent sur les deux OS. Aucun source natif/ABI changé.


T172 P17 cibles/modes/observation/snapshot : testSteeringModesJava/Package
(réutilise SteeringPhaseContract et FlockBatchContract), puis
testSteeringCompositionJava/Package, testGroupJava,
testSteeringRecipePhaseJava/Package et testBindingRuntimeJava/Package.
Compiler main/bindingContract et consommateurs Minecraft modifiés, hors serveur.
Cinq catégories : valeurs/préférences, effets Ground/Volume, validité/fraîcheur/
callbacks, ownership/thread/close/objets étrangers, ressources/batches/preuves.
Pas de campagne Following/OrientedFollowing/Studio ni de reconstruction native.


P17 ajoute testDestinationFieldJava : le champ de destination consomme le même
encodage Observed que FieldSteering, déplacé dans le codec commun SteeringWire.


P17 qualifié : dix tâches ciblées distinctes passent Windows/Linux, avec modes/
composition/recettes/runtime aussi en paquets isolés. Métadonnées owner absent/
zéro, snapshot étranger refusé et anciens noms absents des JAR sont vérifiés.
Corps des modes, cibles, snapshot, codecs et protocoles physiques conservés
par comparaison normalisée. Minecraft client/Paper hors serveur et compilation
Paper/Fabric passent sur les deux OS ; 19 fichiers Java formatés. Aucun nouveau
build natif ou campagne Studio/Following/OrientedFollowing.


T172 P18 propriétaire commun réellement modifié : 21 tâches Java ciblées/OS.
OwnerAccessJava/Package (5 catégories borrows/threads/erreurs/travail/transfert),
FollowingOwnersJava/Package (réutilise Following/OrientedFollowing), GroundJava,
GroundParityJava, VolumeParityJava, MixedParityJava, GroundSessionJava,
RegionalRouteJava, GroupJava, SteeringRecipePhaseJava/Package,
SteeringModesJava/Package, BindingRuntimeJava/Package, NaturalCubicJava,
SectionRequestJava, MovementRequestJava, ProfileSteeringJava.
Le scope est plus large que le rangement précédent parce que tous ces
consommateurs partagent le plan, l'exécution et les callbacks déplacés.
Arbres/paquets/probes natifs existants réutilisés ; pas de campagne C++/Studio.
Compiler et qualifier Minecraft hors serveur, dont les imports de contrats
plan/exécution changent. Aucun nouvel algorithme ou budget de navigation ajouté.


P18 qualifié : les 21 tâches Java ciblées passent Windows/Linux ; OwnerAccess
direct/paquet relancés après les assertions de read/failure/lifetime.
Cinq catégories de scope, owners étrangers refusés, anciens noms absents des
JAR et parité C/Java vérifiés. Corps d'owners/adapters/conversions conservés
par comparaison normalisée ; six enums/38 codes C identiques. Minecraft hors
serveur et compilation Paper/Fabric passent ; 17 fichiers Java formatés.
Aucun source C++/ABI ou Studio modifié.


T172 P19 déclarations de mouvement : douze tâches Java ciblées/OS.
BindingRuntimeJava/Package, GroundJava, GroundParityJava, VolumeParityJava,
MixedParityJava, SteeringRecipePhaseJava/Package, SteeringModesJava/Package,
MovementRequestJava, SectionRequestJava. Compilation de tous les consommateurs.
Cinq catégories : valeurs, physique, refus/ressources, ownership/lifetimes,
composition/continuation. Vérifier les cinq anciens types imbriqués absents
des JAR ; codecs et cinq associations d'enums conservés. Minecraft modifié
hors serveur, arbres/paquets existants. Pas de reconstruction native/Studio.


P19 qualifié : douze tâches distinctes passent Windows/Linux, cinq anciens
types imbriqués absents des JAR, parités et effets physiques conservés.
Trois shapes de records, validation du plafond de trace, trois codecs,
cinq associations d'enums et 43 corps de consommateurs comparés à la base.
Minecraft client/Paper hors serveur et compilation des adaptateurs passent
sur les deux OS. Neuf fichiers Java formatés/vérifiés ; C++/ABI 4 inchangés.


T172 P20 phase physique/following orienté : seize tâches Java ciblées/OS.
BindingRuntimeJava/Package, SteeringRecipePhaseJava/Package,
SteeringModesJava/Package, FollowingOwnersJava/Package, ProfileSteeringJava/Package,
GroundParityJava, VolumeParityJava, MixedParityJava, GroundSessionJava,
MovementRequestJava et SectionRequestJava. Cinq catégories : valeurs/API,
effets/refus physiques, ressources, ownership/thread/callbacks, continuation/
profils/session. Vérifier les anciens noms absents des JAR, contrat Trajectory
sans FFM, mêmes corps de conversion/protocoles. Tous les consommateurs compilent.
Inspection des usages : aucun source platform-test ne consomme les trois types
déplacés ; adaptateurs inchangés, campagne Minecraft exclue pour ce lot.
Pas de campagne C++/Studio/rebuild natif.


P20 qualifié : seize tâches Java ciblées distinctes passent Windows/Linux.
Contrats publics sans FFM, trajectory sample/bounds refusés sur thread tiers
puis utilisables sur le thread callback, deux requêtes expirées refusées.
Owner complet et codecs préservés par audit normalisé, 26 corps consommateurs
conservés. Trois anciennes familles et leurs classes imbriquées absentes des
deux JAR ; huit fichiers Java substantiels formatés. Sources platform-test
inchangées, sans campagne C++/Studio/Minecraft ou reconstruction native.


T172 P21 coordination : huit tâches Java ciblées distinctes/OS.
BindingRuntimeJava/Package, GroupJava/Package, CoordinationJava/Package,
FollowingOwnersJava/Package. Cinq catégories valeurs/API, physique/refus,
ownership/thread, ressources/erreurs, composition/reçus. Coordination réutilise
FormationGroup et vérifie l'owner de protection ; Group garde ses parcours
Ground/Volume/Mixed et FollowingOwners les permis/protections physiques.
Anciennes familles/classes imbriquées absentes des JAR, signatures publiques
sans FFM ; corps de preuve/owner/codecs conservés. Minecraft modifié : trois
flags client/contract/adapters hors serveur. Arbres/paquets existants ; pas de
campagne C++/Studio ou reconstruction native.


P21 qualifié : huit tâches distinctes passent Windows/Linux après propriété
commune des populations/preuves. Évitement et son adaptation sans dépendance
coordination ; contrats publics/imbriqués sans FFM, anciens noms et classes
imbriquées absents des deux JAR. Corps de preuve/trace/owners/conversions et
huit autres consommateurs conservés ; quatre codes C d'état explicites.
Minecraft hors serveur et compilation adaptateurs passent sur les deux OS.
Douze fichiers Java substantiels formatés ; aucun rebuild C++/Studio.


T172 P22 demandes/configuration et choix de recherche : quatorze tâches/OS.
BindingRuntimeJava/Package, ProfileRequestJava/Package, MovementRequestJava/Package,
SectionRequestJava/Package, GroundJava, GroundParityJava, VolumeParityJava,
MixedParityJava, GroundSessionJava et RegionalRouteJava.
Cinq catégories valeurs/API, permissions/refus, ownership/version/copie,
quotas/diagnostics, physique/composition/réparation. Tous les consommateurs
compilent ; anciens types/chemins absents des JAR, 29 associations C déplacées
conservées. Minecraft modifié hors serveur (trois flags client/contract/adapters).
Réutiliser arbres/probes/paquets ; pas de campagne C++/Studio/rebuild natif.


P22 qualifié : quatorze tâches ciblées distinctes passent Windows/Linux.
Trois contrats et quatre codecs/rapports conservés par audit normalisé,
29 associations C identiques et 41 autres corps consommateurs conservés.
Contrats publics sans FFM ; sept anciennes racines/classes imbriquées et deux
enums Strategy absentes des deux JAR, sans alias. Dix-neuf fichiers Java
substantiels formatés ; C++/ABI 4 inchangés. Minecraft hors serveur et
compilation adaptateurs contrôlés sur les deux OS, sans campagne Studio/C++.


T172 P23 profil réellement modifié : vingt tâches ciblées distinctes/OS.
BindingRuntimeJava/Package, ProfileOwnerJava/Package, ProfileRequestJava/Package,
MovementRequestJava/Package, SectionRequestJava/Package, ProfileSteeringJava/Package,
SteeringRecipePhaseJava/Package, FollowingOwnersJava/Package, GroundParityJava,
VolumeParityJava, MixedParityJava et GroundSessionJava.
Cinq catégories valeurs/API-builder, thread/lifetime/propriété, réentrance/
exceptions, quotas/diagnostics, physique/transfert/réparation. Vérifier scope
pendant encodage hôte et callbacks, fermeture parent/enfant et profil/plan,
rapports possédés, anciens noms absents des JAR. Arbres/probes/paquets existants,
Minecraft modifié hors serveur ; aucun rebuild C++ ou campagne Studio.


P23 qualifié : vingt tâches distinctes passent Windows/Linux. Après correction
du refus structuré de phase, réexécution ciblée owner/phase puis tâches non
encore exécutées, sans refaire les huit runtime/requêtes déjà passées.
Cinq catégories de scope, collection hôte et callback natif, owner étranger,
transfert parent/enfant/profil/plan et parités vérifiés. Dix fichiers formatés ;
corps de résolution/descripteurs et 19 consommateurs conservés.
Aucun usage/modification platform-test constaté : campagne Minecraft exclue.
Pas de rebuild C++/Studio ; ABI 4 inchangé, anciens types absents des JAR.

T172 P24 préparation commune : quatorze tâches ciblées/OS :
BindingRuntimeJava/Package, GroundJava, GroundParityJava, VolumeJava,
VolumeParityJava, MixedParityJava, GroundSessionJava, ProfileRequestJava/Package,
ProfileSteeringJava/Package, RegionalRouteJava, DimensionJava.
Cinq catégories API/valeurs, physique/graphe/2D-3D, ownership/copie/thread,
quotas/refus et composition/profils/réparation. Auditer records/encodages/helpers
et consommateurs, anciens noms/classes imbriquées absents des JAR, API sans FFM.
Consommateurs Minecraft modifiés : vérification hors serveur avec les trois
flags client/contract/adapters, deux OS. Arbres/paquets existants ; pas de
campagne C++/Studio ou reconstruction native.

P24 qualifié : quatorze tâches ciblées distinctes passent Windows/Linux.
Quatre contrats, descripteurs/helpers et codecs/planner restants conservés
par audit normalisé ; 28 autres corps consommateurs préservés. Anciennes
classes et toutes leurs classes imbriquées absentes des deux JAR, API sans
FFM. Dix fichiers substantiels formatés, tokens/idempotence vérifiés.
Minecraft hors serveur et compilation adaptateurs passent sur les deux OS.
C++/ABI 4 inchangés ; pas de campagne Studio/Paper ou rebuild natif.

T172 P25 callbacks hôtes : seize tâches ciblées/OS, BindingRuntimeJava/Package,
GroundJava, VolumeJava, MixedJava, GroundSessionJava, RegionalRouteJava,
DestinationFieldJava, GroupJava, ProfileOwnerJava/Package, ProfileSteeringJava/
Package, GroundParityJava, VolumeParityJava, MixedParityJava.
Cinq catégories : données/contrats avant load, effets/refus/callbacks,
ownership/thread/réentrance, quotas/diagnostics et composition/réparations/
régions. Vérifier les anciennes familles absentes, API sans FFM, cinq codes
Region explicites, corps et arènes des adaptateurs conservés. Minecraft
modifié hors serveur sur les deux OS avec client/contract/adapters.
Pas de campagne C++/Studio ou rebuild natif ; arbres existants réutilisés.

P25 qualifié : seize tâches ciblées distinctes passent Windows/Linux, plus
Minecraft hors serveur et compilation des adaptateurs sur les deux OS.
Contrats, collecteur de faute, conversions/arènes et cinq codes Region conservés
par audit normalisé ; 44 autres corps consommateurs préservés. API sans FFM,
valeurs utilisables avant load, anciens hosts/classes imbriquées absents des
deux JAR. Onze fichiers substantiels formatés, tokens/idempotence vérifiés.
Aucun C++/ABI modifié, pas de campagne Studio/Paper ou reconstruction native.

T172 P26 entrées providers/préparation : dix-sept tâches ciblées/OS,
BindingRuntimeJava/Package, GroundJava, VolumeJava, MixedJava, DimensionJava,
GroundSessionJava, RegionalRouteJava, DestinationFieldJava, GroupJava,
ProfileRequestJava/Package, ProfileOwnerJava/Package, GroundParityJava,
VolumeParityJava, MixedParityJava. Cinq catégories : valeurs/API avant load,
physique/graphe/frames, propriété/copies/thread, quotas/erreurs et composition/
réparation/régions. Audit des corps/ordres/quotas, six codes Up et anciennes
familles/terminaux absents ; contrats publics sans FFM. Minecraft modifié
hors serveur avec client/contract/adapters sur les deux OS. Réutiliser
arbres/probes/paquets ; aucun rebuild natif ou campagne Studio.

P26 qualifié : dix-sept tâches ciblées distinctes passent Windows/Linux,
plus Minecraft hors serveur et compilation adaptateurs sur les deux OS.
Trois requêtes/records/factory, trois codecs, quatre corps transférés et six
codes Up conservés ; 46 autres corps consommateurs gardent leurs calculs.
Anciennes familles/classes imbriquées et terminaux retirés, contrat sans FFM,
valeurs avant load. Seize fichiers substantiels du module formatés, tokens/
idempotence vérifiés ; intégrations non formatées. C++/ABI 4 inchangés ;
pas de campagne Studio/Paper ou rebuild natif.

T172 P27 sessions : dix-huit tâches ciblées/OS, BindingRuntimeJava/Package,
GroundSessionJava, VolumeJava, MixedJava, GroupJava, RegionalRouteJava,
GroundParityJava, VolumeParityJava, MixedParityJava, FollowingOwnersJava/Package,
ProfileOwnerJava/Package, ProfileRequestJava/Package, SectionRequestJava/Package.
Cinq catégories : valeurs/contrats avant load, thread/propriété/fermeture,
snapshot/callback/exception, quotas/diagnostics et physique/composition/
réparation. Inspecter scopes réels et leur adoption/refus/destruction, identité
de l'autorité, corps/factories/cleanup/codecs conservés et six codes Disposition.
Contrats sans FFM, anciennes familles/classes imbriquées absentes des JAR.
Minecraft modifié hors serveur avec client/contract/adapters sur les deux OS.
Réutiliser arbres/probes/paquets ; pas de rebuild C++ ou campagne Studio.

P27 qualifié : dix-huit tâches ciblées distinctes passent Windows/Linux,
plus Minecraft hors serveur et compilation adaptateurs sur les deux OS.
25 signatures et corps complets des trois owners/factories/cleanup conservés,
treize records communs/domaines, codec et six codes Disposition audités ;
18 autres corps consommateurs préservés. Scopes réels/refus/adoption/close,
API sans FFM, valeurs avant load, anciens types/classes imbriquées absents.
Huit fichiers substantiels formatés, tokens/idempotence vérifiés.
C++/ABI 4 inchangés ; aucun serveur Paper, campagne Studio ou rebuild natif.

T172 P28 providers/profil spécialisé : reproducer sûr par GroundJava seul
avant migration (close pendant size/get, puis exception avant C), puis vingt
tâches ciblées/OS : BindingRuntimeJava/Package, GroundJava, VolumeJava, MixedJava,
GroundSessionJava, RegionalRouteJava, DestinationFieldJava, GroupJava,
ProfileOwnerJava/Package, ProfileRequestJava/Package, SectionRequestJava/Package,
FollowingOwnersJava/Package, GroundParityJava, VolumeParityJava, MixedParityJava.
Cinq catégories : API/valeurs, thread/propriété/réentrance, ressources/erreurs,
conversions/frames et réalisation/composition/réparation. Vérifier restauration
du pin sur exception, callbacks, parent/plan, corps/codecs conservés, anciens
types/terminaux JAR retirés et contrats sans FFM. Minecraft modifié hors serveur
avec client/contract/adapters sur les deux OS ; arbres/probes/paquets existants,
pas de rebuild C++ ou campagne Studio.

P28 qualifié : reproducer sûr échoue avant correction sur le pin manquant
(aucun appel avec pointeur libéré), puis GroundJava Windows passe seul et
les dix-neuf tâches restantes passent ; Linux vingt tâches ciblées passent.
Minecraft hors serveur et adaptateurs compilent sur les deux OS. 31 signatures,
trois records, corps des planners/profil/codecs conservés sous pin et extraction ;
33 autres corps consommateurs préservés. Réentrance encodage/callbacks d'ancre,
restauration et profil fermé/plan vivant qualifiés. API sans FFM, anciens types/
classes imbriquées absents des deux JAR. Douze fichiers substantiels formatés,
tokens/idempotence vérifiés. C++/ABI 4 inchangés ; pas de campagne Studio/Paper.

T172 P29 régions/champ : six tâches ciblées/OS, BindingRuntimeJava/Package,
DestinationFieldJava/Package, RegionalRouteJava/Package (nouveau terminal
package du même contrat, incluant restart/repair). Cinq catégories :
valeurs/API avant load, thread/partage/fermeture/réentrance, quotas/fautes,
révisions/couverture/frames et réalisation physique/continuité/réparation.
Vérifier refus d'un RegionalWorld étranger sans callback, corps/factories/
cleanup/codecs et records conservés, ancienne racine/classes imbriquées
absentes des deux JAR, contrats sans FFM. Aucun consommateur platform-test
modifié, pas de campagne Minecraft/Paper/Studio ou rebuild C++ ; réutiliser
les arbres/probes/paquets existants.

P29 qualifié : les six tâches ciblées passent sur Windows/Linux, directes et
paquet. Trois owners/factories/cleanup, deux holders, trois codecs et trois
autres corps consommateurs conservés ; 29 signatures et 25 records route/champ
audités. Mondes étrangers refusés avant provider/callback sans changer le grant,
API avant load/sans FFM, huit anciennes familles/classes imbriquées absentes,
aucune classe de production directement sous rgn. Seize fichiers Java formatés,
tokens/idempotence vérifiés ; commentaire public de capacité revérifié.
Arbres/paquets réutilisés, C++/ABI 4 inchangés ; aucun adaptateur platform-test,
rebuild natif ou campagne Minecraft/Paper/Studio.

T172 P30 raccord natif : cinq catégories, résolution, permissions,
lifetime/partage, ressources/refus et réalisation/continuation physique.
Cibler les nouveaux contrats navigation-steering-recipe et la catégorie
configured-recipe de steering-execution ; régressions directes configuration,
steering-recipe et steering-execution (ground/volume/continuation-refusals).
Arbres Windows/Linux existants, builds des seules cibles concernées ; pas de
campagne Studio, package neuf ou C/Java avant mapping de la même section.
La tranche native ne qualifie pas les bindings ni ne conclut P30/T172.

P30 contrôle mémoire complémentaire : cible existante steering-execution-sanitized,
catégorie configured-recipe seule sous Linux ASan/UBSan, après extension
translation + orientation. Aucun nouveau build tree ou cible sanitized ajouté.

P30 raccord natif qualifié : cinq catégories nouvelles et douze régressions
directes passent sur Windows/Linux ; seule configured-recipe est relancée
après ajout du multi-axes. Configuration commune/profil/requête, permissions,
partage jusqu'au dernier close, quotas/modes contradictoires/weighted-terms
refusés, travail du bind compté ; translation et orientation physiques,
fermeture avant effet et continuation/arrêt observés dans les hôtes de contrat.
configured-recipe passe aussi sous ASan/UBSan Linux (leaks=1, halt_on_error=1).
Formatter 22.1.8 check zéro sur 454 fichiers ; audit naming ciblé cinq unités,
sept chemins changés parsés, zéro diagnostic, puis unité physique revérifiée.
Aucun chemin changé non parsé ; 399 autres chemins hors audit initial,
couverture globale non revendiquée. C/Java/packages non reconstruits pour P30,
pas de campagne Studio/Paper ou copie SDK. Le raccord binding reste à faire.

T172 P30 mapping C/Java : cinq catégories, résolution/provenance, propriété/
pin/thread, quotas/erreurs/ABI, effets Ground/Volume après fermeture et
continuation sous la même autorité. Étendre les contrats RecipePhase/Sections/
Recipe et leurs témoins C directs. Cibler les familles C profile-steering,
steering-recipe, profile-request et les contrats C ground/volume/mixed si
leurs records sont touchés. JVM : BindingRuntimeJava/Package, NativeAbiJava,
SectionRequestJava/Package, SteeringRecipePhaseJava/Package,
SteeringRecipeJava/Package, ProfileOwnerJava/Package et trois parités domaines.
Même en-tête ABI 5, FFM généré, arbres/produits existants ; pas de campagne
Studio/Paper ou copie SDK neuve. Les limites réelles du décodeur restent
explicites ; les nouvelles recettes n'introduisent aucun mouvement du kernel.

P30 ABI : le témoin C profile_layout imprime uniquement ABI, sizeof, alignof
et offsets des quatre records modifiés/nouveau ; NativeAbiJava compare ces
quinze nombres aux layouts FFM générés du même header, puis refuse la DLL
ABI précédente. Sortie bornée à 4096 octets, aucun fichier de rapport.
Recompiler ce témoin et abi_mismatch dans les arbres existants avant le test.

P30 mapping qualifié : 23 contrats C distincts/OS (22 passent puis le seul
attendu de provenance corrigé repasse) et 14 tâches JVM distinctes/OS.
RecipePhase seule relancée après inspection six axes/flag et conditions
support/fallback ; effets Ground/Volume, choix arrive distinct, fermetures
et continuation sur autorité/grant restant. Témoin négatif du pin échoue
sans sa garde avant toute utilisation de pointeur libéré, source restaurée,
test repassé. Refus structurés entre utilisateurs d'une même recette conservés.
Probe C/FFM : 15 nombres pour ABI/taille/alignements/offsets, ancienne ABI refusée.
455 fichiers C++ check zéro, dix fichiers Java formatés tokens/idempotence.
Naming ciblé : sept unités, dix chemins changés parsés, zéro diagnostic ;
aucun changé non parsé, 402 autres chemins hors audit. Pas de campagne
Studio/Paper, nouvelle copie SDK ou gain performance revendiqué.


T172 P31a profil natif possédé : cinq catégories ciblées, composition/routage,
propriété-temporaires-partage, permissions/révisions, ressources/publication
atomique/réentrance et consommateurs physiques directs. Nouvelle cible native
navigation-profile-contracts pour les quatre premières ; la dernière utilise
les témoins C de profils et parités Ground/Volume/mixte existants après
raccord du transport. Régressions natives configuration-incremental-* et
navigation-steering-recipe-lifetime/resources, sans campagne générale.
Cibler ensuite les seuls témoins de root profile/repair touchés et les trois
parités JVM ; pas d'ABI modifiée, nouvelle génération FFM, nouvelle copie
SDK ou campagne Studio/Paper. Réutiliser les arbres Windows/Linux.

P31a natif qualifié : les quatre catégories navigation-profile et cinq
régressions directes passent sur Windows/Linux. Copie/move du résultat,
sources temporaires, tables partagées, dernier owner et reentrance via
metadata du modèle sont vérifiés ; aucun trajet physique déduit de ces
seuls tests. Le raccord C initial et les parités sont un lot distinct.


P31a raccord initial qualifié : 20 contrôles C/OS, familles profile-steering,
section-request, profile-request, movement-request-{resources,repair} et
ground/volume/mixed-contract. Sept tâches JVM/OS, ProfileOwnerJava/Package,
SteeringRecipePhaseJava/Package et trois parités domaines. Même ABI 5,
FFM/Java inchangés ; le transport initial délègue au builder C++.
La demande couplée reste dans navigation_request.cpp : prochaine action,
pas de qualification d'un grand DSL complet. Format 458 fichiers, zéro écart ;
naming ciblé trois unités/quatre chemins parsés, zéro diagnostic, 416 autres
chemins hors audit. Liens documentaires vérifiés, pas de nouvelle copie SDK.


T172 P31b demande couplée native : quatre nouvelles catégories ciblées
navigation-profile-request-{resolution,permissions,lifetime,resources}.
Cinquième catégorie, consommateurs : sections/profil/mouvement C, trois
domaines physiques et steering de profil, avec réparation incrémentale ;
JVM SectionRequestJava/Package, ProfileRequestJava/Package,
MovementRequestJava/Package, ProfileOwnerJava/Package,
SteeringRecipePhaseJava/Package et les trois parités domaines.
Rejouer les quatre catégories P31a et les trois configuration-incremental-*
seulement comme régressions natives directes. Tous les accès C++ modifiés
à l'owner opaque doivent compiler sur Windows/Linux ; en-tête ABI 5 et
Java inchangés, pas de régénération FFM, campagne Studio/Paper ou SDK neuf.
Nommer les fichiers parsés et ceux hors audit de nommage.


P31b qualifié : onze tests natifs distincts/OS, dont les quatre nouvelles
catégories request, quatre P31a et trois régressions incrémentales de config.
Vingt-trois contrôles C et treize tâches JVM ciblés/OS passent, mêmes packages.
Faute à chaque allocation PMR observée, plafond combiné exact/moins un,
survie des deux snapshots et causes imbriquées vérifiés. Les données de
fixture ont été corrigées aux contraintes existantes sans modifier leurs
validations. Format 458 fichiers check zéro ; naming dix unités/douze chemins
changés parsés, zéro diagnostic, 399 autres chemins hors audit. Layout sonde
MinGW temporaire 2920 -> 1472 bytes inline, pas de RSS/CPU revendiqué.
Builds dépendants séquencés, pas de campagne Studio/Paper ni SDK neuf.


T172 P31c1 stockage/capture de configuration : cinq catégories, sharing,
builder-temporaries, projection, resources et consumers. Étendre la cible
navigation-profile-contracts (storage-*), puis régressions directes configuration,
profil/demandes et parcours de navigation/session/following qui détiennent
le snapshot. C/Java : mêmes familles section/profile/movement-request,
profile-steering et parités Ground/Volume/mixte après rebuild des consommateurs
du layout C++ ; ABI C 5, pas de génération FFM ni campagne graphique.
Micro-sonde explicite copy-profile dans cette même cible, repetitions et lot
imposés à l'appelant, stdout uniquement ; comparer mêmes inputs/compilateurs.
Son utilisation n'est pas une qualification physique ou un claim RSS.

P31c1 portée ABI C++ : reconstruire aussi rgn.studio et rgn.studio-following
dans les arbres Studio existants ; smokes CPU profile ground/volume, une
répétition explicite chacun. Pas de fenêtre/GUI ou campagne graphique.
Les métadonnées fixes du snapshot utilisent l'upstream, distinct des quotas
de tables : les anciennes attentes sans allocation doivent garder les
assertions de partage et le plafond de payload nul, sans refuser ce contrôle.


P31c1 qualifié : 46 CTests natifs distincts, 23 C et 13 tâches JVM par OS ;
Studio desktop + following reconstruits, deux smokes CPU profile/OS.
Quatre nouvelles catégories storage-* et régressions directes, sans campagne
graphique/Paper. Micro-sonde comparée trois fois/OS, deux FlameGraphs bornés
et métadonnées dans test/benchmarks/reports/configuration-capture ; preuve et
limites dans docs/build.md#shared-navigation-configuration. La portée de la
prochaine capture non résolue devra être déclarée avant ses tests.


T172 P31c2 : cinq catégories dans une cible configuration-capture, layers, lifetime,
movements, resources, consumers. Tester la capture native et sa résolution canonique,
puis les régressions directes navigation-profile et configuration/selection/validity/resources,
profils de mouvements et following-configuration. Pas de campagne générale,
ABI C inchangée et layout existant inchangé ; aucun Java/Studio modifié.


P31c2 qualifié : cinq catégories configuration-capture et 22 régressions directes,
27 contrôles distincts/OS. Propagation PMR des durées imbriquées vérifiée sous
PMR global refusant ; trois couches cumulent passes/poids. Injection à chaque
allocation du fixture de capture, mémoire/grant exacts et limites réduites.
Ground/Volume physiquement préparés, sans nouvelle actuation/GUI/Java/sanitizer.
Compteurs, commande et limites dans docs/build.md#captured-navigation-input.


T172 P32 : cinq catégories profile-fluent (composition, lifetime, permissions,
resources, consumers), dans le témoin de profils natifs existant ; régressions
navigation-profile, configuration-capture et navigation-smoothing. Le nouveau
mode est testé sur recherche et smoothing réels ; source/proxies/versions,
permissions, ressources cumulées, seal/réentrance et publication atomique.
Rebuild du transport utilisant NavigationProfileBuilder, mêmes 23 C et 13 JVM/OS
que P31b/P31c1, direct/paquet. ABI C inchangée ; pas de campagne Studio/Paper.


P32 qualifié : 29 contrôles natifs distincts, 23 C et 13 tâches JVM/OS, avec
rebuild du transport concerné par le layout C++. Les cinq catégories fluent
qualifient le setup natif et les vrais registres/parcours Ground/Volume ; les
contrôles C/JVM couvrent la compatibilité existante, pas la façade de ce nouvel
API. Compteurs, défauts de fixtures, commandes/outils et limites dans
docs/build.md#native-profile-subchains. Aucun Studio/Paper ou gain CPU/RSS.

T172 P33, complément natif avant raccord C/Java : étendre les cinq catégories
fluent existantes (composition, lifetime, permissions, resources, consumers)
avec une couche profil capturée, sans nouvelle cible. Couvrir la conservation
des douze sections, collisions de blocs, révisions/rôles, PMR/durées de vie,
permissions et refus atomiques, puis Ground/Volume réellement préparés.
Régressions directes navigation-profile, configuration-capture et
navigation-smoothing, soit le même scope de 29 contrôles natifs par OS.
Pas de nouveau layout public, ABI C ou génération FFM ; les résultats de ce
complément ne qualifient pas la façade C/Java qui reste à raccorder.

P33 complément natif qualifié : 29/29 contrôles ciblés par OS ; les cinq
catégories fluent couvrent aussi les sections capturées et leur complétion
disjointe. Ressources recompilées/repassées après ajout des compteurs stdout.
Portée, commandes, compteurs et exclusions :
docs/build.md#captured-profile-completion. Aucune nouvelle qualification C/Java.

T172 P33 transport C : étendre les cinq catégories existantes section-request
pour la composition native (valeurs/ordre, collisions/permissions, ressources,
propriété/threads et parcours physiques). Régressions directes profile-request,
profile-steering, movement-request, contrats/parités Ground/Volume/mixte.
Rebuild des cibles affectées dans les deux arbres bindings existants, générer
FFM sur les deux OS et comparer les nouveaux layouts C/Java. Pas de nouvelle
qualification de la façade fluide Java, pas de campagne Studio/Paper ou SDK neuf.

P33 transport qualifié : 23/23 contrôles C par OS, cinq catégories section-request
enrichies, profil à recette et parcours Volume raccordés au nouveau constructeur.
Quinze tâches JVM distinctes de compatibilité par OS ; les quatre tâches de
sections/profil-steering directes et paquet ont été repassées après finalisation
des diagnostics/révisions et génération FFM. Les sept layouts nouveaux et le
downcall de refus généré ont été comparés au C en direct et paquet Windows/Linux.
Preuves, commandes, compteurs, hypothèses et exclusions :
docs/build.md#native-profile-composition-transport. Aucun DSL Java général qualifié.

T172 P33 façade Java : cinq catégories dans un témoin ProfileCompositionContract,
en direct et paquet sur Windows/Linux : données/ordre/couches, ownership/fermeture/
thread, permissions/versions, ressources/erreurs/réentrance, réalisation Ground/Volume.
Étendre les témoins C section-request/profile-steering pour les exports de partage
et de catalogue ; régressions 23 C et consommateurs JVM sections/profil/recettes/
owners/smoothing directement concernés. ABI 5 additive, layouts inchangés,
génération FFM obligatoire. Pas de campagne Studio/Paper ni SDK neuf.

Façade P33 qualifiée : 17 tâches JVM distinctes par OS (deux témoins de
composition, quinze régressions directes), 23/23 C par OS. Les deux témoins
Windows ont été repassés après finalisation des refus de setup ; Linux couvre
la version finale. Format C++/Java et nommage ciblé conformes. Les cinq catégories,
compteurs exacts et exclusions sont dans docs/build.md#java-profile-subchains.
Cette qualification n'étend pas la portée au grand DSL ou aux gardes durables.

T172 P34, raccord natif steering du profil : étendre les cinq catégories
navigation-profile-fluent existantes (valeurs/couches, propriété/temporaires,
permissions/collisions, quotas/réentrance, réalisation Ground/Volume), puis
régressions navigation-profile, configuration-capture et navigation-steering-recipe
directement concernées. Aucun nouveau test Studio/Paper ou campagne Java avant
modification de son transport. Le programme de gardes durable reste hors de la
qualification de ce premier raccord de blocs fixes.
Le témoin steering-execution-configured-recipe doit aussi consommer le nouveau
chaînage pour ses phases multi-axes Ground/Volume et leur continuation observée.
Le consommateur C++ kernel-build-contract couvre aussi compilation/linkage et
usage des réglages fluents via RGN::Kernel dans l'arbre configuré réutilisé,
sans test d'installation indépendante ni SDK copié.

P34 premier raccord natif qualifié : 28 contrôles distincts par OS (27 profils/
capture/recette/phase et un consommateur C++ public), dont les cinq catégories
fluent étendues. Le témoin physique a été repassé après ajout de la destruction
du builder avant effets. Compteurs, coût temporaire fixe, commandes et exclusions :
docs/build.md#native-profile-steering-subchain. Aucun nouveau contrat C/Java
ou programme de sélection durable n'est déduit de ce résultat.

P34 raccord C/Java des blocs steering natifs : étendre les cinq catégories
section-request/profile-steering C et ProfileCompositionContract Java (valeurs/
couches, acquisition et fermetures, permissions/collisions, ressources/refus/
réentrance, effets sol/volume après fermeture). Ajouter le symbole générique de
composition de sections sans changer les layouts ABI 5 ; génération FFM sur
Windows/Linux, 23 C et les 17 tâches JVM de compatibilité directement concernées,
en direct/paquet réutilisé. Aucun nouveau contrat de garde durable ni replay
complet du kernel ou lancement Studio/Paper.

P34 raccord de sections qualifié : 23/23 C et 17 tâches JVM distinctes par OS,
FFM généré/compilé Windows/Linux, cinq catégories étendues avec exécution sol/
volume et évitement observé, fermeture des deux acquisitions et refus primaire
conservé. Formats/imports et nommage ciblé conformes ; preuves/commandes/limites
dans docs/build.md#fluent-profile-sections-binding. Les gardes durables et le
DSL complet restent ouverts ; aucun nouveau résultat Studio/Paper/FlameGraph.

T172 P35a : programme de steering natif possédé, cinq catégories ciblées :
ordre/composition, conditions/capacités, propriété/temporaires, ressources/refus/
réentrance, et réalisation Ground/Volume/continuation. Ajouter quatre catégories
steering-program dans un témoin natif de famille, et la catégorie physique
steering-execution-owned-program dans le témoin d'autorité existant. Régressions
directes steering-guard-builder (cinq), steering-recipe (cinq), et configured-recipe
du même consommateur physique. Aucun layout C/Java modifié, pas de Studio/Paper,
campagne globale, copie SDK ou prétendue qualification du raccord profil restant.

P35a qualifié : 16 contrôles natifs distincts par OS, dont cinq nouvelles catégories
et onze régressions directes. Le physique Windows a été repassé après correction
de la direction d'attaque du mur Volume ; Linux couvre la version finale.
Compteurs, portée, commandes, format/nommage et exclusions :
docs/build.md#owned-steering-program. Raccord profil et C/Java toujours ouverts.

T172 P35b : choix typé recette/programme dans la configuration native, cinq
catégories ciblées valeurs/couches, conditions/capacités, propriété/temporaires,
ressources/refus/réentrance et réalisation Ground/Volume/continuation. Étendre
navigation-steering-recipe et steering-execution-owned-program, régressions
navigation-profile, configuration-capture, steering-program/recipe/guard et
fluent profile ; aucun moteur/autorité doublé. Rebuild du transport C++ adapté,
23 contrats C et 17 tâches JVM directes/paquet déjà concernés par les profils.
Layouts ABI 5 inchangés ; aucun programme C/Java, Studio/Paper ou gain CPU/RSS
qualifié par ces seules régressions. Réutiliser arbres et paquets existants.

Complément P35b : conserver branche/travail de préparation dans les refus
tardifs de continuation ; cinq catégories continuation ground/volume/refusals/
receipts/permits ajoutées au scope, soit 53 contrôles natifs distincts. Après ce
seul ajustement de diagnostics, repasser les sept catégories physiques du lot,
les cinq C profile-steering et les quatre tâches JVM profile-steering/recipe-phase
directes/paquet, en reconstruisant les mêmes produits, sans campagne globale.

P35b qualifié : 53 natifs distincts, 23 C et 17 tâches JVM/OS ; après maintien
des diagnostics tardifs, sept natifs, cinq C et quatre JVM directement concernés
repassés sur les deux OS. Format 466 fichiers, nommage 20 chemins changés puis
unité finale : conformes. Preuves, coûts et exclusions dans
docs/build.md#profile-steering-program ; programme C/Java et DSL complet ouverts.

T172 P35c1 : acquisition des seules observations de la branche choisie, contrat
natif SteeringObservationSource/SteeringProgramQuery. Quatre catégories dans
steering-program (query-order, query-validity, query-ownership, query-resources),
cinquième catégorie physique steering-execution-owned-program étendue en Ground/
Volume et continuation. Vérifier cardinalité, un appel choisi, identité de la
recette, snapshots possédés, statuts/exception/épuisement latched, réentrance et
retrait d'owners. Régressions programmes, configurations/profils et continuations
directement concernées ; source de données sans nouveau solveur/autorité.
Le type C++ d'entrée change : rebuild du transport et mêmes 23 C/17 JVM ciblés
existants par OS, direct/paquet réutilisé. Wire ABI 5 et FFM inchangés, aucune
exposition Java du programme ni campagne générale Studio/Paper/sanitizers.

P35c1 qualifié : 57 natifs distincts, 23 C et 17 tâches JVM par OS, cinq catégories
avec acquisition de la seule branche choisie et effets/continuation Ground/Volume.
Format 466 fichiers et nommage six chemins C++/headers : conformes. Sources,
compteurs, commandes et exclusions dans docs/build.md#steering-observation-acquisition.
Wire/owners/façade C/Java du programme restent à définir et qualifier.

P35c2a : cinq catégories C steering-program (axes, acquisition, validity,
resources, ownership), owner natif et vraie préférence avec callback de données.
Étendre les cinq catégories steering-guard-builder pour forest/capture, limites,
propriété, forme et refus ; sélecteur/validation inchangés. Régressions directes
guard/recipe/program natifs, steering-recipe C, guards/steering/sections/profils/
phases C existants, génération FFM et comparaison des nouveaux layouts/downcalls
Windows/Linux. Réutiliser arbres/paquets, aucune qualification profil programme
C/Java ou Studio/Paper déduite de ce premier transport fonctionnel.

P35c2a qualifié Windows/Linux : 57 natifs, 35 C, 22 tâches JVM distinctes par OS,
FFM régénéré, quatre nouveaux layouts/29 offsets et vrai upcall de données
direct/paquet ; layouts ABI 5 antérieurs conservés. Write/check 469 fichiers,
nommage neuf chemins changés parsés, zéro diagnostic. Sondes temporaires retirées,
arbres/paquets réutilisés. Scope et exclusions détaillés dans
docs/build.md#steering-program-transport ; façade/programme de profil C/Java
et réalisation physique acquise encore ouverts. Ne pas élargir en campagne
générale pour la suite : cibler le nouveau raccord et ses consommateurs directs.

T172 P35c2b : cinq catégories C profile-steering-program (layers, permissions,
ownership, resources, consumers), common/profil capturé/sous-chaîne/requête,
choix entier et inspection atomique. Fermeture sources et parent, thread,
réentrance, legacy inspection/phase sans contournement, exact puis insuffisant
et snapshots de réparation. Régénérer FFM pour deux nouveaux DTO et trois
exports ; comparer sizes/alignments/offsets et downcalls Windows/Linux. Rebuild
du seul transport, cinq nouveaux C et régressions C sections/profils/recettes/
programmes/phases ; JVM consommateurs directs des mêmes familles dans les
paquets réutilisés. Aucun changement d'algorithme kernel : pas de campagne
native générale/Studio/Paper. Acquisition physique du programme et façade Java
restent la suite du même contrat, sans être déclarées qualifiées par ces profils.

P35c2b qualifié Windows/Linux : cinq catégories C nouvelles, 40 C ciblés et
19 tâches JVM distinctes par OS ; FFM régénéré, deux nouveaux layouts/six
offsets et quatre précédents (35 au total), trois vrais downcalls de profil,
direct/paquet, anciens layouts ABI 5 préservés. Format 470 fichiers, nommage
dix chemins changés parsés/zéro diagnostic. Aucun changement kernel ni campagne
native globale. Preuves, commandes et exclusions dans
docs/build.md#profile-steering-choice-transport ; acquisition physique C et
façade Java du programme restent la suite du même contrat.

T172 P35c2c : programme de steering physique C. Cinq catégories ciblées
steering-program-phase : realization (standalone/profil Ground/Volume),
validity (source/forme/données/epoch/réponses/proof), ownership (fermeture,
threads/réentrance), resources (exact puis insuffisant, coût source/exception,
grant retenu), continuation (branche fraîche, même owner/grant, arrêt observé,
périmé avant acquisition). Réutiliser le builder/mouvement/certificat/exécution
natifs, jamais un nouvel owner. Quatre exports et un DTO additifs : génération
FFM, layouts/signatures et vrais downcalls/upcalls direct/paquet Windows/Linux.
Rebuild du transport seul, régressions C programme/profil/recette/phases et JVM
de leurs consommateurs directs. Kernel inchangé : aucune campagne globale
native/Studio/Paper ; façade Java publique du programme toujours la suite.

P35c2c qualifié Windows/Linux : cinq catégories physiques nouvelles, 45 C et
19 tâches JVM distinctes par OS ; FFM régénéré, nouveau DTO de réponses (24/8,
offsets 0/8/16), sept records additifs/38 offsets, quatre vrais downcalls physiques
et upcalls de données/hôte, direct/paquet. Même autorité/grant, continuation et
arrêt observé, diagnostics avant epoch. Format 471 fichiers, nommage sept chemins
changés parsés/zéro diagnostic. Kernel inchangé : aucune campagne native globale.
Preuves et exclusions dans docs/build.md#steering-program-phase-transport.
Façade publique Java et grand DSL entier encore ouverts.

T172 P35c2d1 : cinq catégories du contrat Java SteeringProgram (values,
acquisition, ownership, validity, resources), owner/build/close/share natif et
préférence acquise. Sources de recettes fermées avant build, snapshot après close,
fallback/ordre natifs, une acquisition choisie, débit refus/exception/overspend,
callback scope/thread/reentrance, exact puis insuffisant setup/wire/runtime.
Direct et paquet Windows/Linux. Régressions Java recettes et compositions de
gardes directement affectées. Aucun changement C++/ABI/FFM : réutiliser les
binaires générés et arbres/packages, pas de campagne C/native globale.
Profils/chaînes et physique Java du programme restent dans P35c2d après ce lot.

P35c2d1 qualifié Windows/Linux : cinq catégories du programme Java, six tâches
JVM par OS (programme/recette/composition, direct/paquet). Aucun C++/ABI/FFM
modifié, pas de campagne native globale. Preuves, compteurs et incident de
lancement JVM Linux dans docs/build.md#java-steering-program-owner.
La suite P35c2d reste couches/chaînes de profils puis phases Java du programme.

T172 P35c2d2 : cinq catégories Java profile-program (layers/order,
permissions/revisions, ownership, resources, consumers), common/profil capturé/
sous-chaîne/configuré/requête et réparation ; programme/recette remplacés entiers.
Inspections bornées et sources fermées avant terminal, thread/réentrance,
plafonds exacts puis insuffisants du setup/résolveur/rapport. Direct/paquet
Windows/Linux. Régressions profils/composition/sections/recettes/phases et
ouvertures de leurs consommateurs directs. Extension du cas configuré C dans
les cinq catégories existantes profile-steering-program ; rebuild transport
seul, régressions C des profils/sections/recettes directement affectées, pas
campagne kernel/Studio/Paper. ABI/FFM inchangés, arbres et paquets réutilisés.
Préparation/continuation programme Java restent dans l'unité suivante P35c2d.

P35c2d2 : 30 C et 18 tâches JVM distinctes par OS qualifiés, avec six tâches
Java de propriété/composition revérifiées après le dernier garde de close.
Preuves et ressources : docs/build.md#java-profile-steering-choice. Même ABI/FFM,
arbres/packages réutilisés ; aucune campagne kernel/Studio/Paper. Préparation/
continuation programmes Java restent la suite de P35c2d, pas une capacité déduite
de l'inspection de profils.

T172 P35c2d3a : source de données choisi C et codec Java partagé. Cinq catégories
source/physique : realization (préférence et quatre exports physiques Ground/
Volume standalone/profil), validity (métadonnées choisies, réponses/erreurs,
anciens contrôles de cardinalité), ownership (scopes/fermeture/thread/réentrance),
resources (exact/insuffisant, coût refus/exception/overspend) et continuation
(même owner/grant, branche fraîche, Propose/Stop/reçu). C anciens + nouveaux
exports ; layouts/signatures FFM, vrais appels direct/paquet Windows/Linux.
Java programme/codec et ses seuls consommateurs profils/composition/recettes.
Arbres/packages réutilisés, pas campagne kernel/Studio/Paper. Les contrats de
phases publiques Java restent le reste de P35c2d3, pas une conclusion de ce lot.


T172 P35c2d3b : cinq catégories SteeringProgramPhaseContract (realization,
validity, ownership, resources, continuation), Ground/Volume standalone/profil,
intent typé, réponses fixes et source acquis par le kernel, même grant/autorité.
Direct/paquet Windows/Linux. Régressions des quatre requêtes : phases simples,
recettes, profils/composition et programmes/préférences ; réutiliser ABI/FFM et
binaires existants. Pas de campagne C/kernel/Studio/Paper sans modification native.


P35c2d3b qualifié : 13 tâches JVM/OS, cinq catégories programme physique et
régressions directes (six paires Java/Package programme-phase, recette-phase,
programme, profil-programme, profil-steering, profil-composition + steeringJava
qui inclut SteeringPhaseContract). Sources/receipts/même grant et limites exactes
qualifiés Windows/Linux, sans C++/ABI/FFM neuf. Preuves et limites dans
docs/build.md#java-steering-program-phases. Suite : composition native globale,
pas campagne élargie au seul motif que ce lot est vert.


T172 P36a : cinq catégories navigation-agent (composition, ownership, validity,
resources, execution) dans le banc navigation-session existant. AgentPlanRequest
possède profil/world/snapshot/endpoints ; open statique/openSession partagent le
builder et les owners existants. Ground/Volume, lifetime, absence/null, réentrance,
main/repair, plafonds exacts puis insuffisants et exécution/réparation/arrêt observé.
Reconstruire navigation-session-contracts et navigation-contracts, régressions
ciblées navigation selection/validity/resources/journeys, session native/selection/
ownership/resources/authority/stop et profils ; pas campagne globale ni nouveau SDK.


P36a qualifié : cinq catégories navigation-agent et 14 régressions natives
Windows/Linux, soit 19 tests/OS. Profil/catalogue/worlds/endpoints détenus,
main/repair, absence/null, réentrance, grants exacts puis insuffisants,
Ground/Volume réparés et arrêt observé. Format final 471/471, nommage trois
chemins parsés/zéro diagnostic. Preuves/commandes/exclusions dans
docs/build.md#native-agent-request ; contexte durable et reprise globale restent
P36, sans campagne élargie ou qualification C/Java déduite du header natif.


T172 P36b : cinq catégories navigation-context (composition, ownership, validity,
resources, execution), dans le banc natif navigation-session existant. Capture
bornée M choix/D durées/V variants, owners providers/registries, terminaux autonomes
statique/session et isolation des grants. Ground/Volume, retrait setup/context,
emprunts refusés, exact/insuffisant, publication au refus et effets observés.
Reconstruire navigation-session-contracts/navigation-contracts/navigation-profile-contracts ;
régressions P36a navigation-agent et les 14 régressions natives directes précédentes.
Pas de campagne globale C/Java/Studio/Paper, SDK neuf ou profilage implicite.


P36b qualifié : 24 tests natifs/OS, dont cinq catégories navigation-context,
plus cinq tests contexte revérifiés après fermeture renforcée de ses tables
avant avance. Arbres Windows/Linux réutilisés, format 472/472, nommage quatre
chemins parsés/zéro diagnostic. Preuves et compteurs dans
docs/build.md#native-navigation-context. Suite P36 : suivi/reprise natifs puis
parité C/Java, sans campagne élargie au motif que le contexte est qualifié.


T172 P36c1 : cinq catégories profile-following fluent (values, ownership,
validity, resources, consumers), dont la dernière réutilise le banc de suivi
physique après smoothing avec construction fluent. Ground plan/Volume session,
clé/poids/axes possédés, section atomique, limites key/weights/bytes/work exactes
puis insuffisantes et cap de recovery réel. Régressions natives profil fluent,
configuration-capture et navigation-following directement modifiées. Rebuild
transport puis seuls C/JVM profile-composition (direct/paquet) pour le bloc de
composition agrandi ; ABI/FFM inchangés. Pas campagne kernel/Studio/Paper globale.


P36c1 précision des entrées de régression transport : cible native
rgn_java_section_request_contract, regex ^rgn[.]java-section-request- (cinq C,
y compris composition), puis testProfileCompositionJava/Package (deux JVM/OS).
Régénération FFM exclue : aucun record/signature C modifié. Ces tests conservent
le parcours antérieur ; ils n'exposent pas la nouvelle sous-chaîne following C++.


P36c1 qualifié : 25 natifs + cinq C section-request + deux tâches JVM
ProfileComposition direct/paquet par OS, Windows/Linux. Données following
possédées et pont réel du guide lissé sur plan Ground/session Volume ; contrôles
C/FFM inchangés et ancien parcours conservé. Le handle de section ajoute 16 octets
au pic de l'ancienne composition (6206 au lieu de 6190), travail223/wire1262
inchangés. Format472/472, nommage cinq chemins parsés/zéro diagnostic.
Preuves/limites : docs/build.md#native-profile-following-chain. Suite P36c2 :
politique globale de reprise native, sans campagne élargie par défaut.


### P36e1 — parité des sous-chaînes Following/Execution et reprise

Portée : transport de profil/sections, rapports d'exécution et leurs façades
JVM, ABI 6 explicite. Réutiliser les arbres et jextract déjà configurés.
Cinq catégories avant implémentation :

1. Valeurs/origines/permissions : poids/axes/guideRecovery, enveloppe et
   continuations natives, sections atomiques, conflit capturé et permission
   Execution, même profil principal/réparable.
2. Ownership : copie des clés/poids d'entrée, profil conservé après destruction
   du setup, callbacks et owner consommé inchangés.
3. Parcours : Ground/Volume natifs réels, déviation puis commande d'arrêt,
   reçu inconnu et reçu appliqué ; action distincte d'arrêt observé, problème
   original conservé. Pas de recherche/admission implicite.
4. Ressources : limites explicites de poids/candidats/publication, setup/work
   aux frontières exactes et insuffisantes, aucun profil publié sur refus.
5. Versions/capacités : probes C/FFM et mauvaise ABI refusée, booléens/enums
   invalides, stale et retarget non supporté explicitement refusés.

Régressions directes : contrats composition/sections/contexte, exécution et
layout ABI touchés, deux OS. Pas de campagne Studio/Paper globale. Une preuve
C seule n'est pas une preuve de façade JVM ; noter distinctement les résultats.


Résultat P36e1 (10 novembre 2026) : 43 entrées distinctes par OS qualifiées,
12 C + 16 JVM + 15 natives directes, [détail et bornes](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#profile-following-recovery-bindings).
Les catégories Journeys/Epochs de reprise font d'abord avancer le corps à une
vitesse mesurée non nulle, puis perturbent l'observation et intègrent son freinage.
Le dernier renforcement de ces deux catégories est requalifié seul sur chaque
OS ; il ne déclenche pas une répétition de campagne globale. Check inclut les
cinq nouvelles catégories et NativeAbi (dépendances vérifiées par dry-run).


### P36e2 — preuve possédée et requête afterStop C/Java

Cinq catégories avant implémentation :

1. Preuve : absent avant admission/avant arrêt, UNKNOWN n'est pas une preuve,
   capture seulement après interruption appliquée, métadonnées originales.
2. Ownership : ancien plan/session détruit après capture, preuve fermée après
   setter, profil connector fermé, GC, mauvais thread/réentrance et refus de
   fermeture conservant les ressources.
3. Parcours : Ground/Volume, statique/LPA*, vrai freinage puis nouvelle demande,
   arrivée observée avec/sans connector vers un départ canonique distinct ;
   nouveau grant/identité explicites et aucun accès à l'ancien owner.
4. Ressources : sizeof(owner), wire, lookup et ouverture aux limites exactes
   puis insuffisantes ; zéro et aucun résultat/effet publié sur refus.
5. Révisions/capacités : source périmée sans connector, observations incohérentes,
   mauvais corps/identité, modèle inconnu/collision/callback, absence explicite
   de preuve sans fallback ordinaire, probes C/FFM additives ABI 6.

Périmètre ciblé C/C++/JVM et régressions directes contexte/arrêt/reprise,
Windows/Linux, arbres et outils existants. Aucun Studio/Paper global, package
ou copie SDK. Les modèles non exposables dans les profils restent au backlog.


Résultat P36e2 (10 novembre 2026) : **31 entrées distinctes par OS** qualifiées
(10 C + 16 JVM + 5 C++ natives), [preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#owned-stop-restart-binding).
Capture native 160 octets, capture wire Java 168, setup connector 211 ; bornes
exactes puis moins un vérifiées, crédits de lookup 13/1 (avec/sans connector).
Le banc C vérifie aussi la destruction depuis un mauvais thread et les grants
nuls. C++ format 478 fichiers, nommage 8/8 chemins touchés parsés/0 diagnostic,
432 hors périmètre. Java neuf fichiers : tokens conservés/idempotence et pas
de types qualifiés hors imports. Check contient les cinq StopRestart et ABI,
dépendances constatées par dry-run, aucune campagne globale exécutée.


### P36e3 — assemblage commun typé et composition unique

Cinq catégories avant implémentation :

1. Valeurs/provenances : common complet dont recovery, copies principal/réparable,
   substitutions entières profil/requête et zéros littéraux ; aucune origine fabriquée.
2. Permissions/validation : blocs invalides même masqués, stratégie/famille, refus
   non autorisés, pas de capacité physique ajoutée par coût/préférence.
3. Ownership : source/choix fermés, remplacement/GC, setter consommé au terminal,
   réentrance et absence de fuite à l'échec dans les owners actuels.
4. Ressources : caps explicites de capture/staging/résolution/wire, exact puis
   moins un, zéro ; aucune allocation/charge de tableau hors cap sélectionné.
5. Physique : Ground/Volume × statique/réparable, déviation/arrêt depuis mouvement
   sous politique commune, reçus inconnus/appliqués et diagnostics d'origine.

C++/C/JVM et seuls consommateurs migrés/régressions directes, Windows/Linux.
ABI 7 explicite, quatre probes/exports à adapter si nécessaires ; vérifier
l'absence des anciennes variantes Compose et du DTO spécialisé dans les sources,
builds, whitelists et tests. Archives historiques docs conservées comme preuves
anciennes, sans annoncer compatibilité de release. Pas de Studio/Paper global.


Résultat P36e3 (10 novembre 2026) : **80 entrées distinctes par OS** qualifiées
(10 C++ kernel, 10 C++ binding, 32 C, 28 JVM), sans campagne globale.
[Commandes, preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#common-profile-assembly).
Commun Java : travail 178, wire 1382, table Following 128 octets ; limites
exactes puis insuffisantes et zéro, cap global et cap local distincts.
ABI 7/probes/exports et génération jextract 25 vérifiés sur les deux OS ;
anciennes variantes Compose/DTO retirées. Format C++ 478 fichiers sans écart ;
nommage 11/11 chemins touchés parsés, zéro diagnostic, 423 hors périmètre.
Dix Java formatés avec garde tokens/idempotence ; édition steering préservée.


### P36f1a — contexte C++ et monde orienté

Trois nouvelles catégories avant implémentation sous
rgn.oriented-following-context-{journeys,capabilities,epochs} :
1. Trajets : corps avec/sans appui × statique/D* Lite, profil/requête capturés,
   contexte local retiré, admission puis balayage du corps tournant et arrivée
   observée. La source est ArcSource ; pas de nouvelle qualification Recast/SVO.
2. Capacités/limites : current sans service orienté, quota de policy nul ; refus
   préserve le guide, l'autorité et l'absence d'effet. Le snapshot ne remplace pas live.
3. Révisions/autorité : reanchor, nouveau guide, refus de l'ancien, admission
   distincte, seconde admission refusée et frame devenue périmée en mouvement.

Régressions directes : cinq navigation-context-* existants (capture, lifetime,
validité, limites, exécution), owner-{plan,session,world-pose,capability,epochs}
et contrats Following natifs concernés seulement. Windows/Linux dans les builds
existants. Aucun raccord C/Java ni mixed n'est déduit de ces contrôles natifs.


Résultat P36f1a : **13/13 contrôles par OS**, Windows et Linux,
[preuves et exclusions](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#oriented-native-context).
Trois nouveaux contrats + dix régressions directes ; ArcSource ne qualifie pas
les providers générés Recast/SVO. Format 478 fichiers, un formaté puis aucun écart ;
nommage ciblé 1/1 chemin parsé, zéro diagnostic, 442 hors périmètre. Aucun runtime,
binding, package ou nouveau budget implicite n'est ajouté.


### P36f1b — mondes orientés de la requête C/Java

Cinq catégories avant implémentation :
1. Valeurs/capacités : binding complet, absence des services, rôle inconnu,
   frame invalide/périmée ; ordre libre des setters et refus avant callbacks.
2. Propriété : descripteurs copiés, indépendance live/snapshot, remplacement,
   fermeture/mutation refusées avec dépendants ; thread/réentrance et GC en Java.
3. Ressources/échecs : grants de recherche nuls, wire exact/insuffisant en Java,
   callbacks refusés/exceptionnels sans retry ni retraite de l'ancien scope.
4. Parcours : providers générés Ground/Volume × statique/réparable, suivi orienté,
   balayage de corps et pose hôte, planning distinct de live, arrivée observée.
5. Révisions/autorité : mauvais frame, révisions de monde et admission, reçu
   inconnu puis appliqué et interruption ; pas de nouvelle autorité implicite.

Commencer par l'extension des cinq catégories C contexte avec les fixtures
oriented_following_contract.h existantes ; façade/FFM ensuite. Probes ABI,
contrats natifs orientés et seules régressions directes. Windows/Linux, builds
réutilisés. Un passage C ne qualifie pas une façade Java encore absente.


Étape C P36f1b qualifiée : **26 contrôles par OS** (dix C, seize JVM de régression),
[preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#oriented-context-world-transport).
Les nouveaux services sont testés en C sur Ground/Volume générés × statique/LPA*.
La façade/whitelist/probe FFM de ces nouveaux services restent à réaliser ; les
JVM n'en constituent pas une preuve. La jonction de pose protégée et le guide
éditable sont testés séparément, sans affaiblir phase_semantics.
Nommage C/C++ 4/4 chemins parsés, zéro diagnostic, 434 hors périmètre ; format
478 fichiers sans écart et deux Java idempotents/tokens conservés.


### P36f1c — façade Java des mondes orientés

Les cinq catégories P36f1b sont matérialisées par
:rgn-java-bindings:testOrientedContext{Values,Ownership,Resources,Journeys,Epochs}Java.
Qualification : **27 tâches JVM distinctes par OS** (cinq nouvelles, ABI,
vingt et une régressions directes), Windows/Linux x64.
[Commandes, preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-oriented-context-worlds).
Caps logiques live 144/snapshot 96 octets, exacts et moins un, anciens scopes
conservés après refus. Ground/Volume × statique/LPA*, arrêt et receipts inconnus
réconciliés, profil fermé/GC/thread/réentrance/callbacks exceptionnels.
C++ : format 478 fichiers sans écart ; nommage du probe 1/1 chemin parsé,
zéro diagnostic, 476 hors périmètre. Six Java idempotents/tokens conservés,
fixture partagé limité aux plages modifiées. Générations/probes des deux OS
réutilisent outils/builds existants, aucune campagne globale ni nouveau package.


### T172 P43b1 — source physique hôte dans le contexte C

Scope avant tests : cinq catégories movement-source-{composition,contracts,
resources,ownership,publication}, consommateur C++ du seul ABI C. Graphe hôte
aux IDs 64 bits non contigus, catalogue partagé, profil explicitement sans
sélection. Composition statique A*/Dijkstra et sessions LPA*/D* Lite ; phases,
admission, commandes/échantillons et reçus observés. Contrats requis/optionnels,
refus physiques et callbacks, crédits/scratch/capture, thread/réentrance/tokens,
révisions et publication/réparation. Les diagnostics du profil doivent distinguer
absence de sélection et sélection vide ; aucune suppression implicite de données.

Régressions directes seulement : context-{values,ownership,journeys,resources,
epochs}, cinq movement-catalogue et composition-{journeys,ownership,resources,
frames,repair}. Réutiliser les deux builds natifs Windows/Linux. Ce lot C ne
qualifie pas de nouveaux stubs/layouts ou une façade Java, qui restent à réaliser.
Pas de campagne globale ni Studio/Paper, nouveau package ou arbre de build.


P43b1 C qualifié : 20 CTests/OS, soit **40 contrôles natifs ciblés**. Les cinq
catégories nouvelles et quinze régressions prévues passent sous Windows/Linux.
Les snapshots de réparation sont distincts et immuables ; le monde live est
publié explicitement. Le premier défaut de métadonnées est conservé, sans vue
zéro faussement cohérente. Format 516 fichiers sans écart ; nommage 4/4 chemins
parsés (3 TUs + 1 header), zéro diagnostic, unparsed [], 512 hors périmètre.
[Résultats, commande et exclusions](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#host-physical-source-transport).
Les nouveaux stubs/layouts et la façade Java restent l'étape suivante ; aucune
qualification globale ou campagne supplémentaire n'est déduite de ce passage.


### T172 P43b2a — protocole FFM des sources physiques

Scope avant tests : trois catégories JVM movement-source-ffm-{composition,
resources,ownership}. Appels réels aux nouveaux exports : profil sans sélection,
contexte avec callbacks state/expand/describe, émission du modèle partagé,
planning sur IDs/actions 64 bits, flags et cadres copiés, crédits/scratch,
réentrance/thread et retraite des stubs après dépendants. Ajouter testNativeAbiJava
avec sizeof/alignement et TOUS offsets des quatre nouveaux records ; conserver
les assertions existantes, la limite de sortie du probe et ABI 11.

Régressions directes de génération : cinq MovementCatalogueFfm et
DestinationTableCompositionJava (graphe/callbacks partagés). Deux OS x64, JDK et
jextract 25 locaux, cap de fichier d'arguments 65 536 inchangé. Construire la
seule cible native profile_layout dans les arbres actuels ; DLL/SO de 69873498a
réutilisés, car aucun code de production C n'est modifié. Ne qualifier ni
façade publique ni parcours complets d'exécution par ce lot de protocole seul.


P43b2a qualifié : **20 tâches JVM**, dix/OS. Trois nouvelles catégories, ABI et
six régressions de génération prévues passent Windows/Linux. Tous les offsets
des quatre records comparés ; buffers d'arguments 63 743/63 712 octets sous
65 536 inchangé. C/C++ format 516 sans écart, probe nommé 1/1 parsé, zéro diagnostic,
unparsed [], 515 hors scope. Deux Java idempotents/tokens conservés. Générés non
formatés ; aucune nouvelle API publique de source qualifiée par ce protocole.
[Commandes, résultats et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#host-physical-source-ffm).

### T172 P43b2b1 — profil public pour source hôte

Scope avant tests : cinq tâches SourceProfile{Composition,Contracts,Resources,
Ownership,Publication}Java. Builder simple/composé et sous-chaînes, absence de
sélection (distincte du vide), permissions, révisions et réparation déclarée,
caps de setup/wire et moins un, retirement des acquisitions et thread/réentrance,
profil capturé après fermeture, chemin/préparation/exécution observée sur la
source générique FFM existante. Pas de NavigationContext.source public encore.

Régressions directes : ProfileCompositionJava, ProfileRequestJava,
MovementCatalogue{Composition,Resources,Ownership}Java, les trois MovementSourceFfm
et NativeAbiJava. Réutiliser produits, stubs et probes actuels avec exclusions
buildNative/generateFfm puisqu'aucun input C/FFM n'est modifié. Aucun binaire de
test Kernel/Studio retiré n'est recréé, ni nouveau package/arbre ou rapport brut.

Résultat : 28 tâches JVM passent (14 par OS), cinq nouvelles catégories et neuf
régressions ci-dessus. Limites exactes work/conversion/wire et moins un vérifiées ;
aucune génération C/FFM ni reconstruction native. Six Java formatés avec 22.1.8,
idempotents/tokens conservés. Pas de C/C++ changé : nommage/format C++ hors scope.
[Preuves, commandes et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-source-profile).


### T172 P43b2b2 — façade publique de source physique Java

Scope avant tests : cinq catégories MovementSource{Composition,Contracts,
Resources,Ownership,Publication}Java. Source physique générique, A*/Dijkstra et
LPA*/D* Lite, IDs zéro/bit haut/actions opaques, catalogue/profil fermés après
capture, état/transition physique, commandes/reçus observés. Contrats : absence
état/action, modèle invalide, refus physique et capacités manquantes, callbacks
et exceptions, révision invalide persistante avec cause, indépendance des erreurs
transitoires. Ressources : wire/setup et callback staging explicites, crédits,
scratch, limites exactes/moins un, résultat de refus non effacé. Ownership :
thread, réentrance, close refusé conservant stubs, GC/expiry et modèles hôtes.
Publication : graphe réparable bloqué/rouvert, source réelle, monde snapshot
séparé du monde courant et admission observée, séquence statique autonome.

Régressions directes : catégories du terminal SourceProfile, trois SourceFfm,
NativeAbi, NavigationContext/SourceComposition et consommateurs directs statiques/
incrémentaux du scope SearchCallback selon les noms Gradle existants. Aucun test
Kernel/Studio hors scope, build natif ou génération FFM sans input C modifié.
Pas de nouveau package, arbre de build, SDK ou archive brute. Réutiliser les
libs/probes/stubs ; cache Gradle WSL distinct déjà présent.

Noms exacts des régressions retenues (21 par OS, plus 5 nouvelles catégories) :
les cinq SourceProfile ; les trois MovementSourceFfm ; NativeAbi ;
NavigationContext{Journeys,Ownership,Resources} ; SourceComposition{Ownership,
HostJourney} ; MovementCatalogueOwnership ; SearchQuery{Resources,Ownership} ;
IncrementalQuery{Resources,Ownership} ; SearchContextContracts ;
IncrementalContextPublication. Le fence terminal de NativePlan a un témoin à
deux demandes dans MovementSourceContracts : échec expand, autre demande réussie,
nouvel advance du plan terminal avec la cause originale. Scope total 26/OS.

Complément avant rerun des catégories Contracts/Resources seulement : identité de
source étrangère refusée STALE avant callbacks, tag Ground non inventé, mesure
au test du plus petit grant explicite sequenceScratchBytes pour la même trace
physique puis cap exact/moins un. Cette calibration inclut les blocs PMR ; elle
n'introduit aucune adaptation/répétition de budget dans le produit.

Résultat : 52 tâches JVM distinctes passent, 26 par OS (5 nouvelles catégories,
21 régressions). Les compléments des deux catégories Contracts/Resources passent
également sur chaque OS. Scratch de séquence minimum mesuré : 1208 octets,
1207 refuse MEMORY_LIMIT sur les deux plateformes, blocs PMR inclus. Cette
frontière ne devient pas un réglage produit. Neuf Java idempotents/tokens
conservés, formatter 22.1.8 ; zéro input C/FFM modifié, aucun build natif ni
nouveau package/SDK/arbre. Nommage/format C++ hors scope (pas de C/C++ changé).
[Commandes, preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#host-physical-source-java).


### T172 — audit du fence de diagnostic entre épisodes

Avant modification du fence : étendre seulement MovementSourcePublication avec
une erreur describe après recherche trouvée, réparation explicitement commise,
puis autre erreur describe. Vérifier si le premier Throwable terminal est réutilisé
à tort dans le nouvel épisode de la même session. Rerun de cette seule catégorie
sur Windows pour établir le comportement ; toute correction devra rester bornée
aux transitions d'épisode réellement commises, puis régresser les consommateurs
directs de ces transitions. Ne pas élargir à une campagne globale.

Scope correctif avant tests : MovementSource{Contracts,Ownership,Publication},
IncrementalContext{Ownership,Publication}, NavigationContextEpochs,
StopRestartEpochs, SourceCompositionRepair : huit tâches par OS. Le diagnostic
est adopté seulement avec committed=true, pour repair et les deux reanchor via
le central repairResult. Pas de modification C/FFM ou d'algorithme natif.

Résultat du correctif : 16 tâches ciblées passent (huit/OS), dont les trois
scénarios avant/après commit et arrivée observée. Windows 7 s, Linux 3 min 18 s
compilation incluse ; aucune prétention de benchmark. Quatre Java formatés
22.1.8, idempotents/tokens conservés. Aucun input C/FFM/build natif, package ou
arbre ajouté. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#episode-planning-diagnostics).


### T172 P43c — sélection planaire complète

Scope avant tests : trois catégories PlanarControls{Frames,Diagnostics,Wire}Java
et NativeAbiJava, BindingRuntimeJava ; contrat C rgn.java-ground-contract pour
l'appel existant. Nouveau test FFM vérifie l'ancien export par projection sur
les mêmes entrées et le nouveau résultat (wire invalide/nul nettoyé, tags exacts,
axes et frame). Représenter plusieurs plans, directions et choix diagonaux,
neutral et les trois refus algorithmiques, seuils publics/ordre de validation.
Direct : cinq catégories Minecraft --check-client-input hors serveur, aucune
campagne Paper/Studio. Construire seulement rgn_java, rgn_java_profile_layout,
rgn_java_contract et l'ABI mismatch si ses inputs changent. Régénérer FFM sur les
deux OS ; garder le cap 65536. Réutiliser tous les arbres/caches/outils existants.
Pas de package, arbre, SDK ou archive nouvelle. C++ format/naming ciblés et Java
idempotence/tokens requis avant clôture ; unparsed explicites.

Le codec FFM planaire est séparé de la façade publique dans
internal.transport.controls.PlanarControlsWire. Rerun des cinq tâches JVM et
cinq catégories client sur les deux OS après ce déplacement ; aucune nouvelle
compilation native/génération nécessaire. CTest et nommage C/C++ précédents
restent pertinents : leurs sources n'ont pas changé.

Résultat : 22 contrôles distincts passent, 11 par OS (5 tâches JVM, un contrat C,
5 catégories client hors serveur). Les mêmes cinq JVM et cinq client passent
après séparation du codec. ABI 11, tous anciens layouts/exports/tags conservés ;
probe nouveau DTO taille/alignement/tous offsets, arguments FFM 64152/64121 sous
65536. C++ write/check 516 propres ; naming ciblé 3 couverts / unparsed [] /
513 hors scope, 2 TU sans diagnostic. Quatre Java formatés/idempotents/tokens
conservés. Pas de SDK/package/arbre/rapport brut nouveau, ni campagne globale.
[Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#complete-planar-controls).


### T172 P43d — rotation commune exacte, migration ABI 12

Scope fixé avant tests : Rotation{Axes,Values,Wire,Placements}Java (quatre
catégories). 216 triples d'axes/24 directs, refus réflexions et doublons ;
rotate/unrotate exacts finis/valeurs extrêmes et quaternion général sans snap ;
wire/tags/inactifs/null/overflow/ABI ; placement mixte cardinal explicite avec
bornes conservées, préparation puis effets observés. Régressions directes :
NativeAbiJava, BindingRuntimeJava, MixedJava/MixedParityJava, SourceCompositionFrames/RepairJava,
RegionalRouteJava (inclut RegionalRepairContract). C : mixed-contract et source-composition
frames suivant noms CTest existants ; probes layout et ABI mismatch. Cibles
explicites seulement, générations locales/bornées, pas de nouveau SDK/arbre.
Le format ABI 12 retire RgnMixedFrame, met à jour tous consommateurs de source
actifs et les probes. CPP format/naming ciblés, Java idempotence/tokens ;
steering.txt/foxglove/FlameGraph inchangés. Aucune ancienne preuve ABI 11 ne
qualifie automatiquement ce format ; archiver les nouvelles preuves du scope.

Complément avant rerun de SourceCompositionFramesJava et RegionalRouteJava
seulement : la composition garde son témoin quaternion 180 degrés en plus de la
déclaration cardinale équivalente ; le corpus régional alterne absence de rotation
et identité cardinale explicite. Ne pas perdre les chemins optionnels antérieurs
en introduisant le nouveau type. Les deux catégories sont rejouées sur chaque OS,
sans rebuild natif ni nouvelle génération.

Résultat : 28 contrôles distincts passent (11 JVM et trois C par OS), puis les
deux catégories enrichies passent également sur chaque OS. ABI 12 et tous les
nouveaux offsets qualifiés, génération locale 64653/64622 octets sous 65536.
CPP 518 propres, naming ciblé neuf fichiers couverts / unparsed [] / sept TU /
509 hors scope / zéro diagnostic. Dix-neuf Java formatés et deux compléments,
tokens conservés/idempotence. Aucun SDK/arbre/package natif/archive nouveau.
[Commandes, résultats et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#exact-placement-rotations).

### T172 P43e — préalable du fichier d'arguments jextract

Scope avant code/tests : testJextractArguments sur chaque OS, avec le vrai
launcher Java 25 (tokens nus, échappements, contrôles/Unicode). generateFfm local
seul : limite trop basse puis limite exacte/moins un ; refus attendu et hashes
des fichiers FFM/arguments inchangés au refus. Mesurer les tailles avec la même
sélection ABI 12, sans hausse du cap ni export retiré. Régénération nominale et
NativeAbiJava/BindingRuntimeJava comme consommateurs directs du généré. Pas de
build natif ou de campagne de navigation/Studio/Paper ; arbres/caches existants.
Petit probe Java compilé, classe et fichier d'arguments temporaires fixes bornés et supprimés
en finally ; pas d'archive ou copie de génération comme preuve.

Observation/décision avant rerun : sous Windows Cp1252, le @file UTF-8 altère
les deux chaînes Unicode et le direct altère le CJK. Catalogue ASCII strict dans
le @file, main/module au début du fichier ; chemins directs en encodage natif
représentable, refus explicite sinon. Le probe conserve les cas Unicode, NUL et
surrogate malformé ; aucune réduction silencieuse ni remplacement de caractère.

Résultat : probe final, génération nominale/exacte et deux consommateurs JVM
passent sur les deux OS ; refus attendus à 1 et 58651, 410 fichiers/OS inchangés
(contenu et timestamps) au refus. Fichier 58652 octets/OS, cap 65536 conservé,
409 sources/OS byte-identiques avant/après. Aucun build natif, package ou archive.
Un Java de probe formaté/idempotent, C++ hors scope. Les ressources géométriques
restent ouvertes. [Preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#jextract-argument-preflight).

### T172 P43e — ressources géométriques C

Scope avant code/tests : cinq catégories geometry-{topology,volume,resources,
ownership,consumers}. Builders existants, lecture locale/réglages/topologie,
queries Volume/IDs qualifiés, quotas/arrêt/callbacks, threads/reentrance/lifetimes,
deux contextes partageant une géométrie puis consommant après fermeture du handle.
Réutiliser le driver navigation_context_contract.c pour les parcours physiques.
Probes ABI 13 et FFM/NativeAbiJava et BindingRuntimeJava comme régressions de
frontière. Cibles explicites, pas de campagne ni nouveaux SDK/arbres/profils.
CPP format/naming scoped, Java idempotent/tokens. La façade Java et le partage
mixte restent à implémenter après ce transport effectivement consommé.

Régression directe ajoutée avant exécution : context-journeys, car le driver
commun a été factorisé pour parcourir un ou deux contextes ; garder le chemin
historique depuis données sur les deux domaines. Les quatre autres catégories
de ressources inchangées ne sont pas relancées après la seule correction du
témoin consumers : un volume homogène peut avoir un payload cellulaire nul.

Compléments avant rerun : resources couvre les quatre champs de cap de build
Volume, le stale classifier, le scratch des queries et le refus WORK_LIMIT du
visitor (distinct de CANCELLED/erreur). Rejouer resources/volume seulement après
le mapping de ce callback. Consumers garde builtin puis registre de recherche
personnalisé, pour prouver la substitution sur les nouveaux terminaux. Les parcours
Ground/Volume statiques et incrémentaux partagent toujours deux contextes après
fermeture de la ressource ; pas de changement de quotas pour les faire passer.

Avant rerun volume/resources : vérifier également cellRead avec référence prise
directement dans le résultat précédent, utilisé comme sortie. Le transport copie
la petite référence avant initialisation du résultat, sans modifier le kernel.

Résultat : 16 contrôles distincts, huit par OS, passent dans ce scope. ABI 13,
18 DTO/119 champs sondés ; arguments FFM 62169 octets/OS sous 65536. CPP 524
propres ; naming 13 fichiers/huit TU, unparsed [], 511 hors scope, zéro diagnostic.
[Commandes, résultats et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#geometry-resource-transport).

### T172 P43e — façades Java des ressources géométriques

Scope avant exécution : testGeometry{Topology,Volume,Resources,Ownership,Consumers}Java.
Lecture de topologie/settings double, pages bornées/reuse exact ; cinq régions,
cell IDs qualifiés et queries natives ; work/scratch/wire/callbacks/arrêt/refus ;
thread/closed/reentrant, borrow temporaire et classifier non retenu ; deux contextes
simples par ressource après fermeture de façade, plans/sessions jusqu'aux reçus,
factory personnalisée et refus physiques. Les tests réutilisent le driver physique
NavigationContextContract, sans copier l'algorithme ou les règles de sécurité.

Régressions directes : testNavigationContextValuesJava et testNavigationContextJourneysJava, car le
codec de géométrie Ground/source/variantes a été factorisé, et testNavigationContextOwnershipJava
pour le owner existant qui reçoit les nouveaux terminaux. Même scope Windows/Linux.
Pas de modifications C/ABI/FFM ; pas de campagne ou rebuild natif. Exclure buildNative
et generateFfm, outils/SDK/arbres existants. Java formaté/idempotent/tokens conservés ;
résultats/commandes archivés en docs, aucune archive brute ajoutée.
SourceCompositionWire consomme aussi le codec Ground factorisé : ajouter les
régressions directes testSourceCompositionJourneysJava et testSourceCompositionRepairJava.

Constat du premier passage : le test de reuse utilisait un résident créé sans
témoin, donc le backend reconstruisait correctement. Exposer buildReusable pour
la création initiale explicitement opt-in ; conserver build ordinaire sans témoin
et buildReusing avec résident obligatoire. Topology vérifie alors le témoin initial
puis le partage exact. Consumers utilise le terminal du builder composé, sans
remplacer ses révisions/grants. Rejouer ces deux seules catégories Windows ;
le premier passage Linux s'est arrêté à topology, les autres y restent à exécuter.
Complément avant rerun resources : volume Mixed ramifié avec scratch nul pour
cell/classify/visit, absence de valeur ou de callback sur refus natif. Rejouer
resources Windows uniquement ; le scope Linux complet reste à qualifier.

Résultat : **20 contrôles distincts passent**, dix par OS (cinq nouvelles catégories
et cinq régressions directes). Compléments Windows ciblés seuls ; le dernier
passage Linux qualifie tout le scope. Douze Java formatés/tokens/idempotence,
aucun C/ABI/FFM changé, pas de rebuild natif ou nouvel SDK. P43e reste ouvert
pour mixte/imports ; [preuves et commandes](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#java-geometry-resources).

### T172 P43e — ressources dans la composition mixte, ABI 14

Scope avant exécution : cinq catégories Java SharedGeometry{Assembly,Ownership,
Journeys,Resources,Frames}Java ; trois C composition-resident-{journeys,branches,
resources}. Quatre combinaisons construct/resident par domaine, deux contextes
consommateurs après fermeture, samplers propres au corps, physique statique et
réparée, placement non trivial, refus avant callback, quotas et branches inactives.
Régressions directes C composition-{journeys,resources,ownership,frames,repair,domains}
et Java SourceComposition{Journeys,Resources,Ownership,Frames,Repair,Domains}Java,
Geometry{Consumers,Ownership}Java ; NativeAbiJava et BindingRuntimeJava. Les probes
comparent tous les offsets des trois nouveaux DTO et des deux domaines modifiés.

Cibles explicites : rgn_java, rgn_java_source_composition_contract,
rgn_java_profile_layout, rgn_java_abi_mismatch, deux OS. Générations FFM locales
sous le cap 65536 existant, puis Java avec buildNative/generateFfm exclus. Aucun
build global, nouveau SDK/arbre/archive. C++ format/naming ciblé, Java formaté et
idempotent ; imports natifs privés, aucun calcul de navigation Java ajouté.

Résultat : **48 contrôles distincts passent**, 24 par OS (neuf C et quinze JVM).
SharedGeometryJourneys consomme également les deux ressources dans des contextes
simples après capture mixte et fermeture. ABI 14, trois nouveaux DTO/deux domaines,
33 offsets ; arguments 62487 octets/OS sous 65536. CPP 524 propres ; nommage quatre
fichiers/trois TU, unparsed [], 520 hors scope, zéro diagnostic. Six Java formatés
et idempotents. Aucun nouveau SDK/arbre/archive ; quatre anciens exécutables C
hors scope retirés, objets conservés. [Preuves/commandes](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#shared-composition-geometry).

### T172 P43e — import de topologie Ground hôte

Scope avant exécution : noyau ground-import-{values,contracts,precision,resources,
consumers}. Copie locale exacte/ownership, spans partagés et voisins dirigés ;
indices/metadata/arêtes/refus ; origine lointaine et borne de round-trip ; quotas
records/work/retained et échecs upstream sans fuite ; A*/Dijkstra réels sur
topologie importée. Régressions directes ground-{generation,parameters,precision,
resources} et backend-contracts, noms CTest relus, car GroundSettings::valid est
factorisé et le constructeur déplacé. Cibles kernel explicites, pas de campagne générale.

Raccord C/Java dans la même unité Ground avant clôture : cinq catégories Java
GroundImport{Values,Contracts,Resources,Ownership,Consumers}Java, consommation
physique simple/mixte statique/réparée et profils/corps existants ; ABI/FFM si
modifiés et régressions géométrie/composition directement touchées. Détailler les
commandes avant ces exécutions. Volume externe reste ouvert ; aucun handle vide
ou rebuild caché comme substitut. Arbres/objets/outils existants, aucun SDK nouveau
ou archive brute ; CPP format/naming ciblés et Java idempotence/imports.

Scope de frontière avant exécution : C geometry-import-{data,contracts,owners},
plus geometry-{topology,resources} et composition-journeys directement concernés.
Java : GroundImport{Values,Contracts,Resources,Ownership,Consumers}Java ;
GeometryTopologyJava/GeometryConsumersJava et SharedGeometryJourneysJava/SharedGeometryFramesJava,
NativeAbiJava/BindingRuntimeJava comme régressions directes. Cibles binding
rgn_java, rgn_java_geometry_contract, rgn_java_source_composition_contract,
rgn_java_profile_layout, rgn_java_abi_mismatch. Génération FFM ABI 15 locale sous
cap 65536 inchangé ; Java exclut ensuite buildNative/generateFfm. Noyau/librairies
existants consommés directement, aucune copie SDK créée.

T172 P43e Volume externe, scope historique retiré par
[C36](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md#external-volume-c-abi-retirement). Cinq catégories C
rgn.java-volume-host-{values,contracts,resources,ownership,consumers}. Provider
de trois slabs de tailles inégales et IDs 17/203/4097, sans SVO/rebuild ; quatre
queries, statut/presence/cellules mal formées, changement de révision, contrôle
fenv, tokens périmés/réentrance, quotas exacts et échecs ignorés latched, arrêt de
sink ignoré, double capture et fermeture refusée, A*/Dijkstra réels sur ce provider.
Ces tests de graphe ne remplacent pas les futurs parcours physiques Java mixtes.
Régressions C directes geometry-{volume,resources,ownership,consumers} et
composition-{journeys,resident-journeys,resident-branches}. Cibles explicites :
rgn_java, rgn_java_volume_host_contract, rgn_java_geometry_contract,
rgn_java_navigation_context_contract, rgn_java_source_composition_contract,
rgn_java_profile_layout, rgn_java_abi_mismatch. ABI16/probes sur deux DTO (14 champs)
et trois champs ajoutés à VolumeInfo ; stubs et métadonnées Java coordonnées.
JVM NativeAbiJava/BindingRuntimeJava/Geometry{Volume,Consumers}Java et
SharedGeometry{Journeys,Frames}Java comme régressions de cette unité C/metadata,
après génération/build explicites puis -x buildNative/-x generateFfm. Les nouvelles
façades de provider Java auront leur scope et leurs consommateurs physiques
avant clôture complète. Formatter/naming C++ ciblé, Java idempotent/imports ;
arbres existants sans nouveau SDK/archive ou campagne noyau/Studio/Paper.

T172 P43e provider Java, scope avant exécution : cinq catégories
VolumeProvider{Values,Contracts,Resources,Ownership,Consumers}Java. Provider manuel
de trois slabs/IDs non contigus ; metadata et quatre queries, inconnu conservé,
erreur de callback/métadonnée et révision changée, refus natif sur réponse
malformée, work/scratch/wire exacts et réduits, offre réutilisée sous quota de
bytes visités, refus ignorés latched, close refusé avec deux captures, expiration
et mauvais thread, maintien fort de l'owner. Physique : deux contextes Volume,
plans/sessions, puis deux contextes mixtes avec corps/profils 42/43, admissions,
commandes/reçus réels ; aucun appel classifier/SVO. Cause d'une demande défaillante
conservée après succès d'une sœur sur le même provider.
Régressions JVM directes : Geometry{Volume,Ownership,Consumers}Java,
SharedGeometry{Ownership,Journeys}Java, SearchQuery{Search,Resources,Ownership}Java
et IncrementalQueryOwnershipJava pour le contrat technique Context hérité.
Ce scope ne modifie aucun C++/layout ; pas de buildNative/generateFfm (exclusions
explicites), pas de réinstallation SDK ni campagne Kernel/Studio/Paper. JDK25,
libs/stubs ABI16 existants sur chaque OS et cache Linux distinct. Format Java
avec tokens/idempotence/imports ; aucune nouvelle archive brute conservée.
Compléments dans ce même scope : refus des régions absentes/inactives, puis
reset du diagnostic refusé pendant une metadata callback imbriquée. Après ce
garde partagé, rejouer les cinq catégories VolumeProvider sur les deux OS ;
les autres neuf régressions ne changent pas de protocole et restent au scope initial.

<!-- Scope T172 P46 : preuve de permis publique sur le pont JNI -->
`JniPublicPlanContract` resources/consumers couvre la borne wire exacte et
l'octet manquant, l'unique lecture et le refus de population périmée avant
traversée, puis la proposition et son reçu. `JniAvoidingExecutionContract`
resources/contracts couvre les autres formes de preuve et le quota séparé.
`FollowingOwnersContract`, `GroupContract`, `VolumeContract` et les deux
contrats de phases vérifient les consommateurs directs du lot candidat.
JDK25/-Xcheck:jni Windows/Linux, deux sens du garde 58/57 et C25, format
et naming des unités C++ touchées.

<!-- Scope T172 P46 : publication des en-têtes JNI -->
Sur les arbres Gradle existants, un init script temporaire ajoute au source set
main un répertoire de test sous build avec une classe Java et une méthode native.
Cibler `:rgn-java-bindings:publishJniHeaders` hors ligne, JDK25, avec la
génération FFM exclue après vérification de ses sorties locales. Vérifier l'ajout,
un passage sans modification, un changement du corps Java seul, une signature
modifiée et la suppression de la dernière méthode native ou de la classe.
Comparer les octets et l'horodatage de tout l'inventaire publié à chaque étape.
Vérifier l'ordre du graphe des deux configurations CMake. Supprimer la sonde
après son retrait du source set. Aucun build natif complet ou copie SDK.

<!-- Scope T172 P46 : quotas des phases autonomes -->
`JniPublicPhaseContract` composition/contracts/ownership/resources/consumers
couvre le scratch nul, les bornes exactes du wire, des clés et du travail,
et le refus avant callback pour un plafond modèle trop petit.
`CoordinationContract` et `SteeringModesContract` rejouent les deux
consommateurs publics en migration. Régressions directes :
`JniStandaloneSteeringContract` resources, `JniSteeringExecutionContract`
resources, les deux contrats de recette et programme, et
`JniPublicModelContract` resources/diagnostics/consumers. Windows/Linux avec
JDK25 et `-Xcheck:jni`, contrôle des cinq familles générées, format et naming C++.

<!-- Scope T172 P46 : ouvertures directes Mixed et protections de lissage -->
`MixedContract` couvre les quatre ouvertures, les ports, les coordonnées
world/local, les reçus, l'ouverture à 2 Kio, les refus de rôle, durée,
réparation ou quota avant callback et les modèles à révision partagée.
`MixedParityContract` compare les chemins direct et résolu
au même corpus C++ de trois repères. Vérifier le C25 natif avec
`rgn.java-mixed-contract`, puis les consommateurs directs de composition et
de lissage JNI et Volume. Windows/Linux JDK25 avec `-Xcheck:jni`, garde
JNI59/58 dans les deux sens, génération FFM bornée aux exports conservés et
contrôle format/naming des fichiers C++ touchés.

<!-- Scope T172 P46 : propriétaire de recherche régionale -->
Recompiler le noyau puis la bibliothèque Java dans les mêmes arbres
Windows/Linux. Cibler le contrat C `rgn.java-regional-route-contract`
et `RegionalRouteContract` sous JDK25 avec `-Xcheck:jni`. Vérifier la
progression, la copie complète sous plafond, l'invalidation par révision,
la reprise et les exclusions sous le grant existant. Rejouer
`JniRegionalPlanContract consumers`. Cibler aussi `rgn.native-regional`
pour `routed-ground`, `routed-volume`, `route-selection`, `route-refusals`,
`route-search-owner` et les quatre catégories `repair-*`. Contrôler format
et nommage C++.

<!-- Scope T172 P46 : requête régionale JNI et callbacks publics -->
Exercer la requête JNI avec les types publics `RegionalRoute.Input` et `Host`.
Cibler A*/Dijkstra, les crédits et limites des listes, le port cubique déclaré,
les refus et exceptions avant publication, la mise à jour des révisions et
la fermeture confinée. Rejouer le guide JNI existant et le contrat C régional
sur Windows/Linux. Vérifier le garde JNI dans les deux sens et le format C++.

<!-- Scope T172 P46 : raffinement depuis la requête régionale JNI -->
Exercer le raffinement de deux fenêtres depuis les callbacks publics avec
le même chemin natif. Vérifier les crédits de lookup, le refus avant le
provider, la révision périmée, la fermeture de la requête après préparation
et la destination conservée dans l'autorité d'exécution. Vérifier le
dernier pas, les mesures de chargement et un grant du plan déjà débité.
Rejouer les consommateurs du guide, la publication du plan de contexte
et la route C25 sous Windows/Linux.
Contrôler le garde JNI61/60 dans les deux sens, le format et le nommage C++.

<!-- Scope T172 P46 : provider de régions déclarées sur JNI -->
Cibler les parcours de plan régional avec `RegionalRefinement.Provider`
sur Windows/Linux. Vérifier le prix exact du transfert, le refus avant
lecture des lignes, les révisions, la topologie complète/partielle et la
durée de vie du modèle après fermeture de la fenêtre. Rejouer le provider
du guide JNI, la route C25 et la recherche finie échantillonnée qui partage
la source C++. Vérifier le garde JNI62/61, le format et le nommage C++.

<!-- Scope T172 P46 : géométrie régionale Ground et Volume sur JNI -->
Cibler Ground, Volume et un passage mixte avec placement tourné dans
`JniRegionalPlanContract consumers`, dont transfert exact, refus avant
callbacks, exception originale et fin des callbacks après acquisition.
Rejouer la route publique C25 et le contrat C qui partagent les propriétaires
de source, `rgn.regional-movement-*` et les cinq catégories `JniVolumeContract`
sur Windows/Linux. Contrôler le garde JNI63/62, le format et le nommage C++.

<!-- Scope T172 P46 : reprise régionale depuis un arrêt confirmé sur JNI -->
Exercer `JniRegionalPlanContract consumers` pour les providers déclarés et
géométriques. Cibler l'arrêt pending, le changement de destination, la reprise
exacte et le connecteur physique hors ancre après changement du monde.
Vérifier la séquence native et un nouveau reçu après fermeture du plan source.
Rejouer la requête JNI, la route C25 et son contrat C sous Windows/Linux.
Contrôler le garde JNI64/63, le format et le nommage C++.

<!-- Scope T172 P46 : réparation régionale et preuves d'exclusion sur JNI -->
Exercer `JniRegionalPlanContract consumers` et `JniRegionalRepairContract`
sur un vrai port parallèle. Vérifier le budget commun, les refus de preuve
incomplète, étrangère ou périmée, le seuil d'exclusions, le redémarrage et
le transfert sous l'autorité existante après fermeture de la requête.
Rejouer la route C25, le contrat C et les ouvertures de plan JNI non régionales
sur Windows/Linux. Contrôler le garde JNI65/64, le format et le nommage C++.

<!-- Scope T172 P46 : fermeture exclusive du monde régional JNI -->
`JniRegionalPlanContract` en composition, contracts, ownership, resources
et consumers. Vérifier fermeture refusée en présence d'un plan, poursuite
de son exécution et libération du monde après le plan. La catégorie consumers
inclut `JniRegionalRepairContract` et le prêt du monde par la route avant,
pendant et après un plan. Rejouer `RegionalRouteContract` public et jni-query,
`JniPublicPlanContract`, `JniStaticExecutionContract` et le CTest
`rgn.java-regional-route-contract` sous Windows/Linux avec JDK25 et
`-Xcheck:jni`. Comparer JNI66/65 dans les deux sens.

<!-- Scope T172 P46 : fabriques régionales publiques sur JNI -->
`RegionalRouteContract` public couvre recherche, plafonds, précontrôle physique,
transferts Ground/Volume/déclarés, autorité, arrêt et réparation. Rejouer ses
révisions et pages via jni-query. Ajouter les cinq catégories de chacun de
`JniRegionalPlanContract`, `JniPublicPlanContract` et `JniStaticExecutionContract`,
et le contrat C régional encore exporté. JDK25 avec `-Xcheck:jni` et garde
JNI67/66 dans les deux sens sous Windows et Linux. Format et nommage sur les
unités modifiées.

<!-- Scope T172 P46 : retrait des exports régionaux C -->
Régénérer FFM et la constante C27. Comparer les tables d'exports Windows/Linux
et contrôler l'absence des types, appels et du CTest régionaux historiques.
Exercer l'incompatibilité C25/C26 avec JNI67 dans les deux sens et
`NativeAbiContract` pour les autres layouts C. Rejouer la route publique,
ses pages JNI, les cinq catégories de `JniRegionalPlanContract`,
`JniPublicPlanContract` et `JniStaticExecutionContract`. Ground C et
ses catégories de suivi contrôlent les consommateurs restants. Vérifier
la capacité régionale depuis un vrai plan statique issu de C/FFM avec JDK25
et `-Xcheck:jni`. Auditer le format et le nommage C++ modifiés.
<!-- Scope T172 P46 : pilote multilangue de la factory statique -->

Cibler `SearchFactory` et `SearchQuery`. Régénérer search, incremental et
raw et comparer leurs artefacts, puis tester les refus du producteur et le
renommage d'un paramètre C++ dans les deux projections. Compiler le pont et
bindgen en C11 strict avec le noyau installé et sans outils Java dans le PATH.
Exercer les quatre catégories Rust et comparer le résultat de la factory
avec `SearchFactoryParity` sous JDK25 et `-Xcheck:jni`. Rejouer
`SearchRegistryContract` avec les produits Java Windows et Linux existants.
Réutiliser les builds, les outils et les paquets déjà présents.

<!-- Scope T172 P46 : état hôte Rust et publication de chemin -->

Cibler le pont du pilote de recherche, les callbacks de lecture, avancement,
annulation et copie issus de `SearchQuery`, et le partage du grant. Vérifier
la parité publique Java/Rust sur les étapes du chemin, l'expiration des vues,
le seuil exact de copie, le tampon intact après refus tardif et la libération
unique de l'état. Rejouer les scénarios Rust du même banc, ses layouts et le
test de dérive de génération. Utiliser JNI72 sur Windows et Linux, puis
contrôler le C11 et le nommage du pont depuis la base WSL existante.

<!-- Scope T172 P46 : graphe physique partagé des champs de destination -->
Windows/Linux. Cibler les cinq catégories C de `rgn_java_destination_field_contract`
et les cinq de `rgn_java_destination_table_contract`. Rejouer le contrat public
`DestinationFieldContract` et les lectures de `DestinationTableContract` sous
JDK25 avec `-Xcheck:jni`. Comparer les statuts, les compteurs et les tailles
des rapports C sur le même ABI. Vérifier la table des exports et le nommage
des unités C++ de ce lot en réutilisant les arbres natifs existants.

<!-- Scope T172 P46 : champ physique Ground sur JNI -->
Rejouer `DestinationFieldContract`, `DestinationTableContract` et les cinq
catégories de `JniGroundContract`, ainsi que les consommateurs C directs.
Comparer les seuils et statuts Ground au paquet
JNI72 sur Windows et Linux. Vérifier les causes hôtes, la dernière fermeture
et le refus réentrant, l'entrée Ground retirée de FFM et la compatibilité
des exports et des paquets installés. Cibler le formateur et le nommage des
sources possédées modifiées.

<!-- Scope T172 P46 : préférences de champ autonomes sur JNI -->
Rejouer le contrat Java des cinq projections de champ et ses consommateurs
de physique, les champs de destination et les catégories C directement liées.
Comparer au paquet JNI74 les résultats, les seuils de wire à chaque record,
les crédits et les refus de révision. Vérifier l'appel depuis un callback
sans transfert d'autorité, les paquets JNI75 et les projections FFM retirées.
Limiter le format et le nommage aux sources possédées.

<!-- Scope T172 P46 : champs Volume sur JNI et retrait FFM commun -->
Rejouer `DestinationFieldContract`, `DestinationTableContract`,
`JniVolumeContract` et les dix catégories C/C++ de destination sur Windows
et Linux. Comparer les rapports, seuils, causes et alias au paquet JNI73.
Vérifier le chargement des deux paquets JNI74, le retrait des façades et
des exports FFM orphelins et la conservation des exports C consommés.
Vérifier le classifieur au plafond avant lecture du chemin. Contrôler le
format et le nommage des unités modifiées.

<!-- Scope T172 P46 : préférences latérales et de section sur JNI -->
Windows/Linux et JDK25 avec `-Xcheck:jni`. Rejouer la phase steering Java,
dont le suivi Ground/Volume et les consommateurs de guide, et les bancs C
de steering et de destination. Comparer la parité des cinq requêtes avec
JNI75, chaque frontière de wire, les crédits, les révisions et l'ordre des
refus sur entrées non représentables. Vérifier les exports et les paquets
JNI76, les projections FFM retirées et le nommage ciblé des sources possédées.

<!-- Scope T172 P46 : cibles fixes et pose sur JNI -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Rejouer les contrats Java des cibles
et de composition ainsi que le banc C de steering. Comparer à JNI76 les
sorties et refus de lead, interception, offset et pose, dont les frontières
de wire des records optionnels, le zéro crédit, les entrées nulles et le
diagnostic `NO_PATH`. Vérifier les exports et les paquets JNI77, le retrait
des projections FFM orphelines et le format/nommage des sources du lot.

<!-- Scope T172 P46 : collections et échantillonnage steering sur JNI -->
Windows/Linux, JDK25 et `-Xcheck:jni`. Rejouer les bancs directs des cibles
et les consommateurs Java de composition et de suivi. Comparer à JNI77
les valeurs, diagnostics, octets et crédits aux plafonds d'entrées, de
wire et de conversion. Vérifier les listes ignorées ou incohérentes, les
types effacés, l'identité des exceptions d'itérateur, le parcours borné
et le curseur avant/après admission. Vérifier les paquets JNI78, les
exports C conservés et la suppression de `TargetWire` et de ses layouts.

<!-- Scope T172 P46 : isolation du support JNI -->
Réutiliser l'arbre natif du binding Java. Compiler le paquet JNI et le
banc C. Inspecter les commandes de compilation des deux cibles et de l'archive
commune. Comparer leurs exports à la révision précédente et rejouer le contrat
de catalogue Java avec rappels hôtes et les cinq catégories du modèle C.
