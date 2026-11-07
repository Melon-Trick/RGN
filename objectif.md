# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T80 — Coordonner un trajet sol–vol–sol dans Studio

### Contexte et exigences

U02, U16, U18, U19 et U21 demandent une coordination commune aux
domaines, avec des mouvements fournis par l'hôte. Le [trajet mixte
natif](docs/kernel.md#ground-volume-transitions) et le [banc mixte
Studio](docs/studio.md#studio-mixed-journey) qualifient déjà le passage
sol–vol–sol d'un corps. `CoordinatedJourney` qualifie le groupe sur
Ground ou Volume et limite son entrée à une seule famille de
mouvements. Il faut qualifier une paire dont un membre franchit
les domaines sous le même contrôle de groupe qu'un autre corps.

### P01 — Composer les phases physiques et vérifier le créneau commun

Reprendre les offres du trajet mixte pour préparer les phases avec
leurs appuis, leur poussée et leurs endpoints déclarés. Déterminer
le support à partir des contacts et du modèle de chaque phase.
Utiliser les mêmes observations horodatées, preuves de séparation,
grants et reçus que pour les autres parcours du groupe. Une phase
sur appui ou en espace libre conserve sa propre preuve physique.
Un maintien ou une transition sans couverture bloque l'admission.

Lancer un pilote par domaine ferait perdre l'horloge commune et la
preuve de séparation au moment du franchissement. Déduire le type
de contact de la seule géométrie du point ignorerait le mouvement
et les capacités de l'hôte. Vérifier d'abord les limites de
l'actuation existante avant d'élargir ses combinaisons de contacts.
[Phillips et Likhachev, mouvements et maintiens dans les intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Pivtoraiko, Knepper et Kelly, états, primitives et raccords physiques](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, vérification de trajectoire et espace des configurations](https://lavalle.pl/planning/ch5.pdf)

### Critères de fin

1. Exécuter dans Studio un trajet sol–vol–sol pendant qu'un second
   corps se déplace ou se maintient sous la même horloge.
2. Observer les contacts, la séparation, les reçus et les arrivées,
   avec une seule autorité engagée par corps.
3. Vérifier un conflit de trajectoires, un défaut de support ou de
   couverture et un refus sous quota sans publication partielle.
4. Rejouer les parcours mixtes et coordonnés directement concernés
   sur Windows et Linux x64.

### Prochaine action

Comparer l'assemblage du trajet mixte de `SceneJourney` et les
hypothèses de `CoordinatedJourney` sur la durée, le modèle et
l'appui. Choisir la frontière de réutilisation, puis préparer
un premier créneau à deux corps avec preuves de contact et de
séparation à l'admission.
