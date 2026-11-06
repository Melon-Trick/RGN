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

### P02 — Calculer les préférences sur une lecture locale bornée

Réutiliser la population physique déjà préparée. Sa borne
de rayon étend le cube de requête pour inclure les formes
décalées du point de référence. La révision et l'index lient
un tableau immuable de groupes à cette population. L'hôte
partage ce tableau entre agents. Le filtre de groupe ne
s'applique qu'aux préférences, et le même snapshot entier
reste disponible pour l'évitement et l'admission.

SEPARATE moyenne des répulsions dont l'intensité décroît
jusqu'au rayon réglé. COHERE suit le déplacement moyen vers
les centres voisins. ALIGN moyenne les vitesses linéaires
connues. Une coïncidence ne crée pas de cap et une vitesse
inconnue ne vaut pas zéro. Les rayons, vitesses et poids
sont publics. FLOCK combine les contributions disponibles
en moyenne pondérée, réutilisable avec MOVE_VELOCITY. Cette
combinaison ne confond pas une répulsion avec une priorité
de sécurité. La priorité stricte de Couzin remplacerait
les autres préférences dans la zone proche. Reynolds motive
leur composition et Vicsek motive l'alignement local.

Le tableau de groupes évite une recherche ou une copie par
agent. Le scratch d'indices fourni par l'appelant borne K
résultats. L'agrégat coûte O(K) travail et O(1) état local,
en plus de la requête. Il suit l'ordre du provider, sans
garantie d'égalité bit à bit entre deux index spatiaux.
La mémoire d'évitement et les coûts physiques restent
séparés. Toute couverture manquante, révision périmée ou
capacité de sortie insuffisante refuse la préférence.

### Critères de fin

1. Définir les préférences composables et leurs entrées
   datées, la sélection des membres et les quotas publics.
2. Qualifier voisinage vide, répulsion, cohésion,
   alignement et coexistence des trois axes.
3. Observer les préférences sur support et en volume,
   avec refus sur preuve manquante et évitement conservé.
4. Mesurer travail et mémoire et actualiser le catalogue.

### Validation

Les 17 tests ciblés passent sur Windows et Linux. Les
quatre nouvelles catégories passent sous ASan/UBSan.
La lecture à un candidat mesure 10 crédits et 8 octets
d'indices prêtés. Ground et Volume appliquent les trois
préférences combinées, puis s'arrêtent. Un voisin hors
groupe peut empêcher la preuve de séparation. La
[documentation du noyau](docs/kernel.md#local-flock)
décrit les limites et le catalogue est à jour.

### Prochaine action

Commiter le mouvement de groupe qualifié et passer
au suivi des repères de formation.
