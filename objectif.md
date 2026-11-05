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

Les [permis et reçus](docs/kernel.md#coordination-permits) et la
[contingence à frontière préparée](docs/kernel.md#coordination-contingency)
couvrent le passage dépendant d'une phase déjà engagée. La suite doit
qualifier les goulets et les situations où l'ordre d'admission est
insuffisant alors que plusieurs nouvelles phases seraient compatibles.

1. Construire deux contrôles géométriques serrés avec le même hôte
   physique. Un passage alterné doit être possible sous occupations
   compatibles. Un échange sans espace de dégagement doit être refusé.
   Comparer le résultat au suivi indépendant et à l'ordre D60–D62.
2. Comparer l'attente avec créneaux, l'ordre local par priorité et la
   préparation de quelques nouvelles phases adoptées conjointement.
   Expliciter le rôle du temps et des occupations avec
   [Andreychuk et al.](https://arxiv.org/abs/1901.05506), les conditions
   topologiques de progression avec
   [Okumura et al.](https://arxiv.org/abs/1901.11282) et le lien entre
   horaire et dynamique avec
   [Hönig et al.](https://act.cs.brown.edu/publications/Hoenig_TRO2018.pdf).
   Conserver la séparation préparation/application de S116.
3. Réutiliser la vérification continue et les propriétaires existants.
   Qualifier les refus sans effet, les reçus partiels, les passages sous
   contraintes et les ressources avant d'étendre à davantage de corps.
   Documenter le périmètre vérifié et les limites de la première tranche.

La couverture des [126 intentions steering](docs/steering_coverage.csv) et
la composition multi-axes restent ouvertes dans le backlog global. La
coordination ne clôt pas ces exigences, les autres dimensions, la longue
distance ou les bindings. Aucun blocage externe identifié.
