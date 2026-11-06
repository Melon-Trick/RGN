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

### P02 — Périmètre Java et opération de comparaison

Minecraft Java 26.1 demande Java 25. Paper recommande Java 21 pour
la branche 1.21.x. FFM est stable à partir de Java 22 et reste en
preview sous Java 21. Le corpus cible donc FFM et JNI sur 25, et
vérifie JNI sur 21 pour rendre explicite le coût de compatibilité.
Le SDK C++ existant est consommé via son export CMake. Le banc
est isolé des cibles de livraison et utilise l'avis de droits du
code RGN de son module.

Le banc prépare un déplacement déclaré et demande à un callback
hôte s'il couvre sa trajectoire entière. Les trois transports
appellent la même préparation, avec un résultat par requête
et des buffers possédés par l'appelant. Les entiers de taille fixe
et les pointeurs vers les enregistrements simplifient la comparaison
des deux ABI. Les refus physiques et les erreurs d'appel sont
distingués. Un callback synchrone emprunte son contexte, rend un
statut en cas d'exception et ne peut pas rentrer dans le même
banc sur son thread. Les cas unitaires et groupés réutilisent les
buffers et les mêmes réglages. Les résultats mesurent une
préparation réelle, avec et sans aller-retour vers Java.

Comparer un ping seul masquerait les coûts des données et de la
validation. Garder des objets C++ ou Java à travers la frontière
imposerait leur représentation et leur durée de vie à l'autre
langage. L'essai ne fige pas de protocole de production.
[Mojang](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1) ·
[Paper](https://docs.papermc.io/paper/getting-started/) ·
[FFM Java 21](https://docs.oracle.com/en/java/javase/21/docs/api/java.base/java/lang/foreign/package-summary.html) ·
[Linker Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)

### Critères de fin

1. Matrice JDK/plateforme/outillage et comparaison des transports documentées.
2. Preuve ciblée de parité, layout, durées de vie et erreurs, y compris callbacks.
3. Coûts de traversée et d'allocation mesurés, avec hypothèses et cas groupés.
4. Frontière proposée avec alternatives et limites, dans la documentation du
   produit. Les bindings Minecraft auront leur qualification propre.

### Validation de T22a

Le [banc](docs/build.md#java-binding-probe) passe sous Windows
et Linux x64 avec le même résultat C et Java. Les trois transports
passent sur 25, le JNI brut passe aussi sur 21. Le format et le
nommage des trois unités natives passent. Les 72 mesures et leurs
limites sont documentées. Le premier produit vise Java 25 et FFM
généré depuis l'en-tête C. Ce choix réduit la maintenance des
signatures et correspond au premier hôte visé. Les mesures ne
démontrent pas un avantage général de débit.

### Prochaine action

Archiver le banc qualifié et passer au premier parcours physique
depuis le produit Java.
