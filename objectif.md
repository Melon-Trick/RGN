# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25k — Orbites à rayon évolutif

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent
SPIRAL_IN et SPIRAL_OUT. L'orbite circulaire
dispose d'une correction de rayon, d'une tangente
signée, d'un plan et d'un centre échantillonné.
Le rayon doit maintenant évoluer progressivement
et s'arrêter sur une borne explicite. L'autorité
et la physique restent celles de l'hôte.

### P01 — Séparer l'évolution du rayon du suivi local

Comparer une suite de rayons choisis par l'appelant,
une consigne de rayon datée avec vitesse radiale et
un guide géométrique exprimé en fonction de l'angle.
Une suite non datée peut changer le mouvement avec
la fréquence de préparation. Un guide polaire complet
impose une phase angulaire et une convention d'origine.
Évaluer un rayon temporel borné avec sa dérivée
et la correction existante, sans état caché ou
nouvelle stratégie pour chaque signe.

Frew et Lawrence construisent un guidage pour
des courbes évolutives. Gonçalves et ses coauteurs
séparent la vitesse d'évolution de la courbe et la
convergence vers celle-ci. Kapitanyuk et ses
coauteurs traitent le suivi dans un repère
mobile, avec hypothèses de dynamique distinctes.
Leurs garanties ne couvrent pas la saturation,
les interruptions ou la géométrie hôte de RGN.
[Frew et Lawrence, Tracking Dynamic Star Curves](https://doi.org/10.2514/1.G002134) ·
[Gonçalves et al., Navigation Along Time-Varying Curves](https://www.cpdee.ufmg.br/~gpereira/papers/tro2010.pdf) ·
[Kapitanyuk et al., Moving Path Following](https://doi.org/10.1016/j.ifacol.2017.08.1340)

### Critères de fin

1. Définir le sens de variation, les rayons
   positifs, la dérivée et les bornes temporelles.
2. Qualifier un rayon décroissant et un rayon
   croissant sous mouvement observé.
3. Vérifier l'arrêt de la variation à sa borne
   et la poursuite sur l'orbite limite.
4. Qualifier les refus physiques, les données
   périmées et le repli, puis actualiser le
   catalogue. Ellipse et repère orbital tournant
   restent au backlog.

### Prochaine action

Comparer une consigne de rayon échantillonnée à
un programme borné. Auditer les erreurs et les
raccords au rayon limite avec le pas de phase.
