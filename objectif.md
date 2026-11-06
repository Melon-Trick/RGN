# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24f — Approche directe avec évitement

### Contexte et exigences

U02, U04–U06 et U19 demandent des préférences composables avec les
contraintes physiques et multi-agent. `SEEK_WHILE_AVOIDING` reste ouvert dans
le [catalogue](docs/steering_coverage.csv). La [phase orientée locale](docs/kernel.md#steering-oriented-execution)
exécute une composition instantanée depuis l'observation hôte. Le
[suivi adaptatif orienté](docs/kernel.md#oriented-following-avoidance) raccorde
déjà l'évitement sous attestation de couverture et avec vérification des permis.
Le [banc Paper](docs/build.md#minecraft-ground-pending) attend toujours
l'acceptation de l'EULA.

### P01 — Réutiliser les preuves d'admission sur une préférence directe

Auditer la frontière commune entre la phase locale et le suivi de guide.
La cible directe fournit la préférence de translation. Le voisinage et
la vitesse d'évitement donnent une proposition sous leur modèle.
Le corps et les contacts restent vérifiés par la phase physique
préparée, avec les preuves de voisinage et de coordination requises.
Garder une seule autorité et les quotas publics. Distinguer une phase
réalisable et sûre dans son horizon d'une progression garantie vers
la cible.

Une somme pondérée de SEEK et de répulsion ne fournit pas de contrôle
de collision. Un faux guide imposerait des extrémités et une politique
de suivi à un déplacement local. Un second service d'évitement
dupliquerait les preuves et les contrôles de permis. Vérifier les
interfaces existantes avant de choisir la taille du raccord.
[Reynolds, composition du steering](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) ·
[Van den Berg et al., ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[LaValle, validation du mouvement](https://lavalle.pl/planning/ch5.pdf)

### Critères de fin

1. Composer la préférence directe depuis la cible et l'observation du corps
   avec le service d'évitement existant, sous une configuration explicite.
2. Préparer et vérifier la phase réellement proposée, avec le corps,
   le monde, la couverture des voisins et les permis applicables.
3. Observer une progression et un évitement sur un hôte sol et un hôte
   volume, dont au moins un acteur externe non coopératif.
4. Vérifier les refus pour couverture, époque, capacité ou quota invalides,
   sans publication de commande dangereuse.
5. Documenter les preuves, les hypothèses et la couverture du catalogue.

### Prochaine action

Comparer les chemins de préparation de `buildSteeringExecution` et
du suivi adaptatif. Localiser le point où partager la proposition et
les preuves d'évitement avant de toucher au contrat public.
