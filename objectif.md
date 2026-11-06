# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T26a — Composer les passes de smoothing

### Contexte et exigences

U03, U04, U07, U19, U20 et U24 demandent un
smoothing configurable, extensible et utilisable
avec le même modèle physique. Le registre offre
aujourd'hui un seul algorithme natif, greedy shortcut.
`SmoothingPass` couvre des remplacements de phases
sur une séquence versionnée. U24 demande une chaîne
ordonnée et, dans le catalogue à construire, Catmull–Rom
et la descente de gradient. U23 reste au backlog pour
l'adaptateur joueur et le regard.

### P01 — Chaîne bornée et publication commune

Comparer le choix exclusif d'une stratégie, la
composition ordonnée et une optimisation monolithique.
Un choix exclusif ne compose pas les passes. Une
optimisation monolithique rend leurs coûts et leurs
capacités difficiles à isoler. Évaluer une chaîne
dans le registre et le builder existants, avec le
même contrat pour les stratégies natives et hôtes.
Le budget de travail est cumulatif et les buffers
temporaires et retenus doivent avoir des limites
explicites pour l'ensemble de la préparation. Les
jonctions obligatoires sont attachées à leur identité
dans la séquence d'origine et leur correspondance
doit rester vérifiable après les transformations.
Le plan ou la session ne reçoit que le résultat
complet admis sous ses révisions et permissions.

MoveIt 2 ordonne ses adaptateurs de post-traitement.
OMPL fournit plusieurs opérations géométriques avec
validation d'état. Nav2 sépare les plugins de smoothing
et leurs paramètres, notamment les contraintes du corps.
Ces modèles guident la composition et la déclaration
des capacités. La préparation physique et l'atomicité
restent à établir dans le contrat RGN.
[MoveIt 2, chaîne de planification](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OMPL, PathSimplifier](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) ·
[Nav2, Constrained Smoother](https://index.ros.org/p/nav2_constrained_smoother/)

### Critères de fin

1. Résoudre les stratégies et l'ordre depuis la
   configuration commune et par profil. Conserver
   l'utilisation d'une seule passe.
2. Définir la préparation et les limites partagées,
   le suivi des jonctions et les conditions de refus.
3. Qualifier une chaîne réelle, le refus d'une passe,
   l'épuisement des ressources et la publication via
   les propriétaires existants.
4. Identifier le raccord de propositions géométriques
   pour Catmull–Rom et la descente de gradient, puis
   porter ces stratégies dans les tranches suivantes.

### Prochaine action

Auditer `SmoothingRegistry::prepare`, les permissions
et la publication de Plan et Session. Identifier la
représentation des jonctions, des révisions et des
buffers qui permet la chaîne sans réécrire l'autorité.
