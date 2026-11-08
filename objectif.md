# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T112 — Composer une passe de lissage hôte depuis C et Java

### Contexte et exigences

U04 et U19–U24 demandent des stratégies sélectionnables et
extensibles sous un contrat physique commun. Les
[plans statiques](docs/build.md#java-plan-smoothing), les
[sessions](docs/build.md#java-session-smoothing) et les
[plans mixtes](docs/build.md#java-mixed-smoothing) exposent les
passes natives. Le [registre C++](docs/kernel.md#smoothing-chains)
accepte aussi une fonction hôte par le contrat `SmoothingPass`.
Le transport C et Java doit permettre la même composition.

### P01 — Donner accès aux essais validés par le noyau

Étudier l'enregistrement et la sélection d'une passe hôte dans
le registre natif. Le callback reçoit une vue empruntée et des
opérations qui laissent au noyau la vérification des essais,
la comptabilité et la publication. La frontière doit distinguer
la configuration durable du plan et les capacités du callback
pendant un appel. Une liste brute de points lissés contournerait
la préparation physique. Un registre parallèle en Java
dupliquerait la composition. Donner au callback un handle de
plan rendrait possibles des mutations hors de la passe et
mélangerait les durées de vie. Comparer la vue empruntée à un
échange de décisions bornées avant de fixer le contrat.
[MoveIt 2, composition de plugins](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OMPL, simplification et vérification du mouvement](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) ·
[OpenJDK, upcalls jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### Critères de fin

1. C et Java peuvent sélectionner une passe hôte seule ou
   à une position explicite dans une chaîne de passes natives.
2. Les essais, refus, jonctions et ressources restent contrôlés
   par le registre et le propriétaire natifs. Les accès périmés,
   réentrants ou hors quota reçoivent un refus déterministe.
3. Un contrat C et Java vérifie la composition, une proposition
   physiquement refusée, une faute de callback et une arrivée
   après admission. La proposition antérieure reste disponible
   après un refus sans publication.
4. Rejouer les propriétaires directement concernés et documenter
   les limites de durée de vie, de parité et d'extensibilité.

### Prochaine action

Tracer les opérations de `SmoothingPass` et la garde FFM
des callbacks existants. Définir comment qualifier l'identité
de la passe, son travail et sa durée de vie dans le transport
commun des plans et sessions.
