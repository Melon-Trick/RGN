# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24b — Suivi d'un guide avec regard indépendant

### Contexte et exigences

U04–U06 et U19 demandent des modes configurables et composables.
`FOLLOW_WHILE_FACING` du [catalogue](docs/steering_coverage.csv)
demande de suivre un chemin en orientant le corps vers une cible
distincte. Le [suivi de chemin](docs/kernel.md#path-following-native)
choisit une vitesse linéaire et prépare une continuation sous
quotas. Le [suivi orienté](docs/kernel.md#independent-facing-orbit)
sait viser une cible indépendante, avec sa propre composition
radiale et tangentielle. Il ne consomme pas la sélection du suivi
de chemin. Le [banc Paper](docs/build.md#minecraft-ground-pending)
reste en attente de l'acceptation de l'EULA.

### P01 — Identifier le point de composition commun

Examiner le builder de suivi, la sélection des vitesses et la
validation des jonctions. Partager la sélection linéaire et le
calcul de cap pour préparer un seul mouvement du corps. Exercer la
composition depuis les profils et les owners existants. Les
vitesses et le cap restent des préférences avant résolution par
l'hôte. La pose finale du guide et les événements de jonction
conservent leur sens.

Une deuxième politique d'exécution risquerait de publier une pose
avec une vitesse calculée pour un autre mouvement. Une rotation
appliquée après le suivi contournerait le balayage du corps entier.
Le choix de composition doit préserver les quotas et les cas déjà
validés du suivi adaptatif et du suivi orienté. Documenter le point
de raccord, ses alternatives et ses limites avant l'implémentation.
[Reynolds, composition du suivi et locomotion](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) ·
[Khatib, formulation de tâche en position et orientation](https://khatib.stanford.edu/publications/pdfs/Khatib_1987_RA.pdf) ·
[LaValle, validation des segments dans l'espace des configurations](https://lavalle.pl/planning/ch5.pdf)

### Critères de fin

1. Un profil active la composition et choisit une cible angulaire.
2. Le corps suit le guide dans Ground et Volume et le cap suit la
   seconde cible sous les limites configurées.
3. Cible invalide, capacité absente ou collision refusent avant
   l'effet, sous la même autorité jusqu'à l'arrêt observé.
4. Qualifier l'arrivée et les jonctions, les quotas, puis les
   régressions directes du suivi adaptatif et orienté.
5. Documenter la preuve et actualiser le catalogue uniquement pour
   les combinaisons éprouvées.

### Prochaine action

Auditer le choix de vitesse et la préparation du mouvement de
jonction. Localiser l'étape qui peut recevoir la préférence
angulaire avant d'interroger l'hôte et contrôler la continuation.
