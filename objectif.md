# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T27d — Franchir un vide entre deux appuis sur Paper

### Contexte et exigences

U03 et U19–U23 demandent des mouvements décrits par l'hôte,
vérifiés avec le corps et la géométrie, puis observés sous une seule
autorité. Le [saut sur le joueur connecté](docs/build.md#minecraft-player-native-jump)
dispose déjà du regard anticipé, d'une trace admise et d'une réception
confirmée sur sol uniforme. Qualifier maintenant un vrai franchissement
entre deux appuis distincts. Le premier terrain utilise des blocs pleins
sur des plateformes de même hauteur et une bande vide plus large que
l'empreinte du corps. Les hauteurs différentes et les surfaces composites
gardent leurs propres qualifications.

### P01 — Séparer la preuve d'appui et la preuve du passage

Capturer une géométrie chargée, bornée et révisée, avant publication.
La géométrie hôte donne des identités distinctes aux deux surfaces. La
prédiction doit résoudre l'appui à partir de l'empreinte et de la
géométrie à chaque état au sol, et déclarer les ticks en vol sans appui.
Le validateur vérifie le volume balayé et les appuis obligatoires
depuis la même vue immuable. Le port de test conserve l'autorité
native unique et utilise la géométrie Paper observée pour confirmer
l'appui de réception. Un état inconnu ou périmé ne vaut pas appui.

La présence d'un lien entre deux surfaces décrit une possibilité de
route. La propagation physique et la preuve de couverture déterminent
si ce corps peut la traverser. Une règle exigeant du sol sous tout le
trajet empêcherait le saut. La remplacer par la seule vérification
des extrémités admettrait des collisions et des appuis intermédiaires
fictifs. Réutiliser la trace échantillonnée et l'autorité existante.
Garder la validation conservatrice du balayage tant qu'elle suffit au
corpus. Éviter un nouveau mouvement métier dans le noyau et un
assouplissement global du validateur Ground.
[Detour, lien entre surfaces](https://recastnav.com/structdtOffMeshConnection.html) ·
[Paper, géométrie de collision des blocs](https://jd.papermc.io/paper/26.1.2/org/bukkit/block/Block.html#getCollisionShape()) ·
[LaValle, propagation avec dynamique](https://lavalle.pl/planning/ch14.pdf) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html)

### Critères de fin

1. Identifier les deux appuis sur géométrie réelle et refuser une
   capture incomplète, hors quota ou périmée.
2. Vérifier hors serveur que la trace quitte le premier appui,
   traverse le vide et atteint le second avec le volume balayé du
   corps. Rejouer le contrat du sol uniforme.
3. Observer sur le joueur Paper le regard avant l'appel, le
   franchissement, la réception sur le second appui et le repos
   avec le reçu natif, sans écriture de pose.
4. Refuser avant commande un franchissement hors de portée ou une
   réception physiquement obstruée, selon le résultat de la preuve.

### Prochaine action

Construire le contrat hors serveur de deux surfaces séparées avec
identifiants stables. Utiliser la même capture pour prédire les
contacts et vérifier le passage, puis exercer les cas positif et
négatif avant le lancement du client connecté.
