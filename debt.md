# Dette technique suivie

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

<a id="arch-001"></a>

## ARCH-001 — Finir la séparation sémantique Navigation / Planning

Port d'observation ABI 1.44 livré : contrats ciblés Windows ARM64 C/Java,
préfixes stables et rétention asynchrone. [Contrat](docs/query_observers.md).
Pipelines compilés C/Java livrés en 1.45 : [contrat](docs/compiled_query_pipelines.md).
Flux et événements scheduler/registre livrés en 1.46 : [contrat](docs/runtime_events.md).
Coûts pente/action C/Java livrés en 1.47 : [contrat](docs/traversal_costs.md),
[preuves](test/benchmarks/reports/traversal-costs-20260917/README.md).
Path complet C/Java livré en 1.48 : [contrat](docs/path_data.md), [preuves](test/benchmarks/reports/path-data-20260917/README.md).
Loaders Volume et publication d’événements C/Java livrés en 1.49 : [contrat](docs/volume_streaming.md).
Archives, frontieres, deltas et preparation C/Java livres en 1.50 : [contrat](docs/world_archives.md), [preuves](test/benchmarks/reports/world-archives-20260917/README.md).
Routage grossier et graphe de connectivite C/Java livres en 1.51 : [contrat](docs/coarse_routing.md).
Le runner consomme maintenant les modèles natifs : configuration complète,
registre retenu, poses/commandes, rapports et captures historiques. Windows :
155 contrats distincts validés (153/155 initialement, deux gardes corrigées et
rejouées), minimal 94/94, Java complet/minimal ; GUI/headless identiques hors
chronométrage sur deux scènes. Comparatif : 20/21, refus `volume-query` conservé ;
les sections exécutables et de données sont identiques à la référence. WSL reste
indisponible. [Preuves](test/benchmarks/reports/runner-dynamics-20260918/README.md).

Le port Surface est livré en ABI 1.52 : [contrat](docs/surface_streaming.md).
La revue complémentaire distingue les propriétaires autonomes des opérations
Engine. Ne pas déduire leur couverture du seul nombre de fonctions exposées. Vues Volume immuables livrées en ABI 1.53 : [contrat](docs/immutable_volume_views.md). Résolution et padding Volume livrés en ABI 1.54 : [preuves](test/benchmarks/reports/regional-resolution-20260918/README.md). Modificateurs livrés en ABI 1.55 : [contrat](docs/navigation_modifiers.md), [preuves](test/benchmarks/reports/modifiers-20260921/README.md). Occlusion autonome livrée en ABI 1.56 : [contrat](docs/dynamic_occlusion.md), [preuves](test/benchmarks/reports/occlusion-api-20260921/README.md). Services directs livrés en ABI 1.57 : [contrat](docs/provider_services.md), [preuves](test/benchmarks/reports/provider-services-20260921/README.md). Réparation mono-Volume portée en ABI 1.58 avec diagnostics possédés et libération sur échec des callbacks Java : [preuves](test/benchmarks/reports/replan-api-20260921/README.md). Sémantique partagée et captures C/Java livrées en ABI 1.59 : [preuves](test/benchmarks/reports/semantic-api-20260921/README.md). Services spatiaux livrés en ABI 1.60 et raycasts/cônes en ABI 1.61 : [preuves](test/benchmarks/reports/raycast-api-20260921/README.md), Windows 165/165 et Java complet/minimal ; Linux ciblé 7/7 après redémarrage, les refus globaux antérieurs restent conservés. Accessibilité portée en ABI 1.62 : [preuves](test/benchmarks/reports/reachability-api-20260921/README.md), Windows 168/168, Linux ciblé 6/6, Java complet/minimal. Tactique portée en ABI 1.63 : [preuves](test/benchmarks/reports/tactical-api-20260921/README.md), Windows 169/169, Linux ciblé 6/6 et Java complet/minimal. Tracker autonome porté en ABI 1.64 : [preuves](test/benchmarks/reports/tracker-api-20260921/README.md), Windows 170/170, Linux ciblé 6/6, Java complet/minimal. Navigateur autonome porté en ABI 1.65 : [preuves](test/benchmarks/reports/navigator-api-20260921/README.md), Windows 171/171, Linux ciblé 7/7, Java complet/minimal. Extensions des providers hôtes livrées en ABI 1.66 : [preuves](test/benchmarks/reports/host-services-20260921/README.md), Windows 171/171, Linux ciblé 3/3, Java complet/minimal. Consommateurs revus : [preuves](test/benchmarks/reports/consumer-policies-20260921/README.md), persistance complète et rapports effectifs, Windows 171/171, Linux éditeur 6/6. Post-traitement autonome livré en ABI 1.67 : [preuves](test/benchmarks/reports/postprocess-api-20260921/README.md). Prochaine action : clôture du bilan des contrats ; refus de validation conservés sous REG-002/LINT-002. Les anciennes listes de migrations de l’inventaire sont remplacées par son état courant. L’inventaire des seules façades Engine avait omis ces services autonomes ; leur présence C++ ne démontre pas leur exposition Java.
Le pilote du runner ne garantit pas les contacts ni l'évitement dynamique parfait
(KIN-001) ; les refus de capacité restent explicites.


Lot résultats natifs du 17 septembre : l'ABI 1.43 ajoute le transfert d'un Path
entier vers le writer commun C/Java. Les vecteurs sont copiés et les snapshots
immuables retenus ; fermeture de la source pendant le callback, révisions,
métadonnées, écritures mélangées et générations périmées testées. Windows
147/147, minimal 87/87, Java sur les deux profils et 21/21 comparatifs passent. Cinq unités clang-tidy
contrôlées, zéro clone jscpd et aucun nouveau groupe AST substantiel de production.
[Contrat](docs/host_path_results.md),
[preuves](test/benchmarks/reports/path-transfer-20260917/README.md).
La construction/lecture arbitraire de tous les champs Path reste ouverte, ainsi
que les loaders/archives, ports Engine et consommateur du runner. Path ne contient
pas d'oracle physique ; ne pas lui inventer cette responsabilité.

Lot services du 17 septembre : ABI 1.42 / plugins 1.4, invocations partagées
C++/C/Java des politiques spatiales et historiques Volume, observation sur
snapshot. Déclarations absentes, bits inconnus, appels invalides, exceptions,
provenance, accès hors thread/durée et anciens descripteurs courts vérifiés.
Windows 146/146, minimal 86/86, Java sur les deux profils et 21/21 comparatifs
passent, contrôles de référence compris ; dix unités
clang-tidy contrôlées, zéro clone jscpd et aucun nouveau groupe AST substantiel
production. [Contrat](docs/query_services.md),
[preuves](test/benchmarks/reports/query-services-20260917/README.md).
Restent le writer Path complet, loaders/archives, propriétaire d'observer Java,
pipelines/événements Engine et registre de modèles consommé par le runner.
La validation Windows ne clôt pas les obligations Linux/macOS, PUB-001 ou KIN-001.

Lot planners hôtes du 17 septembre : les cinq recherches intégrées, callbacks et
registre générationnel sont exposés en C/Java (ABI 1.41, 177 entrées). Providers
et planners réutilisent le même protocole de requête/writer ; les callbacks
Volume lisent un snapshot immuable, même si la source est éditée pendant l'appel.
Noms copiés, propriétaires retenus, tokens périmés et vues empruntées vérifiés.
Windows 145/145, minimal 85/85 et Java sur les deux profils passent ; huit unités
clang-tidy propres. Les helpers communs de registres/handles/noms retirent les cinq
nouveaux groupes AST normalisés identifiés ; jscpd ne signale aucun clone.
[Contrat](docs/host_navigation_planners.md), [preuves](test/benchmarks/reports/planner-host-20260917/README.md).
Le premier passage complet conserve un dépassement `ground-streaming` à
359,636 ms pour 320 ms, alors que des analyses tournaient aussi. Le passage
suivant après mutualisation passe ; ce seul résultat ne prouve pas la cause
ni une amélioration de performance. La campagne isolée passe 21/21 avec contrôles
R/R valides, mais conserve des pics de processus et un échantillon de référence
Ground au-dessus de 320 ms. REG-002 reste ouvert.


Lot providers hôtes du 17 septembre : création et inscription C/Java retenues,
writer de points partagé avec les plugins, requêtes de valeur complètes et
révisions vérifiées. Le cache, les lectures multi-domaines et les publications
ne confondent plus révision indisponible et zéro. Les repères invalident leurs
entrées lorsque leur pose ou leur source change ; deux défauts reproduits avec
`f442e073`. Windows 144/144, minimal 84/84 et Java passent ; onze unités clang-tidy
sans diagnostic. Les 21 comparatifs historiques passent, avec contrôles
référence/référence et seuils inchangés. L’ancien écart REG-002 reste conservé.
Windows 740 sur `engine-setup` corrigé par manifeste asInvoker.
[Contrat](docs/host_navigation_providers.md), [preuves](test/benchmarks/reports/provider-host-20260917/README.md).
Le writer complet, les services d'invocation, loaders/archives et le
consommateur éditeur restent ouverts ; l'ABI n'expose pas encore tous les ports.

Lot contrat des plugins du 17 septembre : table commune des paramètres C,
politiques de valeur complètes dans les callbacks, capacités/révisions et anciens
descripteurs plus courts. Quatre défauts reproduits contre `f442e073` : erreur du
writer ignorée, longueur infinie, options invalides et politiques natives ignorées.
Les demandes sans port d'invocation sont refusées. Windows 143/143, minimal 83/83,
Java complet/minimal et cinq unités clang-tidy passent ; le premier échec du
nouveau test de rollback est conservé (mauvais code d'erreur attendu).
Comparatif : 20/21 concluants ; `multi-domain` indéterminé, car deux séries du
même binaire de référence donnent 33,98 et 39,63 ms (limite 38,98 ms).
Le candidat est à 33,59 ms ; le temps natif des requêtes reste voisin de 16 ms.
La cause du surplus autour du processus n'est pas établie. Pas de relance ni de
seuil modifié ; aucun gain de performance revendiqué (REG-002).
[Contrat](docs/plugin_query_contract.md), [preuves](test/benchmarks/reports/plugin-query-20260917/README.md).
La création de providers hôtes est traitée dans le lot suivant. Les autres
ports et le writer complet restent ouverts sous ce ticket.

Lot modèles physiques du 17 septembre : véhicule, 6-DoF, callbacks et registres
retenus partagent leur contrat C++/C/Java (ABI 1.39, 159 fonctions). Configuration
complète et 38 valeurs par défaut générées ; validation des requêtes/résultats et
adaptateur de plugin communs. Les échecs de callbacks ne renvoient plus un faux
état valide. Windows complet 142/142 et minimal 82/82 passent, ainsi que Java
complet/minimal et neuf unités clang-tidy. Les 21/21 comparatifs passent après
correction du coût de validation. Le premier rejeu conserve son dépassement
temporel Ground streaming ; aucune clôture de REG-002 ni intégration physique
éditeur implicite.
[Contrat](docs/motion_models.md), [preuves](test/benchmarks/reports/motion-models-20260917/README.md).

Lot lissage hôte du 17 septembre : propositions de points privées avec les mêmes
contrôles, fitter et oracle. C++/C/Java et builders (ABI 1.38, 146 entrées),
endpoints, enveloppe, exceptions, retarget et ownership retenu vérifiés. Les scènes
refusent les callbacks non sérialisables. Ce port conserve le nombre de points et
ne remplace pas la certification. [Contrat](docs/smoothing_strategies.md),
[preuves](test/benchmarks/reports/smoothing-strategy-20260917/README.md).
Windows 140/140, minimal 80/80 et Java FFM complet/minimal passent. Vingt
comparatifs sont concluants dans la campagne ; le contrôle référence/référence
du cas multi-domain est indéterminé, conservé puis confirmé par un rejeu isolé
des mêmes binaires et seuils. Douze unités clang-tidy vérifiées sont propres.

Lot capacités du 16 septembre : les trois backends déclarent 25 groupes d'options
et leurs algorithmes dans le même contrat C++/C/Java (ABI 1.36, 140 entrées).
Les repères/Engine transmettent les déclarations réelles ; les profils intégrés
restent possédés par chaque module. Refus actifs Ground/Surface partagés,
annotation direction/courbure/vitesse consolidée. Ground facture son coût fixe,
borne ses expansions et ne réutilise plus les traces d'une requête antérieure.
Windows 137/137, minimal 77/77, Java FFM et 22 unités clang-tidy passent.
[Matrice complète des options](docs/query_capabilities.md),
[preuves et comparatif](test/benchmarks/reports/capabilities-20260916/README.md).

Lot politiques hôtes du 16 septembre : contexte spatial commun, filtre/coût/
heuristique sur Ground, Surface et Volume, en C++/C/Java. ABI 1.37, 142 entrées,
26 groupes. Ownership asynchrone, erreurs et interruptions partagés ; le lissage
Volume contrôle les segments réels et Ground ne recompte pas son arrivée.
Windows 138/138, minimal 78/78, Java complet/minimal ; 20 comparatifs concluants
et Ground confirmé séparément après un contrôle référence/référence indécis
conservé. Aucun seuil changé ; [preuves du lot](test/benchmarks/reports/query-policy-20260916/README.md).

La [revue des cinq propriétaires](docs/extensibility_audit.md) identifie la suite
concrète : ports C/Java absents pour extensions providers/planners et
loaders/archives. Les stratégies hôtes de points et modèles sont maintenant exposés ;
le runner éditeur doit encore consommer les modèles physiques.
Les autres ports manquants empêchent la
clôture globale. PUB-001, SEM-001 et SURF-001 gardent leurs périmètres propres.
La couverture des fonctions C existantes n'est pas une parité exhaustive C++.

Lot corridors du 16 septembre : captures Ground/Surface/Volume communes et typées,
provenance de source et de repère, capture volumique bornée, transformations/recalage
transactionnels des sommets. ABI 1.34 (138 entrées), Java, éditeur et rapports
raccordés ; `QueryableNavigation` et marshalling Java partagés. Windows 137/137,
minimal 77/77, Java complet/minimal et 19 unités clang-tidy propres. Comparatif
20/21 : `ground_corridor_bytes` passe de 9 832 à 9 856 (+24 octets de provenance).
Le refus est conservé, sans modifier les seuils ni revendiquer un gain de temps.
CLion indisponible ; WSL non validé pour ce lot. [Preuves](test/benchmarks/reports/corridors-20260916/README.md).
Lot régions du 16 septembre : cellules libres de la hiérarchie Volume, composantes
Surface et régions Recast partagent primitives, identités, admission de travail et
scratch. ABI 1.35, Java, éditeur et rapports raccordés ; cache Ground supprimé.
Les contrats complets/minimaux et Java passent. Un cube creux de 16 384³ cellules
est inspecté sans parcours dense ; les modifications et quotas n'altèrent pas les
captures historiques. [Preuves](test/benchmarks/reports/regions-20260916/README.md).
Ce budget local ne ferme pas l'admission globale PUB-001.
La matrice d'options est désormais couverte par le lot capacités ci-dessus. Les candidats
de duplication globaux restent à revoir ; aucun zéro sémantique global n'est annoncé.

Lot inspection précédent du 16 septembre : contrat `NavigationInspection` commun aux trois
providers, au streaming, à l'Engine et aux repères mobiles ; ABI 1.33, Java,
rendu et rapports raccordés. Ground conserve son raster sur demande. Windows :
134/135 tests (échec historique `editor-reports`), minimal 75/75, Java complet et
minimal, format/Javadoc et lint du lot passent. La campagne Linux globale reste
à confirmer après les attentes WSL bloquées. [Contrat](docs/navigation_inspection.md).
L'inventaire exhaustif des autres familles reste ouvert ; les régions natives et
les quotas locaux d'inspection sont couverts par le lot suivant ci-dessus.

Périmètre précisé le 15 septembre : contrat commun et stratégies spécialisées pour
toutes les fonctionnalités et leurs consommateurs C++/C/Java. L'[inventaire initial](docs/extensibility_audit.md)
identifie notamment les corridors triangulaires, les callbacks liés au Volume,
les APIs d'avoidance distinctes et les vues Ground. La matrice de capacités et
les ports de lissage sont maintenant couverts par les lots ci-dessus ; restent
les extensions hôtes listées dans la revue. La parité des bindings reste partielle.

Lot avoidance/Java validé dans son périmètre : ORCA et ContextSteering sont exposés par ABI 1.32,
avec politiques complètes, formes, paires, obstacles, état, intents et builders.
`ISteeringAgents` partage l'intention C++ ; les simulations gardent leurs contrats
distincts. Les buffers et la durée de vie Java sont partagés dans `AvoidanceSystem`.
Le garde-fou CTest couvre 132 entrées C et cinq politiques, avec tests FFM réels.
Le dernier lot Windows passe 132/133 tests ; les 24 variantes comfort et les
24 variantes historiques de fluidité passent. Ce lot conservait le refus du saut,
corrigé ensuite sous Windows dans [le lot suivant](test/benchmarks/reports/jump-range-20260916/README.md).
[Preuves et limites du lot initial](test/benchmarks/reports/navigation-modes-20260915/README.md).
Les deux refus comfort sont corrigés : ORCA peut respecter le plan de vitesse
propre à l'agent, les tangentes tiennent compte des longueurs voisines, et comfort
compare des courbes certifiées avec les mêmes poids de confort. Le contrôle
Volume rejette tôt les collisions et reste sur le segment initial pour éviter
la dérive numérique. La physique de contact complète et l'inventaire de toutes
les APIs C++ restent ouverts. La revue des 1 090 groupes de duplication et
48 unités clang-tidy est consignée. Après redémarrage d'Ubuntu, la campagne
globale du 16 septembre sur `fd6c0c39` contre `4f1eb070` passe : 89/95 tests,
21 contrats et comparatifs, 29 variantes streaming identiques et 20 scénarios
d'avoidance. Trajectory mesure 833,7 / 850,4 ms (référence/candidat), contrôle
873,6 ms, limite 917,1 ms ; les six métriques restent conformes. Les seuils
sont inchangés et les deux campagnes négatives conservées. La récupération
des attentes bloquées ne détermine pas leur cause ni ne clôture REG-002.

Statut : ouvert. Les cinq racines publiques et d'implémentation existent, mais cela ne prouve
pas à lui seul que chaque responsabilité a migré.

Progrès du lot `planning-boundary` :

- la recherche, la composition, le stockage transactionnel et le raccordement du graphe de providers
  sont déplacés dans `native/src/planning/multi_domain` avec leurs headers publics et privés ;
- `planning/core/i_navigation_provider.h` porte le contrat de requête ; l'adaptateur SVO concret reste
  dans `navigation/providers/volume_navigation_provider.h`. Aucun nouveau type abstrait n'est ajouté ;
- les tests `multi-domain` et `motion-route` sont liés aux objets de leurs kernels sans l'agrégat
  produit ni les adaptateurs de navigation ; le validateur refuse les anciens chemins publics.

Le lot `ground-stream-boundary` déplace le lifecycle de `GroundNavigationStream` dans
`engine/streaming/ground` : capture/cache des tuiles, jobs, raffinement et publication.
`navigation/ground/topology` ne produit que des connexions géométriques, sans accès au planner.
La publication est une méthode privée de l'état existant, commune au build initial et au raffinement.
Validation : 58 tests natifs complets, 50 sans Ground/avoidance, bindings Java Linux/Windows,
6 tests d'intégration Minecraft et test isolé des portails sous Valgrind sans erreur ni fuite.
Cela ne ferme pas l'ensemble d'ARCH-001.

Le lot `kinematic-boundary` retire le dernier couplage explicite relevé ici entre générateur de
links cinématiques et mutation du planner. Navigation produit des candidats sur snapshots de
volumes ; Engine capture les sources et publie le lot dans une transaction. Le type de transition
et sa validation sont dans `planning/core`, séparés du moteur de graphe. CMake interdit désormais
les includes `planning/multi_domain` dans les backends Ground **et** Providers.

Le lot `world-boundary` déplace les 44 fichiers restants possédés par World de `navigation/`
vers `world/` : volumes, raycasting, clearance, hiérarchie, occupation, streaming, persistance,
requêtes spatiales et topologie. Headers publics, internes, sources, manifests et consommateurs
utilisent leur propriétaire réel, sans forwarding de compatibilité. Le validateur refuse les
anciens chemins dans les trois arbres. Cette étape ferme l'écart physique identifié pour World,
pas l'audit sémantique complet ni les autres dettes de ce registre.

La migration doit séparer les données et leur génération des opérations sur le graphe de recherche,
puis déplacer les propriétaires réels avec leurs dépendances CMake. Un déplacement de fichiers
laissant les mêmes couplages n'est pas une fermeture. Les routes, portails continus, actions,
annulations et transactions doivent conserver leurs tests et résultats.

La dépendance inutile Motion → Providers est retirée dans le lot `motion-boundary` : Motion
consomme le contrat de route de Planning. Le test `motion-route` se lie uniquement avec Foundation,
World, Planning et Motion pour rendre toute réintroduction de symboles providers/Engine visible.
Cela ferme cette dépendance particulière, pas ARCH-001 dans son ensemble.

Ce registre décrit des défauts constatés et leurs critères de résolution. Il complète
[`strat.md`](strat.md), sans remplacer les contrats du code ni les tests. Ce n'est pas un audit
exhaustif : l'absence d'une entrée ne prouve pas l'absence de dette.

<a id="kin-001"></a>

## KIN-001 — Certification cinématique et exécution encore partielles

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
très grands mondes et builds asynchrones. ORCA peut bloquer deux acteurs symétriques :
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
