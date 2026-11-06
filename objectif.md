# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24g — Évitement dans le plan de locomotion

### Contexte et exigences

U02, U04, U19 et U21 demandent un évitement compatible avec les
capacités de l'hôte en 2D, 2,5D et 3D. L'[approche directe](docs/kernel.md#direct-steering-avoidance)
et le [suivi guidé orienté](docs/kernel.md#oriented-following-avoidance)
partagent les contraintes ORCA et la vérification de la phase.
Leur projection est spatiale. Une vitesse optimale hors du plan
peut être refusée alors qu'une vitesse admissible existe dans ce
plan. Le [banc Paper](docs/build.md#minecraft-ground-pending) attend
toujours l'acceptation de l'EULA.

### P01 — Contraindre la sélection de vitesse avant la réalisation

Décrire explicitement le plan de vitesse hôte dans le même repère
que l'observation. Chercher la préférence admissible dans ce plan
avec les contraintes de voisinage existantes. Vérifier les cas de
plan incliné, de contrainte parallèle au plan et d'intersection
vide. La restriction est une capacité de la phase et doit
rester cohérente avec la locomotion. Elle ne change ni le monde,
ni les trajectoires physiques des voisins, ni le contrôle continu.

Projeter une vitesse spatiale après la résolution peut violer une
contrainte d'évitement. Déduire le plan d'un axe mondial imposerait
un repère au jeu. Un second moteur d'évitement dupliquerait le
voisinage et la preuve de séparation. Examiner l'élimination de
la contrainte d'égalité dans le solveur existant et les marges de
reconstruction de la vitesse. Le modèle planaire décrit une
restriction locale et ne prétend pas modéliser les véhicules
non holonomes ou tous les changements de support.
[Van den Berg et al., contraintes ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Boyd et Vandenberghe, contraintes convexes](https://web.stanford.edu/~boyd/cvxbook/) ·
[LaValle, modèles différentiels et contraintes de vitesse](https://lavalle.pl/planning/ch13.pdf)

### Critères de fin

1. Exprimer la capacité planaire dans le repère et à l'époque de la
   phase, avec validation des entrées et des cas dégénérés.
2. Chercher une vitesse faisable sans retirer de contraintes de
   voisinage, sous les quotas existants et avec refus explicite.
3. Qualifier un cas où le choix spatial sort du plan mais une
   solution planaire existe, et un cas incliné ou translaté.
4. Vérifier le mouvement réellement admis sur support et les
   régressions directes de la sélection spatiale et du suivi guidé.
5. Documenter les preuves, les coûts et les limites de la capacité.

### Prochaine action

Lire le projecteur borné existant et construire le cas témoin où sa
solution spatiale est irréalisable pour une locomotion planaire.
Comparer ensuite les représentations qui conservent ses vérifications.
