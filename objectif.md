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
