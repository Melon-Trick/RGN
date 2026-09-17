# Travail restant — BeyondTheStars

État au **15 septembre 2026**, avec les lots `ground-turn`, `replay-refinement`,
`ground-detail-portals`, `ground-origin-projection`, `ground-streaming-actions`,
`obstacle-admission`, `obstacle-owners`, `occlusion-voxels`, `ground-maintenance-retry`,
`ground-obstacle-sync`, `ground-obstacle-registration`, `ground-obstacle-padding`,
`motion-loop`, `retarget-cache`, `retarget-short`, `streaming-query`, `windows-engine` et `morton-lut`
validés dans les périmètres décrits ci-dessous.

Ce fichier est la checklist de clôture de l'objectif complet. Les stratégies et leurs
justifications restent dans [strat.md](strat.md), les défauts détaillés dans
[debt.md](debt.md). Il n'existe plus de pourcentage global fiable.

Une case non cochée signifie **non terminé ou non démontré**, pas nécessairement
« absent du code ». Auditer l'existant avant de créer une nouvelle abstraction.
Une case ne se coche qu'avec une preuve correspondant à son périmètre : commit,
test/scénario, résultat et, pour une optimisation, mesure avant/après.

Le SDK Java reste maintenu : API, ABI/FFM, tests natifs, format, Javadoc et publication.
La dernière validation indépendante est conservée dans le
[rapport du 15 septembre](test/benchmarks/reports/minecraft-removal-20260915/README.md).

## Point de départ acquis — ne pas refaire

Les cinq racines de packages, MotionPlan, l'ABI C/Java, les snapshots, le streaming,
les LOD, le scheduler, les actions et plusieurs admissions mémoire existent déjà.
Cela ne clôt pas leur intégration ni leur validation complète. Les 83 tests du
dernier lot concernent ce lot et ses consommateurs ; ils ne prouvent pas la
fluidité d’exécution, la parité Mercuna ou un plafond mémoire de tout le processus.

## 1. Priorité immédiate — résoudre les défauts reproduits

### Lissage Ground sur un virage en L

- [x] Extraire un test natif minimal du fixture `previewPreservesATurnAndTheExplicitDiscreteFallback` : Ground en L, links désactivés, départ `(-3, 0, 0)`, arrivée `(0, 7, 0)` en coordonnées natives. Preuve : `ground_trajectory_tests.cpp::previewGroundTurn`, géométrie/profil identiques ; reproduction rouge `build/ground-turn-before.log`.
- [x] Expliquer pourquoi les réglages par défaut retournent `FITTING_FAILED / NO_COLLISION_FREE_CURVE` : vérifier corridor sélectionné, support, prédicats et réparation des tangentes, sans présumer de la cause. Preuve : `build/ground-turn-probe.log` ; sommet du bord intérieur `(-1.5, 2.25, 0.1)`, segments de rayon nul admis, enveloppes positives refusées malgré les 12 réductions de tangentes. Voir `ground-turn` dans `strat.md`.
- [x] Corriger la cause sans désactiver les contrôles de collision, augmenter arbitrairement les tolérances ou maquiller le fallback en certification. Preuve : réparation locale bornée dans `navigation_trajectory.cpp`, oracle inchangé ; `ground-trajectory` passe les 16 variantes du L.
- [x] Démontrer un virage continu contenu dans le corridor quand il est géométriquement réalisable ; conserver un refus/fallback explicite quand il ne l'est pas. Preuve : `certifiedSamples`, 2 001 échantillons par variante, support/cordes/progression/tangentes vérifiés ; `convexBoundaryTurn` conserve un refus explicite pour un inset impossible.
- [x] Ajouter les variantes inversées, translatées, étroites, avec coins concaves/convexes et avec budget de fitting épuisé. Preuve : `ground-trajectory`, matrice 2 largeurs × 2 translations × 2 miroirs × 2 sens, bord convexe et 16 épuisements de budget ; `build/ground-turn-variants.log`.

Le lot `ground-turn` ferme le défaut natif reproduit. Les preuves natives et
leurs limites sont détaillées dans `strat.md` ; pas de gain CPU revendiqué.
Validation historique : 74/74 tests natifs complets, 64/64 minimaux et suite Java ABI ;
deux régressions de kernels sous Windows ARM64.
La DLL Engine passe désormais sous Windows ARM64 avec le wrapper atomique portable
existant : [lot `windows-engine`](test/benchmarks/reports/windows-engine/README.md).
Le contrôle multiplateforme global de la section 8 reste ouvert.

### Divergence streaming / monolithique

- [x] Actualiser le bilan du corpus sur la base `a69ea794` : 1 536 comparaisons Release, aucun trajet perdu ni contrôle structurel/origine en échec ; 36 routes supplémentaires et 49 différences d'actions restent à expliquer. [Rejeu et preuves du 11 septembre](test/fixtures/recast-v1.6.0/audit-20260911/README.md).

- [ ] Déterminer si l'échec vient du stade coarse, des coutures/portails, de la sélection du corridor ou d'une différence d'intégration.
- [ ] Corriger le défaut établi et transformer le cas en régression ; ne pas remplacer silencieusement le streaming par un build monolithique en production.
- [ ] Comparer existence, validité, actions et longueur du trajet streamé/monolithique après raffinement, puis après édition locale.
- [x] Corriger les rejets de portails dus aux hauteurs des polygones simplifiés sur terrain non planaire. Preuve : `ground-detail-portals`, capture des triangles détaillés, coalescence des intervalles colinéaires d'une même cellule et régression externe `ground-corpus.dungeon` ; [résultats et protocole](test/fixtures/recast-v1.6.0/VALIDATION.md).
- [x] Versionner un corpus externe reproductible et exécuter les comparaisons dans les deux sens, après raffinement et édition locale, avec/sans links. Preuve : trois scènes Recast v1.6.0 intactes, licence et SHA-256 vérifiés par CMake ; [audit de 1 536 comparaisons](test/fixtures/recast-v1.6.0/VALIDATION.md), divergences conservées explicitement.
- [x] Fermer le refus d'extraction verticale sur `undulating` sans assouplir le contrôle des marches. Preuve : reprojection détaillée de l'origine après le funnel, régressions CTest `ground-corpus.undulating-{walk,links}` dans les deux sens et après édition, et interpolation indépendante du support des origines ; [rapport](test/fixtures/recast-v1.6.0/ORIGIN_VALIDATION.md).
- [x] Corriger le trou de 2 m et la marche de 1 m traversant une couture : halo de capture, relais aux endpoints attachés et conservation des actions colinéaires. Preuve : `ground-streaming-actions`, 64 comparaisons (axes/sens/coordonnées négatives/édition), chutes à sens unique, links désactivés, cache, rollback et identité/endpoints dans `MotionPlan` ; [rapport et images](test/fixtures/recast-v1.6.0/ACTION_VALIDATION.md).
- [x] Corriger le faux succès à l'étage inférieur du témoin `nav_test`, paire 8 : sélectionner les projections avant le coût du trajet. Preuve : même test lié à l'ancienne/nouvelle bibliothèque, translations/résolutions/sens/édition, images natives et 1 536 comparaisons sans perte ; extras 36 → 6. [Rapport](test/fixtures/recast-v1.6.0/endpoint-projection-20260911/README.md). Ce périmètre fonctionnel ne vaut pas validation globale des performances.
- [x] Établir le contrat des sept variantes de projection : régression native sur 250 000 triangles, budgets, partiels et deux sens ; les assertions échouent avant le correctif et passent après. Les 29 captures restent strictement identiques au correctif du 11 septembre ; [preuves](test/fixtures/recast-v1.6.0/projection-contract-20260914/README.md).
- [x] Revalider le plafond streaming sur huit paires alternées le 14 septembre : médiane 287,256 ms, maximum 289,155 ms, huit séries sous 320 ms ; seuils et comparateur inchangés. Cette série ne clôt pas la campagne globale ni REG-002.
- [x] Réparer la configuration CMake propre après le lot de projection : séparer la façade Ground et l'algorithme de requête, identique après déplacement, au lieu de relever la limite de 600 lignes ; 87 tests passent.
- [x] Éviter les points temporaires des estimations Ground sans action : 110 551 allocations et 28 953 920 octets cumulés évités sous Memcheck, sans erreur/fuite ; 87 tests par version, 21 benchmarks contrôlés et 29 routes identiques. Médiane streaming 287,475 → 277,239 ms sur huit paires ; [mesures et échec global conservé](test/benchmarks/reports/ground-estimates-20260914/README.md).
- [ ] Terminer la campagne globale de non-régression sur une référence contenant le contrat de projection corrigé, avec contrôles de stabilité et tous les benchmarks/catalogues ; conserver la référence antérieure et ses échecs comme preuve du défaut.
  Le lot d'estimations est refusé sur `bounded-wall-pressure-64` (51,181 → 59,626 ms) à exécutables identiques. Le lot suivant, qui ajoute les contrôles de catalogues, s'arrête plus tôt sur `ground-streaming` à 343,478 ms pour 320 ms, avec le même binaire streaming. Les 20 scénarios des catalogues passent séparément sous contrôle, sans valider la campagne globale ; [résultats et refus conservés](test/benchmarks/reports/catalog-controls-20260914/README.md).
- [x] Produire des preuves visuelles reproductibles des tests avec triangles source, navmesh, corridors retenus et actions explicites : [captures natives et images](test/fixtures/recast-v1.6.0/evidence/README.md). Les corridors proviennent de `Path::topology`, pas des flags de la dernière requête de debug.
- [x] Intégrer l’audit strict du support des points dans le test corpus (`--audit-support`) et conserver les six extras dans les deux sens : 88 tests fonctionnels, 1 536 comparaisons, 280 973 points examinés ; mutation origine seule refusée. L’audit strict reste rouge sur 1 330 points d’`undulating` ; cette case valide l’outillage, pas le support général. [Preuves et images](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md).
- [x] Conserver les positions distinctes des arrivées d’action et connecteurs dans `PathComposer`, même à moins de 0,1 mm : régression rouge/verte, lint et campagne globale acceptés ; [preuves](test/benchmarks/reports/junction-endpoints-20260914/README.md), `1cf0e89f`.
- [ ] Établir le support des points de jonction hors des plages de corridor adjacentes et distinguer arrondis et projections. L’audit strict passe de 1 330/280 973 à 2 110/281 877 points refusés après conservation des endpoints distincts ; les deux captures sont conservées, sans tolérance élargie.
- [ ] Fermer les autres configurations de coutures avec actions et les routes supplémentaires/différences d'actions du corpus. Les contrôles d'identité et de support ne prouvent pas la validité corporelle de toute la route ni l'exécution physique ; voir STREAM-001 dans `debt.md`.

Preuve historique : `build/plan-preview-legacy-replay.log` rapportait un échec
streaming contre 211 points monolithiques. Les reproductions natives et le corpus externe restent les entrées de validation.

## 2. MotionPlan, suivi naturel et exécution réelle

### Lot utilisateur du 15 septembre — port, fluidité et atelier

- [x] Corriger le plafonnement de vitesse et le point hors corridor des rapports du port ; conserver le refus à 512 points et exposer le budget. Les deux scènes arrivent dans les deux sens, avant/après édition, avec le contrôleur seul et le runner : 16 parcours ; le nouveau contrat échoue avec les bibliothèques antérieures. [Preuves](test/benchmarks/reports/port-navigation-20260915/README.md).
- [x] Mesurer les phases de reconstruction et déporter import/build dans un job isolé ; refuser un résultat périmé, préserver l'ancienne scène sur erreur de lecture et garder éditable un terrain dont la construction native échoue. Contrats de job et comparaison graphique/sans interface retenus dans le même lot.
- [ ] Réduire les deux constructions de maillage détaillé du port, mesurer les très gros imports et permettre l'annulation ; la copie de géométrie reste synchrone.
- [x] Fournir 24 cartes distinctes, un runner sans dépendances graphiques et des rapports/captures. Comparaison GUI/headless exacte hors temps de calcul : 24/24 ; génération Windows/Linux identique après sérialisation float32, sans changement des résultats natifs.
- [x] Obtenir 24 arrivées sans échec et ajouter les critères de fluidité du catalogue : 24/24 cartes et 24 variantes sur Windows/Linux ARM64 (six régressions, deux sens, terrain initial/modifié). Durées, vitesse et épisodes au ralenti sont contrôlés par une politique JSON ; [preuves](test/benchmarks/reports/map-fluidity-20260915/README.md).
- [x] Porter le droit de vol par agent dans le profil natif et les builders C++/Java ; migrer les anciennes scènes, refuser un vol non autorisé et rejouer quatre croisements sol/vol. [Preuves](test/benchmarks/reports/agent-flight-20260915/README.md).
- [x] Regrouper lecture, pas, reset, export, bilan et mesures dans la Chronologie ; vérifier les clics ImGui et les captures natives.
- [ ] Proposer dans l'éditeur les transitions automatiques entre marche et vol avec décollage/atterrissage ; le programme choisit actuellement un domaine autorisé.
- [ ] Terminer la preuve globale de code inutilisé avec toutes les configurations : CLion absent, Cppcheck conserve des limites de parsing et des candidats d'API/dépendances. Le helper de tests sans appel et l'ancien mode global sont supprimés ; ce nettoyage ne certifie pas zéro code mort.
- [ ] Étendre la garantie de confort au-delà de ce catalogue : actions, contraintes dynamiques d'avoidance et simulation physique complète. Les budgets de durée et les contrôles de contact ne constituent pas une preuve universelle de trajectoire optimale.
- [ ] Fermer la non-régression historique de ce lot : 89 contrats fonctionnels par version passent, mais streaming dépasse 320 ms et les routes strictes changent après réparation des arrondis. Conserver le refus et examiner les captures/mesures, sans modifier les seuils.
- [x] Rejouer les 85 contrats natifs Windows/Linux, le corpus Recast, Java ABI/FFM, le lint Python, clang-tidy (18 unités modifiées) et la revue complète de duplication. Conserver les deux échecs éditeur historiques restants, sans relever leurs seuils.
- [x] Rejouer le contrat historique boîte/capsule : il passe sur Windows/Linux dans le lot fluidité.
- [x] Corriger le refus historique du second agent de saut : filtrer les endpoints projetés avant sélection, sans marge de cellule sur les capacités. Saut de 3,71 m exécuté dans les deux sens pour une portée de 4 m, régression native à trois échelles et Windows 135/135. [Preuves](test/benchmarks/reports/jump-range-20260916/README.md). Reprise Linux encore bloquée par WSL.
- [x] Vérifier les 112 entrées de la table C dans les downcalls Java et corriger la documentation Ground obsolète d'après le contrat FFM exécuté.
- [x] Exposer les deux solveurs d'avoidance à Java avec leurs cinq politiques, shapes, paires, obstacles, cycle de simulation et intentions ; vérifier 16 campagnes natives FFM, les croisements et la durée de vie. Ajouter le garde-fou de parité sur les 132 entrées C et les builders ; [preuves du lot en cours](test/benchmarks/reports/navigation-modes-20260915/README.md).
- [x] Corriger les refus comfort de patrouille et de vol ; 24/24 cartes et 24 variantes supplémentaires passent sous Windows et Linux avec les critères de fluidité inchangés. Contraindre ORCA au plan de vitesse propre à l'agent, borner les tangentes et sélectionner la courbe certifiée selon un objectif commun. [Preuves](test/benchmarks/reports/navigation-modes-20260915/README.md).
- [x] Éviter la dérive numérique des contrôles de segments et rejeter tôt les candidats en collision ; corpus indépendant de 480 segments, trois échelles et deux sens, plus le cas tangent conservé.
- [x] Revoir les duplications du lot : 1 090 groupes avec décisions explicites, supplément libclang et 12 passes PMD ; garde-fou historique validé. 48 unités modifiées passent clang-tidy, Java FFM/Javac/Javadoc/Spotless passent. Cela ne clôture pas LINT-002 ni la parité de toutes les familles C++.
- [x] Rejouer la comparaison globale du lot après récupération WSL : 89 tests de référence et 95 du candidat, 21 contrats/comparatifs, 29 variantes streaming identiques et 20 scénarios d'avoidance passent le 16 septembre. Trajectory : médianes 833,7 / 850,4 ms, contrôle 873,6 ms, plafond relatif 917,1 ms. Seuils inchangés ; les deux campagnes négatives restent conservées. [Rapport final](test/benchmarks/reports/navigation-modes-20260915/regression-recovered.json). La dette d'horloge REG-002 reste ouverte.
- [ ] Terminer l'inventaire sémantique de toutes les fonctions publiques C++ et de leurs équivalents C/Java ; l'audit des downcalls ne constitue pas cette preuve de couverture complète.

- [ ] Auditer la certification Ground sur tout le corridor sélectionné, y compris les unions de snapshots, les coutures, les étages et les dégagements supplémentaires.
- [ ] Vérifier la continuité de tangente des spans ordinaires ; mesurer les ruptures, courbures et à-coups au lieu de juger uniquement le statut de succès.
- [ ] Vérifier que le curseur ne saute aucune action, ne reboucle pas sur un segment proche et progresse correctement sur les chemins qui se croisent.
- [x] Empêcher une arrivée prématurée lorsqu'une courbe revient près de son départ, ainsi que le déclenchement anticipé de l'action suivante. Preuve : `ground-trajectory` reproduit deux boucles terminées au premier appel avant correction (`build/motion-loop-before.log`) ; 32 variantes, 16 000 observations ordonnées, attente initiale et réinstallation ; `provider-link-motion::loopBeforeAction` vérifie la frontière d'action dans le service. Les croisements internes et la projection générale restent ouverts.

Validation `motion-loop` : 77/77 tests natifs hors corpus en 22,62 s, suite Java
ABI et les anciens contrôles hôtes. Valgrind : 279 623
allocations/libérations pour Ground et 6 827 pour les actions, aucune erreur ni
fuite (`build/motion-loop-{final-native,java-abi,valgrind,actions-valgrind}.log`).
La [planche et sa capture](test/fixtures/motion-loop/evidence/README.md) sont
générées par la chaîne CMake/CTest existante, désormais quatre images par lot.
Les trois tests concernés sont rejoués après les dernières corrections d'export,
avec les cinq contrôles d'échec de génération ; clang-tidy, format et scan de dette
sont verts (`build/motion-loop-{final-targeted,visual-failures,tidy-final-clean}.log`).

- [ ] Valider le look-ahead sur virages serrés, faible vitesse, arrêt, reprise et changements de segment ; il ne doit pas provoquer de raccourci hors corridor.
- [x] Corriger la sortie de support du mur sculpté fourni le 14 septembre : conserver les coins nécessaires, contrôler le pas après accélération/jerk et aligner l'intégration de l'éditeur sur les pieds. Le fixture utilisateur arrive dans les deux sens, avant/après édition, avec le framework seul et dans l'éditeur ; le gabarit et les oracles restent inchangés. [Régression, rapports et limites](test/benchmarks/reports/editor-wall-20260914/README.md). Cette case ne clôt pas le confort global, les contacts dynamiques ni toutes les routes.
- [x] Distinguer approche lente, cible de visée mobile et blocage réel : progression lente près d'un coin, immobilité, déplacement résiduel après blocage et reprise franche sont testés ; le contrat historique de foule garde son exigence de blocage explicite. [Preuves du même lot](test/benchmarks/reports/editor-wall-20260914/README.md).
- [x] Conserver le dernier endpoint accepté comme référence de maintenance : refus rejouables, petits déplacements cumulés et invalidation après retarget externe. Preuve : `trajectory-shape::retargetCache` rouge avant correction ; `trajectory-retarget` passe de 8 000 observations incohérentes sur 10 000 à zéro, avec régression par le contrôleur et 77/77 tests natifs hors corpus. [Rapport, comparaison historique et limites](test/benchmarks/reports/retarget-cache/README.md). Le transfert géométrique général du curseur et les croisements restent à auditer.
- [x] Borner la projection après raccourcissement et maintenir la commande de retour tant que l'endpoint reste distant. Preuve : `trajectory-shape::shortenedTrajectory`, 48 variantes XYZ/sens/translation/longueur/mode, conversion hors plage et arrêt prématuré reproduits avant correction puis absents après ; [protocole et validation](test/benchmarks/reports/retarget-short/README.md). Le suivi physique et le transfert général entre courbes déformées restent ouverts.
- [ ] Vérifier les enveloppes de vitesse, accélération, freinage et jerk avec les limites réelles de l'agent, sans arrêt superflu à chaque waypoint.
- [ ] Fermer les lacunes d'atterrissage de KIN-001 : support physique, gabarits non sphériques, observation fraîche et mutations du monde après publication.
- [ ] Vérifier toute la chaîne des sauts Ground jusqu’à Engine/C/Java ; ne pas confondre les tests du helper balistique C++ avec cette chaîne.
- [ ] Tester les routes multi-providers et multi-actions dans les deux sens, les transitions sans déplacement, les annulations et les nouvelles destinations pendant une action.
- [ ] Définir puis implémenter le contrat corporel de Surface : rayon positif, support, plis, bords, trous et `captureMotionConstraint` retenu/révisionné (SURF-001).
- [ ] Valider le suivi Surface et Volume jusqu'à Engine/C/Java sans annoncer une certification de corps à partir d'un simple point-agent.


## 3. Corridors et visualisation fidèles

- [ ] Vérifier dans l’éditeur que corridor, route source, courbe affichée et action appartiennent à la même requête/génération.
- [ ] Vérifier le rafraîchissement du visuel après replanification, mutation, raffinement et changement de segment ; retirer les anciens snapshots au bon moment.
- [ ] Vérifier la fidélité géométrique des cordes d'affichage sur les virages étroits : les échantillons natifs ne certifient pas automatiquement chaque corde dessinée.
- [ ] Distinguer clairement courbe certifiée, fallback discret et connexion d'action ; ne pas dessiner un arc physique sans données natives correspondantes.
- [ ] Couvrir les niveaux de détail, preview sans mouvement, annulation et troncature avec absence de jonction artificielle entre spans.
- [ ] Mesurer coût de capture, allocations et coût de rendu sur les grandes routes ; utiliser un transport bulk si les appels d'échantillonnage individuels deviennent dominants.
- [ ] Vérifier que le budget visuel ne dégrade jamais le plan exécuté et que les rapports restent exploitables sous troncature.

## 4. Engine, C et Java — contrats complets et responsabilités

- [ ] Établir la matrice C++ → C → Java des fonctionnalités publiques : configuration, régions, agents, requêtes, MotionPlan, actions, corridors, diagnostics et budgets.
- [ ] Fermer les écarts réels de cette matrice et leurs tests de layout, ownership, fermeture, exceptions, annulation et durée de vie des snapshots.
- [ ] Décider explicitement de l'exposition du générateur balistique avec son oracle complet ; ne pas exposer un helper partiellement sûr comme une garantie d'exécution.
- [ ] Vérifier que les bindings transportent les contrats sans refaire recherche, fitting, progression, déviation ou replanification générique.
- [ ] Auditer les sept capacités déjà engagées de bout en bout, puis corriger uniquement les manques établis :
  - [ ] Requêtes Engine asynchrones, annulation et résultat périmé.
  - [ ] Recalcul automatique après édition locale et réutilisation du préfixe/suffixe encore valide.
  - [ ] Ordonnancement build/query unifié, priorités autour des agents et absence de famine.
  - [ ] LOD superposés : choix selon l'agent, changement de LOD et validité des caches.
  - [ ] Streaming hiérarchique longue distance et continuité lors du chargement/déchargement.
  - [ ] Obstacles temporairement immobiles : insertion, déplacement, retrait et reconstruction Ground cohérente.
  - [ ] Multi-waypoints jusqu'à C/Java, remplacement et annulation sans résurrection de destinations.

- [x] Conserver et reprendre les synchronisations Ground d'obstacles refusées, fusionner les notifications et réutiliser les régions déjà réussies. Preuve : `engine_async_publication_tests.cpp` — mur bloquant après reprise du budget, passage rétabli après retrait, deux régions avec refus partiel, tâche unique en file et repos après succès ; reproduction rouge `build/ground-maintenance-before.log`. Validation : 75/75 tests natifs hors corpus, Java ABI et Valgrind sans erreur ni fuite (`build/ground-maintenance-{native,java-abi,valgrind}.log`).

- [x] Conserver les obstacles intégrés dans une synchronisation Ground, inclure leurs triangles dans la limite d'entrée et garder la source hôte séparée. Preuve : `engine_async_publication_tests.cpp::groundSynchronizationPreservesObstacles`, échec avant correction (`build/ground-obstacle-sync-before.log`), puis routes dans les deux sens, source modifiée, génération inchangée réutilisée, refus atomique, déplacement et retrait sans boîte fantôme. Le chargement de nouveaux streams/LOD et la maintenance des marges sont traités ci-dessous.

Validation du lot `ground-obstacle-sync` : 75/75 tests natifs hors corpus, 31
contrôles hôtes historiques, Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-sync-{native,java-abi,valgrind,tidy-final}.log`).

- [x] Inclure les obstacles antérieurs au chargement initial des streams Ground et de tous les niveaux d'un lot LOD, avant publication. Preuve : `engine_async_publication_tests.cpp::groundRegistrationIncludesExistingObstacles`, deux échecs avant correction (`build/ground-obstacle-registration-before.log`), refus typé du second LOD sans région partielle, budget restitué, région distante préservée, capture de 14 triangles par stream, blocage immédiat dans les deux sens puis retrait sans boîte fantôme. Les builders monolithiques restent ouverts ; la sélection et la maintenance des marges sont traitées ci-dessous.

Validation du lot `ground-obstacle-registration` : 75/75 tests natifs hors corpus,
Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-registration-{native,java-abi,valgrind,tidy-final}.log`).

- [x] Sélectionner et reconstruire les régions Ground touchées uniquement par la marge d'un obstacle, y compris après déplacement/retrait. Preuve : `engine_async_publication_tests.cpp::paddedGroundObstacleAtBoundary`, huit cas axe/signe/ordre de chargement, 24 assertions rouges avant correction (`build/ground-obstacle-padding-before.log`), puis routes dans les deux sens, synchronisation, déplacement extérieur, retour et retrait verts (`build/ground-obstacle-padding-targeted.log`). Les voisinages LOD/3D généraux restent à valider.

Validation du lot `ground-obstacle-padding` : 75/75 tests natifs hors corpus,
Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-padding-{native,java-abi,valgrind,tidy}.log`).

## 5. Architecture, configuration et suppression de dette

- [x] Revoir les cinq propriétaires `world`, `navigation`, `planning`, `motion`, `engine` et identifier les ports hôtes manquants, sans confondre les 140 fonctions C couvertes en Java avec toutes les interfaces C++. [Revue et prochaines migrations ARCH-001](docs/extensibility_audit.md).
- [ ] Vérifier l'extensibilité de toutes les familles : contrats, stratégies, capacités effectives, paramètres C++/C/Java, sérialisation et vues. [Inventaire initial](docs/extensibility_audit.md) ; un header commun ne valide pas la substituabilité des modes.
- [x] Partager l'inspection Ground/Volume/Surface, streaming, Engine et repères mobiles, avec capacités, captures possédées, limites, ABI C/Java, rendu et rapports communs. Contrats Windows : 134/135 (seul échec historique du saut), minimal 75/75 ; Java complet/minimal et inspection Linux ciblée. [Contrat et limites](docs/navigation_inspection.md).
- [x] Partager les corridors Ground/Surface/Volume, leur géométrie typée et leur provenance jusque C/Java et au runner ; transformer leurs sommets dans les repères mobiles sans modifier les captures historiques. Capture volumique bornée, cinq algorithmes, trois échelles, éditions et trajets inversés ; Windows 137/137, minimal 77/77, Java complet/minimal. [Preuves](test/benchmarks/reports/corridors-20260916/README.md). Comparatif : 20/21, refus conservé sur les 24 octets supplémentaires de provenance par snapshot ; aucune amélioration temporelle revendiquée.
- [x] Partager les requêtes synchrones Java par `QueryableNavigation` et leur marshalling par `NativeQueries`, y compris l'appel Engine qui conserve sa sémantique d'exécution. Contrats FFM complets/minimaux et constructeurs historiques conservés dans le même lot.
- [x] Publier les régions natives Volume/Surface dans le contrat commun ; borner travail et scratch d'inspection, conserver ces limites en C/Java, scène, build graphique et headless. Supprimer le cache de régions Ground remplacé. Windows complet/minimal, FFM et corpus passent ; [preuves](test/benchmarks/reports/regions-20260916/README.md).
- [x] Publier la matrice des 25 groupes d'options et des algorithmes, avec support natif/adapté/refusé/inconnu C++/C/Java ; partager les refus Ground/Surface et l'annotation direction/courbure/vitesse. Corriger les budgets d'expansion et traces Ground. Windows 137/137, minimal 77/77, Java et clang-tidy ; [contrat](docs/query_capabilities.md), [preuves](test/benchmarks/reports/capabilities-20260916/README.md).
- [x] Généraliser les politiques personnalisées de recherche hors de Volume/Int3 : filtre, coût et heuristique communs Ground/Surface/Volume, builders et ports C/Java (ABI 1.37). Ownership en file, erreurs, repères, annulation/délais et segments lissés vérifiés ; Windows 138/138, minimal 78/78 et Java. [Contrat](docs/query_policies.md), [preuves](test/benchmarks/reports/query-policy-20260916/README.md).
- [x] Exposer une stratégie hôte de déplacement des points de lissage : même fitter/oracle, endpoints et enveloppe conservés, erreurs et retarget transactionnels, builders C++/C/Java (ABI 1.38). Les fonctions hôtes ne sont pas sérialisables en scène. [Contrat et limites](docs/smoothing_strategies.md), [preuves](test/benchmarks/reports/smoothing-strategy-20260917/README.md).
- [x] Exposer modèles physiques intégrés et personnalisés, registres retenus et configurations complètes C++/C/Java (ABI 1.39). Validation et adaptateur de plugin partagés, 38 valeurs par défaut générées ; erreurs, durée de vie et parité testées. Le runner éditeur ne consomme pas encore ce registre. [Contrat](docs/motion_models.md), [preuves](test/benchmarks/reports/motion-models-20260917/README.md).
- [x] Partager la conversion des 30 champs C et transmettre la politique complète aux plugins (API plugins 1.2) ; capacités/révisions de providers, compatibilité des anciens descripteurs et refus transactionnels vérifiés. Windows 143/143, minimal 83/83, Java et cinq unités clang-tidy ; [contrat](docs/plugin_query_contract.md), [preuves](test/benchmarks/reports/plugin-query-20260917/README.md). Les ports de création C/Java restent ouverts. Comparatif 20/21 : contrôle de référence `multi-domain` indéterminé, conservé sous REG-002.
- [x] Créer des providers C/Java retenus avec le même adaptateur que les plugins, les valeurs complètes de requête et les erreurs vérifiées de révision (ABI 1.40, plugins 1.3). Windows 144/144, minimal 84/84, Java et 21/21 comparatifs ; [contrat et limites](docs/host_navigation_providers.md).
- [x] Invalider les caches des repères sur déplacement et publication locale ; propager une révision indisponible dans les caches et les gardes de route. Les deux invalidations échouent contre `f442e073`, puis passent ; [preuves](test/benchmarks/reports/provider-host-20260917/README.md).
- [x] Exposer les planners intégrés et hôtes et leur registre générationnel en C/Java avec le même adaptateur de plugins, la même requête/writer et un snapshot Volume emprunté. Windows 145/145, minimal 85/85, Java sur les deux profils, huit unités clang-tidy ; [contrat et limites](docs/host_navigation_planners.md).
- [x] Partager les services d'invocation des politiques spatiales et historiques Volume, ainsi que l'observation, entre plugins/providers/planners C/Java (ABI 1.42). Déclaration explicite, erreurs transactionnelles, provenance et vues empruntées testées ; Windows 146/146, minimal 86/86, Java sur les deux profils. [Contrat et limites](docs/query_services.md).
- [x] Transférer un Path natif complet depuis les callbacks providers/planners C/Java sans perdre sa topologie, provenance, portails ou statistiques (ABI 1.43). Source fermée pendant le callback, générations périmées et écritures mélangées testées ; Windows 147/147, minimal 87/87, Java sur les deux profils. [Contrat et limites](docs/host_path_results.md).
- [ ] Compléter la construction manuelle et les lecteurs de tous les champs de Path en C/Java (discontinuités, topologie, provenance, portails et statistiques). Le transfert d'un Path natif entier est disponible en 1.43 ; les oracles physiques appartiennent aux plans/orchestrations, pas à Path. [Contrat](docs/host_path_results.md).
- [ ] Exposer les loaders Volume/Surface et archives dans les ports hôtes C/Java (ARCH-001).
- [ ] Exposer le propriétaire d'observer et les pipelines/événements Engine en C/Java sans déplacer les préfixes ABI embarqués ; raccorder le registre de modèles physiques au runner éditeur (ARCH-001).
- [ ] Raccorder les modèles physiques configurables au runner éditeur, à ses contrôles, rapports et scènes quand leur exécution et leurs contacts seront pris en charge ; ne pas sérialiser de callbacks hôtes.
- [ ] Confirmer la validation Linux globale lorsque WSL sera disponible ; le lot Windows ne prouve pas toutes les plateformes.
- [ ] Vérifier headers publics/privés, dépendances de liaison et sources : une migration de noms ne suffit pas à éliminer un couplage.
- [ ] Consolider les patterns réellement communs derrière les contrats existants ; supprimer les variantes remplacées et leurs appels morts, sans créer des helpers globaux sans usage commun démontré.
- [x] Croiser jscpd, PMD CPD et l'inventaire des corps sur 911 fichiers C/C++/Java, avec tests/support séparés, puis consolider union/padding de boîtes, appartenance à la grille et boucles SAT. Les seuils sont conservés ; 80 tests natifs, 21 contrats historiques, quatre images et 120 000 comparaisons SAT passent. [Audit et occurrences restantes](test/benchmarks/reports/duplication/README.md).
- [x] Partager `paintRectRegion` et le sweep Ground monotone/layer en conservant les filtres distincts : 54 cas sur les trois maillages Recast, 3 346 668 IDs de spans identiques avant/après, quatre refus d'allocation sans fuite/publication. Suite élargie : 83 tests natifs, 21 contrats historiques, quatre images ; CPD exact de production passe de 24 à 22 groupes. [Preuves](test/benchmarks/reports/ground-regions/README.md).
- [x] Partager les quatre validations positives caméra : 16 champs float/double, 112 rejets et 80 acceptations vérifiés avant/après ; ordre des exceptions et amortissement non négatif conservés. Les groupes de corps exacts Java de production passent de 4 à 2. [Preuves](test/benchmarks/reports/camera-validation/README.md).
- [x] Partager le comparateur des recherches classique, cinématique et hiérarchique : 1 440 permutations et 8 640 extractions vérifiées avant/après, avec égalités, zéros signés et bornes flottantes. Les groupes de corps exacts C/C++ de production passent de 10 à 9. [Preuves](test/benchmarks/reports/search-order/README.md).
- [x] Partager neuf primitives vectorielles entre les kernels Ground builder/query : 30 008 cas, 1 770 472 composantes identiques bit à bit, 54 partitions externes et 3 346 668 IDs conservés. Points d’entrée, ordre des opérations et aliasing existant maintenus ; les corps exacts C/C++ de production passent de 9 à 4 groupes. Neuf diagnostics de compilation et 18 alertes du header query nouvellement exposées sont corrigés, avec contrats entiers vérifiés. [Preuves](test/benchmarks/reports/ground-vectors/README.md).
- [x] Traiter les quatre derniers groupes de corps exacts C/C++ de production d’au moins 30 tokens : bornes et endian partagés, collecte des tuiles regroupée, surcharge const privée inutilisée supprimée. Quatre millions de vérifications de bornes, 327 680 motifs endian et contrats de tuiles/identités passent avant/après. [Preuves](test/benchmarks/reports/typed-helpers/README.md).
- [x] Partager la validité des composantes vectorielles Java et supprimer la surcharge privée de bornes entières remplacée par l'élargissement exact vers long. Les deux repères restent distincts ; 1 000 triplets, 30 rejets non finis et les bornes des 19 paramètres entiers passent avant/après. Aucun corps exact de production Java d'au moins 30 tokens ne reste détecté. [Preuves](test/benchmarks/reports/java-value-contracts/README.md).
- [x] Clore DUP-001 dans le périmètre audité : algorithmes confirmés consolidés, 965 candidats restants classés, 88 fichiers à erreurs de parse couverts par libclang, contrôle des décisions et rapports périmés ajouté à la CI. 85 tests natifs, 21 benchmarks et 168 métriques historiques conservées ; SDK et intégrations Java passent. [Clôture, preuves et limites](test/benchmarks/reports/duplication-closure/README.md). Le zéro global de duplication n’est pas revendiqué.
- [ ] Auditer les chemins de production qui reconstruiraient encore tout le monde ou un Engine par requête ; garder le monolithique comme oracle de test.
- [ ] Finir l'audit des valeurs de politique : budgets, subdivisions, réparations, coutures, batches et tolérances configurables ; laisser locales les constantes mathématiques et de format.
- [ ] Remplacer le vocabulaire fermé de `NavSemantic` par des identités extensibles et des règles de composition déterministes, sans allocation par expansion (SEM-001).
- [ ] Migrer les consommateurs C++/C/Java et tester catégories personnalisées, combinaisons, restrictions, priorités, coûts et limites de ressources.
- [ ] Lire et traiter le résultat complet du linter sur le périmètre first-party, pas seulement les fichiers du dernier patch ; justifier toute suppression ciblée.
- [x] Corriger les huit alertes de headers LINT-001 en conservant les conversions publiques, puis inventorier le lint global Windows : 265 fichiers analysés, 212 propres, 53 en échec et 261 diagnostics uniques suivis dans LINT-002. Régressions exhaustives des masques/clés, 80 tests natifs, 21 contrats historiques, quatre images ; [rapport](test/benchmarks/reports/clang-tidy-23/README.md). Le traitement global reste ouvert.
- [x] Corriger les 28 diagnostics d'includes de LINT-002 avec les dépendances propriétaires directes, sans modifier d'algorithme : nouveau balayage des 265 fichiers, 222 propres, 43 en échec et 233 diagnostics restants ; 80 tests natifs, 21 contrats historiques, quatre images validés. [Rapport](test/benchmarks/reports/clang-tidy-23/includes.md).
- [x] Traiter 44 diagnostics API C/plugins de LINT-002 sans changer les valeurs ABI : 31 flags/quatre tailles comparés en C17 et C++20, 117 exports C et quatre entrées de plugins conservés ; 80 tests natifs, 21 contrats historiques et 31 contrôles hôtes historiques passent. Balayage complet : 243/265 fichiers propres, 189 diagnostics restants ; [preuves et suppressions ciblées](test/benchmarks/reports/clang-tidy-23/api.md).
- [x] Traiter 95 diagnostics des tests C sans perdre d'assertion après un échec : 94 expressions conservées, 16 séquences de résultats et trois mutants fautifs détectés par la suite ABI. Balayage complet : 249/265 fichiers propres, 94 diagnostics restants ; [preuves et non-régression](test/benchmarks/reports/duplication/README.md).
- [x] Corriger les 61 alertes bitwise Ground/hiérarchie de LINT-002 sans suppression : indices locaux partagés, formats et masques conservés. 86 tests natifs passent sous Windows et GCC/WSL ; 21 benchmarks Windows, 168 métriques historiques et captures Recast identiques, contrats avant/après sous UBSan. WSL Debug : 20/21 benchmarks, plafond streaming suivi dans PERF-001. Scan complet : 269 unités, 251 propres, 33 diagnostics restants ; [preuves](test/benchmarks/reports/packed-masks/README.md).
- [x] Corriger les 12 alertes Morton et le mauvais décodage LUT 2D reproduit sous WSL ARM64, sans changer les tables : 2 525 824 cas par oracle indépendant, avant/après Windows et UBSan WSL ; 87 tests Windows/WSL, 66 en core. Campagne complète de confirmation et campagne core conformes : 21/17 benchmarks, 29 routes identiques et 20 scénarios avoidance. Scan de 270 unités, 21 diagnostics restants ; duplication inchangée. Le premier refus chronométrique à binaires identiques reste archivé dans REG-002. [Preuves et limites](test/benchmarks/reports/morton-lut/README.md).
- [ ] Réconcilier les sections historiques de `strat.md` et `debt.md` avec l'état courant, corriger les liens obsolètes et supprimer les instructions contradictoires.
- [ ] Documenter chaque stratégie dans le code propriétaire : invariant, coût, borne, hypothèses et condition de fallback.

Le nettoyage vise les implémentations redondantes ou remplacées, pas les notices
de licence requises, qui ne sont pas une dette d'architecture.

## 6. Budget mémoire transversal et low-memory

L'admission existante couvre déjà plusieurs registres, graphes, agents, requêtes
et snapshots. Il faut vérifier les trous restants, pas créer un second ledger.

- [ ] Cartographier allocations persistantes, scratch, copies et générations simultanées par pipeline ; distinguer payload admis et mémoire totale du processus.
- [x] Admettre les records/buckets d'observations d'obstacles dans le ledger Engine existant ; refus atomique, retrait, réutilisation et destruction vérifiés en C++ et ABI C.
- [x] Admettre les tableaux et objets propriétaires d'occlusions des observations, ainsi que les entrées temporaires de remplacement. Preuve : `engine_obstacle_publication_tests.cpp::ownerAdmissionSweep`, six combinaisons promotion/déplacement/retrait × volumes distincts/aliasés, refus atomique, relance et charge exacte ; `c_api_engine_memory_tests.c::obstacle_owner_admission` vérifie le refus de promotion avec sortie et temps d'observation préservés.
- [x] Vérifier la destruction des propriétaires admis sous allocation refusée, avec retrait différé dans un volume qui survit à l'Engine et snapshot ancien inchangé : `admittedOwnerDeferredLifetime`.
- [x] Admettre les nœuds/control blocks de retrait différé et les nœuds/buckets des ensembles de voxels, y compris leur préparation par rasterisation et leur durée de vie au-delà de l'Engine. Preuves : `admittedOwnerDeferredLifetime` rouge avant correction, puis `voxelStorageAdmission` (budget nul, croissance refusée/relancée, clear/update, copie survivant au ledger).
- [ ] Admettre le scratch profond de publication/reconstruction Volume et le chevauchement de ses générations ; ne pas le confondre avec les ensembles de voxels des propriétaires.
- [ ] Fermer l'admission des préparations/reconstructions Volume et Ground restantes, y compris le chevauchement ancien/nouveau et les propriétaires différés.
- [ ] Auditer les caches de clearance, la sélection temporaire des volumes, le post-processing, les résultats/batches et les copies sous mutation concurrente.
- [ ] Auditer les allocations imbriquées et les getters/retours publics encore hors couverture ; tenir compte des objets et control blocks, pas seulement des tableaux principaux.
- [ ] Définir et mesurer séparément la mémoire Java : captures, conversions, snapshots visuels, rapports et files de résultats.
- [ ] Prouver l'éviction sous pression, le maintien des entrées actives et la libération après fermeture des dernières vues, y compris après destruction de l'Engine.
- [ ] Vérifier les refus de budget et leur rollback sur les chemins nouvellement couverts, sans repartir dans un audit illimité de tous les cas d'OOM au détriment du produit.
- [ ] Mesurer le pic réel sur streaming prolongé, plusieurs agents, éditions répétées et millions de triangles ; expliciter l'écart entre budget contractuel et RSS/working set.

Preuve avant correction : `build/obstacle-admission-before.log`. Régressions permanentes :
`engine_obstacle_publication_tests.cpp` et `c_api_engine_memory_tests.c`. Validation :
75/75 tests natifs hors corpus, suite Java ABI, Valgrind sans erreur ni fuite
(`build/obstacle-admission-valgrind.log`). Le budget reste distinct de la mémoire totale du processus.
Le lot `obstacle-owners` passe également les 75 tests hors corpus et Java ABI ;
Valgrind C++/C vérifie 274 486 / 123 987 allocations-libérations sans erreur ni fuite.
Preuves : `build/obstacle-owners-{native-final,java-abi,valgrind-final,c-valgrind}.log`.
Le lot `occlusion-voxels` valide 75/75 tests hors corpus et deux consommateurs
du SDK installé (`build/occlusion-voxels-{native,consumer}.log`). La migration
du type C++ est documentée dans `docs/api_stability.md` ; ABI C/Java inchangée.
Suite Java ABI validée ; Valgrind : 344 885 allocations/libérations, aucune erreur
ni fuite (`build/occlusion-voxels-{java-abi,valgrind}.log`).

## 7. Algorithmes et performances mesurées

- [ ] Vérifier l'état réel du full build SVO Morton/radix prévu ; conserver les réparations incrémentales et comparer les résultats sur le même corpus.
- [ ] Vérifier binning spatial, buffers réutilisés, rejet par révision/hash et travail limité aux tuiles sales, sans éliminer de géométrie nécessaire.
- [ ] Auditer les prédicats topologiques sensibles aux epsilon ; introduire le repli adaptatif/exact là où une reproduction le justifie.
- [ ] Vérifier la réparation incrémentale du chemin et la validité du suffixe retenu après modification locale.
- [ ] Actualiser les benchmarks Ground, Surface, SVO/vol, multi-domain et avoidance ; chaque scénario vérifie aussi la validité et les fonctionnalités du résultat.
- [ ] Ajouter/maintenir scènes de millions de triangles, longues distances, coutures, canopée, diagonales, goulets, LOD, éditions locales et foules.
- [ ] Séparer capture → normalisation → rasterisation → régions → contours → polymesh → detail mesh → links → query → corridor → MotionPlan → publication.
- [ ] Mesurer p50/p95/p99, débit, allocations, octets copiés, mémoire persistante et pic scratch sur une machine/configuration identifiée, avec cold/warm/dirty séparés.
- [ ] Vérifier zéro rebuild sur monde inchangé et travail proportionnel à la zone modifiée sur le chemin dirty.
- [ ] Démontrer les cibles de `strat.md` sur les scénarios définis : dirty-tile < 20 ms p95, query locale < 2 ms p95, MotionPlan < 1 ms p95.
- [ ] Mesurer explicitement l'objectif 250 000 triangles / pipeline < 20 ms ; ne pas confondre cache hit, temps de requête et premier build complet.
- [x] Résoudre PERF-001, dépassement historique `ground-streaming` sous WSL ARM64 Release : plafond inchangé de 320 ms pour 32 recherches, huit paires alternées avec 8/8 mesures conformes (maximum 301,158 ms), médiane 353,536 → 282,0985 ms (−20,2 %). 21/21 contrats Release passent, 29 variantes de routes identiques, Memcheck avant/après sans erreur ni fuite ; [clôture et preuve visuelle](test/benchmarks/reports/perf-001/README.md).
- [x] Retirer la remise à zéro des queues de buffers Ground et les estimations vers les états fermés des recherches complètes, sans changer les capacités ni élaguer les frontiers partiels. Preuve : 29 variantes avant/après avec 2 199 278 octets de routes/corridors identiques, 80 résultats fonctionnels `Passed` dont les trois corpus Recast, quatre images régénérées, Memcheck Ground/multi-domain sans erreur. La validation de performance reste sur la case précédente ; [rapport](test/benchmarks/reports/streaming-query/README.md).
- [ ] Publier octets/m² Ground, octets/nœud SVO, octets/route et pic global ; inclure la durée de vie des snapshots retenus.
- [ ] Reprendre les flamegraphs sur les goulets mesurés, vérifier avant/après à fonctionnalités égales et committer les gains avec `[TICKET-ID] perf(flamegraph): <amélioration> <gain mesuré> et cause`, selon [convention.md](convention.md).
- [x] Valider le garde-fou automatique avant/après Release : 86/86 tests sur chaque version, 21/21 contrats, 20 benchmarks en huit paires, 162 compteurs par paire et 29 routes identiques. Les deux défauts compilés et le véritable ancien binaire PERF-001 sont rejetés ; 11 tests du garde-fou passent sous Windows et WSL. CI raccordée, exécution hébergée restant à constater. [Preuves et rejeu](test/benchmarks/reports/native-regression/README.md).
- [x] Modulariser et assembler le garde-fou : moteur indépendant de Ground, profils JSON hérités/versionnés, 21 benchmarks natifs dont `link-publication`, 20 scénarios des catalogues avoidance et 29 variantes streaming. Profil complet : 86/86 tests par version ; profil core sans Ground/avoidance : 65/65 et 17 benchmarks. Les 21 tests du framework passent sous Windows/WSL et les deux défauts compilés sont rejetés. [Profils, mesures et preuves](test/benchmarks/reports/modular-regression/README.md).
- [x] Ajouter des contrôles bornés de la référence et une calibration partagée avec le moteur : 21 benchmarks réels, 546 exécutions avec chauffe, tous conformes sous WSL ARM64 Release ; 31 tests du framework passent sous Windows/WSL. Les profils complet (87 tests par version, 21 benchmarks) et minimal (66 tests, 17 benchmarks) passent, ainsi que les 29 variantes streaming et les 20 scénarios des catalogues ; deux défauts compilés restent rejetés. Une mesure instable reste bloquante, aucun seuil n'est relevé, les arrêts d'infrastructure restent archivés. [Protocole et preuves](test/benchmarks/reports/timing-controls/README.md).
- [x] Étendre les contrôles partagés aux temps internes des catalogues : 20 scénarios conformes sur 52 exécutions natives, 36 tests du framework Windows/WSL ; contrôles instables et ralentissements toujours bloquants, aucun refus ni pic supprimé. [Rapport et image](test/benchmarks/reports/catalog-controls-20260914/README.md). Ce point ne clôt pas REG-002 ni la campagne globale.
- [x] Ajouter le diagnostic ciblé d'un timer interne et les compteurs CPU Linux : 42 tests Windows/WSL, 26 exécutions du streaming inchangé et 26 d'une sonde CPU dérivée ; dépassements conservés. OpenSSL et une attente sans calcul montrent un écart d'environ 9 % entre temps écoulé WSL et Windows. [Données, sondes et image](test/benchmarks/reports/stream-diagnostic-20260914/README.md).
- [ ] Établir une horloge de référence fiable pour cette machine avant d'attribuer les pics streaming à l'ordonnancement, au CPU ou à la virtualisation. Ne pas soustraire directement les temps CPU/écoulé observés ni appliquer un facteur de correction de 9 % ; la divergence ne prouve pas la cause des pics.
- [ ] Ajouter des seuils de régression appropriés aux machines de référence ; un schéma de benchmark valide n'est pas une preuve de performance. REG-002 conserve un refus sur deux binaires identiques puis des contrôles conformes, sans assouplissement : caractériser la stabilité des mesures, [preuve](test/benchmarks/reports/morton-lut/README.md).

## 8. Conditions de clôture de l'objectif

- [ ] Chaque report exploitable possède un rejeu déterministe ; les défauts corrigés ont une régression minimisée et versionnée.
- [ ] La matrice de scénarios couvre déterminisme, diagonales, descentes, escaliers, chunks, coutures, LOD, révisions, actions et destinations mobiles.
- [ ] Les tests vérifient qualité du chemin et exécution, pas seulement `SUCCESS` : sortie de corridor, boucles, demi-tours, actions, vitesse et progression.
- [ ] Rejouer les suites natives complète/minimale, Windows/Linux, les contrôles ABI/C/Java sur le commit final applicable.
- [x] Débloquer Engine avec libc++ sous Windows ARM64 et rejouer la suite complète Release : wrapper atomique existant, conversions explicites, fixture deque portée sans retrait d'assertion. Preuve : 80/80 tests natifs dont trois corpus Recast, 21/21 contrats historiques inchangés, quatre images ; [rapport `windows-engine`](test/benchmarks/reports/windows-engine/README.md). La reprise Linux/WSL et le lint global restent ouverts.
- [ ] Vérifier format, lint complet, documentation, frontières d'architecture et tests mémoire/concurrence appropriés aux changements.
- [ ] Réactiver/valider les gates CI quand le quota le permet ; distinguer impossibilité d'exécuter la CI et échec réel du code.
- [ ] Supprimer les chemins remplacés, fermer les dettes prouvées résolues et conserver explicitement toute limite restante.
- [ ] Committer tous les lots validés et vérifier l'état Git final ; ne pas inclure accidentellement logs, rapports volumineux ou outils générés.
- [ ] Réaliser l'audit final exigence par exigence. Ne déclarer l'objectif terminé que lorsque toutes ses obligations sont démontrées, sans revendication non mesurée de supériorité sur Mercuna/Nav3D.

## Outillage de lecture du code — 9 septembre 2026

- [x] Préparer un fork local modifiable de Codebase Memory dans `tools/`, avec version source et archive épinglées, lanceurs WSL/PowerShell et exclusions du graphe. Index réel et protocole MCP testés sur le dépôt ; [installation, preuves et limites C++](tools/codebase-memory-mcp/README.md). Le branchement dans la configuration d'un client et la correction des relations heuristiques ne sont pas revendiqués.

## Règle de suivi

- [x] Trier les outils par usages vérifiés, conserver les wrappers et tests découverts, rendre les sept analyseurs optionnels téléchargeables à la demande et corriger le chemin du simulateur de soak. [Inventaire du 11 septembre 2026](tools/README.md) ; six tests de sélection Linux/WSL passent sans réseau, y compris le verrou de versions en CRLF. La CI distante de soak reste à exécuter.
- [x] Compléter `AGENTS.md` avec les conventions de travail, validations, visualisations et entretien des outils ; retirer la copie de référence des mappings Git locaux de l'IDE pour éviter l'historique affiché en double.

Le tableau courant est [tickets.md](tickets.md). Les identifiants, types, statuts
et titres de commit suivent [convention.md](convention.md).

- [x] Centraliser les 10 tickets actifs de `debt.md` dans `tickets.md`, définir les conventions de tickets/commits dans `convention.md` et les relier aux consignes du dépôt ; retirer les tickets clos du suivi actif, avec historique dans Git et sans registre d'archives supplémentaire.

Pour fermer une case, ajouter la référence de preuve à sa ligne. Si une tâche reste
ouverte parce que sa validation manque, écrire la validation manquante plutôt que
« presque fini ». Priorité : défaut reproduit → correctif → régression → essai
produit ; ensuite optimisation mesurée. Ne pas convertir le nombre de cases ou de
commits en pourcentage artificiel d'avancement.

Pour chaque nouveau benchmark ou élargissement de scénario, rejouer les anciens
tests et contrats de benchmark concernés, en conservant leurs vérifications de
validité. Comparer avant/après sur la même machine et la même configuration ;
publier les gains seulement s'ils sont mesurés, sans masquer une régression ni
assouplir une baseline pour faire passer le nouveau code.

### Présentation des preuves visuelles — 8 septembre 2026

- [x] Expliquer chaque symbole dans les images, agrandir la vue 3D et conserver un facteur vertical fixe ×4 avec graduations en mètres pour toutes les scènes.
- [x] Afficher les temps natifs de construction/recherche et les métriques du résultat correspondant ; rejouer les fixtures et le terrain Recast externe pour exporter des mesures réelles.

### Tests visuels supplémentaires — 9 septembre 2026

- [x] Exporter les états réels des obstacles Engine et produire des planches avant/après avec grille, navmesh, corridors retenus, boîtes/marges, temps de calcul et révisions. Preuve : `ground-obstacle-visual`, 24 recherches directionnelles et quatre conservations de révision ; [12 captures et trois planches relues](test/fixtures/engine-obstacles/evidence/README.md).

Pour les prochains lots géométriques, compléter les régressions par des captures
visuelles lorsque le scénario s'y prête, avec légendes brèves et métriques natives.
Validation : 76/76 tests natifs hors corpus, clang-tidy et rendu des archives gzip
verts (`build/obstacle-visual-{native,tidy-final}.log`).

### Automatisation des preuves visuelles — 9 septembre 2026

- [x] Raccorder assertions natives, capture et rendu des obstacles à une commande CMake et à CTest, avec dépendances Python optionnelles. Preuve : cible `beyond-the-stars.visual-evidence` exécutée sous WSL ARM64, 12 captures et trois PNG relus (`build/visual-automation-target.log`).
- [x] Configurer l'archivage CI des PNG/JSON uniquement pour un lot terminé, préserver l'environnement du calcul et empêcher la réutilisation d'anciennes images après échec. Workflow `native.yml` raccordé ; son exécution distante reste à constater après push. [Commande et protocole](test/fixtures/engine-obstacles/evidence/README.md).

Contrôles d'échec : processus natif refusé, dépendances de rendu absentes, route
incohérente sous Python optimisé et configurations sans dépendances/Ground.
Les cinq contrôles passent, sans sorties périmées ni suppression de fichier tiers
(`build/visual-automation-failures.log`). Rendu gzip relancé ; format de 503 fichiers,
scan de 790 sources de production et syntaxe YAML vérifiés.
Suite complète : 80/80 tests natifs en 418,40 s, dont les trois essais du corpus
Recast externe et la génération CTest en 7,75 s (`build/visual-automation-native.log`).

## Éditeur de bureau — EDIT-001 (14 septembre 2026)

- [x] Fournir une scène de port éditable du pont au sommet : 56 objets, trois agents, six arrivées aller/retour et captures natives. [Scène et preuves](test/benchmarks/reports/editor-port-20260915/README.md).

- [x] Vérifier les lanceurs dans PowerShell 5.1/7 et Bash/WSLg : compilation, import/capture, chemins avec espaces et erreur de build absent. [9 contrôles réels](test/benchmarks/reports/editor-launcher-hosts-20260915/README.md).

- [x] Lancer depuis `tools/editor` sans CMake global ni CLion : découvrir les outils du dépôt, réutiliser le build éditeur de ce checkout et conserver les chemins de l’appelant. [Lancements natifs et reproduction](test/benchmarks/reports/editor-launcher-20260915/README.md).

- [x] Rejouer sous Windows ARM64 les anciens échecs boîte/capsule, second agent de saut et mur : tests conservés, 135/135 après correction du saut. [Échecs initiaux](test/benchmarks/reports/minecraft-removal-20260915/README.md), [validation actuelle](test/benchmarks/reports/jump-range-20260916/README.md).
- [ ] Rejouer le correctif du saut et la campagne globale sous Linux après récupération WSL ; l'arrêt global du 16 septembre reste bloqué.

- [x] Refuser l'exécution des départs dont les corps se chevauchent après projection, y compris immobiles et paires d'agents ; recontrôler au reset. [Régression rouge/verte, Windows/Linux et corpus](test/benchmarks/reports/editor-start-20260914/README.md). Pas de placement libre automatique ni de garantie physique globale.

Preuves et commandes : [Navigation Studio](tools/editor/README.md),
[90 contrats fonctionnels et images natives](test/benchmarks/reports/editor-20260914/README.md).

- [x] Deux vues natives distinctes : navigation et édition du terrain, échelle isotrope.
- [x] Générer, sculpter, ajouter des solides, annuler et sauvegarder le terrain.
- [x] Remplacer les demi-vues par deux onglets ; huit primitives paramétriques, sélection 3D, poignées TRS, grille, duplication, suppression et annulation/rétablissement. [Contrats et captures Windows/Linux](test/benchmarks/reports/editor-objects-20260914/README.md).
- [x] Afficher et filtrer les véritables régions Recast ; préserver les objets dans le schéma JSON 2 et relire le schéma 1.
- [x] Corriger le refus d'une traversée d'arête réelle révélé par une boucle d'agent, sans epsilon ; conserver la régression native rouge/verte et 168 métriques sur 21 benchmarks. [Preuves STREAM-001](test/benchmarks/reports/ground-shared-edge-20260914/README.md).
- [x] Importer OBJ Recast, scénarios, scènes et rapports JSON ; conserver la scène de régression importée au format JSON.
- [x] Placer départ/arrivée, afficher chemins, navmesh, liens, tuiles, vertices et voxels.
- [x] Runner natif multi-acteurs, pas/reset et calques expliqués ; blocage ORCA explicite.
- [x] Mutualiser le lecteur OBJ et supprimer l'ancien helper remplacé ; réutiliser le terrain du laboratoire.
- [ ] Raccorder streaming/chunks et hiérarchie détaillée, physique/actions et obstacles mobiles.
- [x] Placement d'agents dans la vue, menu contextuel, corps capsule/boîte raccordés à ORCA, programmes trajet/aller-retour/patrouille/boucle/cercle/immobile, pauses et cycles, sauvegarde. Six modes sur 6 000 pas chacun, répétition sans fin, destination inaccessible et ancien croisement conservés ; [preuves et captures Windows/Linux](test/benchmarks/reports/editor-agents-20260914/README.md). L'interaction souris reste à exercer manuellement ; les captures automatisées valident le rendu natif.
- [x] Regrouper l'édition en popups, placer les agents dans l'éditeur terrain, glisser objets/agents et placer/replacer les points à la souris ; peinture continue élever/creuser/aplanir/lisser et paramètres de relief persistants. Retirer les anciens inspecteurs fixes et distinguer programme violet, route cyan et trace orange. [Contrats des gestes et captures des popups](test/benchmarks/reports/editor-agents-20260914/README.md).
- [ ] Reprendre les télémétries et scénarios physiques du laboratoire dans l'éditeur ; retrait de Rerun traité séparément à la demande de l'utilisateur.
- [x] Retirer Rerun, son SDK et son lanceur ; conserver les douze scénarios et les preuves JSON/NDJSON. Ajouter `tools/editor/run.ps1` et `run.sh` pour l'éditeur existant. [16 tests et lancements Windows/Linux](test/benchmarks/reports/rerun-removal-20260914/README.md).
- [x] Démarrer sur un terrain plat sans agent/objet ; réserver les modifications d'agent à l'éditeur et y afficher sa pose de départ. Clic/glissement exercés par événements ImGui, avec régression rouge/verte conservée. [Preuves](test/benchmarks/reports/editor-interactions-20260914/README.md).
- [x] Raccorder Importer/Enregistrer aux dialogues du système et ajouter rotation ±90° et pas d'angle réglable. Captures natives conservées ; validation manuelle des dialogues et macOS encore à réaliser.
- [x] Remplir régions/navmesh depuis les triangles détaillés natifs, reconstruire leur cache après sculpture et annulation ; corridors translucides et détail optionnel, trois vues lisibles, repères de trajet. [Régressions et images](test/benchmarks/reports/editor-regions-20260914/README.md).
- [x] Rapports d'arrivée/échec, corps balayés avec Jolt sur terrain source et déplacements relatifs, premier échec retenu et JSON autonome réimportable. La physique dynamique reste explicitement non validée. [Preuves et limites](test/benchmarks/reports/editor-reports-20260914/README.md).
- [x] Chronologie inférieure : sélection temporelle, pas/replay, événements, poses/routes/corridors historiques, retour au direct ; historique borné et reset sans modifier le départ éditable. [Preuves](test/benchmarks/reports/editor-reports-20260914/README.md).
- [x] Droits marche/saut/chute séparés, limites propres de pente/marche/portée, sauvegarde et maillages par configuration ; refuser la reprojection sous une rampe interdite. [Contrats initiaux](test/benchmarks/reports/editor-reports-20260914/README.md), complétés par l'exécution ci-dessous.
- [x] Popup compacte, hauteur/portée/vitesse de saut et droits séparés par agent ; exécution d'arcs et de rails d'escalade/échelle par le service natif, accès d'objets transformés, audits de collision, traces/chronologie et rapports. [Contrats et images](test/benchmarks/reports/editor-actions-20260914/README.md).
- [ ] Raccorder réponse aux contacts et support physique, reconnaissance des prises et dégagement des départs de chute ; élargir le filtre pour rechercher les alternatives autorisées et l'inspection des télémétries physiques.
- [ ] Exécuter la matrice macOS et préparer des distributions autonomes pour chaque PC.
- [ ] Builds asynchrones, picking accéléré et validation UX sur très grands imports.

## Configuration fluide — ARCH-002

- [x] Exposer les configurations d'agents, Ground/Surface/Volume et liens/physique par callbacks C++ et Java sans appel terminal ; valider avant publication et réutiliser les opérations existantes.
- [x] Rejouer les anciens contrats, le corpus externe dans les deux sens et sur géométrie modifiée ; documenter l'intégration physique et les durées de vie.

[Preuves ARCH-002 : contrats Windows/Linux, API Java, SDK minimal et audit](test/benchmarks/reports/setup-api-20260915/README.md).
