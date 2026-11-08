# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T166 — Échantillons hôtes de champ et de surface en C et Java

### Contexte et exigences

[T25f](docs/kernel.md#steering-fields) et
[T25g](docs/kernel.md#surface-steering) qualifient les échantillons
vectoriels, le suivi tangent, la garde au relief et la direction
de grimpe dans le noyau. U03, U06, U19 et U25 demandent le même
accès depuis les bindings, avec des mouvements fournis par l'hôte.

### Décisions à éprouver

Exposer les résolveurs locaux de champ vectoriel, de flux sur
surface, de distance à une surface, de garde au relief et de
direction de grimpe. Transporter les observations et révisions
attendues, le support et les données hôtes par valeur. Restituer
les consignes de vitesse et corrections normales existantes.
Conserver la distinction entre couverture absente et vitesse nulle.
La direction de grimpe vérifie la révision du modèle autorisé.

Une altitude fixe perdrait la pente. Un moteur générique
d'adhérence imposerait son modèle physique à l'hôte. L'hôte
renouvelle les échantillons aux frontières, valide le corps,
le support et le repli avec les services existants, puis
utilise le même mouvement autorisé pour l'admission.
[Reynolds](https://www.red3d.com/cwr/steer/gdc99/) ·
[Detour](https://recastnav.com/classdtNavMeshQuery.html) ·
[Bretl](https://bretl.csl.illinois.edu/s/Bretl2006.pdf) ·
[ArduPilot](https://ardupilot.org/plane/docs/common-terrain-following.html).

### Validation et prochaine action

Comparer les préférences natives, le zéro et la couverture
absente, les projections sur pente et les signes de distance.
Vérifier les observations et repères périmés, le support et
l'autorisation de modèle, les quotas et la durée de vie des
valeurs retournées. Composer une préférence dans une phase,
vérifier le balayage du corps et le refus avant prise d'autorité.
Rejouer les contrats C++, C, Studio et Java ciblés et le paquet
installé sous Windows et Linux x64.
