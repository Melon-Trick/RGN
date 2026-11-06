# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T22a : qualifier une frontière native pour Java

### Contexte et exigences

Le premier hôte de jeu visé est Minecraft. Le noyau C++ porte la navigation
et l'hôte fournit le corps, l'état, la géométrie et les capacités physiques.
La génération doit limiter la maintenance des liaisons tout en préservant
les contrats du noyau. La tâche compare les transports sur les JDK et
plateformes cibles avant de définir un contrat public.
[Cahier des charges](cahier_des_charges.md#4-architecture-support-et-bindings--arbitrages-ouverts) ·
[Organisation du support](docs/architecture.md#p-s--support-technique-distinct-du-support-de-binding)

### P01 — Comparer sur une opération commune et bornée

Vérifier les JDK des hôtes et l'outillage Gradle/CMake disponible. Comparer
FFM avec génération depuis un en-tête C et un adaptateur JNI. Évaluer aussi
FFM écrit à la main comme référence pour la maintenance et la dérive.
La même opération native servira aux comparaisons. Elle doit réutiliser
un service réel du noyau et conserver ses erreurs et limites.

Le corpus devra vérifier la représentation des types sur Windows et Linux,
la parité avec le C++, les durées de vie, les exceptions et la réentrance
des callbacks. Mesurer séparément les traversées unitaires et groupées,
avec le volume copié et les allocations. Les sources FFM et JNI décrivent
des règles différentes pour la mémoire et les threads. Le projet jextract
conditionne la génération à son JDK et à libclang. Les ABI cibles motivent
la vérification du layout sur chaque plateforme.
[FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/package-summary.html) ·
[JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) ·
[jextract](https://raw.githubusercontent.com/openjdk/jextract/master/README.md) ·
[ABI Windows x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[ABI System V x86-64](https://gitlab.com/x86-psABIs/x86-64-ABI/-/wikis/home)

### Critères de fin

1. Matrice JDK/plateforme/outillage et comparaison des transports documentées.
2. Preuve ciblée de parité, layout, durées de vie et erreurs, y compris callbacks.
3. Coûts de traversée et d'allocation mesurés, avec hypothèses et cas groupés.
4. Frontière proposée avec alternatives et limites, dans la documentation du
   produit. Les bindings Minecraft auront leur qualification propre.

### Prochaine action

Inventorier les JDK cibles, l'outillage disponible et les opérations natives
susceptibles de couvrir les critères avec un seul corpus de validation.
