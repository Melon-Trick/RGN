# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18a : corps composés dans la recherche de mouvements

### Contexte et exigences

U18, U19 et U21 demandent un corps, un repère et des contraintes
physiques explicites. La recherche de mouvements prépare chaque
transition avant de l'ajouter au graphe. Le modèle vérifie sa
dynamique et le monde reçoit l'identité du corps pour contrôler
le balayage. Les premiers essais de Studio utilisent une seule
boîte. Les essais de [steering orienté](docs/kernel.md#predicted-facing)
exercent la rotation d'un corps analytique.

Le prochain lot doit prouver qu'un même agent peut porter plusieurs
hitboxes avec des dimensions et décalages propres et que celles-ci
influencent le trajet retenu. Le contrat doit conserver l'identité
du corps, le modèle de locomotion, les profils et le coût cumulatif
des validations. La forme appartient au monde hôte.

### Travail et critères de fin

1. Auditer les contrôles de `MovementSearchSpace`, `MovementWorld`
   et les hôtes d'essai sol/volume. Comparer une enveloppe unique,
   des formes enfants portées par un corps et un volume balayé
   précompilé. Étudier l'attachement de formes au même corps
   dans [PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/RigidBodyCollision.html)
   et [Box2D](https://box2d.org/documentation/md_simulation.html),
   puis les bornes de déplacement continu de S126
   [LaValle](https://lavalle.pl/planning/ch5.pdf).
2. Construire un hôte d'essai sous quotas. Les formes restent liées
   à une révision et à un repère. Une validation partielle ou
   incertaine ne peut pas produire une transition admissible.
   Démontrer un détour choisi par la recherche parce qu'une forme
   secondaire touche un obstacle, puis un cas où l'enveloppe globale
   couvre un passage libre entre les formes. Vérifier aussi un contact
   créé pendant la rotation entre deux poses libres.
3. Qualifier trois à cinq catégories ciblées, dont les dimensions,
   le balayage, les limites du modèle, les révisions et les quotas.
   Couvrir le sol et le volume avec les chemins réellement retenus
   et vérifier l'admission. Préciser les formes et hypothèses de
   l'hôte d'essai ainsi que le coût, sans recopier la géométrie dans
   les états de recherche.

### Prochaine action

Repérer les fixtures de collision et de recherche réutilisables.
Définir un premier corps à deux formes décalées et deux routes
possibles. Le corps étroit doit passer par la route courte et la
seconde forme doit obliger le corps composé à choisir le détour.
Vérifier les garanties d'enveloppe continue avant l'implémentation.
