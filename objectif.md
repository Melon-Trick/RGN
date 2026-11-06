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

### P01 — Bornes hiérarchiques dans l'ordre canonique

Les ancres gardent l'ordre hôte. Le maillage produit ensuite des blocs
contigus de points et de variantes par polygone. L'index groupe les IDs
consécutifs en petites feuilles et agrège leurs boîtes. Parcourir les
feuilles de gauche à droite conserve les IDs et l'ordre sans tri, tableau
de candidats ni arêtes retenues. Une génération spatialement dispersée
peut empêcher l'élagage. Le pire cas reste linéaire en nombre d'états
avant les choix. La taille de feuille fixe le format interne de l'index.

Un tri par axe à la Bentley réclamerait une permutation et un mécanisme
de restitution de l'ordre. Un quadrillage à la Samet introduirait une
résolution de cellule et des cas de précision en coordonnées étendues.
Les bornes englobantes de Guttman donnent la logique de filtrage sans
avoir besoin de mises à jour ni de recouvrement entre ensembles d'IDs.
Le BVH du voisinage confirme l'intérêt des bornes. Son partitionnement
médian réordonne les objets et son API de snapshot valide des règles
propres aux acteurs. On réutilise `Aabb` et les quotas communs.

Le filtrage utilise une séparation par axe nettement supérieure à la
portée maximale. Il n'effectue aucune décision de faisabilité à la
frontière. La norme existante décide toujours la portée de chaque état
et option. Si l'étendue globale ne permet pas d'exclure un débordement de
la norme par une borne simple, conserver le balayage en ordre afin de
préserver `numericRange`, même pour une destination trop éloignée.
Les visites et la construction sont facturées aux quotas existants.
[Norme utilisée par libstdc++](https://raw.githubusercontent.com/gcc-mirror/gcc/releases/gcc-13.3.0/libstdc++-v3/include/c_global/cmath).

### P02 — Garder le filtrage mesuré et ouvrir la résidence régionale

Le parcours indexé atteint 2 591 958 crédits à 512 pour une cible de
4 269 201, avec les mêmes 137 757 contrôles. L'index ajoute une allocation
de 21 840 octets à cette portée. Le temps de recherche/préparation passe
de 1 286,7 à 1 062,9 ms en Debug WSL. Le coût physique reste dominant.
Conserver cette implémentation et qualifier ensuite la résidence d'une
fenêtre régionale. Une seconde optimisation locale ne libérerait pas
les données d'un trajet en cours. Detour, HPA* et VDB, comparés en
[D85](docs/kernel.md#long-distance-baseline), encadrent cette séparation.

### Validation et prochaine action

La [preuve D86](docs/kernel.md#ground-proposal-index) conserve les mesures,
la comparaison à D85 et la portée des vérifications. Les 26 tests ciblés
passent sous Windows et Linux. Sept cas passent sous ASan/UBSan.
Nommage et formatage sont vérifiés. Les deux captures optées sont générées.
Ouvrir T19c pour préparer un passage régional à la fois.
