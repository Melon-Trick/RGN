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

### Action courante — P39.4 — recherche statique extensible FFM et Java

#### Contexte et résultat visé

U05/U25 demandent que la recherche extensible native soit utilisable dans les
chaînes Java avec le même contrôle. Le [raccord C capturé et par couche](docs/kernel.md#navigation-search-registry)
est qualifié dans son [lot ciblé Windows/Linux](docs/build.md#navigation-search-registry).
Il ne clôt ni le point bindings ni T172 ; le backlog reste **17/22**.

Audit initial : build.gradle.kts sélectionne explicitement les fonctions,
records et typedefs jextract. Il n'expose pas encore les nouvelles familles
RgnSearch*. Java SearchStrategy reste le choix fermé des modes intégrés.
ProfileRouting.search(String, Search) accepte déjà une clé extensible, à
conserver. SearchWire traduit les enums ; il ne doit pas devenir un solveur.
NativeNavigationContext ne retient pas encore de registre statique choisi.
NativeSteeringRegistry fournit un exemple de stubs possédés et de refus de
fermeture, pas un protocole à dupliquer : la recherche a un vrai query state,
un cycle de destruction et un rapport natif conservé.

#### Prochaine action concrète

1. Auditer la sélection jextract, les propriétaires de requêtes/contextes/profils
   et leurs fermetures. Relire les sources primaires et définir avant code la
   génération complète du socle SearchSpace/SearchQuery/Registry, les contrats
   typés de source, rapports, chemins et factory stateful, et leur organisation
   sous navigation/search, transport/search et runtime/search. Réutiliser les
   mécanismes de crédits, callbacks et mémoire déjà présents.
2. Documenter décisions, alternatives, limites et trois sources indépendantes
   pertinentes dans cette action. Aucun nouveau moteur, enum par extension,
   tableau global de query states ou lookup manuel de symboles ne doit remplacer
   les owners natifs et les stubs générés. Les fonctions/valeurs Java restent des
   adaptations ; ne pas réimplémenter A*/Dijkstra pour remplir un test.
3. Exposer le cycle réel create/advance/copy/cancel/destroy, le rapport conservé,
   les vues synchrones de source, le scratch et le workspace bornés. Le jeton
   n'est valide que dans son callback, même avant une validation de métadonnées.
   Contenir les exceptions VM et garder leur diagnostic après la fermeture
   native ; un refus de close ne libère pas les stubs encore utilisés. Documenter
   distinctement les quotas natifs, bytes de transport et objets VM/hôtes.
4. Raccorder le même registre aux créateurs Ground/Volume/Composition et les clés
   aux couches commune/profil/requête. Conserver ProfileRouting.search, les
   snapshots, permissions et la branche réparation. Une recherche Found ne donne
   aucune autorité ; les parcours admis doivent aller aux commandes et reçus
   physiques. Une clé inconnue n'entraîne ni fallback ni augmentation de budget.
5. Qualifier trois à cinq catégories : calcul réel et composition, validité et
   refus, quotas/crédits, ownership/confinement/callbacks, publication atomique.
   Commencer par le protocole FFM généré puis la façade publique et les parcours
   Ground/Volume/mixte ; ne pas présenter le premier socle comme le grand DSL
   complet. Les fixtures consomment les produits existants et les services natifs.
6. Fixer le scope dans tools/test/DEVELOPMENT.md avant validation. Génération et
   compilation hors ligne avec jextract/JDK 25 existants, sur les deux OS ; ne
   reconstruire que les composants changés et leurs régressions directes. Archiver
   dans docs/, commiter/pousser les unités cohérentes, puis remplacer l'action.

#### Contraintes et continuité

ABI 11 additive : les anciens layouts restent inchangés. Le C++ reste la source
des contrats et algorithmes. Les registries sont détenus par les consommateurs,
pas les profils de données. Réparation personnalisée, smoothing extensible et
catalogue autonome gardent leurs écarts dans remaining.md ; cette action ne
les transforme pas en fonctionnalités déjà exposées.

Aucune nouvelle décision d'architecture de cette action n'est encore arrêtée.
Les choix sont délégués : ne pas demander une validation par étape. Le but est
la parité utile dans les grands chaînages, avec chaque unité vérifiée et publiée,
pas une façade réduite qui masque les capacités natives.

#### Sources initiales à relire et compléter

- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI, callbacks, confinement, durée des stubs et exceptions à contenir.
- [OpenJDK jextract](https://github.com/openjdk/jextract) : génération depuis le
  header C ; outil de développement local, aucune dépendance runtime GitHub.
- [OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html) :
  objet solveur distinct du problème et de la terminaison ; ses graphes continus
  ne prouvent pas nos coûts discrets.
- [Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html) :
  graphe/heuristique/visiteur séparés ; pas de code d'algorithme Java à recopier.
