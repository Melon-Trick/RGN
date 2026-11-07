# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T75 — Qualifier une réparation de terrain sur Paper

### Contexte et exigences

U03, U05, U18 et U21 demandent une réparation incrémentale pilotée
par l'hôte, avec la géométrie et le corps réels. Le
[banc Paper Ground](docs/build.md#minecraft-ground-server) vérifie
trois scènes séparées. Les [bindings de session](docs/build.md#binding-atomic-repair-departure)
réparent et réadmettent sur un graphe révisé hors serveur. Il manque
une fermeture suivie d'une réouverture sur le même terrain Paper,
avec un lot complet d'états fourni sans hypothèse sur leur nombre.

### P01 — Décrire les IDs de la source Ground générée

La source Ground générée possède une plage dense issue de la table
de ses états. Exposer la plage exacte et sa révision en lecture
constante, via le propriétaire qui connaît cette table. C et Java
doivent distinguer une plage prise en charge d'une source sans ce
contrat. Le lot du banc énumère la plage sous les quotas de réparation.
Les IDs d'un seul chemin manquent des arcs susceptibles de rouvrir.
Une recherche spatiale des arcs concernés serait préférable sur de
grands mondes mais requiert leurs enveloppes et une preuve de couverture.
Le sur-ensemble complet est réservé à une petite fixture bornée.

### P02 — Réviser les obstacles en gardant les mêmes appuis

Dans le banc isolé, conserver les appuis et la politique d'échantillonnage
du graphe. Modifier une obstruction, capturer un snapshot de validation
et publier la révision sur le tick propriétaire. Vérifier le blocage,
rouvrir dans la même session, puis exécuter depuis l'état physique
observé. Réutiliser la boucle de reçus du banc. Toute édition modifiant
les états canoniques exige une nouvelle source. Le lot ne qualifie
que les éditions de la zone de collision à topologie d'appuis fixe.

[Koenig et Likhachev, réutilisation et modification du graphe](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) ·
[Pivtoraiko, Knepper et Kelly, identités d'états et arcs physiquement faisables](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Paper, lecture à la fin du tick serveur](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html)

### Critères de fin

1. Qualifier la plage Ground, sa provenance et l'absence de ce contrat
   pour une source qui ne le propose pas. Exercer les quotas du lot.
2. Sur le serveur Paper isolé, fermer et rouvrir le passage, vérifier
   les états de planification et l'absence de déplacement pendant le refus.
3. Observer le mouvement réadmis et l'arrivée du corps sur Paper.
4. Rejouer les tests ciblés Ground C/Java et le banc Paper statique
   pour protéger la géométrie, les reçus et les autres parcours.

### Prochaine action

Vérifier le domaine exact des IDs du provider Ground et exposer la
plage avec la révision de source, puis raccorder la session au
banc Paper dans son arbre de test réutilisable.
