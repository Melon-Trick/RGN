# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24r — Composer les consignes d'altitude et de profondeur

### Contexte et exigences

U03, U04, U06 et U19 demandent des mouvements composables, avec un repère
et une physique déclarés par l'hôte. Le catalogue distingue ASCEND,
DESCEND, MAINTAIN_ALTITUDE et MAINTAIN_DEPTH. La correction de distance
à un plan et la consigne de direction sont déjà disponibles. Il reste
à vérifier leur composition pour commander la verticale tout en
conservant une intention tangentielle et les limites existantes. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend l'acceptation
de l'EULA.

### P01 — Auditer la référence et la composition

Distinguer une distance signée à partir d'un datum et une vitesse le
long d'un axe fourni par l'hôte. Comparer la composition via le plan
existant, une consigne normale explicite et une direction de translation
qui remplacerait la vitesse entière. Vérifier les conventions opposées
pour altitude et profondeur, la fraîcheur de la référence et la place
du plafond terminal. Une verticale mondiale implicite empêcherait les
repères translatés ou retournés. Un modèle physique de vol ou de nage
spécialisé sortirait de la frontière des mouvements hôtes.

ROS REP 103 documente les conventions où la coordonnée verticale croît
dans des directions opposées. PX4 sépare le maintien d'altitude des
consignes actives de montée et de descente. ArduSub distingue un
maintien de profondeur dépendant de son capteur d'un suivi du fond.
Ces choix motivent un repère explicite et une consigne typée. Leurs
contrôleurs physiques restent spécifiques à leurs véhicules.
[ROS REP 103, conventions de repère](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst) ·
[PX4, mode altitude](https://docs.px4.io/main/en/flight_modes_mc/altitude) ·
[ArduSub, modes de profondeur](https://ardupilot.org/sub/docs/modes.html)

### Critères de fin

1. Définir le datum, le sens signé et la validité de la référence.
2. Composer une demande verticale avec une intention tangentielle,
   l'orientation et le plafond terminal dans les propriétaires existants.
3. Observer le mouvement sur l'hôte de test en volume, y compris
   dans un autre repère, et qualifier les refus sur support ou capacité
   incompatible.
4. Mettre à jour le catalogue et documenter les limites avec les
   régressions des consommateurs directs.

### Prochaine action

Examiner l'axe normal du registre et la préparation hôte. Déterminer
les formes de consignes réutilisables et la part qui demande un
nouveau calcul ou seulement une composition.
