# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T94 — Raccorder les repères mixtes tournés aux bindings

### Contexte et exigences

U18 à U22 demandent de composer sol, relief et espace libre en gardant
un contrat de mouvement commun. [T93](docs/build.md#dimensional-ground-binding)
qualifie les repères Ground cardinaux en C et Java. Le [guide mixte T90](docs/build.md#mixed-navigation-binding)
utilise un Volume translaté et une seule autorité. Le [raccord natif T60](docs/kernel.md#noncardinal-movement-frames)
qualifie les rotations propres, les vitesses et deux bornes distinctes
d'erreur d'aller-retour. Le [backlog](remaining.md) garde cette parité ouverte.

### P01 — Passer une rotation rigide au graphe joint

Inventorier la construction du volume et des ports dans les bindings.
Transporter une rotation finie et non nulle avec une convention
explicite de quaternion scalaire d'abord. Déléguer son interprétation à
`RigidRotation` et le raccord à `JoinedMovementSource`. Conserver
les bornes distinctes de position et vitesse du raccord, le contrat
de classification en Volume local et la validation balayée en repère
monde. La rotation du repère n'implique aucune orientation de corps.

Un changement du layout C déjà consommé imposerait une rupture de
transport. Une API additive peut partager le même assembleur et garder
la translation comme cas existant. Des matrices arbitraires devraient
exclure réflexions, échelle et cisaillement. Une rotation calculée côté
Java dupliquerait la convention et les contrôles numériques. Les sources
ci-dessous décrivent les conventions de rotation et d'ordre des composantes.
[NASA NAIF](https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/req/rotation.html) ·
[SciPy Rotation](https://docs.scipy.org/doc/scipy/reference/generated/scipy.spatial.transform.Rotation.from_quat.html) ·
[Eigen QuaternionBase](https://libeigen.gitlab.io/eigen/docs-nightly/classEigen_1_1QuaternionBase.html)

### P02 — Ajouter un descripteur de repère emprunté

L'entrée additive accepte un quaternion et deux bornes d'erreur dans
un descripteur fixe. L'origine reste celle de la région Volume. Le
budget d'entrée couvre ce descripteur et le grant charge sa conversion.
L'assembleur mixte partage la construction des sources, des ports et
du plan avec l'entrée translatée. `JoinedMovementSource` vérifie les
aller-retours des états transportés. Les sources de P01 motivent un
quaternion sans échelle géométrique et une conversion dans un seul
propriétaire natif.

### Critères de fin

1. En C et Java, retrouver les mêmes états et vitesses mondiales dans
   des trajets sol–vol–sol avec rotations cardinale et non cardinale.
2. Confirmer l'arrivée observée et le règlement de l'autorité native
   sur les deux liaisons, avec des vitesses non nulles aux ports.
3. Refuser le quaternion invalide, les erreurs distinctes de conversion
   et les incompatibilités d'entrée avant transfert d'autorité.
4. Vérifier la classification locale, la preuve monde et les limites
   d'entrée et de travail.
5. Vérifier Windows et Linux x64, le transport généré et les régressions
   directes des guides mixtes translatés et des repères natifs.

### Prochaine action

Les contrats ciblés sont qualifiés sur Windows et Linux x64.
[Résultats](docs/build.md#rotated-mixed-binding). Clore T94 puis ouvrir
la qualification de deux corps coordonnés sur Paper.
