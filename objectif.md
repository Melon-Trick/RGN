# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T26c — Descente de gradient pour le smoothing

### Contexte et exigences

U03, U04, U07, U19, U20 et U24 demandent
une descente de gradient utilisable seule et
en chaîne. T26b fournit le raccord `reshape`
pour proposer des nœuds internes sous permission,
avec validation physique, jonctions protégées,
coût exact et publication atomique.

### P01 — Optimisation locale sous les contraintes du trajet

Comparer un gradient géométrique local sur
les positions internes, une optimisation avec
champ de distance et une méthode covariante.
Le premier peut fonctionner avec les données
du trajet existant. Un champ de distance demande
une capacité hôte explicite et une couverture
suffisante. Une méthode covariante demande
une métrique et une résolution supplémentaires.
Évaluer une énergie discrète de régularité
avec fidélité au trajet, un déplacement borné
et un nombre d'itérations et de crédits explicite.
Les fenêtres conservent leurs extrémités et leur
autorité. Le balayage vérifie la proposition
physique comme dans les autres passes.

Dolgov et al. affinent une trajectoire issue d'une
recherche par optimisation numérique. Zucker et al.
séparent les termes de régularité et d'obstacle.
Quinlan et Khatib décrivent la déformation locale
d'un chemin à partir d'une route existante, avec
une notion explicite de dégagement. Ces sources
motivent la séparation du calcul de proposition,
de la couverture géométrique et de l'admission.
[Dolgov et al., Practical Search Techniques](https://ai.stanford.edu/~ddolgov/papers/dolgov_gpp_stair08.pdf) ·
[Zucker et al., CHOMP](https://publications.ri.cmu.edu/chomp-covariant-hamiltonian-optimization-for-motion-planning) ·
[Quinlan et Khatib, Elastic Bands](https://khatib.stanford.edu/publications/pdfs/Quinlan_1993_ICRA.pdf)

### Critères de fin

1. Définir l'énergie, les unités, le pas, la limite
   de déplacement et les critères d'arrêt.
2. Vérifier l'amélioration mesurée, les cas
   dégénérés et les quotas sans élargir le trajet
   admis.
3. Qualifier la stratégie seule et en chaîne
   sous le même modèle physique et la même
   autorité. Vérifier les refus et les protections.
4. Documenter les limites du gradient local et
   la couverture réelle.

### Prochaine action

Définir une énergie et un pas vérifiables sur
des nœuds ordonnés, puis raccorder les propositions
au service physique de T26b.
