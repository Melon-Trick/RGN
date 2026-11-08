# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T157 — Résolution d'affectation sans copie du roster

### Contexte et exigences

[T156](docs/build.md#coordinated-formation-binding) qualifie l'anneau
coordonné depuis Java et mesure le coût de douze lectures. Le binding
dépense 72 crédits et convertit 1 152 octets natifs cumulés par parcours.
La sélection de place libre doit lire le roster. La résolution d'une
place déjà attribuée n'utilise qu'une entrée. Éliminer la recopie complète
pour que U05, U06 et U25 restent compatibles à plus grande échelle.

### Décisions à éprouver

Emprunter le même snapshot. Lire une entrée désignée sous les mêmes
révisions de formation, de population et de repère, avec vérification
de l'indice, du corps et de la taille de table. Partager la validation
avec le résolveur natif existant. Garder les signatures existantes et
ajouter une entrée C scalaire si nécessaire pour la façade Java. Le
coût de transport doit être constant par appel. Documenter le coût
d'accès de la collection Java et proposer une lecture directe quand
l'hôte fournit l'entrée et la taille sans parcours de liste.

Un handle de roster persistant pourrait amortir la conversion et
accélérer aussi la sélection libre. Il dupliquerait les affectations
dans une autre allocation résidente pour ce parcours et demanderait
un cycle de vie supplémentaire. Réinterpréter la mémoire C en
objets C++ introduirait des hypothèses de représentation. Copier une
seule entrée permet d'isoler le coût de conversion sans ajouter de
stockage persistant. La sélection et l'occupation physique suivent
leurs contrats actuels.
[Java 25, RandomAccess](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/util/RandomAccess.html) ·
[WG14, représentation des objets C](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) ·
[AOSP, compatibilité ABI](https://source.android.com/docs/core/architecture/vndk/abi-stability).

### Validation et prochaine action

Comparer le lookup historique et la lecture directe sur les mêmes
snapshots. Vérifier les valeurs, les refus de fraîcheur et d'identité,
la place absente, les quotas et la constance des octets convertis
pour plusieurs tailles de roster. Rejouer l'anneau T156 sans changement
de trajectoire ni de reçus, et mesurer les crédits et octets sur
Windows et Linux avec le paquet Java installé.
