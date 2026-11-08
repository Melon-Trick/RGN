# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T144 — Conditions de composition du steering

### Contexte et exigences

U19, U22 et U25 demandent un chaînage qui combine les services natifs
et sélectionne leurs comportements selon les observations. Le registre
de steering compose déjà translation, orientation et autres axes.
L'exécution applique ses preuves et l'admission conserve l'autorité.
Le premier opérateur conditionnel doit se raccorder à cette composition
et être observable depuis C++ et Java.

### Décisions à éprouver

Commencer par une sélection ordonnée de branches typées sur l'état
observé. Étudier d'abord le support et la vitesse, déjà portés par
`MovementState`, puis une branche finale explicite. La sélection évalue
une seule observation et choisit une composition existante. Examiner le
quota de conditions avant l'évaluation et conserver les diagnostics
et limites de la composition choisie. Un échec de cette composition
remonte au propriétaire, avec ses règles habituelles de préparation
et d'arrêt. Java construit et transporte le contrat natif.

Séparer les descripteurs de stratégies réutilisables des cibles et
données de l'hôte empruntées par l'évaluation. Comparer des clauses
linéaires bornées à un arbre de décision générique et à des fermetures
hôte arbitraires. Les clauses permettent de borner l'ordre, le travail
et la profondeur de cette première tranche. Un arbre plus général
demanderait aussi de définir la portée, la réévaluation et l'état des
nœuds. Les prédicats d'hôte arbitraires demanderaient un contrat de
réentrance, de durée de vie et de coûts. Les opérateurs de séquence
et de reprise physique restent dans le backlog.

[Colledanchise et Ögren, décisions réactives et composition robotique](https://arxiv.org/abs/1709.00084) ·
[OMG DMN, règles ordonnées et politiques de sélection](https://www.omg.org/spec/DMN/1.5/About-DMN) ·
[Reynolds, séparation entre sélection du comportement et locomotion](https://www.red3d.com/cwr/steer/).

### Validation et prochaine action

Les compositions contiennent des vues sur les cibles, l'observation
d'orientation et les clés. La sélection emprunte donc les conditions
et les compositions pendant l'appel. Elle renvoie l'index choisi sans
retenir les cibles. La dernière composition est le repli explicite.
Les conditions de support et de vitesse se combinent par conjonction.
La vitesse maximale de sélection est inclusive. Elle ne change pas
les limites de steering ou de mouvement.

Le sélecteur natif contrôle tous les descripteurs sous un quota
de conditions et charge une unité par condition au budget cumulatif.
Le registre évalue seulement la composition choisie avec ce même
budget. Le transport pourra décoder la branche choisie après la
sélection, sans convertir toutes les cibles dans le noyau.
Les branches non choisies restent des données de la demande.

Les [contrats de préférence](docs/build.md#conditional-steering-preference)
couvrent l'ordre et le repli, le seuil et le support, les entrées
invalides, les quotas et le refus de la branche sélectionnée. Le cas
C++ de réentrance vérifie qu'une tentative imbriquée invalide l'appel
extérieur avant une préférence exploitable.

La [préparation physique](docs/build.md#conditional-steering-phase)
réutilise la conversion C et le propriétaire de phase existants.
L'observation et le budget sont communs à la sélection et à la
préparation. Le rapport conserve l'index d'une branche physiquement
refusée. Les contrats C++, C et Java passent sous Windows pour
l'arrivée sous reçu, le refus sur obstacle, le budget et l'arrêt.
Terminer le même périmètre sous Linux avant de passer à l'enchaînement
de phases sous une autorité conservée.
