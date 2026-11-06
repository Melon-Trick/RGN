# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T19b : index spatial des propositions Ground

### Contexte et exigences

La [référence D85](docs/kernel.md#long-distance-baseline) mesure 8 538 403
crédits de recherche Ground et un pic de 322 328 octets par requête à 512
unités de portée. Chaque expansion ou parcours inverse balaie tous les
états pour n'offrir que les couples à portée. L'étape suivante doit
filtrer ces propositions avant la validation physique, avec un index
immuable dans le propriétaire de la source et un coût de construction
comptabilisé. Le chargement du monde par tuiles et le raffinement sur
des trajets partiels relèvent de tranches ultérieures.

### Travail et critères de fin

1. Confronter un tri par axe, un partitionnement spatial fixe et une
   hiérarchie de bornes. Auditer le BVH existant du voisinage et sa
   réutilisabilité sans dépendance du planning au steering. Motiver le
   choix par la distribution des états, le coût de construction, la
   résidence et les garanties de filtrage avec coordonnées doubles.
2. Préserver les actions, l'ordre des propositions et la parité avec le
   balayage exhaustif en sortie et en entrée. Vérifier la distance
   euclidienne et la portée par modèle après filtrage, y compris sur les
   frontières numériques. Conserver les variantes qui partagent une
   position, les révisions, l'admission physique et les refus explicites.
3. Comptabiliser les crédits et les allocations de construction et de
   requête. Viser au plus 4 269 201 crédits de recherche à 512, sans
   rétention par arête. Mesurer le coût mémoire supplémentaire par état
   et le pic de requête. Rejouer le banc 64–512 et les FlameGraphs avec
   les mêmes réglages. Conserver la parité des routes et des contrôles.
4. Qualifier trois à cinq catégories, dont un oracle exhaustif sur les
   variantes et frontières, les quotas/révisions, et les parcours natifs.
   Cibler les régressions Ground et incrémentales directement concernées
   sous Windows et Linux, puis les unités nouvelles sous ASan/UBSan.

### Sources à confronter

- La recherche associative multidimensionnelle donne les bases d'un
  partitionnement par axe. Le gain dépend de la distribution et de la
  taille de la région. [Bentley](https://cs.wmich.edu/gupta/teaching/cs6310/lectureNotes_cs6310/kdtree-bentley.pdf).
- Les partitions régulières et hiérarchiques écartent des régions entières.
  La subdivision et les cases fixes ont des coûts différents sur des
  paliers et des zones denses. [Samet](https://cs.umd.edu/~hjs/pubs/SameCSUR84-ocr.pdf).
- La recherche par rectangles motive le filtrage par bornes et le
  traitement des recouvrements. La source Ground est immuable.
  [Guttman](https://www.cs.princeton.edu/courses/archive/fall08/cos597B/papers/rtrees.pdf).

### Prochaine action

Auditer la génération des états, les conditions numériques de l'ancienne
énumération et le BVH existant. Écrire l'oracle de parité et arrêter le
contrat de filtrage sous quotas avant de modifier la source Ground.
