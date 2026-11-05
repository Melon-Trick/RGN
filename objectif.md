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

L'[admission ordonnée D60](docs/kernel.md#ordered-coordination) vérifie la
phase dépendante contre une trajectoire déjà appliquée. L'hôte maintient
actuellement l'engagement. La prochaine tranche doit rendre les dépendances
et leur révocation testables dans le protocole d'application.

1. Auditer l'intervalle où l'hôte peut encore faire attendre un corps et
   les comportements possibles lors d'un refus, d'un reçu inconnu ou d'une
   interruption. Distinguer maintien garanti, arrêt avec déplacement et
   absence de nouvelle observation. Comparer une occupation de contingence,
   une barrière de publication côté hôte et une adoption de groupe, avec
   trois sources indépendantes pertinentes avant le code.
2. Définir la plus petite capacité d'hôte qui permet d'empêcher l'application
   d'une phase devenue incompatible entre proposition et effet, tout en
   protégeant une phase déjà lancée. Préciser la fin des dépendances et
   l'ordre de réconciliation sans annuler des effets déjà produits.
3. Raccorder cette capacité aux commandes et à la preuve continue existantes.
   Inclure un pair qui reste en attente, une perte de cohérence avant effet et
   une interruption avec mouvement réel. Comparer l'occupation admise à
   celle effectivement observée. Mesurer les limites de travail et de mémoire.

La couverture des [126 intentions steering](docs/steering_coverage.csv) et
la composition multi-axes restent ouvertes dans le backlog global. La
coordination ne clôt pas ces exigences, les autres dimensions, la longue
distance ou les bindings. Aucun blocage externe identifié.
