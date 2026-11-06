# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24c — Évitement pendant le suivi orienté

### Contexte et exigences

U02, U04–U06 et U19 demandent un steering composable pour plusieurs
agents. Le [suivi adaptatif orienté](docs/kernel.md#adaptive-independent-facing)
compose la vitesse et le regard pour un corps. Le suivi adaptatif
avec évitement vérifie séparément ses instantanés, les permis et
les trajectoires voisines. Un profil ne peut pas sélectionner les
deux aujourd'hui. Le [banc Paper](docs/build.md#minecraft-ground-pending)
reste en attente de l'acceptation de l'EULA.

### P01 — Auditer l'intersection des preuves avant la commande

Comparer la projection de vitesse, le balayage orienté, la marge
utilisée pour représenter un corps tournant et l'admission des
trajectoires voisines. Une vitesse candidate doit satisfaire les
contraintes applicables, et le mouvement réalisé doit préserver
les garanties de couverture. Distinguer les voisins coopératifs,
indépendants et les engagements déjà publiés. Un modèle incapable
de prouver son mouvement dans la couverture disponible doit rendre
un refus explicite avec le budget et l'autorité existants.

Un deuxième owner exposerait des mouvements incompatibles. Une
projection ORCA seule ne vérifie ni le balayage d'une rotation ni
le comportement d'un voisin non coopératif. Une intersection de
préférences sans preuve de trajectoire ne suffit pas. Documenter
le point de composition et les hypothèses du corps avant
d'autoriser la combinaison par profil.
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) ·
[van den Berg et al., ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[LaValle, espace des configurations et validation des segments](https://lavalle.pl/planning/ch5.pdf)

### Critères de fin

1. Identifier et documenter les combinaisons de corps, capacités
   hôtes, voisins et permis prises en charge.
2. Composer la sélection de vitesse et le regard sous les quotas
   existants et vérifier le corps et les voisins avant l'effet.
3. Exercer un trajet orienté qui respecte une contrainte de
   voisinage et un refus de couverture ou de permis.
4. Vérifier l'autorité après refus et les régressions du suivi
   orienté, de l'évitement et de la coordination directement touchées.
5. Documenter la qualification et ses limites. Actualiser le
   catalogue seulement pour les intentions effectivement couvertes.

### Prochaine action

Tracer les garanties de `PhaseWorld`, de `verifyAvoidancePhase`
et du permis. Vérifier ce que leurs enveloppes supposent de la
forme orientée avant de modifier la sélection.
