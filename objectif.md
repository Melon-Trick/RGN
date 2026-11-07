# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T95 — Qualifier deux corps coordonnés sur Paper

### Contexte et exigences

Le [backlog](remaining.md) demande une intégration Minecraft observée
et une coordination sous une autorité par corps. [T91](docs/build.md#group-start-binding)
qualifie le départ groupé C et Java dans un hôte sérialisé de test.
Le [banc Paper](docs/build.md#minecraft-ground-server) utilise déjà les
lectures physiques du serveur, les hitboxes et les reçus d'un corps.
Les contrats doivent se rencontrer dans le serveur isolé existant.

### P01 — Un lot par tick Paper et des observations individuelles

Tracer `TickJourney`, les lectures de terrain et le cycle de vie des
commandes du plugin. Séparer la préparation des effets et leur
publication sur le tick serveur, en réutilisant la validation du
terrain. Construire le snapshot de voisinage à partir des hitboxes
observées. Employer `GroupStart.verify` pour les phases du groupe,
comparer les observations et la révision du terrain avant l'effet,
puis régler chaque reçu depuis la lecture Paper de fin de tick.

Des pilotes indépendants pourraient appliquer le premier mouvement
avant le refus du second. Un pilote simulé ne donnerait aucune mesure
de la physique Paper. La tranche cible des phases sur support, un
serveur de test sérialisé et un monde dont la couverture et les bornes
de déplacement sont contrôlées par le banc. Vérifier les hypothèses de
suivi de la preuve continue à l'échelle du tick. Les trajectoires
asynchrones et les plugins tiers exigent des garanties distinctes.
Réutiliser les installations et répertoires de test existants.
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[Andreychuk et al.](https://arxiv.org/abs/1901.05506) ·
[Herlihy et Wing](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf)

### Critères de fin

1. Préparer et exécuter deux phases sur support, avec deux hitboxes Paper,
   une horloge commune et un seul propriétaire natif par corps.
2. Mesurer la séparation, la progression et les deux arrivées au repos
   à partir des observations réelles de fin de tick.
3. Refuser avant effet un croisement incompatible et un voisin
   indépendant qui empêche de prouver la séparation.
4. Refuser un snapshot périmé ou une limite dépassée sans publication
   partielle et vérifier la libération de chaque propriétaire.
5. Rejouer le contrat du plugin et le serveur Paper épinglé sous Windows
   et Linux x64, avec les régressions Ground directement touchées.

### Prochaine action

Identifier ce que les pilotes Paper existants peuvent préparer sans effet
et ce que le propriétaire du lot doit comparer au même tick. Écrire le
contrat du banc groupé avant de raccorder ses deux premiers corps.
