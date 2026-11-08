# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T150 — Suivi élastique amorti

### Contexte et exigences

Les intentions 114 `SPRING` et 115 `ELASTIC_FOLLOW` restent différées
dans le [catalogue steering](docs/steering_coverage.csv). La première
suit un point par ressort amorti. La seconde règle souplement une
distance préférée et laisse le guidage tangentiel à la composition.
Les deux doivent rester des préférences compatibles avec le pipeline
physique commun et les réglages résolus par profil. Les données
d'observation appartiennent à l'hôte.

### Décisions à éprouver

Comparer un retour explicite et une mise à jour implicite à calcul fermé
d'ordre constant sur l'erreur relative à une cible de vitesse connue.
Préférer l'évaluation amortie sur le pas annoncé si elle préserve
le comportement sous plusieurs pas de commande. Réutiliser l'epoch
de la cible et de l'observation. Isoler la loi partagée dans le
détail de steering, et mettre les stratégies concrètes sous
`algorithms/`. Le calcul de préférence peut rester sans historique
si le contrat reçoit position et vitesse relatives. Refuser les
entrées non finies, les horizons incompatibles et les directions
radiales indéterminées lorsque la consigne exige un axe.
La régulation de vitesse et d'accélération, le contrôle du corps et
les reçus restent aux propriétaires existants.

Un gain calculé sans le pas de temps peut amplifier les écarts.
Un ressort physique intégré directement au contrôleur hôte rendrait
la préférence difficile à composer avec le guidage et l'évitement.
Une commande stable sur un modèle linéaire libre ne promet pas
la convergence sous saturation, support, obstacle ou cible expirée.
Les gains, la distance et le domaine de validité doivent être
configurables. Qualifier le sens de l'amortissement et le
comportement observé avant d'exposer des garanties plus générales.

Évaluer le retour proportionnel et dérivé en fin de pas en
supposant une rampe de vitesse linéaire. L'erreur de position
se propage avec la vitesse moyenne du pas. La loi scalaire
résultante est commune au point 3D et à la distance radiale
sur un axe gelé pendant le calcul. La composante de dérive de
la cible reste additive et la recette radiale peut recevoir un
terme tangent indépendant. La période maximale est explicite.
La date limite de l'observation contrôle son utilisation au
début du pas. Elle ne certifie pas le mouvement futur de la cible.

[Reynolds, séparation du steering et de la locomotion](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[Tan, Liu et Turk, contrôle proportionnel-dérivé](https://faculty.cc.gatech.edu/~turk/my_papers/stable_pd.pdf) ·
[Baraff et Witkin, intégration implicite et amortissement](https://publications.ri.cmu.edu/large-steps-in-cloth-simulation).

### Validation et prochaine action

Lire la régulation relative, le rendez-vous et les compositions
déjà qualifiées. Vérifier leurs unités et leur traitement du pas
avant de choisir le point d'intégration. Établir un oracle
indépendant pour la convergence et l'amortissement, les axes et
le cas de coïncidence, les plafonds et les entrées expirées.
Rejouer une composition réelle sur support et en Volume sous
les reçus existants, avec conservation de la préférence
tangentielle quand elle est fournie et refus physique sur
obstacle. Mettre à jour la couverture des deux intentions avec
les preuves et les limites de la tranche.
