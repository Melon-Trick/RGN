# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24y — Composer le mouvement local d'un groupe

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent un steering de
groupe réglable qui garde les limites du corps et de
l'hôte. SEPARATE, COHERE et ALIGN utilisent les voisins
pertinents. FLOCK combine leurs préférences. Le snapshot
`NeighborSource` partage déjà observations, couverture et
index. La projection ORCA et l'admission physique traitent
ensuite la sécurité, avec des garanties distinctes du
comportement de groupe. Le banc Paper attend toujours
l'acceptation de l'EULA.

### P01 — Auditer la lecture du voisinage et les préférences

Comparer un agrégat local sur le snapshot existant, un
balayage de toute la population et un centre global calculé
par l'hôte. Séparer le groupe d'intérêt des autres corps
qui restent des obstacles pour l'évitement. Examiner
les observations de position seule, les coïncidences,
les symétries et l'ordre de sommation. Identifier les
rayons, poids et quotas à rendre explicites. Comparer
combinaison pondérée et priorité par zone, sans ajouter
une nouvelle autorité de mouvement.

Reynolds compose les règles locales d'un acteur avec sa
physique. Couzin et al. distinguent les zones de
répulsion, d'orientation et d'attraction et montrent
que leur portée affecte la forme du groupe. Vicsek et
al. isolent l'alignement du voisinage à vitesse fixée.
Ces modèles éclairent les préférences locales. La
sécurité continue reste celle de l'admission RGN.
[Reynolds, Flocks, Herds, and Schools](https://www.red3d.com/cwr/papers/1987/boids.html) ·
[Couzin et al., Collective memory and spatial sorting](https://pubmed.ncbi.nlm.nih.gov/12297066/) ·
[Vicsek et al., Self-Driven Particles](https://journals.aps.org/prl/abstract/10.1103/PhysRevLett.75.1226)

### Critères de fin

1. Définir les préférences composables et leurs entrées
   datées, la sélection des membres et les quotas publics.
2. Qualifier voisinage vide, répulsion, cohésion,
   alignement et coexistence des trois axes.
3. Observer les préférences sur support et en volume,
   avec refus sur preuve manquante et évitement conservé.
4. Mesurer travail et mémoire et actualiser le catalogue.

### Prochaine action

Examiner la sélection bornée de NeighborSource et le
raccord de MOVE_VELOCITY à l'évitement et à l'autorité.
