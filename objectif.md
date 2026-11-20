# Objectif RGN

## Tâche courante — Lazy Theta* sur une source physique Volume

U32, U07, U18 et U25. Theta* dispose d'un raccord orienté à action stable,
d'une validation physique commune et d'une projection par clé dans le DSL.
Sur le cas dégagé, il interroge 64 raccords pour une action retenue. Le coût
de cette vérification répétée motive le lot différé.
[Mesures de référence](docs/navigation.md#theta-star-volume) ·
[Plan Lazy Theta*](docs/navigation.md#lazy-theta-star-volume-plan).

### Contrat proposé

- Enregistrer une stratégie distincte sous `planning/search/algorithms/`.
  Garder la file, les quotas et la relecture d'actions du moteur commun.
  Un parent provisoire porte un coût minoré sûr. La valeur zéro pour
  l'action reste utilisable avec un modèle dont le coût est arbitraire.
- Avant de développer l'état ou de publier le but, préparer le raccord sous
  les observations et budgets de la requête. Choisir ensuite entre son coût
  réel et la meilleure arrivée ordinaire déjà validée. Réinsérer la bonne
  priorité quand le coût change. L'action ne devient descriptive pour la
  recherche qu'après validation physique.
- Examiner un candidat différé et une arrivée validée par état. Conserver
  toutes les alternatives augmenterait la mémoire selon le nombre de
  relaxations. Une seule hypothèse peut écarter un parent au meilleur coût
  réel. Mesurer cet effet avec les coûts orientés et les profils à faible coût.
- L'état d'une entrée de file doit distinguer un parent provisoire d'une
  arrivée confirmée au même coût. Le best-first actuel identifie les entrées
  périmées par comparaison des coûts décroissants. Vérifier l'identité de
  l'étiquette lorsque la validation peut faire remonter son coût.

[Nash et al., validation différée et correction](https://idm-lab.org/bib/abstracts/papers/aaai10b.pdf) ·
[Daniel et al., coûts non uniformes](https://arxiv.org/abs/1401.3843) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/core/stateValidation.html) ·
[LCM, comparaison des modes Volume](https://lcmnav3d.github.io/core-concepts.html).

### Validation et prochaine action

Le moteur natif garde une arrivée vérifiée et un parent provisoire dans
une étiquette propre à Lazy Theta*. Il réinsère l'état après vérification
avec une nouvelle identité de file. Le test synthétique confirme qu'une
hausse de coût redonne la priorité à un détour et qu'une entrée de coût
égal peut être périmée. L'étiquette reste compacte pour les autres
algorithmes et le DSL conserve le contrat de sélection par clé.

Les cinq catégories et leurs régressions directes passent sous Windows
x64 (46/46). Sur la diagonale, Theta* et Lazy Theta* livrent la même action,
avec 64 et 28 raccords vérifiés. Le suivi avec obstacle garde les mêmes
coûts et longueurs pour les deux stratégies any-angle. Le pic de mémoire
augmente pour Lazy Theta* sur les deux scènes.
[Contrat et mesures](docs/navigation.md#lazy-theta-star-volume-plan).

Terminer les tests natifs ciblés Linux et les quatre catégories de paquet
JNI par plateforme, puis vérifier le JAR Maven Local publié. Clore le lot
après ces vérifications et ouvrir le steering automatique sur trajet.
