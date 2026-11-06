# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24j — Qualifier le steering local dans l'hôte de forces de Studio

### Contexte et exigences

U02, U06, U16–U17 et U19 demandent un moteur utilisable depuis
les démonstrations Studio. L'[enchaînement local](docs/kernel.md#local-steering-continuation)
conserve maintenant l'autorité dans un hôte d'essai. Studio possède
déjà un [contrôle physique de trajectoire](docs/studio.md#external-force-admission)
et un [repli nominal](docs/studio.md#external-nominal-fallback) pour
des passages Volume. Vérifier leur réutilisation pour une approche
locale, avec voisinage frais et arrêt physiquement observé au sol
et en volume. Le [banc Paper](docs/build.md#minecraft-ground-pending)
attend toujours l'acceptation de l'EULA.

### P01 — Qualifier la frontière sur un hôte de forces

Auditer `ForceWorld`, `ForceHost` et leurs contrôles de trace.
La composition et l'autorité restent dans les services C++ déjà
qualifiés. L'hôte traduit la préférence linéaire en mouvement
réalisable et porte le permis et le repli à la frontière.
Vérifier les horizons du voisinage pour la phase nominale et
le freinage, puis la révocation et le règlement du permis.
L'hôte de forces doit pouvoir rendre compte de son déplacement
réel après une perte d'observation.

Un adaptateur de démonstration qui applique directement la
préférence contournerait les forces. Une seconde boucle
d'autorité dans Studio séparerait le test du code produit.
Un repli qui suppose un voisin absent ne permet pas de
qualifier la perte d'observation. Commencer avec les capacités
de translation effectivement offertes par l'hôte existant,
puis identifier les limites de son modèle.
[Fox, Burgard et Thrun, commandes réalisables et arrêt](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Mayne et al., horizon glissant et faisabilité](https://experts.illinois.edu/en/publications/constrained-model-predictive-control-stability-and-optimality/) ·
[LaValle, contraintes différentielles](https://lavalle.pl/planning/ch14.pdf)

### Critères de fin

1. Raccorder la préparation locale et la preuve de frontière
   aux propriétaires physiques existants dans Studio.
2. Observer deux phases successives avec la même autorité,
   un changement de cible ou de voisinage et des contacts
   cohérents au sol et en volume.
3. Observer le freinage et son reçu après perte d'observation
   ou refus de continuation. Respecter les échéances des permis.
4. Exécuter les scénarios de développement et leurs régressions
   directes sur les builds Studio concernés.
5. Documenter les capacités réellement qualifiées et la
   reproduction des scénarios.

### Prochaine action

Identifier les responsabilités de l'hôte et les vérifications de
freinage déjà utilisées par les passages Volume. Construire le
témoin d'une phase locale en réutilisant ces interfaces.
