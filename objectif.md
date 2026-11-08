# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T109 — Exposer le lissage composé dans le binding Java

### Contexte et exigences

U04, U19–U24 demandent des stratégies configurables, composables
et respectueuses du contrat physique de l'hôte. Le
[noyau](docs/kernel.md#smoothing-chains) publie une chaîne sous le
même propriétaire, avec des jonctions protégées et des quotas
partagés. [Studio](docs/studio.md#studio-smoothing-selection) expose
cette sélection. Les plans Ground et Volume du binding C/Java
ne sélectionnent encore aucune chaîne.

### P01 — Raccorder les passes natives à la transaction existante

Étudier une configuration ordonnée et explicitement activée.
Transporter la sélection et ses limites jusqu'au propriétaire
de plan. L'autorisation hôte doit se référer à la séquence
exacte, aux modèles déjà possédés et aux jonctions à préserver.
Le lissage produit une proposition qui suit l'admission et les
reçus existants. Déplacer des points en Java contournerait la
validation du corps. Choisir une seule passe au moment de
l'admission empêcherait la composition et mêlerait préparation
et transfert d'autorité. La sélection d'une stratégie native
et l'extension avec un callback Java ont des durées de vie
distinctes. Établir la frontière et la comptabilité du premier
raccord avant d'ajouter des callbacks de stratégie.
[MoveIt 2, ordre des traitements](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OMPL, opérations de simplification](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) ·
[OpenJDK, transport jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### Critères de fin

1. Un consommateur C ou Java choisit une passe native ou une
   chaîne ordonnée, avec des limites explicites et un refus
   observable pour une sélection incompatible.
2. La proposition utilise les contrôles du corps et le propriétaire
   natif existants. Les modèles autorisés et les jonctions
   protégées sont attachés à la bonne version.
3. Une chaîne qualifiée produit une arrivée observée et les refus
   de quota, de fraîcheur ou de physique conservent la proposition
   précédente. Vérifier la parité C/Java dans les périmètres concernés.
4. Rejouer les contrats directement touchés et documenter les
   limites de la parité, y compris les extensions de stratégie
   ou les types de propriétaires qui restent à raccorder.

### Prochaine action

Identifier comment les constructeurs C du binding résolvent
les profils Ground et Volume, où les modèles et les versions
de séquence restent accessibles, et comment réutiliser
`NavigationPlan::smooth` sans créer une seconde autorité.
