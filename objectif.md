# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T155 — Sélection d'emplacements et affectations en C et Java

### Contexte et exigences

[T154](docs/kernel.md#formation-ring-placement) qualifie la sélection
d'une place et un anneau en C++. U06 et U25 demandent un contrôle
équivalent dans les bindings retenus. Java dispose d'un snapshot
de voisinage partagé et de preuves de groupe. Il manque le chemin
public entre ce snapshot, les affectations de formation et les
cibles de mouvement composables.

### Décisions à éprouver

Faire emprunter au transport le snapshot natif déjà construit.
Convertir des candidats et affectations sous quotas de travail
et d'octets. Renvoyer par valeur la cible, l'emplacement et les
révisions utiles avant publication. Réutiliser le sélecteur
natif et le résolveur d'affectation. Laisser la publication des
affectations à l'hôte. Conserver le contrôle des mouvements dans
les propriétaires et preuves de groupe existants.

Un second index en Java dupliquerait les observations et la
géométrie. Garder des pointeurs vers les tableaux Java après
l'appel violerait leur durée de vie. Modifier le layout des
requêtes existantes casserait les consommateurs compilés.
Privilégier des entrées additives avec arènes et quotas
explicites. Une preuve d'occupation reste limitée à l'instant
échantillonné et à la géométrie déclarée.

[Java 25, MemoryLayout](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemoryLayout.html) ·
[Microsoft, ABI x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[AOSP, compatibilité ABI](https://source.android.com/docs/core/architecture/vndk/abi-stability).

### Validation et prochaine action

Auditer `AvoidanceSnapshot`, les résolveurs de cibles et les
appels groupés C et Java. Vérifier la cohérence des révisions,
l'occupation, la contention après publication, la saturation
et les quotas sur un snapshot commun. Raccorder la cible d'un
emplacement résolu à une préparation de mouvement avec les
services existants. Rejouer les contrats de voisinage et de
coordination ainsi que le paquet Java sur Windows et Linux.
Documenter la parité et les responsabilités de l'hôte.
