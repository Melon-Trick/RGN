# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T98 — Qualifier les transitions Ground–Volume sur Paper

### Contexte et exigences

U03 et U19–U22 demandent des mouvements déclarés par l'hôte et un
même moteur pour les différents domaines. Le [binding mixte](docs/build.md#rotated-mixed-binding)
qualifie déjà les ports et une autorité commune en Java. Paper
dispose d'un [parcours sur support](docs/build.md#minecraft-ground-server)
et d'un [détour Volume observé](docs/build.md#minecraft-volume-server).
Relier ces preuves dans le même parcours d'un corps, sur le serveur.

### P01 — Relier les domaines par des ports physiques

Raccorder `MixedPlanner` aux captures et aux ports de commande
Paper existants. Déclarer le départ d'un support et la réception sur
un autre support en conservant la position et la vitesse observées
aux frontières. Valider l'enveloppe entière et l'appui demandé avant
de commander la transition. Garder l'autorité et les clés de reçu
du pilote commun. Un changement de mode physique est un effet de
l'hôte déclenché par une commande admissible.

Deux plans séparés avec un changement d'autorité laisseraient la
jonction physique sans preuve. Assimiler la réception à la proximité
géométrique ne prouverait pas le contact. Préserver les hypothèses
de T97 sur le mannequin et les blocs pleins. Mesurer la présence ou
l'absence d'appui à la fin des ticks qui traversent les ports et
garder le vol du joueur connecté dans sa propre qualification.
[LaValle, planification hybride](https://msl.cs.uiuc.edu/~lavalle/planning/book.pdf) ·
[Detour, liens explicites hors maillage](https://github.com/recastnavigation/recastnavigation/blob/main/Detour/Include/DetourNavMesh.h) ·
[Paper, contrats physiques d'entité](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Entity.html)

### P02 — Un contact mesuré sans changer la gravité

Le même mannequin reste à gravité neutralisée pendant les trois modes.
La calibration Windows vérifie l'approche libre, la collision verticale,
le déplacement horizontal sur appui et le décollage. Pour une
réception ou une avance sur support, le contrôleur demande un léger
déplacement sous la face dont la présence a été validée. Paper le
tronque à la face et confirme l'appui. Les reçus dérivent la vitesse
du déplacement réalisé sur les axes tangents et lisent l'appui
Paper avant de résoudre son identité dans la capture. La vitesse
normale au contact est celle mesurée après impact. Le déplacement
vertical incluait la chute du dernier tick et faisait refuser le
segment Ground suivant. Un changement de gravité en cours de tick
aurait ajouté un second effet à synchroniser.

Les balayages Ground facturent les mêmes cellules et le trajet mixte
vérifie l'identifiant réel du support. Le premier essai a trouvé deux
identifiants de part et d'autre du mur. Le banc Ground historique
conserve son contrat à un seul support, le seul qu'il peut confirmer
dans ses reçus. Une première ouverture aux supports distincts y
faisait passer la réparation d'environ 553 000 à 4,28 millions de
crédits. Les deux contrats partagent le même balayage.
Pour les ports verticaux, la
face d'appui seule borne la marge inférieure. Les cellules dont
l'intérieur intersecte le volume restant sont vérifiées. Le Volume
libre conserve le balayage fermé habituel. Ces choix restent dans le
périmètre des blocs pleins et des ports verticaux de la fixture.
Les alternatives et les sources de P01 s'appliquent à ce raccord.

### Critères de fin

1. Admettre un guide Ground–Volume–Ground et mesurer les deux ports
   sur le même mannequin, avec appuis, vitesses, clés et révisions.
2. Observer un départ réellement sans appui et une réception sur
   le support demandé, avec arrivée sous la même autorité.
3. Refuser un port obstrué et une réception sans support avant
   publication de l'effet concerné.
4. Rejouer les régressions Paper et Java directement touchées
   sous Windows et Linux x64.

### Prochaine action

Le guide de cinq phases et les deux refus passent sur Paper sous
Windows et Linux. Le banc Ground Linux revient à 552 608 crédits
après rétablissement du contrat à un seul support. Terminer les
régressions groupe et Volume, puis vérifier le code final avec le
guide mixte sur les deux systèmes et le coût Ground sur Windows.
