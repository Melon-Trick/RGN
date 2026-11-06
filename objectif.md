# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24s — Tenir une position 3D sous gravité

### Contexte et exigences

U03, U04, U06 et U19 demandent des intentions composables et des
mouvements exécutables par l'hôte. HOVER vise une position 3D
approximativement constante. Le [maintien par forces](docs/studio.md#free-control-native)
peut compenser la gravité à l'arrêt. Il reste à qualifier une
intention de position continue qui corrige un écart observé et
conserve l'autorité de mouvement. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend l'acceptation
de l'EULA.

### P01 — Auditer la référence de position et sa réalisation

Comparer ARRIVE, une régulation de distance à zéro autour d'un
point hôte et une consigne STOP. Déterminer comment fournir une
référence stable et révisable, une tolérance de position et un
rythme d'observation avec les propriétaires actuels. Vérifier la
réaction à un écart initial, à une vitesse résiduelle et à un
changement de révision. Un maintien de vitesse n'efface pas un
écart de position. Une boucle de forces dupliquée imposerait un
modèle de vol au noyau.

PX4 et ArduPilot documentent le maintien de position avec une
estimation valide et des commandes d'orientation séparées.
Reynolds distingue l'arrivée vers un objectif et la réalisation
par le modèle de locomotion. Leurs véhicules et lois de commande
ont leurs propres hypothèses. Vérifier le comportement mesuré
sur les mouvements et la gravité du banc RGN.
[PX4, mode Hold](https://docs.px4.io/main/en/flight_modes_mc/hold) ·
[ArduPilot, mode Loiter](https://ardupilot.org/copter/docs/loiter-mode.html) ·
[Reynolds, Arrival](https://www.red3d.com/cwr/steer/gdc99/)

### Critères de fin

1. Définir le point de maintien, son repère et les tolérances
   avec les primitives existantes ou une extension motivée.
2. Observer le maintien et la correction d'un écart en volume
   sous gravité dans l'hôte de forces de développement.
3. Qualifier les refus avant effet sur capacité, couverture
   ou observation périmée, et vérifier les reçus de l'autorité.
4. Documenter les résultats et limites, actualiser le catalogue
   et rejouer les régressions ciblées.

### Prochaine action

Examiner les modèles de force et les compositions de cible
disponibles. Séparer la compensation d'une force externe du
contrôle de position et relever les chemins déjà utilisables.
