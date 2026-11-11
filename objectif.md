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

Le [service C de délégation](docs/kernel.md#native-search-delegation) compose
maintenant les mêmes SearchRegistry/SearchSpace/WorkBudget/ressources PMR,
y compris les factories personnalisées imbriquées. SearchDelegation est un
composant privé d'AlgorithmQuery, sans owner public concurrent ; tokens et IDs
bornent les accès. Nombre/profondeur/clé, partition états/file, bytes/crédits
communs et tranche transmise aux initialisations sont explicites. La copie
ne crée ni n'avance de recherche. [Décisions/sources](docs/architecture.md#native-search-delegation)
et [15 tests C ciblés par OS](docs/build.md#native-search-delegation) sont archivés.

L'écart Java demeure : SearchAlgorithm.Context expose source/scratch/workspace,
mais pas encore ce service ; les nouveaux stubs ne sont pas générés. Le downcall
public SearchQuery.open depuis un upcall reste à juste titre refusé par CallGuard.
Le raccord aux chaînes physiques personnalisées et les clés par couche restent
requis. Aucun témoin à un arc ni parcours avec mode intégré seul ne ferme cette
action. Le produit complet, T172 et le backlog **17/22** restent la cible.

#### Prochaine action concrète

1. Générer les six nouveaux exports C et RgnSearchDelegationLimits dans les
   stubs FFM existants, vérifier signatures/tailles sur Windows/Linux avec
   jextract/JDK locaux et ABI 11. Exposer une création Java explicite sous les
   trois limites natives, sans changer le sens de SearchRegistry.create existant
   (délégation désactivée). Les slots Java restent distincts du nombre d'enfants
   natifs et des bytes/work. Aucun second solveur, budget ou registre implicite.
2. Définir et implémenter le contrat de délégation de SearchAlgorithm.Context
   depuis ces services. Partir des owners/Diagnostic/Entry/lease et de
   SearchCallback.pause/resume existants ; documenter alternatives/limites et
   trois sources indépendantes avant code, sans nouvelle approbation d'architecture.
   Point à traiter : l'enfant est possédé par C jusqu'au retirement du parent,
   alors que State.cancel/close sont sans contexte/token. Évaluer une vue
   empruntée distincte de State, avec snapshots possédés et méthodes nécessitant
   le Context actif du même Entry ; ne pas inventer un free ni rendre un ancien
   token vivant. La factory Java doit composer le vrai solveur C++ dans les
   contextes capturés, pas un témoin à un arc ou un ranking Java recopié.
   Read/advance/copy/cancel, héritage de tranche, erreurs latched, cap wire,
   publication atomique, fermeture/refus et aliases expirés restent à qualifier.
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
