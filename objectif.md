# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24h — Évitement sous limite d'accélération

### Contexte et exigences

U02, U04, U19 et U21 demandent des vitesses compatibles avec
la locomotion. L'[approche directe](docs/kernel.md#direct-steering-avoidance)
et le [suivi guidé](docs/kernel.md#oriented-following-avoidance)
partagent l'évitement. Le [plan hôte](docs/kernel.md#planar-avoidance)
contraint désormais la vitesse terminale. La préférence initiale
peut déjà respecter l'accélération, mais une projection d'évitement
peut la déplacer en dehors de la variation atteignable. L'admission
refuse alors la phase, même si une autre vitesse satisferait
l'accélération et le voisinage. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend
toujours l'acceptation de l'EULA.

### P01 — Chercher dans l'enveloppe atteignable

Vérifier comment décrire la variation maximale à partir de la
vitesse observée, de la durée et des limites du modèle. Étudier
l'intersection de l'enveloppe de variation avec la boule de vitesse,
les demi-espaces des voisins et le plan hôte optionnel. Distinguer
la borne de variation terminale, les limites physiques sur la phase
entière et le cas d'une survitesse observée. Une solution géométrique
ne dispense ni du modèle hôte ni du contrôle continu.

Limiter la variation après projection peut casser une contrainte
de voisinage. Une grille de vitesses pourrait manquer une région
faisable étroite et changer le coût en fonction de la résolution.
Examiner si le calcul incrémental actuel peut traiter l'intersection
des boules et de leurs sections sans allouer un second espace de
travail ni agrandir le budget. Conserver les refus pour intersection
vide ou certification numérique impossible.
[Fox, Burgard et Thrun, fenêtre dynamique atteignable](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Van den Berg et al., contraintes ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Boyd et Vandenberghe, projection sur un ensemble convexe](https://web.stanford.edu/~boyd/cvxbook/)

### Critères de fin

1. Définir les limites applicables et leur provenance, y compris pour
   les phases orientées et les observations déjà en survitesse.
2. Chercher et certifier une vitesse dans l'ensemble atteignable
   sans affaiblir les contraintes de voisinage ni les quotas.
3. Qualifier une phase où la projection habituelle est irréalisable
   et où une solution atteignable existe, en plan et en espace.
4. Vérifier les refus, la trajectoire observée et les régressions
   des phases sans cette sélection et des guides.
5. Documenter les coûts, les preuves et les capacités encore ouvertes.

### Prochaine action

Construire le témoin analytique dans le corpus du projecteur.
Auditer ensuite le calcul de l'enveloppe à partir des profils
et de l'observation courante avant de définir le contrat de phase.
