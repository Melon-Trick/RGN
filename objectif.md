# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25l — Orbite elliptique

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent
ELLIPTIC_ORBIT. La stratégie d'orbite circulaire
dispose d'un centre échantillonné, d'un plan
et d'une tangente signée. Une ellipse ajoute deux
demi-axes et une direction dans son plan.
Le même builder doit vérifier la trajectoire et
conserver l'autorité aux frontières.

### P01 — Distinguer la direction tangente et l'écart à la courbe

Comparer le point à même direction radiale,
la correction par gradient d'une courbe implicite
et le point le plus proche en distance euclidienne.
Sur une ellipse allongée, ces points et directions
peuvent différer. Le choix doit expliciter l'unité
de l'écart, la singularité du centre et les bornes
de calcul. Réutiliser le centre, la vitesse,
la correction normale au plan et le budget communs.
Évaluer la réduction au cercle quand les axes sont égaux.

Kapitanyuk et ses coauteurs construisent un champ
de suivi par gradient et l'éprouvent sur une ellipse.
Chen et ses coauteurs utilisent la tangente et
l'écart à une courbe implicite pour un hélicoptère.
Gonçalves et ses coauteurs séparent correction et
circulation pour des courbes générales. Leurs
hypothèses de commande et de dynamique délimitent
les garanties transposables aux phases de RGN.
[Kapitanyuk et al., Guiding Vector Field](https://arxiv.org/abs/1610.04391) ·
[Chen et al., Planar Smooth Path Following](https://doi.org/10.1155/2023/8638882) ·
[Gonçalves et al., Navigation Along Time-Varying Curves](https://www.cpdee.ufmg.br/~gpereira/papers/tro2010.pdf)

### Critères de fin

1. Définir le repère, les demi-axes et le sens,
   avec erreurs et singularités explicites.
2. Qualifier la direction tangente et la correction
   sur des points asymétriques et près des axes.
3. Mesurer la progression et l'écart d'une ellipse
   physique en Ground et sur plan incliné en Volume.
4. Vérifier les refus et le repli, puis actualiser
   le catalogue. Le repère orbital tournant reste
   au backlog.

### Prochaine action

Comparer les formulations sur un cercle et une
ellipse allongée, puis retenir le raccord le plus
simple au noyau commun.
