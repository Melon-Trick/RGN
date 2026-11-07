# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T76 — Fermer un passage Paper pendant le déplacement

### Contexte et exigences

U03, U05, U18 et U21 demandent que le monde réel, les décisions
de planification et l'autorité d'exécution gardent leurs contrats.
[T75](docs/build.md#minecraft-ground-terrain-repair) qualifie une
fermeture avant admission et l'arrivée après réouverture. Le
[banc d'arrêt](docs/build.md#minecraft-ground-server) arrête un corps
en mouvement sans édition. Il faut les composer sur une autorité
engagée quand un mur apparaît assez loin pour permettre l'arrêt.

### P01 — Adopter l'édition entre deux effets physiques réglés

À une frontière de tick, confirmer le résultat de l'ancienne
commande et lire le corps. Réutiliser la capture de collision et la
réparation du banc, publier la révision au thread propriétaire et
demander l'interruption avant tout nouvel avancement. L'adoption du
snapshot de planification garde le propriétaire et le grant actifs.
Si un effet n'a pas de résultat établi, préserver sa clé et son
autorité jusqu'à réconciliation. Une édition entre proposition et
reçu n'est pas simulée par un reçu synthétique.

Rejouer l'ancienne trajectoire franchirait une géométrie révoquée.
Recréer la session perdrait le reçu qui autorise la libération.
Le banc borne la géométrie et la distance de freinage par le choix
de la zone où il édite. Une fermeture dans le corps ou une perte
de couverture exige son propre contrat. La reprise physique après
l'arrêt restera une qualification distincte.
[LaValle, planification avec retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Birrell et Nelson, identité d'un effet et résultat](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[Paper, fin du tick serveur](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[Koenig et Likhachev, changement du graphe et réparation](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)

### Critères de fin

1. Observer un corps mobile sous une autorité connue, puis une
   fermeture réelle sur Paper avant la prochaine commande.
2. Vérifier que le même grant émet l'interruption, que l'ancien trajet
   n'avance plus et que le reçu confirme la libération sans arrivée.
3. Vérifier la position et la vitesse du corps à l'arrêt, le refus
   du trajet sous la nouvelle révision et l'ordre des événements.
4. Rejouer les contrats ciblés de tick et les scénarios Paper existants
   sur Windows et Linux x64.

### Prochaine action

Identifier dans le banc le point entre le reçu de fin de tick et la
proposition suivante. Étendre le raccord du monde courant pour
transmettre la nouvelle révision à l'arrêt sous l'autorité existante.
