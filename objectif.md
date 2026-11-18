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

### Prochaine action

Le profil CPU WSL Debug à 128 fenêtres confirme un coût physique
commun. En Ground, `prepareMovement` représente environ 62 % du poids
inclusif et l'encadrement cubique `boundCubic` environ 34 %. En Volume,
`MovementSearchSpace::inspect` représente environ 54 % et l'énumération
des voisins environ 41 %. Les poids inclusifs se recouvrent et les piles
contiennent des ancêtres non résolus. Examiner la fréquence des bornes
physiques et les coûts Release par domaine avant de modifier une formule.

Le [profil JFR U28](docs/navigation.md#partial-navigation-scale) a isolé
la lecture du diagnostic complet et la reconstruction de la séquence
pour trois valeurs scalaires dans JNI 119. Projeter les champs publics
dans un seul appel JNI sur le
même propriétaire, avec les statuts et le préfixe partagés par les deux
projections. Conserver seulement les trois scalaires préparés dans le
binding Java pour la lecture après transfert. L'instantané complet sert
toujours le diagnostic et les opérations de mutation.

Un cache de rapport complet pourrait masquer un changement de crédit
partagé ou de séquence. Un tableau d'octets demanderait un nouveau format
et une conversion supplémentaire pour un petit record typé. Mesurer les
allocations et la latence sur les mêmes plans complets et partiels.
Vérifier l'ouverture et l'avancement, les faits conservés après transfert,
les états refusés, le thread propriétaire et les causes de callback.
[JNI, références et exceptions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) ·
[C++ Core Guidelines, mesure avant optimisation](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#per6-dont-make-claims-about-performance-without-measurements) ·
[Google Benchmark, variabilité des mesures](https://google.github.io/benchmark/user_guide.html#reducing-variance-in-benchmarks).

Les [mesures JNI 120](docs/navigation.md#java-plan-report-cost) montrent
une baisse de latence et d'allocations pour les deux modes du rapport.
Le prochain essai natif vise la multiplication d'intervalles dans les
bornes cubiques. Pour un facteur temporel non négatif, la monotonie à
chaque extrémité signée sélectionne deux produits sur quatre. Garder
les arrondis sortants, les contrôles d'entrée et le chemin général si
la borne basse du facteur temporel est négative. Un prototype séparé
donne les mêmes bornes que le calcul exhaustif sur 1 050 625 combinaisons,
dont les sous-normaux, les débordements et les entrées invalides. Comparer
les parcours régionaux avant d'intégrer ce changement. Une enveloppe
cubique plus serrée demanderait une preuve et une qualification distinctes.
[Boost.Interval, sélection des extrémités du produit](https://raw.githubusercontent.com/boostorg/interval/boost-1.88.0/include/boost/numeric/interval/arith.hpp) ·
[Moore, Kearfott et Cloud, calcul par intervalles](https://epubs.siam.org/doi/10.1137/1.9780898717716.ch2) ·
[IEEE 1788.1, intervalles binary64](https://standards.ieee.org/ieee/1788.1/6074/).
