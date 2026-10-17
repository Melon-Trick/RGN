# Ground : raffinement des détours au repos exact

17 octobre 2026, base `eddd21826fab9486ad0e45b90ba36448e5de93d9`.
PLAN-001 reste partiel. Ce correctif rend admissibles certaines commandes fines
que le catalogue à pleine amplitude ne pouvait pas produire. Il ne résout pas
la congestion générale ni les accès fermés par des corps déjà stationnés.

## Défaut et contrat

Le catalogue natif conservait un arrêt collectif sûr lorsque ses six détours
à pleine amplitude étaient tous refusés. Un groupe exactement au repos peut
pourtant posséder une commande plus petite respectant les mêmes limites et
certificats. Le zéro est alors un ancrage admissible ; cela ne vaut pas pour
un corps portant une vitesse ou une accélération.

Les propositions ordinaires de **tous** les participants passent toujours avant
les six détours historiques. Leur sélection complète est conservée. Seulement
si tous les corps observés sont au repos exact et que les premières commandes
retenues restent nulles, les directions encore disponibles sont raffinées par
moitiés. Chaque commande repasse l'enveloppe dynamique, l'intégrateur commun,
la réentrée sur sa route, le freinage complet, le terrain et les certificats
contre les autres corps. La publication conserve le contrôle atomique existant.
Les indices en attente sont compactés dans leur buffer existant.

La proposition privée distingue **direction disponible** et **commande valide
à cette amplitude**. Une réentrée refusée à pleine amplitude peut encore être
valide plus finement ; ce refus ne certifie jamais le mouvement refusé.
Un premier candidat qui ne distinguait pas ces états a été retenu comme preuve
négative : ancien SDK rouge, premier candidat rouge, contrat réparé vert sur
36 variantes de couloir étroit. Les témoins rouges s'arrêtent au premier échec ;
ils ne démontrent pas 36 refus distincts. La régression permanente ajoute 72 variantes
poche/couloir, en plus des 36 arrivées historiques autour d'un corps immobile.
Les axes, signes, échelles et ordres varient ; l'oracle géométrique des sphères
est indépendant du certificat natif et les dynamiques sont contrôlées séparément.
Le couloir est un support synthétique de positions admissibles ; ce témoin privé
ne qualifie pas à lui seul un nouveau couloir Recast ni la physique d'un hôte.

Aucun mode public, ABI, réglage métier, défaut, seuil de sécurité ou quota n'est
ajouté ou augmenté. Les moitiés sont une coordonnée de recherche numérique ;
elles ne remplacent pas la vitesse choisie par l'utilisateur. Les interruptions,
refus de capacité, budgets et prévisions déjà sûres gardent leurs contrats.
L'arrêt se produit au quota existant, en l'absence de candidat représentable
ou quand l'arrondi ne permet plus de diminuer le scalaire.

## Replays collectifs retenus

Quatre paires Linux GCC13 Release :64 acteurs, grille et préparation 3 Mio
**explicitement configurées**, observation
3 600 pas / 60 s avec `--observe-stalls`. Le défaut omis de 2 Mio continue de
refuser cette préparation. Les deux autres comparaisons varient l'ordre ou la
pose ; leur référence propre est réellement exécutée.

| Scène / famille publique | Événements avant → après | Fins observées au repos avant → après |
| --- | ---: | ---: |
| Originale, Hermite (1) | 36 → 36 | 38 → 40 |
| Originale, spline naturelle (9) | 38 → 38 | 58 → 58 |
| Ordre inversé, Hermite (1) | 31 → 31 | 33 → 33 |
| Rotation 90° / translation (48, −24), spline naturelle (9) | 16 → 16 | 26 → 26 |

Les quatre audits continus et gardes **par participant** passent : aucun événement
ni état terminal historique perdu. Les alertes restent présentes ; les quatre
verdicts de navigation restent **failed**. Les deux fins supplémentaires sont
tardives, après alerte : elles ne deviennent pas des événements `arrival_s`.
Les quatre paires64 Windows et leur parité C/Java ne sont pas qualifiées par ces runs.
Ces comparaisons ne démontrent pas une invariance aux transformations ; les
résultats des références diffèrent déjà selon l'ordre et la pose.

Sur l'originale en mode 1, le travail cumulé de prévision augmente de
5 496 145 à 7 430 961 pas et de 30 396 701 à 44 130 812 contrôles de paires ;
le pic retenu reste 437 584 octets. En mode 9 : 5 174 024 → 5 175 446 pas,
22 458 952 → 22 471 378 paires, pic 436 816 octets inchangé. Aucun refus du
quota par admission n'apparaît dans ces quatre runs. Un coût plus élevé pour
obtenir une commande supplémentaire n'est pas un gain de performance.

## Architecture et complexités

Le contrat de proposition reste dans `motion/avoidance/intents/stopping_detour.h`.
La génération appartient à `stopping_detour.cpp` ; la stratégie de prévision
possède sélection, admission et composition du groupe dans `stopping_forecast.cpp`.
Le dispatch typé immuable existant sélectionne cette stratégie. Aucun algorithme
dans les consommateurs Studio/C/Java, aucune nouvelle arborescence ni shim.

Commentaires détaillés au point d'implémentation : N participants, B bloqués,
D directions, K niveaux représentables (pleine amplitude comprise), F proposition/capture/rollout,
C certificat complet d'une paire, T contrôle d'interruption. Catalogue secondaire
avant **O(B D (F + N C + T))**, après **O(N + K B D (F + N C + T))** ; les
réparations de l'enveloppe, callbacks et coûts de terrain ne sont pas constants
implicites. Le raffinement scalaire ajoute O(1) arithmétique, mais sa vérification
coûte O(1 + E), E étant l'enveloppe et sa projection/lattice. La mémoire ajoute
O(1) bookkeeping ; les index réservés restent O(N), le candidat O(P) points/états
et les identifiants O(M), hors cache commun. Croissance, allocations, destructions
et libération des propriétaires immuables ne sont pas annoncées O(1).

Trois unités strictes passent ; les fonctions de production nouvelles/modifiées
ont une complexité cognitive au plus 13. `improveStops`, inchangée, reste à 29 :
ARCH-001 reste ouvert et ce résultat ciblé ne certifie pas toute l'architecture.
Les oracles de dynamique et de géométrie de la fixture sont séparés de sa préparation :
complexité cognitive 4 et 6 ; orchestration 28 → 18, sans retirer d’assertion.

## Qualification ciblée

GCC 13 et Clang 22 passent les cinq unités concernées et les contrats physiques
complets. Le SDK Linux est une substitution **ciblée** de deux membres uniques
à l'archive immuable acceptée `5db7aa25…`, pas une compilation globale neuve.
Production gelée : archive `42fc5c98…`, rapporteur `1013b49a…`. La seule extraction
ultérieure des oracles de test est requalifiée séparément ; elle ne change pas
ces binaires de production.

Windows : **84/84 contrats uniques** dans l’union des scopes `nearby-arrivals`,
`coordination` et `reactive-arrival`, puis Gradle `check nativeTest build
verifyPublication` passent. Le desktop est compilé ; aucune session GUI globale
qualifiée. L’ajout final d’un include direct à la fixture est recompilé et son
contrat repasse 1/1 ; GCC/Clang et lint strict de la fixture finale passent aussi.
Le scope couvre Recast édité aller/retour, réservations, formations, capsules et
anciens consommateurs sélectionnés. Ce résultat ne devient pas 440/440 global.

Les **21 anciens contrats et 21 comparatifs chronométrés** passent le framework
`tools/test/regression`, mêmes workloads/baselines et contrôles de référence,
aucune autre campagne lourde simultanée. Vingt entrées sont bit-identiques
(dix-neuf exécutables distincts, alias `link-publication` compris). Seul
`avoidance` change : médianes 99,936 → 102,850 ms, garde existant passant.
Métriques fonctionnelles et ressources contrôlées sont conservées ; aucun gain
CPU attribué au correctif.

Deux profils valides sur l’originale64/mode1 : `perf cpu-clock:u`,499Hz,
DWARF65528, aucun bloc perdu signalé ni symbole inconnu. Tous les champs natifs
hors durées sont identiques au run non profilé de chaque rôle ; seuls77 champs
de durée diffèrent (requêtes, build, étapes Ground, dernier audit/pas).
La première capture candidate a perdu un bloc : elle reste **invalide** et
conservée avec son log/rapport. Seul le candidat est reprofilé avec16Mio de
buffer au lieu de4Mio ; `perf` est exécuté comme root WSL pour ce mmap, sans
modifier de sysctl global. La référence valide initiale est conservée.
Le changement de buffer/privilège et l’instrumentation excluent une conclusion
de vitesse à partir de ces captures.

| Fonction, coût inclusif échantillonné | Référence | Candidat |
| --- | ---: | ---: |
| Prévision `stopping` | 48,05% | 59,63% |
| Génération `stoppingDetourCommand` | 23,11% | 37,61% |
| Capture du contrôleur | 4,12% | 5,91% |

Ne pas sommer ces coûts imbriqués. Les fonctions inlinées peuvent ne pas avoir
de frame propre ; zéro dans l’index n’établit pas leur absence. La génération
et ses consultations du contrôleur sont une piste mesurée, à examiner sous
contrat avant une optimisation distincte. Largeur = période CPU échantillonnée
dans chaque capture, hauteur = profondeur de pile, couleur = identité visuelle,
sans gravité ni comparaison absolue de vitesse.

[Flamme de référence interactive](reference-flamegraph.svg) ·
[Flamme candidate interactive](candidate-flamegraph.svg).
Les quatre PNG ont été inspectés. Les cartes natives emploient les mêmes axes :
turquoise = arrivée sans alerte, rouge = alerte conservée, orange = non terminé,
pointillé = région finale. Les compteurs événementiels et terminaux sont distincts.

![Fins observées au repos ; les alertes restent présentes.](terminals.png)

![Événements d’arrivée inchangés ; aucun succès de navigation inventé.](events.png)

![Aperçu de l’attribution CPU candidate ; ce n’est pas un comparatif de vitesse.](candidate-flamegraph.png)

[Qualification structurée](qualification.json) · [Archive de preuves](evidence.tar.xz) ·
[Index SHA256 vérifié à la relecture](evidence-index.json).
Les recettes adaptées aux builds conservés, sources, scènes, rapports natifs,
JUnit, mesures et preuves négatives sont archivés. Les SDK et raw `perf.data`
restent dans les chemins Linux gelés déclarés, sans binaire publié dans ce rapport.

## Limites et prochaine action

Le maintien doit concerner tout le groupe ; un participant mobile distant inhibe
le raffinement. Un mouvement fin sûr ne garantit pas de sortie de poche, ni de
progression collective universelle. Il ne construit pas de chemin autour d'une
occupation terminale. Reprendre la guidance spatiale et les dépendances de parking
sous contrats natifs partagés, puis la matrice locale historique à 27 entrées et
les autres grandes réservations ; conserver chaque réussite, les alertes et les
refus. Corps inclinés/mixtes, parité C/Java des topologies à huit et physique hôte
restent ouverts. Les huit optimums CBS exacts conservent le
[périmètre de livraison accepté](../../../../docs/cbs_delivery_scope.md).
