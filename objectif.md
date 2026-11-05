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

Relever où le modèle hôte fournit aujourd'hui le cap et la vitesse
angulaire, et quelles parties du pipeline transportent seulement la
position et la vitesse linéaire. Construire un contrôle de composition
avec cible et plan explicites. Le contrôle doit distinguer l'erreur
radiale, la vitesse tangentielle et l'erreur de cap aux observations
physiques, sous des limites fournies par le profil.
