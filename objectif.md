# Objectif RGN

Le [backlog](remaining.md) relie les capacités U26 à U29 à leur
qualification. Le présent lot termine le périmètre de l'objectif Codex.

## Tâche courante — T180 — Sobriété et performance transversales U07

### Contexte

Le [cahier des charges](cahier_des_charges.md#5-ressources-mesures-et-critères-dacceptation)
demande de qualifier les ressources et les performances de l'ensemble du
pipeline. Les mesures locales atteignent déjà des tailles utiles pour la
[longue distance](docs/kernel.md#long-distance-baseline), la
[coordination](docs/kernel.md#measured-navigation-envelope), le
[classement Volume](docs/navigation.md#volume-destination-ranking-scale)
et les [préfixes partiels](docs/navigation.md#partial-navigation-scale).
Elles ont été relevées à des révisions et dans des conditions différentes.
Il faut une référence comparable du produit actuel avant de modifier
des points chauds.

### Décisions et alternatives

Réutiliser les pilotes physiques présents et sélectionner un corpus fixe
de cinq catégories. Conserver les scènes, les tailles, le crédit et la
preuve d'arrivée ou de refus. Mesurer la médiane et le p95 de séries
Release répétées en distinguant le calcul, la publication et les
coûts hôtes. Comparer le travail, les allocations, les pics et la mémoire
en régime établi. Quand le pilote expose seulement une durée de
processus, l'étiqueter avec son périmètre ou ajouter le point de mesure au
pilote avant d'interpréter ses chiffres. Isoler les plateformes.

Une moyenne globale mélangerait des coûts aux unités incompatibles.
Une régression fonctionnelle n'est pas une amélioration de performance.
Les compteurs de l'allocateur borné renseignent le coût RGN. Les outils
d'allocations et de piles éclairent aussi les coûts en dehors de ce
compteur. Effectuer les captures hors des séries chronométrées avec
plafond explicite et trace temporaire. Conserver les commandes, les
conditions et une synthèse des résultats utiles.
[Google Benchmark, statistiques et variabilité](https://google.github.io/benchmark/user_guide.html) ·
[Brendan Gregg, profilage CPU et lecture des piles](https://www.brendangregg.com/flamegraphs.html) ·
[Oracle, Java Flight Recorder](https://docs.oracle.com/en/java/javase/25/troubleshoot/diagnostic-tools.html).

### Validation

1. Navigation locale Ground et Volume, avec trajectoires physiques,
   objectifs de corridor, couverture limitée et tailles croissantes.
2. Modifications du monde et réparation, avec contrôle de la révision,
   de l'autorité et des ressources d'une session qui continue.
3. Très longue distance, avec fenêtres chargées et libérées, croissance
   du parcours abstrait et cas de données indisponibles.
4. Coordination, avec croisements mixtes et passages Ground/Volume
   croissants. Vérifier les arrivées, les refus et les corps extérieurs.
5. Traversées JNI et frames Studio. Mesurer la projection, les
   allocations JVM, la simulation CPU et le rendu selon leur périmètre.

### Première référence

Le premier relevé Windows Release utilise un échauffement et 21 essais
par scénario, en alternant l'ordre des scénarios. Les compteurs et les
preuves des pilotes sont stables. Le pic physique mesuré à 128 fenêtres
est le même qu'à 12 fenêtres (93 896 octets en Ground et 12 136 en Volume).
Le chargement représente 70 840 530 des 85 739 840 crédits Ground.
La préparation représente 3 911 375 des 4 067 607 crédits Volume.
Les groupes de 3, 8 et 16 corps confirment l'arrivée sur huit passages
dans les deux domaines. Les trois réparateurs LPA*, D* Lite et D* observent
la fermeture puis la réouverture de la route avant l'arrivée du corps.
Le relevé chronométré concerne le processus entier pour les courses. Le
banc mixte isole aussi la préparation (8,52 / 10,33 ms
en médiane / p95) et l'exécution (6,57 / 8,65 ms). Une série de référence
isolée par scénario servira à chiffrer chaque modification.

Les commandes réutilisent les arbres natifs Windows Release.

- `rgn.studio-following profile <ground|volume> 16`
- `rgn.native-regional-contracts profile <ground|volume> <12|32|128>`
- `rgn.studio-force-regional profile-course <ground|volume> <3|8|16> 8`
- `rgn.studio-coordinated mixed-joint-profile`
- `rgn.navigation-session-contracts <profile|profile-dstar|profile-original> 1`

Le profil CPU WSL Debug à 128 fenêtres confirme un coût physique
commun. En Ground, `prepareMovement` représente environ 62 % du poids
inclusif et l'encadrement cubique `boundCubic` environ 34 %. En Volume,
`MovementSearchSpace::inspect` représente environ 54 % et l'énumération
des voisins environ 41 %. Les poids inclusifs se recouvrent et les piles
contiennent des ancêtres non résolus.

La [projection JNI 120](docs/navigation.md#java-plan-report-cost) baisse
la latence et les allocations des deux modes du rapport. Le [produit
d'intervalles](docs/kernel.md#nonnegative-interval-products) conserve les
bornes et les compteurs avec un gain apparié sur Ground et Volume.
Le [relevé desktop](docs/studio.md#desktop-frame-profile) sépare la cadence,
la mise à jour, le rendu CPU et la soumission sur les trois scènes.

### Prochaine action

Isoler la part du parcours des octants dans le coût de `Volume::visit`
avant toute modification. Tester la réutilisation du milieu de la boîte
pour les enfants consécutifs du même parent. Le parcours peut garder
le milieu du cadre actif et le recalculer à la remontée. Cette variante
préserve les descripteurs de l'octree, leurs quotas et leur ordre de
visite. Garder la même arithmétique du milieu et les refus pour les
boîtes trop minces, les changements de mode numérique et la couverture
inconnue. Un cache permanent de boîtes ou un index des voisins
augmenterait la mémoire du monde. Une visite groupée des faces demanderait
de qualifier l'ordre et les contrats des fournisseurs hôtes.
[C++, sémantique de `midpoint`](https://eel.is/c++draft/numeric.ops.midpoint) ·
[Laine et Karras, représentation et parcours d'octrees clairsemés](https://research.nvidia.com/publication/2010-02_efficient-sparse-voxel-octrees) ·
[Samet, voisinage d'octants de tailles différentes](https://www.cs.umd.edu/users/hjs/pubs/SameCVGIP89.pdf).

Rejouer les catégories Volume, la préparation régionale et le parcours
long avec vérification des résultats, du travail et de la mémoire.
Compléter le relevé transversal en distinguant les mesures disponibles
et les allocations qui restent à isoler côté natif.
