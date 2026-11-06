# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T26d — Sélection du smoothing dans Studio

### Contexte et exigences

U04, U16, U19 et U24 demandent des stratégies
utilisables seules et en composition. Le noyau
expose greedy shortcut, Catmull–Rom centripète
et la descente de gradient. Le format de scène
Studio sélectionne une seule clé et le raccord
hôte n'expose pas encore la permission de
modifier les nœuds. Studio doit permettre de
choisir et de qualifier ces passes avec les
mêmes contrats qu'un consommateur C++.

### P01 — Générer le profil depuis le format propriétaire

Comparer une liste ordonnée dans le format
de scène existant, une sélection indépendante
dans l'interface et un nouveau parseur en
exécution. La liste préserve l'ordre et se
génère avec les données actuelles. L'interface
doit lire les mêmes valeurs résolues et
passer par le circuit d'édition existant.
Conserver la clé unique des scènes antérieures.
Une sélection ne confère aucun droit. Le
profil porte les limites et paramètres, tandis
que l'hôte déclare séparément la permission
et ses modèles.

RFC 8259 définit l'ordre des tableaux JSON.
CMake expose le type et l'accès indexé au
moment de la génération. MoveIt 2 configure
ses passes par ordre, avec des responsabilités
distinctes. Ces références motivent une liste
explicite, une validation typée et une seule
configuration effective.
[RFC 8259, JSON](https://www.rfc-editor.org/rfc/rfc8259) ·
[CMake, string(JSON)](https://cmake.org/cmake/help/v3.25/command/string.html#json) ·
[MoveIt 2, Planning Pipeline](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html)

### Critères de fin

1. Charger et exposer une stratégie unique et
   une chaîne, avec quotas et paramètres validés
   par le même profil C++.
2. Distinguer la permission de remodeler des
   clés de sélection et préserver les refus.
3. Exercer une scène Studio avec Catmull–Rom et
   gradient, seul ou en chaîne selon le scénario,
   jusqu'au mouvement observé. Vérifier l'édition
   et la présentation du résultat.
4. Documenter le format et ses limites. Les
   autres passes U24 restent à qualifier.

### Prochaine action

Auditer la génération de `journey.json`, les
paramètres affichés, et le transfert de la
proposition vers l'autorité. Ajouter le raccord
et les scénarios ciblés.
