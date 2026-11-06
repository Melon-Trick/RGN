# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24e — Maintien d'une pose relative

### Contexte et exigences

U04–U06 et U19 demandent un steering configurable et composable.
`MAINTAIN_RELATIVE_POSE` du [catalogue](docs/steering_coverage.csv)
demande de maintenir une position et une orientation relativement
à une pose hôte. [MOVE_TO_OFFSET](docs/kernel.md#moving-frame-steering-target)
fournit le point instantané et sa vitesse. Les axes angulaires
existants orientent une direction avant. Une direction seule
ne détermine pas le roulis en 3D. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend
toujours l'acceptation de l'EULA.

### P01 — Distinguer la rotation observée et sa réalisation

Auditer la représentation d'une orientation complète et le
contrat planaire déjà exposé. Composer la pose relative dans
l'instantané du monde et comparer sa rotation à celle du corps
observé. Distinguer erreur angulaire, vitesse de la référence
et capacité de mouvement de l'hôte. Les limites publiques et
la validation du corps entier restent applicables. L'hôte
possède les deux poses et les mouvements qu'il sait réaliser.

Viser un point de la pose cible ne suffit pas à fixer le roulis.
Déduire les axes depuis la vitesse perd le cap au repos.
Un modèle de commande spécifique à un véhicule imposerait
des capacités étrangères au kernel. Documenter les branches
ambiguës de rotation et la différence entre contrôle planaire
et spatial avant de choisir la stratégie.
[Lynch et Park, rotation et coordonnées exponentielles](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-2-3-exponential-coordinates-of-rotation-part-1-of-2/) ·
[Lee et al., suivi d'attitude et de position](https://arxiv.org/abs/1003.2005) ·
[LaValle, vérification du mouvement dans l'espace des configurations](https://lavalle.pl/planning/ch5.pdf)

### Critères de fin

1. Exprimer la pose relative et ses observations dans le même
   repère et au même instant.
2. Produire des préférences linéaire et angulaire compatibles
   avec la rotation demandée et les limites configurées.
3. Qualifier les cas planaires et spatiaux représentables par
   les hôtes d'essai, avec un balayage du corps.
4. Vérifier les refus pour données incohérentes, capacité
   manquante ou mouvement inadmissible et les budgets.
5. Documenter les preuves et actualiser le catalogue pour
   les combinaisons effectivement qualifiées.

### Prochaine action

Identifier la représentation minimale d'une orientation
complète et vérifier comment l'admission orientée peut
porter sa préférence sans ajouter une autorité.
