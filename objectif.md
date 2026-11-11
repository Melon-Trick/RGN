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

### Action courante — P39.4b — façade Java typée des recherches extensibles

#### Contexte et résultat visé

U05/U25 imposent les stratégies extensibles dans les mêmes chaînes natives et
Java. Le [raccord C capturé/par couche](docs/kernel.md#navigation-search-registry)
et le [protocole FFM généré](docs/kernel.md#static-search-ffm) sont disponibles
avec leurs [preuves ciblées Windows/Linux](docs/build.md#static-search-ffm).
Ces services internes ne constituent pas encore une façade publique ni un
parcours physique Java personnalisé. Le backlog reste **17/22** ; T172 et le
point global bindings restent ouverts.

Audit initial : les 24 entrées, 14 records et dix types de callback C sont
sélectionnés par jextract. ProfileRouting.search(String, Search) accepte déjà
une clé : conserver ce chemin. SearchStrategy reste un raccourci fermé pour
les algorithmes intégrés. NativeNavigationContext n'a pas encore de sélection
publique de registre et ne retient pas de racine Java pour ses stubs statiques.
NativeSteeringRegistry montre les arenas possédées, le confinement, le borrow
et le close refusé. La recherche a en plus un query state persistant, un cycle
de destruction et un rapport conservé : ne pas recopier aveuglément ce wrapper.
SteeringAlgorithm.Context expose déjà des MemorySegment bornés au callback ;
réutiliser ces principes et les mécanismes techniques, sans mélanger les familles.
Revision conserve les bits des deux longs ; ne pas convertir les IDs en indices.

#### Prochaine action concrète

1. Lire les owners/buffers/quota wire/callbacks existants et les contrats C++ de
   SearchSpace/SearchQuery/SearchRegistry. Définir avant code les interfaces
   typées de source, query, factory stateful et registre dans navigation/search,
   avec leurs adaptateurs transport/search et runtime/search. Documenter ici
   chaque décision, alternatives, limites et trois sources indépendantes.
2. Réutiliser les stubs générés et les owners natifs. Exposer statuts fermés,
   révisions, IDs/actions uint64 par bits, coûts, rapports natifs et copie bornée.
   Les clés de stratégie restent extensibles ; aucun algo Java dupliqué, lookup
   manuel de symboles, runtime natif concurrent ou registre global de query states.
3. Donner aux callbacks leurs vues source et grants natifs, scratch temporaire
   et workspace persistant. Définir la durée des vues Java, y compris les buffers
   natifs après fermeture/refus, sans arena créée à chaque octet ni effacement
   silencieux de state. Le registre doit garder chaque stub tant qu'un contexte,
   demande, plan ou query peut l'appeler ; close refusé garde les racines vivantes.
   Contenir toute exception VM et conserver la cause après destruction native.
   Borner séparément les allocations de transport et le nombre d'états VM ;
   ne pas présenter ces caps comme un RSS complet ou élargir les grants natifs.
4. Raccorder la même sélection aux créateurs Ground/Volume/Composition et les
   clés aux couches commune/profil/requête. Garder ProfileRouting.search,
   snapshots, permissions, origines et la stratégie de réparation distincte.
   Une valeur Found ne donne aucune autorité. Le parcours admis doit atteindre
   les commandes et reçus physiques ; une clé inconnue ne produit aucun fallback.
5. Qualifier trois à cinq catégories : calcul/composition réels, validité/refus,
   ressources/crédits, ownership/confinement/callbacks, publication atomique.
   Réutiliser les vrais solveurs et drivers physiques ; ne pas réécrire un
   algorithme Java pour faire passer une fixture. Le banc FFM à un arc reste
   une preuve de protocole, jamais celle d'une navigation générale.
6. Fixer le scope dans tools/test/DEVELOPMENT.md avant validation. Compiler et
   exécuter seulement le composant et ses régressions directes sur les deux OS,
   hors ligne avec JDK/jextract existants et sans copies SDK. Archiver contexte,
   décisions et preuves dans docs/, commiter/pousser les unités cohérentes puis
   remplacer entièrement l'action quand le raccord demandé est réellement fait.

#### Contraintes et continuité

Le C++ reste l'autorité. ABI 11 additive, anciens layouts inchangés. Les profils
contiennent des valeurs et non des callbacks ; les registries sont détenus par
les consommateurs. Les réglages et quotas restent publics. La réparation
personnalisée, le smoothing extensible et le catalogue autonome gardent leurs
écarts distincts dans remaining.md. Ne pas les déclarer clos par la recherche
statique ou par sa génération FFM. L'objectif global reste actif.

Architecture déléguée : aucune validation par étape. Aucun choix d'API publique
pour cette façade n'est encore arrêté ; lire les durées de vie existantes avant
de figer une nouvelle signature. La parité utile du grand chaînage reste le but.

#### Sources initiales à relire et compléter

- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  upcalls, ABI, confinement et exceptions ; compléter par Arena/MemorySegment
  pour les durées concrètes. Les pages Oracle/OpenJDK ne sont pas plusieurs
  travaux indépendants à elles seules.
- [OpenJDK jextract Guide](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) :
  stubs générés depuis le header ; outil local, pas de dépendance GitHub runtime.
- [OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html) :
  séparation problème/état/terminaison, pas une preuve de nos coûts discrets.
- [Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html) :
  source/coût/heuristique/visiteur séparés ; aucun solveur à recopier en Java.
