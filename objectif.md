# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U03/U20
laissent les mouvements et requêtes physiques chez l'hôte. U04/U07 gardent
les couches communes/par profil et les quotas publics. Le backlog **17/22**
et le produit complet restent la cible.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context) et
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le transport ABI 11 expose les sources Ground/Volume, ports/transferts, profils
et corps. Le même catalogue natif compose les mouvements déclaratifs et
les modèles hôtes.

### Action courante — P39.2 — factories du registre statique C

#### Contexte et résultat visé

U05/U25 demandent des solveurs enregistrables complets, définis en C++ puis
exposés par les vrais bindings. Le [socle SearchQuery/SearchSpace C](docs/kernel.md#static-search-query-transport)
est disponible avec [ses preuves bornées](docs/build.md#static-search-query-transport).
Il transporte sources, avances, annulation, résultats et crédits natifs ;
il ne fournit encore que le registre intégré. Le backlog reste **17/22**.

Le noyau conserve SearchRegistry::add(SearchFactory) et SearchQuery. Une
factory crée un owner d'algorithme qui peut vivre après son registre ; elle
transfère/partage donc tout contexte retenu. Le C++ NavigationContext capture
les registres possédés. C et Java choisissent encore les modes intégrés dans
les profils/contextes. Le [tableau de parité](docs/build.md#binding-contract-coverage)
garde ce raccord et celui de la réparation incrémentale explicitement ouverts.

#### Prochaine action concrète

1. Lire le socle search_query.cpp et ses SourceScope/Source, puis les
   factories et consommateurs natifs. Établir comment un callback de
   factory obtient un emprunt du SearchSpace natif et comment la requête
   créée conserve son état, workspace et stubs. Le simple transport d'un
   graphe fourni par C ne constitue pas encore cet emprunt inverse.
2. Documenter avant code un protocole complet de factory/query : création,
   advances, annulation, rapport conservé, copie atomique et destruction.
   Revoir les sources primaires ci-dessous et compléter si le choix les
   dépasse. Comparer vtable de query, plugin C++ binaire et callback de
   score ; ce dernier ne couvre pas le contrat demandé. Définir précisément
   les callbacks de source et leurs jetons, sans exposition de pointeurs
   C++ opaques au Java ni copie complète du graphe.
3. Implémenter le registre C possédé sur SearchRegistry et ce protocole,
   avec setup borné, clés immuables et refus de remplacement. Ajouter une
   ouverture explicite avec registre au même owner RgnSearchQuery ; les
   appels historiques restent intégrés. La rétention des factories et
   requêtes doit empêcher de détruire des stubs encore appelables. Aucun
   registre ambiant, deuxième owner d'algorithme ou résultat synthétique.
4. Qualifier trois à cinq catégories C sur Windows/Linux : factory réellement
   appelée sur la source native, avances/copie et refus, durée de vie et
   réentrance/confinement, crédits/workspace/staging, invalidité/révisions.
   Une extension de test peut déclarer une capacité restreinte ; elle ne
   prouve ni l'optimalité de toutes les extensions ni la réalisation physique.
   Conserver les deux solveurs intégrés et leurs refus exacts.
5. Réutiliser les arbres et scopes de tools/test/DEVELOPMENT.md ; définir le
   nouveau scope avant les validations. Formatter et auditer les unités
   modifiées, archiver contexte/choix/preuves dans docs/, commiter et pousser
   les unités cohérentes. Remplacer cette action après sa qualification.

#### Décision P39.2.1 — protocole de factory, avant code

Retenir une définition C create/advance/copy/cancel/destroy. create et
advance publient leur snapshot de rapport : même une initialisation qui
prépare déjà des états ou une solution reste visible, sans appel VM depuis
report() noexcept. Les compteurs de source/travail/mémoire sont natifs ;
le compteur interne staleEntries est fourni cumulativement par l'extension.
 Chaque create
publie un userdata de requête distinct ; le wrapper implémente le SearchQuery
natif, conserve son rapport sans callback depuis report() noexcept et détruit
son état avant son workspace. Un état partiellement publié par create est
détruit même sur refus/exception. Ready d'ouverture
signifie owner publié, pas solution trouvée : le rapport peut porter un refus
terminal de create. destroy est nonthrowing ; une violation est contenue et
comptée par retirementFailures du registre, sans rejouer la destruction. Un registre C garde ses callbacks vivants
et refuse de fermer tant qu'un consommateur les retient. Le contrat C++ de
factory conserve sa liberté de partager/transférer son contexte.

La requête C déjà exposée reçoit un overload explicite avec registre. Les
fonctions d'algorithme accèdent au SearchSpace natif par jetons temporaires :
evaluate, expand vers un consommateur de transitions, exhaustion. Les scopes
existants de crédits/scratch sont partagés ; un consommateur de transition
reçoit son propre jeton sans accès récursif à la source. Pas de copie du
graphe. Le jeton d'algorithme et son scratch ferment immédiatement au retour
du callback, avant toute validation native qui pourrait rappeler des
métadonnées hôtes. La vérification du but reçoit un emprunt interne distinct.
Exhaustion protège aussi la source contre une entrée récursive. Un scope d'avance limite les expansions demandées par la tranche.

Un workspace monotone par requête est borné par SearchLimits.maximumBytes,
partagé avec scratch et staging de copie du wrapper. Les allocations du
workspace restent valides jusqu'à destroy ; le scratch expire au callback.
Les contrôleurs fixes et allocations VM/hôtes restent explicitement hors
payload, sans borne agrégée revendiquée. Les refus ignorés sont latched.
Le wrapper compte ses opérations/source et vérifie statuts, révision, bornes
états/file, résultat fini, forme du chemin et but terminal. Cela ne prouve ni
l'optimalité ni chaque arc d'une extension arbitraire ; les contrats de
source/coûts et l'admission physique native restent obligatoires.

Adapter un callback est O(1), hors génération du jeton sous contention et
calcul hôte. Énumérer D transitions coûte O(D) avec stockage externe au
wrapper, sans table de voisins retenue. Copier P étapes est O(P) temps et
O(P) staging borné, plus la vérification du but et l'algorithme hôte.
Setup N factories/K octets de clés : O(N+K) stockage standard hors payload ;
lookup hash moyen O(K), pire O(N*K). Aucun gain mesuré annoncé.

Alternatives : plugin C++ binaire (ABI compiler/VM non transportable),
callback de score (pas un solveur), rapport VM appelé depuis noexcept
(frontière d'exception fragile), registre global (sélection implicite),
mémoire opaque supposée gratuite (quota mensonger). Les trois sources ci-dessous
ont été relues avant ce choix : OMPL pour l'owner de solveur et sa terminaison,
Boost pour les rôles source/heuristique/visiteur, Linker pour l'ABI, la durée
des stubs et les exceptions. Aucune ne prouve la sûreté de l'adaptateur.

#### Limites et continuité obligatoires

Ce lot n'achève pas U25 : le registre doit ensuite être sélectionnable dans
les contextes/profils et exposé à Java avec les mêmes propriétaires. La
réparation demande son propre contrat de session sur graphes immuables et
change sets partagés ; ne pas la simuler par une recherche statique relancée.
Le smoothing et le catalogue autonome gardent leurs écarts dans remaining.md.

Les mouvements restent déclarés par l'hôte. Les algorithmes intégrés ne sont
pas recopiés en Java. Les validations géométriques/physiques et l'admission
restent dans leurs propriétaires natifs, même quand le chemin provient d'une
extension. Un rapport de recherche n'est pas une autorisation de mouvement.

Une erreur callback/limite ignorée reste terminale pour la recherche concernée.
L'original de crédit n'est pas renouvelé par avance ou copie. Les coûts,
IDs/actions, statuts et révisions restent les mêmes que ceux du noyau. Préciser
les allocations natives comptées et les coûts VM/hôtes hors comptes, sans
revendiquer une borne agrégée ou du temps mural pour un callback coopératif.

#### Sources initiales et choix restant à formaliser

Architecture déléguée, pas de nouvelle porte d'approbation. Aucun format de
factory C n'est encore arrêté ; les lectures suivantes contraignent le choix :

- [OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html) :
  état de solveur et cycle de vie distincts du problème ; modèle continu,
  ne prouve pas nos IDs discrets ni notre objectif exact.
- [Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html) :
  source/graphe, heuristique et visiteurs sont des rôles différents ; aucune
  dépendance ni reprise de source envisagée pour cet adaptateur.
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  correspondance ABI, confinement et durée des upcalls ; exceptions contenues.
- [Koenig, Likhachev et Furcy, LPA*](https://idm-lab.org/bib/abstracts/Koen04a.html) :
  réutilisation de l'état à travers les changements, distincte de la statique.
