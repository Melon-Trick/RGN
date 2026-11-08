# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T147 — Conditions composables du DSL de steering

### Contexte et exigences

U25 demande des opérateurs de composition et des conditions observées
avec la même sémantique en C++ et Java. La [sélection T144](docs/build.md#conditional-steering-preference)
évalue une liste ordonnée sur le support et la vitesse. La
[continuation T145](docs/build.md#java-local-steering-continuation)
réutilise ce choix pour préparer la prochaine phase. Il manque une
expression capable de combiner plusieurs tests pour une branche.

### Décisions à éprouver

Éprouver une représentation typée et bornée de `all`, `any` et `not`
sur les prédicats observés existants. Le noyau reste propriétaire de la
validation et du choix ordonné. Une fois la structure validée, le court
circuit évite l'évaluation des sous-expressions devenues inutiles.
Une condition invalide ou une ressource épuisée reste une erreur.
Les règles de fallback physique gardent leur contrat actuel.

Comparer un arbre récursif d'objets hôtes à une représentation native
plate et bornée, et à la liste simple déjà disponible. La liste convient
aux prédicats simples. Un arbre avec callbacks permettrait des conditions
dépendantes de l'hôte, avec des garanties plus difficiles sur les
ressources et la cohérence de l'observation. La représentation retenue
devra rendre les limites explicites et préserver les appels existants.

[SCXML, transitions gardées et ordre de sélection](https://www.w3.org/TR/scxml/) ·
[Colledanchise et Ögren, conditions et composition](https://arxiv.org/abs/1709.00084) ·
[ECMAScript, évaluation à court circuit](https://tc39.es/ecma262/multipage/ecmascript-language-expressions.html#sec-binary-logical-operators).

### Validation et prochaine action

Auditer les points d'entrée natifs et FFM de sélection, d'ouverture et
de continuation. Choisir la forme commune, borner les nœuds, la profondeur
et le travail, et consigner les invariants avant l'implémentation.
Exercer la logique booléenne et l'ordre des branches, les structures
invalides même hors branche retenue, les plafonds de ressources et la
conservation d'un refus physique dans les contrats C++ et Java.
