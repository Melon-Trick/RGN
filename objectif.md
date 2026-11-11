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
leur propriétaire. Le raccord de délégation ci-dessous complète ses parcours
physiques personnalisés ; les clés par couche, T172 et le backlog **17/22**
restent ouverts.

NativeNavigationContext possède une racine SearchRegistry jusqu'au destroy C
réussi. NativeAgentPlanRequest emprunte le registre à open/openSession et transmet
un HostCallbacks propre au plan. NativePlan retient racine et Diagnostic et
réutilise ce diagnostic pour ses opérations natives, avec rollback d'emprunt si
le registre de suivi refuse. La session utilise ce même plan. Les profils ne
possèdent pas de callbacks et ProfileRouting.search accepte déjà une clé.
Les causes de query et retirement sont distinctes ; aucune cause globale du
registre ne doit contaminer une autre recherche.

Le [service C de délégation](docs/kernel.md#native-search-delegation) compose
maintenant les mêmes SearchRegistry/SearchSpace/WorkBudget/ressources PMR,
y compris les factories personnalisées imbriquées. SearchDelegation est un
composant privé d'AlgorithmQuery, sans owner public concurrent ; tokens et IDs
bornent les accès. Nombre/profondeur/clé, partition états/file, bytes/crédits
communs et tranche transmise aux initialisations sont explicites. La copie
ne crée ni n'avance de recherche. [Décisions/sources](docs/architecture.md#native-search-delegation)
et [15 tests C ciblés par OS](docs/build.md#native-search-delegation) sont archivés.

La [façade Java déléguée](docs/kernel.md#java-search-delegation) expose maintenant
SearchRegistry.create(Limits, DelegationLimits) et Context.delegate. La vue
Delegate emprunte l'enfant C : snapshots de valeurs, opérations sous le Context
actif du même Entry, aucun close/free autonome. Les contextes sont suspendus
pendant les upcalls imbriqués ; la copie reste sérialisée jusqu'à la fin du sink.
NativeSearchQuery réactive aussi son diagnostic pendant les opérations tardives,
comme NativePlan. [Choix et sources](docs/architecture.md#java-search-delegation),
[27 invocations JVM ciblées par OS](docs/build.md#java-search-delegation).

Les parcours statiques Ground/Volume/mixte personnalisés atteignent les commandes,
reçus et arrivée avec les vrais solveurs C++ et leurs refus physiques. La
publication atomique, quotas et durée des vues sont qualifiés dans leur lot.
L'écart restant de cette action est l'exposition complète des clés par couche
commune/profil/requête dans le résolveur existant. Ne pas fermer P39.4b.2 en
réduisant ce contrat au seul ProfileRouting.search, ni qualifier tout le DSL.

#### Prochaine action concrète

1. Auditer NavigationSections, assemblage commun/profil, builder fluide,
   NativeNavigationProfile/ProfileCompositionWire et résolutions de requête.
   Les fonctions C AssembleWithSearchKeys/ResolveSectionsWithSearchKey sont
   déjà générées ; vérifier leurs vrais consommateurs et caps avant d'ajouter
   une API. Documenter chaque décision, alternatives, limites et trois sources
   indépendantes avant code, sans nouvelle approbation d'architecture.
2. Exposer les clés de recherche sur les trois rôles via le résolveur canonique.
   Réutiliser les catalogues/valeurs existants ; les enums restent les ensembles
   fermés des modes intégrés, pas un catalogue universel. Préserver les anciennes
   entrées, ProfileRouting.search et la séparation choix statique/réparation.
   Aucun profil ne devient propriétaire de callbacks/registre et aucune clé
   absente ne reçoit un fallback. Ne pas ajouter un second pipeline de résolution.
3. Vérifier aussi la lecture des configurations/snapshots/origines : une clé
   personnalisée doit rester observable sans être rabattue sur un enum intégré.
   Conserver versions immuables, permissions, quotas clés/wire/travail et refus
   sans publication partielle. Une requête sans permission STRATEGY est refusée ;
   une clé statique ne remplace ni ne renouvelle le solveur/grant de réparation.
4. Qualifier trois à cinq catégories : précédence commune/profil/requête,
   validité/permissions et clé absente, ressources/crédits, ownership/origines,
   publication/parcours physiques. Utiliser les factories Java déléguées et les
   drivers Ground/Volume/mixte existants, sans solveur ou physique recopiés.
   Comparer aux usages intégrés et préserver les refus de physique.
5. Fixer le scope dans tools/test/DEVELOPMENT.md avant validation. JDK/jextract,
   arbres et bibliothèques existants, hors ligne, tests ciblés Windows/Linux.
   Si C++ change : format épinglé et audit ciblé, fichiers non parsés signalés.
   Archiver le résultat dans docs/, commiter/pousser les unités cohérentes.
   P39.4b.2 ne se ferme qu'avec toutes les clés/raccords/preuves ; ensuite reprendre
   les autres écarts T172 et le backlog global, sans réduire l'objectif.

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
