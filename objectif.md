# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T151 — Transport des réglages du ressort

### Contexte et exigences

[T150](docs/kernel.md#damped-elastic-steering) qualifie `rgn.spring`
et `rgn.elastic-follow` en C++. U25 demande que le binding Java
compose les services du noyau avec un contrôle équivalent.
Le transport actuel ne sait pas fournir leurs gains, la période
maximale et la distance optionnelle. Les sélections simples et
à gardes contiennent déjà des tableaux de compositions C.

### Décisions à éprouver

Transporter un bloc de réglages optionnel sur les points d'entrée
étendus, puis le convertir en `SteeringSpringSettings` à l'unique
frontière native. Préserver la taille, le stride et les symboles
des entrées existantes. Préférer des entrées additives qui partagent
le décodage et les propriétaires actuels. Vérifier si une option
commune par demande suffit pour l'évaluation directe, la sélection
et l'ouverture physique. La continuation doit réutiliser les
réglages résolus à l'ouverture sous le même propriétaire.

Ajouter les champs directement à une composition C existante
changerait le stride des choix compilés et des layouts FFM.
Cacher les gains dans des clés ou les recalculer en Java
doublerait leur validation et compliquerait les diagnostics.
Un format de configuration entièrement nouveau dépasse le lot.
Garder les diagnostics et quotas du transport commun. Aucun
réglage par défaut ni adaptation physique côté Java.

Le descripteur additif `RgnSteeringSpringRequest` contient
un seul type d'intention et un bloc commun à toutes les branches.
L'évaluation pondérée reçoit les mêmes réglages sans descripteur
de choix. Le Java conserve les surcharges existantes et ajoute
`SpringSettings` et `Request.withSpring`. L'arène FFM borne
les octets de transport. La préparation résout puis conserve
les valeurs natives par copie, donc les continuations existantes
ne reçoivent aucun pointeur ni nouveau gain.

[Java 25, MemoryLayout](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemoryLayout.html) ·
[Microsoft, ABI x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[AOSP, compatibilité de taille et d'alignement ABI](https://source.android.com/docs/core/architecture/vndk/abi-stability).

### Validation et prochaine action

Lire le décodage `steering.cpp` et `steering_phase.cpp`, puis
identifier le chemin partagé des réglages entre les gardes,
l'ouverture et la continuation. Vérifier la parité des préférences
C++/C/Java, la sélection conditionnelle et l'exécution observée
en Ground et Volume. Exercer les gains invalides, la cible expirée,
l'intervalle hors borne et le refus physique. Rejouer les appels
du layout existant et contrôler le JAR généré avec sa bibliothèque
sur Windows et Linux. Documenter le périmètre dans `docs/build.md`.
