# Lecture logique des points de réservation — 18 octobre 2026

L'index de trajectoire utilise désormais `ReservationPointReadView`, un contrat
privé de lecture par valeur. Ses consommateurs ne dépendent plus d'un pointeur
contigu de `NavigationTimedPoint`. L'adaptateur intégré emprunte encore le
stockage brut ; **aucun stockage compact ni gain mémoire n'est livré dans ce lot**.
Le stockage plat exact de 20 octets reste la prochaine intégration, avec son
propriétaire et son admission mémoire.

## Contrat et architecture

Le propriétaire conserve la source immuable, vivante et à adresse stable pendant
les emprunts. Taille, lecture, copie et construction sont O(1), avec O(1) mémoire
retenue, sans allocation, callback, construction de temps ou calcul flottant.
Chaque accès rend un point logique par valeur ; tous les points et leurs champs
primitifs restent présents. `borrowedStorage()` est seulement un témoin opaque
pour les tests de durée de vie, sans promesse de contiguïté ou d'identité de cache.

L'index consomme ce contrat de données ; il conserve son constructeur brut et
ses politiques de délai, maintien terminal, contact et certificats. La capture
CBS continue d'emprunter les horaires : identité, ordre, déplacements, nombre
d'allocations PMR et travail chargé restent vérifiés par les fixtures existantes.
Une assertion permanente interdit de rendre une référence au stockage depuis
l'accès logique. Aucune nouvelle famille d'algorithmes ni dispatch n'est ajouté.

Les layouts Clang 22 Linux x64 avant/après conservent les tailles et offsets :
index 56 octets, vue temporelle 32, conteneur du cache 32. La nouvelle vue occupe
16 octets, comme le `span` qu'elle remplace. Cela ne qualifie pas tous les ABI
privés sur toutes les plateformes. Les interfaces publiques C++/C/Java,
le schéma, les valeurs par défaut et les quotas ne changent pas.

## Cinq catégories de validation

| Catégorie | Preuve retenue |
| --- | --- |
| Contrat, ownership et revue | Cinq contrats ciblés Windows, captures/paires sans copie ni allocation ajoutée, 24 variantes historiques de frontière après délai ; layouts et revues Clang 22 ciblées avant/après passent |
| Consommateurs natifs et publics | 105 contrats Windows et 105 Linux, avec CBS exact/borné, réservations, Engine, Studio, corpus Recast incrémentaux édités aller/retour, gardes C/Java ; FFM et publication locale passent |
| Exécution Ground | 18 scènes par plateforme, neuf admises, 96 arrivées sûres ; 27 rapports natifs identiques à la référence hors durées, 82 296 contrôles natifs des tubes par plateforme |
| Livraison CBS bornée | Huit catalogues / 192 arrivées sûres par plateforme, facteur 1,25 et plafonds explicitement choisis de 1 s / 64 Mio consommés et vérifiés, sans modification des scènes |
| Coût et attribution | 21 entrées de benchmarks : 20 conservent leurs preuves par identité exécutable, navigation-engine est remesuré ; quatre préparations réelles contrôlées et quatre profils sont détaillés ci-dessous |

Le premier rapport Windows complet conserve son statut **failed** : ses 105 tests
natifs passent, puis Spotless refuse des chemins Linux réutilisés par Gradle.
La suite Java entière et la publication passent ensuite dans un répertoire
isolé, puis avec l'isolation devenue le défaut. Cette correction d'outillage est
livrée séparément par `9a39073e` ; [rouge/vert et limites](../gradle-default-isolation-20261018/README.md).
Le rapport initial n'est pas réécrit. Linux passe tests natifs et Java dans son
même rapport. Le desktop Windows est compilé ; aucune session GUI interactive
n'est qualifiée, et le build Linux headless ne possède pas cette cible desktop.

## Mesures contrôlées et profils

Les archives natives et rapporteurs courants sont figés après compilation ;
leurs SHA-256 et ceux des sources figurent dans `qualification.json`. Les vingt
exécutables de référence sont reliés avec leurs objets et dépendances conservés,
puis comparés à leurs SHA historiques. Sur 21 entrées, seule navigation-engine
change : son contrat absolu et ses huit tours référence/candidat/contrôle passent
(médianes de processus 39,016 / 37,030 ms). Les distributions se recouvrent ;
ce lot ne revendique aucune accélération générale.

Les quatre préparations utilisent les mêmes scènes et plafonds que la référence
`ff462dda`, un CPU fixé, warmup et huit tours alternés. Le garde commun conserve
10 % ou 5 ms de marge ; les contrôles de référence symétriques et les durées de
processus passent également. Médianes natives `catalog_ms` :

| Préparation | Référence (ms) | Vue logique (ms) | Écart observé |
| --- | ---: | ---: | ---: |
| Grille à huit | 373,770 | 373,031 | −0,20 % |
| Périmètre à seize | 834,952 | 834,330 | −0,07 % |
| Grille à seize, refus conservé | 875,034 | 928,762 | +6,14 % |
| Grille à 64, refus conservé | 970,541 | 978,800 | +0,85 % |

La hausse mesurée sur la grille à seize reste sous le garde conservé ; elle
n'est ni masquée ni présentée comme un gain. Les distributions et leurs contrôles
sont archivés. Une campagne finie ne démontre pas une borne de latence générale.

Les quatre captures `perf` utilisent GCC 13 Release, `cpu-clock:u` à 499 Hz,
DWARF 64 K et FlameGraph figé. Elles attribuent le coût de la préparation à seize,
de son exécution complète, et des refus grille à seize/64. Les faits natifs hors
CPU doivent rester identiques entre exécution ordinaire et profilée. L'absence
d'un symbole inline ne signifie pas un coût nul ; les pourcentages inclusifs
se recouvrent et ne s'additionnent pas. Voir `profiles/summary.json` dans l'archive
pour les statistiques et les identités exactes.

L'inspection des quatre graphes montre surtout la construction des horaires :
`buildMotionSchedule` occupe 82,2 % de la préparation périmétrique à seize,
84,8 % de la grille à seize et 86,8 % de celle à 64 (pourcentages inclusifs).
Le scheduler CBS occupe respectivement 7,5 %, 7,0 % et aucun échantillon nommé
sur le refus à 64. Le prélèvement des trajectoires et `canStopAtEnd` sont des
consommateurs dominants de ces horaires ; les graphes orientent donc la suite
vers les propriétaires de prévisions et leurs lectures partagées. Ce sont des
attributions de cette campagne, sans preuve d'accélération possible ni coût nul
pour les symboles inlinés. Aucun échantillon inconnu ni perte n'est signalé ;
les quatre exécutions profilées conservent les faits hors CPU.

![Trajets et vitesses natifs](ground16.png)

Rapports natifs du périmètre à seize : bande = horaire initial alloué, ligne =
trajet exécuté, rond = départ, étoile = arrivée. Les bandes ont une largeur
illustrative, elles ne représentent pas un tube de sécurité. « Recalage » à
t = 0 désigne l'allocation initiale du catalogue. Vue logique sur stockage brut,
paramètres de la scène conservés ; axes spatiaux à la même échelle.

## Limites et prochaine action

Les trois grilles Ground à seize refusent toujours leur million de contrôles ;
les six scènes à 64 refusent encore pendant préparation ou placement. Les huit
grands optimums CBS exacts restent non résolus et hors critères de clôture
[acceptés](../../../../docs/cbs_delivery_scope.md). Aucun succès, refus ou budget
n'est réinterprété ; `remaining` conserve 108 cases cochées / 104 ouvertes.

Raccorder ensuite le propriétaire de prévisions au format plat bit-exact, sans
copie brute transitoire non admise. Qualifier les pics de croissance et le
chevauchement des générations, sortie publique brute, annulations, observations
par pas, stamps et délais. Les quotas restent des nombres de points logiques.
La suppression affine avant délai et le prototype par séries restent exclus
pour les raisons conservées dans le [diagnostic](../forecast-representation-20261018/README.md).
Les autres consommateurs physiques, la revue SRP globale et les diagnostics
IndexedAdjacency hérités restent sous ARCH-001/LINT-002.

`validation.tar.xz` conserve les recettes, sources, rapports, contrôles, traces
pliées et images ; `manifest.json` vérifie chaque membre après réouverture.
Archive vérifiée : 554 membres, 6 358 448 octets, SHA-256
`da51a9da16f06c06eb7437ce7b3b09fb85fd9451cf05a695cd067b47ee8475b1`.
Les binaires et `perf.data` restent locaux. Les rapports WSL sont produits sous
`/tmp`, puis copiés à terminaison. Les preuves héritées sont explicitement
distinguées des nouvelles exécutions ; aucun passage global du dépôt n'est annoncé.
