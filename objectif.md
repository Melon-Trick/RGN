# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25c — Composer les préférences de côté

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent une
préférence latérale composable avec le guidage et
l'évitement. PASS_LEFT et PASS_RIGHT demandent un
côté de passage. KEEP_SIDE corrige vers le côté
déclaré d'un couloir. Le noyau dispose des repères
datés, des corrections de plan et du suivi de cibles.
Le banc Paper attend toujours l'acceptation de l'EULA.

### P01 — Distinguer un côté préféré et une manœuvre admissible

Comparer un décalage signé dans le repère du guide,
une préférence de vitesse lors de l'évitement et
une manœuvre coordonnée qui occupe une autre voie.
Définir les données de repère, les limites du côté
et le traitement d'un côté bloqué. Examiner les
repères dégénérés, le sens inverse, une révision du
guide et la continuité de la préférence.

Moussaïd et al. observent des préférences latérales
en croisement. HRVO étudie le choix de côté et les
oscillations entre agents. SUMO distingue le maintien
d'un côté des autres raisons de changer de voie.
Ces résultats motivent une préférence explicite
avec les contrôles de mouvement existants.
[Moussaïd et al., interactions piétonnes](https://arxiv.org/abs/0908.3131) ·
[Snape et al., HRVO](https://gamma.cs.unc.edu/HRVO/HRVO-T-RO.pdf) ·
[SUMO, réglages de changement de voie](https://sumo.dlr.de/docs/Simulation/Safety.html)

### Critères de fin

1. Définir le repère, le côté et les distances de
   correction avec révisions et quotas publics.
2. Qualifier passage à gauche, à droite, maintien
   du côté et refus du repère ou du côté bloqué.
3. Observer des phases Ground et Volume via le
   guidage, l'évitement et les reçus existants.
4. Documenter les mesures et actualiser le catalogue.

### Prochaine action

Auditer le repère cinématique, la correction normale
et la préparation physique des préférences latérales.
