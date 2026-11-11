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

### Action courante — P39.4b.2 — registre et factories Java dans les chaînes

#### Contexte et résultat visé

U05/U25 imposent les stratégies extensibles dans les mêmes chaînes natives et
Java. La [source/query publique](docs/kernel.md#public-static-query) expose
les solveurs intégrés et leurs contrôles, avec [douze invocations ciblées par OS](docs/build.md#public-static-query).
Le [protocole FFM](docs/kernel.md#static-search-ffm) et le
[raccord C capturé/par couche](docs/kernel.md#navigation-search-registry) existent.
Le [registre/factories Java direct](docs/kernel.md#public-static-registry) est
maintenant qualifié dans son [lot ciblé de quinze invocations par OS](docs/build.md#public-static-registry).
Il ne ferme pas la rétention dans les contextes ni les parcours physiques
personnalisés. T172, le point bindings et l'objectif global restent ouverts,
backlog **17/22**. Ne pas réduire cette action à un registre direct sans chaînes.

État courant : NativeSearchRegistry possède stubs et quota partagé de slots VM ;
SearchAlgorithmWire adapte les états et leurs leases, avec diagnostic par query
et compteur Java de retirement distinct du compteur C++. NativeSearchQuery
reste l'unique owner direct et retient le registre. SearchCallback partage les
slots techniques/budget du consommateur, suspend le parent et n'ouvre une arena
scratch consommateur que si nécessaire. Le close C conserve la priorité de
réentrance avant la rétention. Les décisions de ce lot sont archivées dans
[docs/architecture.md](docs/architecture.md#public-static-registry), sans journal
d'unités terminées dans cette action.

NativeNavigationContext n'a toujours pas de sélection/racine Java du registre.
NativeAgentPlanRequest.open/openSession transmettent leurs HostCallbacks à
NativePlan/NativeNavigationSession ; ces owners retiennent déjà la demande.
Le Borrow du registre active un Diagnostic pendant create, mais son raccord
à un plan de contexte doit encore isoler et conserver ses causes. Ne pas
relier les erreurs de plusieurs queries au dernier échec global du registre.
ProfileRouting.search accepte déjà une clé extensible : conserver ce chemin.

#### Prochaine action concrète

1. Auditer les créations Ground/Volume/Composition, les demandes et owners de
   plan/session, ainsi que leurs callbacks et fermetures. Définir avant code
   la racine Java du registre capturé et le diagnostic propre à chaque plan.
   Réutiliser les owners/Borrow existants ; documenter décision, alternatives,
   limites et trois sources indépendantes, sans approbation par étape.
2. Vérifier aussi la composition d'un solveur natif depuis une factory. En C++,
   une SearchFactory peut appeler SearchRegistry::create sur les mêmes source,
   work et ressource ; le bridge Java ne possède aujourd'hui que des vues de
   source. SearchQuery.open depuis l'upcall est correctement refusé par la garde.
   Évaluer ce possible écart de composabilité avant d'écrire un solveur Java
   de test : ne pas affaiblir CallGuard, ajouter une exception par fixture ou
   prétendre qu'un témoin à un arc prouve la navigation générale. Si une API
   interne manque, comparer les mécanismes existants et sourcer le raccord.
3. Raccorder la sélection au même registre dans Ground/Volume/Composition,
   avec rétention forte tant que contexte/demande/plan conserve ses alias C++.
   Les stubs ne ferment qu'après destruction native du dernier consommateur.
   Les causes de query et retirement restent distinctes et inspectables ; les
   erreurs d'un ancien plan ne deviennent pas celles du suivant.
4. Exposer les clés commune/profil/requête dans le résolveur existant. Garder
   ProfileRouting.search, choix de réparation, snapshots/origines/permissions.
   Les profils restent des valeurs, jamais des propriétaires de callbacks.
   Une clé inconnue n'a aucun fallback et Found ne donne aucune autorité.
5. Qualifier trois à cinq catégories : composition réelle, validité/refus,
   quotas/crédits, ownership/confinement/callbacks et publication. Les parcours
   Ground/Volume/mixte admis doivent atteindre commandes et reçus via le driver
   physique existant. Réutiliser les solveurs C++, ne pas recopier un algo Java
   pour remplir la fixture ou réduire ce lot à des graphes jouets.
6. Fixer le scope dans tools/test/DEVELOPMENT.md avant validation. Outils,
   arbres et bibliothèques existants, compilation hors ligne, tests ciblés
   Windows/Linux. Archiver dans docs/, commiter/pousser les unités cohérentes.
   Cette action ne se ferme qu'avec le raccord et les preuves demandés ; le
   registre direct seul ne suffit pas. L'objectif global demeure actif.

#### Contraintes et continuité

API native C++ autoritative, ABI 11 additive, anciens records inchangés. Pas de
registre de stubs dans les profils de données ou de callbacks affaiblissant la
physique. Les caps de wire, snapshots visités et états VM ne sont ni les crédits
natifs ni le RSS complet. Scratch, workspace et sorties ont des durées/quota
séparés. Les refus ignorés restent latched, aucun retry ni grant implicite.

Réparation personnalisée, smoothing extensible et catalogue autonome gardent
leurs écarts propres dans remaining.md. L'action n'annonce ni ces capacités
ni tout le DSL fini. Les choix du raccord capturé restent à documenter avant
code ; partir des owners et durées réelles plutôt que multiplier les wrappers.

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
