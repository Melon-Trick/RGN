# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24o — Exprimer une décélération de steering

### Contexte et exigences

U02, U04, U06 et U19 demandent des stratégies composables,
des paramètres explicites et une réalisation validée par
l'hôte. `BRAKE` demande une réduction de vitesse. Le
[steering direct](docs/kernel.md#direct-steering-setpoints)
peut demander une vitesse nulle et les
[consignes d'accélération](docs/kernel.md#steering-acceleration)
intègrent un vecteur de variation. Le [banc Paper](docs/build.md#minecraft-ground-pending)
attend l'acceptation de l'EULA.

### P01 — Comparer le freinage demandé et l'arrêt physique

Étudier une consigne de décélération explicite, appliquée
dans la direction opposée à la vitesse observée et bornée
au repos sur l'intervalle. Comparer la consigne et STOP,
les plafonds du profil et le sens d'une décélération nulle.
Vérifier la priorité de la composition et de l'évitement
ainsi que la distinction avec le freinage d'urgence lors
d'une interruption. La décroissance passive de COAST
dépend du modèle hôte et garde son propre contrat.

Fixer instantanément la vitesse à zéro contournerait la
locomotion. Déduire une traînée de la seule décélération
attribuerait au corps une dynamique non déclarée. L'arrêt
garanti dépend de la trajectoire, des contacts, des obstacles
et de l'observation physique.
[Reynolds, steering et limites du corps](https://www.red3d.com/cwr/steer/gdc99/) ·
[Fox, Burgard et Thrun, arrêt admissible](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Box2D, amortissement du corps](https://box2d.org/documentation/md_simulation.html)

### Critères de fin

1. Définir la consigne typée, son unité, sa portée et son
   raccord au registre et aux profils.
2. Qualifier la réduction de vitesse, le repos, la borne
   d'accélération et la composition sans inversion.
3. Observer la réalisation au sol et en volume, avec refus
   avant effet quand la locomotion ou la couverture manque.
4. Documenter la preuve ciblée et les limites du mode.

### Prochaine action

Auditer STOP, les consignes directes, la politique d'évitement
et les chemins d'arrêt de l'autorité. Fixer la relation entre
décélération souhaitée et contrôle physique de la trajectoire.
