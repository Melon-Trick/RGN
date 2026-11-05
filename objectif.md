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

Le [départ groupé D64](docs/kernel.md#coordination-group) valide et publie
les phases simultanément, puis applique les pas à l'horloge commune.
Il faut maintenant qualifier le devenir du lot lorsqu'une commande est
abandonnée avant effet ou qu'un membre demande une interruption.

1. Distinguer un refus avant effet que l'hôte peut représenter par des
   reçus individuels, une tentative réessayable et un résultat physique
   encore inconnu. Vérifier la séquence et les observations de chaque
   propriétaire avant d'abandonner un lot en attente.
2. Comparer la poursuite des trajectoires prouvées jusqu'à une frontière
   commune, une branche d'arrêt de groupe validée et l'interruption
   ordonnée D61–D62. S116 motive la réconciliation par propriétaire,
   S118 les conditions de bascule et S119 la couverture du freinage.
   Réutiliser l'horloge, la preuve continue et les contrôleurs existants.
3. Qualifier trois à cinq catégories sous quotas. Inclure une nouvelle
   proposition après refus, un arrêt demandé pendant la rotation, un
   reçu manquant, une modification de révision et l'absence de publication
   partielle. Mesurer ce qui est appliqué et la durée de protection.

La couverture des [126 intentions steering](docs/steering_coverage.csv) et
la composition multi-axes restent ouvertes dans le backlog global. La
coordination ne clôt pas ces exigences, les autres dimensions, la longue
distance ou les bindings. Aucun blocage externe identifié.

**D65 — Abandon des départs et arrêt à la frontière du groupe.**

Un refus de préparation reste réessayable tant que l'hôte ne l'a pas
abandonné. L'abandon publie ensemble les reçus individuels déclinés.
Une frontière monotone des versions de départ par corps exclut les
commandes déjà réglées, y compris après remplacement de leur reçu.
L'abandon avance la version de l'observation pour périmer les commandes
de ce départ, sans changer la pose, la vitesse, l'horloge ou l'autorité.
Les reçus sont préparés dans l'arène de l'appelant avant leur publication.

Pendant une phase active, l'hôte conserve la trajectoire déjà vérifiée
jusqu'à son endpoint au repos. Le propriétaire demande l'arrêt une fois.
L'hôte reçoit des intervalles explicites pour faire progresser la commande
en attente avec les avances des autres membres. La dernière observation
de la commande en attente permet de détecter une perturbation. Le reçu
d'arrêt devient appliqué à l'observation du repos et de la libération.
Le dernier intervalle publié et les reçus par corps rendent sa répétition
idempotente, même si tous les membres attendent un arrêt.

Une branche d'arrêt anticipée peut réduire la durée de protection, mais
exige une preuve de compatibilité avec toutes les autres branches.
L'arrêt ordonné D61–D62 protège un engagement asymétrique. D65 conserve
la trajectoire commune déjà prouvée. Il suppose un endpoint physiquement
au repos pour le membre qui demande l'arrêt et une horloge sous maîtrise
du simulateur. Une modification de révision ou un manque de crédits
empêche la publication du pas entier. Les autres modes de freinage
nécessitent leur propre occupation.

S116 motive la distinction entre refus, publication et reçu manquant.
S118 motive la vérification des conditions avant une bascule de commande.
S119 motive la couverture du freinage jusqu'au repos et S113 la couverture
continue des occupations. La préparation des reçus coûte O(G) temps et
scratch pour G corps, hors vérification des identités du lot. Les pas
réutilisent les copies D64, avec un seul intervalle retenu en plus.
