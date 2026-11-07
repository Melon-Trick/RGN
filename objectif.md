# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T44 — Admettre une fenêtre régionale simultanée

### Contexte et exigences

[T40](docs/studio.md#studio-simultaneous-coordination) qualifie l'avance
conjointe et le repli individuel sur des routes préparées.
[T41](docs/studio.md#studio-rolling-coordination) borne la recherche
du calendrier, avec les routes entières résidentes.
[T42](docs/studio.md#studio-regional-ground-course) charge le détail
régional à la demande avec un pair maintenu à l'arrêt.
[T43](docs/studio.md#studio-regional-closure) conserve la protection
jusqu'au règlement d'un arrêt avant de reprendre les deux buts.
U02, U07 et U08 demandent de composer la progression simultanée
avec les fenêtres physiques régionales sous quotas.

### P01 — Composer les deux traces et leurs autorisations

Auditer les points de validation et de règlement des avances
simultanées ainsi que du transfert régional. Réutiliser la
vérification continue et la transaction de groupe pour les deux
trajectoires réellement appliquées. Le conducteur conserve les
baux et les autorisations de chaque agent jusqu'à ses reçus.
Comparer deux autorisations indépendantes publiées successivement
à une préparation conjointe avant tout effet. La seconde doit
prouver la séparation des deux traces et l'accord des versions.
Les passages sérialisés restent une option du calendrier en cas de
conflit certifié. Un refus de quota conserve son propre résultat.

La première tranche couvre deux agents et des jonctions au repos.
Silver motive la fenêtre de recherche bornée, Detour le chargement
du détail régional, et Hönig et al. le règlement observé des
dépendances entre exécutions. Les preuves physiques du noyau
restent nécessaires à chaque admission.
[Silver](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Deux agents franchissent une jonction régionale dans un créneau
   commun sous séparation continue et rejoignent leurs destinations.
2. Un conflit sélectionne l'ordre admissible, un quota ou un refus
   physique reste explicite et aucun refus partiel ne publie un pas.
3. Un reçu retardé garde les baux et les protections jusqu'au
   règlement. Rejouer le transfert sérialisé et la reprise T43.
4. Mesurer les fenêtres, le détail et les résumés séparément sur
   deux longueurs avec les mêmes quotas cumulés.

### Prochaine action

Comparer les transactions `ForceGroup` simultanées et régionales.
Identifier les vérifications propres au pair immobile et les
reçus qui conditionnent la publication d'une jonction simultanée.
