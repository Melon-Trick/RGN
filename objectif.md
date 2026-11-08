# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T111 — Qualifier le lissage des plans mixtes autour des ports déclarés

### Contexte et exigences

U03, U19–U24 demandent de composer les mouvements hôtes
et les passes de lissage, en préservant les effets,
les contacts et les jonctions. Les [plans statiques](docs/build.md#java-plan-smoothing)
et les [sessions révisables](docs/build.md#java-session-smoothing)
exposent déjà le lissage C/Java. Le [binding mixte](docs/build.md#mixed-navigation-binding)
compose Ground et Volume à travers deux transferts déclarés
et exécute le résultat sous une seule autorité.

### P01 — Garder les ports dans le contrat de la proposition

Étudier le passage de la sélection du lissage jusqu'au
propriétaire de plan mixte. L'autorisation de retravailler
une traversée doit être indépendante des transferts déclarés.
Identifier les phases de transfert par la provenance portée
par le plan, avec leurs bornes et états d'origine. Les révisions
de modèle peuvent coïncider et les positions seules perdent
le contact, la vitesse et les effets de la jonction. Lisser
chaque domaine dans un plan séparé multiplierait les autorités
et dissocierait la validation de la traversée des transferts.
Réutiliser le lissage natif et qualifier les deux repères
déjà supportés, avec travail et mémoire bornés.
[MoveIt 2, post-traitements ordonnés](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OMPL, simplification et validation du mouvement](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) ·
[OpenJDK, transport jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### Critères de fin

1. Les consommateurs C et Java configurent le lissage du
   plan mixte avec les mêmes passes et limites explicites.
2. Les transferts et leurs frontières gardent leurs états,
   leur chronologie et leur modèle sous la validation du
   propriétaire mixte. Le lissage des portions éligibles
   reste possible dans les deux repères du binding.
3. Une chaîne qualifiée conserve les transferts et mène à
   l'arrivée observée sous l'autorité existante. Les refus
   liés aux permissions, aux ressources ou à la physique
   laissent la proposition précédente disponible.
4. Rejouer les contrats directs et documenter les limites,
   dont la prise en charge des mouvements hôtes arbitraires.

### Prochaine action

Tracer la durée de vie des modèles de transfert depuis
`JoinedMovementSource` jusqu'à la séquence préparée. Établir
où les protéger avec le quota de jonctions existant, puis
raccorder l'ouverture mixte à la sélection ordonnée.
