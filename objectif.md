# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16g : composition de steering multi-axes

### Contexte et exigences

U06 et le [document utilisateur](docs/edgn/steering.txt) demandent de
pouvoir réguler une distance, se déplacer tangentiellement et rester
orienté vers une cible en même temps. Le [catalogue](docs/steering_coverage.csv)
suit les 126 intentions. Le [steering natif](docs/kernel.md#steering-preferences)
compose des préférences de translation et la [régulation relative](docs/kernel.md#steering-relative-range)
couvre déjà la distance et la bande. Le calcul d'orientation, son
raccord à la locomotion et les compositions restent à qualifier.

La tranche doit utiliser les stratégies natives substituables, les
profils et les budgets existants. Le modèle hôte déclare ses capacités
et fournit les observations nécessaires. Le propriétaire existant
prépare et publie le mouvement complet après validation physique.
Préserver le document utilisateur et les usages de translation seuls.

### Travail et critères de fin

1. Auditer les entrées de steering, les repères, le corps, la forme du
   candidat et les reçus. Comparer une orientation contrainte au plan,
   une rotation complète et un raccord hôte. Définir les effets des
   cibles coïncidentes, du demi-tour, d'un repère dégénéré et d'une
   capacité de rotation absente.
2. Comparer les règles de composition lorsque les axes se partagent
   une limite physique. Documenter les unités, les priorités et les
   erreurs avant le code. Étudier [Reynolds](https://www.red3d.com/cwr/papers/1999/gdc99steer.html)
   pour la séparation entre steering et locomotion,
   [Shoemake](https://www.cs.cmu.edu/~kiranb/animation/p245-shoemake.pdf)
   pour la représentation et l'interpolation des rotations, et
   [Baraff](https://www.cs.cmu.edu/~baraff/sigcourse/notesd1.pdf) pour
   l'état angulaire et son effet sur le corps. Comparer leurs hypothèses
   au suivi actuel avant de choisir un contrat.
3. Réaliser une première composition radiale, tangentielle et orientée.
   Réutiliser la régulation existante, les registres et le builder.
   Garder des implémentations séparées par mode et des réglages publics
   pour les limites. La validation porte sur la pose du corps pendant
   toute la phase, avec le même propriétaire de mouvement.
4. Qualifier trois à cinq catégories ciblées, dont le calcul par axe,
   la composition simultanée, la réalisation sur support et en volume,
   les refus de repère/capacité et les ressources. Préserver les
   régressions directes du steering et du suivi. Mettre à jour le
   catalogue pour les seules intentions démontrées, documenter et
   livrer par lots.

### Prochaine action

**D67 — Réalisation physique de la composition.** Les
[préférences D66](docs/kernel.md#steering-multi-axis) calculent ensemble
la distance, la tangente et le cap. La suite doit faire passer ces
préférences dans le pipeline de préparation et dans l'unique
`MovementExecution` avant publication.

Comparer une capacité de pose opt-in, une pose typée et un programme
propre au modèle hôte. `MovementPhaseTarget` ne transporte actuellement
qu'un changement de vitesse linéaire, et `MovementProgram::extension`
appartient au modèle. Évaluer les durées de vie et le coût de chaque
option afin de garder les états de recherche ordinaires compacts.
Partir des trois sources ci-dessus pour séparer préférence, orientation
et dynamique, puis vérifier les références primaires adaptées au
balayage d'un corps en rotation avant de choisir le raccord.

Le contrat devra lier le corps, le repère, le temps, les révisions et
les observations d'admission. Définir les limites angulaires, les
contacts, les poses initiale et finale, et le refus d'une capacité
absente. Vérifier le balayage du corps orienté sur toute la trajectoire
et la cohérence des reçus avec le modèle et l'autorité existante.

Préparer des cas sur support et en volume qui combinent distance,
tangente et cap, dont un obstacle que le corps touche en tournant
autour d'un centre fixe. Couvrir les limites numériques, l'autorité,
les quotas et les régressions directes de translation. Marquer la
réalisation dans le catalogue après preuve.
