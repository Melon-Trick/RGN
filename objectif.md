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
les modèles hôtes. Le DSL existe en C++ ; la façade Java ne constitue pas
un second moteur et ne doit pas contenir une copie des algorithmes natifs.

### Action courante — P39.4b.2 — registre et factories Java dans les chaînes

#### Contexte et résultat visé

U05/U25 imposent les stratégies extensibles dans les mêmes chaînes natives et
Java. La [source/query publique](docs/kernel.md#public-static-query), le
[protocole FFM](docs/kernel.md#static-search-ffm), le
[raccord C capturé/par couche](docs/kernel.md#navigation-search-registry) et le
[registre/factories Java direct](docs/kernel.md#public-static-registry) existent.
Le [raccord Java capturé](docs/kernel.md#captured-java-search-registry) conserve
maintenant registre/stubs et diagnostic propre au plan dans les trois créateurs.
Ses décisions et alternatives sont archivées dans
[docs/architecture.md](docs/architecture.md#captured-java-search-registry), ses
[19 validations ciblées par OS](docs/build.md#captured-java-search-registry) dans
leur propriétaire. Ce lot ne ferme pas les parcours physiques personnalisés,
les clés par couche, T172 ou le backlog **17/22**.

NativeNavigationContext possède une racine SearchRegistry jusqu'au destroy C
réussi. NativeAgentPlanRequest emprunte le registre à open/openSession et transmet
un HostCallbacks propre au plan. NativePlan retient racine et Diagnostic et
réutilise ce diagnostic pour ses opérations natives, avec rollback d'emprunt si
le registre de suivi refuse. La session utilise ce même plan. Les profils ne
possèdent pas de callbacks et ProfileRouting.search accepte déjà une clé.
Les causes de query et retirement sont distinctes ; aucune cause globale du
registre ne doit contaminer une autre recherche.

Écart de composabilité confirmé : SearchRegistry::create C++ accepte les mêmes
SearchSpace/WorkBudget/ressource et permet un décorateur de solveur existant.
SearchAlgorithm.Context Java expose source/scratch/workspace, mais ne permet
pas encore cette délégation native. SearchQuery.open depuis un upcall public
est correctement refusé par CallGuard. Les trajets qualifiés du dernier lot
emploient les solveurs intégrés dans le registre sélectionné ; les factories
Java de ce lot vérifient sélection, refus et ownership, pas une recherche générale.
Ne pas présenter ces preuves comme la fermeture de cette action.

#### Prochaine action concrète

1. Concevoir puis implémenter la délégation d'une factory vers un solveur natif
   existant, sans nouveau budget, copie de graphe, solveur Java ni relâchement de
   CallGuard. Partir de SearchRegistry/SearchQuery, SourceScope et AlgorithmQuery :
   préciser propriétaire des queries déléguées, source/work/ressource partagés,
   caps des enfants et agrégats, tokens et récursion, snapshots/copie atomique,
   annulation, erreurs et retirement avant libération du workspace parent.
   Comparer les mécanismes existants, documenter alternatives/limites et trois
   sources indépendantes avant code. Une restriction aux stratégies intégrées
   ne doit pas être masquée comme une parité totale des factories C++.
2. Exposer ce service dans les stubs FFM générés et SearchAlgorithm.Context.
   Réutiliser le contrat natif et les owners/diagnostics actuels. Une factory
   Java doit pouvoir composer le vrai solveur C++ dans les contextes capturés,
   plutôt que fournir un témoin à un arc ou copier un ranking en Java. Contrôler
   explicitement les durées des vues et états quand le parent est retiré.
3. Exposer les clés commune/profil/requête via les entrées C existantes
   AssembleWithSearchKeys/ResolveSectionsWithSearchKey et le résolveur canonique.
   Garder ProfileRouting.search, choix de réparation, snapshots/origines/permissions.
   Une clé absente n'a aucun fallback, une requête sans permission STRATEGY refuse,
   Found ne donne aucune autorité. Les profils restent des valeurs.
4. Qualifier trois à cinq catégories : composition réelle, validité/refus,
   quotas/crédits, ownership/confinement/callbacks et publication. Les parcours
   Ground/Volume/mixte avec factory personnalisée doivent atteindre commandes et
   reçus via le driver physique existant. Conserver aussi les refus de physique
   et les usages du solveur intégré ; ne pas réduire ce lot aux graphes jouets.
5. Fixer le scope dans tools/test/DEVELOPMENT.md avant validation. Outils,
   arbres et bibliothèques existants, compilation hors ligne, tests ciblés
   Windows/Linux. Pour les changements C++ : format épinglé et audit de nommage
   des unités touchées, fichiers non parsés signalés. Archiver dans docs/,
   commiter/pousser les unités cohérentes. Cette action ne se ferme qu'avec
   tous ses raccords et preuves ; l'objectif global demeure actif.

#### Contraintes et continuité

API native C++ autoritative, ABI 11 additive, anciens records inchangés. Pas de
registre de stubs dans les profils de données ou de callbacks affaiblissant la
physique. Les caps de wire, snapshots visités et états VM ne sont ni les crédits
natifs ni le RSS complet. Scratch, workspace et sorties ont des durées/quota
séparés. Les refus ignorés restent latched, aucun retry ni grant implicite.

SearchRegistry::create peut rendre une query dont le snapshot est déjà en échec.
Le plan initial planning le propage à advance : les tests doivent observer ce
cycle et libérer les handles, sans déplacer la création pour forcer un refus à
open. Acquérir les emprunts avant de réinitialiser les erreurs de callbacks.

Réparation personnalisée, smoothing extensible et catalogue autonome gardent
leurs écarts propres dans remaining.md. L'action n'annonce ni ces capacités
ni tout le DSL fini. Aucun nouveau propriétaire concurrent des plans/sessions.
L'édition utilisateur docs/edgn/steering.txt reste hors modifications et index.

#### Sources initiales à relire et compléter

- [Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
  [Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
  et [MemorySegment](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html) :
  stubs, upcalls, scopes, confinement et exceptions ; un seul écosystème.
- [Core Guidelines R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r1-manage-resources-automatically-using-resource-handles-and-raii) :
  scope/retirement explicite ; analogie C++, pas une preuve de nos arenas VM.
- [OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html) :
  séparation problème/état/terminaison, pas une preuve de nos coûts discrets.
- [Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html) :
  graphe/coût/heuristique/visiteur séparés ; aucun solveur à recopier en Java.
