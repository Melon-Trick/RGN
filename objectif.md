# Objectif RGN

## Tâche courante — Theta* sur une source physique Volume

U32, U07, U18 et U25. Le [plan any-angle](docs/navigation.md#any-angle-search-plan)
demande deux stratégies distinctes. Le premier lot porte sur Theta* et son
contrat de raccordement. Lazy Theta* suit dans [remaining.md](remaining.md).

La préparation native assemble déjà la source de mouvement Volume,
`MovementSearchSpace` et le registre. `VolumeSearchSpace` fournit des
positions et des connexions géométriques. La source de mouvement ajoute
les vitesses, les appuis et l'état hôte qui définissent une transition.
Le coût d'une transition préparée peut dépendre du modèle et du sens du
raccord. L'heuristique physique existante vaut zéro quand aucun minorant
de coût par unité de distance n'est établi.

### Décisions et validation à mener

- Examiner un raccord orienté à la demande entre états canoniques. Son action
  doit rester descriptible par la source sous la révision de la recherche.
  Réutiliser la préparation physique et ses quotas avant de retenir le parent.
  Une visibilité ponctuelle peut éliminer des candidats. Une géométrie clairsemée
  et une locomotion déclarée demandent ensuite une preuve de mouvement.
- Mettre la relaxation Theta* dans son fichier sous `planning/search/algorithms/`.
  Étudier le partage du stockage et de la file best-first. Une capacité
  optionnelle de la source permet de conserver les contrats des graphes génériques.
  La matérialisation d'un graphe complet de visibilité peut retenir
  O(V²) liens pour V états. Le lissage après A* reste le témoin mesuré.
- Qualifier cinq catégories. Raccourci dégagé, contournement après refus
  du raccord, corps trop large pour un passage ponctuellement visible,
  coût orienté et profil, puis quota et révision. Comparer coût, longueur,
  travail, requêtes de raccord, temps et pic mémoire à A* lissé. Sélectionner
  la stratégie via le DSL C++ avant de projeter le contrat stabilisé en Java.

[Daniel et al., Theta*](https://arxiv.org/abs/1401.3843) ·
[OMPL, validité du mouvement](https://ompl.kavrakilab.org/core/stateValidation.html) ·
[LCM, choix du solveur et lissage](https://lcmnav3d.github.io/core-concepts.html) ·
[Nash et al., Lazy Theta* en 3D](https://idm-lab.org/bib/abstracts/Koen10j.html).

### Prochaine action

Auditer la relaxation best-first et la description des actions Volume.
Définir le plus petit contrat qui décrit un raccord stable et exerce sa
préparation sous le même crédit, puis implémenter la relaxation native.
