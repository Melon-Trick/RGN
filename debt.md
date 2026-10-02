# Dette technique suivie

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

PLAN-001, 2 octobre : restent la fluidité et les capacités mixtes des formations,
ainsi que les neuf blocages collectifs Ground. Le retour Volume 28 est corrigé
sous un million de contrôles ; son contre-exemple et le correctif restent archivés.
Les trajectoires déjà réussies ne changent pas. La séparation du précontrôle
cinématique ajoute environ 8 % au microbenchmark historique (garde à 10 % passé) ;
le coût global et les arrêts doivent encore être améliorés.
[Preuves](test/benchmarks/reports/formation-budget-20261002/README.md).

PLAN-001, 1er octobre : deux refus mémoire corrigés, sans relever les budgets :
capture Volume 96³ (croissance du tableau d'arêtes) et catalogue CBS 128
(copies de matrices temporelles inchangées). Contrats, corpus, Java,
comparatifs historiques et clang-tidy passent ; voir [état et preuves](tickets.md).
La matrice de formations 24/32 passe de 5/8 à **8/8** : les cibles contractées
hors support sont ajustées longitudinalement ; les manœuvres en couches
rendent possibles les réorganisations Volume, avec grille finale restaurée.
Les budgets restent inchangés et les cinq anciennes traces sont identiques.
L'ancienne capture grossière refusée est désormais exécutée avec les mêmes
contrôles physiques, pas simplement reclassée en succès de préparation.
[Qualification et limites](test/benchmarks/reports/formation-support-20261001/README.md).
Restent la fluidité, les capacités mixtes et les neuf échecs locaux de foule.
Les anciennes sondes négatives demeurent dans leurs rapports historiques.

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


ARCH-001, 1er octobre : raccourcissement et Catmull–Rom uniforme Volume
séparés derrière un catalogue typé. Évaluation des segments, admission du coût,
validation finale et rollback restent partagés ; réglages C++/C/Java inchangés.
Huit contrats ciblés et Java FFM passent, ainsi que six unités clang-tidy.
[Preuves et portée](test/benchmarks/reports/post-processing-strategies-20261001/README.md).
Cette extraction architecturale ne corrige pas les blocages de foule PLAN-001.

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

**ARCH-001 reste ouvert.** Jobs, construction, rendu et admission Studio ont des
frontières séparées et testées. Dernier contrôle : **21/21**, 144 rapports natifs
équivalents hors durées ; [preuves](test/benchmarks/reports/studio-reconstruction-20260930/README.md).
Commandes depuis découplées d’Application via `ISelectionHost` : sept contrôles
ciblés supplémentaires passent. Suite : responsabilités de session et audit transversal. [Carte et portée des tranches](docs/architecture_refactor.md).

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

PLAN-001 : la projection d'un domaine étroit conserve maintenant un essai sans
marge avec les mêmes certificats stricts. Deux anciennes régressions corrigées,
14 contrôles et Java passent. À 128 agents, le refus initial à 2,5 s est franchi,
mais les contraintes anticipées de continuation refusent le pas suivant à
2,5167 s ; cette coordination dense reste à corriger.
[Preuves et captures](test/benchmarks/reports/narrow-projection-20260930/README.md).

Le pas suspendu est désormais exposé en ABI **1.120**, avec C++/C/Java et refus
atomiques après mutation. Les frames Studio sont raccordées : commandes,
événements terminaux et horloge avancent une seule fois ; huit replays vérifient
la parité exacte et les interruptions. Le coût de fond et les grandes foules
restent ouverts. [Preuves Studio](test/benchmarks/reports/studio-intent-step-20260929/README.md).
[Contrats et preuves](test/benchmarks/reports/intent-step-20260929/README.md).

Reprise **29 septembre — ARCH-001 / PLAN-001** : les registres, les files de
travail, le chargement des plugins et le cache managé libèrent désormais leurs
propriétaires hôtes hors verrou, avec régressions de réentrance. La revue continue
dans [la matrice](docs/architecture_review_findings.md).
Les patrouilles, vols, foules et huit grands catalogues CBS passent. Le dernier
checkpoint intégré passe 51/51 avec Java ; les 21 contrats de benchmark passent,
ainsi que quatre comparaisons. Le cinquième comparatif refuse le checksum du
contact véhicule corrigé, confirmé par substitution du seul objet modèle.
Les échecs initiaux restent conservés. La latence froide des prévisions reste
à traiter. Les déformations étroites à 8/16 membres sont intégrées et validées ;
les ralentissements de réorganisation et les grandes foules restent ouverts.
[Déformations : preuves et limites](test/benchmarks/reports/moving-deformation-20260929/README.md).
[Validation et limites](test/benchmarks/reports/integrated-planning-20260929/README.md).

ABI 1.119 : capture propriétaire, exécution différée et admission sont livrées
en C++/C/Java avec préparation initiale Studio, complétées par le pas différé
1.120 ci-dessus. La régression avoidance historique est corrigée sur Windows ARM64 :
après la suppression du parcours quadratique vide, les entrées de stratégies
empruntent les vecteurs sans cinq copies par paire. Gain supplémentaire 11,37 % ;
62,571 contre 60,758 ms historiques, contrôle référence valide et seuil inchangé.
[Preuves](test/benchmarks/reports/avoidance-pair-borrow-20260929/README.md).

<a id="lint-002"></a>

## LINT-002 — Résultat global Clang-tidy 23 à traiter

Le balayage du **11 septembre 2026** analyse **270 unités first-party** de la base
Windows Release avec les règles et exclusions du runner existant : **254 passent,
16 échouent, 21 diagnostics uniques restent**. Après les 61 alertes bitwise du lot
masques Ground/hiérarchie, le lot Morton en corrige **12 supplémentaires**, sans
ajouter de suppression Clang-tidy ni de nouveau diagnostic.
Les opérandes sont convertis avant les promotions ; les valeurs sérialisées,
statuts, connexions, indices locaux et masques d'occupation restent identiques.
[Lot masques](test/benchmarks/reports/packed-masks/README.md) et
[validation Morton actuelle](test/benchmarks/reports/morton-lut/README.md).

Les **21 diagnostics restants** comprennent une alerte bitwise dans une fixture,
huit opérations mémoire de fixtures et 12 autres diagnostics.
L'[inventaire initial](test/benchmarks/reports/clang-tidy-23/lint-inventory.json)
conserve les 261 diagnostics et 53 unités en échec avant les lots includes,
API C/plugins, assertions C, helpers puis masques. L'[état précédent](test/benchmarks/reports/duplication-closure/validation.json)
comptait 94 diagnostics sur 268 unités.

Validation du lot masques : **86 tests natifs** passent sous Windows Release et GCC/WSL
Debug ; les **21 benchmarks Windows** passent avec 168 métriques historiques
identiques. WSL Debug passe 20/21 benchmarks : le plafond streaming échoue
à 1 332,53 ms contre 320 ms. Ce résultat Debug reste archivé ; PERF-001 est
désormais clôturé dans sa configuration Release, sans modifier le seuil.
Le nouveau contrat est vérifié sur le code précédent et corrigé sous UBSan.
Les 54 captures Recast, les vecteurs et les points aléatoires sont identiques
avant/après ; SDK Java, 78 tests common, 31 intégrations et quatre images passent.

Conserver les prototypes stricts C, les symboles exportés de plugins, les injections
de pannes et l'évaluation de toutes les assertions C. L'alerte de noms des paramètres
de replacement new/delete vise les déclarations libc++ : reprendre les noms réservés
de STL dans le code applicatif ne serait pas une correction portable. Les headers
des kernels importés restent visibles depuis les fichiers first-party même si
leurs sources sont exclues du runner. Le seul inventaire lint ne démontre pas
un défaut d'exécution pour chacun des diagnostics restants.

<a id="tool-001"></a>

## TOOL-001 — Relations C++ heuristiques de Codebase Memory

L'intégration locale de `v0.10.8` indexe effectivement le dépôt et répond via MCP.
Sur `NavigationTrajectoryTracker::update`, elle retrouve le test `retargetCache`
mais omet l'appel depuis `MovementController::maintainTrajectory` et associe
`std::min` à `BtsAabb::min`. Le fichier tracker est pourtant déclaré sans problème
de couverture enregistré : cette métadonnée n'est donc pas une garantie de
résolution sémantique. Garder la lecture des sources et `rg` pour confirmer les
relations ou une absence de résultat. [Reproduction et validation](tools/codebase-memory-mcp/README.md).
L'amélioration du résolveur dans le fork local reste ouverte ; aucune modification
des sources upstream n'est revendiquée par cette première intégration.

Nouvel essai pendant l'audit de duplication : le CLI annonce 53 230 nœuds et
233 213 arêtes, puis `list_projects` retourne zéro projet. Une session MCP neuve
réussit l'initialisation et la découverte des outils, mais son indexation échoue
avec `Pipeline failed`. Aucun contrôle de duplication sémantique réussi n'est
déduit de cet index annoncé ; cette disponibilité reste à corriger en plus de
la précision des relations. Les détecteurs CPD et Tree-sitter terminent sous WSL.

## Vérification du 8 septembre 2026 — admission des observations

La lacune des records/buckets est fermée : la map utilise maintenant le même
`BudgetMap` et la ressource du registre Engine, sous `operationMutex`. Le probe
avant correction restait à 16 octets après insertion ; les régressions permanentes
échouent aussi sur l'ancien code (`build/obstacle-admission-before.log`).

Avec 65 536 octets de budget, le fixture C++ admet 786 observations (65 480 octets),
refuse atomiquement la suivante, permet de mettre à jour une entrée sans allocation,
puis de retirer et réinsérer. Les buckets vides restent comptés (8 888 octets) ; la
destruction restitue tout au ledger. L'ABI C vérifie également refus `OUT_OF_MEMORY`,
sentinelle de sortie intacte, état antérieur et relance sous budget de 4 096 octets.
L'ancien injecteur scalar-new ne voit pas l'allocation PMR alignée ; son assertion
obsolète est remplacée par cette pression sur le vrai budget, sans modifier l'injecteur.

Validation : 75/75 tests natifs hors corpus, suite Java ABI complète, clang-tidy,
format de 501 fichiers et scan de 789 sources de production. Valgrind ABI C :
123 639 allocations/libérations, zéro erreur et zéro octet retenu
(`build/obstacle-admission-valgrind.log`). Le lot suivant ferme les conteneurs et
objets propriétaires décrits ci-dessous ; `occlusion-voxels` ferme ensuite les
voxels/retraits différés. Le scratch profond Volume reste ouvert.

### Admission des propriétaires d'occlusion — `obstacle-owners`

Les tableaux de propriétaires, chaque objet `NavigationDynamicOcclusion` et les
entrées temporaires de remplacement utilisent maintenant la ressource du registre
Engine. Le refus intervient avant allocation et couvre le chevauchement entre
anciens et nouveaux propriétaires ainsi que la croissance des tableaux. La
publication transactionnelle des volumes est inchangée ; le swap final utilise
des allocateurs identiques. Aucune seconde comptabilité n'est introduite.

La régression permanente échoue avant correction sur les six combinaisons de
promotion/déplacement/retrait et volumes distincts/aliasés
(`build/obstacle-owners-before.log`). Elle exerce ensuite le budget réel, vérifie
les identités des propriétaires, l'occupation et les révisions sur refus, relance
après libération de la pression, puis vérifie la charge exacte et sa restitution.
L'ABI C recrée un Engine avec le budget exact de son état initial : la promotion
refusée conserve la sortie sentinelle, les octets admis et le temps d'observation.

Un autre cas détruit l'Engine sous échec d'allocation persistant : les propriétaires
et leur tableau rendent toute leur charge, le volume encore vivant traite le
retrait différé et le snapshot antérieur conserve son occupation. Ce lot laissait
les nœuds de retrait différé et leurs ensembles hors admission ; `occlusion-voxels`
ci-dessous ferme ce périmètre avec une durée de vie indépendante du registre.
Le scratch profond de rasterisation/publication Volume reste aussi à auditer.

Validation : 75/75 tests natifs hors corpus (20,19 s), suite Java ABI complète,
clang-tidy sur le correctif et ses tests, format des 501 fichiers et scan des
789 sources de production. Les six balayages
admettent la promotion/déplacement/retrait à 272/416/128 octets libres sur ce build
Linux ARM64, avec les mêmes frontières pour deux régions aliasées. Valgrind C++
avec `--soname-synonyms=somalloc=nouserintercepts` préserve l'injecteur :
274 486 allocations/libérations, aucune erreur ni fuite. L'ABI C compte
123 987 allocations/libérations, aucune erreur ni fuite. Journaux :
`build/obstacle-owners-{native-final,java-abi,valgrind-final,c-valgrind}.log`.
Le premier passage Valgrind remplaçait l'injecteur et échouait aux assertions de
faute injectée ; il n'est pas compté comme validation fonctionnelle.

### Voxels et retraits différés — `occlusion-voxels`

Le nœud de retrait et son control block sont maintenant admis par
`allocate_shared` avec l'allocateur du ledger existant. Ses ensembles de voxels
utilisent le même état atomique pour admettre chaque nœud, bucket et croissance
avant allocation. La préparation conserve simultanément anciens et nouveaux
ensembles ; un refus conserve l'occupation, la révision et les propriétaires.
Le retrait transfère le nœud préalloué au Volume sans allocation et sa charge
reste présente après destruction de l'Engine, jusqu'au traitement ou à la
destruction du Volume. La chaîne est toujours libérée de manière itérative.

Le test de durée de vie exige désormais une charge positive entre destruction
de l'Engine et traitement du retrait, puis zéro après libération. Il échoue sur
le code précédent (`build/occlusion-voxels-before.log`). Les vérifications ajoutées
couvrent le budget nul à la construction, la croissance refusée puis relancée,
le cycle clear/update qui doit garder son allocateur, et une copie publique de
l'ensemble de voxels qui survit à son propriétaire et à l'objet ledger.

Le getter C++ `voxels()` renvoie désormais `const OcclusionVoxelSet&` : les
consommateurs explicitant l'ancien `std::unordered_set` doivent utiliser ce type
ou `const auto&`, et les consommateurs C++ doivent être recompilés. L'allocateur
partagé existant est installé parmi les headers publics ; aucune dépendance à
un header privé n'est ajoutée. L'ABI C/Java n'est pas modifiée. Le constructeur
C++ historique reste disponible ; un overload permet une admission explicite.

Le scratch profond de publication/reconstruction Volume reste ouvert : cette
extension couvre l'ownership des voxels, pas toute la mémoire des générations,
ni la RSS. Les mesures du lot précédent restent des résultats historiques.

Validation locale : 75/75 tests natifs hors corpus (21,26 s), dont les contrats
C ABI et d'architecture ; deux consommateurs du SDK installé passent sans headers
privés. Clang-tidy sur les trois unités modifiées est propre ; format de 502 fichiers
et scan de 791 sources de production validés. Journaux :
`build/occlusion-voxels-{native,consumer,tidy-final}.log`.
La suite Java ABI complète passe également. Valgrind, avec l'injecteur natif
préservé, vérifie 344 885 allocations/libérations : zéro erreur et zéro octet
retenu (`build/occlusion-voxels-{java-abi,valgrind}.log`).

### Reprise des reconstructions Ground refusées — `ground-maintenance-retry`

Une reconstruction d'obstacles ignorait le `GroundStreamingUpdate` retourné par
`synchronize`. Un refus de budget vidait donc les bornes sales comme un succès.
Le scénario permanent dans `engine_async_publication_tests.cpp` échoue avant
correction sur trois assertions : observation inchangée sans reprise, invalidation
sans reprise, puis mur absent malgré le rétablissement du budget
(`build/ground-maintenance-before.log`).

Le lot conserve les bornes tant que toutes les régions concernées n'ont pas réussi.
Un refus retourné n'empêche pas les autres régions de publier ; leur géométrie
inchangée reste réutilisable lors de la reprise. Une observation valide, même
inchangée, ou une invalidation relance le travail conservé, y compris lorsque les
nouvelles bornes sont ailleurs. Les notifications fusionnent dans l'unique tâche
en file. Une réussite vide le travail restant ; aucun worker ne se reprogramme
lui-même en boucle sous pression permanente.

Les scénarios vérifient une route réelle qui traverse initialement le terrain,
le maintien de la génération sur refus, le blocage par le mur après reprise,
puis le retour du passage après retrait. Un autre cas combine deux régions dont
une seule refuse, puis exige que la région déjà reconstruite garde sa révision.
Le test de maintenance pendant une annulation vérifie aussi la fusion des
observations/invalidation en file. Le compteur de tâches achevées sert à attendre
la fin effective, sans confondre l'intervalle dequeue/démarrage avec une file au repos.

Validation : 75/75 tests natifs hors corpus Ground (25,11 s), 31 tests
d'intégration Minecraft via le natif (14 replay, 17 navigation), architecture
Minecraft et suite Java ABI complète verts. Valgrind : 13 034 allocations et
libérations, zéro erreur et zéro octet retenu, avec l'injecteur natif préservé.
Journaux : `build/ground-maintenance-{native,minecraft,java-abi,valgrind}.log`.
Clang-tidy est propre sur les deux unités modifiées ; clang-format vérifie
502 fichiers et le contrôle de dette 790 sources sans marqueur explicite.

Limites : les publications de régions ne sont pas atomiques entre elles ; la
maintenance reste asynchrone et son statut d'échec détaillé n'est pas exposé par
un nouveau diagnostic public. Cette correction ne certifie pas la physique du
corps ni la cohérence de toutes les reprises LOD/streaming.

### Obstacles conservés pendant une synchronisation Ground — `ground-obstacle-sync`

Le lot précédent reprenait les maintenances refusées, mais une synchronisation
publique réussie remplaçait encore une génération contenant des obstacles par
le seul terrain hôte. Quand aucune maintenance n'était en attente, le mur
disparaissait définitivement. La régression avant correction échoue sur la route
redevenue traversable, la révision inutilement changée et le budget qui ignore
les triangles d'obstacles (`build/ground-obstacle-sync-before.log`).

La synchronisation publique et la maintenance utilisent désormais le même
assemblage terrain/obstacles, avant publication. La limite d'entrée inclut les
boîtes ; un refus conserve source, paramètres et génération précédents. La
source hôte reste séparée, pour retirer ou déplacer une boîte sans la réintroduire
à la reconstruction suivante. Le fournisseur emprunté supprime aussi la copie
intermédiaire du terrain dans la maintenance ; aucun gain CPU/RSS n'est revendiqué.

`groundSynchronizationPreservesObstacles` vérifie les routes dans les deux sens,
la réutilisation sur synchronisation inchangée, un sol surélevé, le refus d'un
remplacement sous limite de deux triangles, le déplacement puis le retrait du
mur et la hauteur de la source acceptée après reprise. Ce périmètre ne clôt pas
l'intégration d'obstacles antérieurs à l'enregistrement de nouvelles régions,
les frontières avec padding ni l'audit général des obstacles/LOD. Le lot suivant
traite maintenant le chargement initial des streams et lots de LOD.

Validation : 75/75 tests natifs hors corpus Ground (26,08 s), 31 intégrations
Minecraft natives (14 replay, 17 navigation) et architecture Minecraft verts.
Valgrind vérifie 18 015 allocations/libérations, zéro erreur et zéro octet retenu.
Clang-tidy est propre sur les trois unités C++ ; format de 502 fichiers, contrôle
de dette de 790 sources et baseline des 109 valeurs numériques validés.
La suite Java ABI complète passe aussi (balayage : 121 refus, 364 acceptations).
Après le nettoyage des includes, le binaire final et sa régression sont recompilés
et vérifiés (`build/ground-obstacle-sync-final-{build,targeted}.log`).
Journaux : `build/ground-obstacle-sync-{native,minecraft,java-abi,valgrind,tidy-final}.log`.
Le blocage temporaire de connexion WSL a été résolu par son redémarrage avant
l'exécution de ces suites ; ce n'était pas un échec fonctionnel du moteur.

### Obstacles antérieurs au chargement Ground/LOD — `ground-obstacle-registration`

Une observation intégrée avant le chargement d'un stream n'était pas incluse dans
sa première génération. La préparation des lots de LOD partageait le même oubli.
La régression `groundRegistrationIncludesExistingObstacles` échoue avant correction
sur les deux variantes : une limite de deux triangles admet le sol en ignorant les
douze triangles du mur et publie des régions qui auraient dû être refusées
(`build/ground-obstacle-registration-before.log`).

La préparation utilise désormais l'assemblage commun source/obstacles. Elle garde
`operationMutex` jusqu'à la publication transactionnelle commune, par transfert
du verrou. Chaque LOD voit les mêmes observations ; il n'existe pas de publication
intermédiaire du terrain nu. Les boîtes restent séparées de la source hôte partagée.

Les tests exigent un refus typé, la restitution exacte du budget retenu, zéro handle
nouveau et une région distante inchangée. Pour deux LOD, le premier réussit puis le
second refuse : les diagnostics doivent préciser `build`, le niveau 1 et le préfixe
des deux mises à jour. Après restauration du budget, chaque stream capture les
14 triangles attendus ; le mur bloque immédiatement les routes dans les deux sens,
sans tâche de maintenance préalable. Son retrait rouvre les deux passages.

Limites : les builders Ground monolithiques, les frontières avec padding et l'audit
général des obstacles/LOD restent ouverts. La construction garde le verrou Engine
pendant la préparation des niveaux ; aucune amélioration de latence n'est revendiquée.

Validation : 75/75 tests natifs hors corpus Ground (20,79 s), dont les injections
d'échec de `engine-region-publication`, et 31 intégrations Minecraft natives
(14 replay, 17 navigation), sans échec ni test ignoré. Valgrind : 25 988
allocations/libérations, zéro erreur et zéro octet retenu. Clang-tidy est propre
sur les trois unités modifiées ; format de 502 fichiers et contrôle de dette de
790 sources validés. La suite Java ABI complète passe également (balayage de
retrait : 121 refus, 364 acceptations). Journaux :
`build/ground-obstacle-registration-{native,minecraft,java-abi,valgrind,tidy-final}.log`.

### Marge des obstacles Ground aux frontières — `ground-obstacle-padding`

Les boîtes étaient élargies lors de leur émission, mais filtrées par leurs bornes
brutes lors de la sélection des régions. Invalidation et maintenance utilisaient
également les bornes brutes. Un obstacle situé juste dehors pouvait donc bloquer
géométriquement un passage sans déclencher de reconstruction ni être capturé.

La régression `paddedGroundObstacleAtBoundary` échoue avant correction sur les
huit combinaisons axe X/Y, signe et chargement avant/après observation : 24
assertions rouges sur intégration, synchronisation et retour de l'obstacle
(`build/ground-obstacle-padding-before.log`). La voie initiale est traversable.

Le filtrage utilise désormais la boîte élargie. Les notifications d'obstacle
invalident et reconstruisent l'union des anciennes/nouvelles empreintes élargies ;
le retrait efface la même empreinte. Le record conserve ses bornes brutes pour
éviter de cumuler la marge lors des observations suivantes. Les huit cas exigent
le blocage dans les deux sens, puis le retour du passage après déplacement
extérieur et retrait, avec une synchronisation intermédiaire.

Ce lot ferme la sélection et la maintenance de ces empreintes Ground. Les builders
monolithiques, tous les voisinages LOD/3D et l'exécution physique restent à valider ;
il ne clôt pas l'audit général des obstacles ni une borne RSS.

Validation : 75/75 tests natifs hors corpus Ground (25,45 s), 31 intégrations
Minecraft natives (14 replay, 17 navigation), architecture Minecraft, clang-tidy
sur les deux unités modifiées, format de 502 fichiers et contrôle de dette de
790 sources verts. Valgrind vérifie 59 201 allocations/libérations, zéro erreur
et zéro octet retenu. La suite Java ABI complète passe également (balayage :
121 refus, 364 acceptations). Journaux :
`build/ground-obstacle-padding-{native,minecraft,java-abi,valgrind,tidy}.log`.

<a id="stream-001"></a>

## STREAM-001 — Coutures Ground détaillées et parité du streaming

Lot endpoints du 14 septembre : la composition conserve maintenant les positions
exactes des arrivées et connecteurs ; régression rouge/verte, lint strict et
campagne globale acceptés. L’audit strict demeure refusé : 1 330 → 2 110 points
hors support attribué, pour 280 973 → 281 877 points. Les nouveaux endpoints ne
reçoivent aucune couverture implicite. Six extras et 49 différences d’actions
inchangés. Les deux captures, y compris les refus, restent dans les [preuves](test/benchmarks/reports/junction-endpoints-20260914/README.md).


Actualisation du 11 septembre : le rejeu complet Release sur `a69ea794` conserve
zéro trajet perdu, résultat mal formé, origine hors support et statut inattendu
sur 1 536 comparaisons. Il rapporte 36 routes supplémentaires et 49 différences
de nombre d'actions (45 dans le rapport Debug du 8 septembre). La cause de cet
écart historique n'est pas attribuée ; le dégagement et les actions des routes
divergentes restent à examiner. [Sorties, empreintes et bilan](test/fixtures/recast-v1.6.0/audit-20260911/README.md).

Le lot de projection du 11 septembre corrige le premier témoin : `nav_test`, walk,
seed 42, paire 8 aller. Le coût du trajet pouvait faire choisir un provider dont le
halo contenait la demande, mais dont la projection tombait sur l'étage inférieur,
à 4,987696 m de la destination. Le streaming sélectionne désormais les projections
avant la recherche, avec une incertitude bornée issue des paramètres de chaque tuile.
Le même test à deux étages échoue sur la référence et passe sur le candidat ; les
images et le rejeu externe sont conservés dans le [rapport du correctif](test/fixtures/recast-v1.6.0/endpoint-projection-20260911/README.md).
Les 1 536 comparaisons conservent zéro trajet perdu, résultat mal formé, origine hors
support et erreur ; les extras passent de 36 à 6, les 49 différences d'actions restent.

La non-régression globale de ce lot n'est pas acquise : le plafond streaming de
320 ms est dépassé, y compris par une mesure ultérieure de la référence, et sept
des 29 variantes historiques changent de projection ou de statut d'échec anticipé.
Les données et les échecs sont conservés ; les seuils et le comparateur restent
inchangés. Terminer cette validation avant d'annoncer une nouvelle campagne verte.

Au 14 septembre, les sept changements de contrat sont couverts par des assertions
natives sur la configuration du benchmark (250 000 triangles, raffinement, édition,
deux sens, budgets et partiels). Elles échouent sur `22556a5a` et passent sur
`6051ec89`. Le découpage de l'algorithme de requête corrige aussi la configuration
propre qui refusait un fichier Ground de 605 lignes. Les blocs déplacés et les
29 captures restent identiques ; les 87 tests passent. Huit paires alternées donnent
287,256 ms de médiane et 289,155 ms au maximum, sous le plafond inchangé de 320 ms.
La campagne globale sur une référence au contrat corrigé reste à terminer ; les
échecs historiques et la cause système non établie restent conservés.
[Contrat, mesures et preuve de construction](test/fixtures/recast-v1.6.0/projection-contract-20260914/README.md).

Le lot suivant évite la matérialisation des points d'estimation sans action :
110 551 allocations et 28 953 920 octets cumulés évités sur le probe Memcheck,
sans erreur ni fuite. Les 87 tests par version, 21 benchmarks avec contrôles de
référence et 29 captures passent. Le streaming mesure 287,475 → 277,239 ms de
médiane (−3,56 %), maximum 312,886 ms. Les 1 536 comparaisons externes gardent
six extras et 49 différences d'actions. La campagne globale reste refusée par
un chronométrage de catalogue d'évitement à binaire identique ; voir REG-002.
[Sources, mesures, images et échecs](test/benchmarks/reports/ground-estimates-20260914/README.md).

Le lot d’audit du 14 septembre conserve 88 tests fonctionnels verts et ajoute
`--audit-support` au corpus natif. Sur 1 536 comparaisons et 280 973 points,
ce mode strict **échoue sur 1 330 points d’undulating** : des connecteurs sont
couverts par les triangles d’une plage voisine sans appartenir à cette plage ;
un autre témoin dépasse une arête de quelques dixièmes de millimètre vers 5 000 m.
Ces catégories ne prouvent pas encore une route physiquement invalide. Établir
le contrat de support des jonctions et la part de l’arrondi avant de modifier
composition ou projection ; les tolérances historiques restent inchangées.
Les six extras sont trois paires dungeon/walk : deux avant édition et une après.
Leurs 1 488 points sont couverts ; la paire éditée choisit des bords opposés de
la coupure (projection monolithique à 2,25 m, streaming à 3,01 m). Connectivité,
choix des candidats, cordes et dégagement corporel restent à démontrer, ainsi que
les 49 différences d’actions. [Audit refusé, captures et rejeu](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md).

Statut : partiel, lot `ground-detail-portals` du 8 septembre 2026. La publication
interpolait les hauteurs des polygones simplifiés alors que les requêtes projettent
sur le detail mesh. Sur la publication fine d'`undulating.obj` de Recast v1.6.0,
310 candidats sur 395 étaient rejetés pour cette différence de hauteur. Le générateur
capture désormais la même triangulation immuable que les corridors ; les contrôles
de projection, de largeur et de montée restent inchangés.

La coalescence des intervalles exactement colinéaires d'une même cellule préserve
l'ouverture complète des polygones plats. Elle conserve cellules distinctes, ruptures
de hauteur et trous. La première version qui séparait toutes les facettes détaillées
régressait sur le test existant des coutures continues ; elle a été corrigée avant
validation. La capture ajoute du scratch proportionnel au mesh publié ; elle n'est
pas une preuve de couverture du budget mémoire global.

Le [corpus externe et son rapport](test/fixtures/recast-v1.6.0/VALIDATION.md) couvrent
trois scènes intactes, 1 536 comparaisons, deux sens, deux modes de links et une édition
locale. Bilan historique sur `f67d25e9` : quatre refus sur `undulating`, 44 succès streaming supplémentaires
et 55 différences de nombre d'actions. Le donjon devient une régression CTest.
Les écarts suivants restent ouverts :

- des succès streaming supplémentaires, des longueurs et des nombres d'actions
  différents ne sont pas encore validés géométriquement et physiquement ;
- les configurations générales de coutures avec actions, leur certification corporelle et
  le coût des halos/connexions supplémentaires restent à auditer. Les deux probes précis
  (marche de 1 m, trou de 2 m à la couture) sont corrigés par le lot ci-dessous.

Le lot `ground-origin-projection` ferme le refus vertical reproduit sur `undulating`.
`findNearestPoly` projetait correctement le départ à 3,60645247 m, puis le funnel
le rabattait sur un bord simplifié à 2,1250968 m. Le premier échantillon détaillé
à 3,54595947 m provoquait alors une fausse marche de plus de 1,3 m. L'origine est
désormais reprojetée sur le polygone détaillé avant estimation et échantillonnage.
Le contrôle vertical et les enveloppes de saut restent inchangés. Les deux modes
du corpus deviennent des régressions CTest ; le support des origines est vérifié
indépendamment dans les snapshots. Voir le [nouvel audit](test/fixtures/recast-v1.6.0/ORIGIN_VALIDATION.md).
Ses 1 536 comparaisons passent sans trajet perdu ni origine hors du terrain détaillé ;
les 44 succès supplémentaires et 55 différences de nombre d'actions subsistent.
Cette correction ne ferme pas les autres écarts de STREAM-001 énumérés ci-dessus.

Le lot `ground-action-seams` remplace ces deux probes par 64 comparaisons permanentes.
Le halo est dérivé de la portée de saut et de l'érosion raster coarse. Les endpoints
réellement attachés d'un link traversant la couture autorisent un relais au même point,
validé sur les deux providers ; l'action dirigée reste exécutée par son provider.
L'extraction conserve désormais les deux extrémités des links colinéaires, que les
intersections 2D pouvaient omettre. Le test lié à l'ancien extracteur reproduit le trou
traversé avec zéro action et le refus vertical sur la marche/chute. Le correctif conserve
l'identité et les endpoints jusqu'au `MotionPlan`, avec cache et refus de budget.

Le corpus contrôle maintenant chaque occurrence de cellule d'action contre les marqueurs
ordonnés du résultat, dans les deux sens du contrat. Les captures visuelles incluent
triangles source, navmesh, corridors des snapshots et chemins, sans trajectoire physique
inventée. Voir [ACTION_VALIDATION.md](test/fixtures/recast-v1.6.0/ACTION_VALIDATION.md)
pour les résultats actuels, les images et les coûts/limites.

Le corpus conserve les divergences natives. Aucun fallback monolithique en
production ni assouplissement de tolérance n'est introduit. Les feuilles Motion peuvent rester séparées si leur union n'est pas
certifiée : conserver l'action ne prouve pas la fluidité du suivi.

<a id="kin-001"></a>

## KIN-001 — Certification cinématique et exécution encore partielles

**Lot lissage — 22 septembre :** courbes et optimiseurs composables, source et
endpoints conservés, contrôles communs. Le gradient local n'est pas CHOMP et
n'offre pas d'optimum global. Le slalom passe de 32,94 à 10,77 m⁻¹ d'énergie de
courbure ; le parkour de 23,02 à 17,90 s de temps simulé. La comparaison du corpus
externe a révélé deux refus de commande introduits près de l'arrivée :
anticipation terminale ajoutée, 22 réussites restaurées et assertées. Six routes
indisponibles et quatre trajets incomplets préexistaient et restent tels quels.
[Preuves et limites](test/benchmarks/reports/smoothing-algorithms-20260922/README.md), [algorithmes](docs/smoothing_algorithms.md).
La continuité de vitesse à l'entrée/sortie des actions et la réception physique
restent ouvertes ; le runner réinitialise encore la vitesse après une réception.
Ce lot n'établit pas une garantie globale d'accélération/jerk après avoidance et
exécution d'actions par l'hôte.

Lot **21 septembre, confort aux bords** : marge latérale Ground séparée du support
vertical ; court segment droit certifié pour quitter/rejoindre un endpoint au
bord exact, puis arrondi intérieur. Les cas rouges natifs et Java passent, avec
Windows 173/173, Linux ciblé 3/3 et trois comparatifs historiques. [Preuves](test/benchmarks/reports/edge-comfort-20260921/README.md).
Cela corrige ces reproductions, pas la totalité des obligations physiques ci-dessous.


Statut : partiellement corrigé dans `ballistic-coverage`. Le contrôle historique sautait les
segments dont les extrémités n'étaient pas dans le même volume. Un test reproduit un atterrissage
occupé accepté lorsque le dernier segment traverse la frontière du volume cible.

Le builder et son orchestrateur Engine exigent maintenant le contrat `TrajectoryConstraint`
existant : le snapshot de collision doit couvrir tout l'arc et rejeter l'espace inconnu. Chaque
corde est balayée avec le rayon de l'agent augmenté de `||g|| * dt² / 8`, plus l'erreur numérique
des extrémités. Les snapshots des providers contrôlent aussi les deux positions extrêmes. Une
révision de collision modifiée pendant le calcul invalide le lot, avant publication. Les limites
de vitesse sont contrôlées dans les deux sens pour un link bidirectionnel. Le planner inverse
les tangentes et l'ordre des rails du retour, sans modifier gravité, durée ou données enregistrées.

Restent ouverts : la certification complète du support physique d'atterrissage, les gabarits
non sphériques, l'exécution réelle et l'invalidation après mutation future du monde de collision.
Le snapshot demandé doit effectivement inclure les obstacles pertinents : une implémentation
du contrat qui déclare à tort l'espace libre ne fournit aucune preuve. Les checks de révision
avant publication ne verrouillent pas les modifications futures d'occupation.
Ce helper C++ n'est appelé actuellement que par les tests natifs ; L’ancien adaptateur utilisait une autre
chaîne de génération Ground. Sa configuration comporte encore les neuf entrées historiques de
la baseline numérique, déplacées sans en augmenter le nombre. Son exposition en C/Java n'est
pas ajoutée par ce lot : elle reste à décider avec le contrat de validation complet. Il ne faut
pas confondre cette correction inter-volumes avec la certification des sauts Ground de Minecraft.

Le lot `guided-collision` exige le même oracle explicite dans `buildGuided`/`addGuided` : tous
les sommets et segments sont vérifiés avec le rayon sphérique, dans les deux orientations pour
un rail bidirectionnel. La publication transactionnelle refuse un changement de collision ou
de provider pendant la préparation. Cette fermeture concerne la géométrie d'une polyline exacte,
pas une spline que le host inventerait, les accélérations aux coins ou la réaction physique du sol.
L'API d'enregistrement de transitions authored en C/Java reste distincte : elle transporte des
données, elle ne constitue pas une preuve de collision. À la fin de ce lot, le helper restait
C++ ; le raccordement guided décrit ci-dessous ferme son exposition C/Java, pas l'invalidation
après publication.

Le lot `guided-engine` expose ce chemin dans `NavigationEngine::connectGuidedRegions` et dans
le service. Le descripteur complet est validé sans reconstruire ses métadonnées ; les extrémités
doivent coïncider avec celles du rail. Construction et données authored partagent une seule
validation géométrique et une seule transaction de publication. L'oracle est emprunté pendant
l'appel, jamais conservé. Cette étape préparait le transport C/Java ; le lot suivant fournit
le contrat des callbacks étrangers et ses tests de durée de vie.

Le lot `guided-abi` raccorde ensuite la validation guided en ABI 1.27 et en Java 25 : oracle
synchrone emprunté, exceptions récupérées après retour natif, fermeture réentrante de l'Engine
refusée pendant l'appel. Les adaptateurs transportent le descripteur et la collision sans refaire
la validation. Cette exposition ferme le raccordement des rails **guidés**, pas le générateur
balistique, l'invalidation future du monde de collision, la physique d'atterrissage ni KIN-001.

Le lot `landing-contact` ferme une lacune plus précise : un succès pouvait être consommé après
perte de contact physique, tant que la position restait dans la tolérance du corridor. Le host
transmet maintenant un contact frais dans `MovementState` ; une politique par enregistrement
exige ce contact lors de la consommation native du succès. Les hôtes peuvent l’activer pour les links
Ground. Le même contrôle couvre callbacks et actions externes, avec priorité au timeout.
L'ABI 1.28 et Java transportent observation et politique, sans inférer la physique. Cela ne
prouve ni le gabarit complet, ni la stabilité future du sol, ni l'exécution réelle Minecraft.

Le lot `fallback-steering` corrige séparément la perte de contrainte pendant le suivi discret :
le fallback consulte désormais le support retenu et borne ses corrections de look-ahead comme
le suivi continu. Une arrivée proche mais hors support est refusée, de même que l'installation
d'un plan connu incompatible ou mal formé. Cela ne certifie pas la trajectoire physique résultant
de l'accélération/du jerk, ni l'exécution Minecraft ; les limites KIN-001 restent ouvertes.

Le lot `editor-wall` du 14 septembre prolonge ce contrôle jusqu'au pas effectivement
émis par le contrôleur (`position + vitesse × dt`). Le rapport utilisateur reproduit
un dépassement de cible d'environ 1,042 mm au pas 649, malgré un bake correctement
dimensionné. Coins retenus, freinage discret avec anticipation du jerk et réparation
numérique bornée permettent l'arrivée avec les oracles inchangés ; l'hôte valide
toujours les modifications ultérieures par ORCA. Le moniteur distingue approche
lente, déplacement du point visé et récupération réelle d'un blocage.
[Régressions et limites](test/benchmarks/reports/editor-wall-20260914/README.md).
Cette garantie de pas n'est ni une simulation des contacts ni une garantie
d'arrivée universelle ; les cases générales de dynamique/confort restent ouvertes.

<a id="pub-001"></a>

## PUB-001 — Rollback de publication Ground et échec du raffinement

Statut : rollback Ground et diagnostic Engine/C/Java implémentés ; limites transversales ci-dessous.

**Résidence Volume/Surface — 22 septembre :** un refus d'allocation après publication
pouvait désynchroniser les résidents et le monde queryable pendant un remplacement.
Le bookkeeping est désormais préparé avant publication ; Surface réutilise une
transaction unique pour ajouter le nouveau provider et retirer les victimes.
Échecs reproduits aux ordinaux 23/50, puis 25/50 refus scalaires et reprises cohérentes
sous Windows ; Linux ciblé 10/10. [Preuves](test/benchmarks/reports/adaptive-residency-20260922/README.md).
Les allocations transitoires et les garanties transversales restent ouvertes.

**Volume — `volume-atomic` :** une injection pendant l'insertion d'une page pouvait laisser un
pointeur nul dans l'occupation publiée ; la lecture suivante plantait (`build/volume-atomic-before-gdb.log`).
La mutation commune prépare désormais une génération privée paginée, puis échange son pointeur
après occupation, hiérarchie, distances et révision. Sans snapshot aussi, une panne laisse la
génération précédente lisible et réessayable. Les huit balayages couvrent ajout/retrait statique,
déplacement/clear dynamique, avec et sans snapshot, et vérifient occupation, masques, distances,
révision et propriété de l'occlusion. Les inspections de voisins n'exigent plus d'accès mutable
quand aucun changement de distance/priorité n'est accepté, évitant des copies COW sans effet.

Ce lot mono-Volume sert de base à la publication multi-volumes décrite ci-dessous. La perte de
propriétaire après échec de clear dans un destructeur/move autonome est reprise par le lot
`occlusion-release` décrit ci-dessous ; la suppression n'est pas forcée sur un snapshot partagé.
L'admission globale du stockage temporaire des générations Volume reste ouverte. Le benchmark
snapshot-cow mesure maintenant aussi 128 mutations sans snapshot : le surcoût de cette garantie
doit rester visible, et les octets cumulés de new ne sont ni la mémoire retenue ni le RSS.

Validation `volume-atomic` : 73/73 tests natifs complets, 63/63 minimaux, 4/4 ciblés MSVC,
suites Java/FFM Linux/Windows et 7/7 intégrations Minecraft. Les huit balayages injectent 63 ou 73
refus par scénario avant réussite, vérifient la reprise et les anciens snapshots. Valgrind :
110 615 allocations/libérations, zéro erreur et zéro octet restant. Les quatre sources passent
Clang-tidy ; la documentation publique et le format passent. Logs `build/volume-atomic-*`.

Cinq triplets Release GCC, CPU 0 hors builds/tests concurrents : sur 128 éditions répétées de
la scène à 8 192 voxels occupés, médiane par édition 522,731 µs avant, 565,061 µs avec staging,
556,302 µs après suppression des accès mutables inutiles. Le lot est une correction de sûreté,
pas une accélération globale. Les allocations cumulées passent de 37 168 octets/901 appels à
61 560 832/7 744 avec staging ; la lecture avant écriture réduit ce dernier coût à
56 315 904/7 616 (8,52 % d'octets en moins par rapport au staging non optimisé). Cette hausse
par rapport aux mutations en place reste une dette de performance/mémoire temporaire mesurée.
Le contrat du benchmark vérifie volumes, captures, mutations et checksum ; temps et allocations
restent de la télémétrie, pas encore des seuils de régression portables.

**Obstacles — `obstacle-atomic` :** le rejeu initial reproduit déplacement partiel, retrait avec
perte d'ownership et promotion marquée malgré une allocation refusée (`build/obstacle-atomic-before.log`).
Une unique primitive privée sert désormais update/shape/clear et l'Engine : elle groupe les deltas
par Volume réel, verrouille les volumes dans un ordre total, prépare toutes les générations, puis
échange états et ensembles de cellules sans allocation. Deux régions partageant le même Volume
publient une seule révision. Les nouveaux propriétaires restent vides jusqu'au commit ; l'échec
d'une préparation ne demande donc aucun rollback par destruction d'une occlusion déjà appliquée.
Le compteur d'immobilité, les bounds et le flag integrated ne changent qu'après succès. Une nouvelle
entrée de registre est retirée si sa première préparation échoue. Le retrait explicite Engine
prépare la libération avant d'effacer le propriétaire et invalide sous le verrou Engine.

L'observation inchangée conserve les révisions sans allocation dans le fixture ; elle vérifie les
handles et les identités des volumes pour intégrer un nouvel arrivant, transférer un remplacement
ou libérer une région retirée lors de l'observation suivante. Le rasteriseur refuse des bornes
dérivées non finies et borne les coordonnées avant conversion entière. La voie destructrice
Volume::replaceDynamicOcclusion est supprimée ; Java relaie le contrat sans second algorithme.

Validation du lot : 74/74 tests Linux complets, 64/64 minimaux, cinq tests ciblés MSVC,
Java/FFM Windows et Linux, et les tâches Minecraft test/nativeIntegrationTest réussissent.
Le balayage des refus couvre déplacement/retrait sur deux volumes distincts et sur deux régions
aliasant un même volume, puis première observation/promotion et relance après échec. Les tests
vérifient aussi les snapshots antérieurs, les révisions et les bornes de forme extrêmes.
Valgrind sur le test final : zéro erreur, zéro octet retenu, 201 780 allocations/libérations
(`build/obstacle-atomic-valgrind-final.log`) ; le test C ABI passe également sans erreur ni fuite.
Les journaux `build/obstacle-atomic-{full,minimal,windows}-tests.log` et les journaux Java/Minecraft
conservent ces résultats locaux ; Clang, formatage Java et contrôle des contrats documentés passent.
Ces vérifications ne sont ni un test de navigation Minecraft en jeu ni une mesure de latence.

Restent ouverts : admission globale du stockage de préparation et reconstruction Ground post-commit.
Les lecteurs sont exclus de chaque Volume pendant le commit, mais des snapshots acquis séparément
avant/après celui-ci ne constituent pas une capture globale atomique du monde. Aucun gain de temps
ni fluidité en jeu n'est déduit de ces régressions ; le chemin inchangé reste O(régions × owners).

**Cycle de vie — `occlusion-release` :** le test initial reproduit la perte de propriétaire à la
destruction et au move après refus de clear (`build/occlusion-release-before.log`). Un nœud de
retrait réservé avant publication porte désormais l'unique ensemble de cellules de l'owner et passe
au Volume sans copie ni allocation. Aucune référence vers le Volume ne crée de cycle. Les accès à son état
partagent une barrière lecture/écriture qui prépare et publie les retraits en attente avant toute
lecture courante ; une panne conserve la file et propage l'erreur. Les snapshots antérieurs restent
inchangés. La transaction multi-volumes compose également les retraits en attente dans ses deltas.
Le Volume mort libère la file itérativement, sans tentative de reconstruction ni allocation.

La régression utilise des refus persistants pendant destruction/move, des refus successifs pendant
réparation, les obstacles superposés, dix points d'entrée, quatre lecteurs concurrents et le passage
C d'une mutation après retrait différé. Ce dernier conserve le statut d'échec mémoire existant ;
aucun second algorithme Java ni nouvelle disposition de structure C n'est introduit.
Coût restant à comptabiliser : un nœud réservé par owner, les cellules retenues jusqu'au retry et
les générations de préparation. Une lecture peut maintenant subir ce travail après une panne de
nettoyage ; aucune borne de latence ou de mémoire globale n'est revendiquée. Le cas de panne mémoire
ne doit pas être confondu avec le streaming/rebuild Ground ni avec une panne de verrou système.
Mesure de layout GCC x64 sur les headers avant/après : owner de 72 à 24 octets, mais le nouveau
nœud alloué séparément occupe 64 octets ; total structurel 88 contre 72 octets par owner valide,
hors cellules, buckets et métadonnées de l'allocateur. Volume passe de 160 à 168 octets.
Il s'agit d'un coût de robustesse, pas d'une réduction de mémoire totale ; déplacer l'ensemble
dans le nœud évite seulement un second conteneur vide (`build/occlusion-release-layout-*.log`).
L'accesseur C++ voxels() n'est plus noexcept : l'ensemble vide partagé des owners invalides peut
allouer à sa première utilisation selon la bibliothèque standard ; un owner valide emprunte
directement son stockage. Les contrats C/Java ne changent pas.

Validation finale : 74/74 tests Linux complets, 64/64 minimaux, build MSVC complet et six tests
Windows ciblés, Java/FFM Linux et Windows, sept tests d'intégration Minecraft réussis (sans jeu
interactif). Clang passe sur les sept unités vérifiées, ainsi que formatage et documentation.
Valgrind : zéro erreur et zéro octet retenu pour les obstacles (243 549 allocations/libérations)
et le test C ABI (832 allocations/libérations), journaux `build/occlusion-release-verified-*`.
La compilation complète Windows a aussi révélé quatre arguments entiers destinés à un paramètre
float dans multi_domain_tests.cpp : les littéraux deviennent 1.0F, sans désactiver C4244/Werror.

La régression initiale reproduisait une suppression publiée pendant le déroulement d'une exception.
`GraphTransaction` exige désormais `commit()` : sans lui, les conteneurs et politiques sont restaurés
sans allocation. Le graphe public reste inchangé tant que sa construction complète n'a pas réussi.
Les identifiants remis à un writer abandonné ne sont pas réutilisés.

Le stream prépare une table de tuiles et une liste de portails privées ; les données actives ne
sont échangées qu'après commit du graphe. L'ensemble du raffinement, y compris son lancement,
intercepte les exceptions. `lastRefinementStatus()` distingue son échec de la réussite du coarse.
Une requête identique peut reprendre les tuiles restées grossières après un échec.

Preuves : `multi-domain` teste le rollback normal, l'exception, les scopes imbriqués et les lecteurs ;
`ground-publication-failure` balaie les allocations du graphe, de la synchronisation, du raffinement
et du lancement du job. Les générations précédentes restent navigables et chaque échec est suivi
d'une relance. Le lot conserve O(providers + transitions + tuiles) métadonnées temporaires partagées,
pas une copie des meshes ; ces métadonnées ne sont pas encore admises dans le budget global.

L'ABI 1.26 expose le snapshot courant via Engine/C et `GroundStream.state()` en Java, sans calcul
de progression côté hôte. Le test Java réel couvre le raffinement réussi et un budget suffisant
pour une génération mais insuffisant pour conserver coarse et fine simultanément : l'échec reste
explicite et le coarse reste publié. Handles périmés et régions non streamées sont rejetés.

Le lot `refinement-revision` ferme la réutilisation de chemins coarse par le cache après publication
fine. `INavigationProvider::revision()` sert de contrat commun, relayé par le décorateur ; le
raffinement Ground l'incrémente après commit. Le test natif avec admission mémoire contrôlée
reproduit l'ancien snapshot rendu après raffinement avant correction. Les requêtes en vol sont
aussi testées : leur résultat peut finir, mais ne peut réensemencer le cache de la nouvelle révision.

Le lot `graph-mutation` étend le rollback aux mutations isolées du `MultiDomainPlanner` : elles
ouvrent implicitement le même scope, réconcilient les links puis publient une seule fois. Un batch
explicite garde son unique checkpoint et reste responsable de l'abandon après exception. Le refus
d'un remplacement incompatible précède désormais toute suppression de links générés. Le test
`multi-domain-publication` balaie les allocations des dix mutations avec/sans génération automatique
et compare aussi le registre non publié. Ce lot ferme le rollback des appels isolés de cette façade,
pas l'atomicité de toutes les autres mutations World/Engine. L'admission des métadonnées temporaires
dans le budget global reste ouverte ; elle peut maintenant introduire des refus dans cette façade
sans laisser diverger son registre et son graphe publié.

Le lot `route-publication` ajoute la provenance des providers consultés pendant estimation,
matérialisation et ajustement des portails. Les segments conservent une identité faible et une
révision ; le service contrôle les plages restantes avant de marcher et après préparation du plan.
L'Engine expose l'attente et recalcule depuis la prochaine position observée. Une action déjà
engagée garde son identité jusqu'à son résultat ; le support d'atterrissage original reste vérifié
avant toute récupération. Les nouveaux ranges issus des links conservent la provenance.

Le lot `async-publication` sépare capture, préparation et publication de requête. La recherche et
le fitting s'exécutent hors du verrou Engine ; les requêtes publiques, récupérations automatiques
et destinations suivantes partagent l'ordonnanceur. La publication vérifie le handle générationnel
et l'identité de la requête. Une annulation/remplacement ne peut être écrasée par un ancien worker.
Les tests avec provider volontairement suspendu vérifient la disponibilité des updates et la
supersession. Cela ne garantit pas une borne de frame pour toutes les autres mutations du monde :
les reconstructions/publications et requêtes explicitement synchrones peuvent encore tenir le verrou.

Limites non fermées : le contrôle est conservateur à l'échelle du
provider, pas une recertification locale de la courbe. Le lot `query-scratch` admet désormais les
conteneurs du read-set, de la recherche multi-domaine et du raffinement des portails dans le ledger
partagé de l'Engine, avant allocation. Les charges suivent les capacités réellement allouées,
y compris le chevauchement ancien/nouveau buffer lors d'une croissance. Restent hors couverture :
payloads imbriqués des `Path`, travail interne des providers, assemblage/fitting, métadonnées du
graphe et des transactions, ainsi que les frais propres à l'allocateur. Ce n'est pas un plafond RSS.

Le lot `action-lifecycle` élimine les copies temporaires de rails dans les callbacks update/cancel
et rétablit la capacité des handlers après échec de préparation/publication. Le lot `action-budget`
admet ensuite l'état d'exécution et son rail dans le ledger partagé Engine, jusqu'à release ou
destruction, même après terminaison. Un départ refusé remonte `budgetExceeded` sans démarrer le
handler. Restent hors couverture : registrations, nœuds/buckets du registre, mémoire des handlers,
copies de snapshots retournées aux appelants et surcoûts de l'allocateur. Cette fermeture du payload
d'exécution ne ferme donc pas le budget mémoire transversal.

Le lot `link-sharing` supprime les copies de rails dans le registre, ses checkpoints et les deux
orientations du graphe publié. Un enregistrement immuable porte une seule admission, basée sur la
capacité réellement transférée ; les anciennes publications la conservent jusqu'au dernier lecteur.
La réconciliation d'un provider transporte les identifiants, pas des copies de tous les rails.
L'assemblage matérialise encore la contrainte choisie, dans le sens demandé, pour les résultats
publics possédés par l'appelant. Admission refusée avant mutation, remplacement transactionnel,
rollback et lecteur survivant au registre ont des régressions dédiées. Les tests de portails
distinguent désormais scratch de requête et charge persistante, puis vérifient leur restitution.
Les métadonnées du graphe/checkpoint, control blocks, résultats copiés, entrées des appelants et
copies dans la génération automatique restent hors de cette fermeture ; PUB-001 reste ouvert.

Le lot `follower-suffix` supprime le tableau privé de distances du suiveur : deux scalaires
compensés remplacent O(points) stockage, sans allocation à l'activation d'une source partagée.
Cette allocation n'a donc plus à être admise dans le ledger. Le Path possédé par valeur, les
copies du suivi historique `setTrajectory()` et les autres charges non couvertes restent distincts.

Le lot `graph-budget` couvre maintenant le registre, les index/orientations/adjacences
des snapshots, les identifiants générés et les checkpoints utilisent l'allocateur d'admission commun.
Chaque propriétaire conserve sa ressource et le ledger aussi longtemps que ses conteneurs ; un lecteur
survivant garde donc sa charge. Les ressources ne déclenchent pas de réclamation sous les verrous des
writers. Les copies de rails restent partagées, pas réintroduites pour compter les métadonnées.
Les sentinelles et buckets vides sont comptés aussi : contrairement à libstdc++, MSVC peut refuser
la construction avec un plafond nul. Ce refus est documenté, pas contourné par du stockage non admis.
L'Engine traduit le refus de registration en `budgetExceeded` ; un stream dont le bake réussit mais
la publication échoue ne doit pas annoncer une synchronisation réussie.

Régressions ajoutées : balayage des plafonds, maintien du graphe publié et du registre writer,
libération des checkpoints, lecteur survivant et publications avec lecteur concurrent. Le test
isolé passe sous Linux et Windows ; les suites natives et bindings sont vérifiés ci-dessous.
Les capacités d'index peuvent rester après retrait de toutes les régions ; les tests séparent
leur rétention de celle des sources/meshes. Restent hors couverture les objets/control blocks,
buffers de rapports/exports, allocations imbriquées des résultats, clearance et les autres scratch
de build/fitting. Le retrait d'une région nécessite encore une marge pour son checkpoint et sa
publication. **Défaut reproduit** dans `build/graph-budget-lod-probe.cpp` : deux LOD identiques,
sol de deux triangles sur 32×32, `cellSize=0.2`, tuiles de 32, sans raffinement asynchrone ;
sur les plafonds 83 524, 83 556, 83 588, 83 620 et 83 652 octets, le second build échoue puis
le rollback alloue et échoue à son tour. Une région reste enregistrée avec 83 512 octets retenus.
Le balayage de 82 500 à 85 500 octets par pas de 32 reproduit cinq échecs
(`build/graph-budget-lod-probe.log`). Les quatre tests ciblés existants passent malgré ce défaut.
La correction requise est une préparation puis publication transactionnelle du lot LOD, avec
rollback du registre Engine sans allocation ; augmenter le plafond du test ne ferme pas ce défaut.
Le correctif `lod-transaction` remplace les registrations successives par une préparation privée
de tous les niveaux puis une seule transaction graphe/handles. Le chemin est commun aux régions
unitaires. Le registre réserve sa capacité avant staging ; les lectures voient l'ancien état
pendant les callbacks providers, le commit n'alloue pas, et l'abandon retire les handles provisoires
sans allocation. Les bakes ne sont jamais copiés pour assurer ce rollback.

Les quatre tests ciblés passent sous Linux, dont `engine-region-publication` : 359 allocations
ordinaires refusées (355 rollbacks et 4 récupérations internes complètes), slots neufs/réutilisés,
ancien trajet navigable, handles périmés, lecture réentrante et 33 plafonds autour du premier LOD.
Le lint ciblé passe. Le rejeu exact des cinq refus historiques passe désormais sans échec.
Valgrind conserve les 359 injections et termine sans erreur ni fuite : 176 188 allocations et
libérations, 593 469 251 octets alloués cumulés sur tous les scénarios (pas un pic mémoire).
La suite complète Linux passe 70/70 tests après ajout de la régression C décrite ci-dessous ;
la configuration minimale passe 60/60, y compris cette protection C.
Windows passe les cinq tests natifs ciblés et le nouveau test C. Les suites Java/FFM Linux et
Windows passent, ainsi que les sept scénarios d'intégration Minecraft et les contrôles de
documentation publique. Les deux consommateurs indépendants du SDK installé passent aussi.
Cela ne constitue pas une validation visuelle en jeu.
Le staging du registre Engine utilise encore des allocations hors ledger.

**Frontière C sous pression mémoire corrigée :** le test `c-api-engine-memory` reproduisait un
arrêt du processus : `bts_navigation_engine_remove_region` laissait sortir `MemoryBudgetExceeded`
lors de l'allocation du checkpoint. La fonction utilise désormais la protection C commune.
Le balayage de plafonds 128–16 384 par pas de 32 vérifie des suppressions acceptées et refusées,
le maintien du compteur de rétention après refus et la validité du handle lors d'une seconde
tentative. Le scénario passe aussi via Java/FFM : 16 refus/490 succès sous Linux, 43/436 sous
Windows (les conteneurs vides et tailles d'allocation diffèrent). Le test C sous Valgrind termine
sans erreur ni fuite : 148 394 allocations/libérations, aucun octet retenu à la sortie.
Le test ne revendique pas
l'atomicité de toutes les notifications d'agents après une suppression déjà publiée.
Les tests Java distinguent désormais les métadonnées persistantes du scratch ; les 16 chemins
de pression cache sont calibrés individuellement sur un Engine indépendant et comparés sous
plafond. Les refus de build/refinement restent exigés, avec une marge de métadonnées bornée
inférieure à une génération de mesh : aucune fonctionnalité ni assertion de refus n'est retirée.

**Raccordement C/Java — lot `lod-abi` validé :** `NavigationGeometry.groundLod()` délègue
désormais à une unique opération native ; la boucle Java de construction/suppression est retirée.
L'ABI 1.29 ajoute le batch à la fin du dispatch. Le résultat C++ expose le statut, la phase,
le niveau concerné, le compte de capture et le préfixe des builds tentés. Les refus d'allocation
conservent ces diagnostics sans allouer de message. C/Java transportent les mêmes informations ;
`GroundLodBuildException` reste une `NativeException` et conserve son statut et son message.
Les niveaux natifs acceptent désormais `GroundBuildSettings` complet : réduire la configuration
Java au preset C++ aurait perdu notamment les réglages de polygonisation. Aucun adaptateur de
compatibilité ni second générateur de LOD n'est introduit.
Validation : 71/71 tests Linux complets, 61/61 sans Ground/avoidance, trois tests ciblés MSVC,
suites Java/FFM Linux et Windows, sept scénarios d'intégration Minecraft et deux consommateurs
du SDK installé. Les régressions couvrent les 33 plafonds de refus Java et la polygonisation
avancée au travers de l'ABI. Sous Valgrind, le test C et les 365 injections d'allocation natives
(361 rollbacks, quatre reprises internes réussies) terminent sans erreur ni fuite. Les logs
`build/lod-abi-*` conservent les résultats ; cela ne remplace pas un essai Minecraft en jeu.
Cette extension ne ferme ni PUB-001 ni le plafond mémoire global.

**Préalable au budget des registres — `registry-cleanup`, validé :** le test de panne
reproduit une allocation dans `SlotRegistry::erase()` après insertions unitaires et dans
`clear()` après insertion en batch. La table des emplacements réutilisables est
désormais réservée lors des insertions pour tous les slots, avec croissance amortie ; `clear()`
réutilise cette table au lieu d'allouer un second tableau. Les régressions vérifient suppression
avec trous, double clear, réutilisation et non-résurrection des anciens handles sous panne.
Validation : suites Linux 71/71 et minimale 61/61, derniers tests ciblés Linux/Windows après
renforcement de l'assertion de génération, format et Clang ciblés. Le balayage final des
365 pannes d'allocation passe sous Valgrind sans erreur ni fuite (`build/registry-cleanup-*`).
Cette garantie porte sur le stockage du registre, pas sur les destructeurs fournis par un
intégrateur. Son raccordement au ledger Engine et les payloads imbriqués restent à faire.
**Publication d'agents — `agent-publication`, validé :** le balayage reproduit un agent
Engine inaccessible après une exception de création (ordinal 11, slots neufs, dans
`build/agent-publication-before.log`). `createAgent()` prépare désormais runtime, copies et
capacités avant l'enregistrement Service, puis utilise le batch de slots existant pour terminer
sans allocation. La régression balaie aussi les slots recyclés, conserve un agent en navigation
et exige une relance/destruction complète après chaque refus. Aucun nouveau registre n'est créé.
La réservation géométrique est commune aux slots, listes de régions et listes d'agents : au plus
11 agrandissements pour 1 024 ajouts dans le test, conservation des valeurs après refus et aucune
allocation lorsque la capacité suffit. Cette stratégie remplace la formule locale de recyclage ;
elle évite le coût quadratique d'une réservation exacte à chaque petit batch, sans prétendre à
un gain CPU mesuré ni à une réduction de capacité retenue. Les validations Linux passent 71/71
tests complets et 61/61 minimaux ; les cinq tests ciblés Windows, Java/FFM Linux/Windows et Clang ciblé
passent. Valgrind termine sans erreur ni fuite avec les 23 pannes de création d'agents et les
365 pannes de publication régions/LOD. Les logs `build/agent-publication-*` conservent les
résultats, dont le rejeu avant correction ; aucune validation visuelle Minecraft n'est revendiquée.
Le budget des tables Service/Engine, objets d'agents et payloads imbriqués restait à raccorder.

**Admission des registres — `registry-budget` :** les slots, emplacements recyclables, records
de batch et listes de handles vivants de l'Engine utilisent désormais le même ledger que les
providers et requêtes. Le contrat d'allocateur existant est réutilisé ; aucun second budget ou
registre d'allocations n'est créé. Les capacités persistantes restent comptées après un vidage,
les records temporaires sont libérés après commit/abandon et la destruction libère les charges.
La ressource précède ses emprunteurs dans l'état Engine ; son utilisation est sérialisée par
`operationMutex`. Un registre autonome sans ressource conserve son allocation standard.

Le test C sous pression a reproduit un autre défaut : après un retrait refusé au plafond de
9 920 octets, l'empreinte passait de 9 256 à 9 208 octets (`registry-budget-c-probe.log`). Le
checkpoint du planner/store conserve maintenant les conteneurs d'origine, avec leurs capacités
et buckets, et travaille sur des copies. L'abandon restitue les originaux sans allocation.
Les copies de vecteurs demandent au plus deux fois leur taille vivante, sans dupliquer une
ancienne capacité très creuse ; ce choix borne le stockage demandé, pas la mémoire physique du
processus. Un commit peut donc relâcher l'excès de capacité, mais un retrait refusé ne le fait pas.

Les fixtures C++/Java calibrent leur plafond sur le pic réel de construction agent+région,
pas seulement les octets au repos. Les tests C/Java saturent aussi les tables d'agents pour
maintenir une vraie pression sur les retraits. Les assertions de refus, de nouvelle tentative,
d'empreinte inchangée et de conservation des handles restent exigées. Validation : 71/71 tests
Linux complets, 61/61 minimaux, cinq tests ciblés MSVC, suites Java/FFM Linux et Windows,
sept scénarios d'intégration Minecraft, format et Clang ciblé sur sept unités. Les balayages C/Java
Linux comptent 231 retraits refusés et 255 acceptés ; Java Windows en compte 297 et 162.
Valgrind termine sans erreur ni fuite pour le test C et la publication : 18 pannes injectées
d'agents, 352 pannes régions/LOD dont quatre reprises internes réussies. L'injection scalaire
ne couvre pas les allocations alignées du nouvel allocateur ; les tests de quota couvrent
séparément leur admission. Les résultats sont dans `build/registry-budget-*`. La suite Java
Linux a terminé après une requête Volume longue, sans mesurer ici de gain CPU ni de latence.
Ces tests ne remplacent pas un essai visuel Minecraft.
Restent hors couverture les tables du Service, objets d'agents et allocations imbriquées,
ainsi que les autres charges déjà ouvertes dans PUB-001. Ce lot ne ferme pas le budget global.

**Agents Service — `service-budget` :** le rejeu `build/service-budget-before.log` confirme
que la création d'agents, y compris sur slots recyclés, contournait un ledger entièrement occupé.
La table Service utilise maintenant l'allocateur budgété existant. Les objets restent possédés
uniquement ; `makeBudgetUnique` partage le contrat d'admission/alignement des conteneurs et
restitue sa charge si l'allocation ou le constructeur échoue. Aucun registre annexe ni compteur
estimatif n'est ajouté. La ressource Service vit jusqu'après la destruction des objets et tables ;
elle suit le contrat existant de mutation mono-propriétaire. Le recyclage évite aussi une copie
inutile du profil en déplaçant le paramètre possédé vers le nouvel agent.
Les régressions distinguent capacité de table persistante et stockage libéré à la destruction
d'un agent, puis exigent refus sans publication, reprise et rejet des anciens handles. Les tests
du helper couvrent suralignement, exception du constructeur, échec de l'allocateur amont et
déplacement d'ownership. Validation : 71/71 tests Linux complets, 61/61 minimaux, six tests
ciblés MSVC, Java/FFM Linux et Windows, sept scénarios d'intégration Minecraft, format et Clang
ciblé. Les balayages C/Java Linux comptent 303 retraits refusés et 183 acceptés ; Java Windows
en compte 367 et 92. Valgrind termine sans erreur ni fuite sur publication, objets/scratch et
retrait C. Les 14 pannes scalaires de création d'agents et 352 pannes régions/LOD restent couvertes ;
les allocations budgétées alignées sont vérifiées séparément par les tests de quota, de constructeur
et d'allocateur amont. Les logs `build/service-budget-*` conservent ces preuves et le rejeu avant
correction. Aucun essai visuel en jeu ni gain CPU mesuré n'est revendiqué par ce lot.
Ce lot n'admet pas les buffers imbriqués des profils/routes/messages, les objets AgentRuntime
de la façade ni les autres postes de PUB-001. L'admission de `sizeof(Agent)` inclut ses membres
en place, pas les allocations qu'ils possèdent indirectement.

**Objets partagés Engine — `shared-agent-budget` :** `AgentRuntime` utilise maintenant
`allocate_shared` avec un allocateur qui garde l'état atomique du ledger, et non une ressource
mono-propriétaire empruntée à l'Engine. Le rebinding de la bibliothèque standard admet la taille
réelle du bloc objet/contrôle avant allocation ; le stockage de l'allocateur dans ce bloc est
également compris. Aucun registre d'adresses, header auxiliaire ou allocation de ressource par
objet n'est ajouté. Les copies de l'allocateur peuvent allouer/libérer sur plusieurs threads et
survivre à la façade du budget. Il n'invoque pas de callbacks de reclamation.

Les tests couvrent alignement, constructeur refusé, panne de l'allocation amont, concurrence de
huit demandes pour quatre places, propriété après disparition du budget et libération sur un
autre thread. Une référence faible conserve la charge tant que le bloc reste alloué, même après
destruction de l'objet. Les allocations imbriquées de `AgentRuntime`, profils/routes/messages et
les autres blocs partagés ne sont pas automatiquement couverts : ils restent des postes de
PUB-001. Validation : 71/71 tests Linux complets, 61/61 minimaux, cinq tests ciblés MSVC,
Java/FFM Linux et Windows, sept scénarios d'intégration Minecraft, format et Clang ciblé.
Les balayages Java comptent 199 retraits refusés / 287 acceptés sous Linux et 243 / 216 sous
Windows. Valgrind termine sans erreur ni fuite sur la publication (14 pannes scalaires d'agents,
352 pannes régions/LOD) et les tests d'objets/scratch, incluant les nouvelles durées de vie.
Les logs `build/shared-agent-budget-*` conservent les preuves. Aucun plafond RSS ni gain CPU
mesuré n'est déduit de cette extension d'admission ; aucun essai visuel en jeu n'est revendiqué.

**Ordonnancement Engine — `scheduler-budget` :** le même ledger admet désormais les blocs
objet/contrôle des requêtes et des jetons d'annulation, le tas de priorité, les nodes/buckets du
registre actif et le tableau des workers. Les handles et jetons peuvent survivre au scheduler ;
leur charge suit le dernier propriétaire réel. Les capacités conservées après une tentative
restent comptées : abandonner une soumission ne prétend pas désallouer les buckets réutilisables.

La soumission publie registre et file sous le même verrou, puis seulement son identifiant et ses
compteurs. Une panne ne laisse pas de tâche exécutable sans handle retourné. La file commune utilise
un tas sur vecteur à déplacements non levants : retirer/annuler un travail ne copie plus ses
captures `std::function` et n'alloue pas. L'ordre priorité puis FIFO reste identique. Les workers
sont détruits avant leurs compteurs/files, y compris lors d'une construction partielle du pool.
Un refus mémoire pendant le travail ou la construction de son diagnostic termine la requête avec
`budgetExceeded`, sans exiger une nouvelle chaîne. La publication du marqueur de rebuild Ground
suit l'acceptation effective du job ; une exception conserve les bornes sales pour une nouvelle
notification, sans laisser le marqueur bloqué à vrai.

La régression `engine-scheduler-memory` couvre les pannes scalaires de soumission, les grandes
captures retirées sans allocation, pression/reprise, maintenance détachée, durées de vie des tokens,
diagnostic en panne mémoire et construction partielle des workers. Les captures de fonctions,
messages/résultats imbriqués, piles et blocs internes des threads/conditions standard restent hors
de cette admission. Le scheduler de snapshots autonome utilise la suppression sans copie commune,
mais ses autres stockages restent à raccorder. Le remplacement public modifiait les paramètres
et annulait la précédente avant admission ; le chemin asynchrone est repris par `async-replacement`
ci-dessous. PUB-001 n'est pas fermé et aucun plafond RSS n'est revendiqué.

**Remplacement asynchrone — `async-replacement` :** les replays de file pleine et de panne
scalaire montrent une destination écrasée et une requête précédemment acceptée annulée par la
demande refusée (`build/async-replacement-before.log`). Les destinations et réglages sont maintenant
préparés avant la soumission ; après acceptation, move/swap non levants publient l'intention entière
sous le verrou Engine, puis annulent l'ancien travail. `navigateAsync` délègue au même chemin que
`navigateThroughAsync` : suppression du vecteur intermédiaire et de la publication provisoire d'une
seule destination. Le propriétaire C du résultat est également alloué avant la publication native.
Le compteur de workers actifs ne devient nul qu'après retrait des métadonnées de requêtes.

Les tests de faute vérifient l'ancienne destination après un replan et la conservation de la suite
des waypoints ; la file pleine doit laisser la requête déjà en cours réussir. Le scénario C/Java
retient réellement des handles terminés jusqu'au refus du ledger, refuse un remplacement, libère
la pression puis vérifie une récupération vers l'ancienne destination. Cela concerne le refus de
soumission native, pas une erreur de calcul après acceptation ni un épuisement du heap Java.
Le chemin synchrone présentait encore ces défauts après ce lot ; il est traité séparément
par `sync-replacement` ci-dessous. Les erreurs après acceptation restent une autre frontière.

Validation `async-replacement` : 72/72 tests natifs Linux complets, 62/62 minimaux,
4/4 ciblés MSVC, suites Java/FFM Linux et Windows et 7/7 intégrations Minecraft. Sous Valgrind,
les 18 refus scalaires de remplacement (9 par variante) sont vérifiés ; l'exécutable
asynchrone libère ses 8 702 allocations, le scheduler ses 261, sans erreur ni fuite.
Clang-tidy sur les quatre sources modifiées, formats C++/Java et documentation publique
passent. Logs : `build/async-replacement-*`. Aucun gain de vitesse ni validation visuelle
en jeu n'est revendiqué par ce lot.

**Admission synchrone — `sync-replacement` :** les tests reproduisent une ancienne route effacée
par une faute dans `ServicePlanning::begin`, et l'annulation d'un calcul asynchrone en cours par
un remplacement synchrone refusé (`build/sync-replacement-before.log`). Le Service prépare
maintenant token, profil, réglages et flags avant de toucher à la requête vivante ; le retour
du travail préparé est un move non levant vérifié à la compilation. L'Engine utilise cette
frontière d'acceptation avant d'annuler le précédent calcul et de publier par move/swap la file
complète de destinations. `navigate` et `navigateThrough` partagent ce chemin : plus de seconde
affectation fallible après recherche. Aucun nouveau planner ni wrapper Java n'est ajouté.

La régression Service injecte les allocations de `begin` séparément du calcul et exige que le
même identifiant, la destination et le mouvement survivent au refus. La régression Engine bloque
une ancienne requête dans le provider puis refuse un remplacement mono/multi-destination :
l'ancienne doit finir avec succès. Les erreurs dans la recherche, le fitting, la publication
ou la copie du résultat après acceptation ne sont pas des refus d'admission. Elles ne sont pas
couvertes par cette garantie ; les allocations imbriquées restent à raccorder au ledger global.
Le token Service est raccordé dans le lot `request-memory` décrit ci-dessous.

**Stockage des requêtes — `request-memory` :** les blocs et la table interne de la file de
destinations Engine, ainsi que le token `ServicePlanning::begin` et son bloc de contrôle, utilisent
le ledger partagé existant. L'échange de files transfère aussi l'allocateur ; aucun callback de
récupération ne s'exécute sous les verrous des propriétaires. Un remplacement non vide prépare
l'autre file avant échange. Le token conserve son admission jusqu'au dernier propriétaire faible,
même après destruction du Service. Le Navigator autonome sans ledger reste hors de ce lot.

Deux tests rouges reproduisent la croissance illimitée des destinations malgré un plafond de
65 536 octets et une préparation Service acceptée sous saturation (`build/request-memory-before.log`).
Les scénarios Java réels ont ensuite reproduit une exception C++ sortant de
`bts_navigation_engine_append_destination`, fatale pour la JVM. Cet appel utilise maintenant la
protection commune de l'ABI ; refus et reprise sont vérifiés via le SDK, sans logique Java dupliquée.
L'ancien `assign` de file vide conservait un bloc supplémentaire sous libstdc++ : le test Volume
observait 3 400 → 3 904 octets. L'ajout à l'arrière réutilise le bloc existant. Ce constat porte sur
la capacité de cette file, pas sur une accélération ou un plafond mémoire processus.

Les fixtures de cache incluent désormais l'ancien stockage et le token temporaire dans leur
calibration, sans relever arbitrairement le plafond. La pression scratch est injectée **après**
`begin` pour continuer à vérifier le refus de recherche, distinct du refus de préparation.
Les allocations imbriquées des profils/réglages, captures, résultats et événements restent ouvertes.
La revue a également relevé des appels FFI voisins non protégés (`request_get_result`,
`notify_changed`, observations d'obstacles). Le lot `abi-exceptions` ci-dessous corrige ces
frontières particulières ; cela ne clôt pas la sûreté de toute l'ABI.

Validation `request-memory` : 72/72 tests natifs Linux complets, 62/62 minimaux,
7/7 ciblés MSVC, suites Java/FFM Linux et Windows et 7/7 intégrations Minecraft. Le rejeu
de saturation existe aussi dans le consommateur C pur pour couvrir le crash sans lancer Java.
Valgrind : scheduler 437/437, Service 5 832/5 832 et publication asynchrone 8 194/8 194
allocations/libérations, zéro erreur ni fuite. Clang contrôle les huit sources C++ et le test C ;
formats C++/Java et documentation publique passent. Logs : `build/request-memory-*`.
Aucun gain de temps ni validation visuelle en jeu n'est revendiqué.

**Exceptions ABI — `abi-exceptions` :** quatre injections reproduisent une exception C++ sortant
de la lecture de résultat asynchrone, de l'invalidation du monde et de l'observation/retrait
d'obstacles (`build/abi-exceptions-before.log`). Ces appels, ainsi que l'attente conditionnelle,
utilisent maintenant `protect`, sans nouvelle hiérarchie d'erreurs ni duplication côté Java.
La lecture prépare sa copie avant de toucher au buffer de sortie : une panne laisse le résultat
terminal, son diagnostic et le buffer de l'appelant intacts ; une nouvelle lecture reste possible.
La cible de test lie les objets ABI de production dans un exécutable isolé pour injecter les
allocations aussi sous MSVC, sans dépendre de l'interposition des symboles à travers une DLL.
Les tests C/Java habituels continuent, eux, d'utiliser la bibliothèque partagée.

Le lot suivant `invalidation-view` supprime la copie de route qui pouvait échouer après le retrait
d'un obstacle. Le contrat privé ServicePlanning inspecte le chemin source sous son verrou sans
allocation ni emprunt échappant à l'appel. L'injection vérifie la propagation à plusieurs agents,
la conservation d'une route hors zone et l'absence de reprise d'un agent annulé.
Les requêtes non publiées, en file ou en calcul, sont désormais annulées et détachées quand une
région enregistrée est touchée : elles n'ont pas encore de corridor à intersecter. L'intention
reste disponible pour le prochain update ; le résultat tardif échoue au garde d'identité.
Un changement hors des régions enregistrées ne déclenche pas cette annulation conservatrice.

Reste ouvert : une protection d'exception n'est pas une transaction du monde. La préparation
des occlusions temporaires et les étapes de reconstruction Ground peuvent encore échouer après
mutation. L'intersection des routes publiées conserve les AABB des segments sources, pas un test
exact de volume balayé du MotionPlan. Aucun rollback global, plafond mémoire complet ou audit
exhaustif de tous les exports n'est revendiqué ici.

Validation `invalidation-view` : 73/73 tests Linux complets, 63/63 minimaux, 3/3 ciblés MSVC,
50 répétitions du scénario asynchrone, suites Java/FFM Linux et Windows et 7/7 intégrations Minecraft.
Valgrind conserve les hooks d'injection : ABI 369 allocations/libérations, publication asynchrone
8 089, aucune erreur ni fuite. Les quatre sources passent Clang-tidy ; formats et documentation
publique passent. Logs : `build/invalidation-view-*`. Aucun gain de latence ni essai en jeu déduit.

Validation `abi-exceptions` : 73/73 tests natifs Linux complets, 63/63 minimaux,
3/3 tests ABI ciblés MSVC, suites Java/FFM Linux et Windows, 7/7 intégrations Minecraft.
Valgrind vérifie les quatre pannes et leur reprise : 174 allocations/libérations, zéro erreur
ni fuite. Les deux sources passent Clang-tidy et clang-format ; la documentation publique
reste valide. Logs : `build/abi-exceptions-*`. Aucune amélioration de vitesse n'est revendiquée.

Validation `sync-replacement` : 72/72 tests natifs Linux complets, 62/62 minimaux,
4/4 ciblés MSVC, 50 répétitions du scénario concurrent sous Windows, suites Java/FFM Linux et Windows
et 7/7 intégrations Minecraft. Valgrind vérifie les 4 pannes de préparation Service et les
replays Engine : 1 227/1 227 et 9 044/9 044 allocations/libérations, zéro erreur ni fuite.
Les quatre sources passent Clang-tidy, le format et le contrôle de documentation sont verts.
Logs `build/sync-replacement-*` ; aucun gain CPU, plafond mémoire global ou résultat visuel
en jeu n'est revendiqué.

**Échecs après acceptation — `accepted-failure` :** le rejeu d'un provider qui lève dans la
recherche montre un Service non terminal et un résultat asynchrone sans l'identité Service
acceptée (`build/accepted-failure-before.log`). `ServicePlanning::prepare` transforme maintenant
les exceptions en un résultat de travail publiable : mémoire → `budgetExceeded`, autre exception
→ `invalidRequest`. Le lissage par oracle est vérifié avec un provider volumique ; Ground n'utilise
pas cet oracle pour son fitting, et n'est pas déclaré couvert par ce scénario spécifique.

Le commit normal vérifie toujours handle, requête et token. Une ancienne erreur ne peut donc
pas écraser le nouveau plan. Une exception pendant la publication retire l'état exécutable
partiel avant de publier l'échec ; l'annulation reste prioritaire. Diagnostic, journalisation et
copie du texte dans le status sont facultatifs sous pression : perdre le texte ne doit pas perdre
l'état ou l'identifiant. Les façades synchrones/asynchrones déplacent ensuite ce texte au lieu
de le recopier. Aucun second système de statut n'est ajouté en C/Java.

Les tests couvrent trois familles d'exceptions, recherche et oracle de fitting, Service puis
Engine synchrone/asynchrone, reprise explicite, erreur obsolète, allocations de préparation,
publication succès/échec/annulation et observation du status sous faute.
Validation : 72/72 tests natifs Linux complets, 62/62 minimaux, 4/4 ciblés MSVC, suites Java/FFM
Linux et Windows et 7/7 intégrations Minecraft. Valgrind vérifie 17 pannes de préparation après acceptation
et 6 de publication, en plus des 4 refus avant acceptation : 5 792 allocations et libérations,
zéro erreur ni fuite. Clang-tidy sur cinq sources, format et documentation publique passent.
Les résultats sont dans `build/accepted-failure-*` ; pas de gain CPU ou validation visuelle revendiqué.
Cela ne couvre pas toutes les allocations des getters/retours publics, notamment les copies
des observations asynchrones et les allocations Java ; le budget global reste ouvert.

Le chemin `NavigationEngine::cancelAll()` supprimait aussi les travaux de maintenance sans remettre
`groundRebuildScheduled` à zéro. Le lot `engine-cancellation` reproduit le défaut en bloquant un
worker dans une requête indépendante, puis en intégrant un obstacle Ground : l'annulation vidait
la file et la révision du stream restait inchangée (`build/engine-cancellation-before.log`).
Le contrat distingue maintenant arrêt des déplacements et arrêt du scheduler. L'Engine annule
les requêtes mais garde les maintenances ; seul le shutdown les abandonne. La suppression sélective
du tas est sans allocation ni copie de captures, en O(n), et conserve les priorités et numéros
d'ordre des survivants. Les requêtes déjà annulées par leur handle sont comptées une seule fois
lors de leur retrait effectif.

Le second rejeu (`build/engine-cancellation-resurrection-before.log`) montre qu'une invalidation
postérieure à `cancel(agent)` ou `cancelAll()` réactivait les destinations conservées et relançait
l'agent. L'annulation vide désormais sa file de destinations ; l'invalidation ne prépare pas de
replan pour une file vide. La route historique reste disponible pour le diagnostic, mais ne porte
plus d'intention de mouvement. Les tests couvrent plusieurs destinations, annulation individuelle
et globale, absence de replan, et redémarrage explicite. Le cas C/Java appelle le même kernel, sans
recréer une politique de suivi dans le binding. Ces corrections ferment les deux défauts reproduits,
pas le remplacement transactionnel d'une navigation active ni le budget global.

Validation de `engine-cancellation` : 72/72 tests natifs Linux complets, 62/62 minimaux,
cinq tests ciblés MSVC, Java/FFM Linux et Windows (incluant la non-résurrection et le redémarrage
explicite), sept scénarios d'intégration Minecraft. Format C++/Java, Clang sur les cinq unités
modifiées et documentation publique passent. Valgrind termine sans erreur ni fuite sur le
scheduler (261 allocations/libérations) et la publication asynchrone/Ground (3 645). Les deux
échecs avant correction et les validations sont conservés dans `build/engine-cancellation-*`.
Aucun gain CPU chiffré ni essai visuel en jeu n'est revendiqué.

Validation de `scheduler-budget` : 72/72 tests natifs Linux complets, 62/62 minimaux et six tests ciblés MSVC.
Java/FFM passe sous Windows et Linux, ainsi que les sept scénarios d'intégration native Minecraft
(pas d'essai visuel en jeu). Clang ciblé, format et documentation publique passent. Valgrind ne
trouve aucune erreur ni fuite dans le nouveau test (234 allocations/libérations), ni dans les
régressions de publication (14 pannes d'agents et 352 pannes régions/LOD). Preuves dans
`build/scheduler-budget-*`. Aucun gain de performance chiffré n'est revendiqué.

**Non-résurrection — `generation-retirement` :** le retour Service à 1 après saturation est
supprimé. Service et `SlotRegistry` partagent désormais `retireSlotGeneration`, primitive privée
de Foundation sans dépendance entre Runtime et Registry. Pour `0 < g < UINT32_MAX`, le retrait
donne `g + 1` ; au maximum il donne zéro, état absorbant non réutilisable. Le Service exclut ces
slots de sa recherche ; erase, clear et abandon des batches retirent les générations avec la
même règle. Le dernier identifiant représentable reste utilisable une fois, sans être confondu
avec un slot épuisé. Aucun champ, allocation, verrou ou changement de layout C/Java n'est ajouté.
Les tests vérifient directement les deux dernières générations et les retraits répétés de zéro,
en plus des scénarios intégrés de suppression, clear, abandon et réutilisation sous panne. Ils
ne prétendent pas exécuter quatre milliards de cycles Service. Validation : 71/71 tests Linux
complets, 61/61 minimaux, cinq tests ciblés Windows, suite Java/FFM Windows et sept scénarios
Minecraft. Format, Clang ciblé et contrôle des frontières passent. Le test de publication et ses
14 pannes scalaires d'agents / 352 pannes régions-LOD passent sous Valgrind sans erreur ni fuite
(`build/generation-retirement-*`). La suite Java Linux n'est pas rejouée pour cette modification
interne sans changement d'ABI ; son dernier passage est celui du lot `service-budget`.
Cette correction ferme le retour de génération Service, pas les allocations imbriquées de PUB-001.

Le lot `surface-scratch` propage le ledger Engine/planner dans le contexte des requêtes et admet
les records, frontier, backtrace, portails et coins temporaires de Surface avant allocation.
Pression, annulation et relance sont testées, ainsi que la remontée du refus provider en C/Java.
Le résultat Path/corridor, le build Surface et les autres providers ne sont pas couverts par
cette extension ; aucun coût de copie du contexte ou de métadonnée d'allocateur n'est inclus.

Le lot `volume-scratch` raccorde les records/frontières A*, Theta*, Lazy Theta* et A* cinématique,
la recherche hiérarchique et les chaînes de reconstruction au même ledger, avant allocation.
La ressource privée vit jusqu'à la fin de la requête, y compris son éventuel repli hors hiérarchie ;
aucun Path retourné ne lui emprunte de stockage. Restent explicitement hors couverture les requêtes
World `closestFree`/`freeNeighbours`, caches de clearance, le post-processing et les payloads retournés.
Ce lot ne ferme donc pas l'admission de toute la chaîne SVO ni le plafond mémoire transversal.

Le lot `world-query-stack` retire ensuite le tableau dynamique de `freeNeighbours` : l'appelant
fournit 26 emplacements réutilisables (borne géométrique du voisinage 3x3x3 sans son centre).
Le chemin fréquent `closestFree` déjà libre n'alloue plus sa file/son ensemble de recherche.
Ces résultats temporaires n'ont donc plus de charge heap à admettre. La projection d'un point
bloqué, les caches de clearance à rayon positif et les autres charges World restent à traiter.

Le lot `projection-scratch` raccorde ensuite la file BFS et l'ensemble visité de `closestFree`
au ledger de la requête, y compris les projections d'entrée de volume du planner coordonné.
Le port World emprunte une ressource PMR standard, sans dépendance inverse vers Planning.
Les allocations se font hors verrou Volume sur une génération retenue ; une mutation pendant
la projection des extrémités fait refuser la requête comme périmée. Les tables/index de suivi
du trajet coordonné sont également admis. Restent : clearance, graphe temporaire de sélection
des volumes, résultats/batches retournés, post-processing et copies provoquées par les mutations
concurrentes. Ce lot ne constitue pas un plafond de mémoire totale du processus.

Le lot `transition-revision` ajoute une provenance par enregistrement de link, distincte des
providers. Les départs restants du MotionPlan sont contrôlés avant déplacement ; la préparation
vérifie aussi les versions avant publication. Le contrôle utilise l'ordre d'exécution, pas la
proximité des points. Une action déjà engagée garde son contrat jusqu'à l'atterrissage validé.
Les révisions de travail sont restaurées avec les données en cas de rollback ; les compteurs ne
recyclent pas les tokens abandonnés. Les changements hors route ne périment pas ses links.
Cette fermeture ne certifie pas la collision balistique et ne résout pas le budget global :
chaque enregistrement/orientation/départ conserve un entier de provenance supplémentaire.

<a id="surf-001"></a>

## SURF-001 — Corps et MotionPlan Surface non certifiés

Statut : ouvert. Surface reconstruit un chemin intrinsèque sur les triangles, mais refuse un
rayon de requête positif et ne fournit pas `captureMotionConstraint`. Un trajet discret et ses
corridors ne prouvent donc ni le dégagement d'un corps sur murs/plafonds, ni la validité du
look-ahead à travers un pli. Le lot `surface-scratch` traite seulement son admission temporaire.

Avant fermeture : préciser si la position représente le contact d'un corps attaché ou un point
dont le jeu possède toute la collision ; implémenter le dégagement adapté, un oracle retenu
compatible avec les révisions et le suivi des changements de normale ; tester plis concaves/
convexes, bords, trous, étages voisins, gabarits positifs et passage Engine/C/Java. Ne pas annoncer
`certifiedProvider` pour Surface en conservant implicitement la sémantique d'un point sans corps.

<a id="reg-002"></a>

## REG-002 — Variabilité du chronométrage sur la machine WSL — ouverte

Publication des rapports corrigée le 22 septembre : un lecteur Windows pouvait
faire échouer le remplacement atomique du JSON. La reprise bornée ne concerne
que ce renommage ; 48 tests du framework passent, dont un vrai verrou Win32,
un refus persistant et les mutations historiques. Aucun seuil ni verdict de
benchmark ne change. Cette correction ne ferme pas la dette d'horloge.
[Échec conservé et preuve](test/benchmarks/reports/report-publication-20260922/README.md).


Défaut d’isolation CTest corrigé le 21 septembre : les 21 contrats temporels
excluent maintenant les autres tests de la même invocation. Garde rouge/vert,
63 chevauchements avant, zéro après ; Windows 173/173, streaming 203,375 ms
pour un plafond de 320 ms. Binaire identique, aucun seuil modifié. Le framework
contrôlé reste stable sur 26 mesures. Cela ne résout pas la cause système des
anciens refus ni la divergence d’horloge ; garder les campagnes externes séparées.
[Preuves](test/benchmarks/reports/benchmark-isolation-20260921/README.md).


Lot du 21 septembre : Windows 171/172, streaming 369,384 ms > 320 ms
pendant des campagnes simultanées. Une seule campagne isolée du même binaire
(8 paires, contrôles, 26 mesures) reste sous 252,845 ms, médianes 208–209 ms.
Cela suggère une influence de charge, sans établir sa cause ni annuler le refus.
WSL a également refusé le démarrage avec HCS_E_CONNECTION_TIMEOUT ; après arrêt
autorisé d'Ubuntu, Linux ciblé 5/5 et Java passent. Les refus globaux précédents
et la recherche d'une référence temporelle fiable restent ouverts.
[Preuves](test/benchmarks/reports/postprocess-api-20260921/README.md).


Le 21 septembre, la campagne du port spatial conserve 137/140 tests Linux :
`query-scheduler` reste dans `clock_nanosleep` (attente prévue 10 ms) puis échoue
sur ses compteurs après 211,18 s ; le lanceur headless expire et la campagne
Python est arrêtée après capture de pile, son enfant natif étant déjà terminé.
Windows 164/164, minimal 103/103 et Java Windows/Linux passent. Les piles montrent
une anomalie d'attente, sans en établir la cause système. Aucune relance jusqu'au
vert ni modification de seuil : [preuves](test/benchmarks/reports/spatial-api-20260921/README.md).


Lot port du 15 septembre : la campagne `native-all` contre `5681d243` s'arrête sur
streaming à 341,228 ms (plafond 320). Le diagnostic complémentaire conserve huit
paires avec contrôles : médianes de requête 290,323 → 297,939 ms, maximum candidat
359,790 ms et pic de l'ancienne version à 380,626 ms. Les 21 comparaisons de durée
de processus et les métriques fonctionnelles/ressources passent ; cela ne remplace
pas le refus du timer interne ni la comparaison des routes modifiées par la
réparation des arrondis. [Preuves](test/benchmarks/reports/port-navigation-20260915/README.md).

Dernier diagnostic : 26 exécutions du binaire streaming inchangé reproduisent
328,227 ms pour 320 ms, malgré des médianes et contrôles relatifs conformes.
Le calibrateur vérifie désormais aussi un timer interne sélectionné, chauffe
comprise ; 42 tests passent sur Windows/WSL. Une sonde distincte de 26 exécutions
mesure le CPU du thread de requête et retrouve les compteurs fonctionnels, mais
annonce jusqu'à 440,673 ms CPU pour 403,966 ms écoulées : ces horloges ne permettent
pas de déduire une durée d'attente par soustraction sur cette machine.

Le diagnostic indépendant reproduit cette divergence : OpenSSL mesure environ
3 274 ms CPU pour 3 004 ms écoulées dans WSL. Des marqueurs excluant le démarrage
de WSL donnent 3 274,294 ms côté Windows contre 3 004,400 ms Linux ; une attente
sans calcul donne 3 284,782 contre 3 013,001 ms. L'écart d'environ 9 % est observable
hors du moteur, avec une incertitude liée aux pipes. Horloge active :
`hyperv_clocksource_tsc_page`, WSL 2.6.3.0 ARM64. L'origine précise dans la chaîne
d'horloges et son lien éventuel avec les pics restent non établis.

Prochaine action : établir une horloge de référence fiable avant de conclure
sur les causes ou les performances. Aucun facteur de correction ni changement
de plafond/source d'horloge n'est appliqué. Les travaux fonctionnels du corpus
peuvent avancer indépendamment ; aucune calibration refusée n'est reclassée.
[Mesures, expériences et rejeu](test/benchmarks/reports/stream-diagnostic-20260914/README.md).

Le dernier lot ajoute les contrôles partagés aux temps internes des catalogues.
Les 20 scénarios passent sur 52 exécutions, et les 36 tests du framework passent
sous Windows/WSL. `bounded-wall-pressure-64` mesure 49,014 / 49,474 / 50,946 ms
(référence/candidat/contrôle). La campagne globale reste refusée : après 87 tests
par version, le contrat streaming mesure 343,478 ms pour 320 ms, sur le même
exécutable que le lot d'estimations. Le rejeu séparé des catalogues ne l'annule pas.
Prochaine action : caractériser la variation du temps interne streaming et de
l'environnement, sans changer les plafonds ni relancer jusqu'au vert. L'origine
système précise reste inconnue. [Protocole, preuves et image](test/benchmarks/reports/catalog-controls-20260914/README.md).

Le 14 septembre, la campagne Ground passe ses tests, ses 21 benchmarks contrôlés
et le streaming, puis échoue sur `bounded-wall-pressure-64` du catalogue stress :
médianes 51,1809715 / 59,6264025 ms, maximum autorisé 56,29906865 ms. Les exécutables
avant/après ont le même SHA-256, `f364301c11d52bcbb5eece744ff1453f981cce4d6e93e252fb00bd185189fc5a`.
Les 20 scénarios gardent leurs résultats fonctionnels ; aucune différence de
programme ne peut expliquer cet écart de mesure. Le résultat reste bloquant et
la cause système précise non établie. Prochaine action : caractériser ce cas et
les mesures internes des extensions, que les contrôles de durées de processus
des 21 benchmarks ne couvraient pas dans ce lot. [Preuves conservées](test/benchmarks/reports/ground-estimates-20260914/README.md).

Le lot Morton produit un refus `world-state` avec deux exécutables de SHA-256
identique : médianes 42,3013 / 48,0161 ms, limite 47,3013 ms. Le contrôle reste
bloquant et les seuils ne sont pas assouplis. Trois séries indépendantes à binaire
identique, depuis les chemins Windows et Linux, passent ensuite ; l'origine
système précise de la variation n'est pas établie.

Conserver les échecs et les contrôles, caractériser le bruit sur les machines de
référence et distinguer une régression du programme d'une mesure instable. Ne pas
relancer jusqu'à obtenir une série favorable ni convertir automatiquement un
échec de chronométrage en succès sur la seule identité du fichier exécutable.
[Échec, diagnostic et campagne de confirmation](test/benchmarks/reports/morton-lut/README.md).

Le framework dispose désormais d'un contrôle borné de la référence autour de
chaque mesure du candidat et d'une commande de calibration sur l'inventaire natif.
Une incohérence des médianes de référence produit `inconclusive`, toujours
bloquant ; aucun échantillon n'est retiré et aucun seuil n'est relevé. La
calibration conserve tous les dépassements sans relance automatique.
Ce contrôle des durées de processus ne détermine pas la cause système et ne
remplace pas la caractérisation des machines ni les mesures internes aux
extensions streaming/catalogues. L'entrée reste ouverte sur ces limites.
[Protocole et portée](tools/test/NATIVE_REGRESSION.md#reference-controls-and-machine-calibration).
[Calibration, campagnes et arrêts conservés](test/benchmarks/reports/timing-controls/README.md).

<a id="sem-001"></a>

## SEM-001 — Sémantique de navigation fermée et imposée par le kernel

- **Statut : ouverte**, constat vérifié le 5 septembre 2026.
- **Priorité : haute** pour l'extensibilité du framework ; pas une preuve de bug de pathfinding.
- **Périmètre :** catégories des zones, métadonnées, filtrage sémantique et exposition publique.

### Preuves dans le code

- [`navigation_semantic.h`](native/include/beyond_the_stars/planning/semantic/navigation_semantic.h)
  définit `NavSemantic` comme un enum fermé (`door`, `stairs`, `water`, `road`, `air`, `vent`,
  `cover`, `danger`, `restricted`). `NavAreaMetadata` porte une seule catégorie.
- [`navigation_semantic.cpp`](native/src/planning/semantic/navigation_semantic.cpp) limite
  explicitement `NavAreaMetadata::valid()` aux valeurs allant jusqu'à `NavSemantic::restricted`.
  Une catégorie propre à un intégrateur n'est donc pas admise par ce contrat.
- `semanticBit()` et `NavigationSemanticPolicySettings::allowedSemanticsMask` encodent les
  catégories dans un masque public de 32 bits.
- Le vocabulaire mélange des objets (`door`), des milieux (`water`) et des propriétés (`danger`).
  Une zone pouvant être à la fois aquatique et dangereuse, une catégorie unique ne représente
  pas directement cette composition. `userData` ne fournit pas un contrat sémantique typé.

### Direction retenue, à implémenter et valider

Le kernel doit manipuler des identifiants sémantiques typés et extensibles fournis par
l'intégrateur. Les noms prédéfinis peuvent rester des constantes facultatives, mais ne doivent
pas définir la liste exhaustive des catégories acceptées. Séparer les étiquettes descriptives,
les restrictions, les coûts et les actions ; préciser les règles de composition et de priorité.

Le stockage interne peut rester compact. Un masque optimisé ou un index local ne doit cependant
pas imposer sa capacité ou son numérotage aux identités publiques. Ne pas remplacer cet enum par
des chaînes allouées ou un registre recherché à chaque expansion du pathfinder.

### Critères de fermeture

1. Une application définit des catégories sans modifier ni recompiler le kernel.
2. Une zone peut combiner des étiquettes orthogonales, avec une politique de filtrage et de coût
   explicite, déterministe et testée.
3. Identités inconnues, doublons, collisions éventuelles et limites de ressources ont un
   comportement documenté ; aucune dépendance à l'ordre implicite d'un enum public.
4. Les contrats C++ et leur exposition C/Java prévue sont alignés, sans dupliquer la logique
   de résolution dans les bindings.
5. Les tests couvrent les catégories personnalisées, les combinaisons, les zones superposées,
   les priorités, les restrictions et les coûts. Les consommateurs de l'ancien contrat migrent.
6. Temps et mémoire du filtrage sont mesurés avant/après sur les mêmes scénarios ; aucune
   allocation par expansion n'est introduite par cette extensibilité.

**Ne pas clôturer cette entrée sur un renommage, l'ajout de quelques valeurs d'enum ou la seule
création de ce document.**

<a id="edit-001"></a>

## EDIT-001 — Éditeur natif de terrain et navigation

Sauvegarde Windows, 18 septembre : refus intermittent de remplacement observé
sur `permission-roundtrip.json` dans `editor-domains`. Diagnostic enrichi avec
chemins et code Win32 ; rejeu ciblé passé, cause initiale non établie et aucun
retry ajouté. [Preuves](test/benchmarks/reports/scene-save-diagnostic-20260918/README.md).

**Lot du 15 septembre :** les deux rapports du port sont reproduits et corrigés
pour leur plafonnement de vitesse, leur diagnostic de budget et l'arrondi d'un
point de surface. Les 16 parcours natifs/éditeur passent ; la limite initiale de
512 points reste un refus explicite. Le mur ARM64 passe désormais. L'import/build
possède un job isolé et un résultat associé à sa révision ; le runner headless est
le même modèle que l'interface, avec des conditions d'arrêt partagées. La parité
est vérifiée sur 24 cartes, dont 19 arrivent sans échec. [Preuves](test/benchmarks/reports/port-navigation-20260915/README.md).

**Lot fluidité du 15 septembre :** les cinq refus initiaux sont corrigés :
24/24 cartes et 24 variantes (sens et terrain modifié) passent sur Windows/Linux
ARM64. Le contrôleur évite le double filtrage et le freinage de chaque cible mobile ;
les réparations des courbes se propagent dans les deux sens. Le gabarit réel est
vérifié dès la préparation Ground, avec le budget de marche autorisé. Les contacts
rasants sont résolus avec une précision Jolt plus stricte, sans agrandir la tolérance.
La ville passe de 43,18 à 25,68 s. Une politique JSON refuse les régressions de
durée, de vitesse et les longues phases au ralenti. [Preuves](test/benchmarks/reports/map-fluidity-20260915/README.md).

**Vol par agent et Chronologie, 15 septembre :** le profil `domains` porte
l'autorisation ; `flight()` C++/Java ajoute Volume, avec les mêmes IDs dans le C ABI.
Le programme éditeur choisit Ground ou Volume sans donner de droits aux voisins.
Les deux supports peuvent cohabiter ; les anciennes scènes sont migrées au schéma 3.
Quatre croisements mixtes, les 24 cartes et leurs 24 variantes passent sous
Windows/Linux. Le refus avant/après et les clics/captures ImGui sont vérifiés sur
Windows ; les permissions traversent Java/FFM sous Linux. La Chronologie
regroupe commandes, bilan et mesures. Décollage/atterrissage automatique reste ouvert.
[Preuves et limites de l'audit](test/benchmarks/reports/agent-flight-20260915/README.md).

**Saut corrigé le 16 septembre :** génération et extraction partagent la même
enveloppe physique stricte. Le lien projeté de 4,17 m pour une capacité de 4 m
est éliminé avant sélection ; une alternative de 3,71 m atteint l'arrivée dans
les deux sens. Les capacités des agents restent indépendantes. Windows passe
135/135, avec les anciens contrôles boîte/capsule et mur ; la reprise Linux
reste bloquée par WSL. [Preuves](test/benchmarks/reports/jump-range-20260916/README.md).
**Prochaines corrections :**
Le coût du port vient majoritairement du maillage détaillé, construit deux fois ;
le job évite le blocage de l'interface mais ne supprime pas ces calculs. Copie de
gros documents, annulation, physique des contacts et confort global restent à traiter.

Lanceurs : 9 contrôles réels passent sous PowerShell 5.1/7 et WSLg, avec captures et erreurs attendues. La panne nulle signalée reste non reproduite ; la dépendance à la propriété .NET est retirée et les erreurs indiquent leur ligne. [Preuves et limites](test/benchmarks/reports/editor-launcher-hosts-20260915/README.md).

Lot du 14 septembre : C++20, Dear ImGui docking et Sokol épinglés en interne.
Deux vues 3D indépendantes, terrain généré/sculpté, ajout de solides et annulation,
imports OBJ/scénarios et rapports JSON, paramètres start/end, calques
expliqués, runner natif multi-acteurs et mesures. Contrats Windows ARM64 et Linux
ARM64 avec le corpus Recast dungeon et un fixture produit par le codec Java réel.
Voir [usage et limites](tools/editor/README.md) et [audit outils](tools/editor/TOOL_AUDIT.md).

Second lot : onglets complets, huit objets paramétriques, poignées ImGuizmo,
sélection, transformation, duplication, suppression, undo/redo et sauvegarde schema 2.
Les régions utilisent les IDs Recast retenus, filtrables dans la vue. Les rampes et
escaliers sont parcourus dans les deux sens par les contrats natifs ; les échelles
restent géométriques. 90/90 contrats Linux et captures GPU Windows/Linux.
[Preuves](test/benchmarks/reports/editor-objects-20260914/README.md).
Troisième lot : agents plaçables et menu contextuel, corps capsule/boîte raccordés
aux formes natives ORCA, six programmes, points éditables, pauses/cycles et persistance.
Les six modes passent 6 000 pas chacun, avec répétition infinie, arrêt sur cible
inaccessible et croisement mixte séparés ; les deux corps parcourent Volume dans les
deux sens. Popups de propriétés, placement terrain, glissement direct et peinture
continue avec undo groupé ; anciens inspecteurs retirés. Neuf captures GPU par plateforme ;
[preuves et périmètre](test/benchmarks/reports/editor-agents-20260914/README.md).
Le défaut d'arête révélé par une boucle est corrigé dans un commit STREAM-001
distinct, avec [régression rouge/verte](test/benchmarks/reports/ground-shared-edge-20260914/README.md) ;
cela ne requalifie pas les 2 110 refus historiques de l'audit strict.

Interactions suivantes : scène initiale plate vide, pose de départ éditable même
après simulation, onglet Navigation en lecture seule pour les agents. Un contrat
d'événements ImGui reproduit le clic/glissement et conserve son résultat rouge/vert.
Importer/Enregistrer utilisent portable-file-dialogs épinglé, avec chemins UTF-8 ;
rotation ±90° et pas réglable. [Preuves](test/benchmarks/reports/editor-interactions-20260914/README.md).
Le scan Windows garde un diagnostic d'analyseur dans la copie tierce PFD (`std::async`),
absent du scan Linux ; aucune règle n'est désactivée. Les dialogues OS restent à
exercer manuellement et macOS n'est pas encore validé.

Le remplissage des régions omettait les sommets détaillés : une bosse de 3 m
restait recouverte par 14 triangles plats à 0,2 m. La régression retient maintenant
76 triangles atteignant 3,2 m après rasterisation, deux sens de route et annulation.
Les corridors sont remplis en transparence, leur triangulation reste disponible en
debug ; trois vues prédéfinies et des calques groupés réduisent la surcharge.
Les chemins Unicode JSON/OBJ sont également exercés avec les vrais imports.
[Preuves du rendu et régressions](test/benchmarks/reports/editor-regions-20260914/README.md).

Rapports : verdicts distincts arrivée/collision/physique non simulée, balayages
Jolt sur triangles source et corps capsule/boîte, premier échec retenu et JSON
autonome réimportable. La colline de 3 m révèle une collision corporelle au pas 329
alors que le chemin est accepté. Chronologie bornée, poses/routes historiques
partagées, sans rembobiner le contrôleur vivant. Droits marche/saut/chute et limites
par agent ; bake partagé par configuration, refus d'une reprojection sous une
rampe interdite. [Preuves, commandes et limites](test/benchmarks/reports/editor-reports-20260914/README.md).
Le filtre final de droits peut refuser un chemin choisi sans explorer toutes les
alternatives. Le lot suivant raccorde les arcs balistiques et les passages guidés
d'escalade/échelle via `NavigationService`, avec droits et paramètres individuels,
contrôle du corps avant admission puis avant chaque frame d'action. Les accès
d'objet suivent ses transformations. Les départs de chute obstrués restent refusés.
[Validation et captures](test/benchmarks/reports/editor-actions-20260914/README.md).

Reste : streaming/chunks et hiérarchie complète, dynamique Jolt, support/prises
physiques et dégagement des départs de chute, inspection temporelle des télémétries et obstacles mobiles ;
Rerun et son lanceur sont retirés à la demande de l'utilisateur. Restent packaging et exécution macOS, caméra/picking sur
très grands mondes, annulation des jobs et coût de copie des scènes. Import et build
sont déjà asynchrones via `SceneJob` depuis le lot port du 15 septembre. ORCA peut bloquer deux acteurs symétriques :
le test retient le blocage et la séparation, sans valider une arrivée inexistante.
Le runner refuse un pas sortant du support, ce qui ne constitue pas une certification
physique du corps entier. Les tests moteur et rapports restent indispensables.

Retrait Rerun : seize suites éditeur/laboratoire passent, les douze exports
JSON/NDJSON sont vérifiés et les lanceurs PowerShell/Bash de l'éditeur existant
sont exercés. [Preuves et limites du lot](test/benchmarks/reports/rerun-removal-20260914/README.md).

Admission initiale : les corps en chevauchement détectés par Jolt ne peuvent
plus lancer le premier pas, même sans pause automatique. Diagnostic explicite,
reset, undo, gabarits, plafonds et paires d'agents vérifiés Windows/Linux ;
[preuves](test/benchmarks/reports/editor-start-20260914/README.md).
Le JSON utilisateur est maintenant retenu et rejoué : son échec à 10,82 s est
une sortie de support, pas une collision Jolt. Le défaut principal est dans le
suivi natif ; l'éditeur ajoute deux incohérences corrigées (accélération observée
omise et intégration centre/pieds). Les huit rejeux du mur couvrent natif seul /
éditeur, original / édition, aller / retour ; les contrôles indépendants restent
actifs. [Preuves](test/benchmarks/reports/editor-wall-20260914/README.md).
Prochaine action : les autres parcours physiques et le confort global, sans
confondre refus initial et placement automatique garanti hors des solides.

Le contrôle ARM64 du 15 septembre conserve trois échecs Windows/Linux dans les
sources de navigation inchangées : séparation boîte/capsule, admission du second
agent de saut et commande native du mur au pas 1865. Le test original de
`4a2111a6`, recompilé contre le modèle inchangé, reproduit le chevauchement.
Les résultats x64 précédents ne couvrent donc pas cette plateforme. Ne pas
cocher la validation globale ; [preuves](test/benchmarks/reports/minecraft-removal-20260915/README.md).

Lanceur Windows : absence de CMake global reproduite dans PowerShell 5.1, puis
corrigée par découverte du cache et des outils locaux. Lancement depuis
`tools/editor`, sans build et avec build neuf ARM64 dans un chemin contenant
des espaces validés. [Preuves](test/benchmarks/reports/editor-launcher-20260915/README.md).

Lot ARCH-001 du 21 septembre : le service d’accessibilité refuse les succès partiels et son échantillonneur progresse indépendamment de la précision float des positions. Windows 167/167 ; [preuves](test/benchmarks/reports/reachability-fix-20260921/README.md). Le port C/Java est livré en ABI 1.62, avec [preuves](test/benchmarks/reports/reachability-api-20260921/README.md).

Projection du tracker bornée avant conversion, quota de un sans division par zéro ; Windows 169/169 et benchmark historique inchangé. [Preuves ARCH-001](test/benchmarks/reports/tracker-projection-20260921/README.md).


## ARCH-001 — Consommateurs de la coordination

Priorité transversale du 30 septembre : [plan de refonte](docs/architecture_refactor.md).
La façade Java `NativeMemory` est retirée : conversions par propriétaire,
framework mémoire sans dépendance métier et gardes négatifs validés.
[Preuves](test/benchmarks/reports/java-codec-boundaries-20260930/README.md).
Les autres adaptateurs ont leurs packages propriétaires et un graphe de dépendances
contrôlé. Le dispatch possède 46 adaptateurs propriétaires et un contexte partagé,
sans copie de signatures ni d'algorithmes. Le premier kernel natif est isolé et
validé en complet/minimal, identifiants et file prioritaire inclus ; restent le
contrôle d'exécution métier, Studio et la revue de couverture de chaque fonctionnalité.
Le polling technique est maintenant isolé, sans modifier les champs/ownership de
`QueryControl`, avec validation native et Java ; [preuves](test/benchmarks/reports/kernel-execution-20260930/README.md).
Studio a depuis ses contrats d’acteurs, vues, captures temporelles et verdicts ;
l’écriture atomique est un service technique indépendant. Les codecs de scène
sont composés en étapes et l’édition compile sans simulation/Jolt ; les autres
responsabilités Studio et du Runner restent en revue.
La géométrie des corps/objets est désormais partagée hors scène : le test autonome
d’acteurs échouait au lien avant cette extraction, puis passe avec les anciens
contrats et consommateurs ; [preuves](test/benchmarks/reports/studio-geometry-20260930/README.md).
[Contrats kernel et réentrance](test/benchmarks/reports/kernel-scheduling-20260930/README.md).

Le framework FFI de transport est extrait et validé sans dépendance de ses
headers vers Engine ou les handles métier : erreurs/exceptions, contrôle de
préfixe, copie et ownership. Le traducteur d'exceptions backend est isolé dans
l'implémentation. Le header central est supprimé ; ses 24 handles et conversions
ont des headers propriétaires. Version/dispatch et transport générique sont
protégés contre les dépendances métier par CMake.
[Preuves](test/benchmarks/reports/ffi-handles-20260929/README.md).

Organisation du 29 septembre : les 101 fichiers FFI sont classés par responsabilité,
avec mécanismes partagés sous `ffi/framework` et garde CMake anti-retour à plat.
Le [guide des frameworks](docs/frameworks.md) référence aussi les services natifs,
Java et Studio. Les corps de code déplacés sont identiques après adaptation des
includes ; ce rangement ne prouve pas un découplage des dépendances.
Le constat initial comptait 70 fichiers Java à plat, 67 sources Studio et des
primitives natives dispersées. Java et les premières fondations sont depuis
migrés ; Studio reste en cours. Aucun pourcentage global de conformité
n'est établi : il manque un inventaire exhaustif des contrats et de leurs preuves.
[Validation de la migration](test/benchmarks/reports/ffi-packages-20260929/README.md).

Extension du périmètre au 29 septembre : le [mandat permanent](CODE_REVIEW.md)
impose une revue et des corrections architecturales de tous les modules, en
commençant par les lots actifs. Chaque implémentation de comportement satisfait
un contrat d'interface ; SRP, souspackages, fondations partagées et duplication
sont contrôlés. Prochaine action : inventaire sourcé et corrections par tranche,
avec gardes de dépendances et non-régression. La rédaction du mandat ne ferme
aucune anomalie ni ne certifie la conformité de l'existant.

La demande du 23 septembre étend aussi l'audit aux catalogues d'algorithmes.
Steering, courbes, optimiseurs et sélection de recherche ont des unités séparées
avec dispatch immuable commun ; Java conserve les IDs et appelle le natif.
Restent les extractions identifiées des partitions
Ground et unités des modèles physiques. Les générateurs d'objets et de programmes
Studio sont extraits ; preuves A5/A6 dans la revue d'architecture.
Voir [contrats, extension et inventaire](docs/algorithm_strategies.md). Ne pas
clore cet axe sur la seule suppression de `switch` : budgets, validation et
algorithmes réellement partagés doivent rester communs.
Le lot passe 176 contrats natifs, Java, 21 contrats de benchmark et les 22 unités
Clang-tidy modifiées. Le contrôle temporel référence `snapshot-cow` reste
inconclusif ; [preuves](test/benchmarks/reports/algorithm-strategies-20260923/README.md).

Réouvert le 22 septembre 2026 pour les nouvelles fonctionnalités de PLAN-001.
La clôture précédente conserve son périmètre et ses preuves. Les services autonomes
de congestion et réservations ont leurs contrats C++/C/Java et configurations
chaînées. La collecte des observations est désormais raccordée aux agents Engine
et Studio, avec contrôles, persistance, rapports et calque Trafic dans Studio.
Le contrôle des commandes ordinaires Engine est exposé en C++/C/Java (ABI 1.79).

Restent : horaires physiquement réalisables et récupération coordonnée, suivi
des réservations et consommateurs des autres services dans Studio, avec contrôles,
persistance, rapports et visualisation. Réutiliser les services natifs et vérifier le
même comportement dans le GUI et le headless avant clôture. Ne pas présenter les
réservations de segments sphériques comme un certificat de suivi physique.
Voir [contrats](docs/navigation_coordination.md) et
[preuves du service autonome](test/benchmarks/reports/coordination-20260922/README.md).

Lot observation SDK du 23 septembre : `noLocomotion()` expose le suivi sans
commandes ni actions en C++/C/Java, avec récupération après déviation et terrain
modifié. Les contrôles et la persistance de ce mode dans Studio restent absents ;
[contrat](docs/navigation_observation.md). Cette option ne ferme pas les
consommateurs de coordination listés ci-dessus.

## PLAN-001 — Planification avancée et résidence du terrain

28 septembre, ABI 1.115 : composition modèle/action en état complet, CBS des
départs physiques et horaires de formations synchronisés validés. Alternatives
géométriques CBS, virages continus, interruption/récupération des actions, foules
et GPU restent ouverts. [Validation et limites](test/benchmarks/reports/physical-coordination-20260928/README.md).

Ouvert le 21 septembre 2026 à la demande de l'utilisateur. Le scheduler
parallélise des requêtes unitaires ; le lot autonome public C++/C/Java est livré
le 22 septembre. Son intégration aux requêtes groupées Engine et à l'éditeur reste
ouverte. Les batchs spatiaux et estimations de longueur gardent leur propre contrat.
La réparation locale suivie d'une recherche complète n'est pas LPA*/D* Lite.
Le cache de chemins possède budgets, révisions et éviction ; Volume/Surface
possèdent désormais la politique de résidence décrite ci-dessous. Les leases
automatiques de corridors et le cache de build Ground restent ouverts.
La congestion possède maintenant des observations amorties/expirées et une
politique native retenue, de portée provider ou monde. Les réservations continues
et le scheduler atomique de départ différé sont livrés. La collecte automatique,
les horaires cinématiques, leur recalage, le freinage et la reprise avec départs
différés sont raccordés à Engine/Studio (ABI 1.83). Mutations, replans géométriques,
actions et modèles dynamiques restent ouverts sous ARCH-001.
LPA* inverse et les flow fields sont livrés sur le graphe de connectivité commun.
D* Lite à racine mobile est livré le 23 septembre. L'affectation autonome des
cibles de formation peut désormais alimenter `navigateReservations` C++/C/Java
(ABI 1.87) : 40 arrivées physiques et retargeting en mouvement validés, sans
publication partielle. La matrice fine automatique et les durées physiques sont raccordées par
`navigateFormation` (ABI 1.88), avec capacités individuelles et publication atomique.
Son coût mesuré passe de 86–106 s à environ 1,7 s à 16 agents après correction
du coût géométrique any-angle ; il reste à optimiser. Studio et les alternatives
d'affectation sont raccordés (ABI 1.114) ; les formes maintenues en déplacement restent ouvertes ;
le backend GPU n'est pas livré. [Preuves](test/benchmarks/reports/group-navigation-20260924/README.md). CBS est
livré comme service autonome grossier, avec les limites décrites ci-dessous. Theta*/Lazy Theta*,
le funnel et le lissage ne remplacent pas une découpe géométrique dynamique.

Critères : chaque module réutilise snapshots, statuts, budgets et contrats du SDK ;
algorithmes distincts de l'orchestration ; options chaînées C++/Java et ABI C,
contrôles/persistence/rapports de l'éditeur lorsque pertinents. Tests comparatifs,
mutations, directions inverses, corpus externe et benchmarks conservés ; absence
de capacité explicitement signalée. Voir la [checklist](remaining.md#planification-avancee).
Le signalement d'agents rasant les coins, surtout Ground mais également à vérifier
en vol, est traité séparément sous KIN-001 avant ces nouveaux systèmes.

Premier lot résidence livré : Volume ne choisit plus selon l'ordre d'une table
de hachage et un loader refusé ne préconsomme plus le quota des candidats suivants.
Volume et Surface partagent la distance des seuls invokers demandeurs et un départage
par identifiant stable. L'hystérésis reste inchangée. Windows 174/174, 21 benchmarks
isolés, Linux ciblé, Java et clang-tidy des trois unités passent ;
[preuves avant/après](test/benchmarks/reports/residency-admission-20260921/README.md).
Lots complets livrés le 22 septembre : ownership du provider et des politiques,
ordre stable, annulation, échéances, quota des résultats et invalidation du lot
sur changement de génération. La concurrence a révélé un pool de nœuds Ground
partagé : scratch exclusif ou privé désormais admis avant allocation. Windows :
175 tests distincts validés après correction du manifeste C ; Linux ciblé 4/4,
Java complet/minimal et quatre comparatifs de performance passent. Les crashes,
la régression avant correction et le coût mesuré sont conservés ;
[preuves et limites](test/benchmarks/reports/path-batches-20260922/README.md).
Le quota du lot borne le résultat retenu après retour du provider, pas la mémoire
de pointe.

Résidence publique Volume/Surface livrée le 22 septembre : anticipation par vitesse,
pins explicites de terrains/corridors, biais de conservation et de coût de
reconstruction, éviction opt-in et remplacements refusés sans perte des victimes.
C++/ABI 1.69/Java partagent ces règles. Windows : 158/158 contrats fonctionnels et
21/21 benchmarks ; Linux ciblé 10/10 et Java complet/minimal. Le garde du nouvel
initializer neutre et les publications sous refus d'allocation sont corrigés.
[Preuves](test/benchmarks/reports/adaptive-residency-20260922/README.md).
Restent les leases automatiques de corridors, le cache de build Ground, les
consommateurs Engine/éditeur des lots/politiques et les mesures de charge dédiées.
Le [lot de coordination](test/benchmarks/reports/coordination-20260922/README.md)
conserve les refus du budget high-level observés sur `undulating`, reproduits par
la politique hôte existante à densité identique : parité ne signifie pas arrivée.
Traiter ces coûts de recherche et les oscillations de choix de route, puis les
consommateurs des réservations, avant de considérer ce premier point complet.
L'ordre demandé est ensuite incrémental/flow fields, formations/MAPF, GPU après
profilage, puis les autres actions de `remaining.md`.
Les budgets restent des estimations de l'hôte, sans garantie globale sur la mémoire
physique ni nouveau gain revendiqué.

### PLAN-001 — lot incrémental du 22 septembre 2026

Le service autonome LPA* partage son état retenu avec les flow fields, sans
allocation dans la boucle de réparation. C++/ABI 1.72/Java exposent les plafonds,
statuts et générations. Les captures/reconstructions restent grossières ; aucun
trajet physique n'est certifié par ces seuls champs. Les résultats refusés restent
vides et une réparation incomplète se reprend au prochain appel. Références,
rejeux après édition et limites : [preuves](test/benchmarks/reports/incremental-20260922/README.md).
Restent la connexion aux graphes fins, Engine/Studio, contrôles et persistance,
les mesures de charge ; la préparation d'une génération
scanne encore tout le graphe et peut retenir les deux états simultanément.

### PLAN-001 — états coïncidents du 22 septembre 2026

Les liens arrivant exactement au même état provider/position partagent désormais
un état de recherche, sans perdre le lien gagnant. Index compact, budgets inchangés :
144 tests référence, 163 candidat et 21 comparatifs passent ; Java complet/minimal,
clang-tidy et audit des deux fichiers. [Preuves](test/benchmarks/reports/coincident-states-20260922/README.md).
Les 16 refus high-level Recast sont corrigés par le lot du 23 septembre ; restent les
consommateurs Engine/Studio et les autres algorithmes listés dans remaining.md.

### PLAN-001 — CBS autonome du 22 septembre 2026

CBS sur graphe commun, rayons/vitesses individuels, horaires et portails identifiés,
annulation et quotas C++/C/Java. Windows 167/167 contrats, 21 benchmarks historiques,
Java complet/minimal et six unités clang-tidy passent. Les corpus coordonnent
25/40 paires : 13 plafonds atteints et 2 absences d'horaire dans l'horizon restent
visibles. Les 63 comparaisons avec une recherche en espace joint et les anciens
cas réussis empêchent de confondre refus et arrivée. [Preuves](test/benchmarks/reports/mapf-20260922/README.md).
Restent les chemins physiques, capacités de portail par agent, consommateurs
Engine/Studio, admission mémoire en octets, formations et mesures de charge.
Le statut `success` ne certifie que la séparation des horaires grossiers fournis.

### PLAN-001 — affectation des formations, 22 septembre 2026

Le service autonome hongrois rectangulaire fournit six motifs, une matrice de
coûts optionnelle, les capacités des emplacements et une pénalité de changement.
C++/C ABI 1.74/Java, 171 contrats natifs, 21 benchmarks et Java complet/minimal
passent ; [preuves](test/benchmarks/reports/formation-20260922/README.md).
Restent ouverts : largeur déduite du terrain, chemins fins et mouvement du groupe,
Engine/Studio, admission globale en octets et mesures de charge. Les refus
congestion/CBS antérieurs restent conservés.

### PLAN-001 — contraintes CBS équivalentes, 22 septembre 2026

Dédupliquer les ensembles de contraintes ordonnés évite de consommer le plafond
avec des branches équivalentes. Cinq anciens refus Recast passent : 30 solutions,
8 plafonds et 2 absences de solution dans l’horizon, sans relever les quotas.
Les nouveaux cas réussis sont des obligations de régression et l’ancienne
version échoue avec ces obligations. L’index retient les contraintes rencontrées
pendant la requête et reste borné par le plafond des nœuds CBS ; la mémoire
transversale en octets demeure ouverte. [Preuves](test/benchmarks/reports/cbs-dedup-20260922/README.md).

### PLAN-001 / ARCH-001 — congestion Engine, 23 septembre 2026

Une source WORLD initialisée peut être attachée en C++/C/Java. La capture commune
aux demandes synchrones, asynchrones et recalculs compose la politique hôte sans
la réinjecter dans les réglages des demandes suivantes. L’expiration restaure
les optimisations ordinaires au lieu de conserver une politique vide. La durée
de vie native est indépendante du handle C/Java ; une attache refusée conserve
l’ancienne source. Replays Ground monolithique/streaming du corpus édité et inversé
comparés à une politique hôte indépendante ; les refus historiques sont conservés.

Restent : collecte de densité depuis les corps, replans déclenchés par congestion,
mutualisation des captures inchangées, arbitrage/hystérésis de choix de route,
horaires physiques des réservations et contrôles/persistance/rapports Studio.
Le stamp et l’horloge restent fournis par l’hôte. Une route weighted validée ne
prouve ni absence de bouchon ni respect d’un horaire. [Preuves](test/benchmarks/reports/engine-congestion-20260923/README.md).

### PLAN-001 / ARCH-001 — D* Lite et CBS, 23 septembre 2026

D* Lite à source mobile partage désormais le solveur retenu avec LPA* inverse,
avec sélection chaînée C++/C ABI 1.77/Java. Les deux algorithmes passent les
comparaisons de coût, racines mobiles, éditions et champs complets. Le gain de
40 contre 781 expansions sur la grille ciblée ne se généralise pas aux replays
Recast : leurs champs complets coûtent davantage avec D* Lite. La capture
O(V + E), les adaptateurs fins et Engine/Studio restent ouverts.

CBS atteint 37/40 horaires Recast aux plafonds inchangés grâce au découpage
disjoint, au bypass et aux contraintes de but. Sept anciens plafonds sont
résolus ; dungeon initial cas 11 dépasse encore 512 nœuds, deux autres cas
restent sans chemin dans l'horizon de 32 ticks. Les 72 comparaisons avec l'oracle
joint à deux/trois agents passent. Les captures de congestion inchangées sont
réutilisées sans cycle de propriétaires ; cela n'active pas le cache de chemins
Engine. Les 16 refus sous congestion sont corrigés dans les [preuves](test/benchmarks/reports/congestion-recovery-20260923/README.md) du lot suivant.

Les contrôles, limites et essais négatifs sont conservés dans les
[preuves du lot](test/benchmarks/reports/coordination-completion-20260923/README.md).

### PLAN-001 — fusion des paires CBS, 23 septembre 2026

Le dernier plafond du corpus Recast est résolu sans augmenter les limites :
38/40 horaires, avec deux `NO_PATH` après édition dans l'horizon configuré.
Après huit conflits, un job de deux agents redémarre en recherche jointe exacte ;
les quotas de travail restent cumulés et aucun échec ne publie de route partielle.
5 193 comparaisons avec l'oracle indépendant couvrent toutes les paires de
positions distinctes sur la grille 3×3 et neuf problèmes à trois agents.
Les vitesses différentes, les impasses et les quotas après fusion sont testés.
Voir les [preuves du lot](test/benchmarks/reports/mapf-pair-merge-20260923/README.md).
Cette optimisation ne livre ni la fusion de sous-groupes de plus grands jobs,
ni les adaptateurs fins/capacités/exécution Engine/Studio. Les 16 refus sous
congestion sont corrigés dans le lot suivant ; PLAN-001 reste partiel.

### PLAN-001 — récupération des refus sous congestion, 23 septembre 2026

Les mêmes 96 demandes Recast passent de 80 à 96 chemins complets sous congestion,
avec 1 024 expansions high-level et les budgets locaux inchangés. Les deux sens,
les terrains modifiés, le mode marche et les liens sont couverts. Aucun des 80
anciens succès ne coûte davantage ; deux coûts diminuent. La comparaison vérifie
les identifiants et coordonnées des demandes, pas seulement un taux de succès.

La recherche complète aux coûts génériques dispose de deux fronts dirigés et
d’une première route bornée ; les expansions d’amélioration sont partagées
également. L’extraction et le ledger mémoire restent communs. Les bindings C/Java
utilisent le même moteur sans nouvelle option. Les 576 comparaisons indépendantes,
les contrats de budget/mémoire/annulation, Java et le build minimal passent.
172/172 contrats natifs et les 21 comparatifs historiques passent.
Voir les [preuves](test/benchmarks/reports/congestion-recovery-20260923/README.md). Une route connue rendue au plafond n’est pas
certifiée optimale ; les autres workloads restent soumis à leurs budgets.

Au terme de ce correctif, la collecte automatique du trafic restait ouverte ; elle
est livrée dans le lot suivant. Arbitrage/hystérésis, horaires physiquement réalisables
et suivi Studio restent ouverts. Ce correctif ne clôt pas PLAN-001.

### PLAN-001 / ARCH-001 — collecte et réservations de groupe, 23 septembre 2026

L’ABI 1.78 expose une publication atomique des observations, un collecteur des
ancres Engine, la publication atomique de groupes de réservations et leur
échantillonnage/contrôle continu. Studio collecte les corps à intervalle simulé ;
contrôles, scènes, snapshots worker, rapports et calque Trafic partagent le runner
GUI/headless. Le test de scène importée arrive avec coût congestionné et
observations mobiles. Les 96 requêtes externes consomment désormais le collecteur ;
les horaires CBS externes sont publiés en groupe et vérifiés segment par segment.

Les routes actives ne sont pas automatiquement arbitrées/replanifiées. Le contrôle
d’un tube réservé ne remplace pas l’intégration physique : accélération, terrain,
liens, capacités, déviations et invalidation commune restent à raccorder aux
agents Engine/Studio. Incrémental/flow fields et formations/CBS restent des
services autonomes ; le GPU n’est pas implémenté. La sonde Vulkan avec la couche D3D plante ; la sélection directe du pilote
Qualcomm Adreno X1-45 réussit (Vulkan 1.3.295). Cela confirme la capacité de
profilage, sans démontrer de gain ni livrer un backend GPU.

[Contrats du lot](test/benchmarks/reports/traffic-runtime-20260923/README.md).

### REG-002 — contrôle clearance inconclusif, 23 septembre 2026

Le lot de collecte passe 175 contrats natifs, Java et les 21 contrats de benchmark.
Le premier comparatif temporel s’arrête : référence 35,6884 ms, candidat
36,2437 ms, second passage du même binaire référence 42,3925 ms ; plafond
40,6884 ms. Les neuf métriques contrôlées concordent, mais la stabilité du
contrôle n’est pas démontrée. Une unique calibration référence/référence
supplémentaire passe ; elle ne résout pas la cause du premier écart. Aucun
seuil modifié ni rejeu candidat jusqu’au vert. Les vingt autres comparatifs
ne sont pas validés par ce lot.
[Preuves](test/benchmarks/reports/traffic-runtime-20260923/README.md).

### PLAN-001 / ARCH-001 — contrôle d’exécution Engine, 23 septembre 2026

L’ABI 1.79 raccorde les commandes ordinaires Engine aux tubes réservés : sphère
corporelle/décalage configurables, propriété retenue, identités exclusives dans le
service et statut du dernier contrôle. Les chaînes C++/Java exposent le réglage ;
le garde couvre 452 entrées et 40 configurations. Aucun succès n’est déclaré
avant le premier contrôle. Refus, annulation et destruction ne libèrent pas
l’occupation. Les actions/multiples segments et `noLocomotion` sont refusés.

Windows : 176/176 contrats fonctionnels, suite Java complète, 5/5 contrats du
profil minimal et clang-tidy ciblé. Un vol reproduit les 148 commandes natives
avec les mêmes vitesse/accélération/jerk ; le premier pas des routes externes
exécutables est comparé, avec classement des refus préexistants et des actions
non supportées. L’arrivée à la tolérance conserve une vitesse de 0,398 m/s dans
cette fixture : ce lot ne certifie pas un arrêt physique. Les oscillations du
freinage sont celles de la référence et restent à examiner sous KIN-001.

Le recalage temporel, les attentes/freinages physiques, la récupération coordonnée,
les actions et le consommateur Studio restent ouverts. Incrémental fin/flow fields,
formations/CBS physiques et GPU restent aussi ouverts.
[Preuves et périmètre](test/benchmarks/reports/reservation-execution-20260923/README.md).

### REG-002 — pic streaming confirmé, 23 septembre 2026

Le lot précédent ne clôt pas le diagnostic temporel. La nouvelle campagne passe
20/21 contrats de benchmark ; `ground-streaming` atteint 329,531 ms au plafond
inchangé de 320 ms. Les 21 comparaisons temporelles globales ne sont donc pas
exécutées. Un seul diagnostic indépendant de huit paires avec contrôle référence
mesure 211,4135 / 212,5205 ms de médiane (référence/candidat), mais conserve un pic
candidat à 325,912 ms. Les contrôles médians passent ; le plafond reste refusé.
Le benchmark appelle directement GroundNavigationStream, sans agent Engine ni
réservation ; sa source et ses seuils sont inchangés. La cause du pic n’est pas
établie, aucune mesure n’est supprimée et aucun rejeu jusqu’au vert n’est admis.
[Rapports bruts](test/benchmarks/reports/reservation-execution-20260923/README.md).

### PLAN-001 — horaires physiques et Studio, ABI 1.80, 23–24 septembre 2026

La prévision copie le contrôleur installé et rejoue ses commandes à pas fixe,
y compris le freinage jusqu’à vitesse/accélération nulles et le dwell final.
`executeReservedMovement` porte le suivi commun Engine/Studio ; une attente ne
force jamais un corps mobile au repos. Studio préserve l’accélération native :
son ancien recalcul par différence de vitesses introduisait des écarts cumulatifs
sur Recast. Les anciens tests restent actifs, avec leurs seuils inchangés.

Contrôles, persistance, rapports, calque et chronologie utilisent ces horaires.
L’allocation actuelle est prioritaire ; CBS, actions, modèles dynamiques et
récupération coordonnée restent ouverts. L’arrivée ne libère pas le corps :
Studio renouvelle l’occupation et refuse un conflit futur. Le contrôle du corps
hôte demeure distinct d’une simulation complète des contacts.
[Contrat et API](docs/navigation_coordination.md#horaires-physiques--abi-180).

Validation Windows : 177/178 contrats lors d’une campagne interrompue par un
timeout avec horloge incohérente ; le contrat restant passe en diagnostic isolé,
une fois sur référence et candidat. Profil minimal 130/130, FFM Java,
publication Gradle et parité 453/41 passent. Studio exécute les 26 routes
disponibles sur 32 variantes Recast ; six refus de route restent visibles.
Le croisement à deux agents passe dans les deux sens, sans supprimer l’attente
ni le freinage. Les contrôles temporels séparés et les refus sont conservés ;
la campagne interrompue n’est pas transformée en succès.
[Preuves et limites](test/benchmarks/reports/physical-reservations-20260924/README.md).

Le diagnostic de récupération révèle ensuite qu’un pas refusé consommait le
suivi interne sans déplacement physique. Une transaction locale sans copie de
chemin restaure désormais curseurs et progrès. La régression échoue avant le
correctif et vérifie une reprise avec vitesse observée conservée. Les 11 contrats
concernés, Java et trois comparatifs contrôlés passent. La récupération du groupe
reste ouverte ; [preuves](test/benchmarks/reports/reservation-rollback-20260924/README.md).

### PLAN-001 — recalage atomique des observations, ABI 1.81, 24 septembre 2026

`recoverMotionReservations` prévoit le groupe complet depuis les poses, vitesses
et accélérations observées avant `reserveAll`. Engine expose cette opération en
C++/C/Java avec les mêmes limites chaînées ; les contrôleurs refusés par la garde
de réservation sont conservés et reprennent seulement après admission. Les
requêtes asynchrones non consommées, plans périmés, doublons, actions et
observations incompatibles sont refusés. Les owners absents du groupe restent
réservés ; les plafonds ne sont pas contournés par un changement d'horaire.

Studio consomme la même primitive avant ses pas : automatisme désactivable,
demande explicite, plafonds et persistance, compteurs/temps/instant dans le
rapport, conservation des anciennes versions dans la timeline. La reprise est
cinématique et ne résout pas un conflit par un arrêt instantané. Freinage de
récupération, replans après mutation, actions et modèles physiques restent
ouverts, ainsi que les intégrations incrémentales/flow fields, formations/CBS et
GPU. Aucun ticket n'est clos par ce lot.
[Preuves](test/benchmarks/reports/coordinated-recovery-20260924/README.md).


Lot PLAN-001 du 24 septembre : le profilage de 64 agents isole les recherches
de dégagement dans un volume vide. Le raccourci statique/dynamique vérifié réduit
la récupération médiane de 162,208 à 47,546 ms, mêmes 9 864 points et arrivées.
21 comparatifs et 15 contrats ciblés passent ; aucun ticket clos.
[Preuves et portée](test/benchmarks/reports/empty-clearance-20260924/README.md).


### PLAN-001 — freinage collectif, ABI 1.82, 24 septembre 2026

Une admission de freinage prévoit les commandes du contrôleur réel ; le mode du
groupe ne change qu'après publication atomique. Les positions, vitesses et
accélérations observées sont conservées, et l'arrêt n'est pas une arrivée.
Studio renouvelle l'occupation et propose freinage après conflit ou commande
manuelle ; la reprise reste soumise à une nouvelle admission. Les temps d'arrêt
volontaire sont séparés des ralentissements involontaires dans les rapports.
202/202 tests Windows, 131/131 minimal, Java et trois comparatifs passent.
Recast : 26/32 arrivées, 22 freinages/reprises, six refus historiques conservés.
Reste à résoudre la reprise temporelle des routes toujours conflictuelles, puis
mutations/actions/modèles et les autres intégrations PLAN-001. Aucun ticket clos.
[Preuves](test/benchmarks/reports/coordinated-braking-20260924/README.md).

Lot PLAN-001 ABI 1.83 du 24 septembre : `.delay(true)` autorise la reprise du
groupe au repos avec départs alignés sur le pas, attentes et buts occupés, quotas
et publication atomique. Studio repart après un freinage de conflit ; Java/C++
exposent la même option chaînée. Windows 203/203, minimal 131/131, Java, 13 unités
clang-tidy et trois comparatifs temporels passent. Recast conserve 26/32 arrivées
et 22 freinages/reprises ; les six routes indisponibles et les quatre clones
d'imports Java restent explicites. Prochaine action : mutations, replans
géométriques et exécuteurs d'actions, puis autres intégrations PLAN-001.
[Preuves et limites](test/benchmarks/reports/temporal-recovery-20260924/README.md).


Lot PLAN-001 ABI 1.84 du 24 septembre : replans géométriques atomiques Engine
C++/C/Java depuis les observations, invalidation des routes Volume après édition
et arrivée reconnue pendant le dwell réservé. Windows 204/204, minimal 132/132,
Java et trois comparatifs temporels bornés passent. Le rejeu physique externe
révèle 22 arrivées, 19 refus du contrôleur complet, 35 routes avec transitions
non prises en charge et 20 refus au premier mouvement. Ces refus restent à
corriger ; les contrats verts ne certifient pas 96 arrivées. Studio après mutation,
actions, modèles, arbitrage et autres intégrations PLAN-001 restent ouverts.
[Preuves](test/benchmarks/reports/reservation-replan-20260924/README.md).

Lot PLAN-001 du 24 septembre : reprise géométrique Studio depuis les observations,
atomique également en headless ; huit arrivées après ajout d'un mur, sol/vol et
deux directions. La correction de marge numérique porte les arrivées Recast de
22 à 40 sur 96 ; un refus de suivi, 35 routes à transitions non prises en charge
et 20 refus initiaux restent explicites. Windows 205/205, minimal 132/132, Java,
publication et trois comparatifs bornés passent. Les 18 unités clang-tidy du lot
passent ; les quatre clones d'imports Java et 157 erreurs de parsing AST restent
visibles. Actions/modèles, arbitrage, adaptateurs fins, formations/CBS et GPU
restent ouverts ; 96 actions non cochées et 11 tickets actifs, après fusion d'un
doublon de suivi Studio. [Preuves](test/benchmarks/reports/studio-continuation-20260924/README.md).

Lot PLAN-001 ABI 1.85 : `.delay().orders(n)` essaie des priorités bornées sans
changer les routes ni publier un groupe partiel. C++/C/Java, Studio, persistance,
rapports et headless sont raccordés. Deux/trois agents se dégagent dans les deux
sens ; la cancellation est revérifiée avant publication. Windows 205/205 puis
10/10 contrats concernés, minimal 132/132, Java/publication, 12 unités clang-tidy
et trois comparatifs bornés passent. Les quatre clones d'imports Java et 157
erreurs AST restent visibles. Les autres chemins, actions/modèles, arbitrage de
congestion, adaptateurs fins, formations/CBS et GPU restent ouverts ; aucun ticket
clos. [Preuves](test/benchmarks/reports/priority-orders-20260924/README.md).

Lot PLAN-001 ABI 1.86 : prévision physique courte, bornée par agent en
C++/C/Java/Studio. La même loi de commande est projetée sans publier ses curseurs ;
un refus futur déclenche l'anticipation de courbure. Dungeon arrive dans les deux
sens, avant/après édition, sans assouplir support, dynamique ou budgets Studio.
Windows 206/206 puis 16/16 contrats ciblés après optimisation ; minimal 132/132,
Java/publication, neuf unités clang-tidy et trois comparatifs bornés passent.
Le corpus historique passe de 40 à 41 arrivées sur 96 : zéro refus pendant le
suivi, mais 20 refus initiaux et 35 routes à transitions non exécutées demeurent.
Les quatre clones d'imports Java et 157 erreurs AST restent visibles. Prochaine
action : compléter les consommateurs de coordination, actions/modèles, arbitrage,
adaptateurs fins, formations/CBS et GPU ; aucun ticket clos.
[Preuves](test/benchmarks/reports/motion-prediction-20260924/README.md).


Lot PLAN-001 ABI 1.89 : arbitrage de trafic cinématique par agent, capture commune,
prévision du contrôleur et hystérésis raccordés à Engine C++/C/Java et Studio ;
réglages persistés et décisions dans la timeline. Lazy Theta* ne remplace plus
une arête par un raccourci visible plus coûteux. 212/213 contrats puis 7/7 après
revue du garde de configuration, minimal 138/138, Java/publication et 23 unités
clang-tidy passent. 20 benchmarks stricts et le pipeline revu (123 → 115 nœuds,
autres métriques identiques) passent les mesures contrôlées. Arbitrage collectif/
asynchrone, actions et modèles réservés, adaptateurs fins, formations/CBS et GPU
restent ouverts. [Preuves](test/benchmarks/reports/traffic-arbitration-20260924/README.md).

Lot PLAN-001, ABI 1.93 : prévision et exécution réservée des modèles
physiques raccordées au contrôleur C++/C/Java et à Studio. Les modèles conservent
orientation, vitesses, rapport et commandes lors des reprises ; les groupes
mixtes partagent l’admission atomique. Cinq scènes auparavant refusées aboutissent
(six arrivées), avec véhicule/vol dans les deux sens, croisement, freinage et
reconstruction depuis un état mobile. 200/200 tests fonctionnels complets,
142/142 minimaux, Java FFM/build/publication et 18 unités clang-tidy passent.
Les 21 comparaisons contrôlées passent contre `209a4af3`, aux seuils inchangés.
Le garde couvre 470 entrées / 46 configurations ; jscpd conserve trois clones
d’imports Java et l’AST signale 166 fichiers partiellement parsés.
Suite : orchestration des modèles dans les agents Engine, prévision pure des
actions, adaptateurs fins incrémentaux/flow fields, formations mobiles, CBS
physique et GPU. Aucune clôture globale n’est déduite de ce lot.
[Preuves](test/benchmarks/reports/driven-motion-20260925/README.md).
Les preuves du [pilote partagé](test/benchmarks/reports/model-driver-20260925/README.md)
et de l’[arbitrage cinématique](test/benchmarks/reports/reserved-traffic-20260924/README.md)
restent conservées.


Lot PLAN-001 ABI 1.94 : modèles physiques raccordés au cycle de vie des agents
Engine, aux reprises/objectifs/formations réservés et à l’arbitrage individuel
et collectif C++/C/Java. Studio accepte les modèles dans ses affectations et
arbitrages ; les observations gardent orientation, vitesses, rapport et commandes.
201/201 tests fonctionnels et 143/143 minimaux passent avant le dernier raccord
Studio ; les quatre consommateurs concernés passent ensuite. Java FFM,
build/publication et les 21 comparaisons contrôlées passent, seuils inchangés.
Le garde couvre 477 entrées et 46 configurations. Les trois clones d’imports
Java et 167 fichiers AST partiellement parsés restent visibles.
Suite : prévision pure des actions, adaptateurs fins incrémentaux/flow fields,
formations mobiles, CBS physique et GPU. Aucun ticket clos.
[Preuves](test/benchmarks/reports/engine-driven-20260925/README.md).


Lot PLAN-001 ABI 1.95 : courbes d’actions pures balistiques/guidées partagées
C++/C/Java et Studio. Stratégies séparées, configuration chaînée et état analytique
sans callback réel. La configuration des liens est indépendante d’Engine ; son
ancien include reste compatible. 202/202 contrats complets et 144/144 minimaux
passent ; Java FFM/build/publication et neuf unités clang-tidy passent. Quatre
rejeux échelle/parkour dans les deux sens gardent leurs durées, actions et phases
lentes. Aucun ticket clos : composer les actions dans les réservations, puis
adaptateurs fins incrémentaux/flow fields, formations mobiles, CBS physique et GPU.
[Contrat](docs/action_trajectories.md), [preuves](test/benchmarks/reports/action-trajectories-20260925/README.md).


Lot REG-002 du 25 septembre : boucle de développement incrémentale configurable,
sélection automatique prudente et compilation Java unique via Gradle nativeTest.
Neuf contrats ciblés + toute la suite Java passent en 45,86 s au premier passage,
13,18 s à chaud (publication comprise), 14,11 s après modification du test natif.
Les 62 tests Python passent ; les campagnes complètes restent nécessaires selon
le changement. Aucun résultat de test recyclé, aucun seuil réduit. L’horloge WSL
et les pics historiques restent ouverts. [Commande](tools/test/DEVELOPMENT.md),
[mesures et limites](test/benchmarks/reports/development-loop-20260925/README.md).


Lot PLAN-001 ABI 1.96 : stratégies de courbes continues personnalisées exposées
en C/Java, avec rétention commune, refus des états invalides, échantillonnage
concurrent et remontée des exceptions Java sans empoisonner l’appel suivant.
Neuf contrats ciblés et Java FFM/check/publication passent ; le dernier ajout
d’ownership passe les trois contrats natifs/ABI, et les deux contrats minimaux
ont passé avant ce dernier ajout de test. Les cinq unités modifiées passent
clang-tidy après correction du test. Le garde couvre 481 entrées / 46 familles ;
jscpd conserve trois clones d’imports Java préexistants. Suite : composition des
actions réservées, puis adaptateurs fins, formations/CBS et GPU ; aucun ticket clos.
[Contrat](docs/action_trajectories.md),
[preuves](test/benchmarks/reports/action-callbacks-20260925/README.md).


Lot PLAN-001 ABI 1.97 : prévision d’actions isolées et pas de lecture partagés
C++/C/Java/Studio, reprise depuis le temps local, contrôles de quota avant callback
et aucun arrêt final inventé. Les horaires continus peuvent omettre leur attente
pour être composés ; la récupération de groupes conserve une attente positive.
9 contrats ciblés + Java/publication, 8 consommateurs dont corpus Recast, 3 minimaux
et 14 unités clang-tidy passent. Les quatre replays échelle/parkour aller-retour
gardent durées et actions ; deux comparaisons historiques contrôlées passent.
483 fonctions / 46 familles contrôlées. Suite : composer marche/action/contact et
leur reprise réservée dans Engine/Studio ; les autres intégrations PLAN-001 restent
ouvertes. [Preuves](test/benchmarks/reports/action-schedules-20260925/README.md).


Lot PLAN-001 ABI 1.98 : admission native d’un pas d’action réservé depuis la pose
observée, exposée C++/C/Java avec le binding chaîné commun de réservation. Un refus
ne publie aucun pas et ne consomme pas l’horloge ; les sorties C restent intactes.
Les contrôles couvrent déviation, génération périmée, traversée trop longue et
moment final avant contact. 9 contrats ciblés + Java FFM/check/publication passent
en 29,77 s ; le dernier enrichissement du contrat natif passe séparément, ainsi
que 3 contrats minimaux et 5 unités clang-tidy. 484 fonctions / 46 familles.
Suite : composer les phases de déplacement/action/contact dans le même exécuteur
et sa prévision Engine/Studio, puis les autres intégrations PLAN-001. Aucun ticket
clos. [Contrat](docs/action_trajectories.md),
[preuves](test/benchmarks/reports/reserved-actions-20260925/README.md).


Lot PLAN-001 ABI 1.101 : les agents Engine exécutent des propositions physiques
externes sous réservation C++/C/Java. Un refus conserve l’horloge et l’acquittement ;
les callbacks à effets réels sont refusés avant leur factory. Deux routes composites
aller/retour reproduisent exactement le mouvement hôte sans réservation ; les
contrats Java couvrent aussi les liens Ground. Les 9 contrats ABI/actions et la
suite Java FFM/check/publication passent en 25,43 s ; 10 consommateurs existants,
le nouveau contrat Engine et 3 contrôles minimaux passent. Studio conserve la
reprise temporelle collective des actions livrée en ABI 1.100.
Suite : composition automatique des prévisions Engine et reprise géométrique des
actions ; intégrer les services incrémentaux/flow fields, formations/CBS et GPU.
Aucun ticket clos. [Preuves et limites](test/benchmarks/reports/engine-action-execution-20260925/README.md).


Routage retenu Engine (ABI 1.103) : contextes LPA*/D* Lite/champ complet
raccordés aux segments fins des providers, aux capacités et aux replans des agents,
avec chaînes C++/Java et ABI C. Le partage conserve les actions et les révisions.
Restent les graphes fins internes aux terrains, Studio et les mesures multi-agents,
puis formations/CBS physiques et GPU. Aucun point clos.
[Contrat](docs/incremental_routes.md), [preuves](test/benchmarks/reports/domain-routing-20260925/README.md).

Prévision composée (ABI 1.104) : le natif déroule maintenant la route complète
sur une lecture isolée, avec modèle pur des actions C++/C/Java et configuration
chaînée. Rejeu réservé exact, captures en action et après acquittement validés ;
la reprise/reconstruction automatique des groupes Engine, le freinage des actions,
les graphes fins incrémentaux, Studio, formations/CBS physiques et GPU restent
ouverts. [Preuves](test/benchmarks/reports/playback-schedule-20260925/README.md).


Reprise collective avec actions (ABI 1.105) : les observations Engine portent
un prédicteur pur par agent, exposé C++/C/Java. Le groupe mixte est prédit puis
publié atomiquement ; une action en cours garde son horloge et ne peut pas être
retardée artificiellement. Refus du second agent, exception et quotas conservent
les routes et réservations du groupe. Six contrats natifs, le corpus Recast,
le profil minimal et les bindings/publication passent. Replan géométrique,
freinage en action, reprise d'un exécuteur déjà échoué et composition avec un
modèle dynamique restent ouverts ; puis adaptateurs fins incrémentaux,
formations/CBS physiques et GPU. [Preuves](test/benchmarks/reports/action-group-recovery-20260925/README.md).


Recalcul composé Engine (ABI 1.106) : `replanReservations` et
`navigateReservations` utilisent les prédicteurs des observations pour préparer
les routes complètes avant publication atomique. Buts/requêtes/réservations restent
intacts si un membre refuse. Les actions engagées ne sont jamais remplacées en
vol. Campagne Windows complète : 228/228, Python, Java et publication réussis en
8 min 03 s (83 s de compilation) ; deux contrats du profil minimal réussis.
Reconstruction Studio avec actions, freinage en action, modèles composés,
arbitrage composite et les autres intégrations PLAN-001 restent ouverts.
[Preuves](test/benchmarks/reports/action-group-replan-20260925/README.md).


Studio : reconstruction des routes avec actions avant engagement et entre deux
actions validée sur échelle/parkour aller-retour. Pose, vitesse, accélération,
temps et compteurs d'actions sont conservés ; une édition refusée laisse la scène
active intacte. Le test échoue sur la version précédente puis passe avec le
correctif ; six contrats Studio, dont le corpus de reconstruction externe,
passent. Les actions engagées gardent leur reprise temporelle et ne sont pas
remplacées géométriquement. [Preuves](test/benchmarks/reports/studio-action-replan-20260925/README.md).


Formations avec actions (ABI 1.107) : Engine C++/C/Java évalue les routes
composites par prévision pure, puis publie objectifs et réservations ensemble.
Studio utilise sa capture physique partagée, avec les capacités individuelles.
Les callbacks Java peuvent venir des workers ; ownership et erreurs sont contrôlés
après leur jonction. Deux régressions échouent avant correction, puis passent ;
les douze variantes Studio et les anciens contrats/corpus sont conservés.
Alternatives d'affectation, forme maintenue en mouvement, CBS physique, graphes
fins incrémentaux et GPU restent ouverts.
[Preuves](test/benchmarks/reports/formation-actions-20260925/README.md).


Arbitrage composite Engine (ABI 1.108) : les prévisions pures des actions portent
une provenance par segment et partagent l'admission atomique C++/C/Java.
Une alternative avec un autre lien est réellement exécutée ; le refus avant
correction est retenu. Windows 229/229, Python 62, Java/publication passent en
6 min 33 s ; minimal 2/2, onze unités clang-tidy et deux comparatifs contrôlés
passent. Les trois anciens clones d'imports restent. Prochaine action : ce
comparateur dans Studio, puis graphes fins incrémentaux, formations/CBS et GPU.
[Preuves et limites](test/benchmarks/reports/action-traffic-20260925/README.md).


PLAN-001, 26 septembre : le groupe Studio accepte maintenant les prévisions avec
actions via le comparateur préparé natif (ABI 1.109). Les refus de l'ancien runner
et du décalage d'horloge entre pas sont reproduits puis corrigés. Windows 229/229,
Java, minimal 2/2 et deux comparatifs passent ; neuf unités clang-tidy sont propres.
Les trois clones d'imports historiques restent ; aucun ticket clos.
[Portée et suites](test/benchmarks/reports/studio-action-traffic-20260926/README.md).


PLAN-001, 26 septembre, ABI 1.110 : arrêt composite avant lien ou après réception
partagé par Engine/Studio, reprise atomique et exclusion du trafic pendant le
freinage. 24 variantes Studio, quatre replays natifs exacts, Java et trois
contre-épreuves ; aucun ticket clos. Graphes fins incrémentaux/flow fields,
formations/CBS physiques, GPU et limites d’exécution restent à traiter.
[Validation et limites](test/benchmarks/reports/composite-braking-20260926/README.md).


PLAN-001, 28 septembre, ABI 1.111 : graphe fin Volume capturé par corps/politiques,
LPA*/D* Lite/champ partagé Engine et Studio, configuration chaînée C++/C/Java.
Les publications peuvent remplacer la source en conservant les valeurs réparables.
Ground/Surface, réparation entre reconstructions Studio, vue des directions,
charges de foule et ledger complet restent ouverts ; aucun ticket clos.
[Validation et limites](test/benchmarks/reports/fine-volume-routing-20260928/README.md).


PLAN-001, 28 septembre : adaptateur fin Ground livré via le service commun ;
captures retenues, identités géométriques, projection/funnel/corridors/actions
partagés avec la requête ordinaire. Défaut de hauteur après ajustement XY corrigé
sur le corpus externe sans élargir la tolérance. Windows 236/236, Python/Java,
Studio 40 replays et cinq comparatifs historiques passent. Surface, champs entre
reconstructions Studio, vue des directions, foule et ledger restent ouverts,
ainsi que les autres intégrations PLAN-001. Aucun ticket clos.
[Preuves](test/benchmarks/reports/fine-ground-routing-20260928/README.md).


PLAN-001, 28 septembre : Surface partage ses coûts et sa reconstruction avec le
graphe fin retenu ; Engine et Java consomment ce service. Les plis et snapshots
sont conservés, les IDs résistent à la renumérotation et les états se réparent
après désactivation. Le rayon positif reste refusé, sans prétendre résoudre
SURF-001 ou fournir un corps Studio. Campagne 238/239 (fixture ambiguë), puis
3/3 ciblés corrigés, Java/publication, Python, minimal 4/4 et trois comparatifs
passent. Suite : reprise Studio, vue des champs, foule et intégrations restantes.
[Preuves](test/benchmarks/reports/fine-surface-routing-20260928/README.md).


PLAN-001, 28 septembre, ABI 1.112 : copies indépendantes des coûts/frontières
C++/C/Java, reprise des champs compatibles par le worker Studio, calque des
directions et export headless partagé. Les quotas modifiés restent applicables
et le contexte de la scène active reste intact. Aucun ticket global clos.
Suite : charges de foule et budgets, puis formations/CBS physiques et GPU ;
les limites des actions réservées restent suivies dans remaining.md.
[Preuves et limites](test/benchmarks/reports/studio-retained-routing-20260928/README.md).


PLAN-001 / STREAM-001, 28 septembre : campagnes de routes partagées jusqu’à
256 requêtes sur Dungeon/Undulating, mondes modifiés et deux sens. Deux
défauts de support Ground corrigés sans élargir le contrôle à 1 mm : hauteur
au XY final et départ hors triangle détaillé. Windows 241/241, Python/Java,
trois unités clang-tidy et cinq comparatifs historiques passent. Les trois
clones historiques d’imports Java restent. Suite : réduire la copie des
topologies immuables (17,20 Mo alloués sur Dungeon Volume), puis compléter
foule, actions réservées, formations/CBS physiques et GPU. Aucun ticket clos.
[Preuves et limites](test/benchmarks/reports/retained-load-20260928/README.md).


PLAN-001, 28 septembre : publications de graphes et topologies de solveur
partagées immuables ; chaque copie garde ses coûts et sa frontière propres.
Copie Dungeon Volume : 17,20 → 0,341 Mo alloués, captures identiques sur
huit alternances par corpus. Windows 241/241 après reprise du crash,
minimal 4/4, Python/Java, quatre unités clang-tidy et cinq comparatifs
historiques passent. L'imputation mémoire est livrée dans le lot ABI 1.113
ci-dessous ; foule/actions réservées, formations/CBS physiques et GPU restent ouverts. Les trois clones d’imports Java et REG-002 restent ouverts.
[Preuves et limites](test/benchmarks/reports/shared-routing-topology-20260928/README.md).


PLAN-001 / PUB-001, 28 septembre, ABI 1.113 : graphes retenus, indices et états
de recherche imputés au budget partagé, configuration C++/C/Java et plafond
Studio persisté. Les copies et générations coexistantes sont admises ensemble.
10 784 demandes Recast conservent leurs résultats ; minimal 6/6, 18 unités
clang-tidy, Python/Java/publication et cinq comparatifs historiques passent.
Campagne complète 240/241 (inventaire du nouveau défaut C), puis correction
validée par 11/11 ciblés. Le refus à deux agents sur la même destination est
conservé : poursuivre la foule, les actions réservées, formations/CBS physiques
et GPU. Ce lot ne ferme ni PLAN-001, ni PUB-001, ni REG-002.
[Preuves et limites](test/benchmarks/reports/retained-routing-budget-20260928/README.md).

PLAN-001, 28 septembre, ABI 1.114 : affectations alternatives par partitions de
Murty et matcher hongrois partagé, exposées C++/C/Java. Engine/Studio essaient
les places dans l'ordre des coûts et publient uniquement un groupe admis.
Les quotas, délai et annulation couvrent l'énumération ; le premier placement
ne calcule pas les suivants. Quatre replays Studio occupés Ground/Volume,
aller/retour, arrivent sans déplacer l'agent immobile. Campagne 241/242 (liste
d'exports C), puis correction et 10/10 ciblés, Python/Java/publication ; minimal
8/8, quinze unités clang-tidy et cinq comparatifs historiques passent.
Les trois clones d'imports Java sont inchangés. Prochaine action : modèles
dynamiques avec actions réservées, puis maintien des formations/CBS physiques
et GPU ; aucune clôture globale. [Preuves](test/benchmarks/reports/formation-alternatives-20260928/README.md).

Complément PLAN-001 du 28 septembre : les 43 allocations du premier matching et
du candidat suivant sont refusées une à une ; chaque refus termine le job avec
`budgetExceeded`, sans cibles partielles. Régression négative conservée, puis
10/10 ciblés avec Python/Java/publication, minimal et trois unités clang-tidy
passent. [Preuves](test/benchmarks/reports/formation-alternatives-20260928/README.md#refus-mémoire).

### PLAN-001 — capture fine Volume, 29 septembre 2026

Lot du 29 septembre : la capture fine Volume certifie le dégagement une seule fois par cellule. Les six comparatifs 8³/32³/64³, avant/après édition, passent huit alternances et leurs contrôles ; gain médian de 19 à 26 %, topologie inchangée. Le refus mémoire direct est explicite et le stockage retenu est libéré. Les foules physiques, les autres intégrations PLAN-001 et les postes mémoire hors buffers restent ouverts ; [preuves](test/benchmarks/reports/fine-volume-capture-20260929/README.md).
