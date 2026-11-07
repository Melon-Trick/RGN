# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T64 — Qualifier le passage à l'échelle de la coordination physique

### Contexte et exigences

U02, U07 et U08 demandent une navigation multi-agent sobre
et vérifiable jusqu'à l'exécution. Les [seuils T63](docs/kernel.md#reference-performance-thresholds)
couvrent trois corps sur huit passages régionaux. Le
[contrôleur Studio](docs/studio.md#studio-regional-group-course)
expose déjà le nombre de membres et leurs observations. Il faut
mesurer la croissance de la coordination au-delà de trois corps
et vérifier les refus lorsque les ressources ne suffisent plus.

### P01 — Augmenter la population dans le parcours existant

Réutiliser les baux régionaux, les vagues d'admission et les
autorités individuelles. Étudier d'abord des populations de
3, 8 et 16 corps à résolution constante, sur supports et en
volume, avec un cas séparé de contention. Examiner le travail
de préparation et de conduite, le coût des paires, la mémoire
des détails partagés et la mémoire individuelle. Vérifier
l'arrivée ou le refus par les reçus et les corps observés.

Une population de particules isolerait le coût du voisinage
sans exercer les commandes physiques. Une nouvelle recherche
conjointe changerait le problème mesuré et le coût de stockage.
Les couloirs déclarés permettent de reproduire les verdicts
avec l'architecture actuelle. Les seuils obtenus couvrent
les corps, les géométries et les densités effectivement testés.
[van den Berg et al.](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[Hönig et al.](https://ojs.aaai.org/index.php/ICAPS/article/view/13796) ·
[Turpin et al.](https://roboticsproceedings.org/rss09/p30.pdf)

### P02 — Séparer les deux preuves de séparation

Le banc conserve l'étendue des tuiles, la résolution et le
nombre de passages pour les trois tailles. Le calendrier et
le groupe physique exposent séparément le travail déjà chargé
par le vérificateur commun. Les trois compteurs couvrent les
bornes initiales, le voisinage et les balayages. Les mesures
sont prises avant de réutiliser les reçus et ne consomment
aucun crédit supplémentaire. Une exécution refusée peut
avoir déjà dépensé du travail de preuve.

Déduire le coût des paires du seul nombre de corps mélangerait
la résolution du calendrier, les contrôles des formes et les
pas physiques. Un instrument par paire ajouterait du stockage
au chemin mesuré. Les compteurs existants isolent les parties
mesurables avec un état constant. Le pic PMR global complète
les pics attribués aux propriétaires.
[van den Berg et al.](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[Hönig et al.](https://ojs.aaai.org/index.php/ICAPS/article/view/13796) ·
[Kalibera et Jones](https://kar.kent.ac.uk/33611/)

### Critères de fin

1. Exécuter des populations croissantes sur Ground et Volume,
   avec les mêmes services, des observations par membre et
   une arrivée confirmée pour chaque corps.
2. Exercer la contention, le quota et les reçus non résolus,
   avec refus explicite ou maintien prouvé.
3. Mesurer les ressources par propriétaire, le travail par
   corps et par passage, et attribuer le coût des paires.
4. Rejouer les cas et régressions directes sur Windows et Linux.

### Validation et prochaine action

Le [banc T64](docs/studio.md#studio-regional-population-scale)
confirme 3, 8 et 16 arrivées sur Ground et Volume, avec
reçu différé, contention et refus de quota. Les mesures
séparent les fenêtres, le détail, le snapshot et les crédits
de séparation. Seize contrôles ciblés passent sur chaque OS
et quatre catégories passent sous ASan/UBSan. Format épinglé
et nommage des quatre fichiers C++ vérifiés. Consigner la
tranche puis auditer les 122 208 octets de fenêtres Ground
par corps, avec parité des mouvements et des révisions.
