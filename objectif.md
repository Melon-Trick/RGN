# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T158 — Centre de formation observé en C et Java

### Contexte et exigences

[T24z](docs/kernel.md#formation-reference) résout le centre cinématique
d'une formation en C++. [T156](docs/build.md#coordinated-formation-binding)
qualifie l'anneau Java autour d'un repère fourni par l'hôte. Le binding
expose les places mais ne peut pas encore produire lui-même le centre
partagé à partir des observations du roster. U02, U06 et U25 demandent
ce contrôle depuis les consommateurs C et Java.

### Décisions à éprouver

Exposer le résolveur du noyau sur le snapshot partagé. Les indices
déclarés, strictement croissants, sont des identités locales au snapshot.
Transporter les révisions de formation et de population et l'epoch
attendu. Convertir seulement les indices du roster sous les plafonds
d'octets et de travail. Renvoyer par valeur une cible instantanée
avec sa vitesse et ses révisions pour que l'hôte la partage pendant
cet échantillon. Une vitesse de membre inconnue empêche le calcul
de la cible cinématique.

Recalculer les moyennes dans Java dupliquerait les règles numériques
et de fraîcheur. Une estimation décentralisée pourrait produire un
centre sans snapshot complet, avec des hypothèses de communication et
d'observabilité différentes. Le contrat demandé utilise le snapshot
de l'hôte. La cible décrit le centre des membres déclarés à l'instant
échantillonné. L'hôte conserve la publication, le repère et la validation
des mouvements.
[Franchi, Stegagno et Oriolo](https://arxiv.org/abs/1307.7170) ·
[Sepulchre, Paley et Leonard](https://collaborate.princeton.edu/en/publications/stabilization-of-planar-collective-motion-all-to-all-communicatio/) ·
[Java 25, MemoryLayout](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemoryLayout.html).

### Validation et prochaine action

Comparer le centre et la vitesse en C++ et via le paquet Java sur des
sous-ensembles explicites. Tester le roster vide, les indices incorrects,
une vitesse inconnue, une révision périmée et les quotas. Réutiliser le
centre comme cible d'une préparation physique existante et comparer les
refus. Rejouer les régressions de voisinage et de formation sur Windows
et Linux x64.
