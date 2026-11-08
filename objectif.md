# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T140 — Chaîne Volume et profil natif commun

### Contexte et exigences

U18–U25 demandent un noyau unifié et une composition native accessible
depuis Java. [T139](docs/build.md#java-robotics-dsl-control) a qualifié
la demande et le profil réutilisable Ground. Volume possède déjà le
provider sparse, la recherche et l'exécution natives, ainsi que des
bindings directs. Le profil réutilisable de T139 est actuellement
exposé par un transport Ground. Le raccord Volume doit éviter une
seconde résolution de profils ou des politiques Java parallèles.

### Décisions à éprouver

Distinguer la résolution immuable commune des contraintes du provider
et des paramètres propres à une demande. Réutiliser
`MovementCatalogueBuilder`, `NavigationConfigurationBuilder` et
`NavigationBuilder::open` par les deux chemins. La géométrie, les
variantes Volume, les callbacks, les observations et le travail de
demande restent explicites. Auditer les conversions existantes de
mouvements Volume, notamment leurs limites d'accélération de contrôle,
avant de choisir la forme de partage. Les capacités physiques d'un
profil restent vérifiées par le noyau.

Copier le handle Ground dans un module Volume laisserait deux
contrats de résolution à maintenir. Un profil opaque universel qui
capturerait les callbacks et la géométrie mêlerait des durées de vie
différentes. Un handle natif qui partage les tables résolues permet
aux plans déjà ouverts de survivre à la fermeture du profil. Les
appels directs et l'ABI existante gardent leur compatibilité.
[Fowler et Evans, composition fluide](https://martinfowler.com/bliki/FluentInterface.html) ·
[C++ Core Guidelines, propriété explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) ·
[Oracle, arènes FFM et durée de vie](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

### Validation et prochaine action

Le profil commun porte la configuration et les tables résolues. Les
deux chemins Ground, historique et commun, et l'ouverture Volume
emploient le même résolveur. La borne d'accélération de contrôle est
une donnée optionnelle du mouvement nommé. La classification et les
variantes Volume restent propres à la demande. Les plans conservent
leur configuration après fermeture du profil. Le corpus C et JVM
exerce la réutilisation entre deux mondes, le détour, le quota nul
et le refus physique. Java exerce aussi le même handle sur Ground.
[Matrice, exemple et raisons](docs/build.md#shared-native-navigation-profile).

Étendre le corpus commun C++/Java à la chaîne Volume avec le profil
réutilisable. Comparer les rapports, phases, callbacks et reçus sur
les mêmes entrées et budgets, notamment une admission suivie d'un
arrêt ou d'une arrivée observée. Rejouer les régressions directes
Ground et Volume sur Windows et Linux. Documenter la comparaison
et ses limites avant de remplacer ce bloc. Les opérateurs, conditions
et la coordination restent dans le backlog.
