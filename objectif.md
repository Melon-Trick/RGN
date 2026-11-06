# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T22b : premier parcours physique depuis Java

### Contexte et exigences

U03, U04, U07, U19–U22 demandent un hôte qui fournit son corps, ses
mouvements et son monde, avec la même navigation C++ et des limites
observables. Minecraft 26.1+ est la première cible d'intégration.
Le [banc T22a](docs/build.md#java-binding-probe) valide les appels FFM
générés et le JNI sur le même service physique. Cette tâche porte sur
le premier trajet hébergé depuis Java, jusqu'à son résultat observé.

### P01 — Java 25, FFM généré et parcours Ground

Commencer par Ground et par un hôte de test Java. Garder le builder,
la validation physique et l'autorité de mouvement dans le kernel C++.
Le module Java contient des builders d'entrée, la gestion des ressources
et le code de liaison. Définir une frontière C limitée aux opérations
que le trajet exerce. La bibliothèque native relie le SDK C++ existant.
Le banc précédent reste un consommateur de qualification, indépendant
des artefacts livrés.

Java 25 correspond à Minecraft 26.1+. La génération depuis le contrat
C évite les signatures FFM recopiées à la main. JNI reste une alternative
pour les hôtes Java 21. Les deux ABI qualifiées imposent des types
binaires et une vérification de taille et d'alignement. Avant le code,
documenter la version du contrat, les rôles des états et des buffers,
la durée de vie des callbacks et l'isolation des erreurs. Déterminer
comment lier le package Gradle/CMake sans installation ni téléchargement
implicite et comment vérifier les classes générées contre l'en-tête.
[Mojang](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1) ·
[jextract](https://raw.githubusercontent.com/openjdk/jextract/master/README.md) ·
[FFM Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/package-summary.html) ·
[ABI Windows x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[ABI System V x86-64](https://gitlab.com/x86-psABIs/x86-64-ABI/-/wikis/home)

### Critères de fin

1. Consommateur du produit Java construit avec sa bibliothèque native
   sur Windows et Linux x64, depuis un SDK kernel existant.
2. Même trajet Ground et mêmes refus qu'en C++ sur le corpus commun.
   Un changement de forme ou de vitesse doit pouvoir écarter un arc.
3. Exécution jusqu'à l'arrivée observée, et arrêt avec reçu sous la
   même autorité. Vérifier les états périmés et l'absence d'effet
   après un refus de préparation.
4. Propriété des ressources, exceptions et réentrance vérifiées avec
   des quotas explicites et des sorties d'erreur exploitables par l'hôte.
5. Qualification documentée avec portée des tests et coût des traversées
   de ce parcours. Le raccord Minecraft et les autres familles restent
   au backlog global.

### Prochaine action

Identifier les entrées et reçus minimaux d'un parcours Ground existant.
Décrire le contrat C et le graphe de build avant de créer le module Java.
