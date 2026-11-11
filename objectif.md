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
Aucune de ces unités n'expose encore la factory publique Java ni sa rétention
dans les contextes. T172, le point bindings et l'objectif global restent ouverts,
backlog **17/22**. Ne pas réduire cette action à un registre direct sans chaînes.

Audit initial : NativeSearchQuery possède l'owner C, source/stubs et rapport ;
SearchSourceWire contient les upcalls de source ; SearchCallback borne les vues
au retour et SearchWire adapte les valeurs/quota de transport. La source est
libérée après close réussi, la cause demeure lisible. Réutiliser ces rôles et
les getters de rapport, pas un autre Query propriétaire. ProfileRouting.search
accepte déjà une clé extensible. NativeNavigationContext n'a pas encore de
sélection/racine Java du registre statique. NativeSteeringRegistry montre
borrow/arenas/close refusé, mais la factory de recherche exige un état persistant
et une destruction distincte ; ne pas recopier son protocole de calcul ponctuel.

#### Prochaine action concrète

1. Lire SearchAlgorithmDefinition/Lifetime/SourceScope C et les owners C++ et
   Java avant de figer les interfaces SearchRegistry/algorithme stateful. Définir
   dans cette action décisions, alternatives, limites et trois sources primaires
   indépendantes pertinentes, sans validation par étape. L'ABI et les stubs
   existent ; ne pas créer un second moteur ou une nouvelle table globale.
2. Définir la factory typée et son état de query isolé, ses snapshots cached,
   source evaluate/expand/exhaustion, grant, scratch temporaire et workspace
   persistant. Réutiliser les conversions déjà présentes. Borner le nombre
   d'états VM détenus par le registre sans le confondre avec maximumStates du
   solveur ni avec un quota d'octets de heap. Éviter préallocation massive,
   copie du graphe, lookup manuel et alias de durée illimitée.
3. Régler avant code publication partielle et retirement : slot/racines réservés
   avant publication C ; create qui refuse/lève après publication est détruit
   une fois ; buffers Java expirent avant libération C du workspace, callbacks
   restent vivants jusqu'à destruction réussie du dernier consommateur. Aucun
   Throwable ne traverse un upcall, y compris destroy void. Conserver sa cause
   même si le natif ne peut pas compter une exception VM déjà contenue. Un
   close refusé ne libère ni stubs ni états. Distinguer diagnostic de query,
   registration et retirement pour ne pas attribuer une ancienne cause à autrui.
4. Raccorder le même registre à NativeSearchQuery.open et aux créateurs publics
   Ground/Volume/Composition. Les contextes/demandes/plans doivent garder les
   racines Java tant que leurs alias C++ vivent. Les profils restent des valeurs,
   avec clés commune/profil/requête dans le résolveur existant. Conserver le
   choix de réparation distinct, les droits externes et ProfileRouting.search.
   Une clé inconnue n'a aucun fallback et Found ne donne aucune autorité.
5. Qualifier trois à cinq catégories : calcul/composition réels, validité/refus,
   quotas/crédits, ownership/confinement/callbacks, publication atomique. Les
   parcours Ground/Volume/mixte admis vont jusqu'aux commandes et reçus avec le
   driver physique existant. Le témoin FFM à un arc ne prouve que le protocole ;
   ne pas le présenter comme une recherche générale et ne pas recopier un algo
   Java pour faire passer la fixture. Conserver le solveur C++ comme autorité.
6. Définir le scope dans tools/test/DEVELOPMENT.md avant validation. JDK/jextract,
   arbres et bibliothèques existants, compilation hors ligne, tests du composant
   et régressions directes sur Windows/Linux. Archiver dans docs/, commiter et
   pousser les unités cohérentes, puis remplacer entièrement cette action
   seulement quand sa parité demandée est démontrée, pas après le seul registre.

#### Contraintes et continuité

API native C++ autoritative, ABI 11 additive, anciens records inchangés. Pas de
registre de stubs dans les profils de données ou de callbacks affaiblissant la
physique. Les caps de wire, snapshots visités et états VM ne sont ni les crédits
natifs ni le RSS complet. Scratch, workspace et sorties ont des durées/quota
séparés. Les refus ignorés restent latched, aucun retry ni grant implicite.

Réparation personnalisée, smoothing extensible et catalogue autonome gardent
leurs écarts propres dans remaining.md. L'action n'annonce ni ces capacités
ni tout le DSL fini. Les choix de cette nouvelle unité ne sont pas encore
arrêtés ; partir des owners et durées réelles plutôt que multiplier les wrappers.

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
