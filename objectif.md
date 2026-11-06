# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25j — Orbites circulaires sur un plan

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent ORBIT,
ORBIT_POINT et ORBIT_TARGET avec rayon, sens et
paramètres réglables. Le noyau dispose de
MAINTAIN_RANGE, STRAFE et MAINTAIN_PLANE. Le suivi
orienté qualifie déjà un arc guidé. Le comportement
local doit aussi tenir compte d'un centre échantillonné
et d'une normale arbitraire.

### P01 — Mesurer le rayon et le décalage du plan séparément

Auditer la projection du rayon, la correction normale
et la vitesse du centre avant de choisir les primitives
à réutiliser. Une distance sphérique combinée à une
tangente seule peut réduire le rayon projeté si le corps
quitte le plan. Une suite de points statiques convient
à un guide fixé, mais déplace mal le centre entre les
observations. Évaluer une correction radiale projetée
et une correction normale composées avec la tangente.
Conserver le budget et l'admission physique communs.

Nelson et ses coauteurs combinent une tangente et
une correction d'écart pour les orbites d'aéronefs.
Kapitanyuk, Proskurnikov et Cao décrivent un champ
de suivi de courbe pour des robots non holonomes.
Frew, Lawrence et Morris traitent une orbite autour
d'une cible mobile et distinguent guidage et
coordination. Les hypothèses de vitesse, de mouvement
du centre et de dynamique propres à ces travaux ne
certifient pas les phases physiques de RGN.
[Nelson et al., Vector Field Path Following](https://www.et.byu.edu/~beard/papers/preprints/NelsonBarberMcLainBeard05.pdf) ·
[Kapitanyuk et al., Guiding Vector Field](https://arxiv.org/abs/1610.04391) ·
[Frew et al., Coordinated Standoff Tracking](https://experts.colorado.edu/display/pubid_24239)

### Critères de fin

1. Définir le plan, le centre daté, le rayon et le
   sens avec unités, singularités et limites explicites.
2. Qualifier correction du rayon et progression
   angulaire autour d'un centre fixe sur support.
3. Qualifier un centre mobile et un plan incliné en
   volume, avec bornes d'erreur observées.
4. Qualifier refus et repli de l'autorité, puis
   actualiser le catalogue. Spirales, ellipses et
   changement de repère orbital restent au backlog.

### Prochaine action

Comparer les axes actuels aux mesures d'un rayon
projeté et d'un écart de plan. Identifier le plus
petit raccord réutilisable et les essais physiques
qui le distinguent du suivi d'un arc guidé.
