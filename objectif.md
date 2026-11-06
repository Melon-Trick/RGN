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

### P02 — Premier lot, préparation Ground par les callbacks hôtes

Le consommateur donne les triangles dans le repère local, les ancrages
physiques complets, les révisions, les choix de mouvement et les plafonds.
Le builder Ground existant conserve le maillage et le plan natif.
Une poignée appartient à un seul thread. Les buffers de construction sont
empruntés pendant l'appel et les décisions suivantes copient leur rapport
dans le stockage de l'appelant. Les appels Java gardent la bibliothèque
et les stubs vivants jusqu'à la destruction du plan. Aucun appel public
sur un propriétaire ne peut rentrer depuis ses callbacks.

Le sampler hôte v1 donne zéro ou un état canonique par point, en plus des
deux ancrages explicites. Le validateur reçoit le corps et l'enveloppe de
la trajectoire entière. L'enveloppe ne suffit pas à prouver un contact ou
un passage complexe. L'hôte doit prouver les contraintes de son monde
avant de rendre un succès. Les mouvements du lot n'ont pas de transfert
d'impulsion et les paramètres restent fournis par l'hôte. Les variantes
de sampler, les requêtes sur sous-intervalles et les transferts
d'impulsion pourront être exposés avec leurs consommateurs.

ABI v1 avec types de taille fixe, code d'état et rapport séparés. Un
changement incompatible du layout demande une autre version. Valider le
budget de données du pont avant de convertir les tableaux. Les crédits
natifs sont cumulatifs et une requête hôte peut déclarer le travail
consommé sous ce même plafond. Les classes FFM sont générées sous build
par un jextract 25 fourni localement. CMake importe `RGN::Kernel` et
Gradle dépend de l'export existant. Le code original sous le troisième
produit utilise l'avis de droits de `modules/LICENSE`.

Une API qui simulerait la physique en Java dupliquerait les propriétaires.
Une ABI exposant directement les objets C++ lierait leurs layouts et
leurs durées de vie aux deux toolchains. Le lot de préparation conserve
la place d'un transfert vers l'autorité existante, qui fera l'objet
du lot d'exécution de T22b.
[Linker FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) ·
[Export CMake](https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html) ·
[Dépendances Gradle](https://docs.gradle.org/current/userguide/declaring_dependencies_between_subprojects.html) ·
[ABI Windows x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention)

### P03 — Publication et règlement de la commande physique

Transférer la séquence préparée une seule fois dans `MovementExecution`,
sur la même poignée et avec le même crédit de navigation. Ajouter à l'ABI
v1 des fonctions et enregistrements propres à l'exécution. Le plan conserve
son dernier rapport de préparation. L'hôte transmet une observation complète
avec l'identité du corps, la révision de la scène physique courante, le
propriétaire, la version de l'observation et l'horloge. Il vérifie ces
données au moment d'appliquer une commande. La révision du snapshot Ground
reste fixe. Le moteur refuse la réutilisation du plan sous une autre révision.

Un seul numéro de séquence attend son reçu. La proposition, l'application
et le résultat observé restent trois opérations. L'hôte résout un résultat
inconnu avec le même numéro et sans réappliquer la commande. Une fermeture
rend un refus tant que l'autorité est possédée ou inconnue. Une demande
d'arrêt est séparée du reçu confirmant que le corps est au repos.
La lecture des références aux deux bornes d'un pas utilise un crédit
explicite d'hôte, indépendant du crédit de navigation. Ces références
servent au pilotage et le reçu transmet l'observation de la physique.

Une avance avec application implicite empêcherait de distinguer une perte
de reçu d'un refus sans effet. Recalculer les références du modèle dans
le binding dupliquerait le noyau. Les sources ci-dessous motivent la
séparation des effets et des résultats, la confirmation d'un arrêt, la
prudence sur une reprise après résultat inconnu et les buffers confinés.
Le lot garde les mouvements déclaratifs du lot P02.
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html) ·
[ROS 2 Actions](https://design.ros2.org/articles/actions.html) ·
[RFC 9110](https://www.rfc-editor.org/rfc/rfc9110#name-idempotent-methods) ·
[Linker FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)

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

### Validation de T22b

La [préparation P02](docs/build.md#java-ground-preparation) passe
dans le consommateur C et depuis le JAR sur Windows et Linux x64.
Les variantes de corps et de vitesse changent le résultat de la
recherche. Les quotas, la cause des exceptions, les données
périmées et le thread propriétaire sont vérifiés.

L'[exécution P03](docs/build.md#java-ground-execution) passe dans
le consommateur C et le JAR sur Windows et Linux x64. Le parcours
confirme l'arrivée à 2 s, la jonction sous le même propriétaire,
le freinage, le refus d'une révision périmée et le règlement d'un
reçu inconnu. Les appels sont mesurés sur 64 trajets par plateforme.

### Prochaine action

Archiver T22b et ouvrir la qualification du premier hôte Minecraft.
