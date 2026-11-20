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

### Contrat retenu et validation native

Le raccord encode départ, arrivée et variante de modèle/durée après la plage
des actions ordinaires. Le volume natif expose une borne d'identifiants sous
révision. Si le codage complet dépasse 64 bits, la stratégie reçoit un refus
de capacité. Une table d'actions essayées aurait une consommation liée au
nombre de raccords testés. Le filtre vérifie le segment sur des cellules
fermées avec des intervalles élargis. La préparation commune vérifie la
trajectoire et la marge réelle du corps.

Basic Theta* conserve les étiquettes déjà développées afin que leurs enfants
puissent reproduire leur coût exact sans stocker d'anciens parents. Les deux
options de relaxation comparent leurs coûts orientés et validés. Le mode
garde une seule étiquette par état et ne garantit pas le meilleur trajet dans
l'ensemble des raccords possibles. Les cinq catégories et les 36 régressions
directes passent sur Windows x64 Release. Le coût, le travail, la longueur
et la mémoire sont mesurés avec A* lissé comme témoin.
[Résultats](docs/navigation.md#theta-star-volume).
[Filtre conservateur et validité](https://ompl.kavrakilab.org/core/stateValidation.html) ·
[Daniel et al., coûts non uniformes et états fermés](https://s.aaai.org/Papers/JAIR/Vol39/JAIR-3912.pdf) ·
[LCM, coûts comparés des solveurs Volume](https://lcmnav3d.github.io/core-concepts.html).

### Prochaine action

Le profil composé Java sélectionne `rgn.thetastar` par le sous-chaînage
existant. Le paquet Windows x64 passe les trois tests ciblés, avec un
raccord physique qui réduit la séquence de plusieurs phases à une.
Valider le paquet Linux x64 et republier leur assemblage Maven Local
avant de passer à Lazy Theta*. [Projection Java](docs/build.md#theta-star-java).
