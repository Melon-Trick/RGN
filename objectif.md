# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18h : reprise du trajet mixte depuis une observation en vol

### Contexte et exigences

[D82](docs/studio.md#mixed-force-host) qualifie le maintien après un freinage
aérien. [D83](docs/studio.md#studio-mixed-journey) qualifie le trajet natif
Ground–Volume–Ground et la publication après réception. Le plan mixte actuel
part sur support. Un arrêt au milieu du vol laisse un état libre connu.
L'arrêt immédiat après le décollage peut aussi laisser un état physique
admis dans le monde mais sous le Volume de recherche déclaré. Dans les
deux cas, la reprise doit partir de la pose et de la vitesse observées.

### Travail et critères de fin

1. Auditer les ancres du provider Volume, la couverture de la scène et la
   conservation des observations dans `SceneJourney`. Comparer une ancre
   exacte dans le Volume, un raccord de récupération déclaré depuis le
   monde connu et l'élargissement du Volume. Documenter les critères
   d'admission, les limites, les coûts et l'identité des sources.
2. Interrompre une recherche exécutée, observer le freinage, puis demander
   explicitement une reprise vers un support. La recherche et la première
   commande reprennent la pose, la vitesse, le corps, la scène et l'horloge
   réels. La nouvelle autorité n'est obtenue qu'après la libération observée
   de la précédente. Une reprise depuis une zone connue hors du graphe
   réclame une transition physique déclarée ou un refus typé, sans projection.
3. Vérifier le vol repris et la réception, le maintien lors d'un refus de
   géométrie ou de ressources, et le comportement de la scène en cas de
   publication demandée pendant la reprise. Les essais distinguent une
   absence de données d'un obstacle confirmé et du dépassement de budget.
4. Qualifier trois à cinq catégories ciblées sur Windows/Linux, avec les cas
   physiques sous ASan/UBSan et un scénario par l'entrée Windows de Studio.
   Documenter la couverture avant de remplacer la tâche courante.

### Sources à confronter

[LaValle, planification sous contraintes différentielles](https://lavalle.pl/planning/ch14.pdf),
[OMPL, propagation d'un état de contrôle](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html),
[Detour, connexions explicites](https://recastnav.com/structdtOffMeshConnection.html).

### Prochaine action

Comparer l'ancre aérienne réellement observée aux bornes du provider dans
les scénarios Studio de maintien. Choisir une admission physique qui conserve
les données connues, les limites et le modèle commun de mouvement.
