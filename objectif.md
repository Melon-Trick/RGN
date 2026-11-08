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

Comparer les entrées, les propriétaires et les budgets du profil Ground
et du transport Volume. Identifier les éléments communs et les extensions
du provider avant de modifier le transport. `buildVolumeInputs` convertit
aujourd'hui les variantes et construit les modèles avec leur accélération
de contrôle dans le même appel que la géométrie. Extraire cette frontière
sans déplacer la classification et ses callbacks dans le profil. Faire passer
ensuite dans une chaîne Volume une réutilisation de profil entre deux mondes hôte, un détour
réel, un refus physique ou de sélection et un refus sous quota.
Comparer les rapports, phases, callbacks et reçus avec le C++ sur
Windows et Linux. Rejouer les contrats Ground directs concernés.
Documenter dans [docs/build.md](docs/build.md) la matrice de contrôle,
les exemples et les limites. Les opérateurs, conditions et la coordination
restent dans le backlog.
