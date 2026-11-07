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

### Critères de fin

1. Exécuter des populations croissantes sur Ground et Volume,
   avec les mêmes services, des observations par membre et
   une arrivée confirmée pour chaque corps.
2. Exercer la contention, le quota et les reçus non résolus,
   avec refus explicite ou maintien prouvé.
3. Mesurer les ressources par propriétaire, le travail par
   corps et par passage, et attribuer le coût des paires.
4. Rejouer les cas et régressions directes sur Windows et Linux.

### Prochaine action

Suivre les allocations et les quotas du contrôleur régional.
Identifier ce qui dépend du nombre de corps, de régions et
de paires. Faire varier la taille de population dans le banc
existant sans altérer l'oracle physique.
