# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T17c : coordination des engagements physiques

### Contexte et exigences

Le [suivi avec évitement T17b](docs/kernel.md#following-avoidance) relie le profil,
le voisinage partagé et l'autorité d'exécution. Il propose sous responsabilité
entière, puis vérifie la phase réelle contre les occupations bornées. Les
hôtes de test sur support et en volume terminent avec des snapshots successifs.
Le même moteur doit permettre plusieurs déplacements compatibles, y compris
dans des passages où les enveloppes indépendantes bloquent un croisement.

U02, U03, U05, U07 et U19–U22 exigent des corps/mouvements hôtes, des réglages
communs et par profil, la faible mémoire et les domaines 2D, 2,5D et 3D.
`MovementExecution` reste le propriétaire des commandes, de l'observation
et des reçus d'un corps. Une commande en attente ou un reçu inconnu doit
être réconcilié avant de réutiliser l'engagement du corps. La trajectoire
d'interruption et les mouvements d'acteurs externes ont leur propre preuve.

### Travail et critères de fin

1. Auditer les commandes begin/advance/transition/interrupt, la publication
   d'une phase et les reçus. Identifier les points où une trajectoire vérifiée
   peut devenir un engagement partageable avec un autre corps.
2. Comparer l'admission ordonnée sous occupations déjà engagées, l'adoption
   simultanée sous protocole hôte et le calcul réciproque avec validation
   physique conjointe. Décrire le rôle des agents externes, l'attente, les
   blocages locaux, la révocation et les résultats partiels ou inconnus.
   Relever au moins trois sources primaires indépendantes et documenter
   le contrat, ses alternatives et ses limites avant de modifier le code.
3. Réaliser une tranche commune aux domaines sous un seul propriétaire par
   corps. Garder les trajectoires hôtes, les snapshots versionnés, les
   budgets cumulatifs, la couverture et les commandes déjà engagées.
   La preuve de compatibilité doit couvrir la trajectoire et l'ordre
   d'application réels. L'hôte fournit les engagements dont dépend le calcul.
4. Qualifier trois à cinq catégories ciblées : croisement et passage étroit,
   acteur externe, adoption physique et reçus, interruptions et données
   périmées, ressources. Conserver les régressions directes du suivi D59.
   Mesurer le pipeline consommé sous quotas et documenter ses limites.
5. Documenter résultats et contexte dans docs/, mettre à jour remaining,
   commiter et pousser par unités. Préserver le format et les règles
   de nommage, les sources utilisateur et les arbres existants.

### Prochaine action

Le [permis D61](docs/kernel.md#coordination-permits) lie la preuve à
l'application et aux reçus. Il permet de différer l'arrêt sur l'hôte
synchronisé. La protection disparaît à la fin physique de la phase dépendante.
Un hôte qui doit quitter son programme plus tôt a besoin d'une occupation
de contingence explicite.

1. Auditer les trajectoires d'arrêt et leurs bornes, à partir de l'état
   observé, sur support et en volume. Distinguer un arrêt demandé sous
   maîtrise de l'actuateur, un refus avant effet, un résultat inconnu et
   une perte de capacité physique.
2. Comparer une branche d'arrêt préparée à un instant de bascule défini,
   une enveloppe couvrant un intervalle de déclenchement et le maintien
   synchronisé D61. Évaluer le coût, les faux refus, la durée couverte et
   la compatibilité avec les occupations des pairs. Examiner
   [Kousik et al.](https://arxiv.org/abs/1809.06746) pour l'inclusion du
   freinage dans l'ensemble atteignable, [Herbert et al.](https://arxiv.org/abs/2102.07039)
   pour la borne de suivi et sa dépendance au contrôleur, et
   [Slagel et al.](https://ntrs.nasa.gov/citations/20230017350) pour
   l'admissibilité d'une bascule vers un contrôleur de sécurité.
3. Définir et qualifier le raccord minimal avec la preuve continue et les
   reçus existants. Tester une alternative physique réellement appliquée,
   un conflit propre à l'arrêt, la cohérence de la bascule, le refus hors
   couverture et les quotas. L'adoption conjointe reste une étape distincte.

La couverture des [126 intentions steering](docs/steering_coverage.csv) et
la composition multi-axes restent ouvertes dans le backlog global. La
coordination ne clôt pas ces exigences, les autres dimensions, la longue
distance ou les bindings. Aucun blocage externe identifié.
