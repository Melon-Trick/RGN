# Travail restant — BeyondTheStars

PLAN-001, 2 octobre : la fermeture des contraintes temporelles CBS devient
incrémentale après chaque ajout : 4 097 opérations à 64 participants, contre
262 144 triplets auparavant. Les 2 688 insertions comparées au recalcul complet
conservent matrices et refus. [Preuve](test/benchmarks/reports/cbs-closure-20261002/README.md).
Les catalogues physiques 12/24 restent ouverts ; aucun lot global clos.

PLAN-001, 2 octobre : partage de terrain et durée de vie des variantes corrigés ;
**76/76 arrivées** sur douze nouveaux replays Studio. Les bornes CBS éliminent les
estimations dominées et distinguent cache partiel/exact : croisement **50 162 →
28 593 expansions**, mêmes trajectoires. **21 benchmarks historiques, 14 contrats
CBS, 34 contrats coordination, Java et trois suites Studio passent** ; huit tests
CPU/GPU ont aussi validé le partage de topologie. Le profil court `cbs-bounds`
prend environ sept secondes ; les corpus étendus restent requis avant livraison.
Restent les catalogues Volume 12/24 : 26/4 admissions mais refus au plafond original
de 1 000 000 expansions, ainsi que les neuf blocages Ground et les limites des lots
ci-dessous. Prochaine action : poursuivre la coordination des grands catalogues.
Aucun des quatre lots clos. [Topologie](test/benchmarks/reports/routing-topology-20261002/README.md),
[captures CBS](test/benchmarks/reports/catalog-memory-20261002/README.md),
[bornes et contre-tests](test/benchmarks/reports/cbs-bounds-20261002/README.md).

État du 2 octobre : le refus Volume 28 est corrigé à budget constant ; les
formations 20/28 passent à **8/8**, les anciennes réussites restent identiques.
Restent la fluidité (retour 28 : 104,65 s simulées), les capacités mixtes et les
neuf blocages de foule Ground, reproduits aussi après rotation/translation.
Les deux matrices de foule restent à 18/27 ; aucun des quatre lots n'est clos.
[Scènes, correctif et preuves](test/benchmarks/reports/formation-budget-20261002/README.md).

État du 1er octobre : [les quatre lots et leurs preuves](tickets.md) restent
suivis sous PLAN-001. Réservations 64/128, capture fine 96³, catalogues CBS 128
et huit tests CPU/Vulkan/Studio sont validés dans leurs périmètres. Les formations
Ground et Volume à 24/32 passent désormais dans les deux sens (**8/8**), ainsi
que l'ancienne capture grossière auparavant refusée. Les neuf parcours sont
exécutés et audités, la grille finale restaurée ; les huit grands cas rejoignent
le garde automatique. [Preuves](test/benchmarks/reports/formation-support-20261001/README.md).
Reprendre les neuf échecs de foule Ground après ce correctif ; ils ne sont pas
résolus par la seule réparation des formations.

PLAN-001, 1er octobre : **18/27 foules** passent désormais (15/27 avant).
L’ellipse atteint 128/128 dans les trois ordres ; les cinq autres scènes déjà
réussies restent vertes. Les détours locaux sont bornés, soumis au freinage complet,
aux corps balayés et au terrain ; tous les agents proposent d’abord leur mouvement
normal avant les alternatives, pour éviter leur privation de budget. Aucun seuil
ni délai augmenté. Le catalogue Studio reste à **24/24** ; contrats natifs/Java,
replays synchrones/asynchrones et clang-tidy passent.
Restent **trois dispositions bloquées** dans les trois ordres : passage (23–25/64),
contournement du vide (0/64) et flux opposés (0/64). Cette campagne locale
reste différée ; conserver les 27 cas pour la reprise. Aucun lot clos.
[Preuves, contrôles négatifs et images](test/benchmarks/reports/crowd-maneuvers-20261001/README.md).
[Comparaison aux publications](docs/crowd_navigation_research.md) : séparer sécurité
locale et progression collective ; conserver une manœuvre et une priorité, avec
positions de dégagement atteignables et réservations réellement exécutées.
Les cas 18/27 isolent l’évitement ; trafic et réservations y sont désactivés.

Le suivi conserve maintenant son état après une commande refusée et essaie un
freinage certifié sans déclarer d’arrivée. Les 18 variantes ciblées passent ; le
vide reste ensuite bloqué collectivement. Matrice toujours **18/27**, catalogue
**24/24**, deux ports et scène mixte réussis. Douze essais ORCA/trafic/réservations
prioritaires n’ont pas résolu les trois dispositions. Suite : dépendances prédites,
priorités et dégagements atteignables persistants, avec les mêmes certificats.
[Preuves de récupération et comparaison](test/benchmarks/reports/crowd-tracking-recovery-20261001/README.md).
[Contre-test de commandes couplées](test/benchmarks/reports/crowd-coupled-proposals-20261001/README.md) :
la sélection gloutonne restreint 18/36 demandes pourtant certifiables ensemble.
L’essai d’admission simultanée est rejeté : passage 23 → 20 arrivées, aucun des
neuf échecs résolu. Sources livrées restaurées, catalogue 24/24 revérifié.


**Priorité : PLAN-001, un lot à la fois, sur main et sans sous-agents.**

La référence diagnostique du 1er octobre conserve **15/27** et les quatre
échecs initiaux, dont l’ellipse désormais corrigée. Les relevés avant/après
restent consultables ; aucun échec de référence effacé.
[Référence](test/benchmarks/reports/crowd-matrix-20261001/README.md).

1er octobre : le blocage **118/128 est corrigé** en arrêt collectif. Les quatre
permutations conservées atteignent 128/128 en **4,45 à 4,62 s**, contre 15,07 s
pour l'ancien ordre initial. Les premiers arrivants encore mobiles proposent un
dégagement à l'intérieur de leur région commune, sans déplacer les corps déjà
immobiles, franchir un préfixe de boucle ni remplacer un freinage explicite.
Chaque pas reste certifié ; tous les balayages, vitesses, accélérations et jerks
sont vérifiés. Le délai de blocage et les budgets sont inchangés.
[Preuves et portée](test/benchmarks/reports/crowd-arrival-20261001/README.md).

**Les quatre lots restent ouverts.** Prochaine action du premier lot : étendre
les combinaisons actions/modèles et les observations récentes aux foules et
aux passages contraints. Les quatre permutations ne prouvent pas la résolution
de toute destination occupée. Puis :
1. Congestion/réservations : observations récentes, grandes foules et combinaisons
   actions/modèles non encore couvertes.
2. LPA*/D* Lite/flow fields : progression des foules, destinations occupées,
   grands volumes fins et mesures.
3. Formations/CBS : groupes plus grands, capacités mixtes et réorganisation.
4. GPU : Vulkan de champs en lots livré ; gain non démontré sur Adreno ARM64,
   autres plateformes/charges à valider. Build et réparation incrémentale restent CPU.
ARCH-001 reste ouvert ; les contrats et stratégies séparés s’appliquent à chaque lot.

ARCH-001, 1er octobre : politiques LPA* inverse, D* Lite et Bellman–Ford en
lots séparées derrière `SearchPolicy` et un catalogue typé ; réparation,
quotas et publication restent partagés. Règle permanente dans AGENTS/CODE_REVIEW.
21 contrats, corpus externes, Java et cinq unités clang-tidy passent.
[Preuves](test/benchmarks/reports/incremental-strategies-20261001/README.md).
L'audit transversal reste ouvert ; aucun lot PLAN-001 clos par cette extraction.

Studio : certification/publication du mouvement d’acteur isolées du Runner,
avec contrats natifs et module sans scène/Jolt. Cinq contrôles ciblés, six replays
et 144 rapports équivalents hors temps passent ; autres responsabilités ouvertes.
[Preuves](test/benchmarks/reports/studio-motion-publication-20260930/README.md).
Le Runner dépend aussi du port `IAvoidanceRuntime` : ORCA reste dans son adaptateur,
960 pas natifs équivalents, 144 rapports conformes et onze unités tidy validés.
[Preuves](test/benchmarks/reports/studio-avoidance-runtime-20260930/README.md).

Exécution Engine : étapes d’action, suivi et départs séparés autour d’un contexte
emprunté commun ; complexité de `updateImpl` 113 → 13. Les autres responsabilités
de session et de Studio restent en revue. [Preuves](test/benchmarks/reports/session-movement-phases-20260930/README.md).

Studio : vues et contrats d’acteurs séparés des orchestrateurs ; timeline liée
sans Runner/Jolt, gardes transitifs et 14 contrôles passent.
[Preuves](test/benchmarks/reports/studio-actors-20260930/README.md).

Scène : édition et codecs compilés sans simulation/Jolt ; chargeur et huit étapes
de décodage séparés, avec contrôle de complexité. Les autres responsabilités Studio
restent ouvertes ; [preuves](test/benchmarks/reports/studio-scene-codec-20260930/README.md).
Les corps et objets partagent maintenant une géométrie compilée indépendamment,
avec contrats autonomes ; [preuves](test/benchmarks/reports/studio-geometry-20260930/README.md).
Les trois pinceaux sont aussi séparés en stratégies avec déformation partagée ;
[preuves](test/benchmarks/reports/studio-brush-strategies-20260930/README.md).
Document/édition/historique et programmes d’acteurs ont leurs souspackages ;
tous les consommateurs Studio compilent. [Preuves](test/benchmarks/reports/studio-packages-20260930/README.md).

Priorité du **30 septembre** : terminer la [refonte transversale ARCH-001](docs/architecture_refactor.md)
seul et par tranches validées, avant de reprendre les quatre lots PLAN-001 un par
un. Les codecs métier Java sont séparés du framework mémoire et les adaptateurs
`internal` ont leurs propriétaires contrôlés. Les appels FFM sont séparés en
46 familles avec contexte commun. Le kernel technique mémoire/dispatch/concurrence/
registres/identités/ordonnancement est isolé et testé sans Engine ; restent le
contrôle d'exécution métier, les fonctionnalités, Engine et Studio selon leurs
dépendances. Les limites fonctionnelles ci-dessous restent ouvertes.
Le mécanisme coopératif d’annulation/échéance appartient désormais au kernel ;
[preuves](test/benchmarks/reports/kernel-execution-20260930/README.md).

Reprise **29 septembre** : [tickets.md](tickets.md) décrit les checkpoints du lot
courant et [la revue d'architecture](docs/architecture_review_findings.md) les
extractions et corrections transversales. Les patrouilles, vols et foules passent
maintenant les replays ciblés. Les déformations étroites à 8/16 membres sont
intégrées. L'ABI 1.120 expose les pas physiques différés en C++/C/Java et Studio
suspend maintenant sa frame pendant les prévisions froides. Restent le coût
de ces prévisions et la couverture des grandes foules
avant clôture PLAN-001.
Les huit grands catalogues CBS et le checkpoint final 51/51 passent ;
[portées et refus conservés](test/benchmarks/reports/integrated-planning-20260929/README.md).

État au **29 septembre 2026**. L’unification recensée est livrée ; le lot lissage
et ses validations sont détaillés dans les [preuves](test/benchmarks/reports/smoothing-algorithms-20260922/README.md).
Ce fichier ne conserve que les actions ouvertes ; les critères récurrents de
validation ne constituent pas des fonctionnalités absentes. Les **11 tickets actifs**
sont suivis dans `tickets.md`.

Une case non cochée signifie non terminé ou non démontré, pas nécessairement
absent du code. Cocher uniquement avec une preuve correspondant au périmètre.
[tickets.md](tickets.md) résume les tickets, [debt.md](debt.md) leurs défauts et
[strat.md](strat.md) les choix techniques. Le SDK Java reste maintenu indépendamment.

## Point de départ acquis — ne pas refaire

Les cinq racines de packages, MotionPlan, l'ABI C/Java, les snapshots, le streaming,
les LOD, le scheduler, les actions et plusieurs admissions mémoire existent déjà.
Cela ne clôt pas leur intégration ni leur validation complète. Le lot de reprise
temporelle passe 203/203 contrats Windows, 131/131 minimal et Java. Prévision,
exécution, recalage, freinage et départs différés cinématiques sont raccordés à
Engine/Studio ; replan géométrique atomique Engine livré en ABI 1.84 et reprise Studio depuis les observations.
Modèles et actions réservés Engine/Studio sont raccordés ; leurs limites actuelles
figurent dans PLAN-001 et [le lot physique](test/benchmarks/reports/physical-actions-20260929/README.md).
Les refus temporels antérieurs restent sous REG-002 ; ce lot ne les efface pas.
[Périmètre et preuves](test/benchmarks/reports/temporal-recovery-20260924/README.md).

## 1. Priorité immédiate — résoudre les défauts reproduits

### Algorithmes de lissage et approche des actions — KIN-001, 22 septembre 2026

- [ ] Assurer la continuité dynamique entre déplacement, lancement et réception d'une action : le runner réinitialise encore la vitesse à la réception ; les contacts et la conservation de l'élan restent à traiter. Étendre les mesures de fluidité aux routes Recast encore incomplètes.

### Divergence streaming / monolithique

- [ ] Déterminer si l'échec vient du stade coarse, des coutures/portails, de la sélection du corridor ou d'une différence d'intégration.
- [ ] Corriger le défaut établi et transformer le cas en régression ; ne pas remplacer silencieusement le streaming par un build monolithique en production.
- [ ] Comparer existence, validité, actions et longueur du trajet streamé/monolithique après raffinement, puis après édition locale.
- [ ] Établir le support des points de jonction hors des plages de corridor adjacentes et distinguer arrondis et projections. L’audit strict passe de 1 330/280 973 à 2 110/281 877 points refusés après conservation des endpoints distincts ; les deux captures sont conservées, sans tolérance élargie.
- [ ] Fermer les autres configurations de coutures avec actions et les routes supplémentaires/différences d'actions du corpus. Les contrôles d'identité et de support ne prouvent pas la validité corporelle de toute la route ni l'exécution physique ; voir STREAM-001 dans `debt.md`.

La campagne sur référence avec projection corrigée a passé le 14 septembre
([preuves](test/benchmarks/reports/junction-endpoints-20260914/README.md)). Les
refus de support strict et les campagnes temporelles ultérieures restent ouverts ;
ce résultat historique ne les remplace pas.

## 2. MotionPlan, suivi naturel et exécution réelle

### Lot utilisateur du 15 septembre — port, fluidité et atelier

- [ ] Réduire les deux constructions de maillage détaillé du port, mesurer les très gros imports et permettre l'annulation ; la copie de géométrie reste synchrone.
- [ ] Proposer dans l'éditeur les transitions automatiques entre marche et vol avec décollage/atterrissage ; le programme choisit actuellement un domaine autorisé.
- [ ] Terminer la preuve globale de code inutilisé avec toutes les configurations : CLion absent, Cppcheck conserve des limites de parsing et des candidats d'API/dépendances. Le helper de tests sans appel et l'ancien mode global sont supprimés ; ce nettoyage ne certifie pas zéro code mort.
- [ ] Étendre les mesures de fluidité au-delà du catalogue : actions, contraintes dynamiques d'avoidance et simulation physique complète. Les budgets de durée et les contrôles de contact ne constituent pas une preuve universelle de trajectoire optimale.
- [ ] Fermer la non-régression historique de ce lot : 89 contrats fonctionnels par version passent, mais streaming dépasse 320 ms et les routes strictes changent après réparation des arrondis. Conserver le refus et examiner les captures/mesures, sans modifier les seuils.

- [ ] Auditer la certification Ground sur tout le corridor sélectionné, y compris les unions de snapshots, les coutures, les étages et les dégagements supplémentaires.
- [ ] Vérifier la continuité de tangente des spans ordinaires ; mesurer les ruptures, courbures et à-coups au lieu de juger uniquement le statut de succès.
- [ ] Vérifier que le curseur ne saute aucune action, ne reboucle pas sur un segment proche et progresse correctement sur les chemins qui se croisent.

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
- [ ] Vérifier les enveloppes de vitesse, accélération, freinage et jerk avec les limites réelles de l'agent, sans arrêt superflu à chaque waypoint.
- [ ] Corriger les 20 refus au premier mouvement et exécuter les 35 routes avec transitions du corpus réservé ; le suivi continu arrive désormais sur 41/96 cas, sans refus en cours de route ([preuve](test/benchmarks/reports/motion-prediction-20260924/README.md)), puis fermer les lacunes d'atterrissage de KIN-001 : support physique, gabarits non sphériques, observation fraîche et mutations du monde après publication.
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

- [ ] Compléter l'inventaire sémantique des fonctions publiques C++ → C → Java à partir de la [matrice existante](docs/extensibility_audit.md) : configuration, régions, agents, requêtes, MotionPlan, actions, corridors, diagnostics et budgets. Les 551 entrées et 51 configurations du garde déclaratif ne prouvent pas toute la couverture comportementale.
- [ ] Fermer les écarts réels de cette matrice et leurs tests de layout, ownership, fermeture, exceptions, annulation et durée de vie des snapshots.
- [ ] Décider explicitement de l'exposition du générateur balistique avec son oracle complet ; ne pas exposer un helper partiellement sûr comme une garantie d'exécution.
- [ ] Vérifier que les bindings transportent les contrats sans refaire recherche, fitting, progression, déviation ou replanification générique.

Auditer les capacités déjà engagées de bout en bout, puis corriger uniquement les manques établis :

  - [ ] Requêtes Engine asynchrones, annulation et résultat périmé.
  - [ ] Vérifier la réparation incrémentale et le recalcul automatique après édition locale, avec validité et réutilisation du préfixe/suffixe retenu ; comparer au recalcul complet.
  - [ ] Ordonnancement build/query unifié, priorités autour des agents et absence de famine.
  - [ ] LOD superposés : choix selon l'agent, changement de LOD et validité des caches.
  - [ ] Streaming hiérarchique longue distance et continuité lors du chargement/déchargement.
  - [ ] Obstacles temporairement immobiles : insertion, déplacement, retrait et reconstruction Ground cohérente.
  - [ ] Multi-waypoints jusqu'à C/Java, remplacement et annulation sans résurrection de destinations.

Validation du lot `ground-obstacle-sync` : 75/75 tests natifs hors corpus, 31
contrôles hôtes historiques, Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-sync-{native,java-abi,valgrind,tidy-final}.log`).

Validation du lot `ground-obstacle-registration` : 75/75 tests natifs hors corpus,
Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-registration-{native,java-abi,valgrind,tidy-final}.log`).

Validation du lot `ground-obstacle-padding` : 75/75 tests natifs hors corpus,
Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-padding-{native,java-abi,valgrind,tidy}.log`).

## 5. Architecture, configuration et suppression de dette

- [ ] Appliquer le [mandat permanent de revue](CODE_REVIEW.md) (ARCH-001) : corriger l'architecture des lots actifs, cartographier les contrats/dépendances du projet entier, migrer par tranches validées et automatiser les gardes. Document rédigé le 29 septembre ; conformité globale non démontrée.
- [ ] Terminer les frontières Studio restantes (autres responsabilités de session et consommateurs de commandes), puis vérifier chaque famille de fonctionnalités. Composition de reconstruction, admission des agents, commandes de sélection/édition découplées d’Application, contrôleurs de viewport, backend graphique propriétaire, caméra et recettes de rendu, jobs de préparation, construction de navigation, chargement/édition de scène, publication corporelle, contrôle coopératif technique et étapes d’exécution Engine sont désormais séparés et validés ; ne pas les réimplémenter. Les autres responsabilités de session et l’audit global restent ouverts. [Carte des frameworks et helpers](docs/frameworks.md).
- [ ] Poursuivre les extractions de stratégies identifiées par l'[audit transversal](docs/algorithm_strategies.md) : partitions Ground, orchestration des frames Studio et unités des modèles physiques. Conserver contrats partagés, IDs C/Java, budgets, persistance et validations comportementales ; steering, courbes, optimiseurs, dispositions de formation et dispatch de recherche sont désormais séparés.
- [ ] Confirmer la validation Linux globale après les anomalies WSL, y compris le correctif du saut de l'éditeur : dernier lot ciblé 5/5 et Java réussi ; le refus antérieur 137/140 reste sous REG-002. Ubuntu a depuis redémarré pour ces tests ciblés ; ils ne remplacent pas la campagne complète. [Preuves](test/benchmarks/reports/postprocess-api-20260921/README.md).
- [ ] Auditer les chemins de production qui reconstruiraient encore tout le monde ou un Engine par requête ; garder le monolithique comme oracle de test.
- [ ] Finir l'audit des valeurs de politique : budgets, subdivisions, réparations, coutures, batches et tolérances configurables ; laisser locales les constantes mathématiques et de format.
- [ ] Remplacer le vocabulaire fermé de `NavSemantic` par des identités extensibles et des règles de composition déterministes, sans allocation par expansion (SEM-001).
- [ ] Migrer les consommateurs C++/C/Java et tester catégories personnalisées, combinaisons, restrictions, priorités, coûts et limites de ressources.
- [ ] Lire et traiter le résultat complet du linter sur le périmètre first-party, pas seulement les fichiers du dernier patch ; justifier toute suppression ciblée.
- [ ] Réconcilier les sections historiques de `strat.md` et `debt.md` avec l'état courant, corriger les liens obsolètes et supprimer les instructions contradictoires.
- [ ] Documenter chaque stratégie dans le code propriétaire : invariant, coût, borne, hypothèses et condition de fallback.

Le nettoyage vise les implémentations redondantes ou remplacées, pas les notices
de licence requises, qui ne sont pas une dette d'architecture.

## 6. Budget mémoire transversal et low-memory

L'admission existante couvre déjà plusieurs registres, graphes, agents, requêtes
et snapshots. Il faut vérifier les trous restants, pas créer un second ledger.

- [ ] Cartographier allocations persistantes, scratch, copies et générations simultanées par pipeline ; distinguer payload admis et mémoire totale du processus.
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
- [ ] Actualiser les benchmarks Ground, Surface, SVO/vol, multi-domain et avoidance ; chaque scénario vérifie aussi la validité et les fonctionnalités du résultat.
- [ ] Ajouter/maintenir scènes de millions de triangles, longues distances, coutures, canopée, diagonales, goulets, LOD, éditions locales et foules.
- [ ] Séparer capture → normalisation → rasterisation → régions → contours → polymesh → detail mesh → links → query → corridor → MotionPlan → publication.
- [ ] Mesurer p50/p95/p99, débit, allocations, octets copiés, mémoire persistante et pic scratch sur une machine/configuration identifiée, avec cold/warm/dirty séparés.
- [ ] Vérifier zéro rebuild sur monde inchangé et travail proportionnel à la zone modifiée sur le chemin dirty.
- [ ] Démontrer les cibles de `strat.md` sur les scénarios définis : dirty-tile < 20 ms p95, query locale < 2 ms p95, MotionPlan < 1 ms p95.
- [ ] Mesurer explicitement l'objectif 250 000 triangles / pipeline < 20 ms ; ne pas confondre cache hit, temps de requête et premier build complet.
- [ ] Publier octets/m² Ground, octets/nœud SVO, octets/route et pic global ; inclure la durée de vie des snapshots retenus.
- [ ] Reprendre les flamegraphs sur les goulets mesurés, vérifier avant/après à fonctionnalités égales et committer les gains avec `[TICKET-ID] perf(flamegraph): <amélioration> <gain mesuré> et cause`, selon [convention.md](convention.md).
- [ ] Établir une horloge de référence fiable pour cette machine avant d'attribuer les pics streaming à l'ordonnancement, au CPU ou à la virtualisation. Ne pas soustraire directement les temps CPU/écoulé observés ni appliquer un facteur de correction de 9 % ; la divergence ne prouve pas la cause des pics.
- [ ] Ajouter des seuils de régression appropriés aux machines de référence ; un schéma de benchmark valide n'est pas une preuve de performance. REG-002 conserve un refus sur deux binaires identiques puis des contrôles conformes, sans assouplissement : caractériser la stabilité des mesures, [preuve](test/benchmarks/reports/morton-lut/README.md).

## 8. Conditions de clôture de l'objectif

- [ ] Chaque report exploitable possède un rejeu déterministe ; les défauts corrigés ont une régression minimisée et versionnée.
- [ ] La matrice de scénarios couvre déterminisme, diagonales, descentes, escaliers, chunks, coutures, LOD, révisions, actions et destinations mobiles.
- [ ] Les tests vérifient qualité du chemin et exécution, pas seulement `SUCCESS` : sortie de corridor, boucles, demi-tours, actions, vitesse et progression.
- [ ] Rejouer les suites natives complète/minimale, Windows/Linux, les contrôles ABI/C/Java sur le commit final applicable.
- [ ] Vérifier format, lint complet, documentation, frontières d'architecture et tests mémoire/concurrence appropriés aux changements.
- [ ] Réactiver/valider les gates CI quand le quota le permet ; distinguer impossibilité d'exécuter la CI et échec réel du code.
- [ ] Supprimer les chemins remplacés, fermer les dettes prouvées résolues et conserver explicitement toute limite restante.
- [ ] Committer tous les lots validés et vérifier l'état Git final ; ne pas inclure accidentellement logs, rapports volumineux ou outils générés.
- [ ] Réaliser l'audit final exigence par exigence. Ne déclarer l'objectif terminé que lorsque toutes ses obligations sont démontrées, sans revendication non mesurée de supériorité sur Mercuna/Nav3D.

## Règle de suivi

Le tableau courant est [tickets.md](tickets.md). Les identifiants, types, statuts
et titres de commit suivent [convention.md](convention.md).

Pour fermer une case, conserver la preuve dans le rapport du lot, puis retirer
la case terminée de ce fichier. Git conserve son historique. Si une tâche reste
ouverte parce que sa validation manque, écrire la validation manquante plutôt que
« presque fini ». Priorité : défaut reproduit → correctif → régression → essai
produit ; ensuite optimisation mesurée. Ne pas convertir le nombre de cases ou de
commits en pourcentage artificiel d'avancement.

Pour chaque nouveau benchmark ou élargissement de scénario, rejouer les anciens
tests et contrats de benchmark concernés, en conservant leurs vérifications de
validité. Comparer avant/après sur la même machine et la même configuration ;
publier les gains seulement s'ils sont mesurés, sans masquer une régression ni
assouplir une baseline pour faire passer le nouveau code.

## Éditeur de bureau — EDIT-001

Preuves et commandes : [Navigation Studio](tools/editor/README.md),
[90 contrats fonctionnels et images natives](test/benchmarks/reports/editor-20260914/README.md).

- [ ] Raccorder streaming/chunks et hiérarchie détaillée, physique/actions et obstacles mobiles.
- [ ] Reprendre les télémétries et scénarios physiques du laboratoire dans l'éditeur ; les exports JSON/NDJSON existent et [Rerun est retiré](test/benchmarks/reports/rerun-removal-20260914/README.md).
- [ ] Raccorder réponse aux contacts et support physique, reconnaissance des prises et dégagement des départs de chute ; élargir le filtre pour rechercher les alternatives autorisées et l'inspection des télémétries physiques.
- [ ] Exécuter la matrice macOS et préparer des distributions autonomes pour chaque PC.
- [ ] Accélérer le picking et valider l'UX sur très grands imports. Import et construction sont déjà asynchrones via `SceneJob` ; coût de copie et annulation restent dans le lot port ci-dessus. [Preuves](test/benchmarks/reports/port-navigation-20260915/README.md).

<a id="planification-avancee"></a>
## Planification avancée — PLAN-001, demande du 21 septembre 2026

Les quatre permutations de la foule à destination commune passent désormais à
128/128, avec certification de tous les corps balayés et sans seuil assoupli.
Conserver ces régressions en traitant les passages contraints et les autres
occupations de destination ; cette portée ne ferme pas PLAN-001.

Le centrage près des bords relève de KIN-001. Il ne constitue pas un système de
carving géométrique. Les cases ci-dessous restent ouvertes jusqu'à livraison et
validation natives, C ABI, Java (configuration chaînée), éditeur/headless et rapports.

- [ ] Raccorder les lots aux requêtes groupées Engine et aux contrôles/rapports de l'éditeur ; mesurer le débit selon la taille des lots et le nombre de workers. Le quota actuel ne garantit pas la mémoire de pointe du backend.
- [ ] Raccorder les leases automatiques des corridors, le cache de build Ground et les contrôles/persistance éditeur à la résidence ; vérifier priorité, anticipation, coût de reconstruction et éviction sous budgets sur ces consommateurs, puis mesurer débit et allocations sous pression prolongée. Les coûts de reconstruction restent fournis par l'hôte.
- [ ] Étendre les actions réservées aux combinaisons de capacités et échecs hôtes encore non couvertes ; conserver la physique de contact selon le modèle fourni. Interruption personnalisée, reprise, approches obliques du véhicule et arbitrage avec actions sont livrés C++/C/Java et Studio ; supprimer ces anciennes absences ne clôt pas la couverture universelle. [Preuves](test/benchmarks/reports/physical-actions-20260929/README.md).
- [ ] Compléter les mesures physiques de foule et les postes mémoire hors buffers retenus. La capture étendue à 96³ passe sous 512 Mio, avant/après édition, avec stockage exact des arêtes ; [preuves](test/benchmarks/reports/fine-volume-storage-20261001/README.md). La capture 8³/32³/64³ est mesurée avant/après édition avec topologie inchangée, budgets et libération contrôlés (gain médian 19–26 %) ; [preuves](test/benchmarks/reports/fine-volume-capture-20260929/README.md). Les lots de 1 à 256 requêtes sont comparés sur les deux corpus Recast (10 784 demandes, mêmes succès/refus que la recherche ordinaire) ; les topologies sont désormais partagées, avec une copie O(V) : 0,341 Mo au lieu de 17,20 Mo sur Dungeon Volume. Le budget partagé des publications et états de solveur est raccordé C++/C/Java et Studio (ABI 1.113, [preuves](test/benchmarks/reports/retained-routing-budget-20260928/README.md)). [Mesures](test/benchmarks/reports/retained-load-20260928/README.md). La réparation entre reconstructions Studio est raccordée par copies indépendantes (ABI 1.112). Volume/Ground sont raccordés à LPA*/D* Lite, Engine et Studio ; Surface est raccordé à Engine selon son contrat de point avec captures immuables, corps/politiques et chaînes C++/C/Java (ABI 1.111). La première capture reste une énumération bornée de tous les voxels adressables ; les grands volumes fins et les postes mémoire hors buffers retenus restent ouverts (PUB-001). [Preuves](test/benchmarks/reports/fine-volume-routing-20260928/README.md).
- [ ] Étendre les mesures physiques des flow fields aux grandes foules et réduire le coût des prévisions froides. Capture/calcul/admission et suspension de frame Studio sont livrés en ABI 1.120 : huit replays sont identiques frame par frame au headless, avec 50 prévisions ultérieures différées, annulation et une seule publication du temps simulé. Les polls UI ne recalculent pas les commandes ; capture et certificat final restent sur le propriétaire. [Preuves Studio](test/benchmarks/reports/studio-intent-step-20260929/README.md). La régression temporelle avoidance est corrigée sur Windows ARM64, sous le plafond historique inchangé ; [preuves de performance](test/benchmarks/reports/avoidance-pair-borrow-20260929/README.md).
- [ ] Couvrir les capacités mixtes des formations avec tiers mobiles et réduire les ralentissements de réorganisation. Les trois refus Volume de la matrice 24/32 sont corrigés : **8/8**, mêmes scènes, budgets et corps ; la grille finale est restaurée et les cinq traces antérieures inchangées. L'ancienne capture grossière passe également son exécution complète. Les huit grands cas sont dans le garde `formation-scale`. [Preuves](test/benchmarks/reports/formation-support-20261001/README.md). Conserver les anciens contre-exemples ; cela ne prouve pas toutes les combinaisons d'actions/modèles ni les foules locales.
- [ ] Étendre CBS physique aux grands groupes et capacités mixtes au-delà du corpus validé, avec mesure de mémoire et coût. Les catalogues à 128 participants passent sous 4 Mio grâce aux matrices immuables partagées ; cela ne remplace pas leur exécution dans un même passage ([preuves](test/benchmarks/reports/cbs-shared-constraints-20261001/README.md)). Les alternatives géométriques, domaines relatifs et quotas communs sont livrés ; les huit catalogues Recast à 2/4/8/16 membres passent, y compris les anciennes limites Undulating, dans les deux sens avant/après édition. Les oracles exhaustifs portent sur les catalogues finis fournis, pas sur tous les chemins possibles. [Preuves](test/benchmarks/reports/physical-cbs-relative-domains-20260929/README.md).
- [ ] Définir puis livrer la découpe géométrique dynamique des arêtes/polygones : topologie, rayons, générations et réversibilité ; distinguer carving, raccourcis et marge de confort.
- [ ] Étendre et valider le backend GPU sur des charges justifiant les transferts et sur les plateformes visées. Le backend Vulkan de calcul de champs en lots est livré avec parité CPU, limites et refus explicites C++/C/Java/Studio ; Adreno ARM64 testé, sans gain actuel. Construction de terrain et réparation incrémentale restent CPU ; ne pas présenter ce backend comme leur accélération. [Mesures](test/benchmarks/reports/gpu-compute-20260928/README.md).

Priorité demandée le 22 septembre : congestion/réservations, incrémental/flow fields,
formations/MAPF, puis GPU après profilage ; reprendre ensuite les autres points
de ce document, dont le carving et les consommateurs de la résidence. Une API ou un enum sans
implémentation vérifiée ne satisfait aucune de ces cases.

## Observation SDK sans locomotion — ARCH-001

- [ ] Si ce mode est exposé dans Studio, raccorder contrôle, persistance, rapport
  et headless au même contrat ; aucune case GUI n’est livrée par le lot SDK.
