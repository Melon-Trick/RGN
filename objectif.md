# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **20/22**, objectif actif.

## Tâche courante — T175 — Qualification du steering composable

### P01 — Vérifier les contrats des compositions et les limites du catalogue

#### Contexte

U06, U07, U16, U19 et U25. Le [catalogue](docs/steering_coverage.csv) recense
les 126 intentions du [document utilisateur](docs/edgn/steering.txt). Les IDs
et noms correspondent à la référence. L'état du catalogue compte 31 entrées
natives, 67 composées et 28 responsabilités hôtes. Ces statuts décrivent la
répartition des responsabilités. Ils n'établissent ni la réalisation physique
du comportement ni la compatibilité de toutes les combinaisons.

#### Décision, alternatives et limites

Prendre les contrats exécutables et leurs cas d'échec comme preuves de
compatibilité. Vérifier les axes de translation et d'orientation, les
pondérations, les gardes avec données hôtes et la continuité du mouvement
admis sous les quotas du profil. Conserver les préférences dans le registre
et le contrôle du corps dans l'admission. Les tactiques du jeu restent dans
l'application et les compositions réutilisent leurs primitives. Une factory
par intention multiplierait les chemins publics sans apporter de preuve
sur les axes, l'actionneur ou les collisions. Une trace de préférence seule
ne permettrait pas de qualifier le mouvement réel. La réciprocité et les
garanties des groupes restent dans le point multi-agent.

[Reynolds, combinaison et locomotion](https://www.red3d.com/cwr/steer/gdc99/),
[Arkin, composition des schémas moteurs](https://sites.cc.gatech.edu/ai/robot-lab/online-publications/ieee/motor89.pdf),
[Van den Berg et al., vitesse préférée et vitesses admissibles](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf).

#### Validation et prochaine action

Les cinq contrats de recette et les cinq contrats d'exécution physique
ciblés passent sur Windows et Linux. Le banc de forces reproduit deux
inversions de vitesse au sol et trois en volume pour PURSUE. La distance
finale est respectivement de 0,9166 et 0,1371 après huit secondes. La
préférence appelle SEEK sur la position prédite, à vitesse maximale
tant que l'écart est non nul. Le contrat du banc vérifie la réduction
de distance. Il permet encore les inversions.

Le [rejeu des traces](docs/kernel.md#steering-realization) distingue la
poursuite d'une cible prédite et le maintien d'une distance ou d'une
bande. Dans ce banc, les régulations annulent presque la vitesse relative
à la cible au dernier reçu. Vérifier le passage de la poursuite au suivi
via les gardes du DSL et les mêmes paramètres de profil. Établir les
conditions de transition, la continuité et le comportement sur une cible
périmée avec les propriétaires existants. Documenter les compositions
compatibles et leurs limites dans les pages existantes.
