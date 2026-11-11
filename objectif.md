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

### Action courante — P39.3 — registre statique dans les contextes et profils C

#### Contexte et résultat visé

U05/U25 demandent que les stratégies enregistrées rejoignent les grands
chaînages natifs et leurs bindings. Le [registre C de factories](docs/kernel.md#static-search-registry-transport)
possède un vrai SearchRegistry et fournit [son cycle de requête qualifié](docs/build.md#static-search-registry-transport).
L'API directe rgnSearchOpenWithRegistry ne suffit pas à composer une navigation.
Le backlog reste **17/22**, sans fermeture du point global bindings.

État constaté : captureNavigationContext (navigation_context.cpp) remplace
encore les registres par les deux ensembles intégrés avant capture. Ce helper
est partagé par Ground, Volume et source_composition.cpp. Le builder C++
accepte déjà les registries possédés. navigation_profile.cpp et
navigation_sections.cpp convertissent encore les choix de recherche par
strategyKey(uint32_t). Le profil natif porte pourtant une clé possédée.
Le raccord doit donc conserver les mêmes services, pas créer un moteur C.

#### Prochaine action concrète

1. Lire les trois consommateurs de capture, les inputs de profil/sections
   et le résolveur de configuration. Établir les durées du registre dans
   contexte, requête et plan, ainsi que le chemin réel des permissions,
   révisions, caps de clé et surcharges. Le profil reste des données :
   il ne doit pas retenir des callbacks d'algorithme.
2. Définir avant code les entrées additives minimales pour choisir le
   registre lors de capture et une clé extensible dans le profil/routing.
   Réutiliser shareRegistry et NavigationBuilder::search(shared_ptr), le
   helper commun et les owners existants. Comparer paramètre de création,
   clone/reconfiguration de contexte et matrice de wrappers ; documenter
   choix, alternatives, limites et au moins trois sources indépendantes.
   Aucun choix de signature publique n'est encore arrêté pour cette action.
3. Implémenter le raccord aux mêmes providers et au résolveur. Les anciens
   records/symboles restent intégrés ; une clé inconnue n'est jamais un
   fallback. La sélection d'un algorithme ne donne aucun droit de changer
   le corps, ses mouvements, les coûts ou les quotas. Le contexte partagé
   garde ses callbacks jusqu'à la dernière utilisation native, sans copie
   du graphe par agent ni registre global.
4. Qualifier trois à cinq catégories C sur les parcours physiques existants
   Ground/Volume et leur composition : contexte/profil réel, callbacks
   réellement appelés, propriétés/permis/révisions, ressources et ownership,
   refus avant admission/publication. Aller jusqu'aux commandes et reçus
   lorsque le parcours est admis. Un graphe jouet à un saut ne prouve pas
   ce raccord général. Ne pas contourner les validations avec une extension
   de test ou laisser un rapport Found autoriser un mouvement à lui seul.
5. Définir le scope dans tools/test/DEVELOPMENT.md avant les validations,
   construire uniquement les cibles concernées dans les arbres existants
   Windows/Linux, formatter puis auditer les unités modifiées. Archiver
   contexte, décisions, preuves et limites dans docs/, commiter/pousser
   les unités cohérentes, puis remplacer entièrement cette action.

#### Contraintes et continuité

L'ABI reste explicite ; ne pas agrandir un ancien record en place sous le
même numéro. Les nouvelles clés sont des valeurs extensibles, pas des enums
par algorithme. Le propriétaire de configuration copie les clés sous ses caps
et le registre les résout à la consommation. Les fonctions ne sont pas des
données de profil. Les snapshots, les IDs, les révisions et les grants de
recherche/admission restent ceux des propriétaires existants.

Le rapport d'une extension respecte la source et l'objectif exact du noyau.
Le transport ne prouve pas son optimalité ; les modèles/candidats et la
validation physique restent obligatoires. Une source partielle ne prouve
pas NoPath et une révision modifiée ne permet pas une continuation implicite.
Le registre conserve des stubs vivants ; fermeture/réentrance/confinement ne
peuvent être assouplis pour faire passer une démo.

Après ce raccord, la génération FFM et la façade Java doivent encore exposer
le même registre et ses choix dans les chaînes. La réparation incrémentale
personnalisée, le smoothing et le catalogue autonome gardent leurs écarts dans
remaining.md. Ne pas les considérer comme clos par cette seule action C.

#### Sources initiales à relire et compléter

Architecture déléguée : aucune nouvelle demande d'approbation par étape.
Ces références contraignent le choix ; elles ne prouvent pas l'implémentation :

- [OMPL Planner](https://ompl.kavrakilab.org/classompl_1_1base_1_1Planner.html) :
  propriétaire de solveur distinct du problème et de sa terminaison ;
  ses graphes continus ne prouvent pas nos IDs/coûts discrets.
- [Boost Graph A*](https://www.boost.org/latest/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html) :
  graphe/heuristique/visiteurs distincts ; aucune dépendance de production.
- [Oracle Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI, confinement, durées des stubs et exceptions à contenir.
- [Google AIP-180](https://google.aip.dev/180) : compatibilités source,
  transport et sémantique ; analogie à borner, car ses exemples sont réseau.
