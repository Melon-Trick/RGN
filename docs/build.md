# Socle Gradle/CMake — réalisation T03

## Contexte et décisions

L’utilisateur a approuvé l’organisation C++/Gradle puis demandé la reprise du
Studio de test. Ce premier lot rétablit le graphe de build sans restaurer l’ancien
moteur, créer de solveur factice ou sélectionner prématurément un binding.

- Gradle compose les produits ; CMake possède seul les sources/cibles natives.
  Le premier sous-projet est `rgn-kernel`. Java et Studio seront inclus avec
  leur premier contenu fonctionnel, sans projets vides. Sources S15/S16/S17.
- Un adaptateur natif commun vit dans `gradle/native.gradle.kts`. Il réutilise
  `CMAKE_COMMAND`, le générateur et le compilateur du cache ; les surcharges
  explicites servent à l’initialisation ou à une migration volontaire.
- C++20 est propagé par `RGN::Kernel`. À T03, la cible était une interface
  de build et de headers. [Depuis T06](kernel.md), elle compile la géométrie
  commune, sans encore livrer de navigation. Son consommateur
  utilise `std::span` sans demander lui-même le standard. Sources S18/S31/S32.
- L’identité privée initiale `0.1.0` appartient au projet CMake ; `version.h` est
  généré depuis cette unique déclaration. Aucun réglage de navigation n’est ajouté.
- Gradle 9.7.1 et JDK 25.0.1 étaient déjà installés. Le wrapper a été généré depuis
  cette distribution, avec SHA-256 officiel épinglé ; aucune seconde distribution
  n’a été téléchargée. Il s’agit d’outillage, pas d’une dépendance de production.
- Le code original nouveau sous `modules/` porte son avis de droits privé ;
  les licences historiques et tierces restent intactes. Une distribution future
  et ses conditions ne sont pas décidées par ce lot.

Les alternatives et la portée de l’accord sont dans
[l’architecture approuvée](architecture.md), les sources dans
[le dossier de recherche](research/refoundation_sources.md).

## Utilisation ciblée

```text
./gradlew :rgn-kernel:check
./gradlew :check
```

Sous Windows, utiliser `gradlew.bat`. Le premier configure/build/test ne cherche
pas les compilateurs dans d’autres projets. Choisir si nécessaire les propriétés
`rgn.cmake`, `rgn.makeProgram`, `rgn.cxxCompiler`, `rgn.generator`, `rgn.jobs` et
`rgn.configuration` ; citer les arguments `-Prgn.…` dans PowerShell.
Après initialisation, les outils du cache sont réutilisés sans ces surcharges.
`rgn.ctest` et `rgn.python` peuvent sélectionner explicitement les outils associés.

Le SDK CMake se configure directement avec `cmake -S modules/rgn-kernel -B <arbre>`.
Une installation est explicite : `:rgn-kernel:installNative` requiert
`-Prgn.installPrefix=<destination possédée>`. Le package expose `RGN::Kernel`
via `find_package(RGNKernel CONFIG REQUIRED)` ; aucune récupération GitHub.

Pour les produits du dépôt, `rgn-kernel` expose aussi l’artifact Gradle
`nativePackage`, construit par `buildProduct` depuis P46 (auparavant `buildNative`).
Il pointe vers le package CMake
exporté dans son arbre configuré : pas de SDK installé/copier entre produits.
Un consommateur CMake a été recompilé contre cet export sous Windows et retourne
la même identité. L’adaptateur expose les ports typés `nativeDirectory` et
`nativeDefinitions` ; les produits câblent leurs dépendances par artifacts.

## Ownership et échecs

Racine Gradle : `build/gradle/root`. Produit :
`build/gradle/products/rgn-kernel`, avec un cache natif distinct par OS.
`clean` ne supprime que ces sorties, jamais tout `build/`, un worktree ou un SDK
externe. Les échecs ne déclenchent aucune suppression ou copie de sources.
La configuration, la compilation et CTest partagent l’environnement runtime du
compilateur : nécessaire aux outils enfants et binaires MinGW sous Windows.
L'adaptateur conserve une seule entrée de chemin, y compris quand Windows
fournit `Path` au lieu de `PATH` ; [refus puis validation ciblée](kernel.md#validation-ciblée).

### Lancement direct sous Windows avec MinGW

Sous Windows x64, un lancement depuis l'IDE ou depuis un terminal sans le
répertoire du compilateur pouvait échouer avant `main` avec `0xC0000135`.
CTest disposait d'un `PATH` dédié pour les contrats du kernel. Studio ne
préparait les DLL qu'au moment de relier l'exécutable de bureau.

Les builds CMake du kernel et de Studio préparent désormais le même jeu
de trois DLL GNU/MinGW à côté de leurs exécutables. La règle interroge le
compilateur configuré, s'exécute aussi lors d'un build ciblé et restaure
une DLL manquante même si l'exécutable est déjà à jour. Chaque configuration
conserve une seule copie des DLL dans son répertoire de sortie commun.
Les trois fichiers représentent 26,1 Mio avec GCC 13.1 sur le poste testé.
La liaison statique aurait répété du code runtime dans les exécutables de
test. Un ajout au `PATH` global aurait étendu le changement à d'autres
projets et dépendu de l'environnement du lanceur.
[Chargeur Windows](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order) ·
[GCC](https://gcc.gnu.org/onlinedocs/gcc/Developer-Options.html) ·
[CMake](https://cmake.org/cmake/help/v3.23/command/add_custom_target.html).

Validation Windows x64 avec un `PATH` limité à `System32` et un lancement
hors du dossier de build : les contrats de groupe, de permis et de build
démarrent directement et leurs 27 CTests passent. Une reconstruction du seul
contrat de groupe remet `libstdc++-6.dll` en place sans relier l'exécutable
ni réécrire les deux autres DLL.
L'aide de Studio et son contrat de réglages démarrent dans le même
environnement et passent aussi via CTest.

## Sélection ciblée des tests natifs

`rgn.testRegex` transmet une expression CTest au seul sous-projet demandé :
`./gradlew :rgn-kernel:check "-Prgn.testRegex=^rgn[.]kernel-build-contract$"`.
Sous Windows, utiliser `gradlew.bat` et citer l'argument complet. Le filtre ne
change pas le graphe de compilation ; il sélectionne les tests exécutés.
Une expression vide ou ne sélectionnant aucun test est refusée. Ne pas utiliser
un filtre de composant sur un `check` racine regroupant d'autres produits.

<a id="java-binding-probe"></a>

## Banc de frontière Java — T22a

Minecraft Java 26.1 demande Java 25. Paper recommande Java 21 pour
1.21.x et Java 25 pour 26.1+. FFM est stable à partir de Java 22.
Le banc compare FFM généré, FFM manuel et JNI sur 25. Il vérifie
aussi JNI sur 21 pour séparer la compatibilité d'un choix de transport.
[Mojang](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1) ·
[Paper](https://docs.papermc.io/paper/getting-started/) ·
[FFM Java 21](https://docs.oracle.com/en/java/javase/21/docs/api/java.base/java/lang/foreign/package-summary.html) ·
[FFM Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/package-summary.html)

Le banc utilise le kernel existant pour préparer une translation au
repos aux deux extrémités. Un callback hôte décide de la couverture
de l'intervalle spatial. L'entrée et la sortie font 48 et 32 octets,
alignées sur 8. Les deux ABI transportent les mêmes valeurs
binaires, dont un identifiant 64 bits avec le bit de signe positionné
en Java. Les buffers appartiennent à l'appelant. Le callback reste
synchrone, sur le thread d'appel. Le banc refuse la réentrance et
convertit l'exception Java en échec du callback tout en gardant
l'objet exception côté Java. Le JNI brut laisse l'exception
pendante à la JVM et cesse d'appeler le validateur.
[Linker Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) ·
[Spécification JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) ·
[ABI Windows x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[ABI System V x86-64](https://gitlab.com/x86-psABIs/x86-64-ABI/-/wikis/home)

### Reproduire

Configurer et compiler le consommateur autonome avec le compilateur du
package C++ existant. Sous Windows avec MinGW, placer ses bibliothèques
d'exécution dans le `PATH` comme pour les tests du kernel.

```text
cmake -S modules/rgn-kernel/tests/bindings -B <banc> -G Ninja -DRGNKernel_DIR=<export-kernel> -DCMAKE_BUILD_TYPE=Release
cmake --build <banc>
ctest --test-dir <banc> --output-on-failure -V
python modules/rgn-kernel/tests/bindings/run.py --probe-dir <banc> --jdk <jdk25> --jdk21 <jdk21> --jextract <jextract 25> --measure
```

Le générateur d'essai est jextract `25-jextract+2-4`, compilé
avec libclang 13. Il est fourni explicitement au banc.
La compilation et le lancement ordinaires restent indépendants de
jextract. Les sources Java générées et les bibliothèques du banc
restent dans son arbre de build.
[Projet jextract](https://raw.githubusercontent.com/openjdk/jextract/master/README.md) ·
[Accès natif Java 25](https://docs.oracle.com/en/java/javase/25/core/restricted-methods.html)

### Résultats ciblés

| Plateforme x64 | Compilateur | JDK 25 | JDK 21 |
|---|---|---|---|
| Windows | MinGW GCC 13.1 | OpenJDK 25.0.1 | Temurin 21.0.10 |
| Linux sous WSL | GCC 13.3 | OpenJDK 25.0.4.1 | OpenJDK 21.0.12.1 |

Sur chaque plateforme, le consommateur C et les tests Java vérifient
les layouts, la parité physique, les quotas, les callbacks et les
durées de vie. Le succès coûte 2 avec 11 crédits, aucun octet de
scratch et un appel hôte. La vitesse insuffisante et le budget nul
refusent la phase avant ce callback. Java 21 vérifie aussi le refus
d'un buffer sur le tas, désaligné ou trop court et la propagation
de l'exception JNI pendante.

Temps médians en µs par requête, préparation physique comprise.
Trois passages de 128 000 requêtes, chacun précédé de 64 000 requêtes
d'échauffement. Ryzen 7 7735HS, banc Release et SDK existant Debug.

| Plateforme | Callback | Lot | FFM généré | FFM manuel | JNI |
|---|---|---:|---:|---:|---:|
| Windows | Non | 1 | 10,79 | 10,33 | 10,96 |
| Windows | Non | 32 | 9,65 | 9,25 | 9,46 |
| Windows | Oui | 1 | 8,80 | 8,85 | 9,88 |
| Windows | Oui | 32 | 8,80 | 8,77 | 8,95 |
| Linux WSL | Non | 1 | 6,56 | 6,24 | 6,65 |
| Linux WSL | Non | 32 | 6,61 | 6,59 | 6,68 |
| Linux WSL | Oui | 1 | 6,23 | 6,30 | 6,56 |
| Linux WSL | Oui | 32 | 6,58 | 6,84 | 6,76 |

Les buffers directs réutilisés occupent 80 octets par requête,
soit 2 560 octets pour 32. Les transports prêtent les mêmes adresses
sans copier les buffers. Le C lit et écrit les représentations
des enregistrements. Sur le thread Java, 70 des 72 passages
mesurent 0 octet alloué par requête et deux mesurent 0,0097 octet.
Le scratch natif reste à 0. La préparation inclut l'allocation
du modèle natif, dont les octets ne sont pas comptés par le scratch.
La création des buffers et des stubs est hors mesure.

Le lot de 32 divise le nombre d'appels Java vers C par 32.
Il garde un callback par requête quand celui-ci est actif. Le JNI
du banc résout sa méthode de callback une fois par lot. Le temps
mesuré inclut la construction du modèle et la validation physique.
La dispersion et les changements de classement entre cas limitent
l'interprétation à ce corpus.
[Les 72 échantillons](evidence/java-binding-probe.csv)

### Frontière proposée pour le premier produit Java

Prendre Java 25 et générer les appels FFM depuis un en-tête C
possédé par RGN. Le C++ garde les algorithmes et l'autorité de
mouvement. Les classes Java écrites à la main portent les builders
et la durée de vie. Les classes générées restent internes.
La génération est explicite et reproductible à partir d'un outil
épinglé. Vérifier les signatures et les layouts par plateforme.
L'hôte devra activer l'accès natif au lancement.

FFM manuel duplique les signatures, les layouts et les descriptions
de callbacks. JNI reste viable pour un hôte Java 21, avec un pont
maintenu côté natif. Le premier produit vise Minecraft 26.1+ sur
Java 25. L'ajout d'une seconde implémentation de transport dépendra
d'un besoin de prise en charge de Java 21. Les tailles, symboles et
statuts du banc sont propres à la mesure. Le contrat de produit doit
définir sa version, ses tailles, ses erreurs et les durées de vie
à partir d'un parcours réel et de ses limites.
[Projet jextract](https://raw.githubusercontent.com/openjdk/jextract/master/README.md) ·
[Mojang](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1) ·
[ABI Windows x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[ABI System V x86-64](https://gitlab.com/x86-psABIs/x86-64-ABI/-/wikis/home)

<a id="java-ground-preparation"></a>

## Préparation Ground depuis Java — T22b/P02

Le sous-projet `rgn-java-bindings` construit un JAR Java 25 et une
bibliothèque C par plateforme x64. CMake lie l'export existant de
`RGN::Kernel`. Gradle génère les liaisons dans le répertoire de
build de la plateforme avec jextract 25 fourni localement.
`GroundPlanner.load` charge la bibliothèque depuis un chemin
explicite et vérifie la version d'ABI. Le JAR contient les layouts
et les appels générés pour l'ABI de la plateforme. Le consommateur
utilise les types de `rgn` et laisse le code généré dans `rgn.internal.ffm`.

`GroundRequest` regroupe les triangles en repère monde, le profil de
génération, les mouvements déclarés, les limites et les ancrages
physiques complets. Le builder convertit les triangles vers
les bornes locales du maillage. `GroundHost` résout les états et valide la
trajectoire sous la révision du monde. L'hôte garde la géométrie du
corps et vérifie les contacts et la couverture avec les bornes
du point de référence. Le sampler du lot fournit zéro ou un état
par point. Les déclarations du lot préservent les vitesses de
jonction sans transfert d'impulsion.

Le plan natif appartient à son thread. `close` détruit le plan
avant de libérer les callbacks. Les callbacks reçoivent des valeurs
copiées et le crédit disponible. La préparation utilise les
quotas de Recast, du graphe et du modèle. Les buffers variables
d'entrée sont bornés avant leur conversion et le nombre de
modèles a son propre plafond. Une exception Java conserve sa cause.
La révision décrit un snapshot immuable pendant cette préparation.

```text
./gradlew --offline :rgn-java-bindings:testNative :rgn-java-bindings:testGroundJava "-Prgn.jextract=<chemin-absolu>"
```

Sous Windows, utiliser `gradlew.bat` et le `PATH` du runtime
du compilateur. Pour deux sessions Gradle simultanées Windows et
WSL, fournir un cache de projet distinct via `--project-cache-dir`.
Les tests Java démarrent depuis le JAR et chargent la bibliothèque
native construite par le sous-projet. La CI de fondation utilise
`:check` à la racine. Les tâches Java s'activent avec l'outil local
et le chemin de projet explicite.

Le même corpus passe sur Windows x64 et Linux x64 sous WSL.
Le corps court trouve une phase de 2 s et de coût 2 pour 253 953
crédits, avec le même endpoint depuis C et Java. Le balayage du
corps plus haut recoupe la poutre qui coupe le passage. Avec une vitesse maximale
nulle, le modèle refuse avant le validateur de corps. Les tests
vérifient aussi les refus de quotas et de données périmées, la cause
de l'exception hôte, la réentrance et le thread propriétaire.
Le formateur épinglé et le nommage des deux unités natives passent.
[Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="java-ground-execution"></a>

## Exécution Ground observée depuis Java — T22b/P03

`Plan.admit` transfère une fois le plan préparé à
`MovementExecution` sur la même poignée. Le crédit de navigation
est cumulé depuis la préparation. Le rapport de préparation reste
consultable. Les opérations de l'autorité utilisent des buffers
FFM confinés au thread du plan et gardent les callbacks hôtes
vivants jusqu'au règlement et à la fermeture.

L'hôte transmet une observation complète à `propose`. La commande
éventuelle porte l'identité d'exécution, le numéro de séquence et
l'état observé avant l'effet. L'hôte vérifie la révision, l'identité,
la version et l'autorité dans sa transaction physique. Il applique
la commande au plus une fois et publie le résultat réellement
observé dans `acknowledge`. Le noyau garde une seule commande en
attente. Un reçu inconnu ou incohérent conserve cette attente. Le
reçu résolu porte le même numéro. La fermeture refuse tant que
l'autorité est possédée ou inconnue.

`samplePending` fournit les références aux deux extrémités d'un
pas en attente, sous la révision déclarée et un crédit hôte
explicite. Ces références permettent de piloter le corps.
La demande d'arrêt peut précéder la confirmation. L'hôte vérifie
et réalise le freinage dans son monde courant puis renvoie un
reçu au repos, avec l'autorité libérée. La révision peut changer
entre la dernière commande de mouvement et le freinage.
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html) ·
[ROS 2 Actions](https://design.ros2.org/articles/actions.html) ·
[RFC 9110](https://www.rfc-editor.org/rfc/rfc9110#name-idempotent-methods) ·
[Linker FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)

Le corps du banc intègre une accélération linéaire sur chaque
pas et produit ses propres observations. Le profil du test garde
un contact horizontal et des phases cubiques sans impulsion.
La configuration hôte, la collision en production et les
conditions d'application d'un autre modèle restent propres à
l'intégration qui fournit les effets.

`:rgn-java-bindings:check` passe sous Windows x64 et Linux x64 sous WSL.
Le consommateur C et celui du JAR observent la même arrivée à
`x=7`, au repos, après 2 s. Le JAR vérifie aussi la jonction sous
le même propriétaire, le cas où l'agent est déjà arrivé, le
freinage après un changement de révision et le reçu inconnu
résolu sans second effet. Les refus couvrent la révision périmée
avant proposition et le changement de monde avant l'application.
Le format épinglé et le nommage des trois unités natives passent.

Le banc optionnel `-Prgn.measureGround=true` effectue 24 trajets
d'échauffement et mesure 64 arrivées sur le trajet simple. Moyennes
en µs par appel, sur Ryzen 7 7735HS avec le SDK Debug existant.

| Plateforme | Proposition (1 088 appels) | Références (1 024 appels) | Reçu (1 088 appels) |
|---|---:|---:|---:|
| Windows, OpenJDK 25.0.1 | 8,592 | 3,828 | 6,697 |
| Linux WSL, OpenJDK 25.0.4.1 | 9,849 | 4,331 | 7,161 |

Chaque mesure inclut l'appel FFM, la conversion des données et
le traitement natif correspondant. La préparation du plan, la
physique de l'hôte et le démarrage du processus sont hors mesure.
Le banc décrit ce trajet à un corps et ses limites.
[Portée et reproduction](../tools/test/DEVELOPMENT.md)

<a id="minecraft-ground-probe"></a>

## Banc Minecraft Ground — T23a/P02

Le banc prépare un plugin de qualification depuis Paper
26.1.2 build 74, le JAR Java 25 de RGN et sa bibliothèque native
pour la plateforme. L'API Paper et les bibliothèques de compilation
embarquées sont extraites du serveur vérifié. Les dépendances du
banc restent hors du package RGN.
[Paper, téléchargements](https://docs.papermc.io/misc/downloads-service/) ·
[Dépendances déclarées par Paper 26.1.2](https://raw.githubusercontent.com/PaperMC/Paper/ver/26.1.2/paper-api/build.gradle.kts)

Placer `paper-26.1.2-74.jar` dans
`build/gradle/validation/minecraft-ground` et les trois JAR
suivants dans son sous-répertoire `compile-api`. Le script vérifie
leurs SHA-256. Le build du plugin réutilise les sorties de
`:rgn-java-bindings:assemble`.
[Serveur Paper épinglé](https://fill-data.papermc.io/v1/objects/1d70b1dab9cf4a6de615209a536f3a45a2186240253c428213ce2188ab95e5f7/paper-26.1.2-74.jar) ·
[Guava 33.5.0-jre](https://repo.maven.apache.org/maven2/com/google/guava/guava/33.5.0-jre/guava-33.5.0-jre.jar) ·
[Annotations 26.0.2](https://repo.maven.apache.org/maven2/org/jetbrains/annotations/26.0.2/annotations-26.0.2.jar) ·
[JSpecify 1.0.0](https://repo.maven.apache.org/maven2/org/jspecify/jspecify/1.0.0/jspecify-1.0.0.jar)

```text
python platform-test/minecraft/run.py --jdk <jdk25> --check-contract
```

Sous Windows avec MinGW, placer le runtime du compilateur dans
le `PATH`. Le contrat hors serveur prépare un trajet en deux
phases à partir d'une grille de test translatée et vérifie
`NO_PATH` avec un mur. Il vérifie aussi le refus pour couverture,
le quota et l'enveloppe de la hitbox. Windows et Linux x64
obtiennent les mêmes rapports, avec 585 444 crédits pour le
trajet et 617 405 pour le refus. Le contrôle de lancement refuse
une absence d'acceptation avant toute écriture serveur.

Le lancement du serveur est une action séparée avec
`--run-server`. L'exploitant fournit `eula=true` dans
`build/gradle/validation/minecraft-ground/server/eula.txt`
après lecture et acceptation de l'EULA. Le script isole le
monde et les plugins dans ce dossier, ouvre uniquement une
écoute locale et attend les trois résultats et l'arrêt du
serveur. Il réutilise le cache Paperclip préparé ci-dessous.
[Démarrer Paper](https://docs.papermc.io/paper/getting-started/) ·
[EULA Minecraft](https://aka.ms/MinecraftEULA)

L'arène vise un plan horizontal de blocs entiers dans un chunk
chargé et une entité de test. Le plugin lit les formes de
collision et la boîte de l'entité, traite les effets au début
du tick et relit la position en fin de tick. Les reçus utilisent
la vitesse moyenne du déplacement observé et une horloge en
ticks. Le test de repos contrôle aussi la vitesse horizontale
interne de l'entité. [Résultats sur serveur](#minecraft-ground-server).
[Paper, entité](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Entity.html) ·
[Début de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickStartEvent.html) ·
[Fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html)

<a id="minecraft-tick-contract"></a>

### Contrat de tick hors serveur — T23a/P03

Le plugin délègue à `TickJourney` la proposition, la validation du
pas et le reçu. Un début de tick hors séquence refuse avant effet.
Une exception pendant l'écriture, un numéro de tick incohérent
ou une couverture perdue après l'écriture conserve la commande
en attente avec une autorité inconnue. Le test règle le résultat
avec une lecture du même tick et vérifie l'absence de seconde
écriture et le refus de fermer le plan pendant l'attente.

La commande `--check-contract` utilise le même pilote et les mêmes
appels natifs avec un corps déterministe. Il applique une zone morte
et mesure le déplacement résultant. Le parcours libre confirme
240 pas et la jonction entre deux phases. L'interruption confirme
le repos après 32 pas de progression. Les cas passent sous Windows
et Linux x64. Cette preuve porte sur le protocole. La physique Paper,
ses lectures réelles et les appels en serveur sont documentés
séparément dans [le banc réel](#minecraft-ground-server).
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[PhysX, lecture après simulation](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html) ·
[ROS 2 Actions](https://design.ros2.org/articles/actions.html)

<a id="minecraft-paper-runtime"></a>

### Cache Paperclip et activation du corps — T23a/P04

Placer le JAR Mojang 26.1.2 sous
`build/gradle/validation/minecraft-ground/runtime/cache/mojang_26.1.2.jar`.
La taille attendue est de 60 417 480 octets. Le script vérifie le
SHA-256 déclaré par le build Paper épinglé avant le patchage.
[JAR serveur officiel](https://piston-data.mojang.com/v1/objects/97ccd4c0ed3f81bbb7bfacddd1090b0c56f9bc51/server.jar) ·
[Manifeste Mojang 26.1.2](https://piston-meta.mojang.com/v1/packages/4e49d699db7dba839226d0ed1fcf36c465c2edbe/26.1.2.json)

```text
python platform-test/minecraft/run.py --jdk <jdk25> --prepare-runtime
```

Paperclip quitte après le patchage, avant de charger la classe
principale de Minecraft. Les empreintes de 105 JAR sont vérifiées.
Le cache occupe 164 910 810 octets avec le JAR Mojang et sert
aux deux plateformes. WSL a réutilisé le JAR assemblé sous
Windows sans le réécrire. Le dossier serveur garde son contrôle
d'acceptation. Le cache est revérifié avant le lancement.
[Paperclip](https://raw.githubusercontent.com/PaperMC/Paperclip/main/java17/src/main/java/io/papermc/paperclip/Paperclip.java)

L'inspection du build 74 confirme que les événements de début et
de fin utilisent le même numéro de tick. Les formes des blocs
sont lues sans translation implicite par `CraftVoxelShape`.
L'arène fonctionne sans joueur. Le banc règle
`world-settings.default.entity-activation-range.misc` à 0 dans son
`spigot.yml`. Le plugin contrôle la valeur effective et active
les ticks de l'ArmorStand avant le parcours. Le contrat hors serveur
passe sur Windows et Linux avec ce plugin. La progression de l'entité
sur serveur est vérifiée dans [le banc réel](#minecraft-ground-server).
[Configuration Spigot dans Paper](https://docs.papermc.io/paper/reference/spigot-configuration/) ·
[Paper, ArmorStand](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/ArmorStand.html)

<a id="minecraft-body-clearance"></a>

### Gabarit sous plafond dans le contrat hors serveur — T23a/P05

Le contrat fait passer deux objets `BoundingBox` exprimés dans le
monde par la conversion du plugin. Le même plafond transversal
laisse 1 bloc au-dessus du sol. Les deux corps ont la même largeur
et les mêmes positions de départ et d'arrivée. Les deux poses
extrêmes sont libres pour le corps de 1,975 bloc, mais son
balayage rencontre le plafond et la recherche native donne
`NO_PATH` en 595 385 crédits. Le corps de 0,75 bloc arrive à
`READY` avec deux phases en 611 244 crédits. Le pilote refuse
également l'agrandissement de la boîte observée après la
préparation, avant toute écriture et avec l'autorité libre.

Les résultats de `--check-contract` concordent sous Windows et
Linux x64. Le corpus couvre une boîte alignée et des blocs
entiers, avec l'API Paper épinglée et le binding natif. La
lecture des boîtes et le mouvement sur serveur restent à qualifier.
[Paper, boîte d'entité](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Entity.html#getBoundingBox()) ·
[OMPL, validation des mouvements](https://ompl.kavrakilab.org/stateValidation.html) ·
[PhysX, formes et balayages](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/RigidBodyCollision.html)

<a id="minecraft-console-evidence"></a>

### Preuve de fin du lancement Paper — T23a/P06

Le lanceur exige les rapports du plugin dans l'ordre
`ARRIVAL`, `BLOCKED`, `STOP`, puis `DONE` et un code de
sortie nul. Le filtre s'appuie sur le journal `RGNGroundProbe`
du build 74 et reconnaît les événements à partir du début du
message. Un doublon, une inversion, un rapport incomplet ou
un message d'erreur invalide le lot. La lecture conserve au
plus cinq identifiants d'événement et 80 lignes de diagnostic.
Pour N caractères lus, le traitement est O(N) et conserve
un espace borné en plus de la ligne en cours et du tampon du
processus. Le réglage de console retire les séquences de couleur.

```text
python -B -m unittest discover -s platform-test/minecraft -p test_runner.py -v
```

Les cinq catégories couvrent la séquence complète, les
rapports manquants ou inversés, les doublons, les messages
hors protocole et les échecs. Un essai a aussi alimenté le
collecteur avec les sorties du pont JUL et de la configuration
Log4j extraits des JAR épinglés. Les rapports de cet essai sont
des données de test émises par un programme autonome.
[Log4j, Pattern Layout](https://logging.apache.org/log4j/2.x/manual/pattern-layout.html) ·
[Test Anything Protocol, grammaire et plan](https://testanything.org/tap-version-14-specification.html) ·
[Python, deque bornée](https://docs.python.org/3/library/collections.html#collections.deque)

<a id="minecraft-ground-pending"></a>
<a id="minecraft-ground-server"></a>

### Qualification sur serveur local — T23a/P07

Le 6 novembre 2026, le lanceur a chargé les sorties existantes
de RGN sous Windows x64 avec OpenJDK 25.0.1 et Paper
`26.1.2-74-ver/26.1.2@e4e17fc`. Après acceptation de l'EULA
pour ce banc, il a utilisé le dossier isolé et une écoute
sur `127.0.0.1`. Le cache et le plugin sont ceux du protocole
T23a. La DLL testée a l'empreinte SHA-256
`4d729e9dfce2a94823a8f8316257ec65339fcc26f8777056120fa79402cc50ec`.

```text
python -B platform-test/minecraft/run.py --jdk <jdk25> --run-server
```

Le journal du thread serveur contient, dans l'ordre,
`ARRIVAL`, `BLOCKED`, `STOP` et `DONE`. Le lanceur a
confirmé la séquence et la sortie du processus avec le code 0.
Le plugin vérifie le thread principal aux deux bornes du tick.
L'arrivée et le freinage libèrent l'autorité après lecture
du corps. Le trajet bloqué renvoie `NO_PATH` avant exécution.

| Cas | Tick observé | Appels natifs | Travail planification | Travail navigation | Travail hôte | Lectures de blocs en exécution | Contrôles de terrain |
|---|---:|---:|---:|---:|---:|---:|---:|
| Arrivée | 240 | 730 | 585 444 | 586 910 | 1 524 | 288 000 | 2 581 |
| Obstruction | 0 | 5 | 617 405 | 617 405 | 0 | 0 | 2 325 |
| Arrêt | 33 | 107 | 585 444 | 585 642 | 175 | 39 600 | 2 580 |

L'ArmorStand observé mesure environ 0,5 × 1,975 × 0,5 bloc.
La position à l'arrivée est (10,499473, 80, 8,498376).
La position à l'arrêt est (5,106617, 80, 8,412296).
Les vitesses horizontales internes lues sont nulles à ces
deux points. Le journal indique encore la composante verticale
interne de gravité, environ −0,0784 bloc par tick. Les crédits
et comptes d'appels décrivent ce corpus, sans mesure de latence.
Ce résultat porte sur un corps, des blocs entiers et un
trajet Ground. Les hauteurs sous plafond restent qualifiées
hors serveur. Le banc serveur Linux et les autres scénarios
de mouvement restent à qualifier.

Le choix entre hôtes a retenu les formes Bukkit et les deux bornes de
tick Paper pour ce corpus. Fabric permettrait des injections propres au
mod et à la version si les observations Paper étaient insuffisantes.
Une téléportation contournerait le mouvement du serveur et son
pathfinding recalculerait la navigation de RGN.
[Paper, événements](https://docs.papermc.io/paper/dev/event-listeners/) ·
[Fabric, événements](https://docs.fabricmc.net/develop/events) ·
[Minecraft 26.1](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1)

<a id="minecraft-player-input-contract"></a>

### Contrat d'entrées du client Minecraft 26.1.2 — T27c/P02

La conversion directionnelle de Studio vit dans la géométrie
native. Elle projette la vue et la consigne sur le plan déclaré,
puis retourne deux axes signés parmi quatre ou huit directions.
Studio conserve son association de touches et ses contrôles de
fraîcheur. Java appelle la même fonction par FFM généré. Le symbole
C ajouté ne change ni les layouts existants ni leur version d'ABI.
[Microsoft, Move-look](https://learn.microsoft.com/en-us/windows/uwp/gaming/tutorial--adding-move-look-controls-to-your-directx-game) ·
[Godot, vecteur d'actions](https://docs.godotengine.org/en/stable/classes/class_input.html#class-input-method-get-vector) ·
[Fabric 26.1.2, associations de touches](https://docs.fabricmc.net/26.1.2/develop/key-mappings)

Le banc appelle un port qui hérite du véritable `ClientInput` de
Minecraft. Une intention occupe un emplacement et s'applique
au tick et à l'autorité de la vue observée. Le port publie un
`Input` et utilise la normalisation `Vec2` du jeu. La perte
de vue ou une intention expirée donne un état neutre. La
révocation explicite efface la commande et rend la main au
lecteur manuel. Les tests couvrent aussi une action de saut
explicite, au niveau de son bit d'entrée.

Placer le JAR Mojang de 38 113 927 octets sous
`build/gradle/validation/minecraft-player/minecraft-26.1.2-client.jar`.
Le banc vérifie le SHA-256
`b1b3158572666445eff01e82fad8c7de2e4953db6d354f311730d77a8359d0b0`.
Il réutilise les bibliothèques déjà vérifiées du cache Paperclip
et le JAR RGN du build. Les classes du client viennent du JAR
Mojang. Les classes compilées du banc restent temporaires.
[Version Mojang](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2) ·
[Métadonnées officielles 26.1.2](https://piston-meta.mojang.com/v1/packages/4e49d699db7dba839226d0ed1fcf36c465c2edbe/26.1.2.json) ·
[JAR client Mojang](https://piston-data.mojang.com/v1/objects/4e618f09a0c649dde3fdf829df443ce0b8831e65/client.jar)

```text
python -B platform-test/minecraft/run.py --jdk <jdk25> --check-client-input
```

Les quatre catégories passent sur Windows et Linux x64 avec
Java 25. Les cinq régressions d'entrées Studio passent sur les
deux systèmes, ainsi que sous ASan/UBSan pour Studio sur Linux.
Les contrats C et Java Ground et le banc Paper hors serveur
passent également. Les sous-processus du contrat client
travaillent dans le dossier temporaire du banc.

Ce contrat tourne dans la JVM avec les classes du jeu. Le port
doit encore être installé sur un `LocalPlayer` connecté. Le
client 26.1.2 publie le paquet d'actions lors d'un changement
d'état. Paper fournit aussi la dernière entrée reçue. La suite
du banc doit corréler chaque commande avec une application
côté client et une observation physique côté serveur, y compris
quand la même touche reste active plusieurs ticks.
[Paper, dernière entrée reçue](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Player.html#getCurrentInput()) ·
[Paper, événement d'entrée](https://jd.papermc.io/paper/26.1.2/org/bukkit/event/player/PlayerInputEvent.html)

<a id="minecraft-player-transport"></a>

### Adaptateurs du banc connecté — T27c/P03

Le mod de test installe le port sur le joueur local de la
connexion en boucle locale explicitement configurée. Il lit
la vue effective au tick client. Le résultat d'application
contient la révision d'autorité, la séquence, le pas, le tick
client et les actions. Le message ne transporte aucune position.
Le mod rend l'entrée manuelle à la déconnexion et lors de la
perte des conditions d'autorité. Si un autre contrôleur a
remplacé le port, il conserve sa place.
[Fabric, cycle des événements](https://docs.fabricmc.net/26.1.2/develop/events) ·
[Fabric, paquets](https://docs.fabricmc.net/26.1.2/develop/networking) ·
[Mojang, client 26.1.2](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2)

Paper vérifie les entrées reçues au moment de la confirmation
cliente, puis enregistre séparément la position de fin de tick.
Le numéro de ce tick fixe l'époque serveur. Il accepte que
plusieurs applications arrivent avant la même observation,
avec un seul échantillon physique pour ce tick. La fenêtre
retient le dernier pas confirmé et deux positions. Un délai
dépassé, une connexion perdue ou un ordre incohérent laisse
l'issue non résolue. Le banc contrôle le support dans la
géométrie serveur du sol plat.
[Paper, messages de plugin](https://docs.papermc.io/paper/dev/plugin-messaging/) ·
[Paper, dernière entrée](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Player.html#getCurrentInput()) ·
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html)

Placer les deux JAR Fabric dans
`build/gradle/validation/minecraft-player/fabric`. Le runner
vérifie leur taille et leur SHA-256 et compile contre le JAR
Mojang décrit ci-dessus. Les JAR d'adaptateurs restent sous
`build/gradle/validation` et sont destinés au banc.
[Fabric Loader 0.20.1](https://maven.fabricmc.net/net/fabricmc/fabric-loader/0.20.1/fabric-loader-0.20.1.jar) ·
[Fabric API 0.155.3 pour 26.1.2](https://maven.fabricmc.net/net/fabricmc/fabric-api/fabric-api/0.155.3%2B26.1.2/fabric-api-0.155.3%2B26.1.2.jar)

```text
python -B platform-test/minecraft/run.py --jdk <jdk25> --check-client-input --check-contract --build-player-adapters
```

Les quatre cas de protocole et les quatre cas du port client
passent sur Windows et Linux. Le serveur Paper sous Windows
charge les canaux du nouveau mode et clôt le cas sans client
comme non résolu. Le banc Ground observe à nouveau son
arrivée, son obstruction et son arrêt. Son lanceur utilise
`--noconsole` pour conserver les lignes de résultats dans un
processus sans entrée interactive.
[Paper, options de lancement](https://docs.papermc.io/paper/reference/cli-arguments/)

<a id="minecraft-connected-client"></a>

### Lancement du joueur de qualification

`connected.py` utilise un JDK 25 Linux x64, Xvfb, Mesa logiciel
et les artefacts locaux du banc. Le client et Paper tournent
dans des répertoires jetables, avec un monde plat, un joueur
de test et un port de bouclage. Le lanceur reprend l'EULA déjà
acceptée pour le banc. Le profil client prépare Quick Play et
renseigne l'option de premier démarrage avant la connexion.
Le premier lancement avait atteint l'interface sans joindre
Paper. Le binaire 26.1.2 place l'écran initial d'accessibilité
avant Quick Play. Écarter une saisie clavier globale ou la
réutilisation d'un profil personnel pour franchir cet écran.
[Mojang, Quick Play](https://feedback.minecraft.net/hc/en-us/articles/14594878948237-Minecraft-Java-Edition-Snapshot-23w14a) ·
[Fabric, lancement](https://docs.fabricmc.net/26.1.2/develop/getting-started/launching-the-game) ·
[X.Org, Xvfb](https://www.x.org/X11R6/#Xvfb)

Le lanceur vérifie les manifestes et les empreintes des JAR et
des ressources avant leur usage. Les caches d'installation
désignés par les arguments sont réutilisés en lecture via des
liens dans le répertoire jetable. Seul `--fetch` autorise le
téléchargement des artefacts manquants dans le cache du banc.
Le premier inventaire Linux vérifie 69 JAR et 4 750 ressources
distinctes et ajoute 14 248 361 octets au cache. Les plafonds
sont de 64 Mio pour le cache et de 256 Mio pour le répertoire
jetable. Les journaux capturés sont bornés en mémoire.
[Mojang, manifeste client](https://piston-meta.mojang.com/v1/packages/4e49d699db7dba839226d0ed1fcf36c465c2edbe/26.1.2.json) ·
[Fabric, profil du loader](https://meta.fabricmc.net/v2/versions/loader/26.1.2/0.20.1/profile/json) ·
[Commandes de test](../tools/test/DEVELOPMENT.md)

Sous WSL Linux x64, le deuxième lancement a réutilisé ce cache
et le client Fabric 26.1.2 a rejoint Paper 26.1.2-74. Paper a
mesuré les déplacements en blocs avec le corps sur le support.
La vue a été tournée de 90 degrés pour la phase latérale,
avec le même axe de déplacement mondial que pour l'avance.

| Phase | Observations Paper | ΔX | ΔZ |
| --- | ---: | ---: | ---: |
| Avance | 12 | 3,0372 | 0 |
| Latérale | 16 | 3,3359 | 0 |
| Diagonale | 16 | 2,4464 | 2,3047 |
| Neutre | 24 | 0,0996 | 0,0996 |

Le neutre inclut le déplacement résiduel avant stabilisation.
L'écart entre les deux dernières positions est sous la
tolérance de 0,015 bloc. L'avance regroupe 16 applications
clientes en 12 observations distinctes. Les dix tests du
lanceur passent sous Linux. Sous Windows, neuf passent et le
cas de liens Linux est ignoré.

<a id="minecraft-player-revocation"></a>

### Révocation du contrôle joueur

Le banc exerce un ordre d'avance de 64 applications au maximum.
Paper envoie la révocation après au moins deux observations liées
aux applications et un déplacement de 0,2 bloc. Le client libère
le port, restaure son entrée manuelle et confirme la révision et la
séquence révoquées. Paper refuse l'achèvement intégral de l'ordre
initial, puis vérifie le neutre vanilla et le repos sur 24 ticks
consécutifs. Le seuil du banc est de 0,015 bloc par tick et le délai
de mesure est de 120 ticks à partir de la révocation. La sortie
du port et l'arrêt du corps ont ainsi deux preuves distinctes.

La fenêtre garde un état constant. Une entrée tenue, une rupture de
la suite d'observations ou un déplacement au-delà du seuil remet à
zéro le compteur. Une confirmation absente, étrangère ou répétée
laisse le banc sans preuve d'arrêt. La déconnexion pendant la
mesure et le délai dépassé produisent une issue non résolue.
Les contrats, dont la variante sans confirmation, passent hors
serveur sous Windows et Linux.
[Fabric, messages](https://docs.fabricmc.net/26.1.2/develop/networking) ·
[Paper, dernière entrée](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Player.html#getCurrentInput()) ·
[RFC 5531, résultat distant sous TCP](https://www.rfc-editor.org/rfc/rfc5531.html#section-5)

Le banc complet sous WSL a validé les cinq phases. Après l'envoi
de la révocation, le joueur a encore parcouru 0,1774 bloc sur X
et 0 sur Z avant de valider les 24 observations consécutives
au neutre et au repos. Le serveur a confirmé la fin du banc.
Ce déplacement résiduel dépend du tick où Paper observe l'avance.
Le test porte sur le monde plat et sur un joueur de boucle locale.
La qualification du trajet sous autorité native et du regard
avant le saut continue dans T27c.

<a id="minecraft-player-kinematics"></a>

### Mesures physiques aux deux horloges

Paper relève la position lorsqu'il traite la confirmation
d'application et à la fin de son propre tick. Une application
porte le numéro du tick client, ses actions et sa vitesse brute.
La vitesse brute de Paper est relevée séparément. La fenêtre
compare ces vitesses à la différence de positions Paper entre
deux ticks clients consécutifs du même ordre. Elle compte les
déplacements survenus entre deux applications traitées dans
le même tick Paper. Les confirmations ne transportent aucune
position et la vitesse du client sert au diagnostic.

Dans le binaire Mojang 26.1.2, `LocalPlayer.sendPosition`
envoie une position si le déplacement cumulé dépasse
0,0002 bloc ou si le rappel de 20 ticks est atteint. Les petits
déplacements peuvent donc être regroupés. La différence de
positions donne un déplacement observé sur le flux vanilla,
avec cette résolution. Elle ne représente pas directement la
vitesse instantanée. Le drapeau de contact fourni par le
client est comparé au support vérifié dans la géométrie Paper.
[Fabric, cycle client](https://docs.fabricmc.net/26.1.2/develop/events) ·
[Paper, `isOnGround`](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Player.html#isOnGround()) ·
[RFC 9293, ordre du flux TCP](https://www.rfc-editor.org/rfc/rfc9293.html#section-2.2)

Le banc complet sous WSL compare 70 paires. Les écarts maximaux
ci-dessous portent sur le plan horizontal, en blocs par tick client.

| Phase | Paires | Déplacements dans le même tick Paper | Écart vitesse Paper | Écart vitesse client |
| --- | ---: | ---: | ---: | ---: |
| Avance | 15 | 3 | 0,21584 | 0,09799 |
| Latérale | 15 | 1 | 0,21585 | 0,09800 |
| Diagonale | 15 | 0 | 0,22026 | 0,10000 |
| Neutre | 23 | 0 | 0,03585 | 0,01628 |
| Révocation | 2 | 0 | 0,18072 | 0,08205 |

Dans ce corpus, la géométrie et le drapeau de contact concordent.
La dernière pose relevée lors des applications correspond à la
pose de fin de tick Paper. Une seule pose par tick Paper aurait
perdu les quatre déplacements relevés lors du traitement des
messages. La vitesse brute serveur s'écarte fortement de ces
déplacements. Le binaire client amortit la vitesse horizontale
après la translation dans `LivingEntity.travelInAir`. La valeur
client représente donc un autre instant que le déplacement mesuré.
La prochaine étape doit interpréter les deux états dans un modèle
d'hôte, avec les limites de la géométrie et des corrections.

<a id="minecraft-player-ground-state"></a>

### Vitesse horizontale reconstruite sur support uniforme

Le modèle d'hôte applique au déplacement entre poses Paper la
friction réelle du sol multipliée par l'amortissement `0,91F`
du client 26.1.2. La multiplication des deux facteurs suit la
précision `float` du client. La borne d'erreur est le facteur
résultant multiplié par deux seuils d'envoi de position, avec
la marge numérique configurée. Chaque estimation est comparée
séparément à la vitesse horizontale brute du client.

Le premier essai trouve un écart de 0,00584 bloc par tick au
neutre. Le client transmet ensuite aussi son déplacement
relatif horizontal pendant le tick appliqué. Le contrôle de
concordance écarte les paires dont les deux intervalles diffèrent
au-delà de la résolution cumulée des positions. Le calcul garde
les positions Paper comme entrée et compte les paires ambiguës.
Le repos observé reste une preuve séparée.

Le banc vérifie une boîte élargie du pas maximal sous un plafond
de 16 colonnes de sol, en chunks chargés. Il demande un support
plat uniforme et un corps dégagé dans le monde plat. Le modèle
renvoie une estimation absente si la géométrie manque, si la
hauteur ou la friction change, ou si le déplacement est sous
la résolution ou hors du pas admissible. Une téléportation ou
une impulsion signalée par Paper termine le banc comme non résolu.
La validation porte sur le déplacement horizontal du joueur sur
le sol sec du banc et laisse l'arrêt à son propre contrat.
[Mojang, client 26.1.2](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2) ·
[Paper, friction](https://jd.papermc.io/paper/26.1.2/org/bukkit/Material.html#getSlipperiness()) ·
[Java, multiplication flottante](https://docs.oracle.com/javase/specs/jls/se25/html/jls-15.html#jls-15.17.1)

Le second essai sous WSL valide les cinq phases. Il reconstruit
49 vitesses sur 70 paires, dont deux pendant le retour au neutre.
Une paire au neutre est ambiguë et 20 restent sans estimation.
L'écart maximal avec la vitesse brute client est de `4,80e-16`
bloc par tick client sur les paires retenues, pour une borne de
`2,1840e-4`. Paper observe ensuite l'arrêt selon son propre
contrat. Les tests de reconstruction et de refus passent sous
Windows et Linux. Le modèle reste à raccorder à la préparation
et aux reçus d'une phase native.

<a id="ground-declared-sequence"></a>

### Préparation d'une séquence déclarée depuis C ou Java

`rgnPrepareGroundSequence` et `MovementPreparation.prepare` prennent
les états initial et terminal, les modèles déjà disponibles dans
le transport et la liste d'endpoints de phases. Chaque phase
indique sa durée dans l'horloge de l'hôte. Le transport partage
un modèle par choix, prépare la séquence dans le noyau et appelle
le validateur du corps pour l'enveloppe de chaque mouvement.
Le maillage et le callback de projection sont nécessaires à la
voie de recherche. La séquence déclarée reçoit ses états de l'hôte.

Le plan préparé transfère une seule fois sa séquence à la même
autorité native que le plan recherché. Les budgets d'exécution et
de validation restent cumulatifs. L'échec de préparation ne publie
aucun handle. Les descriptions sont copiées lors de l'ouverture.
Le validateur et son propriétaire FFM restent disponibles jusqu'à
la destruction autorisée du plan. Les modèles cubiques expriment
une référence. L'hôte reste responsable de prouver que son
application physique correspond aux états déclarés et à la
couverture du mouvement entre eux.
[LaValle, actions et contraintes différentielles](https://lavalle.pl/planning/ch14.pdf) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[OpenJDK, FFM](https://openjdk.org/jeps/454)

Les contrats C et Java passent sur Windows et Linux x64. Le
cas Java prépare deux phases de 1,5 et 2 unités de temps,
conserve la vitesse non nulle à la jonction et confirme
l'arrivée avec une observation du corps intégré par le banc.
Le cas C exerce la préparation sans callback de projection.
Une collision, un index invalide et les quotas empêchent la
publication du plan. Les tests Linux ciblés réutilisent le
package noyau existant. Le nommage et le formatage du transport
passent.

<a id="minecraft-player-native-phase"></a>

### Premier pas du joueur sous autorité native

`connected.py --native-phase` relie le joueur Fabric à un plan
déclaré. Le serveur capture le sol et la hitbox dans une fenêtre
bornée, lit l'attribut de vitesse et calcule deux états successifs
avec les paramètres du client 26.1.2. L'admission native précède
la commande neutre qui installe le port client. Paper observe
la même pose sur toute cette fenêtre. Les états prévus décrivent
le mouvement au sol en axe X. La préparation vérifie le volume
de référence et le banc vérifie aussi le volume de freinage avant
de permettre le premier pas.

L'autorité émet l'avance pour un tick, puis attend le message du
port et la pose Paper corrélée. La vitesse du reçu est reconstruite
avec la friction et la position. Après le reçu accepté, le banc
demande l'interruption à la même autorité. Le port revient à
l'entrée manuelle et confirme sa libération. Le serveur exige
des ticks vanilla au neutre et des positions stables en fin de tick.
La vitesse résiduelle est alors sous le seuil d'arrêt du modèle.
L'arrivée finale de la séquence de deux ticks reste hors de cet
essai qui interrompt après le premier pas.
[Mojang, version 26.1.2](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2) ·
[Paper, fin du tick client](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[LaValle, actions et état dynamique](https://lavalle.pl/planning/ch14.pdf) ·
[RFC 5531, issue des appels distants](https://www.rfc-editor.org/rfc/rfc5531.html#section-5)

Le banc connecté sous WSL a confirmé l'admission, le pas et
l'interruption. Paper a mesuré **0,0980000 bloc** pendant le pas.
La vitesse reconstruite du reçu vaut **0,0535080 bloc par tick**.
Le freinage a encore parcouru **0,1121400 bloc**, puis 24 ticks
Paper stables et au moins 24 ticks client au neutre ont permis
de libérer l'autorité. La préparation et l'exécution cumulent
47 crédits natifs. Les lectures du monde par le banc et le
transport Fabric sont hors de ce compteur. Le regard avant
le saut reste à qualifier sur le joueur connecté.

<a id="minecraft-player-native-faults"></a>

### Cas négatifs du joueur sous autorité native

`connected.py --native-faults` lance deux mondes jetables
successifs avec les mêmes ressources client vérifiées. Dans le
premier, un bloc du matériau du support est placé devant la
hitbox. Le noyau doit refuser la préparation pour collision.
Paper attend ensuite les ticks d'un client encore connecté,
au neutre et à la même position. La fenêtre de commande reste
vide pendant cette mesure.

Dans le second, le client applique l'avance mais supprime sa
confirmation personnalisée. Les paquets vanilla permettent à
Paper d'observer le déplacement. Au délai, le noyau conserve
la séquence et l'autorité inconnue. Le banc exerce la révocation
physique du port et vérifie le neutre et le repos. Ces preuves
de protection restent distinctes du reçu manquant. Le noyau
refuse une nouvelle proposition, la publication d'une arrivée
et la destruction du plan encore en attente. Le monde de test
se termine avec cette issue explicitement non résolue.
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[Paper, blocs](https://jd.papermc.io/paper/26.1.2/org/bukkit/block/Block.html) ·
[RFC 5531, issue d'une commande distante](https://www.rfc-editor.org/rfc/rfc5531.html#section-5)

Les deux scénarios passent sous WSL avec le client Fabric et
Paper 26.1.2. Le refus de collision laisse le joueur immobile
pendant 24 ticks client et 24 ticks Paper, sans publier d'avance.
Le second scénario conserve la commande 2 en attente après
un déplacement observé de 0,210140 bloc. La révocation du port
et 24 ticks Paper au repos sont confirmés. Le lanceur a vérifié
les deux marqueurs terminaux et les deux fins de scénario.

<a id="minecraft-player-jump-observation"></a>

### Appel, regard et réception du joueur connecté

`connected.py --jump` ajoute une fenêtre de contrôle sur le sol
plat de la fixture. L'ordre versionné transmet le cap, l'inclinaison
de caméra et le numéro du seul tick qui appuie sur saut. Le port
applique les actions du joueur dans le client Fabric. La confirmation
transporte les trois composantes du déplacement à des fins de diagnostic.
Paper vérifie la concordance des actions vanilla et du numéro de pas.
Il lit le cap, l'inclinaison et le support sur les marqueurs de fin
des ticks client, y compris lorsque plusieurs arrivent dans un tick
serveur. Il exige le regard avant l'appel, une montée, un retour au
support et un arrêt après libération du port. Aucun échantillon en vol
ne passe par la reconstruction de vitesse sur sol plat.

Les angles de cette scène sont fournis dans `connected_fixture.json`.
L'essai sépare l'observation du corps de la génération du guide et
du choix dynamique des repères. La qualification d'un saut préparé
et admis par le noyau reste une étape distincte.
[Paper, fin du tick client](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[Fabric, transport et application cliente](https://docs.fabricmc.net/26.1.2/develop/networking) ·
[LaValle, actions et contraintes dynamiques](https://lavalle.pl/planning/ch14.pdf) ·
[Matthis et al., regard et choix des appuis](https://pmc.ncbi.nlm.nih.gov/articles/PMC5937949/)

Le client Fabric 26.1.2 sous Xvfb et Paper 26.1.2 sous WSL
confirment 6 ticks client orientés sur support avant l'appel,
11 ticks client hors support et une hauteur maximale de 1,252203
bloc. Paper mesure 2,900641 blocs en X entre le départ de la
fenêtre et la réception, approche incluse. Le port est ensuite
libéré et 24 ticks Paper au repos sont confirmés. Les contrats
ciblés du client et de Paper passent sur Windows et Linux x64.

<a id="ground-sampled-sequence"></a>

### Traces hôtes dans le binding de préparation

`MovementPreparation.prepare` accepte des `SampledMovement` en plus des
mouvements cubiques. La phase désigne un index dans les choix cubiques
suivis des choix échantillonnés. Une trace fournit son état initial,
ses états de fin de tick, les enveloppes balayées et son quota.
L'entrée C additive `rgnPrepareGroundSequenceWithSamples` reçoit des
intervalles contigus dans un seul tampon. `inputBytes` borne la
conversion, les données encodées et les plafonds de traces cumulés.
Les propriétaires fixes de quotas sont bornés par le nombre de choix.

Le modèle C++ copie les traces avant la fin de l'appel FFM. Le même
validateur reçoit l'enveloppe de la phase. L'hôte certifie le corps,
les contacts et les effets physiques. La même exécution valide une
jonction cubique vers une phase discrète et compare les reçus aux
états prévus. Une commande groupée demande que l'hôte surveille les
ticks intermédiaires. La prédiction Minecraft et la visée issue du
guide seront vérifiées sur un banc connecté.
[Contrat du noyau](kernel.md#sampled-host-movement) ·
[OpenJDK, génération jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) ·
[Oracle, arènes FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[SEI CERT, bornes de tableaux](https://cmu-sei.github.io/secure-coding-standards/sei-cert-c-coding-standard/rules/arrays-arr/arr30-c/)

Les contrats C et Java passent sur Windows et Linux x64 avec jextract.
Ils couvrent les intervalles invalides et les quotas, la collision sur
l'enveloppe balayée, l'exécution groupée en C et le passage cubique vers
une trace en Java. Dans les deux consommateurs, la modification du
tampon d'entrée après préparation laisse les échantillons natifs valides.

<a id="minecraft-player-jump-prediction"></a>

### Prédiction par tick du saut sur sol plat

Le banc observe d'abord une fenêtre neutre jusqu'à ce que Paper
confirme le support et la pose immobile. Il lit ensuite les attributs
de vitesse, de saut et de gravité du joueur ainsi que la friction
du support. La fixture borne la zone de sol uniforme et l'espace
balayé. Elle fournit les facteurs propres à Minecraft 26.1.2.

Le modèle calcule chaque déplacement, applique le contact au sol
puis met à jour les vitesses avec gravité et traînée. La vitesse
verticale brute peut être négative au repos sur support, même si
le déplacement vertical est nul. La trace contient les positions,
les vitesses, les contacts et une enveloppe par tick. Chaque
application est rapprochée de la position et du support lus par
Paper. La vitesse et le déplacement déclarés par le client sont
des diagnostics supplémentaires. Le banc conserve aussi les preuves
indépendantes du regard, du retour sur support et du repos.
[Mojang, client 26.1.2](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2) ·
[Paper, attributs physiques](https://jd.papermc.io/paper/26.1.2/org/bukkit/attribute/Attribute.html) ·
[LaValle, propagation d'une action](https://lavalle.pl/planning/ch14.pdf) ·
[MuJoCo, ordre d'intégration](https://mujoco.readthedocs.io/en/stable/computation/index.html#numerical-integration)

Le premier essai au spawn mesure 0,019600 bloc au premier tick,
contre 0,098000 avec un appui établi. Le déplacement et la vitesse
correspondent au régime aérien du client. Après observation neutre,
les **24 positions Paper** et les **24 vitesses diagnostiquées par
le client** concordent exactement avec la trace dans ce banc. Paper
observe 7 ticks orientés avant l'appel, 11 ticks hors support, une
montée de 1,252203 bloc et une réception à 3,062311 blocs du départ
de la fenêtre. La libération du port est suivie de 24 ticks au repos.
Les contrats ciblés passent sur Windows et Linux.

<a id="minecraft-player-native-jump"></a>

### Saut et freinage admis par le noyau sur le joueur connecté

`connected.py --native-jump` prépare deux mondes Paper successifs.
Le client établit d'abord son contact avec le sol au neutre.
La trace ajoute une période sans poussée qui mène au repos. Le
noyau reçoit les états par tick et leurs enveloppes, puis appelle
le validateur du corps sur le volume balayé. Les appuis du banc
se trouvent sur le même sol uniforme. La zone capturée et la
trace ont des plafonds distincts.

La visée du banc est calculée depuis la hauteur d'œil vers le
point de réception de la trace admise. Le premier ordre, au
neutre, pose la caméra avant l'appel. Le deuxième applique le
saut et le freinage dans un seul intervalle de ticks. Le port
se libère à son dernier tick neutre. Le noyau reçoit l'arrivée
après confirmation de cette libération et de l'immobilité par
Paper. Les vitesses sur support sont projetées sur le sol pour
le contrat d'exécution. Le diagnostic client conserve sa vitesse
brute.

Le premier essai confirme les 28 premiers ticks, réception comprise.
Au tick 29, Paper expose encore la pose du tick 28, à 0,010595192
bloc de la pose attendue, tandis que le déplacement et la vitesse
diagnostiqués côté client concordent exactement. Pendant la poussée
et le saut, la comparaison Paper reste stricte à chaque tick.
Pendant le freinage au neutre, le banc peut associer la pose Paper
à un état déjà appliqué du même support. L'indice confirmé ne recule
jamais. Le banc compte séparément les poses différées et vérifie
toujours le déplacement et la vitesse diagnostiqués au tick exact.
Le compteur de repos ne démarre qu'après observation de la pose
terminale par Paper et confirmation de la libération.

Le monde positif sous WSL valide **48 applications** et **24 ticks
Paper consécutifs au repos**. Le banc relève 6 ticks de regard
anticipé, 11 ticks en l'air, une montée de 1,252203 bloc et une
réception à 3,062311 blocs du départ. Une pose de freinage est
différée. Les résidus de position après association et de vitesse
diagnostiquée sont nuls. Le noyau confirme l'arrivée observée en
129 crédits, préparation et exécution comprises dans le rapport.

Dans le second monde, un bloc est placé sur la réception avant
la préparation. Le banc exige un refus natif pour collision et
un client toujours présent au neutre, sans ordre publié. Le refus
est confirmé sous WSL sur 24 ticks client et 24 ticks serveur. Le
regard de ce banc reste orienté vers le point choisi pendant le
passage.
[OMPL, validation de trajectoire](https://ompl.kavrakilab.org/stateValidation.html) ·
[Paper, fin de tick client](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[Matthis et al., anticipation des appuis](https://pmc.ncbi.nlm.nih.gov/articles/PMC5937949/) ·
[RFC 5531, issue d'une commande](https://www.rfc-editor.org/rfc/rfc5531.html#section-5)

T27c est qualifiée sur ce périmètre. Les contrats Java et natifs
passent hors serveur sur Windows et Linux. Les bancs connectés
couvrent les [actions et associations directionnelles](#minecraft-connected-client),
la [révocation](#minecraft-player-revocation), la [perte d'un reçu](#minecraft-player-native-faults)
et le saut avec regard anticipé dans les deux mondes ci-dessus.
Le [passage entre appuis distincts](#minecraft-player-native-gap)
fait l'objet de T27d.

<a id="minecraft-player-native-gap"></a>

### Franchissement d'un vide entre deux appuis Paper — T27d

Le monde de test retire une bande de blocs de la couche de sol
au-delà de l'empreinte de départ. Le bord opposé est à la même
hauteur. La capture lit uniquement des cellules chargées dans
la zone balayée. Elle vérifie les formes de collision et indexe
les composantes du sol connectées par les faces. Chaque composante
est nommée par sa première cellule dans l'ordre du rectangle.
Cette identité est locale à la capture. Elle doit être recalculée
si le rectangle ou l'occupation change.

Le modèle détermine la portée d'une trajectoire coplanaire sous
les paramètres du client. La propagation refuse de continuer si
l'empreinte ne trouve aucun appui au tick de réception. La capture
est aussi utilisée par le validateur natif. L'enveloppe du corps
prouve le dégagement et chaque état de la trace vérifie son appui
déclaré sous quota. Cette séparation laisse le corps passer
au-dessus des cellules vides tout en gardant la règle d'appui
continu des déplacements au sol.

Paper compare la géométrie courante à la capture et associe
l'AABB réellement observée à son appui. Le reçu natif exige
une observation en vol dont toute l'empreinte est au-dessus du
vide, puis une réception et un repos sur la composante attendue.
Le banc conserve l'enveloppe agrégée, qui peut refuser un trajet
pourtant faisable à proximité d'une forme de collision. La
représentation couvre le plan de blocs pleins de même hauteur
et une seule matière porteuse. La bande vide est bornée par la
scène et par la capture.

Pour A cellules du sol, l'index coûte O(A) en travail et en
mémoire, file temporaire comprise. Une requête d'appui parcourt
les cellules couvertes par l'empreinte avec O(1) mémoire temporaire.
La validation couvre N+1 états pour N ticks. Le balayage et la
vérification des blocs live restent comptés à part.
[Paper, géométrie de collision](https://jd.papermc.io/paper/26.1.2/org/bukkit/block/Block.html#getCollisionShape()) ·
[Detour, liens de navigation](https://recastnav.com/structdtOffMeshConnection.html) ·
[LaValle, propagation avec dynamique](https://lavalle.pl/planning/ch14.pdf) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html)

Sous WSL, le client connecté confirme le passage de l'appui 1 à
l'appui 4 au-dessus d'une bande d'un bloc. Paper observe 6 ticks
de regard anticipé, 11 ticks en vol, une montée de 1,252203 bloc
et une réception à 3,062311 blocs du départ. Le noyau confirme
l'arrivée après les 48 applications et 24 ticks au repos, en
203 crédits natifs cumulés. Une pose de freinage est différée et
les résidus de pose après association et de vitesse diagnostiquée
sont nuls.

Les mondes négatifs distinguent une obstruction à la réception
refusée par le noyau et une bande de trois blocs dont l'autre
bord est hors de portée au tick de réception. Les deux scènes
confirment 24 ticks client et 24 ticks serveur au neutre, sans
ordre publié. Les contrats hors serveur passent sur Windows et
Linux. Ils exercent les identités d'appui, le faux contact
intermédiaire, le balayage, le quota de capture, le chunk absent
et l'invalidation après changement de bloc.

Le quatrième monde rejoue le saut sur sol uniforme avec le même
validateur. Les 48 applications et les 24 ticks au repos concordent
avec le reçu terminal. Les quatre mondes passent sous WSL.
T27d est qualifiée pour les appuis coplanaires. Les
[réceptions à une autre hauteur](#minecraft-player-native-height)
font l'objet de T27e.

<a id="minecraft-player-native-height"></a>

### Réception à une autre hauteur sur Paper — T27e

Le binaire client Minecraft 26.1.2 inspecté avec `javap -p -c`
place Y avant les axes horizontaux. `Entity.collideWithShapes`
teste chaque axe sur la boîte décalée par les axes précédents.
Pour les formes pleines et le déplacement vers X de ce banc,
un bloc qui raccourcit une descente établit l'appui si la
géométrie le confirme après le déplacement horizontal. Une face
qui bloque X ou une montée entraîne un refus. Le banc n'utilise
ni la tentative de franchissement de marche du client ni ses
approximations pour les contacts presque tangents.

La même capture conserve les cellules et identifie les faces
supérieures exposées à chaque niveau. Le balayage natif vérifie
les deux sous-déplacements de chaque tick et les appuis associés.
L'enveloppe globale borne la couverture. Cette séparation laisse
une trajectoire passer au-dessus du coin d'une plateforme même
si l'enveloppe agrégée intersecte la face. L'observation terminale
confirme la hauteur, l'identité d'appui et le repos. Les trajectoires
hors zone, les chocs de côté et le sol absent gardent des causes
distinctes.

Pour C cellules capturées, l'index des appuis utilise O(C) travail
et mémoire retenue. Sa file occupe O(A) pour une couche de A cellules.
Un balayage d'axe consulte uniquement les cellules de sa boîte et
utilise O(1) mémoire temporaire. La preuve cumule les crédits des
cellules visitées sur N ticks. Le modèle hôte reste borné par son
nombre de ticks et les dimensions de sa capture.
[Mojang, version épinglée](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2) ·
[Paper, formes de collision](https://jd.papermc.io/paper/26.1.2/org/bukkit/block/Block.html#getCollisionShape()) ·
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[LaValle, propagation sous contraintes](https://lavalle.pl/planning/ch14.pdf)

Sur le joueur connecté sous WSL, la réception un bloc plus haut
se produit sur l'appui 11 après 8 ticks en vol et à 2,514592 blocs
du départ horizontal. Paper relève 7 ticks de regard anticipé.
Le noyau confirme le reçu après les 48 applications et 24 ticks
au repos, en 485 crédits cumulés. Une pose de freinage est
associée à un tick antérieur et les résidus de position après
association et de vitesse diagnostiquée sont nuls.

La réception un bloc plus bas passe de l'appui 8 à l'appui 4.
Paper relève 7 ticks de regard, 13 ticks en vol et une réception
à 3,442350 blocs du départ horizontal. Le noyau confirme les
48 applications et les 24 ticks au repos en 581 crédits. Une
pose de freinage est différée et les deux résidus sont nuls.

La face rehaussée bloque le déplacement horizontal pendant la
prédiction. Le monde négatif confirme le refus avant toute
commande et 24 ticks client et serveur au neutre. Les contrats
hors serveur sur Windows et Linux comparent aussi les deux ordres
d'axes, le contact absent dans la zone connue et la sortie de
couverture.

Le quatrième monde rejoue le franchissement coplanaire. Il
retrouve les 11 ticks en vol, la réception à 3,062311 blocs et
les 24 ticks au repos. Le rapport cumule 579 crédits contre 203
pour T27d avec l'enveloppe agrégée. La preuve par axe examine
maintenant les cellules balayées de chaque tick. Ces crédits
mesurent le travail du banc et le coût de cette preuve, avec des
quotas inchangés. Les quatre mondes passent sous WSL. T27e est
qualifiée pour des écarts de hauteur d'un bloc, sur des formes
pleines avec un déplacement dans le plan Y–X.

<a id="c-volume-preparation"></a>

<a id="minecraft-connected-flight"></a>

### Calibrage du vol du joueur connecté — T99

Le banc loopback Paper/Fabric 26.1.2 prépare le joueur en Créatif
dans un espace libre avant de lui confier le port d'entrées. Le
client vérifie le mode avant de modifier la caméra ou d'appliquer
les actions. Cette tranche a introduit le mode dans les bits
réservés, en gardant les tailles de trame. Les canaux courants
sont versionnés dans le [banc des jonctions](#minecraft-player-mode-boundaries).
La direction de vol combine la projection horizontale native avec
un axe vertical discret. La montée tenue conserve la touche de saut
et la descente utilise la touche distincte de descente. Le port
refuse une seconde pression de montée dans la fenêtre de bascule
de sept ticks vérifiée dans le client épinglé. Le saut au sol garde
son étape ponctuelle et ses reçus.
[Mojang, commandes de vol](https://www.minecraft.net/article/minecraft-controls) ·
[Paper, actions observables](https://jd.papermc.io/paper/26.1.2/org/bukkit/Input.html) ·
[Lamport, ordre des événements](https://lamport.azurewebsites.net/pubs/time-clocks.pdf).

Le banc rapproche les déplacements entre positions Paper et les
applications client par leur ordre et leur incertitude. Les
applications peuvent partager un tick Paper. Une paire incohérente
ne contribue à aucune borne. Le rapprochement utilise O(1) de
temps par application et O(1) d'état retenu. La vitesse brute Paper
reste nulle dans les mesures du banc, même quand le joueur bouge.
Les positions Paper et la vitesse client mesurent donc deux
aspects distincts du déplacement.

Le premier passage sous Linux x64 et Xvfb donne les déplacements
suivants en blocs.

| Fenêtre | Horizontal | Vertical |
| --- | ---: | ---: |
| Montée | 0 | +5,43766 |
| Descente | 0 | −5,10035 |
| Avance et montée | +4,42352 | +5,10041 |
| Retour au neutre | +3,86991 | +0,33168 |

Le rejeu mesure un pas maximal apparié de 0,56598 bloc par tick
dans la fenêtre composée et de 0,37489 sur l'axe vertical.
Les quinze paires de montée sont corroborées. Deux paires de
descente sont écartées. Les limites de qualification du
profil sont 1 bloc par tick et 0,45 bloc par tick carré entre pas
appariés consécutifs. Pour l'axe vertical en espace libre, le
bytecode épinglé donne une impulsion de 0,15 et une rétention de
0,6 pour une vitesse Paper configurée à 0,1. Depuis le repos,
`0,15 / (1 - 0,6)` borne le pas vertical à 0,375 bloc hors marge
numérique. La fenêtre composée dure 16 ticks client et 17 ticks
Paper dans ce rejeu. Les mesures distinguent la phase neutre et la
fin physique du mouvement après la décélération.

La révocation pendant la descente attend la confirmation du
client puis huit observations consécutives au repos sur trois axes.
L'ordre périmé et l'ordre Ground envoyé en vol laissent le corps
au repos, la caméra stable et le port sans application.

Le rejeu ciblé sous Linux x64 et Xvfb confirme les deux scénarios
de vol, le transport directionnel, l'avance et le freinage natifs
au sol ainsi que le saut avec réception au repos. Les deux
réceptions obstruées, avec et sans vide, sont refusées pour
collision avant toute commande. Dans ces deux scènes, le bloc
obstrue le volume du corps tout en laissant la face supérieure
de l'appui exposée. Chaque refus est observé sur 24 ticks client
et serveur. Les contrats Java passent hors serveur sur Windows
et Linux x64. Les 13 tests Python passent sous Linux. Le rejeu
utilise les ressources déjà présentes, vérifie 69 JARs et laisse
16,55 Mo dans le cache du banc.

Ce lot calibre le contrôle Créatif du joueur connecté. La primitive
Volume du noyau et sa validation dans un trajet avec obstacles
restent des étapes distinctes.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="minecraft-connected-native-flight"></a>

### Trajectoire de vol admise du joueur connecté — T100

Le banc Paper déclare au noyau les poses et vitesses du vol
Créatif épinglé, depuis le repos, sans sprint et à lacet fixe.
La trace enchaîne 16 ticks d'avance et montée, puis 80 ticks au
neutre. La dérive horizontale après relâchement ajoute 4,255797
blocs. Le noyau prépare une séquence échantillonnée sans maillage
ni support. Paper capture les blocs pleins sous quota et valide
le balayage de la hitbox gonflée par l'incertitude à chaque tick.
Une fenêtre Fabric porte le segment actif et le neutre sous la
même séquence. La vitesse retenue et le pas client sont vérifiés
au tick exact. Paper est apparié de manière monotone à un point
de la trace, avec au plus deux ticks de retard configurés et la
même marge spatiale. La libération du port et huit ticks Paper
au repos précèdent le reçu final.

Sous Linux x64 avec Xvfb, le trajet atteint +8,679318 blocs en
X et +5,994333 en Y après 96 applications. Les résidus de position
appariée et de vitesse sont nuls dans ce rejeu, avec un appariement
retardé et 856 crédits de travail natif. Un obstacle sur la dérive
donne `COLLISION` avant tout ordre. Une capture tronquée donne
`MISSING_DATA` dans les mêmes conditions. Le banc vérifie la
stabilité des poses, de la caméra et des entrées dans les deux refus.

Quand la dernière application est supprimée, le banc compare
95 ticks, reçoit la libération et observe huit ticks au repos.
Le noyau conserve la séquence 2 en attente avec autorité inconnue,
sans arrivée ni commande suivante. Le plan refuse sa fermeture
dans cet état.

Le contrat hors serveur passe sur Windows et Linux x64. Un bloc
dans l'enveloppe globale mais hors des balayages laisse passer
la trace. Un grant insuffisant reste distinct d'une collision.
Le même rejeu Linux confirme les fenêtres de calibration, la
révocation en mouvement, le refus d'un ordre périmé et le refus
du mauvais mode, avec les ressources locales déjà vérifiées.
Ce parcours qualifie une commande déclarée dans le monde contrôlé
du banc. La recherche d'un détour exécutable avec les entrées du
joueur et les transitions entre vol et sol restent à raccorder.
[Mojang, commandes de vol](https://www.minecraft.net/article/minecraft-controls) ·
[Paper, réception du tick client](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[LaValle, contraintes différentielles](https://lavalle.pl/planning/ch14.pdf).

<a id="sampled-search-binding"></a>

### Recherche échantillonnée depuis C et Java — T102

`rgnOpenSampledSearch` accepte les états canoniques, les plages
d'arêtes sortantes et les traces du format échantillonné existant.
Java expose le même contrat par `MovementPreparation.open` et
`SampledSearchRequest`. Les indices identifient les états et les
arêtes sous la révision de la requête. Les phases préparées
exposent les révisions des modèles retenus avant le transfert
au même propriétaire d'exécution.

Pour V états, E arêtes, M modèles et S ticks, la construction
coûte O(V+E+M+S). Le plan retient les tableaux d'états, d'arêtes
et de références de modèles sous le quota de source. Les modèles
possèdent leurs traces sous leurs propres plafonds. Le quota
d'entrée inclut aussi les tableaux C empruntés et la conversion.
La recherche lit un état ou une action en O(1) et énumère une
plage en O(degré sortant), avec une charge par arête. Elle
partage les traces déjà décodées avec les phases préparées.
Le callback de validation reste dans l'arène de vie du plan.

Les contrats C choisissent le détour de trois phases autour de
l'arête directe obstruée et règlent l'arrivée avec les reçus
natifs. Ils distinguent une topologie invalide, un état
incohérent, une couverture manquante et des quotas insuffisants.
Le contrat Java vide les listes après l'ouverture et retrouve
les mêmes modèles, jonctions et reçus. Les trois cas C, la
régression Ground et le contrat Java avec jextract local passent
sous Windows et Linux x64. L'hôte Paper doit encore fournir les
traces et le validateur de son détour réel.
[Pivtoraiko, Knepper et Kelly, continuité des primitives](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf) ·
[Boost.Graph, plages d'arêtes contiguës](https://www.boost.org/doc/libs/1_61_0/libs/graph/doc/compressed_sparse_row.html) ·
[Java 25, limites des segments natifs](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemorySegment.html).

<a id="minecraft-connected-flight-route"></a>

### Détour recherché du joueur connecté — T103

Le banc Paper soumet au solveur commun quatre actions de vol
Créatif à lacet fixe. Le trajet direct et le détour partagent
le même état final. Chaque action inclut sa dérive jusqu'au
repos. Le validateur choisit la trace par révision de modèle
et contrôle ses balayages sur une capture unique. Le coût
des arêtes est la durée déclarée en ticks.

Dans l'arène libre, le solveur choisit une seule phase. Le
mur bas invalide cette arête et le solveur choisit la montée,
l'avance au-dessus du mur puis la descente. Les jonctions
requièrent la position Paper exacte à la fin de la fenêtre,
puis une fenêtre neutre règle la transition sous la même
autorité. Seule l'avance finale libère le port.

| Scène sous Linux x64 et Xvfb | Phases | Ticks client de mouvement | Avance | Montée maximale | Travail natif |
| --- | ---: | ---: | ---: | ---: | ---: |
| Libre | 1 | 96 | 8,679318 | 0 | 2 522 |
| Mur bas | 3 | 288 | 8,679318 | 5,994333 | 5 754 |

Dans les deux cas, l'altitude finale est celle du départ.
La position et la vitesse appariées concordent avec la
trace dans le rejeu, avec une observation Paper retardée.
La libération du port et huit ticks au repos précèdent
l'arrivée native.

Le mur haut donne `NO_PATH`. La capture tronquée donne
`MISSING_DATA`. Les deux refus précèdent l'envoi d'une commande
et laissent la pose, la caméra et les entrées stables pendant
au moins huit ticks observés de chaque côté.

La perte du dernier reçu du détour laisse 287 applications
confirmées. Malgré la libération du port et huit ticks au
repos, la séquence 6 reste en attente avec autorité inconnue.
Le noyau ne publie aucune arrivée ni commande suivante et
le plan refuse sa fermeture dans cet état. Les contrats hors
serveur passent sous Windows et Linux x64. Dans le même rejeu
Linux, la commande de vol à une phase T100 conserve ses 96
applications, son arrivée observée et ses 856 crédits de travail.
[Mojang, commandes du joueur](https://www.minecraft.net/article/minecraft-controls) ·
[Paper, réception de fin de tick](https://jd.papermc.io/paper/26.1.2/io/papermc/paper/event/packet/ClientTickEndEvent.html) ·
[Pivtoraiko, Knepper et Kelly, continuité des primitives](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf).

<a id="minecraft-partial-volume"></a>

### Formes partielles de blocs en Volume Paper — T104

Le banc Paper conserve les boîtes de collision dans le repère
local de leur cellule. Les cellules pleines et vides gardent
le tableau compact. Les dalles et escaliers secs stockent leurs
composantes sous un quota de boîtes séparé. Une boîte qui quitte
sa cellule est refusée. Le contrôle de fraîcheur relit la forme
partielle, y compris lorsque le matériau reste le même.

Le balayage vérifie les composantes plutôt qu'une enveloppe
unique. Chaque cellule et chaque composante inspectée coûtent
un crédit. Une intersection fermée est un contact. Le contrôle
de contact autorisé ignore le seul toucher d'une face. Si
aucune composante ne contient le clip mais que l'une l'intersecte,
la cellule reste classée mixte.

Les contrats hors serveur passent sous Windows et Linux x64.
Ils distinguent le dégagement, l'intersection, la couverture
manquante, le changement de forme, la forme hors cellule et
les quotas de cellules et de composantes. Le rejeu Paper/Fabric
sous Linux vérifie sur deux blocs translatés une dalle basse de
hauteur 0,5 et un escalier à plusieurs composantes. Le passage
au-dessus de la dalle parcourt 8,679318 blocs sans changer
d'altitude, en 96 applications et 859 crédits natifs, puis
confirme la libération et huit ticks au repos.

Placée dans le volume balayé, la même dalle produit
`COLLISION` avant toute commande. Le banc confirme la pose,
la caméra et les entrées inchangées sur huit ticks serveur
et dix-huit ticks client dans ce rejeu.

Le même rejeu Linux conserve le détour en trois phases et le
vol en une phase sur blocs pleins. Le banc Volume Windows
confirme le déplacement sur les trois axes, le contact,
le repos, le détour, les refus de route, de couverture et
de quota, puis l'arrêt observé.
[Paper, VoxelShape](https://jd.papermc.io/paper/26.1.2/org/bukkit/util/VoxelShape.html) ·
[Ericson, intersection et balayage d'AABB](https://realtimecollisiondetection.net/books/rtcd/toc/index.html) ·
[Box2D, requêtes de collision](https://box2d.org/documentation/md_collision.html).

<a id="minecraft-partial-ground"></a>

### Appuis et pas partiels Ground — T105

La capture attribue des identifiants aux composantes de dalle
et d'escalier après les labels des blocs pleins. Le résolveur
utilise la hauteur de la face et le recouvrement réel de
l'empreinte. Deux appuis indépendants à la même hauteur sont
refusés comme ambigus. La voie de sol plat conserve ses
labels, ses triangles et sa validation.

Le contrat hors serveur prépare un pas déclaré d'un tick avec
une levée de 0,5 bloc, suivie du balayage le long de X à Z fixe et de
l'appui terminal. Le noyau règle les reçus du début et de
l'avance sur les observations synthétiques du banc. Un plafond
intersectant le corps, une montée au-delà du paramètre de pas,
une capture trop courte ou deux appuis indépendants empêchent
l'admission. Le test observe aussi deux hauteurs distinctes
sur les composantes d'un escalier.

Le bytecode Paper épinglé relie `maxUpStep` à l'attribut
`STEP_HEIGHT` du corps à pied. Le contrat utilise 0,6 et
0,49 comme plafonds de test.
Les contrats ciblés passent sous Windows et Linux x64. Le
serveur Paper Windows rejoue les six scénarios Ground sur blocs
pleins, dont la fermeture et la reprise.
La preuve échantillonnée accepte une impulsion suivie d'une
décélération monotone sur le même nouvel appui. Le test hors
serveur vérifie aussi le refus d'un changement d'appui en cours
de freinage ou d'une vitesse terminale non nulle.

Le scénario connecté `step-slab` sous Linux x64 (Paper et
Fabric 26.1.2) lit une hauteur de marche effective de
0,6000000238418579 bloc. Une pression avant franchit une dalle
de 0,5 bloc. Les entrées neutres suivantes gardent le nouvel
appui. Les 24 applications sont corroborées, dont une pose Paper
appariée avec un tick de retard. Comme pour le
[vol connecté](#minecraft-connected-native-flight), le banc
associe seulement des poses déjà appliquées dans une fenêtre
monotone de deux ticks. Le support doit correspondre et les
diagnostics client restent vérifiés au tick exact.
L'autorité native confirme
l'arrivée après la libération du port et 24 ticks Paper au repos,
pour 480 crédits de travail. Ce cas qualifie une dalle sèche
sur une surface uniforme, avec une trajectoire alignée sur X.
Le saut connecté `jump-native` rejoue 48 applications
avec la même gestion d'autorité, sans écart de pose appariée
ni de vitesse diagnostiquée.

Le scénario `step-stair` monte aussi de 0,5 bloc sur la marche
basse d'un escalier droit. L'appui et le freinage sont contrôlés
contre les boîtes capturées. Les 24 applications, une pose Paper
différée et les 24 ticks au repos aboutissent à l'arrivée
observée, en 551 crédits natifs.
`step-ceiling` laisse le départ libre mais bloque la levée
du même corps. Le préparateur renvoie `COLLISION` et le joueur
reste immobile sur l'appui de départ durant les 24 ticks
clients et les 24 ticks serveur contrôlés, sans ordre envoyé.
`step-limited` abaisse l'attribut du joueur à 0,49 bloc sur
la dalle. Le préparateur renvoie `REFUSED` avant le premier
ordre, avec le même contrôle de 24 ticks de chaque côté.
Hors serveur, un changement du plafond ou de la forme de
l'appui invalide la capture. Une boîte englobante de l'escalier
effacerait la marche basse. Les deux formes conservent leurs
composantes et le validateur vérifie l'intégralité du balayage.
[Paper, VoxelShape](https://jd.papermc.io/paper/26.1.2/org/bukkit/util/VoxelShape.html) ·
[Paper, formes d'escalier](https://jd.papermc.io/paper/26.1.2/org/bukkit/block/data/type/Stairs.html) ·
[Recast, hauteur de marche et dégagement](https://recastnav.com/structrcConfig.html) ·
[PhysX, marche et contacts du contrôleur](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/CharacterControllers.html).

<a id="minecraft-player-mode-boundaries"></a>

### Jonctions du joueur connecté — T106

Le scénario `mode-round-trip` prépare le droit de voler en
Créatif sur l'appui de départ. Le port presse deux fois la
touche de saut, puis transmet la progression et la descente.
Le client vanilla fait les bascules de mode. Paper compare la
capacité, le mode, la pose et l'appui indépendamment. La
descente vise un tick de contact calculé à partir de l'altitude
prévue au repos et du modèle vertical épinglé. L'enveloppe contrôlée
du corps debout contient aussi la pose accroupie à la réception.

Les canaux `player_order_v6` et `player_applied_v6` distinguent
le mode d'application de l'entrée et celui attendu ou observé
à la fin du tick. L'ordre fixe le tick de bascule. Le neutre
qui stabilise la montée ou la réception suit dans la même
fenêtre. Une bascule prématurée ou absente est refusée.
Les formats gardent leur largeur et les ordres ordinaires
gardent un mode constant.

Le banc prépare trois phases échantillonnées avant le premier
ordre. Chaque phase borne le balayage du corps contre la même
capture. Le banc plafonne l'entrée à 96 Kio et chaque trace
à 16 Kio. Les deux jonctions au repos sont réglées par la même
autorité native. Paper peut être rapproché d'une pose déjà
appliquée avec au plus deux ticks de retard, sur le même mode
et le même appui. Les diagnostics client sont comparés au tick
exact.

Sous Linux x64, le joueur quitte son appui et bascule en vol
au quatrième tick, à 1,316109 bloc au-dessus du départ.
Il parcourt 2,144835 blocs horizontalement et repasse en mode
sol au septième tick de descente. Paper confirme le contact,
la libération du port et 24 ticks au repos. Le test utilise
un sol plat sec et un joueur Creative. Le trajet s'effectue
par les entrées vanilla, sans téléportation ni impulsion
externe après connexion. L'arrivée native utilise 502 crédits
de travail sur le rejeu.

`mode-ceiling` refuse le balayage avant admission avec
`COLLISION`. `mode-no-capability` refuse avant préparation
si le joueur n'a pas le droit de voler. Les deux cas
gardent le joueur neutre et immobile sur l'appui de départ
pendant 24 ticks observés côté client et côté serveur.
`mode-lost` supprime le dernier diagnostic client après
engagement. Paper constate la libération et 24 ticks au
repos sur l'appui final. L'autorité de la commande 6 reste
inconnue. Elle ne publie aucune arrivée, refuse une nouvelle
commande et empêche la fermeture du plan.
Les rejeux connectés `step-slab`, `jump-native` et
`flight-native` passent avec les mêmes canaux. Le contrat
hors serveur prépare et exécute les trois phases et rejette
le plafond, une bascule anticipée et une bascule absente.
[Mojang, commandes Creative](https://www.minecraft.net/en-us/article/minecraft-controls) ·
[Paper, poses du corps](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Pose.html) ·
[Fabric, réseau 26.1.2](https://docs.fabricmc.net/26.1.2/develop/networking).

<a id="minecraft-player-body-profiles"></a>

### Gabarits du joueur connecté — T107

Les scénarios Paper/Fabric utilisent un plafond à deux blocs
et une dalle basse de 0,5 bloc. Le sol et le plafond en pierre
gardent la capture stable durant l'armement. Le banc fixe
l'attribut SCALE, attend deux marqueurs client et lit la boîte
effectivement appliquée par Paper. La capacité STEP_HEIGHT
reste un attribut séparé. Une boîte calculée depuis l'échelle
ne remplacerait pas la boîte observée ni les contrôles de
pose, d'appui et de fraîcheur du terrain.

Sur le rejeu `step-profile-low`, SCALE à 0,75 donne une
boîte de 0,45 bloc de large et 1,35 bloc de haut. Le joueur
franchit la dalle sous le plafond et Paper confirme le repos
après libération du port. Les 24 applications et les 24 ticks
au repos donnent une arrivée native en 385 crédits de travail.
`step-profile-tall` observe une boîte de 0,60 sur 1,80 bloc.
Sous le même plafond, le préparateur renvoie `COLLISION`.
Le joueur reste sur son appui de départ, sans ordre publié,
pendant les 24 ticks client et les 24 ticks serveur contrôlés.

`step-profile-changed` prépare le petit profil puis passe à
SCALE 0,875. Paper observe 0,525 bloc de large et 1,575 bloc
de haut. La boîte sort de l'enveloppe préparée, alors que la
pose et le terrain restent valides. Le banc ferme le plan
avant `BEGIN` et vérifie 24 ticks client et 29 ticks serveur
sans mouvement sur le même appui.
Les contrats hors serveur passent sur Windows et Linux x64.
Le rejeu `step-slab` passe aussi sur le joueur connecté.

Ce lot termine la qualification du banc Minecraft de référence
avec les [parcours Ground](#minecraft-ground-server),
[Volume](#minecraft-volume-server) et [mixtes](#minecraft-mixed-server),
les [modes du joueur](#minecraft-player-mode-boundaries) et les
deux gabarits. Paper et Fabric sont épinglés en 26.1.2. Les
captures partielles du corpus portent sur les dalles et les
escaliers secs dans leurs cellules. Les fluides, les formes hors
cellule et les changements incompatibles pendant un mouvement
restent hors de ce corpus.
[Paper, attribut SCALE](https://jd.papermc.io/paper/26.1.2/org/bukkit/attribute/Attribute.html#SCALE) ·
[Recast, hauteur du corps](https://recastnav.com/structrcConfig.html#walkableHeight) ·
[PhysX, changement de volume](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/CharacterControllers.html#volume-update).

## Préparation Volume depuis C

`rgnVolumePlan` ajoute un descripteur et des callbacks à l'ABI v1.
La classification des AABB fermées est locale et empruntée pendant la
construction. L'hôte distingue régions libres, bloquées, mixtes et
incertaines. Le plan possède l'arbre clairsemé résultant et retient le
validateur physique. Les ancres, les variantes et les phases restent
locales avec leurs vitesses et états hôtes exacts. L'origine situe le
domaine pour les conversions de l'hôte.

Le builder, les stratégies et le propriétaire du plan sont ceux de
Ground. Les quotas de conversion, d'arbre, de source et de recherche
sont explicites. Chaque choix déclare son accélération de contrôle.
Le modèle déclaratif exporté conserve l'état opaque de l'hôte ;
il refuse une transition qui le modifierait.
[Museth, volumes hiérarchiques](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf) ·
[LaValle, contraintes différentielles](https://lavalle.pl/planning/ch14.pdf) ·
[OpenJDK, callbacks C générés](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md)

Les contrats C Ground et Volume passent sous Windows et Linux x64.
Le banc Volume couvre le trajet direct et le détour, les états exacts,
la couverture inconnue, les révisions, les quotas et les callbacks
invalides. L'avancement ne rappelle pas le classificateur et la
destruction n'appelle aucun callback.

<a id="java-volume-preparation"></a>

## Préparation Volume depuis Java

`VolumePlanner.open` transmet la requête et les callbacks à
`rgnVolumePlan` avec les layouts générés pour la plateforme.
`VolumeHost` reçoit des valeurs locales copiées et le crédit disponible.
Le classificateur et les buffers d'entrée vivent dans l'arène
d'ouverture ; le validateur reste dans l'arène confinée du plan.
Le propriétaire Java existant (`GroundPlanner.Plan`) gère l'avancement,
l'inspection et la fermeture pour les deux providers.
Le nom historique des types de données partagés préserve les
consommateurs Ground.
[OpenJDK, upcalls jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) ·
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[Microsoft, ABI des records x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention)

L'entrée Java vérifie le volume des tableaux avant leur allocation.
Le contrat C borne séparément ses conversions et le noyau borne ses
propres allocations. Les exceptions d'hôte sont ramenées au consommateur
Java avec leur cause et le statut natif. Le classificateur n'est plus
appelé après l'ouverture. La validation physique reste un engagement de
l'hôte sous la révision indiquée.

T66 est qualifiée sur Windows et Linux x64 avec jextract 25.
Les contrats C et le JAR Java 25 donnent les mêmes rapports sur
les deux plateformes. Le direct utilise une phase, un coût et une
durée de 2, et 130 crédits. Le détour utilise 11 phases, un coût et
une durée de 22, et 107 362 crédits. Les ancres locales et les états
de jonction sont vérifiés avec une origine non nulle.
Les bancs vérifient la couverture indisponible, les quotas et la
révision périmée. Le banc Java vérifie également les exceptions
d'hôte, l'accès depuis un autre thread et le refus après fermeture.
Les régressions Ground C et Java passent, y compris l'exécution
Ground et les séquences déclarées. Cette qualification Volume
couvre la préparation et l'inspection du plan.

<a id="java-volume-execution"></a>

## Exécution Volume observée depuis C et Java

T67 admet le détour Volume dans l'autorité existante. Les commandes
et références utilisent le repère local du plan. Le banc possède
son propre état et intègre les accélérations sur trois axes avant de
soumettre une observation. Il vérifie chaque jonction et réutilise
le validateur de corps, avec le classificateur déjà libéré.
Le rapport final contient l'observation de l'hôte après libération
du mouvement. Le pilote de test Java est commun à Ground et Volume.
[LaValle, retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Birrell et Nelson, identifiants d'effets et résultats incertains](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

Les bancs C et Java donnent 11 phases, 10 jonctions et 187 effets
pour le détour sur Windows et Linux x64. Un reçu différé ou inconnu
conserve l'identifiant et empêche la fermeture. Une autre clé
est ignorée. Le bon reçu permet de reprendre l'interruption,
avec freinage observé et libération sous une révision plus récente.
Une révision périmée avant engagement refuse la commande. Les
prélèvements à zéro ou un crédit refusent la paire incomplète.
Les contrats Ground et Volume passent sur les deux plateformes.
Cette qualification couvre un hôte de test déterministe. La
physique des hôtes réels et la sécurité de leur freinage restent
à qualifier avec leurs propres géométries et commandes.

<a id="java-local-package"></a>

## Paquet local du binding Java x64

Le paquet de développement T68 se construit explicitement avec
le jextract 25 local. Il contient le JAR propre à la plateforme,
la bibliothèque native sans symboles de débogage, le mode
d'emploi et les notices. Le consommateur ajoute le JAR à son
classpath, autorise l'accès natif et fournit le chemin de la
bibliothèque à `GroundPlanner.load` ou `VolumePlanner.load`.

```text
./gradlew --offline :rgn-java-bindings:packageBinding "-Prgn.jextract=<chemin-absolu>"
./gradlew --offline :rgn-java-bindings:testBindingPackage "-Prgn.jextract=<chemin-absolu>"
./gradlew --offline :rgn-java-bindings:cleanBindingPackage
```

La sortie est `build/gradle/products/rgn-java-bindings/package/<plateforme>-x64`.
`READY` marque la fin de l'installation du couple JAR/bibliothèque.
Une nouvelle installation retire d'abord ce marqueur. CMake installe
les fichiers natifs et Gradle copie le JAR au même emplacement fixe.
Le build natif garde ses symboles et le runtime Java ne crée aucun
fichier. Le clean cible le paquet de la plateforme courante et
refuse les redirections des répertoires possédés.
[Gradle, gestion des fichiers](https://docs.gradle.org/current/userguide/working_with_files.html) ·
[CMake, installation](https://cmake.org/cmake/help/latest/command/install.html) ·
[Oracle, chargement explicite](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/System.html#load(java.lang.String))

Sous Windows, GNU/MinGW 13.1 lie libgcc, libstdc++ et winpthreads
dans la DLL. Les seuls imports observés sont `KERNEL32.dll` et
`msvcrt.dll`. Le paquet inclut les notices de la toolchain.
Si celle-ci les fournit ailleurs que dans `../licenses` depuis
son répertoire `bin`, régler `RGN_JAVA_MINGW_NOTICES` dans son
cache CMake. Sous Linux, l'ELF qualifié sur Ubuntu 24.04 x64 exige
les symboles `GLIBC_2.35`, `GLIBCXX_3.4.29`, `CXXABI_1.3.9`
et `GCC_3.4`. Les versions exactes se lisent avec
`readelf --version-info` sur chaque nouveau binaire. Les paquets
conservent la licence RGN et la licence/provenance de Recast.
[GCC, liaison statique des runtimes](https://gcc.gnu.org/onlinedocs/gcc/Link-Options.html) ·
[FSF, exception GCC](https://www.gnu.org/licenses/gcc-exception-3.1.html) ·
[Microsoft, recherche des DLL](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order) ·
[GNU Binutils, readelf](https://sourceware.org/binutils/docs/binutils/readelf.html)

Le paquet pèse environ 2,13 Mo sous Windows et 2,17 Mo sous Linux
avec les sorties Debug installées sans symboles. Le consommateur
de test vérifie l'origine du JAR et rejoue Ground et Volume
avec le chemin de bibliothèque installé. Le processus Windows
reçoit un `PATH` limité à System32 ; Linux tourne sans chemins de
bibliothèques supplémentaires. Les chemins absents, les fichiers
du mauvais type et le binaire de l'autre plateforme sont refusés.
Le nettoyage puis la reconstruction des deux paquets ont été
vérifiés avec les empreintes du build natif et de l'autre paquet.
La qualification porte sur ces outils, ces ABI et ces plateformes.

<a id="c-ground-incremental-planning"></a>

## Réparation Ground incrémentale depuis C

`rgnGroundSession` ouvre la session LPA* native sur une source
canonique Ground fixe. Le handle réutilise l'avance et l'inspection
des phases du transport C. La source, le graphe, la requête, le
snapshot de planification et le monde courant ont leurs révisions
explicites. `rgnGroundSessionPublishWorld` annonce la révision que
le callback courant observe déjà. Le noyau vérifie sa correspondance
avec le snapshot avant d'assembler les phases physiques.

`rgnGroundSessionRepair` emprunte un lot complet d'IDs et
vérifie ses révisions et quotas avant adoption. Le producteur
indique les deux extrémités des arcs affectés ou un sur-ensemble
conservateur borné. Le transport ne cherche pas de correspondance
après remeshing. Le rapport distingue un changement accepté
du statut de sa préparation. Seul un lot adopté remplace
le snapshot et le grant conservés. La conversion des IDs et la
copie native sont bornées par le budget de transfert de la réparation.
[Koenig et al., LPA*](https://idm-lab.org/bib/abstracts/papers/aij04.pdf) ·
[LaValle, retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Oracle, durée de vie des arènes](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

Le banc C passe sur Windows et Linux x64. Il prépare le trajet,
le perd après blocage, puis retrouve les ancres exactes après
réouverture. Il vérifie le refus de la source remplacée, du lot
périmé et des quotas insuffisants avant adoption. Une panne de
callback après adoption conserve la révision engagée et termine
la préparation.

`rgnSessionAdmit` installe l'autorité de la session avec un grant
d'exécution distinct et signale l'adoption. Proposition, reçus,
interruption et références utilisent les mêmes appels C que les
plans statiques. Le rapport d'arrivée provient de l'observation
conservée par l'autorité. Le prélèvement vérifie la révision de
la commande et celle du monde courant.
[LaValle, retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Birrell et Nelson, résultat et identifiant d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

Pendant la réparation, l'ancien grant d'exécution et la commande
en attente restent détenus par la même autorité. La fermeture et
une autre admission sont refusées tant que l'effet est incertain.
Le reçu de la commande appliquée avant la révision permet ensuite
de confirmer l'autorité, de freiner et de constater sa libération.
L'arrivée est vérifiée dans une session distincte. Les contrats C,
les régressions Java Ground/Volume et les cas natifs
`navigation-session-native` et `navigation-session-authority`
passent sur Windows et Linux x64.

<a id="java-ground-session"></a>

## Session Ground révisable depuis Java

`GroundPlanner.openSession` ouvre la même session LPA* que
l'entrée C. Le propriétaire commun conserve le handle, vérifie
le thread et gère les buffers d'exécution. La façade de session
expose les révisions, l'avance, la réparation, l'admission et les
reçus. Le statut de `Repair` décrit l'opération et son rapport
imbriqué décrit l'état du plan après l'appel. Le producteur du lot
conserve la responsabilité des IDs canoniques affectés.

Le sampler initial emprunte l'arène d'appel. Le validateur courant
vit avec le handle ; le snapshot courant a sa propre arène.
Un refus libère l'arène de tentative. Une adoption remplace le
snapshot et libère l'ancienne arène après le retour natif. Le bit
d'adoption est lu avant de décoder le résultat. Un échec terminal
de l'épisode garde donc le snapshot adopté. La fermeture libère les
callbacks après destruction native et respecte les effets incertains.
[OpenJDK, upcalls générés](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) ·
[Oracle, durée de vie des arènes](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[Koenig et al., réparation du graphe](https://idm-lab.org/bib/abstracts/papers/aij04.pdf)

T70 passe sur Windows et Linux x64 depuis le JAR de build et le
paquet local. Le banc compare au contrat C les ancres après
réouverture, les refus de quota et de révision, et le redémarrage
exigé si la source change. Il vérifie la fermeture de l'ancienne
arène après adoption, la conservation du snapshot après erreur,
le thread propriétaire, l'arrivée observée et le freinage avec
réconciliation d'un reçu. Les contrats C et les régressions
Java Ground et Volume passent sur les deux plateformes.

<a id="volume-revisable-session"></a>

## Session Volume révisable depuis C et Java

`rgnVolumeSession` et `VolumePlanner.openSession` ouvrent la session
LPA* sur le provider Volume. Les ancres, variantes et phases restent
locales. Le classificateur est emprunté pendant la construction
de l'arbre. Les validateurs du snapshot et du monde courant ont
des durées de vie distinctes, comme pour Ground.

`rgnSessionRepair`, `rgnSessionPublishWorld` et les appels
d'exécution servent aux deux providers. Le propriétaire Java
`NavigationSession` conserve le handle et l'arène du snapshot.
Les types de rapport historiques de Ground servent aussi à Volume
pour la compatibilité. Un lot répare les passages sur l'arbre
canonique fixe. Une source remplacée demande un redémarrage
explicite, car ses IDs pourraient désigner d'autres états.
[Museth, topologies clairsemées](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf) ·
[Koenig et al., réparation des coûts](https://idm-lab.org/bib/abstracts/papers/aij04.pdf) ·
[Oracle, arènes de callbacks](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

T71 passe en C et depuis le paquet Java sur Windows et Linux x64.
Le banc fixe deux ancres locales avec vitesse et état hôte et
une variante de cellule. Le blocage rend le trajet indisponible,
puis la réouverture restitue les ancres exactes. Les refus de
quota, révision et remplacement de source gardent l'ancien épisode.
Le classificateur ne revient pas après construction et la
réparation conserve la commande et le grant en attente. Les
reçus et l'arrêt observé permettent de fermer la session.
Les régressions Ground et Volume statiques et la session Ground
passent sur les deux plateformes.

<a id="binding-incremental-strategies"></a>

## Stratégies incrémentales et départ canonique dans les bindings

Les ouvertures de session C sélectionnent LPA*, D* Lite ou D*
via leur catalogue incrémental. Les surcharges de
`GroundPlanner.openSession` et `VolumePlanner.openSession`
acceptent la même sélection avec `IncrementalStrategy`.
Les signatures Java historiques sélectionnent LPA*.

`rgnSessionCopyPath` et `NavigationSession.copyPath` exposent
les IDs canoniques et les révisions de source, graphe et requête.
La copie utilise le grant courant et une limite de transfert.
Si le buffer est court, le rapport donne la taille requise et
le tableau reste intact. `rgnSessionReanchor` et
`NavigationSession.reanchor` prennent cette provenance, un
ID canonique et un grant pour la nouvelle requête. D* Lite et
D* résolvent l'état complet dans le noyau. LPA* exige un
redémarrage pour un changement de départ. L'admission vérifie
encore le corps observé.
[Koenig et Likhachev, D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) ·
[Stentz, D* original](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/stentz_anthony__tony__1994_1/stentz_anthony__tony__1994_1.pdf) ·
[LaValle, retour d'état](https://lavalle.pl/planning/ch8.pdf)

T72 passe en C et depuis le paquet Java sur Windows et Linux x64.
Les trois stratégies réparent le blocage et la réouverture sur
les deux providers et préservent les reçus. Les valeurs C inconnues
sont refusées avant les callbacks. Ground réancre D* Lite et D*
sur l'arrivée déjà observée et confirme le nouveau trajet vide.
Volume réancre sur la variante canonique d'une cellule et vérifie
la position, la vitesse et l'état hôte. La première commande
est refusée si l'observation ne correspond pas à ce départ.
Les tests couvrent aussi la provenance périmée, l'ID absent, la
limite de transfert et le grant insuffisant.

<a id="binding-observed-stop-resumption"></a>

## Reprise après un arrêt observé dans les bindings

T73 ajoute `rgnSessionCopyPathSteps` et `NavigationSession.copyPathSteps`.
Chaque état porte l'identité de son action entrante, absente à la racine,
avec les mêmes révisions de source, graphe et requête que la copie d'IDs.
Les deux formes partagent la copie du noyau et son grant. La limite de
transfert Java couvre les octets du tableau natif et son espace temporaire.
Les objets Java restitués appartiennent au tableau de l'appelant.

`rgnSessionReanchorFromStop` et `NavigationSession.reanchorFromStop`
transmettent la provenance, la nouvelle requête, l'observation complète et
une action incidente facultative. Le noyau vérifie l'identité du reçu,
la libération du corps et la compatibilité du raccord. Un arrêt exact
reprend sans préfixe. Ailleurs, une action doit produire un connecteur
physiquement validé avant d'atteindre le départ canonique. Le connecteur
apparaît comme première phase. La nouvelle exécution demande une
admission et un grant explicites.
[LaValle, retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Pivtoraiko, Knepper et Kelly, continuité des états](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Birrell et Nelson, identité et résultat d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf)

Windows et Linux x64 passent les contrats C Ground/Volume et les contrats
Java Ground/Volume depuis le paquet installé. Le banc Volume vérifie le
buffer court, les deux formes de reprise, le refus après un reçu inconnu
ou avec une observation ancienne, une action incompatible ou un grant
insuffisant. L'hôte intègre les commandes reprises et confirme la jonction
et l'arrivée. Le corpus de reprise du noyau couvre aussi le rafraîchissement
de l'observation d'arrêt. La validation sur un hôte de jeu reste ouverte.

<a id="binding-atomic-repair-departure"></a>

## Réparation et départ canonique dans une même opération

T74 ajoute `rgnSessionRepairFrom` et la surcharge
`NavigationSession.repair(change, initial, ids, validator)`. La session
résout le nouvel état complet dans la source identifiée par le lot et
adopte le graphe, le départ et la requête dans le même épisode. Les deux
formes de réparation partagent la validation du lot, le grant de travail,
le rapport et l'adoption du callback. La forme sans départ conserve
le départ courant, y compris celui adopté par une réparation précédente.
L'état du monde en exécution est publié séparément. Un reçu en attente
reste attaché à l'autorité existante.
[Koenig et Likhachev, D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) ·
[Stentz, D*](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/stentz_anthony__tony__1994_1/stentz_anthony__tony__1994_1.pdf) ·
[Herlihy et Wing, effet observable d'une opération](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf)

Le corpus Volume C et Java répare une fermeture pendant une commande
en attente puis rouvre le passage avec le départ physique complet adopté
par D* Lite ou D*. Il vérifie l'épisode unique, la provenance du chemin,
l'arrêt de l'ancienne autorité, le refus d'une observation qui ne
correspond pas au départ et l'engagement sur une observation exacte.
Les refus pour lot périmé, départ absent, grant insuffisant ou départ
mobile avec LPA* laissent l'épisode et le snapshot précédents en place.
Les compteurs vérifient que les validateurs refusés ou retirés ne sont
plus consultés.

Les deux contrats C, les contrats Java Ground/Volume, le paquet installé
et sept cas natifs de départ, ressources et autorité passent sur Windows
et Linux x64. Le [banc Paper T75](#minecraft-ground-terrain-repair)
exerce ensuite la réparation à départ fixe sur un changement de terrain.

<a id="mixed-navigation-binding"></a>

## Trajet sol–vol–sol depuis C et Java — T90

`rgnMixedPlan` et `MixedPlanner.open` raccordent le maillage Ground et le
volume sparse par deux ports dirigés décrits par l'hôte. Chaque port
déclare son état sur support, son état Volume local et son modèle de
transfert avec durée. Les phases gardent le modèle et l'identité du corps
pendant toute l'exécution. Le handle, le protocole de reçus et l'autorité
sont les mêmes que pour les trajets statiques Ground et Volume.

Le transport reprend les réglages communs de Ground et les limites de
construction et de source propres au Volume. Le travail est cumulatif.
Le transport prévalide les octets et les choix des deux providers, ports
compris, avant d'interroger l'hôte. Le classificateur Volume reçoit une
boîte locale. Les phases et leurs enveloppes arrivent au validateur dans
le repère du monde. Le validateur certifie le balayage du corps et les
contacts. Le graphe joint possède les deux sources et ses liens. Le
classificateur et le sampler Java vivent dans l'arène d'ouverture. Le
validateur reste dans l'arène confinée du plan jusqu'à sa fermeture.

Deux plans séparés auraient imposé une jonction gérée par l'hôte sans la
même preuve physique ni le même propriétaire. Une copie du planificateur
en Java aurait également doublé les contrôles. L'ajout de l'entrée mixte
conserve le layout des entrées Ground et Volume existantes. La recherche
peut retenir un trajet au sol si celui-ci est accessible et préférable.
T90 qualifie la translation à axes communs et [T94](#rotated-mixed-binding)
étend le contrat aux repères tournés. La réparation et l'admission
groupée des trajets mixtes restent à qualifier dans les bindings.
[OpenJDK jextract](https://raw.githubusercontent.com/openjdk/jextract/master/README.md) ·
[Java 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[Microsoft x64 ABI](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[System V AMD64 ABI](https://gitlab.com/x86-psABIs/x86-64-ABI)

Les contrats C et Java exercent cinq catégories sur Windows et Linux x64.

1. Deux plateformes séparées et un Volume translaté donnent les mêmes cinq
   phases, dix unités de temps et dix unités de coût dans les deux transports.
2. L'hôte intègre les références, observe les quatre jonctions et confirme
   l'arrivée sur le second support sous le même grant.
3. Un reçu inconnu en vol garde l'autorité et suspend l'arrêt jusqu'au
   règlement. Aucun effet n'est renvoyé pendant l'attente. L'observation de
   freinage libère le corps sans publier d'arrivée.
4. Port incohérent, transfert bloqué et révision périmée donnent des refus
   explicites. Le contrat C refuse un classificateur absent. Le contrat Java
   propage la cause d'une exception de classification.
5. Les plafonds d'octets, de choix et de travail refusent avant les callbacks.
   Les requêtes de construction cessent à l'ouverture, tandis que le
   validateur reste utilisable à la recherche et à l'exécution.

Les trois contrats C et les quatre contrats Java ciblés passent sur les deux
plateformes. Deux générations jextract 25 donnent les mêmes fichiers Java
sur chaque plateforme. clang-format 22.1.8 est conforme. L'audit clang-tidy
Linux couvre les dix unités de compilation du transport et des contrats,
ainsi que leurs en-têtes, sans diagnostic. Les autres produits sont hors de
cet audit ciblé. [Portée et commandes](../tools/test/DEVELOPMENT.md).

<a id="rotated-mixed-binding"></a>

## Repère Volume tourné dans les bindings mixtes — T94

`rgnMixedPlanInFrame` et la surcharge `MixedPlanner.open` avec `Frame`
ajoutent un quaternion scalaire d'abord et deux bornes d'aller-retour.
Le quaternion fini non nul est converti une fois par `RigidRotation`.
Le Volume garde son origine et son classificateur local. Le graphe joint
transporte les positions par rotation et translation, et les vitesses
par rotation. Le validateur de phases reçoit les états et enveloppes
dans le repère monde. Les deux ports et l'exécution gardent le même
corps et le même propriétaire natif.

Le descripteur est emprunté pendant l'ouverture et facturé au plafond
d'entrée. La conversion charge le grant partagé. Les erreurs de
position et de vitesse sont vérifiées séparément, par composante, par
la source jointe. Les tolérances d'exécution restent celles de Ground.
L'entrée translatée et la nouvelle entrée passent par le même
assembleur. Un quaternion décrit une rotation propre sans échelle.
Des matrices libres auraient demandé des contrôles additionnels.
Le repère de Volume et l'orientation physique du corps sont distincts.
[NASA NAIF](https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/req/rotation.html) ·
[SciPy Rotation](https://docs.scipy.org/doc/scipy/reference/generated/scipy.spatial.transform.Rotation.from_quat.html) ·
[Eigen QuaternionBase](https://libeigen.gitlab.io/eigen/docs-nightly/classEigen_1_1QuaternionBase.html)

Les bancs C et Java couvrent les trajets translaté, cardinal et non
cardinal, l'arrêt après reçu inconnu, la classification locale et les
refus. Le cas cardinal transforme les vitesses aux ports en `(1, ±1, 0)`.
Le cas non cardinal donne `(0.6, ±1, -0.8)` en repère monde. Les deux
confirment l'arrivée après les cinq phases et quatre jonctions du guide.
Le quaternion nul, la borne invalide et le port incompatible sont
refusés. Un seuil nul sur chaque grandeur fait ressortir séparément
la perte en position et la perte en vitesse. Le descripteur supplémentaire
est couvert par les refus de travail et de mémoire.

Les cinq contrats C, les trois contrats Java ciblés et les 14 régressions
natives du graphe joint passent sur Windows et Linux x64. clang-format
22.1.8 est conforme. L'audit clang-tidy Linux couvre les 15 unités et
les en-têtes du transport sans diagnostic. Les autres produits restent
hors de cet audit ciblé. [Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="group-start-binding"></a>

## Admission synchrone d'un groupe depuis C et Java — T91

`rgnVerifyGroupStart` et `GroupStart.verify` empruntent les commandes
`begin` déjà préparées par leurs autorités natives. Les clés de commande
et les observations complètes sont comparées au snapshot sous la même
révision et à la même date. Les trajectoires conservent les bornes
continues fournies par leurs modèles. Le vérificateur de séparation existant
contrôle chaque paire et les voisins indépendants selon leur enveloppe de
déplacement déclarée. Les listes, l'index temporaire et le balayage sont
bornés par l'appelant. Un seul grant de preuve couvre le travail cumulé.

L'hôte sérialisé compare les clés, le snapshot et les observations dans
sa transaction avant de publier le lot. Pour chaque pas il vérifie que
les commandes couvrent le même intervalle, applique le lot, puis remet
les reçus aux autorités individuelles. Une trajectoire doit respecter
la marge de suivi continue déclarée. L'hôte garantit la complétude de
la région et le déplacement des voisins sur tout l'horizon. Un refus
avant effet se règle par des reçus déclinés avec les observations
courantes. Le règlement d'un résultat inconnu réutilise la clé de
l'effet déjà publié.

Une publication par handle aurait exposé un état de groupe partiel. Des
échantillons discrets auraient omis les collisions entre deux instants.
La tranche couvre des phases statiques de même durée sans impulsion
sur un hôte qui contrôle l'horloge. La revalidation d'un changement de
programme ou un freinage coordonné en cours de phase demandent une
nouvelle preuve. Un balayage incapable de prouver le dégagement ou la
couverture retourne `UNSUPPORTED`.
[Herlihy et Wing](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Gray et Lamport](https://www.microsoft.com/en-us/research/publication/consensus-on-transaction-commit/) ·
[Andreychuk et al.](https://arxiv.org/abs/1901.05506) ·
[Java 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

Les cinq catégories C et Java vérifient la preuve et les arrivées des
deux corps après 16 pas communs, le croisement refusé avant effet,
le voisin indépendant sans vitesse connue, les quotas et l'observation
périmée, puis le reçu de départ inconnu réglé sans second départ.
Les quatre contrats C, cinq contrats Java et 27 régressions natives de
groupe et d'autorité passent sur Windows et Linux x64. clang-format
22.1.8 est conforme. L'audit clang-tidy Linux traite les douze unités du
transport et de ses contrats sans diagnostic. Les autres unités du
dépôt restent hors de cet audit ciblé. [Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="group-stop-binding"></a>

## Freinage coordonné depuis C et Java — T92

`rgnVerifyGroupStop` et `GroupStop.verify` empruntent les engagements
réglés des autorités. Le groupe doit partager une horloge et un monde.
Chaque membre fournit sa dernière clé appliquée, un état final au repos
et un callback synchrone qui borne le point de référence sur les
intervalles fermés demandés. La preuve utilise l'état initial confirmé
par l'autorité. Elle contrôle les corps entre eux et les voisins
indépendants avec le format de snapshot, les quotas et le vérificateur
du départ groupé.
Les bornes doivent inclure les extrémités sur les intervalles concernés.
Une borne manquante, inversée ou incohérente est refusée.

La preuve précède la demande d'arrêt, car la commande en attente ferme
l'accès à l'engagement. L'hôte vérifie la géométrie, les contacts et les
forces des trajectoires réelles. Il compare ensuite le snapshot, les
commandes à la séquence suivante et la frontière exacte, puis publie
ensemble le freinage et le maintien jusqu'à la même échéance. Les
observations au repos libèrent les autorités via leurs reçus individuels.
Le règlement d'un reçu inconnu réutilise la clé de la publication.

Les callbacks Java partagent un seul stub FFM pendant la vérification.
Pour G membres, les références et les indices occupent O(G) en scratch,
avec sélection en O(1) par appel. Le coût des bornes et du balayage est
compté séparément dans le même grant natif. Le banc utilise des traces
de freinage déclarées et un hôte sérialisé. Les arrêts asynchrones et les
branches concurrentes demandent un contrat de preuve distinct.
[Ali et Yakovlev](https://arxiv.org/abs/2302.00776) ·
[Kondo et al.](https://arxiv.org/abs/2303.06222) ·
[Herlihy et Wing](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf)

Les contrats C et Java couvrent cinq catégories. Deux corps mobiles
freinent depuis la même frontière réglée. Un corps déjà au repos garde
son emplacement jusqu'à l'échéance commune. Les observations et clés
périmées, les états finaux en mouvement et les bornes invalides sont
refusés avant publication. Le voisin indépendant, la couverture et le
quota de travail donnent des refus distincts de la réussite. Un reçu
inconnu bloque la libération jusqu'au règlement du même effet.

Les quatre contrats C, cinq contrats Java et 27 régressions natives de
groupe et d'autorité passent sur Windows et Linux x64. clang-format
22.1.8 est conforme. L'audit clang-tidy Linux couvre les 14 unités et les
en-têtes du transport sans diagnostic. Les autres produits sont hors de
cet audit ciblé. [Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="dimensional-ground-binding"></a>

## Navigation 2D et 2,5D depuis C et Java — T93

`rgnGroundPlanChecked` et la surcharge `GroundPlanner.open` avec
`AnchorValidator` permettent à l'hôte de certifier l'état exact du corps
à chaque ancre distincte avant la construction de la source. La requête
et le validateur d'ancre sont empruntés pendant l'ouverture. Le callback
charge le grant de préparation. Le sampler et la validation de phase
gardent leurs rôles respectifs pendant la construction et l'exécution.
Une seule ancre est vérifiée si le départ et le but sont égaux. Une
séquence vide reste possible après une validation réussie.

Le provider Ground conserve les polygones, hauteurs et identités de
support dans le repère demandé. L'hôte spécifie la dimension physique
par son sampler, la validation des états et les bornes balayées. Une
phase artificielle à distance nulle aurait changé le protocole de reçu.
Une projection commune des paliers aurait perdu leur identité. Le banc
emploie des corps rectangulaires à orientation fixe, une rampe affine
et des transformations cardinales. Les orientations continues et la
jonction vers un Volume tourné restent des cas distincts.
[Box2D](https://box2d.org/documentation/md_collision.html) ·
[OMPL SE(2)](https://ompl.kavrakilab.org/classompl_1_1base_1_1SE2StateSpace.html) ·
[Recast](https://recastnav.com/group__recast.html)

Le banc C et Java couvre cinq catégories. Les deux empreintes fixes
passent par les côtés opposés de l'obstacle et atteignent leur cible
en quatre et six unités de temps, reçus compris. Le repère translaté
à verticale −Z conserve le détour bas. Une ancre hors plan est refusée
avant le sampler, y compris à distance nulle, tandis qu'une ancre
valide permet une arrivée observée sans commande. Une trace déclarée
qui quitte le plan et un raccourci qui heurte l'obstacle ont des statuts
distincts. Les deux paliers de même projection restent distincts et une
rampe connectée permet une montée observée. Les refus de capacité, de
quota et d'exception de callback sont vérifiés à la frontière.

Les cinq contrats C, cinq contrats Java et 24 régressions natives
dimensionnelles passent sur Windows et Linux x64. clang-format 22.1.8
est conforme. L'audit clang-tidy Linux couvre les 15 unités et les
en-têtes du transport sans diagnostic. Les autres produits restent
hors de cet audit ciblé. [Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="minecraft-ground-terrain-repair"></a>

## Réparation de terrain Ground sur Paper

T75 expose `rgnSessionCanonicalRange` et
`NavigationSession.canonicalRange()`. La source Ground générée fournit
le nombre exact d'états de sa table avec la révision de source. La lecture
coûte O(1), sans crédit de planification ni copie d'états. Les IDs d'une
plage dense commencent à zéro. Volume et les sources qui ne déclarent
pas ce contrat renvoient une absence explicite.

Le banc Paper conserve les mêmes faces d'appui. Il dresse un mur,
capture les collisions, publie la révision courante et répare avec
les 137 IDs réels. Leur énumération coûte O(N) en temps et octets pour
N états, sous les quotas explicites du petit banc. Le solveur D* Lite
rend le trajet indisponible et refuse l'admission. Le même ArmorStand
reste à son départ pendant un tick entier. Une nouvelle capture après
retrait du mur rétablit le trajet à l'épisode 3. La session transmet
sa façade d'exécution existante à la boucle de ticks, qui confirme la
libération et l'arrivée physique à (10,499473, 80, 8,498376) après
240 ticks. Le travail de planification du dernier épisode vaut 552 608
crédits et le grant d'exécution en consomme 1 466 sur Windows et Linux
x64 (WSL), avec Paper `26.1.2-74-ver/26.1.2@e4e17fc`.
[Koenig et Likhachev, réparation des arcs](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) ·
[Pivtoraiko, Knepper et Kelly, états et arcs physiques](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Paper, lecture après le tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[Birrell et Nelson, identification d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf)

Le [lanceur Paper](#minecraft-ground-server) ajoute le cas `REPAIRED`.
Le lot qualifie une obstruction ajoutée avant admission, à appuis
et source fixes. Une modification des appuis exige une nouvelle source.
La sélection spatiale des arcs reste ouverte.

Les cinq cas de session natifs, les contrats C et Java Ground/Volume,
le paquet installé et le banc Paper hors serveur et en serveur passent
sur les deux plateformes. Les tests C et Java utilisent la plage réelle
pour la fermeture et la réouverture, puis vérifient les refus sous quotas.
Le protocole du lanceur refuse notamment une séquence privée de
`REPAIRED`.

<a id="minecraft-ground-closure-in-motion"></a>

## Fermeture d'un passage Paper pendant le déplacement

T76 ferme le même passage après 32 avances confirmées de l'ArmorStand.
Le serveur lit le corps au début du tick suivant. Il capture le mur et
publie la nouvelle révision sur le thread propriétaire. Le nouvel épisode
de D* Lite adopte le lot de collisions pendant que l'autorité précédente
est encore engagée. Elle émet seulement l'interruption, sous son grant
initial. Le conducteur compare l'origine de l'ordre à la dernière
observation confirmée. Le reçu, émis après le tick physique, porte la
révision publiée. La recherche du nouvel épisode se poursuit après la
libération du corps et se termine avec `NO_PATH`.
[LaValle, retour d'état et planification](https://lavalle.pl/planning/ch8.pdf) ·
[Birrell et Nelson, identité et résultat d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[Paper, fin du tick serveur](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[Koenig et Likhachev, réparation D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)

Hors serveur, le banc rejette une édition pendant un effet au résultat
inconnu et une révision non avancée. Après réconciliation, il garde
l'origine de l'ordre et atteste le résultat sous la nouvelle révision.
Sur Windows et Linux x64 (WSL), le reçu du tick 33 indique la position
(5,106617, 80, 8,412296), une vitesse horizontale nulle et une
autorité libre sans arrivée. Le bord du corps reste à environ
2,64 blocs du mur. L'épisode bloqué consomme 1 765 381 crédits
de planification et l'autorité initiale en consomme 198.
Les deux serveurs Paper épinglés rejouent aussi les quatre parcours
précédents et sortent avec le code 0.

Le lanceur ajoute le cas `CLOSED_IN_MOTION`. Le scénario suppose un mur devant un corps
qui peut s'arrêter sur son support. Une fermeture dans le corps, une
perte de couverture et la reprise après freinage sont des cas distincts.

<a id="minecraft-ground-resumption-after-reopening"></a>

## Reprise après réouverture sur Paper

T77 conserve l'arrêt hors graphe de T76 puis retire le mur. L'hôte
publie la révision rouverte et lit de nouveau le corps. Le noyau
refuse l'observation de l'époque fermée. Il accepte une observation
plus récente du même état physique libre pour valider un connecteur
dans le monde courant. Le chemin recopié avec ses actions fournit
l'action incidente et la provenance de la demande. La première phase
relie l'arrêt à l'état canonique et la seconde autorité conserve
l'horloge des observations.
[Contrat du noyau](kernel.md#stop-replanning) ·
[Paper, observation en fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html)

Sur Windows et Linux x64, Paper observe 120 ticks de raccord et 240 ticks de
suffixe. Les deux jonctions sont réglées et l'arrivée est confirmée
au tick 393, à (10,499473, 80, 8,498376). Le nouvel épisode consomme
2 522 crédits de planification et 2 211 crédits d'exécution. Le
protocole du lanceur exige `RESUMED` après `CLOSED_IN_MOTION`.
Les quatre cas natifs de reprise, les contrats C et Java Ground/Volume,
le paquet installé et les cinq autres parcours Paper passent sur les
deux plateformes. Le cas natif inter-révisions exerce aussi les refus
pour version réutilisée, état modifié, connecteur absent, collision,
couverture manquante et grant trop court.

<a id="minecraft-coordinated-ground"></a>

## Départ coordonné de deux corps sur Paper — T95

Le banc fait avancer deux ArmorStands à partir de leurs hitboxes et de
leurs états observés sur le serveur Paper 26.1.2 build 74. Un propriétaire
natif par corps fournit les commandes. `GroupStart.verify` contrôle la
séparation des trajectoires sur une horloge commune et la compatibilité
avec l'inventaire observé. Le banc compare de nouveau cet inventaire,
les états et le terrain avant d'engager les propriétaires.

Deux pilotes indépendants pourraient déplacer un corps avant le refus
de l'autre. Le pilote commun prépare donc les deux commandes du tick
sans effet physique, vérifie l'intervalle et le dégagement des volumes
balayés avec leurs marges de suivi, puis applique les deux vitesses sur
le thread serveur. Il règle les deux reçus à partir des observations de
fin de tick. Ce protocole qualifie un serveur de test sérialisé, avec
une couverture chargée explicitement et un voisin de test immobile.
Les appels de vitesse restent distincts. Un setter défaillant ou un
plugin tiers qui modifie le monde exige une qualification propre.
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[Andreychuk et al.](https://arxiv.org/abs/1901.05506) ·
[Herlihy et Wing](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf)

Le trajet cubique de six blocs prend 240 ticks pour garder ses bornes
de vitesse dans la déclaration. L'enveloppe chargée inclut le rayon du
corps et deux fois le rayon maximal du voisin, afin de couvrir aussi
le décalage de sa boîte observée par rapport à son point de référence.
Le banc réutilise le même serveur local, en série, avec les modes
`--check-contract --run-group-server` et `--run-server`.

Sous Windows et Linux x64, les deux corps avancent pendant 240 ticks chacun,
avec 4,5 blocs de dégagement minimal entre hitboxes observées. Les deux
arrivées au repos libèrent leurs propriétaires. Un croisement et un
voisin indépendant sont refusés (`UNSUPPORTED`), comme une observation
périmée (`STALE`) et un quota insuffisant (`WORK_LIMIT`). Les quatre
refus publient zéro commande physique et libèrent les deux propriétaires.
Les contrats Java hors serveur et les six parcours individuels Ground
passent sur les deux plateformes. Les six tests du lanceur couvrent
aussi l'ordre exact des marqueurs, dont le flux groupé distinct.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="minecraft-coordinated-braking"></a>

## Freinage coordonné de deux corps sur Paper — T96

Le banc prolonge le départ T95 dans le même serveur Paper 26.1.2
build 74. À partir du dernier déplacement réglé, le pilote de groupe
construit pour chaque corps une rampe horizontale sur huit ticks,
suivie de deux ticks de maintien. La vitesse d'entrée est le déplacement
physique mesuré au tick précédent. La vitesse demandée décroît par
incréments égaux jusqu'à zéro, sous la limite d'accélération déclarée.
La même trace fournit les positions cibles et les bornes d'intervalles
à `GroupStop.verify`. La position est monotone par axe, donc le callback
calcule la boîte de référence à partir de deux positions en O(1) temps
et mémoire, quelle que soit la durée. La validation des hitboxes et du
support contre la géométrie Paper a son propre budget.

La preuve précède les demandes d'interruption. Les deux clés suivantes
doivent correspondre à la frontière prouvée. À chaque tick, le banc
contrôle les volumes balayés, l'inventaire et la séparation avant
d'appliquer les vitesses sur le thread serveur. Le reçu individuel
reste en attente jusqu'à l'observation au repos. Un résultat inconnu
conserve l'autorité et se règle à la même clé au tick suivant. Les
lectures de position et de vitesse au repos conditionnent la
libération. Un arrêt en un tick effacerait la distance de freinage.
Le frottement seul donnerait un horizon de maintien différent du
contrat. Cette qualification couvre le freinage horizontal sous le
contrôle du banc, sur support et sans autre plugin de mouvement.
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html) ·
[Ali et Yakovlev](https://arxiv.org/abs/2302.00776) ·
[Herlihy et Wing](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf)

Sous Windows et Linux x64, les deux corps mobiles freinent
sur 0,12742 bloc chacun, gardent un écart minimal de 4,5 blocs et
s'arrêtent au tick 110. Dans le scénario de maintien, le second corps
garde exactement sa pose et le reçu retardé ne répète aucun effet.
Le scénario de refus combine une observation périmée, un quota
insuffisant et une trace longue qui rencontre un bloc réel hors du
trajet nominal. Il vérifie zéro effet de freinage et la conservation
des clés avant l'arrivée nominale au tick 240.
Les six tests Python couvrent le protocole du lanceur. Les contrats
Java hors serveur, les huit scénarios groupés et les six régressions
Ground passent sous Windows et Linux x64.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-external-avoidance"></a>

## Preuve de séparation externe dans les bindings — T108

`rgnVerifyAvoidanceTrace` et `AvoidanceTrace.verify` transmettent
une trajectoire hôte à la [preuve continue native](kernel.md#external-avoidance-trace).
L'observation exacte et le repère de la trajectoire sont confrontés
au snapshot. La couverture doit inclure le volume de recherche,
et les bornes de déplacement et de rayon s'appliquent aussi
aux voisins hors de cette couverture. Les pairs sont indépendants.
L'apparition de corps dans le volume pendant la preuve invalide
les hypothèses de l'hôte.

Les deux transports empruntent les bornes de l'hôte pendant l'appel.
Le callback donne une boîte sur chaque intervalle fermé relatif à
l'observation. L'adaptateur commun au freinage groupé vérifie les
extrémités et facture le callback sur le même quota que la preuve.
Un simple contrôle des extrémités manquerait une interception.
Un solveur Java dupliquerait les contrôles de ressources et les
conditions de refus. La preuve couvre la séparation sous les
hypothèses déclarées. La validation de la physique, la publication
et les reçus relèvent de l'hôte et de son autorité existante.
[Van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Fox, Burgard et Thrun](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance) ·
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Sous Windows et Linux x64, les huit contrats C et le contrat Java de groupe
passent avec jextract 25. Ils exercent un détour, une interception entre
extrémités libres, un freinage, des refus d'observation, de repère
et de couverture, ainsi que les callbacks mal formés et les quotas.
L'audit clang-tidy 22 a analysé les 56 fichiers atteints depuis la
base Windows du binding, dont tous ses fichiers possédés. Les 330
autres fichiers du dépôt sont hors de cette base.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="minecraft-external-avoidance"></a>

### Séparation par pas sur le serveur Paper

Le banc groupé Paper 26.1.2 build 74 ajoute un ArmorStand immobile
dont le pilote RGN lit la hitbox et l'état sans lui envoyer de
commande. Les deux propriétaires natifs préparent leurs commandes
avant l'application. Le banc inventorie les acteurs de la zone
chargée et vérifie chaque commande avec `AvoidanceTrace.verify`
sur un instantané commun. Chaque autre corps compte comme
indépendant dans cette preuve. La borne de déplacement du pas
vient de la vitesse du scénario et de la marge de suivi. La boîte
du segment complet borne chaque sous-intervalle, avec une
estimation volontairement conservatrice. Le banc compare les
observations de nouveau avant de publier sur le thread serveur.
Un résultat de séparation défavorable est décliné avant effet.
Les reçus sont issus des observations de fin de tick et réglés
par les propriétaires existants.

Une preuve au seul départ ne couvrirait pas la fraîcheur des pas
suivants. Une borne déduite de la vitesse instantanée ne couvrirait
pas un voisin qui accélère. L'essai repose sur une zone chargée et
isolée, un support plat et un voisin immobile. Un acteur extérieur
à la fixture demande une borne de déplacement et de gabarit
valable sur tout le pas. Une couverture incomplète, une apparition
ou un mouvement sans borne exploitable invalident l'admission.
[Paper, inventaire et chunks chargés](https://jd.papermc.io/paper/26.1.2/org/bukkit/World.html#getNearbyEntities(org.bukkit.util.BoundingBox)) ·
[Van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Fox, Burgard et Thrun](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance).

Sur Windows et Linux x64, `GROUP_EXTERNAL_PASS` confirme 480 preuves avant
publication, deux arrivées avec autorité libérée au tick 240 et
3,08964 blocs de dégagement minimal observé. Les huit autres
scénarios du banc groupé passent également, avec les refus de
croisement, de voisin dans la voie, de fraîcheur et de quota.
Les huit tests Python du lanceur et les contrats Paper hors serveur
passent aussi.

<a id="minecraft-shared-trace-population"></a>

### Un voisinage par pas pour les traces Paper — T130

`rgnVerifyAvoidanceTraceWithSnapshot` et la surcharge Java
`AvoidanceTrace.verify` empruntent le voisinage immuable sous les
révisions attendues du monde, de la population et du repère.
Les deux entrées partagent la vérification de l'observation, des
bornes du callback et de la séparation continue. Le chemin brut
garde son contrat et ses quotas. L'emprunt et le transport d'une
trace utilisent O(1) temps et stockage temporaire hors balayage et
callback. La construction, l'index et les observations restent
comptés séparément dans le quota du snapshot.

Sur Paper, les deux traces empruntent l'instantané du pas courant.
Le handle est fermé après les preuves et les relevés sont comparés
avant la publication. Un refus décline les deux commandes en
attente. Le premier pas vérifie aussi qu'une révision de population
décalée est refusée sans consommer de crédit de preuve. Un cache
entre pas aurait nécessité une autre borne de fraîcheur. Le voisin
du scénario conserve son rôle indépendant, immobile dans la zone
chargée. Les reçus restent réglés par les deux autorités.
[Paper, inventaire et chunks chargés](https://jd.papermc.io/paper/26.1.2/org/bukkit/World.html#getNearbyEntities(org.bukkit.util.BoundingBox)) ·
[Herlihy et Wing, validation avant effet](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Redon et al., vérification continue](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, durées de vie FFM](https://openjdk.org/jeps/454).

Le banc groupé Paper 26.1.2 build 74 donne les mêmes résultats sous
Windows et Linux. Les 240 pas réussis construisent 240 index pour
480 preuves, contre deux constructions par pas dans la forme brute
précédente. La construction des index consomme 7 200 crédits au total,
soit 30 par pas, avec un pic natif de 2 060 octets par construction.
Ce pic mesure la construction de l'index, hors autres allocations de
Paper, du binding et des preuves. Les deux arrivées libèrent leurs
autorités au tick 240 et le dégagement minimal reste de 3,08964 blocs.
Les huit autres scénarios groupés passent. Les trois contrats C ciblés,
le banc Java, le paquet Windows, les contrats Paper hors serveur et
les huit tests du lanceur passent. Le formatage épinglé passe.
L'audit de nommage du binding analyse 84 fichiers via 33 unités sans
diagnostic, avec 327 fichiers du dépôt hors de sa base de compilation.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="minecraft-mobile-neighbor"></a>

### Voisin indépendant mobile sur Paper — T149

L'arène isolée ajoute un ArmorStand de petit gabarit dont l'actionneur
horizontal est indépendant des deux parcours RGN. Le banc relève sa
hitbox et son état Paper avant et après chaque tick. Le déplacement
commandé, augmenté de la marge de suivi, doit rester dans la borne
du snapshot. Le sol plat, l'inventaire fermé et les chunks chargés
et maintenus couvrent ce modèle d'hôte. Une lecture de vitesse
résiduelle seule ne permettrait pas de borner le prochain tick.

Le reçu de début prend la propriété native sans effet de locomotion.
Chaque publication physique attend les deux preuves sous le même
snapshot. Les corps RGN sont toujours contrôlés entre eux et
chaque preuve tient compte du voisin comme acteur indépendant.
L'actionneur extérieur publie son pas borné même quand RGN refuse.
Un voisin dont la consigne dépasse la borne bloque le tick avant
la construction de l'index. Les deux refus déclinent les propositions
pendantes au premier tick. Le reçu d'interruption libère ensuite
chaque propriétaire après observation du repos au terme du tick,
sans commander de déplacement.

Le banc garde le contrôle de départ sur phase entière pour le
voisin immobile. Pour le voisin mobile, prouver une phase entière
avec sa seule pose initiale supposerait qu'il reste immobile.
Utiliser une borne sur toute la phase agrandirait excessivement
l'enveloppe à partir de cette pose. Une politique ORCA coopérative
demanderait une participation de l'acteur extérieur. La preuve
par tick peut refuser par prudence si la portée majorée intersecte
le mouvement. Ce banc couvre un acteur extérieur à loi bornée.
Il laisse ouverts l'IA libre, les téléportations, les changements
de hitbox, la reprise après conflit en mouvement et la couverture
dans un serveur peuplé.
[Paper, inventaire et chunks chargés](https://jd.papermc.io/paper/26.1.2/org/bukkit/World.html#getNearbyEntities(org.bukkit.util.BoundingBox)) ·
[Van den Berg et al., ORCA](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Fox, Burgard et Thrun, admissibilité dynamique](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance).

| Cas | Résultat observé sur Windows et Linux x64 |
| --- | --- |
| Voisin immobile | Deux arrivées au tick 240, 480 preuves, 3,08964 blocs de séparation minimale observée, 10 014 crédits de preuve. |
| Voisin mobile | Deux arrivées au tick 240, 480 preuves, 0,9375 bloc parcouru par le voisin, 3,05126 blocs de séparation minimale observée, 10 209 crédits de preuve. |
| Portée de conflit | Seule la trace proche reçoit `UNSUPPORTED`. Les deux propriétaires sont libérés sans effet RGN, pendant que le voisin parcourt 0,0625 bloc. Deux preuves consomment 149 crédits. |
| Consigne hors borne | Aucune preuve native ni commande physique, deux propriétaires libérés. |

Sur les deux passages, les 240 constructions coûtent chacune 30
crédits, avec un pic de 2 060 octets natifs pour l'index. Le pic
exclut les preuves, les autres allocations du binding et celles
de Paper. La séparation publiée vient des boîtes observées.
Les 12 scénarios groupés sont identiques sur les deux plateformes.
Les contrats hors serveur et les huit tests Python du lanceur passent.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-plan-smoothing"></a>

## Lissage composé des plans Ground et Volume en C et Java — T109

Les ouvertures avec lissage résolvent une liste ordonnée des passes
natives dans la configuration du plan. La liste accepte le raccourci,
Catmull–Rom et le gradient projeté. Les réglages du gradient et les
plafonds de sélection, d'essais, de mémoire et de sortie sont explicites.
Les ouvertures habituelles conservent leur comportement.

`rgnPlanSmoothingRevision` et `Plan.smoothingRevision` donnent la
version de la séquence préparée. L'hôte déclare les modèles qu'il
autorise par l'indice d'une phase qui les utilise. Chaque indice
désigne l'objet exact dans cette séquence. Les jonctions à protéger
sont attachées à la même version. Une sortie avance la révision
dans la même identité. Une demande fondée sur l'ancienne version
est refusée avant les callbacks physiques.

`rgnPlanSmooth` et `Plan.smooth` appellent la transaction du noyau.
Le grant de lissage couvre la conversion des permissions et la
préparation native. La limite de configuration borne le payload
des clés à l'entrée. La limite d'entrée borne séparément les
tableaux empruntés et la conversion des permissions. La mémoire
temporaire des passes et le stockage de la sortie suivent les
quotas natifs. Le rapport distingue publication et modification
effective. Une passe peut garder toutes les phases puis publier
une nouvelle révision. Un refus physique lors de la reconstruction
annule la publication. Le résultat suit ensuite l'admission et
les reçus du propriétaire existant.

Un registre Java dupliquerait l'ordre et la sélection des passes.
Des permissions par simple nom pourraient désigner un autre objet.
Reporter le lissage à l'admission supprimerait le point de revue
de la proposition. Ce raccord couvre les plans statiques Ground
et Volume. Les sessions révisables, les guides mixtes et les
callbacks de stratégie hôtes demandent des contrats distincts.
[MoveIt 2](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OMPL](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) ·
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Le contrat Volume chaîne raccourci et Catmull–Rom. Il réduit le
détour de 11 à 4 phases, garde la jonction protégée et confirme
l'arrivée depuis l'observation de l'hôte. Le quota, la collision
et la permission périmée sont refusés sans remplacer la
proposition courante. Ground vérifie une passe de gradient
sur une phase sans jonction interne et refuse une configuration
de gradient incomplète.
Les huit contrats C et les contrats Java Ground et Volume passent
sur Windows et Linux x64 avec jextract 25. Sous Linux, l'essai
réutilise le noyau construit et les sélections jextract de Gradle.
Son répertoire temporaire est nettoyé à la sortie. L'audit
clang-tidy 22 couvre les 57 fichiers atteints depuis la base du
binding. Les 330 autres fichiers du dépôt sont hors de cette base.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-session-smoothing"></a>

## Lissage des propositions révisables en C et Java — T110

Ground et Volume peuvent sélectionner les mêmes passes que les
[plans statiques](#java-plan-smoothing) à l'ouverture d'une session.
La sélection reste dans la configuration native après réparation.
`rgnSessionSmoothingRevision` et `NavigationSession.smoothingRevision`
lisent la version de la proposition future et son épisode ensemble.
Une nouvelle requête peut produire une séquence dont la révision
égale celle de la sortie lissée de l'épisode précédent. Comparer
seulement les révisions de séquence accepterait alors des permissions
fondées sur les anciens indices. La comparaison de l'épisode coûte
O(1) en temps et en mémoire et précède la lecture des indices.

`rgnSessionSmooth` et `NavigationSession.smooth` réutilisent la
conversion bornée des permissions et la transaction du propriétaire
de session. Celui-ci confronte le graphe, le snapshot et le monde
courant. Le lissage consomme son propre grant. Le propriétaire
d'exécution et le reçu en attente continuent d'exister pendant la
préparation. Une copie lissée hors session perdrait cette relation
entre proposition, admission et époques.
[Koenig et Likhachev](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) ·
[MoveIt 2](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Dans le contrat Volume, le corps exécute une avance dont le reçu
reste en attente pendant la réparation et les deux passes de
lissage. Le même reçu règle ensuite le déplacement. Après l'arrêt
observé hors du départ canonique, la session prépare un connecteur
explicite et protège sa jonction lors du lissage. Les permissions
de l'ancien épisode sont refusées après la réparation puis après
le nouveau départ, même avec une révision de séquence identique.
Une nouvelle admission confirme l'arrivée observée. Ground
qualifie une passe unique et l'arrivée de sa session.

Les huit contrats C et les contrats Java Volume et session
Ground passent sous Windows et Linux x64. Sous Linux, la
validation directe réutilise le noyau construit et la liste
jextract de Gradle dans un répertoire temporaire nettoyé.
clang-format 22.1.8 passe. L'audit clang-tidy 22 couvre les 57
fichiers atteints depuis la base du binding. Les 330 autres
fichiers sont hors de cette base.

Le raccord utilise les modèles déjà possédés par la proposition et
les passes intégrées. Les stratégies ajoutées par un hôte Java et
le lissage des plans mixtes restent à qualifier. Les contrats
exercent un connecteur Volume déjà exposé par la reprise après arrêt.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-mixed-smoothing"></a>

## Lissage autour des ports du plan mixte en C et Java — T111

`rgnMixedPlanWithSmoothing` et `MixedPlanner.openWithSmoothing`
acceptent la sélection et les limites de lissage du plan statique.
Le contrat couvre le repère translaté et les repères tournés.
Le plan conserve deux références aux modèles des ports déclarés.
La sélection des modèles et les frontières sont résolues dans la
séquence courante par identité d'objet. Un transfert reste protégé
même si sa révision coïncide avec celle d'un modèle de traversée.

Le transport refuse l'autorisation explicite d'un transfert et
fusionne les jonctions imposées avec celles demandées par l'hôte.
Un chevauchement ne compte qu'une fois. Le balayage consomme
O(P + F) travail pour P phases et F jonctions demandées. Le
curseur utilise une mémoire constante. Le vecteur des frontières,
y compris sa croissance, relève du quota de conversion et du
plafond de jonctions. La transaction native revalide ensuite
toutes les phases avec le validateur mixte.

Des indices conservés à l'ouverture deviendraient périmés après
un raccourci. Une comparaison des seules révisions de modèle
confondrait deux objets distincts. Le lissage par domaine dans
des plans séparés dissocierait la traversée de ses transferts.
Ce raccord couvre les deux ports déclarés du plan mixte. Les
callbacks de stratégie hôtes restent à qualifier depuis C et Java.
[MoveIt 2](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OMPL](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) ·
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les contrats utilisent une traversée de deux phases avec une
borne de génération plus courte que la portée physique du
modèle. Le raccourci puis Catmull–Rom ramènent la proposition
de six à cinq phases et gardent sa durée de douze unités de temps.
Les deux transferts conservent leurs états et durées. Le même
propriétaire règle les reçus et confirme l'arrivée. Les tests
refusent une permission de transfert, les quotas de frontières
et de mémoire insuffisants, et une collision pendant la
reconstruction. La proposition précédente reste disponible.
Les trois repères passent dans les contrats mixtes C et Java sous
Windows et Linux x64, ainsi que les régressions Volume. Les huit
contrats C passent sur les deux systèmes. Linux utilise le noyau
existant et la sélection jextract de Gradle dans un répertoire
temporaire nettoyé après les tests. clang-format 22.1.8 passe.
L'audit clang-tidy 22 couvre les 57 fichiers atteints depuis la
base du binding. Les 330 autres fichiers sont hors de cette base.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-host-smoothing"></a>

## Passe de lissage hôte dans les bindings C et Java — T112

La sélection `rgnSmoothHost` ou `PlanSmoothing.Strategy.HOST`
place une passe hôte dans la chaîne du propriétaire. L'hôte
fournit sa fonction à `rgnPlanSmoothWithHost` ou
`rgnSessionSmoothWithHost`. Les méthodes Java `smooth`
acceptent la stratégie dans une surcharge. Une transaction
emprunte une seule fonction pour ses occurrences HOST.
La configuration durable ne retient ni callback ni arène.
Une passe HOST sans fonction fournie reçoit `UNSUPPORTED`.

Le registre natif vérifie la couverture de la séquence et contrôle
les essais de raccourci, de déformation ou de conservation.
L'hôte lit des copies des phases et le curseur. Le jeton expire
au retour et vaut seulement sur le thread de l'appel. La garde
refuse la réentrée depuis une validation de corps. L'arène FFM
de la vue Java ferme avec le callback. Le plan et l'autorité
restent protégés par leurs gardes existantes.

Les accès au curseur et à une phase prennent O(1) avant le coût
de la validation. Pour N nœuds, la conversion de déformation
coûte O(N) et réutilise le tampon temporaire de la passe sous
le plafond natif. Le callback facture son propre travail en
plus des appels natifs. Cette comptabilité est coopérative.
Les essais et leurs quotas restent vérifiés par le noyau.
Une liste de points finale contournerait cette frontière.
Une liste d'essais préconstruite retirerait à l'hôte la
possibilité de réagir au refus d'une tentative.
[MoveIt 2](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OMPL](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html) ·
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) ·
[Java 25, arènes](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

Le contrat Volume exerce une passe seule en C et une chaîne
hôte puis raccourci natif en C et Java. Le validateur refuse
un essai de l'hôte. La passe conserve alors l'entrée et laisse
le raccourci natif ramener le détour de onze à trois phases
avant l'arrivée observée. Les refus pour callback absent,
faute, réentrée, jeton périmé et travail dépassé sont vérifiés.
La session Ground exerce la passe hôte seule et l'arrivée.
Le banc mixte rejoue les protections de ses transferts avec
les passes natives.
Les huit contrats C et les contrats Java Volume, mixte et
session Ground passent sous Windows et Linux x64 avec jextract 25.
Le test Linux réutilise le noyau construit et la sélection jextract
de Gradle dans un répertoire temporaire nettoyé. L'audit clang-tidy
22 couvre les 59 fichiers atteints depuis la base du binding.
Les 330 autres fichiers sont hors de cette base.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-regional-route"></a>

## Guide régional dans les bindings C et Java — T113

`RgnRegionalRoute` et `RegionalRoute` confient la topologie de l'hôte
au registre natif A*/Dijkstra. Le guide conserve l'identité des actions,
y compris quand plusieurs ports relient les mêmes états. Une fois le
guide disponible, `resolve` consulte les ancres et le port du pas demandé
sous la même révision. Un guide incomplet peut signaler `MISSING_DATA`
là où une topologie déclarée complète permet de conclure `NO_PATH`.
Une révision plus récente du même propriétaire invalide le guide.

Le tampon de voisinage retient E enregistrements sous quota. Réinitialiser
et lire N voisins prend O(E + N) par expansion hors travail hôte.
Le cache du chemin retient O(P) pour P états sous un plafond distinct.
La première lecture matérialise ce cache. Les suivantes résolvent un pas
par index avec O(1) de stockage temporaire, au plus deux lectures d'ancre
et une lecture de port. Une copie complète reste en O(P). Le plafond de
recherche couvre les allocations du registre. La résolution ne charge
aucune géométrie et n'alloue pas de tableau de détail. Les objets fixes
de contrôle, le modèle de port et la mémoire propre de l'hôte sont
hors des plafonds de tableaux. Le travail hôte est déclaré par callback.

Le raccord réutilise le noyau au lieu de recopier le graphe en Java
ou de charger chaque région rencontrée. La séparation entre guide et
détail permet de différer les évaluations physiques. Le guide et son
coût abstrait laissent l'admission et l'arrivée à l'autorité du plan physique.
[Botea et al., HPA*](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[Dellin et Srinivasa, évaluation différée](https://arxiv.org/abs/1603.03490) ·
[OpenJDK jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Le banc de douze régions couvre les deux stratégies, les ports parallèles,
la copie atomique sous quota, le pas choisi et les refus de couverture,
de fraîcheur et de ressources. Les neuf contrats C et le contrat Java
régional passent sur Windows et Linux x64 avec jextract 25. Sous Windows,
libclang signale un incident de reparsage. Les sources générées compilent
et le contrat les exerce. Sous Linux, le banc réutilise le noyau construit
et nettoie son dossier temporaire. Clang-tidy couvre 62 fichiers depuis
la base du binding. Les 329 autres fichiers sont hors de cette base.
[Portée des tests](../tools/test/DEVELOPMENT.md).

### Raffinement local et reçu observé

`rgnRegionalRouteRefine` et `RegionalRoute.refine` ouvrent un plan natif
pour le seul pas choisi. Le fournisseur rend une vue versionnée du graphe
local, en coordonnées du monde. Les états sont des ordinaux et les arêtes
sont regroupées par état de départ. Le noyau rejoint une ou deux régions,
leurs ancres et le port exact. La préparation et l'admission emploient le
même validateur de corps que le plan ordinaire. Le guide conserve son
budget cumulé et la demande de plan donne ses propres crédits explicites.

Pour N états et E transitions d'une région, le transfert et la copie
prennent O(N + E) en temps et en mémoire. En Java, l'arène de transfert
est fermée avant le chargement suivant. Les deux copies natives au maximum
partagent le plafond de la fenêtre. Le détail réside dans le plan, qui
peut survivre au guide et à l'emprunt du fournisseur. Le validateur reste
emprunté jusqu'à la fermeture du plan. Les plafonds distinguent les vues
transférées, le détail retenu, les opérations de recherche et les séquences.
Les caches et la physique propres à l'hôte restent sous sa responsabilité.
Une configuration de modèle est conservée par arête. Le modèle fixe est
reconstruit à la demande en O(1) avant le coût de la validation physique.

L'ABI passe en version 2. La commande expose la révision de sa fenêtre
et le reçu appliqué renvoie celle que l'hôte a vérifiée. Le JAR vérifie
la version de l'ABI au chargement. Le noyau laisse le reçu en attente
si la preuve ne correspond pas. `finalStep` situe la fenêtre dans le guide.
L'arrivée du plan est la dernière observation réglée dans cette fenêtre.
[HPA*, abstraction et raffinement](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[OpenJDK, mémoire étrangère](https://openjdk.org/jeps/454) ·
[RFC 9110, contrôle conditionnel de version](https://www.rfc-editor.org/rfc/rfc9110.html#name-if-match).

Sur douze régions, le contrat C mesure le même pic de détail pour un pas
intermédiaire et le dernier pas, chacun limité à deux régions. Il exerce
la couverture absente, la version erronée et le plafond natif. Java exerce
aussi le plafond de transfert. Après fermeture du guide, l'hôte exécute
les trois phases du pas intermédiaire et observe sa libération au bon
point. Le premier reçu porte une mauvaise révision et reste en attente.
Le reçu valide règle le même effet, sans deuxième application. Les neuf
contrats C et le contrat régional Java passent sur Windows et Linux x64.
Le contrat de paquet Windows rejoue le scénario régional depuis le JAR
et la DLL installés. L'audit de nommage couvre 64 fichiers depuis la base
du binding. Les 329 autres fichiers sont hors de cette base.
La fenêtre accepte des graphes locaux déclaratifs.
Le [chargement par les builders Ground et Volume](#java-regional-geometry)
réutilise ensuite la même fenêtre.

<a id="java-regional-continuation"></a>

## Transfert entre fenêtres dans les bindings C et Java — T114

`RgnRegionalWorld` et `RegionalWorld` partagent le même adaptateur de
validation entre les plans créés par `rgnRegionalRouteRefineInWorld`
et `RegionalRoute.refineInWorld`. La fermeture du monde est refusée
tant qu'un plan le retient. Les callbacks de géométrie du chargement
restent empruntés pour un seul appel. Le validateur régional reste
emprunté jusqu'à la fermeture du monde. Une même valeur de révision
ne suffit pas à identifier deux propriétaires de monde distincts.

`rgnRegionalExecutionStage` et `GroundExecution.stageRegional` délèguent
le transfert au propriétaire natif. Le noyau vérifie l'ancre et l'état
complet de la jonction, le monde et la résidence combinée. Sur succès,
le plan successeur perd sa fenêtre et sa séquence. En C, le handle vidé
reste à détruire. En Java, `stageRegional` le ferme après le succès.
`regionalResidentBytes` lit en O(1) les compteurs de deux fenêtres au
plus, sans allocation native. L'hôte peut déduire cette résidence du
plafond partagé avant de charger la fenêtre suivante. La limite du
transfert couvre le détail retenu. Les tableaux de passage et la recherche
gardent leurs plafonds propres. La validation et le transfert débitent
le grant de l'exécution existante.

L'ABI 3 ajoute le permis de continuation à la commande et au reçu. La
dernière commande d'avance d'une fenêtre prête à transférer conserve
l'autorité et porte le permis. La transition suivante porte le même permis et la
révision de la fenêtre entrante. L'hôte vérifie ces valeurs et les renvoie
dans le reçu appliqué. Le noyau ne retire l'ancienne fenêtre qu'en
réglant ce reçu. Une version de bibliothèque incompatible est refusée
par le JAR. Ce raccord couvre le transfert sous permis inchangé. Le
[renouvellement après déviation](#java-regional-renewal) expose une
proposition distincte. La coordination de groupe reste à raccorder.
[HPA*, raffinement régional](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[Detour, corridor et passages explicites](https://recastnav.com/classdtPathCorridor.html) ·
[OpenJDK, mémoire étrangère](https://openjdk.org/jeps/454).

Le contrat C vérifie deux mondes distincts de même révision, un quota
court d'un octet, la conservation du plan refusé et sa consommation
sur transfert. Le contrat Java prépare trois fenêtres sous 8 192 octets
de détail commun, refuse une jonction incompatible et traverse deux
jonctions avec la même identité d'exécution. Le reçu au mauvais permis
laisse les deux fenêtres résidentes. Le reçu correct réduit la résidence
à celle de la fenêtre entrante. Le guide est fermé avant le deuxième
transfert. L'hôte libère l'autorité et rapporte l'arrivée finale après
la dernière fenêtre. Les neuf contrats C, le contrat Java régional et
les trois contrats natifs de transfert Ground, Volume et permis révoqué
passent sur Windows et Linux. Le contrat de paquet rejoue le trajet sous
Windows. L'audit de nommage couvre 64 fichiers depuis la base du binding.
Les 329 autres fichiers sont hors de cette base.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-regional-geometry"></a>

## Détail régional Ground et Volume dans les bindings — T115

`rgnRegionalRouteRefineGeometry` et `RegionalRoute.refineGeometry` demandent
un descripteur natif pour chaque région du pas. Ground fournit les triangles,
les ancres et le sampler. Les ancres précèdent les états échantillonnés et
gardent leur ordre. Volume fournit un domaine à classifier, les variantes
et deux ancres distinctes aux IDs locaux 0 et 1. Le même monde régional
valide les trajectoires entières et reste associé à l'autorité engagée.
Les coordonnées du détail restent locales jusqu'au raccord. La rotation
facultative est appliquée avant la translation. Les bornes des ancres sont
exprimées dans le monde commun.

Les deux types de régions réutilisent les conversions et builders du
binding. Les tableaux de transfert sont bornés par consultation. Les
conversions natives, la géométrie et les données variables de la source
utilisent la ressource de la fenêtre. Les objets de contrôle fixes et les
modèles immuables ont leur propre stockage. Le transfert borne le nombre
de modèles et les séquences gardent leurs propres limites. Pour T triangles,
A ancres, V variantes et M déclarations de mouvement, l'encodage et la
conversion coûtent O(T + A + V + M) en travail et stockage temporaire,
hors appels hôte et travail des builders. Chaque fenêtre conserve au plus
deux régions et un port. Le détail du monde situé en dehors de ces régions
reste chez l'hôte.

Le chargement emprunte tableaux et callbacks jusqu'au prochain chargement
ou au retour. Ground conserve uniquement un témoin de révision du sampler
avec son maillage et sa source. Volume libère son classifieur après avoir
construit l'arbre. Les arènes Java sont libérées avant le chargement suivant.
La version du descripteur est comparée avant construction. Un refus de
couverture, de fraîcheur ou de mémoire arrête la fenêtre et rend les
acquisitions partielles. Le guide global reste distinct de la préparation
physique et de l'arrivée observée.
[Detour, références des tuiles](https://recastnav.com/DetourNavMesh_8h_source.html) ·
[Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf) ·
[OpenJDK, mémoire étrangère](https://openjdk.org/jeps/454).

Le contrat C prépare et résout des sources Ground et Volume translatées,
puis vérifie les ancres après la fin de l'emprunt des callbacks. Il couvre
les refus de révision, de donnée Volume et de plafond de fenêtre. Le banc
Java exécute trois fenêtres Ground et onze fenêtres Volume jusqu'au reçu
final. Les mesures suivent une fenêtre résidente après chaque transfert
et deux pendant l'adoption du successeur, sous un plafond commun de
2 097 152 octets de détail par parcours. Le plan déclaratif de T114 est
rejoué dans le même contrat. Les neuf contrats C et les contrats Java
régional, Ground, Volume et mixte passent sur Windows et Linux. Le paquet
Windows rejoue la navigation régionale. L'audit de nommage atteint 65
fichiers via la base du binding. Les 329 autres fichiers sont hors de
cette base. [Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-regional-renewal"></a>

## Renouvellement du permis régional dans les bindings — T116

`rgnRegionalExecutionFrontier` et `GroundExecution.regionalFrontier`
exposent la frontière après règlement de la dernière phase et tant qu'un
successeur est prêt. Le résultat contient le permis courant et le signal
d'écart du dernier reçu. Une observation plus récente peut révéler un
écart supplémentaire. Le signal ne décide pas de l'admissibilité du
raccord. La lecture prend O(1), sans consommer de crédits.

`rgnRegionalExecutionProposeContinuation` et
`GroundExecution.proposeRegionalContinuation` transmettent l'état observé
et le permis renouvelé à l'autorité native. Le noyau prépare la première
phase entrante sous le grant courant, conserve les fenêtres, le suffixe
et l'horloge, puis publie une commande avec le permis neuf. La commande
et le reçu gardent la disposition de l'ABI 3. Un reçu à l'ancien permis
laisse la commande en attente. Le même effet peut être réglé avec le
reçu correct. Une nouvelle proposition pendant cette attente n'émet
aucune commande. Le raccord garde O(1) métadonnées et utilise les quotas
existants pour la préparation physique.

Un refus de raccord, une observation périmée ou une permission révoquée
laissent l'autorité engagée jusqu'au reçu d'arrêt. À ce point, le noyau
libère le détail et l'hôte peut engager une opération distincte de
recalcul. Le binding qualifie ici le raccord et l'arrêt. Le
[départ régional après arrêt](#java-regional-restart) reprend ce reçu.
[Detour, suivi de corridor](https://recastnav.com/classdtPathCorridor.html) ·
[Fraichard et Asama, sûreté du mouvement](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, identification des effets et reçus](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf).

Le contrat C vérifie qu'un successeur préparé seul ne publie pas de
frontière ni d'effet. Java applique un petit écart au reçu Ground et
observe un écart Volume après le reçu. Les deux scénarios récupèrent
le suffixe jusqu'à l'arrivée, avec refus de l'ancien permis et règlement
du bon reçu. Un écart hors de portée, une observation périmée et un refus
du permis par l'hôte se terminent chacun par un arrêt observé et la
libération des deux fenêtres. Les neuf contrats C, le contrat régional
Java et les sept contrats natifs de transfert et de renouvellement
sont rejoués sur Windows et Linux. Le paquet Windows rejoue les mêmes
scénarios régionaux. L'audit de nommage couvre 328 fichiers depuis les
bases du noyau et du binding. Les 66 autres fichiers sont hors de ces
bases, dont les quatre fichiers du banc de comparaison des bindings.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-regional-restart"></a>

## Départ régional après un arrêt observé — T117

`rgnRegionalExecutionStopped` et `GroundExecution.regionalStop` lisent
l'observation arrêtée et le but abstrait retenu par le plan. Le plan
conserve l'identifiant du propriétaire de topologie et l'état du but
en O(1). La fenêtre et le guide peuvent déjà avoir été libérés. L'autorité
précédente reste empruntée jusqu'au raffinement. Un reçu incertain laisse
le départ indisponible.

Les méthodes `refineFromStop` et `refineGeometryFromStop`, ainsi que leurs
équivalents C, prennent le premier pas d'un guide préparé explicitement
avec son propre grant. Le binding compare
le but et son propriétaire avec ceux du plan précédent. Le builder
commun vérifie le corps et le reçu avant d'acquérir une région. Il
reprend le détail déclaratif ou Ground/Volume par les mêmes providers.
Les IDs du but doivent rester stables dans la topologie hôte.

Le départ canonique reprend l'ancre si elle est l'état complet observé.
Hors ancre, un mouvement déclaré relie l'arrêt à l'ancre. Dans un monde
édité, l'hôte doit fournir une observation fraîche du même corps libre,
au même état arrêté. Le raccord est alors vérifié par le nouveau monde.
Le plan garde O(1) métadonnées et prépare au plus une phase supplémentaire
sous son grant explicite. Une collision rend la fenêtre candidate.
La nouvelle autorité prend une identité distincte, puis sa première
proposition vérifie la fraîcheur du départ. L'ABI 3 reçoit des symboles
et structures supplémentaires sans changer les structures existantes.
[Botea et al., guide et raffinement local](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[Koenig et Likhachev, recalcul depuis le départ courant](https://publications.ri.cmu.edu/d-lite) ·
[OMPL, validation du raccord](https://ompl.kavrakilab.org/stateValidation.html).

Le contrat C lit l'arrêt confirmé après restitution des fenêtres. Le
banc Java repart sur l'ancre Ground et depuis une pose Volume hors ancre
après une édition. Il vérifie le reçu incertain, les refus de corps,
de but et de fraîcheur avant chargement, le refus physique du raccord,
et les contrôles de la nouvelle autorité. Les deux parcours ferment
l'ancien plan et le nouveau guide avant d'atteindre le but observé.
Les neuf contrats C, le contrat régional Java et les sept bancs natifs
de reprise passent sur Windows et Linux. Le paquet Windows rejoue le
contrat régional. L'audit de nommage couvre 328 fichiers. Les 66 autres
fichiers sont hors des bases du noyau et du binding.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-regional-repair"></a>

## Réparation d'un port régional après preuve physique — T118

`rgnRegionalRepairOpen` et `RegionalRoute.openRepair` lient le guide au
monde, au corps, à la configuration, aux révisions et à un grant cumulé.
Le raffinement déclaratif ou issu d'un provider Ground/Volume emprunte
cette vue pour une seule tentative non transférée. Une tentative prête
transfère la fenêtre au plan habituel. Le plan conserve le monde et le
grant, et le guide peut ensuite être fermé avant le reçu final.

Une recherche physique complète qui conclut `NO_PATH` laisse un handle
de preuve, après restitution de la géométrie échouée. `exclude` vérifie
la provenance de cette preuve et retire le seul triplet dirigé origine,
destination et action. Les ports parallèles restent disponibles. Les
refus de couverture ou de ressources et les preuves étrangères ou
périmées laissent les exclusions et le guide inchangés. L'hôte relance
explicitement la recherche avec `restartRepair`, sous le même grant.
Après publication d'une nouvelle topologie, la relance adopte la nouvelle
révision et retire les anciennes exclusions.

Pour F exclusions autorisées, le stockage réservé est O(F), borné en
nombre et en octets. La recherche teste l'exclusion d'un arc en O(log F)
et l'insertion prend O(F), hors coûts de recherche et de préparation
physique. Le binding conserve un guide matérialisé et une tentative à la
fois. L'ABI 3 reçoit des symboles et un record supplémentaires. Le passage
sur le port de remplacement reste soumis à l'admission de l'autorité
déjà engagée.
[Botea et al., raffinement régional](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[Dellin et Srinivasa, évaluation différée des arcs](https://arxiv.org/abs/1603.03490) ·
[Koenig et Likhachev, recalcul sous changements](https://publications.ri.cmu.edu/d-lite).

Le contrat C vérifie le port exact, la conservation des alternatives,
la durée de vie de la preuve et le grant cumulé. Le banc Java vérifie le
transfert Ground et Volume sous la même autorité jusqu'à l'arrivée
observée, les refus de preuve, les plafonds et la révision de topologie.
Les neuf contrats C, le contrat régional Java et les six bancs natifs
ciblés passent sur Windows et Linux. Le paquet Windows rejoue le contrat
régional. Le formatage est vérifié. L'audit de nommage couvre 328 fichiers
sans échec. Les 66 autres sont hors des bases utilisées.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-steering-preferences"></a>

## Préférences de steering en C et Java — T119

`rgnSteeringEvaluate` et `Steering.evaluate` passent au builder les
termes pondérés du registre natif. Les termes à poids nul restent
validés. `rgnSteeringCompose` et `Steering.compose` exposent la distance,
la tangente et le cap dans le même appel. Le cap peut suivre une cible,
la vitesse courante ou un déplacement prédit par l'hôte. Les options de
profil restent explicites, de même que l'époque et les observations.
Le rapport distingue une vitesse absente d'une vitesse nulle et donne
la révision effective de la configuration fournie. Une préférence
reste une entrée pour l'admission physique. Aucun mouvement n'est
appliqué par ces appels.

Le registre intégré est propre à chaque thread natif. Seules les
stratégies et leur état de réentrance persistent entre appels. Les clés
C sont des plages d'octets empruntées. Java encode ses chaînes UTF-8
dans l'arena confinée à l'appel. Pour N termes, M observations mobiles
et K octets de clés, Java convertit en O(N + K) et comptabilise les
octets demandés à l'arena. C++ convertit en O(N) avec O(N + M) octets
de tableaux et garde les clés empruntées. La composition convertit
dans des records locaux de taille constante. Les plafonds d'octets de
l'arena, de conversion et de scratch sont distincts. Le grant natif
compte les termes et octets de clés avant les calculs du registre.
Les coûts fixes, les objets hôtes et les métadonnées d'allocateur
sont hors de ces compteurs.

Les refus distinguent une stratégie inconnue, un axe incompatible,
une observation manquante ou périmée et les plafonds de ressources.
La [composition étendue](#java-steering-extended) ajoute les axes de
commande directe et de correction normale ainsi que les paramètres
orbitaux. L'ABI 3 reçoit des symboles et des records supplémentaires.
[Reynolds, composition et niveaux de contrôle](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[van den Berg et al., préférence et contraintes de vitesse](https://gamma-web.iacs.umd.edu/ORCA/) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les dix contrats C, le banc Java et les 82 cas natifs des familles axes,
distance relative et cibles passent sur Windows et Linux x64. Les bancs
directs couvrent les poids, la dérive cinématique, le cap, la prédiction,
les refus et les plafonds de transport. Le paquet installé Windows
rejoue aussi le banc Java. Le formatage épinglé passe. L'audit de nommage
couvre 329 fichiers sans échec, plus le nouveau contrat C vérifié avec
la base réactualisée. Les 66 autres fichiers restent hors des bases
utilisées. [Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-steering-extended"></a>

## Composition de steering étendue en C et Java — T120

`rgnSteeringComposeExtended` et `Steering.composeExtended` donnent accès
aux variantes de `SteeringComposition`. Une base linéaire peut suivre
un objectif, une orbite ou une consigne de direction, vitesse,
accélération ou freinage. Une consigne passive peut conserver un
cap indépendant. La correction normale choisit une distance au plan
ou une vitesse normale. L'orientation peut suivre l'attitude ou la
vitesse angulaire observée. Les orbites utilisent le rayon programmé,
l'ellipse et le repère mobile de l'hôte. Le rendez-vous accepte la
prédiction accélérée et son horizon de validité.

Le rapport conserve le plafond terminal effectif séparément de la
vitesse atteignable. Un plafond nul est présent, et une translation
passive est distincte d'un vecteur nul. Les refus effacent les vecteurs
et les deux sorties étendues. Le noyau valide les combinaisons d'axes,
les valeurs et les époques. L'hôte reste responsable des observations et
de l'admission du mouvement.

Le record étendu reprend les axes de T119 et le transport partage leur
décodage. En C, un tag choisit le membre de la consigne. En Java, un
type fermé par variante détermine ce tag et son payload généré. Les
records de T119 et leurs signatures sont conservés dans l'ABI 3. Le
binding emprunte les clés et les observations pendant un appel. Le
nombre d'axes et d'observations est borné par le format, donc le
décodage natif garde O(1) temps et espace temporaire hors comparaison
des clés et calcul du registre. Java compte les octets d'arena et le
grant natif comptabilise la longueur des clés avant évaluation.
Le raccord concerne la composition de préférences. Le choix de
cible avancé dispose de [résolveurs séparés](#java-steering-targets).
Les extensions du registre et l'exécution restent dans leurs
propriétaires.
[Reynolds, niveaux du steering](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[van den Berg et al., préférence et contraintes de vitesse](https://gamma-web.iacs.umd.edu/ORCA/) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les dix contrats C, le banc Java et les 46 régressions natives d'axes
passent sous Windows et Linux x64. Le banc Java exerce les six
variantes de consigne et le rendez-vous accéléré. Les deux bindings
qualifient aussi la correction normale et les orbites avec rayon
programmé et repère mobile. Le paquet Windows rejoue le banc Java.
Le formatage épinglé passe. L'audit de nommage couvre 330 fichiers
sans échec, et les 66 autres sont hors des bases utilisées.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-steering-targets"></a>

## Résolution des cibles de steering en C et Java — T121

Les huit résolveurs natifs sont accessibles en C et depuis
`Steering.targets()` en Java. Ils couvrent la prédiction accélérée et
l'interception, le point et la pose attachés à un repère, la trace
observée, le choix régional, le changement de cap exploratoire et
le tirage d'un point parmi les destinations fournies par l'hôte.
Les propositions sont indépendantes de la préparation physique.

Les cibles résolues possèdent leur position et leur mouvement. En C,
`RgnSteeringOwnedTarget` contient l'observation en ligne. L'appelant
peut passer son adresse dans `RgnSteeringTarget.motion` pendant que
le résultat reste vivant. En Java, le résultat réutilise `Target`
et `FacingObservation` après fermeture de l'arena. Le modèle
instantané conserve le repère, la révision et l'instant exacts.
Une prédiction ou interception renvoie séparément ses grandeurs
cinématiques et sa durée. Les refus d'interception et de trace ont
des diagnostics propres. Un tirage refusé rend l'offset reçu et
laisse le travail dépensé visible. L'hôte choisit quand accepter
un nouvel offset.

Les appels à taille fixe décodent en O(1). Pour N entrées, les
copies Java et C++ prennent chacune O(N) temps et octets temporaires.
Le binding contrôle le nombre et les octets avant copie et débite
N crédits natifs de conversion avant allocation. Le résolveur utilise
le même grant ensuite. Le choix régional intérieur ne consulte pas
le tableau. Le tirage d'une destination effectue ses tirages sous
grant après la copie, même si le noyau ne lit que le point choisi.
Les octets de l'arena Java et ceux du tableau C++ sont séparés.
[Reynolds, séparation des cibles et du mouvement](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[OMPL, objectifs et régions fournis par l'hôte](https://ompl.kavrakilab.org/core/goalRepresentation.html) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les dix contrats C, le banc Java et les 14 régressions natives ciblées
passent sous Windows et Linux. Le paquet installé Windows rejoue le
banc Java. Les contrats couvrent l'absence d'interception, les cibles
possédées, les listes bornées, la réutilisation en composition et la
reprise du même tirage après refus. Le formatage épinglé passe.
L'audit de nommage couvre 332 fichiers sans échec. Les 66 autres
restent hors des bases utilisées. [Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-steering-phase"></a>

## Exécution locale de steering en C et Java — T122

`rgnSteeringPreparePhase` et `Steering.preparePhase` évaluent une
composition sous le profil et le grant fournis par l'hôte. Le monde
hôte résout le point terminal puis vérifie le corps, ses contacts
et l'orientation sur tout le mouvement. Le validateur peut lire
les échantillons et enveloppes de référence via un emprunt limité
à son appel. Une enveloppe de référence couvre le centre. Le corps
orienté reste à la charge du validateur. Une preuve limitée aux
extrémités ne suffit pas. La collision, le monde périmé et les
limites conservent leurs statuts.

L'hôte fournit un modèle cubique ou une trace échantillonnée.
Le premier garde le même identifiant d'état hôte. La trace permet
de changer l'état de pose à chaque pas. Les avances échantillonnées
suivent les frontières des ticks, et le pas maximal doit en permettre
au moins un. La trace est détenue en natif sous quota après la
préparation. Pour N pas, la conversion est
en O(N) temps et octets temporaires. Le modèle conserve O(N) octets.
Le plafond de modèle couvre la conversion native et le plafond
retenu déclaré. L'arena Java et le scratch de préparation gardent
leurs limites séparées. Les appels de trajectoire dépensent le
grant du propriétaire. Le coût des vérifications physiques propres
à l'hôte est déclaré par le callback.

La réussite retourne le propriétaire d'exécution ordinaire.
La préparation et le règlement des commandes partagent le grant.
Le monde et le modèle survivent aux callbacks de préparation,
dont la durée de vie se termine au retour. Publier une nouvelle
révision physique invalide les commandes encore à proposer sous
l'ancienne preuve. L'autorité engagée reste à régler par les
reçus ou l'interruption existante. Le résultat couvre une phase
avec locomotion active et libération observée. Les modèles
passifs et la coordination demandent leurs preuves dédiées.
[Reynolds, séparation steering et locomotion](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[Redon et al., contrôle continu entre poses](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les onze contrats C, le banc Java et les huit régressions natives
ciblées passent sur Windows et Linux. Le paquet Windows rejoue le
banc Java. Les essais emploient une trace orientée sur support et
en volume, avec collision au milieu de la trace, preuve partielle,
révision périmée, quota et fin d'emprunt. Le banc Java exerce aussi
l'arrêt confirmé. Le formatage épinglé passe. L'audit de nommage
couvre 335 fichiers sans échec. Les 66 autres restent hors des
bases utilisées. [Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-path-following"></a>

## Suivi de guide et raccord local en C et Java — T123

Les ouvertures Ground et Volume acceptent des options de lissage et
de suivi linéaire. Le résolveur natif valide puis possède les poids
sous quota. Le suivi est admis sur un Plan ou une Session par une
demande explicite. Les autres options de construction gardent leur
chemin habituel.

`rgnFollowingGuide` et `followingGuide()` exposent la révision du
guide courant et l'épisode de recherche de la Session. Après un
lissage publié, l'hôte demande les nouvelles permissions pour ce
guide. Les indices de phases désignent des modèles déjà détenus
par le guide. Les clôtures sont des indices de jonction. Le noyau
valide les modèles distincts, les clôtures et le budget. Un guide ou
épisode périmé est refusé avant conversion native des permissions.

L'admission rapporte la politique installée et l'état d'exécution
séparément. Sur Plan, le travail de préparation de la politique est
distinct du grant d'exécution déjà détenu. Sur Session, le grant
fourni suit l'autorité adoptée. Une déviation observée à une
frontière peut déclencher un raccord sous la même autorité et sous
le même budget. Une clôture ou un obstacle peut entraîner une demande
d'arrêt. La libération est confirmée par le reçu. Une nouvelle
recherche depuis l'arrêt passe par le propriétaire de planning.

Pour M modèles autorisés et F clôtures, la conversion du binding
consomme O(M + F) crédits et octets temporaires, sous limites.
Les modèles et le registre sont partagés. Les K poids et la clé
du profil ont leurs propres quotas à l'ouverture. La mémoire de
la politique est rapportée par le noyau. Le raccord couvre le suivi
linéaire. Les axes orientés et la coordination gardent leurs
contrats propres.
[Macenski et al., suivi régulé de trajectoire](https://arxiv.org/abs/2305.20026) ·
[Detour, ajustement local du corridor](https://recastnav.com/classdtPathCorridor.html) ·
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les onze contrats C, le banc Java et les 14 régressions natives
ciblées passent sous Windows et Linux. Le paquet Windows rejoue
le banc Java. Le Plan Ground et la Session Volume observent un
raccord et une arrivée sous la même autorité. Les bancs vérifient
également le refus sur clôture ou obstacle jusqu'au reçu d'arrêt.
Java exerce les permissions périmées après lissage et l'épisode
périmé. Le formatage épinglé passe. L'audit de nommage couvre
337 fichiers sans échec. Les 66 autres sont hors des bases utilisées.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-oriented-following"></a>

## Suivi orienté du guide en C et Java — T124

`rgnGroundPlanWithOrientedFollowing` et ses variantes Volume et
Session ouvrent le propriétaire existant avec un profil orienté.
En Java, les planners exposent `openWithOrientedFollowing` et
`openSessionWithOrientedFollowing`. La demande de suivi garde
les permissions, la révision du guide et l'épisode de T123.
Le résolveur de configuration possède les clés et les poids.
Une stratégie linéaire absente garde la translation du guide.
La composition avec suivi linéaire pondéré suit les règles
natives du cap indépendant.

Le monde courant fournit le corps, sa version et son repère,
le cap observé, les cibles et la prévision éventuelle. Le noyau
compose la préférence et vérifie sa fraîcheur avant de demander
une extrémité de phase à l'hôte. Les stubs de la Session suivent
la durée de vie du propriétaire, indépendamment du snapshot
de recherche. Le modèle cubique peut échantillonner la pose
par une fonction pure de la révision, de la phase et du temps.
Avec des identifiants égaux aux deux extrémités, la pose reste
constante. Les bornes cubiques couvrent la translation.
La certification du corps orienté et de ses contacts sur
toute la phase appartient au validateur du monde courant.

Chaque observation de steering et requête de pose transporte
O(1) valeurs, avec les crédits déclarés par l'hôte. Le validateur
Java réutilise deux tampons fixes sous son quota de conversion.
Le jeton de trajectoire expire au retour du validateur et
reste inaccessible pendant une requête imbriquée. Les commandes
et les reçus passent par l'autorité existante. La reprise
orientée après écart et le suivi avec évitement coordonné
restent hors de ce lot.
[Reynolds, séparation du steering et de la locomotion](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[Macenski et al., suivi avec prévision locale](https://arxiv.org/abs/2305.20026) ·
[Redon et al., collision pendant un changement de pose](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, callbacks jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les quatre contrats C ciblés, le banc Java et les 43 régressions
du noyau passent sous Windows et Linux. Le paquet installé Windows
rejoue le banc Java. Le Plan Ground valide le cap indépendant
et la Session Volume le cap sur prévision hôte. Les deux passent
du premier effet à l'arrivée observée sous la même autorité.
Java vérifie la concordance entre la pose rejouée par l'hôte et
la référence native. Les refus couvrent la version périmée,
la collision pendant la rotation et le quota de conversion.
Le banc C vérifie qu'un jeton ne peut servir ni dans une requête
récursive de pose ni après la sortie du validateur. Le formatage
épinglé passe. L'audit de nommage couvre 340 fichiers sans
diagnostic. Les 66 autres sont hors des bases utilisées.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-shared-avoidance"></a>

## Voisinage partagé du suivi orienté en C et Java — T125

`rgnAvoidanceSnapshotBuild` et `AvoidanceSnapshot.build` construisent
une population immuable avec couverture, repère, horizon, fenêtre de
fraîcheur et bornes physiques explicites. Les indices sont ceux de
cet instantané. Les preuves de groupe et le nouvel instantané
utilisent la même conversion native et le même constructeur d'index.
Pour A acteurs, la conversion ajoute O(A) temps et mémoire temporaire
aux coûts du constructeur natif. Le rapport compte le propriétaire,
les allocations résidentes et le pic sous un seul quota natif. Le
binding Java borne séparément son encodage.

Les ouvertures C `WithAvoidingFollowing` et l'option Java d'évitement
fixent les limites propres au suivi. `rgnExecutionProposeAvoiding`
et `proposeAvoiding` empruntent le même instantané depuis plusieurs
autorités sur le thread propriétaire. Le coût de transport est O(1)
par proposition, sans recopie d'index. Le noyau facture à chaque
autorité ses requêtes, essais et balayages. Un plan de vitesse
optionnel exprime une contrainte de l'hôte, par exemple l'absence
de vitesse verticale pour un appui Ground horizontal.

Le noyau vérifie l'observation exacte et l'attestation d'enveloppe
sur le corps orienté. Les voisins sans permis restent indépendants.
La préférence projetée est soumise à la faisabilité et au balayage
physique avant le départ ou la transition. Une fois la phase admise,
les pas rejouent sa référence. L'hôte reste responsable de signaler
une rupture des garanties de la phase et de traiter le reçu d'arrêt.
Les échanges de permis réciproques et la résolution de congestion
restent des lots distincts.
[Fiorini et Shiller, vitesses admissibles](https://www.ariel.ac.il/sites/shiller/papers/fiorini98motion.pdf) ·
[Van den Berg et al., projection ORCA](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[Redon et al., preuve continue](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les cinq contrats C, le banc Java et les 76 régressions natives
ciblées passent sous Windows et Linux. Le paquet installé Windows
rejoue le banc Java. Un Plan Ground et une Session Volume empruntent
le même instantané pour préparer deux commandes sous des autorités
distinctes avec un voisin dont seule la position est connue.
Les deux hôtes valident les phases orientées et observent les reçus
de départ et d'avance. Après fermeture de l'instantané, la phase
déjà admise peut s'exécuter. Une observation périmée et une attestation
d'enveloppe manquante à la jonction imposent l'arrêt jusqu'au reçu.
Les contrats C exercent aussi le refus faute de couverture et
les plafonds. Le formatage épinglé passe. L'audit de nommage couvre
342 fichiers sans diagnostic.
Les 66 autres sont hors des bases utilisées.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-phase-permit"></a>

## Permis de phase et reçus des pairs en C et Java — T126

`rgnExecutionProposeDetailed` et `GroundExecution.proposeCoordinated`
peuvent emprunter l'instantané de T125 et une preuve de pairs ordonnée
par index. Les références aux exécutions de pairs servent à lire
leurs engagements appliqués. Le binding compare le corps, la version,
l'exécution et le numéro de reçu. Le noyau vérifie ensuite les
observations de l'instantané, la durée, le repère, les marges et
la séparation sur la phase. Les voisins sans preuve restent
indépendants.

Pour P pairs, la conversion ajoute O(P) travail et mémoire temporaire.
Elle réserve trois tableaux sous un quota commun et ne conserve
aucune référence d'engagement après le retour. Le rapport détaillé
sépare les crédits et le pic de conversion du travail de phase,
imputé au grant de l'exécution. Java borne aussi la taille des
données de transport avant d'encoder les pairs.

Les effets coordonnés sont lus via la proposition détaillée
jusqu'à la fin de la phase, y compris les avances et l'arrêt.
L'identité de coordination reste distincte des deux révisions
régionales. La décision de protéger l'engagement et d'appliquer
la commande appartient à la transaction hôte. Après application,
`rgnExecutionAcknowledgeCoordinated` et le reçu Java transmettent
l'écho confirmé. Un écho absent ou divergent garde l'effet en
réconciliation. Le binding laisse à l'hôte la protection du
programme du pair et l'arbitrage de sa libération physique.
[Van den Berg et al., réciprocité et observations](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[Phillips et Likhachev, occupation dans le temps](https://publications.ri.cmu.edu/sipp-safe-interval-path-planning-for-dynamic-environments) ·
[Redon et al., balayage continu](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, transport FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les cinq contrats C, le banc Java et les 52 régressions natives
ciblées passent sous Windows et Linux. Le paquet installé Windows
rejoue le banc. Ground et Volume exercent un pair engagé et un
voisin indépendant, le balayage orienté et les avances simultanées
jusqu'à la jonction. Le banc vérifie le refus de la version de
population, de l'observation ou du reçu de pair périmé, de l'index
dupliqué et des quotas. L'écho absent ou incorrect bloque le même
effet jusqu'au reçu corrigé. Le reçu d'arrêt libère l'autorité.
Le formatage épinglé passe. L'audit de nommage couvre 344 fichiers
sans diagnostic. Les 66 autres sont hors des bases utilisées.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-permit-protection"></a>

## Protection du permis chez l'hôte en C et Java — T127

`rgnPermitProtectionCreate` et `PermitProtection.open` possèdent
une registration native sur le thread appelant sous un plafond
d'octets. Le handle contient l'état, l'identité et les données
fixes du permis. Une offre emprunte uniquement les métadonnées
de T126. Les preuves des pairs et leur vérification physique
restent sous la responsabilité de l'hôte.

Pour le premier effet, le binding sélectionne la commande
native encore en attente par son identité d'exécution et sa
séquence. L'hôte vérifie l'observation, les preuves des pairs
et ses autres conditions, puis engage le permis dans la
même transaction que l'application physique. Le transport
utilise O(1) temps et espace par opération. La vérification
du premier effet facture le crédit natif au quota fourni.
Le rapport expose l'état et la borne de protection.

Une révocation d'offre ramène la registration à l'état libre.
Une révocation après le premier effet la place en retrait
et conserve la protection. La libération nominale utilise
l'avance terminale en attente et l'observation physique avant
son acquittement, avec des tolérances fournies par l'hôte.
Pour libérer après freinage, l'hôte certifie et applique le
repli conjoint puis présente le reçu exact de l'arrêt en
attente. L'arrêt vérifié et l'exécution partagent le décodage
du reçu. L'échéance, un reçu incertain ou des métadonnées
incohérentes ne libèrent pas la protection. La clôture exige
l'état libre.
[Gray et Cheriton, droits bornés dans le temps](https://web.stanford.edu/class/archive/cs/cs240/cs240.1056/readings/89-leases.pdf) ·
[Phillips et Likhachev, occupations temporelles](https://publications.ri.cmu.edu/sipp-safe-interval-path-planning-for-dynamic-environments) ·
[Redon et al., balayage physique](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Les cinq contrats C, le banc Java et les 60 régressions natives
ciblées passent sous Windows et Linux. Le paquet installé Windows
rejoue le banc. Ground et Volume vérifient la protection avant
l'effet, la révocation après application et la clôture après la
frontière réellement observée. Le banc Java vérifie les deux
freinages dans le monde physique et contre le voisinage, puis
confirme le reçu coordonné. Une séquence ou une observation
divergente, un reçu incertain, un écho manquant et un état de
mouvement incohérent sont refusés. Les quotas de création et
de premier effet sont exercés. Le formatage épinglé passe.
L'audit de nommage couvre 345 fichiers sans diagnostic.
Les 66 autres sont hors des bases utilisées.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-session-group-proof"></a>

## Preuves de groupe entre Plan et Session en C et Java — T128

Un Plan et une Session peuvent participer au même départ ou freinage
synchrone. Le départ emprunte la commande en attente. Le freinage
emprunte l'engagement établi par le reçu appliqué. Les deux vérifient
la révision du monde d'exécution, qui peut évoluer indépendamment du
graphe de planning d'une Session. Chaque autorité conserve sa séquence
et reçoit le résultat physique qui lui correspond.

Le transport sélectionne le propriétaire en O(1) par membre, sans
copie de trajectoire ni allocation par accès. Le balayage physique,
l'index de voisinage et leurs quotas conservent les mêmes coûts.
Le départ reste limité aux phases uniques de même durée sans impulsion
ni permis attaché. Le freinage utilise les bornes fournies par l'hôte
sur un horizon commun. L'hôte compare les observations exactes et
publie les effets du groupe dans sa propre transaction. Un reçu
inconnu garde la clé de publication jusqu'à son règlement.
[Herlihy et Wing, observations et effets atomiques](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Redon et al., vérification continue](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[Fox, Burgard et Thrun, trajectoires permettant l'arrêt](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance).

Les bancs C et Java associent un Plan Ground à une Session Volume et
vérifient le départ, le freinage physique et les reçus des deux membres.
Ils exercent un reçu inconnu de la Session, les anciennes séquences,
la couverture et les quotas. Une publication du seul monde physique
de la Session invalide la preuve suivante et préserve les commandes
en attente pour que l'hôte règle leurs reçus.

Les cinq contrats C, le banc Java et les 32 régressions natives de
coordination et d'exécution passent sous Windows et Linux. Le paquet
Windows installé rejoue aussi le banc mixte. Le formatage épinglé
passe. L'audit de nommage couvre 345 fichiers dans 204 unités de
compilation. Les 66 autres fichiers restent hors des bases utilisées.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="java-shared-group-population"></a>

## Voisinage partagé entre preuves de groupe en C et Java — T129

`rgnVerifyGroupStartWithSnapshot` et `rgnVerifyGroupStopWithSnapshot`,
ainsi que les surcharges Java de `GroupStart.verify` et `GroupStop.verify`,
empruntent l'instantané immuable de T125 sur son thread propriétaire.
Le monde, la population et le repère attendus sont comparés en O(1).
Chaque preuve conserve les contrôles de membre et de séparation continue
de la forme brute. Les observations, l'horloge et la durée doivent toujours
correspondre. Quand les observations changent, par exemple entre le départ
et un freinage ultérieur, l'hôte construit l'instantané du nouvel état.
La comparaison avant publication et le règlement des reçus restent chez
l'hôte.

Pour G membres, la forme avec handle prépare O(G) vues et données FFM,
plus le travail et la mémoire du balayage sous les quotas de la tentative.
Elle emprunte en O(1) les A observations et l'index déjà comptés au quota
de construction. La forme brute conserve son API et reconstruit ses
observations et son index dans chaque appel. Un cache partagé implicite
aurait imposé une durée de vie supplémentaire et un mécanisme d'invalidation.
[Karras, coût de construction d'un index spatial](https://research.nvidia.com/publication/2012-06_maximizing-parallelism-construction-bvhs-octrees-and-k-d-trees) ·
[Herlihy et Wing, validation et effets atomiques](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Redon et al., vérification continue](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, génération des bindings FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

Sur le banc Java à 66 acteurs, un Plan Ground et une Session Volume
sont membres et 64 observations indépendantes sont hors de leur voisinage
utile. Quatre preuves de départ sont comparées sous la même révision,
puis quatre preuves de freinage sous la révision de l'arrêt. Les totaux
partagés incluent la création d'un instantané par série. Les octets sont
les allocations natives facturées, hors FFM, piles et métadonnées de
l'allocateur. Les crédits ne mesurent pas le temps CPU.

| Série Windows et Linux | Travail brut | Travail partagé | Création | Pic brut | Pic total partagé | Résident | Pic temporaire par preuve partagée |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Départ | 8 668 | 2 533 | 2 045 | 33 448 | 33 624 | 19 368 | 216 |
| Freinage | 8 380 | 2 284 | 2 032 | 33 448 | 33 624 | 19 368 | 1 256 |

Le pic total partagé est le maximum entre la création et la somme du
résident et du pic de la tentative. Sur ce banc, il est atteint pendant
la création et dépasse le pic brut de 176 octets. La réutilisation réduit
le travail cumulé et évite de refaire les allocations d'index. Les
contrats exercent la parité physique, la couverture, les quotas d'appel,
la révision du monde physique d'une Session et les refus d'observation
ou de reçu périmés. Java vérifie aussi l'accès hors thread et après
fermeture. Les cinq contrats C, le banc Java et 27 régressions natives
de coordination passent sur les deux plateformes. Le paquet Windows
rejoue le banc et le formatage épinglé passe. L'audit de nommage couvre
345 fichiers sans diagnostic dans 204 unités de compilation. Les 66
autres fichiers sont hors des bases utilisées.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="minecraft-volume-server"></a>

## Parcours Volume observé sur Paper — T97

Le banc Paper 26.1.2 build 74 calibre un mannequin mobile à gravité
neutralisée. Les consignes de vitesse déplacent réellement le corps de
0,125 bloc par axe sur un tick. Une consigne horizontale de 0,6 bloc
contre un mur est limitée à 0,2 bloc par le moteur, qui arrête la
hitbox de 0,6 × 1,8 × 0,6 bloc sur la face. Le tick de maintien confirme
une position fixe et une vitesse nulle. Le banc utilise le déplacement
observé comme vitesse de la phase, car la vitesse Paper de fin de tick
contient aussi le frottement. Le pilote vérifie les deux mesures avant
de libérer le corps. Neutraliser la gravité d'un ArmorStand désactive
sa physique dans le build épinglé. Une téléportation ne permettrait
pas d'exercer cette réponse au contact.
[Mannequin Paper](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Mannequin.html) ·
[Paper, fin de tick](https://jd.papermc.io/paper/26.1.2/com/destroystokyo/paper/event/server/ServerTickEndEvent.html).

La capture immuable de blocs pleins et d'air est commune à Ground et
Volume. Le provider sparse interroge les occupations locales et le
validateur examine le volume balayé avec la hitbox et sa marge.
Les faces en contact sont conservées. Les trajectoires à jeu nul
peuvent être refusées par cette approximation conservative. Le banc
cherche dans un cube de 16 blocs de côté et capture deux blocs de
plus par face pour couvrir la hitbox au bord du cube. Quatre chunks
sont chargés par des tickets du plugin, libérés après le banc.
Le premier essai de mur étanche avait répondu `MISSING_DATA` faute
de cette marge. Le scénario de couverture incomplète retire
explicitement une bande de la capture.

Un scan examine au plus C cellules pour une requête couvrant C
cellules. Il facture une unité par lecture, utilise O(1) de mémoire
temporaire et arrête la classification dès que les deux occupations
sont établies. Ground et Volume réutilisent le pilote de ticks
et les mêmes reçus natifs. Le pilote Ground conserve les vérifications
d'appui et la commande horizontale. Volume mesure les trois axes sans
appui. La qualification cible des blocs pleins et un mannequin sous
le contrôle d'un serveur isolé. Les formes partielles, les acteurs
mobiles externes et le vol du joueur connecté ont des qualifications
distinctes.
[Hornung et al.](https://www.arminhornung.de/Research/pub/hornung13auro.pdf) ·
[Hart, Nilsson et Raphael](https://ai.stanford.edu/~nilsson/OnlinePubs-Nils/PublishedPapers/astar.pdf).

Sous Windows et Linux x64, le détour atteint la cote 94,05567 au-dessus du
mur qui finit à 89. Les neuf phases arrivent à (22,00041, 84,00154,
16,00165) après 1 080 effets physiques sous une autorité. Le mur
étanche, la capture incomplète et le plafond de cellules sont
refusés avec `NO_PATH`, `MISSING_DATA` et `MEMORY_LIMIT`, sans
effet physique. L'interruption libère l'autorité au tick 31 et la
position reste fixe pendant trois ticks sans nouvelle consigne.
Les contrats Java hors serveur vérifient aussi les coordonnées
locales, l'immuabilité de la capture, les contacts de face et le
refus sur crédits épuisés. Les sept tests Python vérifient le
protocole du lanceur, dont la présence des calibrations et du trajet.
Les six parcours Ground et les huit scénarios groupés qui partagent
le pilote passent également sous Windows et Linux x64.
[Portée des tests](../tools/test/DEVELOPMENT.md).

<a id="minecraft-mixed-server"></a>

## Transitions Ground–Volume observées sur Paper — T98

Le banc Paper 26.1.2 build 74 utilise le même mannequin à gravité
neutralisée pendant le trajet. La calibration exerce quatre ticks
réels. Le premier descend de 0,6 bloc sans appui. Le second est
tronqué à 0,4 bloc par le sol et Paper confirme l'appui à y=80.
Le déplacement horizontal suivant conserve l'appui sans déplacer
le corps verticalement. Une demande ascendante de 0,125 bloc
quitte ensuite ce support.

`MixedPlanner` partage la capture des blocs et l'autorité du pilote.
Dans le trajet mixte, Ground vérifie le support étiqueté sous chaque
cellule du balayage dans sa boucle existante. Le banc Ground
historique conserve l'admission de son seul support observable.
Le premier raccord l'avait ouverte aux autres supports et le
cas de réouverture coûtait 4 277 887 crédits sur Windows. Avec la
restriction rétablie, le même cas revient à 552 608 crédits sous
Windows et Linux, au niveau mesuré avant T98.
Les ports relient un état sur support
et un état libre. Leur balayage exclut le contact exact avec la face
validée et vérifie tout recouvrement intérieur au-dessus. Le
raccord depuis la pose observée accepte une correction horizontale
bornée par la tolérance de position. La réception demande une
petite avance normale que Paper tronque sur la face vérifiée.
Le reçu distingue le déplacement du tick de la vitesse normale
post-impact utilisée par la phase suivante. Deux plans séparés
auraient laissé ces frontières entre deux autorités.
[LaValle, planification hybride](https://msl.cs.uiuc.edu/~lavalle/planning/book.pdf) ·
[Detour, liens explicites](https://github.com/recastnavigation/recastnavigation/blob/main/Detour/Include/DetourNavMesh.h) ·
[Paper, contrats d'entité](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Entity.html).

Sous Windows et Linux x64, le guide de cinq phases quitte l'appui au
tick 122 avec un déplacement vertical mesuré de 0,003296 bloc
sur ce tick. Il retrouve le support 71 au tick 480 avec une
vitesse normale nulle et arrive à (12,49835, 80, 8,5) au tick 600.
Les deux ports conservent le même propriétaire et la même révision
du monde. Les 600 déplacements réglés se terminent au reçu 605.
Une obstruction au-dessus du départ donne `NO_PATH` après un
balayage de port en collision. Une case de réception sans support
est refusée avant l'ouverture du plan. Les deux refus publient
zéro déplacement. Le banc couvre des ports quasi verticaux,
des blocs pleins et une horloge serveur isolée.
Les sept scénarios mixtes, le contrat Java `MixedContract`, les
contrats du plugin et les régressions Ground, groupe et Volume
passent sous Windows et Linux x64. Les huit tests Python vérifient
le protocole du lanceur.
[Portée des tests](../tools/test/DEVELOPMENT.md).

## Validation T03 — cinq catégories

1. Graphe Gradle à un sous-projet utile ; consommateur C++20 compilé et CTest
   réussi sous Windows/GCC 13.1 et Linux/GCC 13.3.
2. Package installé et consommateur CMake externe compilé/exécuté sur les deux OS,
   sans Gradle ni réglage manuel du standard C++ dans ce consommateur.
3. Même cache réutilisé sans propriétés de toolchain : Ninja annonce aucun travail.
4. Outil explicitement invalide refusé ; cache et binaire valides gardent leurs SHA.
5. Clean borné : sentinelle et package/consommateur hors propriétaires conservés ;
   les seuls dossiers de sortie possédés disparaissent et le build est restauré.

Le refus initial MinGW est retenu : le répertoire du compilateur manquait dans
l’environnement de la configuration/build. Le correctif propage le même contexte
aux trois étapes ; le cache refusé a été réutilisé. Un premier lancement PowerShell
avait aussi découpé une propriété non citée, avant toute compilation native.

Les journaux et identités des sources sont conservés dans
[l’archive de preuves](evidence/build-foundation.zip). Le relevé local après les
premiers essais comptait moins de 1 Mo d’objets/caches kernel et environ 0,5 Mo
de validation avant installation Linux ; ce n’est pas un plafond de produit.

## Limites

Ce lot ne livre aucune recherche, mouvement, avoidance, ABI C, Java ou Studio.
Il ne qualifie ni la mémoire d’un futur solveur ni ses performances. Le cache
de configuration Gradle et les plateformes non exécutées ne sont pas qualifiés.
La CI est câblée pour ce même contrat ; son existence ne prouve pas son passage.

<a id="java-robotics-dsl-control"></a>

## Première demande fluide et contrôle Java — T139

Le C++ accepte `agent(body).from(initial).goal(terminal)` dans
`NavigationBuilder::open`. Le builder doit déjà connaître le corps,
le monde, le profil et la source. Une demande incomplète ou attribuée
à un autre corps refuse avant la préparation. Les états de départ
et d'arrivée appartiennent à la demande. Le plan est le propriétaire
existant. Le transport C de Ground, Volume, mixte et graphe déclaré
ouvre ces demandes par `finishPlanning` et par le même chemin natif.

```cpp
auto prepared = navigation.body(body, world)
    .configuration(profile)
    .open(agent(body).from(observedStart).goal(goal), requestRevision, budget, memory);
```

Dans cet exemple, `navigation` possède déjà la sélection du
provider Ground et du registre de recherche. `profile` vient du
résolveur natif existant.

La façade `rgn.dsl` prépare une demande Ground typée. `resolve` crée un
profil natif avec un catalogue nommé et une sélection explicite. Il
résout les mouvements, la recherche et les options de lissage/suivi
une fois. Le monde fourni par l'hôte conserve sa géométrie jusqu'à la
fin de l'ouverture synchrone. La chaîne renvoie `GroundPlanner.Plan`,
avec les mêmes commandes et obligations de fermeture que le
constructeur direct.

```java
try (var profile = GroundProfile.profile()
        .movements(namedCatalogue, selectedKeys)
        .routing(routing)
        .smoothing(smoothing)
        .following(following)
        .limits(limits)
        .resolve(planner, profileRevision, catalogueRevision, setupLimits);
    var plan = navigation.agent(body).usingProfile(profile).in(world)
        .from(observedStart).goal(goal).open(requestRevision, host)) {
    var report = plan.advance(maximumExpansions);
    // Le pilote peut poursuivre, inspecter, annuler, lisser ou admettre le plan.
}
```

### Matrice initiale du contrôle

| Opération | Propriétaire C++ | Transport C | Contrôle Java |
| --- | --- | --- | --- |
| Ouvrir, avancer, inspecter une phase | `NavigationBuilder`, `NavigationPlan` | `rgnGroundPlanWithOptions`, `rgnPlanAdvance`, `rgnPlanPhase` | `GroundNavigation.Request.open`, `Plan.advance`, `Plan.phase` |
| Préparer et publier un lissage, y compris une passe hôte | `NavigationPlan::smooth` | `rgnPlanSmoothingRevision`, `rgnPlanSmooth`, `rgnPlanSmoothWithHost` | `Plan.smoothingRevision`, `Plan.smooth` |
| Admettre une exécution ou un suivi révisé | `NavigationPlan::execution`, `NavigationPlan::follow` | `rgnExecutionAdmit`, `rgnFollowingGuide`, `rgnFollowingAdmit` | `Plan.admit`, `Plan.followingGuide`, `Plan.follow` |
| Proposer, échantillonner, régler un reçu et demander un arrêt | `MovementExecution` | `rgnExecutionProposeDetailed`, `rgnExecutionSample`, `rgnExecutionAcknowledge`, `rgnExecutionInterrupt` | `GroundExecution.propose`, `samplePending`, `acknowledge`, `requestInterruption` |
| Publier, réparer et réancrer une session depuis l'arrêt | `NavigationSession` | `rgnSessionPublishWorld`, `rgnSessionRepairFrom`, `rgnSessionReanchorFromStop` | `NavigationSession.publishWorld`, `repair`, `reanchorFromStop`, API directe |
| Détruire le handle | `NavigationPlan`, `NavigationSession`, `MovementExecution` | `rgnPlanDestroy` | `Plan.close`, `NavigationSession.close`, refus tant que l'autorité demeure incertaine |
| Annuler un plan en gardant un handle consultable | `NavigationPlan::cancel` | `rgnPlanCancel` | `Plan.cancel`, rapport et fermeture séparée |
| Résoudre et réutiliser un profil natif partagé | `MovementCatalogueBuilder`, `NavigationConfigurationBuilder` | `rgnGroundProfileCreate`, `rgnGroundProfileOpen`, `rgnGroundProfileDestroy` | `GroundProfile.Builder.resolve`, `GroundProfileHandle`, `Request.usingProfile` |

Les opérations de groupe, les reprises régionales, les stratégies
avancées et leurs callbacks gardent leurs API directes. Leur raccord
fluide et la matrice détaillée par domaine restent à réaliser.
[Conception fluent de Fowler et Evans](https://martinfowler.com/bliki/FluentInterface.html) ·
[ROS 2 Actions, cycle d'une demande](https://design.ros2.org/articles/actions.html) ·
[OpenJDK, cycle de vie FFM](https://openjdk.org/jeps/454) ·
[OpenJDK, génération jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

`Plan.cancel()` délègue au noyau avant admission. En cours de recherche
ou après préparation, le plan passe à `CANCELLED`, retire ses phases et
conserve son compteur de travail. Un second appel conserve le même
état. Un plan déjà en échec conserve son diagnostic. Le handle reste
consultable jusqu'à `close()`. Après transfert, le pilote utilise
`GroundExecution.requestInterruption()` pour demander l'arrêt à
l'autorité active. Les sessions incrémentales et régionales conservent
leurs commandes propres.

Le symbole `rgnPlanCancel` et l'état `rgnCancelled` étendent l'ABI 3.
Les valeurs et structures existantes restent stables. L'appel C renvoie
`rgnReady` lorsque la commande a été traitée et écrit l'état réel du plan
dans le rapport. Le nouveau contrôle Java exige une bibliothèque qui
exporte le symbole. Le noyau garde les décisions de cycle de vie, et le
binding transmet le rapport à travers les appels générés.
[ROS 2 Actions, cycle et annulation](https://design.ros2.org/articles/actions.html) ·
[C++ Core Guidelines, interfaces et propriété](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) ·
[OpenJDK, transport FFM](https://openjdk.org/jeps/454).

Le profil natif est confiné au thread qui l'a créé. Après ouverture,
chaque plan possède sa configuration et partage les tables immuables
de mouvements et de suivi. Fermer le profil libère son handle et les
plans déjà ouverts continuent, y compris pour le lissage et les reçus.
Une nouvelle ouverture fournit corps, géométrie, états, révisions de
monde et de demande, budget de recherche et callbacks hôte. Les
révisions de catalogue et de profil ainsi que les quotas de préparation
sont explicites. L'espace temporaire de conversion et les deux tables
de mouvements ont des plafonds distincts. `setupWork()` rapporte le
travail de résolution séparément du compteur de chaque plan. Le profil
ne conserve aucun callback ni maillage.

Le handle opaque exprime la durée de vie native. Le modèle alternatif
qui reconvertit les entrées par ouverture reste accessible via `build()`
et le constructeur direct. Les trois symboles du profil étendent l'ABI 3.
Cette tranche concerne les mouvements déclaratifs Ground avec une durée
de génération par entrée, le lissage et le suivi linéaire. Les options
orientées et l'évitement avec observations hôtes restent pilotables par
leurs API directes.
[C++ Core Guidelines, propriété partagée explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r21-prefer-unique_ptr-over-shared_ptr-unless-you-need-to-share-ownership) ·
[Oracle, mémoire et thread propriétaire des arènes](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[SQLite, exemple de préparation distincte des appels](https://www.sqlite.org/c3ref/stmt.html).

Les cinq catégories C++ et huit catégories C ciblées passent sur
Windows et Linux. `journeys` et `resources` passent aussi sous ASan
et UBSan Linux. `GroundContract` et `SteeringContract` passent via
les bibliothèques recompilées sur les deux plateformes. Le même
profil Ground ouvre deux plans et retrouve la phase native de
durée 2 pour 236 352 crédits, avec des callbacks hôtes. Le suivi
exerce le lissage, l'admission explicite et l'arrêt observé.
Les déclarations Linux ont été régénérées depuis l'en-tête
courant avec OpenJDK jextract 25, puis les sources Java ont été
compilées et testées dans un dossier temporaire. Le paquet Linux
préexistant n'a pas servi à ce rejeu. Pour l'annulation, les huit
catégories C et les deux suites JVM ont été rejouées sur Windows et
Linux, avec génération FFM OpenJDK 25 depuis le même en-tête pour
chaque plateforme. Les huit catégories C et les deux suites JVM passent
aussi après l'ajout des profils, avec régénération FFM sur les deux OS.
Le profil résolu est exercé sur le même sol et le
même obstacle en C et Java. Les tests vérifient la sélection, les quotas
indépendants, la fermeture du profil avant les plans, le lissage, le
suivi et l'arrêt observé.
[Portée des tests](../tools/test/DEVELOPMENT.md).

Le corpus Ground charge six scénarios dans les deux langages. La sonde
C++ appelle directement `MovementCatalogueBuilder`,
`NavigationConfigurationBuilder`, `NavigationBuilder` et
`MovementExecution`. Le test Java ouvre la bibliothèque FFM avec la
chaîne fluide et compare les traces produites sur la même plateforme.
Le corpus vérifie le trajet, le refus de collision, le quota par demande,
une sélection incompatible et l'annulation. Le trajet vérifie aussi le
modèle et les extrémités de la phase, le nombre d'appels hôte, le rejet
d'un reçu de mauvaise séquence, puis le déplacement et l'arrêt observé.
Chaque côté vérifie son plafond de travail. Le total inclut les coûts
propres à son interface. La trace compare les positions, durées et
coûts arrondis au millionième pour les données de ce banc.

Le scénario de suivi prépare un trajet en plusieurs phases puis publie
un raccourci en conservant la première jonction protégée. La durée
maximale du modèle autorise la fusion. Les deux interfaces vérifient
que la publication change la révision et réduit le trajet de quatre à
deux phases.
Une permission liée à l'ancien guide est refusée, puis un budget nul
refuse l'admission du guide courant. Le même guide reste consultable
jusqu'à l'admission avec un grant valide. Les traces comparent ensuite
les révisions du guide, de la permission, de la politique et du profil,
les callbacks, les commandes et le reçu de libération après freinage.
Le test C++ lit aussi `MovementExecution::stopped()` et compare la pose
et l'heure conservées par le noyau. En Java, le scénario Ground statique
vérifie l'observation soumise dans le reçu et le rapport d'interruption.
Le getter natif de l'arrêt est exposé en Java pour l'exécution régionale.

Les six traces concordent sous Windows et Linux. `GroundContract` et
`SteeringContract` passent également avec les liaisons FFM régénérées
sur les deux plateformes. Le graphe de la tâche Gradle a été vérifié
hors ligne en simulation. Les comparaisons ont été exécutées via CTest
et Java 25. Les critères de T139 sont qualifiés sur ce parcours Ground,
avec le profil réutilisable et le suivi linéaire.

Le test compare les deux sorties en mémoire, avec un délai maximal pour
la sonde native. Des traces de référence figées auraient enregistré les
résultats propres à une plateforme. Des tests séparés avec le même
statut attendu auraient laissé passer des divergences de callbacks ou
de reçus. Le scénario commun exerce le suivi linéaire. Le suivi orienté,
l'évitement, les autres domaines et les opérateurs ont leurs périmètres
propres dans le backlog.
[CMake, exécution de sondes CTest](https://cmake.org/cmake/help/latest/command/add_test.html) ·
[Gradle, tests JVM](https://docs.gradle.org/current/userguide/java_testing.html) ·
[Software Engineering at Google, tests du comportement public](https://abseil.io/resources/swe-book/html/ch12.html).

<a id="shared-native-navigation-profile"></a>

## Profil natif commun et ouverture Volume — T140

`rgnNavigationProfileCreate` résout une sélection explicite de mouvements
nommés et les réglages de recherche, lissage, suivi et exécution. Ground
et Volume ouvrent ensuite leur plan via `NavigationBuilder::open` et la
même configuration résolue. Le handle est confiné au thread propriétaire.
Le plan conserve ses propres références aux données résolues après la
fermeture du profil. Les appels historiques du profil Ground adaptent
leurs entrées au même résolveur. Les nouveaux symboles étendent l'ABI 3.

Une entrée nommée peut fixer une accélération de contrôle maximale. Sa
présence est explicite et le noyau contrôle cette borne pendant la
préparation. L'absence laisse cette borne à l'hôte. Le profil conserve
les tables immuables et les quotas de préparation. Chaque ouverture
fournit sa géométrie, ses révisions, ses états, ses callbacks et ses
quotas de travail. Volume reçoit aussi les variantes de vitesse et
d'état hôte. Ground reçoit la projection et les limites de sa source.
Conserver ces données dans le profil aurait lié sa durée de vie au monde
et aux callbacks FFM. Dupliquer le résolveur par domaine aurait créé des
règles différentes pour la même déclaration.
[Fowler et Evans, composition fluide](https://martinfowler.com/bliki/FluentInterface.html) ·
[C++ Core Guidelines, propriété explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) ·
[Oracle, arènes FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

| Opération | Transport C | Java |
| --- | --- | --- |
| Résoudre et fermer le profil commun | `rgnNavigationProfileCreate`, `rgnNavigationProfileDestroy` | `NavigationProfile.Builder.resolve`, `NavigationProfile.close` |
| Ouvrir une demande Ground | `rgnNavigationProfileOpenGround` | `NavigationProfile.openGround` |
| Ouvrir une demande Volume | `rgnNavigationProfileOpenVolume` | `VolumeNavigation.Request.open`, `NavigationProfile.openVolume` |
| Piloter le plan et l'exécution | symboles `rgnPlan*`, `rgnFollowing*` et `rgnExecution*` existants | `NavigationPlan`, `MovementExecution` (P18) |

Le host charge la bibliothèque via un planner avant la résolution.

```java
try (var profile = NavigationProfile.profile()
        .movements(namedCatalogue, selectedKeys)
        .routing(strategy)
        .execution(tolerances)
        .limits(profileLimits)
        .resolve(profileRevision, catalogueRevision, setupLimits);
     var plan = new VolumeNavigation().agent(body).usingProfile(profile).in(world)
        .variants(variants).from(observedStart).goal(goal).open(requestRevision, host, attemptLimits)) {
    var report = plan.advance(maximumExpansions);
}
```

Les contrats C Ground, Volume et mixte, ainsi que les suites JVM Ground,
Volume et Steering, passent sous Windows et Linux avec FFM régénéré.
Le banc Java ouvre avec un seul handle un trajet direct Volume, un
détour Volume et un trajet Ground. Les trois plans continuent après la
fermeture du profil. Le quota nul refuse avant classification. Une
accélération de contrôle de 1 avec une gravité de norme 10 refuse la
préparation avant toute approbation du validateur hôte.
[Portée des tests](../tools/test/DEVELOPMENT.md).

Le corpus Volume utilise cinq scénarios partagés. La sonde C++ appelle
directement le catalogue, le résolveur, le provider sparse et le builder.
La suite Java passe par `VolumeNavigation` et les bindings générés.
Le trajet direct et le détour partagent un seul profil, libéré après
les ouvertures et avant l'avancement des plans. Le corpus vérifie aussi
le refus avant classification sous budget nul, le refus physique sous
la borne d'accélération et le refus d'une sélection absente.

Les traces comparent les coûts, les phases, les positions et vitesses aux
jonctions, le nombre de classifications et de validations, les séquences
de commandes et l'arrivée observée. Le premier reçu d'avance est inconnu.
Les deux propriétaires conservent la commande en attente puis la règlent
avec un reçu appliqué avant de poursuivre. L'hôte intègre les accélérations de
référence et soumet sa propre observation. Le test exige la libération
du corps à l'arrivée et vérifie le budget séparément par interface,
car le transport comptabilise aussi ses conversions. Le harnais Ground
et Volume compare les traces en mémoire avec un délai et une sortie
bornés. Des résultats figés masqueraient les différences de plateforme.
[CMake, sondes CTest](https://cmake.org/cmake/help/latest/command/add_test.html) ·
[Gradle, suites JVM](https://docs.gradle.org/current/userguide/java_testing.html) ·
[Software Engineering at Google, tests du comportement public](https://abseil.io/resources/swe-book/html/ch12.html).

Les cinq traces concordent sur Windows et Linux avec FFM régénéré.
Le trajet direct se termine après 17 commandes à 2 s simulées. Le
détour compte 11 phases, 10 jonctions et 187 commandes sur 22 s
simulées. Ses 329 classifications restent stables pendant l'exécution,
et les validations passent de 881 à 891. Le reçu final confirme la
position locale `(14, 4, 4)`, la vitesse `(0.25, 0, 0)` et la libération
de l'autorité. Les contrats C, C++ et JVM Ground et Volume ont été rejoués.
Les deux tâches Gradle de parité passent sur Windows avec le build natif
existant. Sous Linux, les sondes CTest et les suites JVM ont été lancées
directement après génération avec jextract 25.
T140 est qualifiée pour les ouvertures statiques Ground et Volume.
Les ouvertures mixtes et incrémentales conservaient leurs API directes
à la fin de cette tranche.

<a id="mixed-navigation-profile"></a>
### Profil résolu pour une navigation mixte

La composition mixte utilise le même profil résolu que Ground et
Volume. L'hôte sélectionne les clés par domaine et associe une clé et
une durée déclarée à chaque port dirigé. Une clé du catalogue absente
de la sélection du profil est refusée. Le profil fixe les réglages de
recherche et d'exécution. L'hôte garde la maîtrise des géométries,
des états aux ports, des repères, des variantes et des quotas par
tentative, ainsi que des requêtes de classification et de validation.

`rgnNavigationProfileOpenMixed` est un ajout à l'ABI 3.
`NavigationProfile.openMixed` expose l'entrée Java directe, avec ou
sans rotation. La façade `MixedNavigation` prépare les mêmes données.
Le plan conserve l'interface de progression, de lecture des phases,
d'annulation, d'admission et de règlement des reçus.

```java
try (var plan = new MixedNavigation().agent(body).usingProfile(profile)
        .in(world).groundSource(groundSource)
        .groundMovements(groundKeys).volumeMovements(volumeKeys)
        .through(departure, arrival).volumeFrame(frame)
        .from(observedStart).goal(goal)
        .open(requestRevision, host, classifier, attemptLimits)) {
    var report = plan.advance(maximumExpansions);
}
```

Les deux sources gardent les modèles et leurs durées. Le plan conserve
la provenance de la configuration de navigation. Le stockage du
catalogue peut être libéré dès l'ouverture. Le même assemblage natif
protège les phases de liaison lors du lissage. Si un même modèle sert
aussi ailleurs dans le trajet, la protection par identité s'applique
également à ces phases. Les clés et durées sont contrôlées avant les
premiers appels hôte. La recherche valide ensuite le corps sur les
liaisons avec les mêmes requêtes hôte que sur l'API mixte directe.

La sélection fait au pire O(R × M × K) comparaisons d'octets pour
R clés de rôle et de port, M entrées du profil et K octets par clé.
Elle utilise O(R) choix temporaires en plus des conversions des
géométries, sans index conservé par profil. Le parcours des durées
des ports et les conversions ont leur propre débit sur le quota de
travail de la tentative. Les buffers FFM d'entrée sont confinés à
l'ouverture, et le validateur reste vivant avec le plan.
[Fowler et Evans, composition fluide](https://martinfowler.com/bliki/FluentInterface.html) ·
[C++ Core Guidelines, propriété explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) ·
[Oracle, durées de vie des arènes FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

La suite Java exerce les repères translaté, cardinal et non cardinal
avec les mêmes cinq phases que la voie mixte directe. Elle vérifie la
continuité, les vitesses aux ports, quatre transitions, le reçu
d'arrivée, le refus des clés inconnues ou non sélectionnées, la
durée incompatible, l'obstacle sur un port et les quotas. La
sonde C++ ouvre le même parcours via le catalogue, les deux sources
et le builder natif, puis libère le profil avant de reprendre le plan.
Le harnais compare en mémoire les traces des trois repères. Il
compare le coût, la durée, les modèles, les positions, les vitesses,
les supports, le nombre de requêtes de construction, les transitions
et le reçu d'arrivée. Les valeurs flottantes des traces sont arrondies
au millionième. Les deux clients vérifient aussi la continuité exacte
entre leurs propres phases avant l'exécution. Les trois traces
concordent sur Windows et Linux x64. Le parcours compte cinq phases,
quatre transitions et 85 commandes sur 10 s simulées.

Le lissage du profil résolu a été vérifié côté Java dans les trois
repères. Le modèle de liaison est refusé parmi les modèles autorisés,
un obstacle sur une liaison préserve le plan précédent, puis les deux
phases Volume admissibles sont fusionnées. Les deux phases de liaison
gardent leurs états et durées avant l'admission et l'arrivée observée.
La comparaison C++/Java porte sur le parcours mixte sans lissage.
L'assemblage C++ utilise les primitives de source jointe et de
configuration. La façade Java regroupe leur préparation. Le champ des
ports demeure limité à deux liaisons dirigées par tentative.

Les contrats C et les suites JVM Ground, Volume et mixte passent
sous Windows et Linux x64 avec les liaisons FFM régénérées. T141 est
qualifiée dans ce périmètre statique. Les tâches Gradle `testMixedJava`
et `testMixedParityJava` passent sous Windows en réutilisant le build
natif CMake. Sous Linux, CTest et les classes Java ont été lancés
directement.
[CMake, sondes CTest](https://cmake.org/cmake/help/latest/command/add_test.html) ·
[Gradle, suites JVM](https://docs.gradle.org/current/userguide/java_testing.html) ·
[Software Engineering at Google, tests du comportement public](https://abseil.io/resources/swe-book/html/ch12.html).
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="incremental-navigation-profile"></a>
### Profil résolu pour les sessions incrémentales

Le profil commun peut déclarer une stratégie de réparation et ses
plafonds de mémoire de recherche et d'états modifiés. LPA*, D* Lite et
D* sont sélectionnables. La stratégie statique reste disponible sur
le même profil. La configuration incrémentale reçoit une révision
distincte. Le budget de création couvre les deux résolutions et le
profil est publié quand elles ont abouti.

La résolution dérive les deux réglages incrémentaux autorisés via le
résolveur existant. Elle partage les tables immuables de mouvements
et de suivi. Le profil statique seul porte un pointeur vide pour la
configuration supplémentaire. Le profil avec réparation conserve une
configuration et ses clés, avec deux références aux tables partagées.
Pour M entrées, K unités de suivi et S octets ou entrées de clés
possédées, la dérivation prend O(M + K + S) à la création et conserve
O(S) en plus des références. Les providers, leurs graphes et le
travail de recherche ont leurs quotas propres.

L'ouverture reçoit la géométrie, les révisions de source et de graphe,
le budget de tentative, un instantané et un validateur du monde
courant. La session garde la configuration après fermeture du profil.
L'ouverture, les changements de graphe, les commandes et les reçus
passent par les propriétaires de session existants. La validation
de l'instantané et celle du monde courant ont des durées de vie
distinctes. Les symboles `rgnNavigationProfileCreateWithRepair`,
`rgnNavigationProfileOpenGroundSession` et
`rgnNavigationProfileOpenVolumeSession` sont des ajouts à l'ABI 3.

```java
try (var profile = builder
        .repair(new NavigationProfile.RepairSettings(repairRevision, strategy,
            searchScratchBytes, changedStates))
        .resolve(profileRevision, catalogueRevision, setupLimits);
     var session = new VolumeNavigation().agent(body).usingProfile(profile).in(world)
        .variants(variants).from(observedStart).goal(goal)
        .openSession(requestRevision, sourceAndGraph, snapshot, liveValidator, attemptLimits)) {
    var report = session.advance(maximumExpansions);
}
```

Ground suit le même contrat avec un `GroundSource` explicite.
`NavigationProfile.openGroundSession` et `openVolumeSession` donnent
l'accès direct aux mêmes opérations. Les options orientées avec
évitement et leurs callbacks restent accessibles via les ouvertures
directes des planners. Le validateur d'ancre statique Ground reste
une option de l'ouverture statique.
[Koenig, Likhachev et Furcy, LPA* et changements de graphe](https://idm-lab.org/bib/abstracts/Koen04a.html) ·
[C++ Core Guidelines, propriété explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) ·
[Oracle, durées de vie des arènes FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

Les suites JVM ouvrent et réparent des sessions Ground et Volume pour
les trois stratégies, après fermeture du profil. Elles vérifient le
refus d'une nouvelle source, le quota de changements, le reçu en
attente et les snapshots successifs. Ground couvre le budget de
création commun, le budget de tentative nul, le refus d'un profil
statique seul et l'arrivée avec une passe hôte optionnelle. Volume
couvre la reprise après arrêt et l'arrivée avec et sans connecteur.
Les contrats ciblés du noyau et du transport passent sous Windows et
Linux x64. Les deux suites passent via Gradle sous Windows avec
le build natif existant et directement sous Linux, après génération
des liaisons FFM sur chaque plateforme.
Les corpus Ground et Volume ajoutent chacun trois parcours de
parité, un par stratégie. Le client C++ construit une session par
le builder public et libère la configuration d'entrée. Java ouvre
la session par le profil et le DSL avant de fermer le profil. Les
traces comparent le graphe, la demande, l'épisode, le chemin
canonique, l'action, le coût, la durée et l'arrivée. Les flottants
sont arrondis au millionième. Les budgets et les refus de quota
sont vérifiés séparément, car le transport facture les conversions.

La fermeture du passage fait passer la session à `NO_PATH` sans
changer la source ni le monde courant. La commande de départ reste
en attente après un reçu inconnu et bloque le remplacement de
l'autorité. Le reçu refusé confirme qu'elle n'a pas eu d'effet.
Après réouverture, publication du monde courant et nouvelle
admission, les six parcours terminent en 17 commandes et 2 s
simulées, avec libération observée du corps. Les scénarios
historiques couvrent aussi le reçu appliqué retardé et la reprise
après un arrêt en mouvement.

Les six traces et les cas statiques déjà présents concordent sous
Windows et Linux. Les tâches Gradle `testGroundParityJava` et
`testVolumeParityJava` passent sur Windows avec les liaisons et le
build natif existants. Sous Linux, les sondes CTest et les classes
Java ont été lancées directement après régénération FFM. T142 est
qualifiée pour les sessions Ground et Volume de ce corpus.
[CMake, sondes CTest](https://cmake.org/cmake/help/latest/command/add_test.html) ·
[Gradle, suites JVM](https://docs.gradle.org/current/userguide/java_testing.html) ·
[Software Engineering at Google, tests du comportement public](https://abseil.io/resources/swe-book/html/ch12.html).
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="resolved-oriented-following"></a>
### Suivi orienté résolu pour les plans Ground et Volume

Le profil possède le repère, les réglages de translation et de regard,
les axes et l'éventuelle politique d'évitement. Le catalogue peut
déclarer la [pose fournie par le monde](kernel.md#world-pose-program)
sur chaque mouvement. La résolution réutilise le stockage borné des
clés et poids. Le modèle garde ses données déclarées et sa révision.

Chaque ouverture fournit un `OrientedFollowing.Binding` et son
quota de conversion. Les callbacks appartiennent au plan, dont le
monde et la révision sont fixés à l'ouverture. Les buffers de
validation sont réutilisés dans la même arène. Le binding copie un
descripteur de taille fixe par plan. Pour un échantillon de pose, le
transport fait un appel hôte et utilise O(1) stockage temporaire,
hors travail de l'hôte. Le repère du binding doit correspondre au
repère du profil. L'évitement conserve son admission et ses preuves
liées aux observations. La fermeture du profil laisse les plans
et leurs callbacks utilisables.

```java
var policy = new OrientedFollowing.Policy(following, axes, frame, avoidance);
try (var profile = builder.orientedFollowing(policy)
        .resolve(profileRevision, catalogueRevision, setupLimits);
     var plan = new VolumeNavigation().agent(body).usingProfile(profile).in(world)
        .variants(variants).from(observedStart).goal(goal)
        .openOriented(requestRevision, geometry, attemptLimits,
            new OrientedFollowing.Binding(frame, steeringHost, poseSampler, wireBytes))) {
    var report = plan.advance(maximumExpansions);
}
```

`GroundNavigation.openOriented` expose la même composition avec la
source Ground et son éventuel contrôle d'ancre. Les ouvertures
directes `NavigationProfile.openGroundWithOrientation` et
`openVolumeWithOrientation` donnent accès aux mêmes opérations.
Les symboles correspondants et
`rgnNavigationProfileCreateWithOrientation` étendent l'ABI 3.

Les sessions des planners directs gardent leurs entrées orientées et
d'évitement. Le [plan mixte orienté](#resolved-oriented-mixed) utilise
les mêmes réglages et le même binding.
[Reynolds, séparation du steering et de la locomotion](https://www.red3d.com/cwr/steer/) ·
[Van den Berg et al., hypothèses de l'évitement réciproque](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Oracle, confinement et propriété FFM](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

La suite `SteeringContract` exerce deux plans Ground du même profil.
Le premier arrive avec une pose observée et le second refuse une
collision, chacun via son propre binding après fermeture du profil.
Le repère incompatible, l'absence de binding et le quota de conversion
insuffisant sont refusés avant les callbacks de géométrie. Le corpus
exerce aussi le regard prédictif et l'arrivée Volume, puis une preuve
d'évitement sur Ground. Ces scénarios et les régressions C ciblées
passent sous Windows et Linux avec FFM régénéré.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="resolved-oriented-session"></a>

### Pose du profil orienté dans une session réparable

Ground et Volume acceptent `OrientedFollowing.SessionBinding` dans
l'ouverture directe et dans le chaînage. Le binding fournit les callbacks
de suivi du monde courant et un sampler distinct pour l'instantané initial.
`repair(change, ids, validator, pose)` lie le nouveau validateur et le
nouveau sampler à la révision de planning portée par `change`. Le même
contrat permet de choisir un départ canonique lors de la réparation.
Une session orientée refuse la réparation sans sampler. L'hôte publie
séparément la révision observée du monde courant avant de reprendre la
recherche. La réparation ne transfère aucune autorité d'exécution.

Le noyau reçoit un monde physique de planning par instantané et conserve
le monde courant configuré à l'ouverture. Le transport conserve O(1)
descripteur de pose par instantané, avec au plus le descripteur précédent
et le candidat pendant l'adoption. Les octets de l'hôte et les stubs FFM
sont distincts. Une arène confinée est retirée après adoption, ou le
candidat est retiré en cas de refus. Cette séparation permet de fermer
le profil sans raccourcir la durée de vie des callbacks de la session.
Une arène partagée entre les deux mondes rendrait leur retrait
indépendant impossible. Les limites et sources du suivi orienté restent
celles du profil ci-dessus.

Sous Windows et Linux, les contrats Java de steering et de session passent
avec FFM régénéré, ainsi que les douze contrats C++ du noyau et
les quatre contrats C ciblés du transport. Les deux sessions testent
le refus sans sampler, un quota de réparation insuffisant, la
publication du monde courant et l'arrivée avec une pose prescrite.
Le suivi adaptatif aux jonctions et l'évitement sont exercés par
les cas existants du même périmètre.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="resolved-oriented-mixed"></a>

### Suivi orienté du plan mixte

`MixedNavigation.openOriented` et `NavigationProfile.openMixedWithOrientation`
reçoivent un binding pour le trajet Ground–Volume–Ground. La source
jointe convertit les propositions Volume avant la préparation. La pose,
le steering et la preuve physique utilisent donc les coordonnées monde,
alors que le classificateur reçoit les bornes locales du Volume. La
pose conserve les identifiants de l'hôte et les transferts gardent leurs
effets prescrits. Le transport retient un descripteur O(1) par plan.

Un binding par domaine aurait imposé un changement de repère et de
propriétaire aux transferts. Le binding commun conserve l'autorité du
plan et les vérifications de repère, de mouvement et de voisinage
de la composition existante.
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/) ·
[ROS REP-103, repères et conventions](https://www.ros.org/reps/rep-0103.html) ·
[Van den Berg et al., évitement réciproque](https://gamma-web.iacs.umd.edu/ORCA/).

Sous Windows et Linux, les cas avec translation, rotation de 90° et rotation non cardinale
vérifient la pose des deux transferts pendant la préparation et après
admission, jusqu'à l'arrivée observée. Ils exercent le refus avant la
géométrie pour une liaison absente ou un repère périmé, et la fermeture
du profil avant la fin du planning. La parité C++ et Java du trajet
mixte de référence et la suite de steering passent aussi.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="oriented-following-parity"></a>

### Parité du regard en mouvement et de l'arrêt

Le corpus Ground ajoute `look-proof-loss` sur le profil orienté résolu.
Les hôtes de test C++ et Java produisent séparément la même observation,
puis appliquent l'avancement à partir des accélérations et de la
trajectoire de pose. La preuve associe un corps, un monde et le repère
du regard. Les paramètres du profil choisissent une translation
pondérée et une cible de regard indépendante.

La trace compare les identifiants de commande et versions observées,
la vitesse et la pose de la proposition, le reçu périmé ignoré et
l'avancement confirmé. Le sampler refuse ensuite la preuve devenue
périmée. L'autorité reste détenue jusqu'au reçu qui confirme l'arrêt,
la pose conservée au repos et la libération. La trace vérifie que
l'exécution ne propose plus de commande après le reçu terminal.
Les dix scénarios Ground concordent sous Windows et Linux.

Le corpus compare les deux surfaces d'appel à la précision de sa
quantification. Il couvre le retrait d'une preuve de pose sur Ground.
Les cas Volume, mixtes et d'évitement des sections précédentes qualifient
leurs contrats ciblés.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="conditional-steering-preference"></a>

### Sélection conditionnelle des préférences de steering

Le registre C++ emprunte une liste de conditions et une composition par
condition, suivie d'une composition de repli. Une condition peut exiger
la présence ou l'absence de support et un seuil de vitesse inclusif.
Les deux critères sont conjoints lorsqu'ils sont fournis. Toutes les
conditions sont validées, même après une correspondance. La première
correspondance sélectionne une composition. En son absence, le dernier
index désigne le repli explicite. Un refus de la branche choisie garde
son index et son diagnostic.

Java expose `Steering.selection(maximumConditions).when(condition, composition)
.otherwise(fallback)` et `composeSelection(input, selection)`. Le noyau
choisit la branche. Le transport C convertit seulement les conditions
et décode la composition choisie. Java sérialise les branches sous le
quota d'octets du fil. Pour N conditions, le sélecteur charge N crédits,
prend O(N) temps et utilise O(1) espace temporaire. Le transport ajoute
O(N) crédits et octets temporaires pour la conversion des conditions.
Le décodage et le calcul de la branche s'ajoutent à ce même budget.

La sélection de préférence et la [préparation d'une phase](#conditional-steering-phase)
partagent le même sélecteur. Les clauses ordonnées restent sans état
entre deux observations.
[Colledanchise et Ögren, composition réactive](https://arxiv.org/abs/1709.00084) ·
[OMG DMN, règles ordonnées](https://www.omg.org/spec/DMN/1.5/About-DMN) ·
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/).

Sous Windows et Linux, les cinq contrats C++ ciblés, le contrat C
de steering et la suite Java de steering passent. Les refus de quota
et de condition invalide précèdent le calcul. Une branche qui échoue
garde son diagnostic et aucun calcul de repli n'est lancé.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="conditional-steering-phase"></a>

### Préparation physique d'une phase conditionnelle

En C++, `NavigationBuilder::buildSteeringExecution` accepte une
`SteeringSelection`. En Java, `preparePhase(request.withSelection(selection), host)`
compose avec le même propriétaire de phase. Les entrées directes
conservent leur signature. L'ABI expose un nouveau point d'entrée et
un rapport qui ajoute l'index de branche au rapport de phase existant.

La sélection examine l'état exact qui sert à préparer la phase.
Le transport garde un seul budget pour convertir les conditions,
choisir la branche, décoder sa composition et préparer le mouvement.
Il libère les O(N) octets de conversion des conditions avant les
callbacks physiques. Les coûts du modèle et de la validation
s'ajoutent au budget existant.

Un calcul de préférence séparé de la phase aurait demandé de
revalider son observation et de rapprocher deux budgets. Réutiliser
le propriétaire de phase préserve la validation du balayage, les
reçus et la libération de l'autorité. Le refus physique conserve
l'index choisi et ne publie aucune autorité. La suite de phases
conditionnelles sous un permis conservé reste un périmètre distinct.
[Sources et choix de sélection](#conditional-steering-preference) ·
[Contrat de continuation native](kernel.md#local-steering-continuation).

Sous Windows et Linux, les huit contrats C++ ciblés et les deux contrats C
passent. La suite Java vérifie l'arrivée Ground, le repli Volume,
le budget cumulé, le refus sur obstacle avec index conservé, puis
le freinage après un reçu d'avancement. Le propriétaire est libéré
au reçu d'arrêt.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="java-local-steering-boundary"></a>

### Retenir l'autorité à la fin d'une phase locale

`Steering.prepareRetainedPhase(request, host, boundary)` exige que
l'hôte valide le candidat et un repli physique borné à son extrémité.
La vérification emprunte la même trajectoire synchrone que le
balayage. Le token et le callback expirent après la préparation.
Un refus du repli empêche l'installation de l'exécution.

L'ABI ajoute des entrées pour proposer et acquitter une commande
avec sa révision de frontière. Les dispositions et structures
ABI 3 gardent leur format. La révision de frontière voyage
séparément des permis régionaux et de coordination. Une entrée
incapable de retourner la frontière refuse avant émission. Un reçu
appliqué doit confirmer la bonne révision. Un reçu inconnu ou
une révision différente laisse la commande en attente.

Le transport d'une révision fixe ajoute O(1) temps et espace par
commande et reçu, hors coût de la validation hôte. À l'extrémité
confirmée, l'autorité reste détenue. L'interruption réutilise le
même propriétaire et le même permis jusqu'au reçu d'arrêt.
Java peut préparer une deuxième phase via
[la continuation locale](#java-local-steering-continuation).

Sous Windows et Linux, les deux contrats C de steering, la suite Java
de steering et la comparaison Ground C++/Java passent. La comparaison
Ground exerce aussi les propositions et reçus ordinaires, dont le reçu
inconnu et la perte d'une preuve de pose.

[Contrat de continuation native](kernel.md#local-steering-continuation) ·
[ROS 2 Actions, progression et fin observables](https://design.ros2.org/articles/actions.html) ·
[Colledanchise et Ögren, composition réactive](https://arxiv.org/abs/1709.00084) ·
[LaValle, trajectoires sous contraintes](https://lavalle.pl/planning/ch14.pdf).

<a id="java-local-steering-continuation"></a>

### Enchaîner des phases locales en C et Java — T145

`SteeringPhase.frontier()` lit l'observation du dernier reçu confirmé,
le repère et le budget encore disponible. `continuePhase(frontier, next, host)`
soumet un modèle hôte, une durée et une composition ou sélection. La
lecture et la continuation sont aussi disponibles dans l'ABI C.
Un reçu en attente rend la frontière indisponible. Une observation ou
un repère périmé bloque la préparation. Java vérifie cette frontière
avant de convertir les données du modèle.

Le transport conserve la configuration effective et les plafonds
d'ouverture. Le choix de branche, la conversion du modèle et la
préparation physique débitent le même budget cumulatif. Le noyau
prépare depuis l'observation exacte du propriétaire et publie une
transition dans le même emplacement de commande. Les callbacks de
la nouvelle phase sont empruntés le temps de cet appel. Le coût de
lecture et les métadonnées retenues par frontière sont O(1), hors
modèle, trajectoire et vérifications. Aucun historique de phases
n'est conservé.

Avec un nouveau permis, la prochaine extrémité retient l'autorité.
Sans ce permis, le dernier avancement la libère au reçu confirmé.
Un refus de préparation n'émet aucun effet. L'hôte peut demander
l'arrêt sous le permis courant. La reprise repose sur une
observation confirmée et l'hôte reste responsable du repli certifié.
Le choix de la prochaine intention appartient à l'appelant. Il
peut utiliser la sélection native sur l'observation de frontière.

Les 13 contrats C++ de steering ciblés, les deux contrats C et la
suite Java passent sous Windows et Linux x64. Ground confirme la
transition et le reçu d'arrivée. Volume renouvelle le permis et
confirme le repli après la transition. Les cas de refus vérifient la
frontière périmée, la commande en attente sans rejeu, la collision
et le budget épuisé. Dans les deux derniers cas, le reçu d'arrêt
règle le permis initial. Le banc vérifie un hôte générique et des
reçus simulés.

[Contrat natif](kernel.md#local-steering-continuation) ·
[ROS 2 Actions](https://design.ros2.org/articles/actions.html) ·
[Colledanchise et Ögren](https://arxiv.org/abs/1709.00084) ·
[LaValle](https://lavalle.pl/planning/ch14.pdf).

<a id="java-mixed-revisable-profile"></a>

### Ouvrir une session mixte depuis le profil — T146

Le builder `MixedNavigation` ouvre une session avec `openSession`
et les révisions de source et de graphe. La façade directe
`NavigationProfile.openMixedSession` utilise la même entrée C.
Le profil doit avoir une stratégie de réparation résolue. La
construction réutilise les rôles, les modèles de passage, les
limites et le repère de l'ouverture mixte statique. Le join
révisable fournit l'adjacence entrante à la session existante.

Le résultat d'ouverture renvoie les deux paires orientées
d'IDs canoniques et leur révision de source. La conversion de
ces deux paires coûte O(1) temps et espace, hors génération
et vérification du mouvement. Le client publie les deux
extrémités de chaque arc affecté. Les IDs du join sont
clairsemés. Une modification du domaine canonique exige
une nouvelle session.

Les callbacks de géométrie expirent après ouverture. Le
validateur et la pose de planning sont remplacés ensemble
au commit de la réparation. Le propriétaire du monde courant
et ses callbacks sont indépendants. Une commande en attente
conserve son autorité et son identifiant pendant la réparation.
Avec les deux transferts de cette façade, la fermeture du
passage obligatoire donne une absence de route. Le [banc
natif](kernel.md#mixed-revisable-source) compare aussi deux
départs distincts.

Le contrat C, la suite Java et les trois traces de parité
statique C++/Java passent sous Windows et Linux x64. La session
Java exerce LPA*, D* Lite et D* dans les repères translaté,
cardinal et non cardinal. Le banc vérifie les IDs sur le chemin,
le quota d'états affectés, le refus de changement de source,
l'absence de route après fermeture et l'arrivée après
réouverture. L'ancien reçu reste en attente pendant la
réparation et le reçu d'arrêt libère le corps. Dans le cas
orienté, la recherche invoque la pose du snapshot et la
préparation invoque la pose du monde courant.

[Koenig et Likhachev](https://www.cs.cmu.edu/~motionplanning/papers/sbp_papers/integrated3/koenig_dstarlite_aaai02b.pdf) ·
[Detour](https://recastnav.com/structdtOffMeshConnection.html) ·
[OpenJDK FFM](https://openjdk.org/jeps/454).

<a id="composable-steering-guards"></a>

### Composer les conditions de steering — T147

Une branche peut combiner les prédicats de support et de vitesse
avec `all`, `any` et `not`. Les deux premiers prennent deux
opérandes. La sélection conserve l'ordre des branches et le
fallback explicite. Le noyau valide toutes les gardes avant de
choisir. Une fois la structure validée, il saute les opérandes
inutiles et ne décode que la composition choisie côté natif.
Une collision ou un autre refus physique conserve l'indice choisi.

La représentation native est une forêt plate en préordre.
Le parent et la fin exclusive de chaque sous-arbre permettent
de valider N nœuds en O(N) temps et O(1) espace de travail.
L'évaluation débite les nœuds visités et saute chaque opérande
court-circuité en O(1). Le nombre de branches, de nœuds et la
profondeur sont bornés. Une racine compte pour un niveau.
Le retour par parent suit un principe de parcours sans pile
déjà décrit pour les BVH. [Hapala et al.](https://dcgi.fel.cvut.cz/publications/2011/hapala-sccg-esta/).

La conversion C emprunte la forêt et décode N nœuds sous le
plafond d'octets et le budget cumulatif. L'ABI ajoute des
entrées pour la préférence, la préparation et la continuation.

Java construit les expressions avec `SteeringGuard`. Il peut
les passer à `Steering.composeGuards`, à `Request.withGuards`
ou à `NextPhase.guarded`. Le binding écrit les indices en O(N)
temps et octets de transfert, avec au plus O(D) enregistrements
Java temporaires pour D niveaux. Une expression réutilisée
compte pour chaque occurrence. Les gardes lisent l'observation
utilisée par le propriétaire d'exécution.

Une liste de prédicats garde son accès direct. Une forêt
de callbacks exigerait de borner leur coût et de garantir
qu'ils lisent tous la même observation. La forêt de données
décrit les combinaisons sans appeler l'hôte pendant la sélection.
[SCXML](https://www.w3.org/TR/scxml/) ·
[Colledanchise et Ögren](https://arxiv.org/abs/1709.00084) ·
[ECMAScript](https://tc39.es/ecma262/multipage/ecmascript-language-expressions.html#sec-binary-logical-operators).

Sous Windows et Linux, les 13 contrats C++ ciblés, les deux
contrats C et la suite Java passent. Les cas vérifient le coût
du court circuit, les gardes invalides hors branche retenue,
la conversion sous quota et la profondeur. Le noyau évalue
aussi une chaîne de 8 192 niveaux sans récursion. Les bancs
Ground et Volume gardent le choix de branche jusqu'au refus
physique ou au reçu d'arrivée ou d'arrêt.

<a id="dimensional-qualification"></a>

### Dimensions et changement de repère — T148

U21 distingue la dimension de l'espace navigable et la physique du
corps. La matrice relie les capacités aux preuves directes. Les deux
repères du banc de relief utilisent la même préparation Ground et le
même protocole de reçus. Seuls la géométrie fournie, la gravité et les
conversions du banc changent. Le repère transformé a une verticale −Z
et une origine `(128, −32, 64)`.

| Capacité | Évidence native | Évidence C et Java |
| --- | --- | --- |
| Plan 2D | Deux empreintes changent le détour. Excursion hors plan refusée et arrivée en repère translaté. | Le plan +Y et le plan −Z translaté conservent le passage de l'empreinte fine. Les ancres, le balayage et les reçus sont exercés. |
| Relief 2,5D | Paliers superposés distincts et descente déclarée. Rampe à une ou deux phases et montée balistique d'une marche. Les suites de poses, vitesses et fins de phase sont identiques en +Y et −Z translaté. Le volet interdit la rampe dans les deux repères. | La rampe à appui continu a la même durée observée dans les deux repères, avec vitesse tangente et arrivée sans propriétaire. Le volet plein travers provoque des collisions candidates puis `NO_PATH` avec les mêmes ancres. |
| Espace libre 3D | Génération, routes directes et détours, disponibilité du volume et limites de ressources. | Contrats C Volume et parité des routes, reçus et réparations Java avec le corpus C++. |
| Ground–Volume–Ground | Ports déclarés, observations des deux côtés, raccords translatés, cardinaux et non cardinaux, refus de conversion et révisions. | Contrat C mixte et parité Java/C++ des trois repères, des vitesses aux ports et de l'arrivée. |

Comparer les reçus locaux plutôt que la seule présence d'un chemin
rend visibles les erreurs de vitesse, d'appui ou de fin de phase.
Le volet couvre toute la largeur et laisse le maillage ainsi que les
ancres disponibles. Le refus doit donc venir du balayage du corps.
La marche exige toujours un modèle déclaré capable de franchir la
hauteur. Le contrôle d'enveloppe local du banc utilise la permutation
signée des axes. Il est exact en O(1) temps et mémoire sur ce sous-ensemble.

LaValle motive la séparation entre géométrie et configurations du
corps. REP 103 motive les repères explicites et la distinction entre
poses et vecteurs. Detour illustre les raccords à extrémités déclarées.
Un rejeu exhaustif des combinaisons de repères et de locomotions
aurait mélangé ces invariants. Les cas retenus isolent chacun un
changement et réutilisent les oracles des bancs existants.
[LaValle](https://lavalle.pl/planning/ch4.pdf) ·
[ROS REP 103](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst) ·
[Detour](https://recastnav.com/structdtOffMeshConnection.html).

Windows et Linux x64 passent chacun 32 contrats natifs, trois
contrats C, le contrat Java dimensionnel et les deux suites de
parité mixte et Volume. La marche réorientée est qualifiée en C++.
La rotation générale d'un support Ground, les corps à enveloppe
tournante dans ces bancs et les jonctions dans les autres hôtes
restent hors de cette qualification.

<a id="spring-steering-binding"></a>

### Réglages du ressort en C et Java — T151

Le transport ajoute trois entrées pour l'évaluation pondérée, la
composition et la préparation physique. `RgnSteeringSpringRequest`
emprunte exactement une composition, une sélection simple ou une
sélection à gardes. Le bloc de gains est commun à toutes les branches.
Le décodage fixe des gains utilise O(1) temps et stockage temporaire,
hors conversion des choix, résolution et évaluation. Le Java compte
le bloc et la distance optionnelle dans le quota de l'arène FFM.
Les vérifications et le calcul de préférence restent natifs.

En Java, les surcharges de `Steering` acceptent `SpringSettings`.
`SteeringPhase.Request.withSpring` fournit les mêmes valeurs à
l'ouverture. Le propriétaire retenu conserve la configuration
résolue par valeur. Les continuations existantes peuvent alors
sélectionner le ressort sans retransmettre les gains, et leurs
reçus restent liés au même propriétaire.

Ajouter des champs aux compositions existantes aurait changé le
stride des tableaux de choix et le layout généré. Les gains
réunis dans une requête additive préservent les entrées et les
constructeurs Java existants. La comparaison de l'en-tête
préserve 56 structures de steering et les 149 déclarations C
préexistantes. Le raccord expose les phases locales et les
préférences. Les profils de navigation persistés suivent leur
propre contrat.
[Java 25, MemoryLayout](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemoryLayout.html) ·
[Microsoft, ABI x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[AOSP, compatibilité ABI](https://source.android.com/docs/core/architecture/vndk/abi-stability).

Les deux contrats C, `testSteeringJava` et `testBindingPackage`
passent sous Windows et Linux x64 avec les layouts jextract
régénérés. C et Java retrouvent les vitesses analytiques
`3 / 2,125` pour le ressort et `1 / 2,125` pour le suivi
élastique dans le banc au repos. Les choix simples et à gardes
conservent l'indice de branche. Les gains invalides, la cible
expirée et le pas trop long refusent la préférence. Le balayage
refuse l'obstacle avant publication. Sur support et en volume,
les continuations exploitent les gains de l'ouverture sous le
même propriétaire, avec règlement du reçu et arrêt sur refus.
Le formatage épinglé passe. L'audit de nommage couvre 45 fichiers
via quatre unités sans diagnostic. Les 377 autres fichiers sont
hors de sa base ciblée.

<a id="formation-slot-binding"></a>

## Emplacements de formation dans le binding — T155

Le transport expose la sélection d'une place et la lecture d'une
affectation publiée. Il emprunte le snapshot de voisinage du thread
appelant. Les entrées C sont additives, et jextract génère leurs
layouts FFM. Les cibles et les révisions du résultat sont des valeurs
indépendantes du snapshot et de l'arène Java. L'hôte vérifie la révision
de formation et l'observation avant de publier sous son propre verrou
ou dans sa boucle séquentielle. Une cible sélectionnée atteste que
l'enveloppe d'arrivée est libre à l'instant échantillonné. Le mouvement
et la séparation dans le temps passent par les services d'admission.

Une seconde géométrie en Java aurait deux sources de vérité. Retenir
les tableaux de l'appelant imposerait une autre durée de vie et modifier
les structures existantes changerait leur layout. Le transport borne
les deux tableaux ensemble, puis les convertit en un buffer temporaire
O(A + C) pour A affectations et C candidats. Le sélecteur dépense le
solde du même budget. La résolution individuelle conserve pour l'instant
une copie temporaire O(A) dans le binding pour le lookup O(1) du noyau.
La construction du snapshot et ses octets résidents sont comptés
séparément. [Java 25, MemoryLayout](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemoryLayout.html) ·
[Microsoft, ABI x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention) ·
[AOSP, compatibilité ABI](https://source.android.com/docs/core/architecture/vndk/abi-stability).

Le banc C distingue la tangence, une place prise, la saturation après
attribution, une observation périmée et une couverture absente. Les plafonds
d'octets et de travail refusent sans produire de cible. En Java, la cible
attribuée alimente une préférence de rendez-vous et le préparateur existant.
Un obstacle à mi-parcours refuse la phase malgré l'arrivée libre. Lorsque
la preuve est valide, la phase est prête et son autorité reste libre.
L'horodatage compare aussi `0.0` et `-0.0` comme le noyau.

La vérification ciblée couvre les 17 contrats natifs de formation,
de voisinage et de coordination, les trois contrats C, le steering
Java et le paquet installé sur Windows et Linux x64. Le formatage
épinglé est conforme. L'audit de nommage cible trois unités sous Linux
sans diagnostic, avec 41 fichiers atteints et 382 hors de sa base.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="coordinated-formation-binding"></a>

## Anneau coordonné via le binding Java — T156

`GroupStart.verify` emprunte désormais les commandes de départ des phases
locales de steering qui libèrent leur autorité à la fin. Il compare le
repère natif du steering au repère du snapshot avant d'interroger le
modèle retenu. La preuve continue vérifie les bornes de la trajectoire
existante, avec les mêmes contrôles de révision, de durée, d'observation
et d'impulsion que pour les plans. Une phase avec permis de continuation
reste refusée. La publication et le règlement des reçus sont sous la
responsabilité de l'hôte sérialisé.

Le banc simule trois corps et un repère qui tourne et translate. Il
attribue la place libre et transforme les trois affectations en cibles.
Le modèle hôte relie chaque position attribuée à la vitesse de repos
du repère échantillonné. Cette composition conserve une vitesse
terminale conforme au contrat de steering. Un rendez-vous correctif
imposerait une autre vitesse et ne convient pas à cette phase de repos
à repos. Un second protocole de groupe dupliquerait la validation des
commandes et de leurs bornes. Des contrôles aux seuls instants de reçu
manqueraient les collisions intermédiaires.
[Andreychuk et al.](https://arxiv.org/abs/1901.05506) ·
[Herlihy et Wing](https://www.cs.cmu.edu/~wing/publications/HerlihyWing90.pdf) ·
[Gray et Lamport](https://www.microsoft.com/en-us/research/publication/consensus-on-transaction-commit/).

Quatre phases de seize pas chacune préservent le centre interpolé,
la répartition à 120 degrés et un écart minimal observé de 2,593003
en Ground et en Volume, comme dans le banc C++. Les reçus d'arrivée
libèrent les trois corps. Un échange entre deux places est refusé
avant effet, tout comme un snapshot périmé, un repère différent et
une phase retenue.

Sur chacun des parcours, les douze lectures d'affectation consomment
72 crédits, 5 952 octets Java demandés et 1 152 octets natifs temporaires
cumulés avec un pic de 96 octets par lecture. Ces mesures excluent la
construction du snapshot, la sélection initiale et la preuve de groupe.
Pour A entrées et G agents résolus, T156 copiait O(G × A) en cumulé.
[T157](#constant-formation-lookup) réduit cette conversion à O(G).

Les trois contrats C, les trois régressions natives de coordination,
`testSteeringJava` et `testBindingPackage` passent sous Windows et
Linux x64. Le formatage épinglé est conforme. L'audit de nommage
Linux ne signale rien sur l'unité modifiée, avec 40 fichiers atteints
et 383 hors de la base ciblée.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="constant-formation-lookup"></a>

## Lecture d'affectation sans copie du roster — T157

Le noyau partage la validation du snapshot entre la vue complète et
l'entrée d'un membre. La taille déclarée correspond au nombre de corps
observés. L'indice désigne le corps attendu, sous les mêmes révisions
de formation et de population. Les deux chemins passent ensuite par
le même calcul de cible.

L'ancienne fonction C conserve sa signature et convertit uniquement
l'entrée indexée. La nouvelle fonction C reçoit l'entrée déjà lue.
En Java, `assignedFormationSlot` effectue un accès indexé à la liste.
Cet accès peut être linéaire sur une liste séquentielle. L'hôte qui
dispose déjà de l'entrée passe par `assignedFormationMember`. Les
deux fonctions Java encodent un seul emplacement. La limite d'entrées
s'applique toujours à la taille déclarée du roster. La limite d'octets
borne la conversion et la même réserve de travail couvre la conversion
et le noyau.

Une table native persistante amortirait aussi les parcours de sélection
au prix d'une copie résidente et d'un cycle de vie supplémentaire.
Convertir un seul enregistrement évite une hypothèse de représentation
commune C et C++. Le coût de transport est O(1) par lecture, en temps
et en stockage temporaire, hors accès à la collection de l'hôte. La
sélection de place libre continue de lire la table et les candidats.
[Java 25, RandomAccess](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/util/RandomAccess.html) ·
[WG14, représentation des objets C](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) ·
[AOSP, compatibilité ABI](https://source.android.com/docs/core/architecture/vndk/abi-stability).

Avec 1, 3, 16 et 128 corps, la lecture coûte 4 crédits, 432 octets
de transport Java et 32 octets de conversion native sur pile. Le test
de liste refuse toute tentative de lire une entrée différente. Les
tests comparent les deux chemins et couvrent les révisions, le corps,
la taille, l'affectation absente et l'épuisement de quota.

Pour les douze lectures de chacun des parcours Ground et Volume,
les crédits passent de 72 à 48 et les octets Java de 5 952 à 5 184.
La conversion native passe de 1 152 à 384 octets cumulés, avec un
pic de 32 octets par appel au lieu de 96. Ces mesures isolent la
résolution. Les quatre phases, les reçus et l'écart minimal
observé de 2,593003 restent identiques sur ce banc.

La vérification ciblée couvre onze contrats du noyau, trois contrats
C, le steering Java et le paquet installé sous Windows et Linux x64.
Le formatage épinglé est conforme. L'audit de nommage atteint 55 fichiers
via quatre unités sans diagnostic, avec 368 fichiers hors de la base.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="observed-formation-center-binding"></a>

## Centre de formation observé en C et Java — T158

`rgnSteeringResolveFormationCenter` et `SteeringTargets.formationCenter`
empruntent le snapshot déjà construit. Le transport convertit seulement
les indices du roster dans leur ordre déclaré. Le noyau vérifie la
révision de population, la révision de formation, le repère et l'instant
avant de calculer les moyennes. La cible par valeur contient la position,
la vitesse et l'instant du résultat, ainsi que le repère et la révision
de formation. L'hôte peut partager cette valeur dans le même échantillon.
Il doit recalculer le centre après modification de l'échantillon
ou du roster.

Une moyenne en Java dupliquerait les règles numériques et de fraîcheur.
Une estimation décentralisée demanderait des hypothèses supplémentaires
de communication et d'observabilité. Le binding s'appuie sur le roster
déclaré par l'hôte. Pour M membres, le transport encode O(M) indices
temporaires, puis le noyau calcule le centre en O(M) travail et O(1)
mémoire locale. La copie native et le calcul dépensent le même budget
de travail. Un succès coûte un crédit par indice converti, un crédit
par membre vérifié et un crédit de validation initiale. La taille
résidente et la construction du snapshot sont comptées séparément.
[Franchi, Stegagno et Oriolo](https://arxiv.org/abs/1307.7170) ·
[Sepulchre, Paley et Leonard](https://collaborate.princeton.edu/en/publications/stabilization-of-planar-collective-motion-all-to-all-communicatio/) ·
[Java 25, MemoryLayout](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/MemoryLayout.html).

Le banc C retrouve une position de 0,25 et une vitesse de 0,5 sur
l'axe x. Le banc Java retrouve 2 et 1 pour son sous-ensemble,
avec 5 crédits et 16 octets de conversion. Les tests distinguent
le roster vide, les indices invalides ou répétés, la vitesse inconnue,
la révision périmée et les quotas. Le test Java ferme le snapshot,
puis prépare les phases Ground et Volume à partir de la cible copiée.
Le même balayage hôte refuse l'obstacle avant toute prise d'autorité.

Les onze tests natifs ciblés, les trois contrats C, le steering Java
et le paquet installé couvrent Windows et Linux x64. Le formatage
épinglé est conforme. L'audit de nommage atteint 40 fichiers via deux
unités sans diagnostic, avec 383 fichiers hors de la base ciblée.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="flock-preference-binding"></a>

## Préférences de voisinage FLOCK en C et Java — T159

`rgnSteeringEvaluateFlock` et `Flock.evaluate` empruntent le snapshot
et vérifient la même observation de corps que le noyau. La table de
groupes suit les indices du snapshot. Seuls les membres du groupe
contribuent aux préférences. Les observations de position seule
contribuent à la géométrie et ne fournissent aucune vitesse
d'alignement. Le résultat distingue chaque terme absent et la
vitesse combinée. Le plafond de candidats inclut les voisins hors
groupe et rapporte le nombre requis sur refus.

Le C emprunte les identifiants `uint64_t` sans copie. En Java, pour
A acteurs, l'arène encode A identifiants de 8 octets et charge A
crédits. C initialise K indices temporaires sous quota, avec K borné
par le nombre d'autres corps et le plafond de candidats. Cette étape
coûte O(K) travail et stockage, avant la requête et le calcul natifs.
Le budget de travail couvre l'ensemble de l'appel. Le coût résident
du snapshot et la preuve de trajectoire sont comptés séparément.

Recalculer FLOCK dans Java dupliquerait la sélection de voisins et
les calculs numériques. Un cache de groupes persistant imposerait
une durée de vie et une allocation supplémentaires. Le transport
synchrone conserve les réglages hôtes et renvoie des valeurs. Les
préférences locales restent distinctes de la vérification physique.
[Reynolds](https://cal.cs.umbc.edu/Courses/CS6660/Papers/p25-reynolds.pdf) ·
[van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Java 25, Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

Le banc retrouve séparation (−0,5, −0,5, 0), cohésion (1, 1, 0),
alignement (0, 0, 2) et mélange (0,375, 0,375, 0,5). Pour quatre
acteurs et trois candidats, Java mesure 22 crédits, 440 octets de
transport et un pic de 24 octets de scratch natif. Les limites de
table, d'arène, de scratch et de travail sont testées séparément.
Un repère différent est invalide et une révision de population
périmée renvoie `STALE`.

Le test compose l'alignement dans `MOVE_VELOCITY` et prépare une
phase Volume. La preuve de la trajectoire déclarée par l'hôte
utilise le snapshot entier.
Elle accepte le témoin dégagé et refuse le voisin indépendant
présent sur le balayage. Les deux cas produisent la même préférence
et le corps reste sans autorité avant publication.

Les treize tests natifs ciblés, les trois contrats C, le steering
Java et le paquet installé passent sous Windows et Linux x64.
Le formatage épinglé est conforme. L'audit de nommage atteint
39 fichiers via deux unités sans diagnostic, avec 385 fichiers
hors de la base ciblée.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="batched-flock-binding"></a>

## Lot FLOCK Java avec table partagée — T160

`Flock.evaluateBatch` conserve un snapshot, une table de groupes
encodée et un jeu de buffers dans une arène confinée. Les demandes
sont traitées dans l'ordre avec leurs observations, repères et
réglages. La méthode individuelle et la méthode groupée utilisent
le même appel C et la même lecture de rapport. Les préférences
sont copiées dans des valeurs Java qui survivent à la fermeture.

Le plafond du lot borne les résultats. Le budget de travail paie
l'encodage initial puis les évaluations. Une demande qui atteint
la limite figure dans les résultats avec son statut. Le suffixe
qui n'a pas été traité est compté dans `unprocessed`. Si le budget
est déjà épuisé avant une demande, celle-ci fait partie du suffixe.
`READY` indique que chaque demande a été traitée. Son résultat
individuel peut refuser une observation ou un repère.

Pour A acteurs et G demandes, l'encodage passe de O(A × G) à O(A).
Le lot utilise O(A) octets de transport et produit O(G) résultats
Java. Il effectue encore G appels natifs et le scratch est alloué
par évaluation. La requête spatiale et les preuves physiques sont
comptées séparément. Un handle persistant ajouterait une allocation
résidente. Une fonction C groupée réduirait le nombre d'appels au
prix d'une nouvelle entrée ABI. L'arène confinée suffit pour partager
la table pendant un lot.
[Reynolds](https://cal.cs.umbc.edu/Courses/CS6660/Papers/p25-reynolds.pdf) ·
[van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Java 25, Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

| Acteurs | Demandes | Crédits groupés / individuels | Octets de transport groupés / cumulés | Pic du scratch natif |
| ---: | ---: | ---: | ---: | ---: |
| 4 | 3 | 52 / 60 | 440 / 1 320 | 24 |
| 16 | 8 | 294 / 406 | 536 / 4 288 | 64 |
| 128 | 16 | 1 164 / 3 084 | 1 432 / 22 912 | 64 |

Les mesures retrouvent les mêmes préférences et coûts natifs
par demande. Le banc alterne les réglages, les appuis et les
propriétaires observés, teste une révision périmée, un mauvais
indice et les quotas, puis lit les valeurs après fermeture du
snapshot. Le steering Java et le paquet installé passent sous
Windows et Linux x64, y compris la preuve physique T159 face au
voisin indépendant.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="local-queue-binding"></a>

## Suivi de file locale en C et Java — T161

`rgnSteeringEvaluateQueue` et `QueueSteering.evaluate` empruntent
le snapshot. L'hôte transmet la taille déclarée de son ordre et
les indices du corps et de son prédécesseur immédiat. Le noyau
partage les validations et le calcul entre la vue de paire et
l'ordre complet. Les révisions de l'ordre et de la population,
le repère, l'instant et l'observation du corps sont comparés.
La tête renvoie `READY` avec une préférence absente.

Copier l'ordre entier coûterait du travail et des octets à chaque
agent. Une sélection par distance pourrait choisir le corps d'une
autre file. La paire publiée conserve le lien choisi par l'hôte.
Le noyau valide les deux entrées utilisées. L'hôte demeure
responsable de l'ordre complet et de sa publication par révision.
Le calcul et le transport demandent O(1) travail et mémoire
temporaire pour un corps, hors construction du snapshot et preuve
physique. Le C ne fait aucune allocation de conversion.
[Reynolds](https://www.red3d.com/cwr/steer/LeaderFollow.html) ·
[Treiber et al.](https://arxiv.org/abs/cond-mat/0002177) ·
[Seyfried et al.](https://arxiv.org/abs/physics/0506170).

La vue complète et la paire retournent la même préférence, le
même écart et la même limite terminale dans le banc C++. Le
suiveur consomme deux crédits et la tête un crédit. Java demande
400 octets de transport pour 2, 16 et 128 corps. Les bancs refusent
un ordre périmé, un prédécesseur invalide ou de vitesse inconnue,
et l'épuisement des plafonds.

La vitesse, l'epoch et la limite terminale sont disponibles
ensemble. Le banc Java compose la consigne dans `MOVE_VELOCITY`.
Le callback de locomotion reçoit la limite native et le balayage
refuse un obstacle avant toute prise d'autorité.

La validation ciblée couvre 19 tests natifs, trois contrats C,
le steering Java et le paquet installé sous Windows et Linux x64.
Le formatage épinglé est conforme. L'audit de nommage atteint
55 fichiers via quatre unités sans diagnostic, avec 370 fichiers
hors de la base ciblée.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="observed-yield-binding"></a>

## Cession de passage observée en C et Java — T162

`rgnSteeringEvaluateYield` et `YieldSteering.evaluate` empruntent
la population observée existante. L'hôte désigne les deux corps,
publie la zone de conflit et le refuge éventuel, puis indique si
la priorité a été libérée. Le noyau vérifie les révisions, le
repère, l'instant et l'observation exacte du corps cédant.
Le rapport retourne une action et son éventuel guidage par valeur.
L'approche et le refuge donnent `ARRIVE` avec une cible. Le maintien
donne `STOP` avec une vitesse terminale nulle. La reprise rend la
main au guidage de l'hôte après règlement de la phase.

Un score de distance perdrait la preuve de couverture. Un créneau
réservé demanderait une autre admission. Sur libération, le noyau
compte les corps susceptibles d'occuper la zone sous l'horizon
fourni, y compris ceux hors de l'interaction. Une couverture
incomplète ou un quota épuisé interdit de conclure à la reprise.
Le transport coûte O(1) travail et mémoire temporaire, sans copie
du roster ni allocation C. Le coût de la requête spatiale native
dépend du snapshot et reste borné par le quota transmis.
[SUMO](https://sumo.dlr.de/docs/Networks/SUMO_Road_Networks.html) ·
[Phillips et Likhachev](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/).

Le banc Java mesure 424 octets de transport pour les snapshots
à deux et trois corps. L'approche consomme un crédit. Dans ces
fixtures, le maintien après libération en consomme huit avec
un voisin indépendant, et la reprise cinq avec la zone libre.
Les bancs refusent le refuge trop proche, la révision périmée,
la couverture incomplète et les quotas insuffisants. Le guidage
Java est raccordé à la préparation physique Volume. L'hôte
contrôle le balayage, refuse la collision et conserve l'autorité.
La [qualification native](kernel.md#observed-yield) couvre aussi Ground.

Sous Windows et Linux x64, 21 tests du noyau, deux scénarios
Studio de cession, trois contrats C, le steering Java et le paquet
installé passent. Le formatage épinglé est conforme. L'audit de
nommage couvre les deux unités modifiées et leurs dépendances
analysées, soit 39 fichiers sans diagnostic et 387 hors de la
base ciblée.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="lateral-steering-binding"></a>

## Préférences latérales sur guide daté en C et Java — T163

`rgnSteeringResolveKeepSide`, `rgnSteeringResolvePassingSide` et
`SideSteering` appellent les deux résolveurs natifs. L'hôte choisit
le côté et fournit le guide, ses limites latérales et la référence
attendue. Pour le passage, il fournit l'observation courante, celle
du relevé et les enveloppes conservatrices du corps et de l'obstacle.
Les résolveurs contrôlent l'identité, la révision et l'instant puis
renvoient la correction normale à composer avec la progression.

Le C renvoie `RgnSteeringPlaneCorrection` avec le nom de stratégie
immuable de la bibliothèque. Java le copie et restitue directement
`Steering.PlaneCorrection` avec la géométrie et l'instant d'origine.
Les deux transports travaillent en O(1) et utilisent O(1) mémoire
temporaire. Le C n'alloue aucune mémoire de conversion. La préférence
reste liée au guide observé, à renouveler aux frontières de phase.
Un décalage constant perdrait l'effet du gabarit. Une décision de
côté réciproque ou une réservation changerait le contrat d'admission.
L'hôte choisit le côté puis valide le balayage et le repli.
[Moussaïd et al.](https://arxiv.org/abs/0908.3131) ·
[Snape et al.](https://gamma.cs.unc.edu/HRVO/HRVO-T-RO.pdf) ·
[SUMO](https://sumo.dlr.de/docs/Simulation/Safety.html#lane-changing-model).

Le maintien consomme un crédit et 336 octets de transport Java.
Le passage consomme deux crédits et 744 octets pour chaque côté.
Les bancs comparent les signes et les deux faces des enveloppes
dissymétriques. Ils refusent le décalage impossible, le guide ou
le corps périmé et les quotas insuffisants. Dans le banc Java
Volume, la correction préserve la progression longitudinale et
le validateur refuse le passage obstrué avant la prise d'autorité.
Les [scénarios natifs](kernel.md#passing-side) couvrent les deux
côtés et incluent Ground.

Les 23 tests du noyau, les deux scénarios Studio, les trois contrats
C, le steering Java et le paquet installé passent sous Windows et
Linux x64. Le formatage épinglé est conforme. Le contrôle de nommage
analyse les deux unités touchées et leurs dépendances, avec 38 fichiers
sans diagnostic et 389 hors de la base ciblée.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="section-steering-binding"></a>

## Suivi de voie et de couloir en C et Java — T164

`rgnSteeringFollowLane`, `rgnSteeringCenterLane`,
`rgnSteeringFollowCorridor` et `SectionSteering` appellent les
résolveurs natifs sur une section déclarée par l'hôte. Le suivi
avance le point de visée selon l'anticipation et préserve le
décalage transversal. Le recentrage ajoute la correction normale.
Le couloir vise le point intérieur choisi par l'hôte, par exemple
dans le recouvrement de deux sections.

La cible conserve son modèle instantané, sa révision, son repère
et son instant. C et Java réutilisent les types du steering pour
la cible et la correction. Le C transporte la géométrie par valeur
et référence les clés de la bibliothèque. Java copie les clés
et les valeurs avant de fermer l'arène. La résolution et le
transport utilisent O(1) travail et mémoire temporaire par
section, sans allocation de conversion C.

Une liste de points perdrait les limites de section. Un contrôleur
automobile imposerait sa cinématique. Un couloir polygonal
demanderait un contrat de topologie. L'hôte choisit les sections
et vérifie le corps entier et son repli lors de la transition.
[Coulter](https://publications.ri.cmu.edu/storage/publications/pub_files/pub3/coulter_r_craig_1992_1/coulter_r_craig_1992_1.pdf) ·
[Thrun et al.](https://robots.stanford.edu/papers/thrun.stanley05.pdf) ·
[Detour](https://recastnav.com/classdtPathCorridor.html).

Chaque résolution consomme un crédit. Le transport Java mesuré
utilise 520 octets pour la voie et 448 pour le couloir. Les
bancs vérifient le recouvrement, la sortie de section, les
révisions et instants périmés et les quotas. La cible décodée
reste lisible après les appels suivants. Le compositeur la
refuse à un autre instant. Dans le banc Java Volume, le
validateur refuse une collision intermédiaire avant la prise
d'autorité. Les [scénarios natifs](kernel.md#steering-guide-sections)
couvrent la transition et incluent Ground.

Les 25 tests du noyau, les trois scénarios Studio, les trois
contrats C, le steering Java et le paquet installé passent sous
Windows et Linux x64. Le formatage est conforme. L'audit de
nommage vérifie les six unités touchées et leurs dépendances,
avec 51 fichiers sans diagnostic et 377 hors de la base ciblée.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="observed-traffic-binding"></a>

## Dépassement et insertion observés en C et Java — T165

`rgnSteeringEvaluateOvertake`, `rgnSteeringEvaluateMerge` et
`TrafficSteering` empruntent le snapshot existant. L'hôte désigne
le corps plus lent ou les deux extrémités de l'ouverture et fournit
le guide, les réglages et l'observation exacte du corps courant.
Le rapport retourne l'étape, la consigne de vitesse datée et la
correction normale éventuelle. Prêt sans préférence signifie
qu'aucune manœuvre n'est utilisable à cet instant.

La conversion utilise O(1) travail et mémoire temporaire, sans
copier la population ni allouer de mémoire C. Le décalage et le
passage prennent quatre crédits, le retour deux et l'insertion
trois. Le transport Java utilise 640 octets pour le dépassement
et 632 pour l'insertion.

L'estimation d'insertion considère les deux écarts à vitesse
constante. L'hôte borne la phase par l'horizon configuré et
réévalue les rôles aux frontières. La population complète sert
à la preuve physique et au repli. Un prédécesseur seul omettrait
l'arrière de l'ouverture. Une réservation ou un modèle complet
de conducteur demanderait un autre contrat.
[Kesting et al.](https://akesting.de/download/MOBIL_TRR_2007.pdf) ·
[FHWA](https://www.fhwa.dot.gov/publications/research/safety/16057/index.cfm) ·
[van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/).

Les bancs comparent les cinq étapes, l'avantage insuffisant et
l'ouverture qui se referme. Ils refusent les vitesses inconnues,
indices invalides, observations et populations périmées et
quotas insuffisants. Le banc Java prépare la consigne dans
le service physique existant, puis la preuve sur le même
snapshot refuse un voisin indépendant sur la trajectoire
avant publication. Les [scénarios natifs](kernel.md#traffic-steering)
incluent Ground.

Les 27 tests du noyau, trois scénarios Studio, trois contrats C,
le steering Java et le paquet installé passent sous Windows et
Linux x64. Le formatage est conforme. L’audit de nommage couvre
40 fichiers via les deux unités touchées, sans diagnostic. Les
389 fichiers hors de la base ciblée restent explicitement exclus.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).

<a id="host-field-surface-binding"></a>

## Échantillons hôtes de champ et de surface en C et Java — T166

`FieldSteering` et cinq entrées C appellent les résolveurs natifs
de champ vectoriel, flux tangent, distance signée à une surface,
garde axiale au relief et direction de grimpe. Chaque échantillon
porte son observation du corps et son epoch de champ. Le noyau
les compare à l'observation courante. Le support et l'autorisation
du modèle sont explicites pour les opérations qui les exigent.

La couverture absente remonte `MISSING_DATA/MISSING_FIELD_SAMPLE`.
Une vitesse littéralement nulle conserve un résultat prêt avec
consigne nulle. Le rapport C partage le stockage de la consigne
et de la correction normale dans une union. Java restitue les
types `Drive` et `PlaneCorrection` existants par valeur. Les
conversions utilisent O(1) travail et mémoire temporaire, sans
allocation de conversion C. La consigne de vitesse utilise le
même décodeur que les préférences de trafic.

La normale hôte définit la projection tangente. La garde au
relief se mesure le long de l'axe configuré. Une altitude fixe
perdrait la pente. Un modèle générique d'adhérence imposerait
ses hypothèses de contact et d'actionnement. L'hôte renouvelle
les samples, choisit le mouvement autorisé et valide le corps,
les contacts et le repli avant toute prise d'autorité.
[Reynolds](https://www.red3d.com/cwr/steer/gdc99/) ·
[Detour](https://recastnav.com/classdtNavMeshQuery.html) ·
[Bretl](https://bretl.csl.illinois.edu/s/Bretl2006.pdf) ·
[ArduPilot](https://ardupilot.org/plane/docs/common-terrain-following.html).

| Résolveur | Crédits natifs | Octets de transport Java |
|---|---:|---:|
| Champ vectoriel | 1 | 496 |
| Flux tangent | 2 | 704 |
| Distance de surface | 1 | 520 |
| Garde au relief | 1 | 560 |
| Direction de grimpe | 3 | 744 |

Les bancs comparent zéro et couverture absente, la projection
sur pente et les signes de distance. Ils refusent les observations,
repères, supports et modèles incompatibles et les budgets
insuffisants. Le banc Java prépare une préférence en Ground et
Volume, puis refuse un obstacle sur le balayage avant la prise
d'autorité. Les valeurs décodées restent lisibles après les appels.
Les [scénarios natifs](kernel.md#surface-steering) qualifient le
contact de grimpe dans leur hôte de forces.

Les 30 tests du noyau, quatre scénarios Studio, trois contrats C,
le steering Java et le paquet installé passent sous Windows et
Linux x64. Le formatage est conforme. Le contrôle de nommage
analyse les quatre unités touchées et leurs dépendances, avec
47 fichiers sans diagnostic et 383 hors de la base ciblée.
[Périmètre de validation](../tools/test/DEVELOPMENT.md).


<a id="shared-destination-field-transport"></a>

### Champ de destination partagé — transport C de T167

Le transport expose maintenant le constructeur natif `buildDestinationField`
sur les sources physiques Ground et Volume existantes. Il possède leur
géométrie, leur sampler, les modèles, la source et `MovementSearchGraph` avec
la table. Les tableaux de construction sont empruntés pendant l'appel seulement.
Les données des callbacks restent à la charge de l'hôte jusqu'au dernier
handle. `rgnDestinationFieldShare` crée un second handle en O(1), sans copier
le graphe ni recalculer le champ ; les appels restent sur le thread propriétaire.
Le dernier handle libère la table avant ses dépendances.

La destination est l'ancre terminale canonique. La lecture expose l'état,
l'identifiant de l'action originale et sa cible ; l'hôte fournit explicitement la localisation
d'un corps compatible. `rgnDestinationFieldFollow` réutilise `followFlowField`
et renvoie une préférence datée pour la composition existante. Le déplacement
original fournit sa direction ; une préférence nulle à la racine ne vaut pas
constat d'arrivée. Cette entrée ne prépare, n'admet et n'exécute aucun mouvement.
Les révisions de monde et de graphe sont contrôlées lors du suivi.
La lecture brute de la table reste une requête immuable sous révision attendue.

Le partage réduit la répétition du calcul global, comme le motivent
[Treuille et al.](https://grail.cs.washington.edu/projects/crowd-flows/78-treuille.pdf)
et [Emerson](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter23_Crowd_Pathfinding_and_Steering_Using_Flow_Field_Tiles.pdf).
Le parcours inverse natif conserve les coûts originaux non négatifs de
[Dijkstra](https://doi.org/10.1007/BF01386390), y compris zéro avec le départage
natif par transitions. Aucun code de ces publications n'est importé ici.
Leur modèle continu ou leur grille ne remplace pas le graphe physique RGN.
Une grille dense, un solveur dans le transport ou une recherche par lecteur
ajouteraient respectivement une topologie, un doublon ou un calcul répété.

Le rapport sépare table, source et géométrie, leurs pics de construction
et leurs contrôles fixes. `states` compte les états de la table joignant la
racine, pas tous les états canoniques. Les contrôles `shared_ptr`, les
allocations des modèles et les données hôtes ne sont pas assimilés aux octets
de table ; le nombre de modèles est borné par le quota de choix.
Les quotas de géométrie/source/check/recherche/input/work de l'entrée sont
réutilisés. Ses réglages de stratégie statique, de chemin, de séquence et
d'exécution sont ignorés explicitement : il ne s'agit pas d'un plan exécutable.
Les conversions utilisent O(T+M) au sol ou O(V+M) en volume pour les nombres
de triangles, de variantes et de choix ; elles sont bornées avant allocation.
Les budgets de lecture sont indépendants. Les refus de données, de révision
ou de quota ne publient jamais une table partielle.

La qualification C couvre les deux domaines avec des trajets dirigés à
plusieurs actions de coût nul, leur suivi par deux corps compatibles, la
racine et l'absence de route, la fermeture du premier handle avant lecture du
second, les données manquantes et les quotas. Les résultats ne certifient
ni une compatibilité arbitraire entre profils ni le corps courant : son
mouvement doit encore passer par la préparation physique et l'autorité existantes.
La façade JVM et le paquet installé sont qualifiés ci-dessous. Le backlog
global demeure ouvert.


Validation de cette unité C : les cinq catégories destination-field et les
deux contrats steering/steering-phase passent sur Windows et Linux x64.
Le contrat natif movement-graph-flow-field passe sur les deux OS.
Le parcours Ground à deux transitions retient une table de 1 000 octets,
une source de 5 168 octets et une géométrie de 1 072 octets ; le parcours
Volume à trois transitions retient respectivement 208, 80 et 12 octets
(mesures Linux x64, hors contrôles et modèles décrits ci-dessus).
Il ne s'agit pas d'une mesure de RSS ni d'une borne pour d'autres scènes.
Le formatage 22.1.8 passe sur 432 fichiers possédés.
L'audit de nommage ciblé parse les deux nouvelles unités et 42 fichiers
avec leurs en-têtes, sans diagnostic ; 390 fichiers sont hors de cet audit.
Aucun algorithme natif, Studio ou adaptateur de jeu n'est modifié par ce lot.


<a id="java-shared-destination-field"></a>

### Champ partagé en Java — fin de T167


Une instance Java partage une petite durée de vie locale avec ses copies :
thread créateur, arena confinée de callbacks, nombre de handles et garde
commune. Le dernier close détruit le handle natif avant de fermer l'arena.
Les tableaux et structures d'entrée restent dans une arena d'appel ; les
conversions GroundWire/VolumeWire et les upcalls existants sont réutilisés.
Le partage natif demeure celui du service C, sans second graphe Java.
Les compteurs et identifiants opaques traversent le binding sans calcul de
navigation. Les crédits natifs, la mémoire temporaire native et les octets
de conversion FFM ont des limites publiques distinctes.

Une arena globale garderait les stubs indéfiniment ; une arena par copie
laisserait la source native avec des pointeurs vers la copie fermée. Une
arena partagée entre threads ne rendrait pas ce service propriétaire-thread
concurrent. Une libération par GC perdrait le moment explicite demandé.
Le coût du suivi Java est fixe par lecture, celui du parcours natif reste
celui déjà documenté ; les stubs VM et objets hôtes ne sont pas des octets
de table. La responsabilité de close reste explicite, comme AutoCloseable.
[Arena Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[C++ shared_ptr](https://eel.is/c++draft/util.smartptr.shared) ·
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html).
La troisième source décrit l'invariant de vie des callbacks FFI ; elle
n'introduit ni code Rust ni mécanisme de build supplémentaire.


DestinationField.ground/volume réutilisent les deux constructeurs C du noyau.
lookup, state et follow exposent décisions, états et préférences datées.
ReadLimits sépare octets FFM, crédits natifs et mémoire du contexte de lecture ;
les quotas propres à la source restent ceux de sa construction. Les causes
d'exception hôte sont inspectables dans Build.callbackFailure.
ownerBytes compte le propriétaire natif, HostWorld et le premier handle.
Les copies ajoutent leur contrôle de handle ; modèles, blocs de contrôle
shared_ptr, stubs VM et données hôtes restent hors de ces compteurs.

Cinq catégories Java passent directement et depuis le paquet installé sur
Windows/Linux x64 : Ground, Volume, propriétaires/callbacks,
validité/ressources et préparation physique. Les décisions dirigées à coût nul
concordent avec les traces C : deux actions Ground, trois Volume. Fermer le
premier handle préserve le second ; réentrance et mauvais thread sont refusés.
Les lectures gardent leurs propres crédits et refus d'observation/révision.

SteeringPhase vérifie les bornes de la trajectoire pour chaque corps : le corps
bas est admis, le plus haut refusé sur obstacle, au sol et en volume. Aucune
commande n'est appliquée par ces tests de préparation. Une action stationnaire
hors destination retourne REFUSED/UNDEFINED_DIRECTION en suivi de translation ;
elle conserve une décision originale et ne produit pas une fausse arrivée.
Localisation et compatibilité des profils restent déclarées par l'hôte.
Les constructeurs consomment RgnMove/RgnVolumeMove ; sources avancées et
compteurs fins de traversée restent à examiner dans l'audit de couverture.

Dix CTests ciblés passent par OS : sept C champ/steering, le flow-field physique
et les oracles destination-routes/resources (coûts, cycles nuls, exhaustivité,
limites). Les paquets vérifient le JAR chargé, les licences et les refus de
chargement, avec PATH Windows limité à System32 et sans LD_LIBRARY_PATH/
LD_PRELOAD sous Linux. Le message Linux stack-guard vient du chargement négatif
du JAR comme bibliothèque, avant le chargement normal de RGN.

FFM est régénéré avec jextract 25 vérifié puis supprimé de ses dossiers
temporaires bornés. Les deux paquets existants sont réutilisés. Le formateur
22.1.8 vérifie 432 fichiers C++ possédés et les deux nouveaux fichiers Java
(style Java LLVM, quatre espaces, 100 colonnes, imports et caractères non
blancs préservés) ; l'idempotence est contrôlée. Le nommage parse deux unités
C/C++ et 42 fichiers avec leurs en-têtes sans diagnostic ; 390 fichiers sont
hors audit. Aucune nouvelle campagne Studio/Paper/autres familles n'est déduite.
T167 est terminée dans ce périmètre ; la qualification globale reste ouverte.


<a id="binding-contract-coverage"></a>

## Couverture des contrats C++ / C / Java / chaînes — T168

Audit initial du 9 novembre 2026, sur les déclarations et consommateurs du
commit `2fd4951fa`, réconcilié le 11 novembre par T172 P37c5 sur le socle
`9eff595b7`. Les lignes de registres/catalogue/champ sont ensuite actualisées
par leurs lots P40–P43a ; l’audit P43b précise géométrie et sources physiques.
Les preuves citées sont celles des lots concernés : cet inventaire ne les rejoue pas et
ne qualifie pas une parité exhaustive. Le C
ci-dessous est le transport `src/main/cpp/transport/navigation.h` du module
`rgn-java-bindings` ; son `build.gradle.kts` sélectionne les déclarations FFM.
Les façades résident dans `src/main/java/rgn` du même module. Une chaîne
absente peut utiliser une entrée Java directe ; une capacité native absente
du transport reste un écart U25.

Le [transport de composition natif T172](#native-profile-composition-transport)
expose la capture/setup bornée, les sections et leurs diagnostics en C/FFM.
Les [chaînes C++ et Java](#mixed-fluent-chain) relient le profil, le contexte,
la demande et l'exécution. Les [sources générales capturées](#captured-source-composition-binding),
les [modèles hôtes](#host-movement-model-binding) et le
[regard conditionnel](#guide-program-facing) sont raccordés. Le tableau conserve
les écarts avancés de registres et de propriétaires encore constatés.

| Propriétaire C++ | Transport / façade Java | Composition et preuve disponible | Limite constatée |
| --- | --- | --- | --- |
| `SteeringRecipeBuilder`, `SteeringProgramBuilder`, `SteeringRecipe.bind` | Owners C opaques ; `SteeringRecipe`, `SteeringProgram`, gardes et acquisition choisie | [Choix possédé par le profil](#java-profile-steering-choice), [suivi conditionnel](#conditional-guide-following-binding), [source retenue](#guide-program-host-binding), [regard](#guide-program-facing), [registre Java](#java-steering-registry) et [suivi personnalisé](#java-following-registry) | Préférences, recettes, programmes, suivi et [phases locales personnalisées](#java-registered-steering-phases) exposés ; voir les lignes dédiées aux autres familles de registres |
| `support/work_budget.h`, `quota_resource.h` | Quotas numériques typés des inputs et rapports | Limites explicites par profil/demande, contrats ressources des lots | Pas d'injection d'un allocateur PMR Java ; les mesures excluent VM/allocateur/hôte |
| Géométrie `world/` Ground/Volume/repères | `NavigationContext`, `NavigationSourceComposition`, requêtes et géométrie régionale | [Capture générale possédée](#captured-source-composition-binding), ports/transferts multiples et sampler par corps | [Audit fonctionnel P43b](#geometry-source-parity) : partage dans le contexte prouvé ; [source physique C et profil sans sélection](#host-physical-source-transport), puis [protocole FFM/layouts](#host-physical-source-ffm) et [terminal Java du profil](#java-source-profile) qualifiés ; [source physique Java et parcours statiques/réparables](#host-physical-source-java) raccordés ; lectures/injection/réutilisation inter-contextes restent à exposer |
| Déclarations, samples, séquences, catalogue `movement/` | Déclarations, `HostMovementModel`, séquences, `MovementCatalogue` et sélection fluide du profil | [Modèle hôte retenu](#host-movement-model-binding), [capacités cubiques et reciblage](#host-movement-capabilities-binding), sélection explicite et surcharges typées | [Catalogue autonome partagé](#java-movement-catalogue), versions/copies/quotas et profils consommateurs qualifiés ; pas d'export arbitraire d'un objet `MovementModel` C++ opaque |
| `navigation/configuration.h` | Profils et surcharges typées ; `NavigationProfile`, `NavigationRequest`, `MovementRequest`, `NavigationSections` | Trois domaines, [T168](#java-request-configuration), [T169](#java-movement-request), [T170 Java](#java-request-sections) | Onze sections transportées sous permissions/provenance ; [phases locales depuis profil qualifiées](#profile-local-steering-java), distinctes de l'évitement du suivi ; [catalogue partagé](#java-movement-catalogue) qualifié ; parité exhaustive des extensions publiques à auditer |
| Recherche statique `planning/search*` | `SearchStrategy`, `SearchSpace`, `SearchQuery`, `SearchRegistry`, factories/délégation et clés des sections | [Registre capturé](#captured-java-search-registry), [délégation](#java-search-delegation), [commune/profil/requête](#java-search-layers) ; parcours physiques trois domaines | Extension exposée par le contrat borné de factories ; pas d'export automatique d'un objet C++ opaque ni d'algorithme Java recopié. Les autres familles de registres gardent leurs écarts |
| Réparation `planning/incremental_search.h` | Sessions, repair/reanchor/publication ; `NavigationSession`, `GroundSession`, `MixedSession` ; [service C direct](#incremental-query-transport) | `.openSession(...)`, [profil réparable](#incremental-navigation-profile), [mixte](#java-mixed-revisable-profile) ; graphe/batch/session C sous quotas | Le [registre/factories C direct](#incremental-registry-transport), sa capture et ses [clés par couche C](#repair-layer-transport) sont qualifiés jusqu'aux commandes/reçus et réparations physiques ; [protocole FFM](#incremental-search-ffm) et [session Java directe](#public-incremental-query) qualifiés ; [registre custom Java](#public-incremental-registry) qualifié ; [capture Java](#captured-java-incremental-registry) qualifiée ; [couches Java qualifiées](#java-repair-layers) ; remesh sans mapping exige un redémarrage |
| `motion/smoothing.h` | Options, passes, callback ; `PlanSmoothing`, `SmoothingPass` | Profil et appels directs plans/sessions ; [contrôle initial](#shared-native-navigation-profile) | [Registre Java et paramètres de passe](#java-smoothing-registry) qualifiés avec ordre/doublons, callbacks multiples et plans/sessions ; validation physique native conservée. Spline cubique naturelle C² [qualifiée en C++](kernel.md#natural-cubic-smoothing) et [C/Java, ABI 4](#natural-cubic-binding), avec réglages/profils et essais physiques ; aucune extension de modèle C++ opaque n'est créée par ce binding |
| Steering et conditions `motion/steering.h` et familles | Programme possédé, `SteeringGuard.all/any/not`, recettes, registre et services spécialisés | [Programme natif](#owned-steering-program), [choix de profil Java](#java-profile-steering-choice), [regard du suivi](#guide-program-facing), [calculs](#java-steering-registry), [suivi personnalisés](#java-following-registry) et services T151–T166 | Les opérateurs composent les gardes d'observations ; les familles spécialisées gardent leurs entrées directes et ne sont pas toutes sélectionnables comme axes d'une recette. L'injection du registre personnalisé dans les [phases locales Java](#java-registered-steering-phases) est qualifiée dans son lot |
| `planning/destination_field.h` | Handle C commun ; `DestinationTable` sur graphe et `DestinationField` physique | [Table générique et compteurs complets](#generic-destination-table), [champs Ground/Volume physiques](#java-shared-destination-field) | Entrées directes qualifiées ; une table abstraite ne fournit ni état physique ni admission. Pas de lecture parallèle qualifiée par ce binding owner-thread |
| Suivi/réalisation `navigation/path_following.h`, `steering_execution.h` | `AgentPlanRequest`, `NavigationPlan`, `NavigationSession`, suivi/reprise et phases locales | [Sous-chaîne suivi/reprise](#profile-following-recovery-bindings), [arrêt/redémarrage](#owned-stop-restart-binding), [mondes orientés](#java-oriented-context-worlds) et [regard conditionnel](#guide-program-facing) | Le profil porte des décisions de reprise typées. Les preuves, observations et admissions restent explicites ; aucune politique de reprise arbitraire Java ni renouvellement automatique de l'autorité |
| Évitement/coordination `motion/avoidance.h`, `coordination.h`, permis/replay | Snapshots/phases/groupes/reçus ; `AvoidanceSnapshot`, `PhaseCoordination`, `GroupStart`, `GroupStop`, `PermitProtection` | Appels Java directs ; [anneau coordonné](#coordinated-formation-binding) | Pas de chaîne globale multi-agent ; les parcours ne prouvent pas l'exposition de chaque service ORCA/registre bas niveau |
| Longue distance `planning/regional_*`, `navigation/regional_route.h` | `RegionalRoute`, `RegionalWorld`, `RegionalGeometry`, `RegionalRefinement` | Entrées Java directes et contrats régionaux documentés ici | Ces propriétaires restent distincts de `AgentPlanRequest` et du contexte local ; un trajet régional demande leur composition explicite. Chargement et identités restent hôtes |

Les profils utilisent `NavigationProfile.profile(...)`, puis les sous-chaînes
de famille. `NavigationContext` capture les sources et produit les demandes
`agent(...).usingProfile(...).in(...).from(...).goal(...)`. Le terminal ouvre
un plan ou une session. Les services Java directs du tableau constituent
le chemin actuel pour les capacités avancées. Les lots récents de recherche,
smoothing et catalogue sont liés dans la matrice ; le champ générique est
[raccordé](#generic-destination-table). Certaines sources/propriétaires avancés
restent à vérifier dans l'audit du point bindings de `remaining.md`.

T168–T170 raccordent les sections et mouvements au même résolveur des trois
domaines. Le [dernier raccord T170](#profile-local-steering-java) qualifie aussi
la consommation du steeringAvoidance résolu dans une phase locale. Catalogue
autonome et extensions de registres sont actualisés dans leurs lots ci-dessus ;
les écarts géométrie/source restent ouverts. Cette qualification ciblée ne
ferme pas le point global bindings.

Sources revérifiées : [C++ Core Guidelines I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[ABI/durées de vie FFM, Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[compatibilités source/transport/sémantique, Google AIP-180](https://google.aip.dev/180).
Les règles protobuf/JSON d'AIP-180 ne rendent pas extensible la disposition
binaire d'une structure C. Ajouter des fonctions/DTO sans changer les existants ;
régénérer FFM à partir du même en-tête.


<a id="java-request-configuration"></a>

### Surcharges de ressources des requêtes — fin de T168

U04/U07/U25 motivent le raccord au résolveur natif. Sources indépendantes
revérifiées : [C++ Core Guidelines I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Google AIP-180](https://google.aip.dev/180). AIP-180 concerne protobuf/JSON :
ses règles d'extension ne rendent pas extensible une disposition ABI C.

L'[audit contractuel](#binding-contract-coverage) distingue services
Java directs, chaînes et écarts natifs non exposés. Raccorder les surcharges
recherche/chemin de `NavigationOverrides` au profil commun. Permission explicite
par le créateur, refus par défaut ; aucune permission élargie par une requête.
Absence = héritage ; section recherche atomique ; zéro explicite conservé.
Aucune mutation physique, de modèle ou d'autorité.

Ajouter fonctions/DTO C sans modifier les dispositions existantes. La requête
produit un nouveau `RgnNavigationProfile`, consommé par les mêmes ouvertures et
chaînes trois domaines. Le résolveur C++ décide, partage les tables et fournit
origines/provenance/statistiques. Une configuration issue d'une requête ne peut
pas devenir base de requête. Avec réparation, résoudre les deux snapshots depuis
la racine statique originale, avec deux nouvelles révisions distinctes fournies
par l'appelant : statique puis incrémental, mêmes surcharges et choix de réparation
existant. Un seul budget cumulé ; pas d'ancêtres, révision générée ou renouvellement
caché. Fermer le parent ne doit pas invalider les fils ni leurs plans.

Bornes de résolution publiques : travail, clés, mouvements/durées, candidats de
suivi. Aucune nouvelle table de mouvements/suivi ; les valeurs/clés de navigation,
contrôles partagés et allocations hôtes restent des coûts distincts. Les autres
blocs natifs non exposés demeurent des écarts, sans interprétation partielle.

Alternatives : recopier les modèles en Java perd provenance/partage ; ajouter
des overrides à chaque ouverture duplique le protocole ; dériver du snapshot
incrémental existant viole l'interdiction native des bases déjà requêtes. Les deux
résolutions directes dans le propriétaire commun évitent ces défauts. Les trois
sources ci-dessus motivent interfaces/ownership explicites, ABI/FFM exacts et
compatibilité sémantique ; elles ne prouvent pas notre code.

Validation : héritage/quotas effectifs, permissions/refus, partage/durée de vie,
profils statiques/incrémentaux/orientés, budget cumulé et confinement, puis clients
Java et paquet installé. Le tableau de couverture ne vaut pas parité complète.


Le transport ajoute `RgnNavigationProfileOptions`, `RgnNavigationRequest`,
`RgnNavigationResolutionLimits`, des rapports typés et deux fonctions :
`rgnNavigationProfileCreateConfigured` et `rgnNavigationProfileResolveRequest`.
Les fonctions/dispositions C précédentes restent intactes et refusent toujours
les surcharges externes. Toutes les créations délèguent au même `createProfile`.
Java expose `NavigationRequest`, `Builder.requestPolicy(...)`, `forRequest(...)`
et `requestReport()` sur `NavigationProfile`. Les chaînes `.usingProfile(...)`
consomment directement le snapshot obtenu. Les origines, révisions, capacités
résolues et flags de partage viennent du C++, sans copie de solveur en Java.

Exemple, avec capacités et révisions fournies par l'application :

```java
var root = builder.requestPolicy(new NavigationRequest.Policy(true, true))
    .resolve(profileRevision, catalogueRevision, setupLimits);
var changes = new NavigationRequest(requestRevision, repairRevision,
    Optional.of(searchCapacities), pathBytes);
try (root; var snapshot = root.forRequest(changes, resolutionLimits)) {
    var request = navigation.agent(body).usingProfile(snapshot, groundSource)
        .in(world).from(start).goal(goal);
}
```

`repairRevision` est une option vide sans réparation et une nouvelle révision
avec réparation ; `pathBytes` est un `OptionalLong`, vide pour hériter.
L'ouverture/exécution restent explicites sur la demande assemblée.

La sérialisation Java utilise désormais `RgnNamedProfileMove` aussi sans
orientation. Son coût est compté dans `SetupLimits.inputBytes`, sans augmenter
le plafond : un budget au plus juste peut refuser ce tuple plus complet.
Le C non orienté précédent garde son tuple et son coût. Les flags de partage
ne mesurent pas la mémoire totale du processus. Résolution O(M+K+S) pour M
mouvements, K unités de suivi et S unités possédées de clés/valeurs ; nouveaux
contrôles O(1), copies O(S), sans table ni chaîne de parents nouvelle. Les
allocations de navigation, tables déjà résidentes, VM/allocateur/hôte restent
séparées. Aucun gain CPU/RSS n'est déduit de ces bornes structurelles.

Qualification Windows/Linux x64 : **8 CTests par OS** (cinq catégories de
requêtes et trois régressions Ground/Volume/mixte). **Cinq catégories Java**
passent dans le build et dans le paquet installé sur les deux OS :

- Permissions, héritage, provenance native, recherche atomique et mauvais thread.
- Plans Ground/Volume/mixte après fermeture des profils ; deux gabarits Ground
  conservent leurs résultats physiques distincts.
- Quotas recherche/chemin nuls appliqués aux vrais plans ; refus de setup sans
  mutation du parent et sans renouvellement implicite.
- Trois stratégies incrémentales, révisions séparées et travail cumulé :
  un crédit de moins que les deux résolutions empêche toute publication.
- Table orientée partagée, nouvelle révision à l'admission et arrivée observée.

Les régressions Java `testGroundJava`, `testVolumeJava`, `testMixedJava`,
`testGroundSessionJava`, `testSteeringJava` passent également sur les deux OS.
FFM régénéré avec jextract 25 officiel vérifié et supprimé des répertoires
provisoires bornés. Paquets existants réutilisés. Windows installé : PATH limité
à System32 ; Linux : sans LD_LIBRARY_PATH/LD_PRELOAD. L'avertissement VM Linux
sur le JAR vient du précontrôle négatif qui tente volontairement son chargement
comme bibliothèque ; le chargement de RGN et tous les contrats réussissent.
Nommage : deux unités C/C++ et 38 fichiers parsés sans diagnostic, **395 hors
audit ciblé**. clang-format 22.1.8 vérifie 433 fichiers possédés. Java : sept
fichiers, plages modifiées pour les fichiers existants, garde des caractères
non blancs. Aucun algorithme natif, Studio/Paper ni autre produit requalifié.

T168 est terminée dans ce périmètre. Les autres blocs d'overrides, les surcharges
de catalogue, extensions des registres et chaînes générales restent des écarts
explicites de l'audit. La case globale bindings reste ouverte.


<a id="native-movement-request"></a>

### Sélection et objectifs par requête — transport C de T169

U03/U04/U07/U25 prolongent T13 et T168 : exposer le résolveur natif, ses
permissions et ses quotas. Le binding Java de ce lot reste à réaliser.
Décisions de cette unité, avec alternatives et limites :

Le natif exige une permission même pour une sélection identique ; une sélection
vide reste explicite. Un objectif remplace le bloc coût/priorité avec une nouvelle
révision du modèle fournie par l'hôte, sans changer sa physique. Une génération
ne peut augmenter distance, durées ni multiplicité : ses durées sont un
sous-multiensemble de celles du profil. Clés inconnues, doublons, collisions de
révision et capacités supplémentaires sont refusés. Un modèle opaque refuse
un objectif non interprétable. Les tests profile-* couvrent ces invariants ;
leur binding reste à prouver.

Ajouter des DTO C et fonctions dédiés, sans changer les dispositions T168.
Les anciennes fonctions délèguent aux mêmes helpers avec permissions refusées
et aucun patch ; le même chemin résout aussi les ressources T168. Les données
sont empruntées jusqu'au retour, puis les résultats possèdent leurs valeurs.
Les entrées inchangées restent partagées. Java transmet des records FFM sans
résolveur parallèle. Rapports natifs : provenance, compteurs et erreurs typées.

La conversion possède ses vecteurs sous un quota inputBytes. Un seul budget
couvre conversion et deux résolutions. Les snapshots statique/incrémental
partent de la racine originale, sans base déjà requête. Plafond commun de
payload B : première résolution sous B ; seconde sous B moins le résident
nouveau de la première. Le pic combiné max(pic1, résident1 + pic2) reste <= B.
Contrôles de quota, navigation, tables héritées, allocateurs et hôte sont
séparés. Aucun PMR local ne sert d'upstream à des allocations retenues.
Les mouvements modifiés peuvent créer deux tables/modèles pour un profil
réparable : coût borné explicite, sans promesse de partage des nouveaux
payloads entre snapshots. Les entrées inchangées restent communes.

La copie Java du catalogue perd permissions/provenance ; des overrides par
domaine dupliquent le protocole ; dériver du snapshot statique viole la règle
native. Un PMR temporaire englobant les deux snapshots ne survivrait pas aux
plans après fermeture du profil. Deux résolutions bornées sur l'upstream global
évitent ce défaut. Les trois sources ci-dessous sont revérifiées pour interfaces,
ABI/durées de vie et compatibilité ; AIP-180 ne rend pas un DTO C extensible.
Le [draft C++, memory_resource](https://eel.is/c++draft/mem.res.class) précise
allocate/deallocate et l'égalité des ressources, sans prouver notre comptabilité.

La création reste dans navigation_profile.cpp ; le protocole commun de
requêtes T168/T169 est regroupé dans navigation_request.cpp, sans nouvel owner
et sans fichier par mode. Les conversions de statuts/clés sont partagées par
leur en-tête privé, jamais copiées en Java.


Sources indépendantes revérifiées : [C++ Core Guidelines I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Google AIP-180](https://google.aip.dev/180).
Elles motivent interfaces/propriété, ABI/durées de vie et compatibilité ; elles
ne prouvent pas nos contrôles. AIP-180 concerne protobuf/JSON. Aucun DTO C
existant n'est agrandi pour ce raccord.

Le C ajoute `RgnMovementRequestPolicy`, `RgnMovementObjective`,
`RgnMovementGeneration`, `RgnMovementOverride`, `RgnMovementRequest`,
`RgnMovementResolutionLimits` et leurs rapports. Deux fonctions additives :
`rgnNavigationProfileCreateWithMovementPolicy` et
`rgnNavigationProfileResolveMovementRequest`. Les fonctions T168 gardent leurs
permissions et délèguent au même protocole. Le catalogue des erreurs C est
mappé explicitement depuis les statuts natifs, sans dépendre de leur ordinal.
Les snapshots rapportent révisions, entrées partagées/modifiées et mesures des
payloads nouveaux. Une durée plus courte absente du profil est refusée aussi.

La création C actuelle propose une durée par entrée ; ce raccord n'ajoute pas
de catalogue autonome multidurée ou opaque. Les origines par entrée et la
lecture générale de toutes les déclarations ne sont pas exposées par le rapport
agrégé. Un objectif modifié requiert une nouvelle révision de modèle, distincte
aussi des modèles hérités non sélectionnés. Les modèles modifiés peuvent être
construits séparément dans les deux snapshots d'un profil réparable, sous le
plafond commun de payload. Les entrées inchangées restent partagées.

Validation Windows/Linux x64 : **18 CTests ciblés par OS**, dont cinq nouvelles
catégories (sélection, objectifs, génération, ressources, réparation D* Lite),
cinq régressions T168, trois contrats C Ground/Volume/mixte et cinq contrats
natifs `profile-*`. Vérifications : héritage versus sélection vide ; clé exclue
par le profil et doublons ; objectif sans permission, négatif ou NaN ; collisions
de révision ; extension de distance, durée ou multiplicité ; pointeur manquant ;
conversion sans mémoire ; plafond de payload exact accepté, inférieur d'un octet
refusé ; travail inférieur d'un crédit refusé ; fermeture du parent et absence
d'ancêtres requêtes. Aucune publication partielle après refus. La fixture C
partagée inclut stddef.h pour sa propre utilisation de NULL sur les deux OS.

La résolution T168/T169 est regroupée dans navigation_request.cpp ; la création
reste dans navigation_profile.cpp, avec conversions clés/statuts partagées par
leur en-tête privé. Aucun solveur/mouvement n'est réimplémenté.
Nommage : quatre unités, 41 fichiers parsés sans diagnostic, 395 hors audit
ciblé. clang-format 22.1.8 sur 436 fichiers C/C++ possédés.
Java, FFM et les paquets ne sont pas encore qualifiés pour ces nouvelles entrées.
T169 et la case globale bindings restent ouverts.


<a id="jextract-argument-files"></a>

### Génération FFM au-delà de la ligne de commande Windows — T169

La sélection T169 (167 fonctions, 218 structures, 18 callbacks, 176 constantes)
produit une commande reconstruite de **33 101 unités UTF-16** sur le poste
Windows, au-delà des 32 767 caractères de CreateProcessW, zéro terminal compris.
Le lancement échouait avant de générer FFM. La couverture reste entière :
le task utilise désormais le mécanisme standard `java @arguments.txt` sur
Windows et Linux, avec citation et échappement des valeurs selon le lanceur.
Aucun déplacement raccourci du SDK ni récupération de sources n'est ajouté.

Un fichier par OS, réécrit sous le temporaire possédé du produit :
`tmp/jextract/<OS>/arguments.txt`. La propriété publique
`rgn.jextractArgumentBytes` borne sa taille (défaut **64 Kio**).
Le fichier Windows qualifié fait **36 224 octets** après encodage/échappement.
Les répertoires existants sont vérifiés contre les redirections ; le fichier
existant doit être régulier sans suivre un lien. Une écriture impossible ou
un plafond dépassé échoue explicitement. Ce mécanisme relève du build opté en,
sans écriture du runtime et sans accumulation d'un fichier par tentative.
Pour A unités d'arguments, encodage et stockage sont O(A) ; la commande native
ne dépend plus du nombre de symboles sélectionnés. Les autres sorties de
jextract et la mémoire de son compilateur ne sont pas couvertes par ce plafond.

Sources indépendantes revérifiées : [Java 25, fichiers d'arguments](https://docs.oracle.com/en/java/javase/25/docs/specs/man/java.html#java-command-line-argument-files),
[Microsoft, CreateProcessW](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-createprocessw),
[Gradle Exec](https://docs.gradle.org/current/dsl/org.gradle.api.tasks.Exec.html).
Apports : grammaire du lanceur, limite système et invocation dans le task
existant. La page Gradle courante est en 9.9 : le code est compilé/testé avec
le wrapper 9.7.1 du dépôt, sans déduire sa compatibilité de cette seule page.

Validation Windows/Linux x64 : refus explicite avec un plafond d'un octet,
puis génération réelle de tous les symboles et compilation Java ; les clients
T168/T169 et leurs paquets passent. Chaque séquence réutilise une seule
distribution jextract 25 temporaire vérifiée, supprimée après les essais.
Ce résultat valide le lancement et la couverture sélectionnée, pas toutes les
extensions du binding ni tous les caractères possibles des chemins hôtes.


<a id="java-movement-request"></a>

### Surcharges de mouvements en Java — fin de T169

U03/U04/U07/U25 prolongent le [transport C](#native-movement-request) sans copier
sa résolution. `MovementRequest` décrit sélection optionnelle, patches de
coût/priorité avec révision de modèle, génération restrictive et limites.
Les listes sont possédées et immuables ; absence de sélection et liste vide
restent distinctes. `NavigationProfile.Builder.movementRequestPolicy(...)`
autorise séparément sélection, objectifs et génération, refusés par défaut.
La surcharge `forRequest(NavigationRequest, MovementRequest, MovementRequest.Limits)`
retourne le même type de profil, utilisable dans les trois chaînes existantes.

Le C++ décide des permissions, révisions, possibilités physiques et quotas.
Java encode les données et conserve ses rapports : provenance, entrées
partagées/modifiées, travail et mémoire nouveaux. `movementRequestReport()`
reste inspectable après fermeture du profil. `PlanningException` conserve son
rapport existant et ajoute un rapport de mouvements optionnel. Un refus Java
avant appel ne fabrique pas de rapport natif. Une entrée réentrante C laisse
les outputs intacts : son code de retour est traité avant tout décodage.
Les deux surcharges de requête partagent la publication du handle ; après son
acquisition, échec de décodage ou de construction Java détruit le fils natif.
Aucun parent Java n'est retenu pour prolonger artificiellement sa durée de vie.

Les limites distinguent les octets des entrées de mouvements encodées par Java,
le scratch de conversion C et le pic commun des nouvelles tables. Les contrôles
fixes de navigation/FFM, VM/allocateur, données appelantes et tables héritées
restent séparés. Le rapport mémoire natif ne mesure pas le scratch Java ni le
RSS total. Pour R patches, K unités UTF-16 de clés et D durées, la conversion
Java est O(R+K+D), avec stockage wire borné ; création des records et travail
natif suivent leurs propres coûts. Aucun gain CPU/RSS n'est revendiqué.

Exemple avec révisions, mouvements et ressources choisis par l'hôte :

```java
var root = builder.movementRequestPolicy(new MovementRequest.Policy(true, true, true))
    .resolve(profileRevision, catalogueRevision, setupLimits);
try (root; var snapshot = root.forRequest(requestVersions, movementOverrides, requestLimits)) {
    var request = navigation.agent(body).usingProfile(snapshot, groundSource)
        .in(world).from(start).goal(goal);
}
```

Les alternatives auraient dupliqué les décisions natives ou le protocole
par domaine. Une nouvelle hiérarchie d'erreurs aurait changé les captures
existantes ; le rapport optionnel préserve leur comportement. Sources
indépendantes revérifiées : [C++ Core Guidelines I.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Java 25 Linker, ABI et durée de vie](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Google AIP-180, compatibilité](https://google.aip.dev/180). Leurs apports
motivent interfaces/propriété, transport exact et compatibilité ; AIP-180
concerne protobuf/JSON, pas une extension de disposition C. Les tests ci-dessous
qualifient le raccord et non la parité exhaustive du produit.

**Cinq catégories Java passent sur Windows/Linux x64, dans le build et dans
le paquet installé** :

- Sélection héritée, sous-liste immuable, liste vide donnant NO_PATH, doublons
  et refus d'un mouvement présent au catalogue mais exclu par le profil.
- Coût du vrai plan ramené à zéro, nouvelle révision du modèle, parent inchangé,
  deux gabarits dont le grand reste bloqué, et permissions séparées. Les
  collisions couvrent aussi un modèle hérité exclu de la sélection de requête.
- Distance de génération réduite produisant plusieurs phases bornées ; distance
  nulle sans chemin ; distance, nouvelle durée ou multiplicité ajoutée refusées.
- Quotas de table/travail inférieurs d'un octet/crédit au besoin, conversion
  native et wire Java sans mémoire ; erreurs typées sans résultat partiel ;
  fermeture, mauvais thread, réentrance et interdiction d'ancêtres requêtes.
- Consommation Ground/Volume/mixte après fermeture des profils ; LPA*, D* Lite
  et D* conservent coût et modèle sur READY → NO_PATH → READY ; le suivi orienté
  partage sa table, admet la nouvelle configuration et atteint l'arrivée.

Le scénario incrémental garde des vues planning/live distinctes et publie
explicitement le monde réellement observé par la vue courante. Réparer le
planning n'effectue pas cette publication. L'inspection du modèle orienté
précède son transfert à l'autorité de suivi ; aucune phase absente après
admission n'est interprétée comme une preuve de calcul ou d'arrivée.

Les régressions Java directes `testProfileRequestJava`, `testGroundJava`,
`testVolumeJava`, `testMixedJava`, `testGroundSessionJava`, `testSteeringJava`
passent sur les deux OS. Les **18 CTests par OS** du lot C restent les preuves
du protocole natif inchangé. FFM est régénéré du même en-tête sur chaque OS,
avec jextract 25 vérifié puis retiré du temporaire ; paquets/builds réutilisés.
Le paquet Windows s'exécute avec PATH limité à System32, Linux sans
LD_LIBRARY_PATH/LD_PRELOAD. Le précontrôle négatif du JAR explique l'avertissement
VM Linux avant le chargement correct du natif.
Formateur Java 22.1.8 sur dix fichiers : plages modifiées dans les fichiers
existants, caractères non blancs et idempotence vérifiés. Le code C++ du lot
Java n'a pas changé ; le nommage/format natifs sont qualifiés dans l'unité C.
Pas de campagne Studio/Paper ni de nouvelle mesure d'optimisation du noyau.

T169 est terminée dans ce périmètre. Les priorités sont transmises au contrat
natif ; ce lot ne qualifie pas une politique humaine de départage générale.
La lecture détaillée des entrées, les définitions opaques, les registres
utilisateurs, les autres blocs d'overrides et le DSL général restent des écarts
explicites de l'audit. La case globale bindings reste ouverte.


<a id="native-request-sections"></a>

### Sections typées par requête — transport C de T170

U04/U07/U25 motivent le raccord des neuf autres sections de NavigationOverrides,
après recherche/chemin T168 et mouvements T169. ResolveSections reçoit stratégie
statique, checks, séquence, exécution, ressources/choix de réparation, steering,
smoothing, following et steeringAvoidance. Toutes les fonctions rejoignent
navigation_request.cpp et NavigationConfigurationBuilder. Cette étape C est
complétée par le [raccord Java](#java-request-sections) ci-dessous.

Le masque externe allowedRequestSections est conservé distinct des permissions
stratégie/incremental accordées nativement pour la dérivation interne du
réparateur. Une requête externe sans grant est refusée, même avec les mêmes
valeurs. Le choix statique utilise A*/Dijkstra ; le bloc incrémental remplace
ensemble LPA*/D* Lite/D* et ses quotas, seulement sur une racine déjà réparable.
Les autres sections s'appliquent aux deux snapshots depuis la racine originale,
avec deux révisions fraîches et un budget de travail cumulé. Les DTO existants
gardent leur disposition ; les anciennes entrées conservent leurs sections.

navigation_sections.cpp convertit et inspecte, sans calcul d'algorithme.
Steering utilise steering_wire ; smoothing partage sa conversion optionnelle.
Following ne change pas implicitement steering. Les axes exigent le cadre
orienté existant ; l'évitement déclare un cadre explicite, cohérent avec
celui du profil orienté lorsqu'il existe. Les modèles/validations hôtes
conservent leurs obligations physiques. Absence hérite, zéro est littéral,
la section entière remplace ; un refus ne publie aucun résultat partiel.

Les constructeurs RgnPlan copient les checks/execution résolus indépendamment,
y compris le quota sampling, sans retenir le profil. Les entrées historiques
gardent leur conversion. Le raccord couvre Ground, Volume, mixte et sessions.
La conversion est O(1) pour les descripteurs, plus O(K) pour la clé following
et O(P) pour P passes smoothing ; la validation/copie native charge séparément
poids et axes. Le plafond followingBytes borne les nouveaux payloads des deux
snapshots : seconde résolution sous B moins le résident nouveau de la première,
pic max(pic1, résident1 + pic2). Les owners de quota survivent aux résultats.
Tables héritées, mouvement/conversion T169, valeurs/clés natives, conversion
smoothing (maximumConfigurationBytes), contrôles, allocateur/VM/hôte ont des
comptes distincts. Aucun plafond RSS ou gain CPU n'est revendiqué.

InspectSections copie scalaires/options/provenance et emprunte les clés/poids
au profil immuable ; SmoothingKey lit une clé par index. Chaque lecture est
O(1), sans tableau temporaire ni pointeur vers un rapport local. Java devra
copier les vues pendant la validité du handle avant de conserver ses records.
Une sérialisation par callback ou une reconstruction Java du catalogue
auraient ajouté un protocole ou perdu provenance/partage ; les ouvertures
par domaine auraient dupliqué la résolution.

Sources indépendantes revérifiées :
[C++ Core Guidelines I.1/I.4/I.26](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Google AIP-180](https://google.aip.dev/180). Elles motivent contrats typés,
ABI/durée de vie et compatibilité ; AIP-180 concerne protobuf/JSON, pas
l'extension d'une disposition C. Les sources ne prouvent pas le code.

**Cinq catégories C passent sur Windows/Linux x64** :

- Résolution : valeurs/provenance, toutes les options steering, gradient,
  chaîne smoothing, stratégies des deux familles et axes orientés.
  Modifier following seul conserve les réglages steering du parent.
- Permissions/invalidité : grants internes de réparation insuffisants,
  réparation refusée sur racine statique, NaN/tableau incohérent refusés
  atomiquement et parent inchangé.
- Ressources : pic following exact puis inférieur d'un octet sur deux snapshots,
  travail inférieur d'un crédit, zéro octet, candidats et clés sous plafond.
- Durée de vie : poids appelants modifiés, parent fermé, poids/chaînes/axes
  du fils possédés ; base requête interdite et inspection absente sans résidus.
- Effet Ground : arrivée observée après fermeture du profil, 32 avances de
  durée maximale 0,0625 pour un trajet de durée 2. La dernière pose dévie de
  0,005 : au-delà de la tolérance de préparation 0,001, elle reste acceptée
  sous celle d'exécution 0,01 sans recalage de pose. Zéro phase de séquence
  refuse la préparation.

Treize régressions directes passent aussi : cinq T168, cinq T169 et les trois
domaines, soit **18 CTests par OS**. Formatage 22.1.8 : 438 fichiers possédés,
zéro changement restant ; nommage de onze unités sans diagnostic (52 fichiers
couverts, 386 hors de ce scan ciblé). Arbres réutilisés ; pas de campagne
Studio/Paper ni de nouvelle mesure de performance. [Portée](../tools/test/DEVELOPMENT.md).

Cette étape C ne qualifiait pas les nouveaux appels Java ni leurs effets.
Le [raccord Java suivant](#java-request-sections) apporte ses preuves séparées.
Le [raccord local](#profile-local-steering-native) puis sa
[façade qualifiée](#profile-local-steering-java) concluent T170.
Extensions de registres et DSL général restent distincts.


<a id="java-request-sections"></a>

### Sections typées en Java — qualification de la façade T170

U04/U07/U25 : NavigationSections possède neuf sections optionnelles et un builder
fluent ; recherche/chemin restent dans NavigationRequest et les mouvements dans
MovementRequest. Le nouvel appel forRequest résout l'ensemble atomiquement via
le protocole C++ existant, avec une surcharge héritant les mouvements et une
autre les fournissant explicitement. Une Policy possède un ensemble fermé
de grants ; requestPolicy(Policy) remplace la politique complète du builder.
L'ancienne politique recherche/chemin et ses appels restent utilisables.

Steering.Settings/CompositionSettings/SpringSettings, choix des solveurs et
PlanSmoothing.Settings sont réutilisés. Following et Axes séparent les paramètres
de suivi de ceux du steering. Les rapports de smoothing ne fabriquent pas
maximumConfigurationBytes : cette borne d'entrée n'est pas une valeur native
retenue. Les origines sont celles des couches natives ; le réparateur passe
par une couche request interne même quand son choix est hérité extérieurement.

Les listes/ensembles et les valeurs du rapport sont possédés et immuables.
NavigationSectionsWire encode ; NavigationSectionReportWire copie les vues
d'inspection pendant la validité du handle. Aucun pointeur natif ni parent
Java n'est conservé dans le rapport. Pour P passes, W poids et K unités de clé,
la conversion et la copie sont O(P+W+K) en temps/payload, avec plafonds explicites.
Le wire est partagé par B puis B-utilisés, mais conserve les bornes distinctes
des clés de stratégie et de mouvement. Les copies des deux snapshots partagent
maximumReportBytes, qui compte clés UTF-8, doubles et désormais records des programmes
(cf. [inspection de choix](#java-profile-steering-choice)), et maximumSmoothingPasses
borne leur nombre. Contrôles fixes, objets/références Java, VM/allocateur/hôte,
tables héritées et autres quotas natifs sont séparés ; aucune borne RSS.

Les anciennes et nouvelles surcharges partagent publication/nettoyage du
handle. Une erreur de copie après succès natif détruit le fils, conserve
le travail réellement consommé et son rapport natif READY dans PlanningException,
sans prétendre que le natif a échoué. Un refus avant appel ou une réentrance ne
fabrique pas de rapport natif. Le plafond Java changedStates vient désormais
du snapshot incrémental résolu, ce qui préserve une surcharge de cette capacité.

Exemple, avec valeurs et versions fournies par l'hôte :

```java
var sections = NavigationSections.builder()
    .execution(hostExecution)
    .following(hostFollowing)
    .smoothing(hostSmoothing)
    .build();
var policy = NavigationSections.Policy.allow(
    NavigationSections.Section.EXECUTION,
    NavigationSections.Section.FOLLOWING,
    NavigationSections.Section.SMOOTHING);
try (var root = builder.requestPolicy(policy).resolve(profileVersion, catalogueVersion, setupLimits);
     var request = root.forRequest(requestVersions, sections, requestLimits)) {
    // Les trois chaînes existantes consomment le même request via usingProfile.
}
```

Les alternatives auraient couplé following/steering, copié la résolution en Java
ou perdu l'ownership des vues. Sources indépendantes revérifiées :
[C++ Core Guidelines I.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
[Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Google AIP-180](https://google.aip.dev/180). Elles motivent contrat/propriété,
ABI/durées de vie et compatibilité ; les règles protobuf/JSON d'AIP-180 ne
rendent pas extensible une disposition C. Les tests prouvent leur périmètre.

FFM est régénéré sur Windows/Linux avec jextract 25 vérifié et retiré du
temporaire : 170 fonctions, 235 structs, 18 callbacks et 200 constantes.
Le fichier d'arguments Windows mesure 39 242 octets, sous la borne publique
existante de 64 Kio ; aucune sélection n'a été amputée, aucun SDK ajouté au
build de production. Les arbres et paquets existants sont réutilisés.

**Cinq catégories Java passent dans le build et le paquet installé sur
Windows/Linux x64** :

- Permissions : grants externes distincts de la dérivation de réparation,
  remplacement complet de politique, ensembles immuables, NaN et mauvaise
  famille refusés, confinement de thread et réentrance.
- Valeurs/propriété : sections communes et incrémentales, tous les paramètres
  steering, chaîne/gradient et deux snapshots, coût/modèle T169 dans le même
  appel, rapports et poids lisibles après fermeture indépendante.
- Ressources : pic following exact et inférieur d'un octet, travail inférieur
  d'un crédit, wire nul, copie de rapport ou nombre de passes refusés après
  succès natif. Une clé de mouvement de plus de 16 unités passe sous sa borne
  de 64 malgré une borne de stratégie de 16, sous le même wire cumulé.
- Effets : arrivée observée avec pas 0,0625 et tolérances distinctes, refus du
  corps haut, séquence nulle refusée dans Ground/Volume/mixte. Une passe HOST
  choisie par requête est réellement appelée dans le lissage natif.
- Compositions/réparation : LPA*/D* Lite/D* réparent fermeture/réouverture après
  fermeture des profils. La capacité changedStates passe de 1 à 1 024, au-delà
  de l'ancienne borne Java, sans changer les IDs canoniques ni confondre planning
  et monde observé. Le suivi orienté arrive sous ses nouveaux réglages ; zéro
  octet de politique refuse avant observation. Une réponse angulaire trop
  courte pour la durée de phase est refusée avant effet. Zéro voisin de suivi
  refuse la proposition ; une capacité suffisante exerce les propositions et
  reçus du banc Ground/Volume existant.

Le premier test de lissage utilisait une autre identité de séquence : il a été
corrigé pour conserver l'identité et augmenter la révision, sans modifier le
refus natif. La réponse angulaire égale à la demi-durée est gardée comme cas
négatif explicite ; le cas valide respecte la condition stricte.

Sept régressions directes passent aussi par OS : testProfileRequestJava,
testMovementRequestJava, testGroundJava, testVolumeJava, testMixedJava,
testGroundSessionJava et testSteeringJava. Avec les deux nouveaux appels
direct/paquet : neuf tâches de vérification par OS, pas une campagne complète.
Windows installé utilise PATH limité à System32, Linux aucun LD_LIBRARY_PATH/
LD_PRELOAD. L'avertissement VM Linux provient du précontrôle négatif qui tente
de charger le JAR avant le bon natif. Dix fichiers Java sont formatés avec
22.1.8 (plages modifiées des existants), tokens conservés et idempotence vérifiée.
Le C++ n'a pas changé dans ce lot ; ses 18 CTests par OS restent la preuve
du transport C précédent. [Portée ciblée](../tools/test/DEVELOPMENT.md).

Cette façade laissait steeringAvoidance sans consommateur local de profil.
Le [raccord C](#profile-local-steering-native) et le
[raccord Java](#profile-local-steering-java) prouvent désormais cet effet,
distinct de l'évitement du suivi. Catalogue autonome, plugins et DSL général
gardent les autres écarts de l'audit.


<a id="profile-local-steering-native"></a>

### Phases locales depuis le profil résolu — transport C de T170

**Contexte.** La section steeringAvoidance était résolue et inspectable,
mais la préparation locale utilisait une configuration autonome et aucune
population. Le C++ possédait déjà le protocole correct ; le raccord transporte
ses entrées jusqu'à lui. Il ne duplique ni ORCA ni une autorité d'exécution.

**Contrat.** rgnNavigationProfilePrepareSteeringPhase reçoit une observation,
les révisions monde/repère/exécution, la gravité, une clé explicitement sélectionnée
et une durée, puis exactement une composition/sélection/garde. Les réglages
checks, execution, steering et steeringAvoidance viennent du snapshot. Une
intention ne peut remplacer ses temps de réponse plane/rendezvous.
Une frontière hôte optionnelle conserve l'autorité à son extrémité.
rgnSteeringContinueProfilePhase utilise le snapshot retenu, une clé de sa
sélection et le travail restant. Les entrées historiques à modèle libre
refusent ce mode ; les anciennes dispositions ABI restent identiques.

preparePhase/continuePhase et SteeringHostWorld sont les seuls protocoles.
Le modèle sélectionné reste partagé et le profil peut être fermé. Les checks
et tolérances d'exécution sont conservés séparément. Le lookup de M entrées
avec K octets de clé coûte O(M × K) au pire et O(1) stockage temporaire,
comparaisons débitées avant lecture ; le coût des modèles et du builder est
séparé. Aucun gain de performance n'est annoncé pour ce raccord.

**Observations et callbacks.** Le snapshot d'évitement est emprunté uniquement
pendant la tentative, sous contrôle de thread, monde, repère, version et
couverture. Le hull propre et l'éventuel plan de vitesse sont explicites.
Une phase suivante exige une population fraîche ; elle ne réutilise pas celle
de l'ouverture. Un effet en attente interdit la continuation avant conversion.
Un RgnAvoidanceAttempt contenant un permis de pairs retourne UNSUPPORTED :
ce raccord local conservateur ne fabrique pas d'engagement réciproque.
L'ORCA modifie la préférence, puis la trajectoire entière du corps reste
soumise à la validation physique existante. Les garanties restent limitées
aux observations, bornes de déplacement et attestations hôtes fournies.

Resolve/validate/frontière sont empruntés par appel ; le sampler de pose
optionnel reste associé au monde jusqu'à destruction du plan. sampleHostPose
réutilise le dispatch et le débit de travail de la pose du suivi orienté.
La configuration retenue partage les tables ; les allocations fixes de
contrôle/chaînes et celles du runtime hôte restent hors plafonds de payload.
Aucun nouveau rapport/fichier/cache de production n'est créé.

**Alternatives.** Réencoder le profil en paramètres autonomes perdrait le lien
aux permissions ; ouvrir une autre autorité dupliquerait reçus et arrêt ;
conserver les voisins sur toute la session autoriserait des données périmées ;
présumer une coopération sans engagement serait incorrect.
Sources indépendantes revérifiées :
[ORCA, auteurs UNC](https://gamma-web.iacs.umd.edu/ORCA/) pour les hypothèses de responsabilité,
[OMPL, validation des états/mouvements](https://ompl.kavrakilab.org/stateValidation.html)
pour la distinction endpoint/trajectoire et ses limites,
[Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
pour l'ABI et la durée de vie des callbacks. Les
[Core Guidelines I.1/I.4](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit)
et [AIP-180](https://google.aip.dev/180) motivent types/propriété et ajouts ABI.

**Qualification C.** Cinq catégories profile-steering passent sous Windows
et Linux x64 : sélection, physique, ressources, durée de vie, continuation.
Sept régressions directes passent aussi par OS : cinq section-request,
steering-contract et steering-phase-contract. Les scénarios refusent le
mouvement non sélectionné, le changement de réponse, l'absence de population,
un snapshot d'un autre monde, le hull non attesté, la preuve endpoint seule,
une collision et les plafonds insuffisants. La continuation ferme le profil
et l'ancien snapshot, règle les reçus, prépare avec une population fraîche,
puis règle un refus et l'arrêt sur le propriétaire initial. La réentrance et
l'expiration du token de trajectoire sont contrôlées.

Format 22.1.8 : 439 sources possédées, aucun format restant. Nommage ciblé :
trois unités, 47 fichiers couverts, aucun diagnostic ; 392 fichiers hors cette
base ciblée, sans prétention d'audit global. Les sélections FFM additives
conservent 172 fonctions, 237 structs, 18 callbacks et 200 constantes ;
génération Windows/Linux avec SDK temporaire vérifié puis retiré.
La [qualification Java et des paquets installés](#profile-local-steering-java)
complète cette preuve ; le seul transport C ne suffisait pas.


<a id="profile-local-steering-java"></a>

### Phases locales depuis profil — façade Java et clôture de T170

**Résultat.** NavigationProfile.prepareSteeringPhase reçoit ProfileRequest :
monde courant, observation, clé sélectionnée, durée, ProfileLimits de transport,
une composition/sélection/garde, pose et population optionnelles. Les modèles
et réglages physiques/comportementaux restent ceux du snapshot C++.
Les clés de mouvement et de stratégie ont des plafonds distincts dans le même
wire borné : le contrat utilise un modèle de 37 caractères avec une borne de
stratégie de 8 octets. Aucun solveur ni ORCA n'est copié en Java.

SteeringPhase conserve GroundExecution et expose continueProfilePhase.
Les modes historique à modèle libre et profil à clé sélectionnée partagent
frontier, conversion d'intention, publication/nettoyage dans openPrepared.
Ils ne peuvent remplacer mutuellement leurs modèles. Un reçu non réglé refuse
avant conversion. La phase suivante emprunte une nouvelle population ;
LocalAvoidance expose snapshot, index propre, hull et plan de vitesse optionnel.
Les permis réciproques de pairs restent hors de ce raccord local conservateur :
le transport les refuse explicitement.

Le sampler est alloué dans l'arène du plan et survit à la préparation et au
profil ; resolve/validate/frontière sont empruntés par appel. Aucun nouveau
propriétaire ni grant lors de la continuation. Les plafonds de payload restent
distincts du runtime hôte, des stubs/allocations VM/contrôle et du RSS. Sources,
alternatives et limites du [raccord C](#profile-local-steering-native) s'appliquent.

**Qualification.** Les cinq catégories ProfileSteeringContract passent en
direct et dans le paquet installé sous Windows/Linux x64 : sélection,
physique, ressources, durée de vie, continuation. Les sélections conditionnelle
et à gardes utilisent le sélecteur natif. Dans les hôtes cinématiques d'essai
avec support au sol ou en espace libre, le voisin indépendant réduit la vitesse,
puis les reçus confirment progression, arrivée et libération. Collision et preuve
endpoint seule refusent la phase. Ce lot ne qualifie pas Studio/Paper.

L'erreur de position réellement observée à l'arrivée est .005, supérieure à
checks.positionError=.001 et inférieure à execution.positionError=.01 :
l'arrivée est acceptée sans réécrire l'observation. Les plafonds wire/clé/travail
insuffisants refusent avant callback ; maximumNeighbors=0 produit MEMORY_LIMIT.
Thread incorrect et réentrance depuis validation sont refusés. Pose changeante
sans sampler : UNSUPPORTED ; avec sampler, les appels continuent après fermeture
du profil. La continuation règle acquisition/avances, ferme profil et ancienne
population, prépare avec un snapshot frais, puis achève la phase finale sous
la même révision d'exécution et le grant initial.

Par OS : testProfileSteeringJava, testProfileSteeringPackage, testSteeringJava,
testSectionRequestJava et testMixedJava passent ; les trois dernières sont
les régressions directes. Après ajout du témoin de tolérance dans le seul
nouveau test, direct et paquet sont relancés et passent sur les deux OS.
Windows installé utilise PATH limité à System32 ; Linux aucun
LD_LIBRARY_PATH/LD_PRELOAD. Le warning VM Linux vient du précontrôle négatif
qui tente de charger le JAR comme natif. Douze CTests par OS complètent ces
preuves. Quatre fichiers Java sont formatés en 22.1.8, tokens préservés,
idempotence vérifiée. Arbres/paquets réutilisés, SDK temporaires retirés ;
aucun profilage ni gain de performance revendiqué.

**T170 est conclue dans son périmètre** : onze sections, permissions/provenance,
copie bornée et consommateurs qualifiés dans ses trois lots. Le DSL général,
les plugins/registres utilisateur du binding, le catalogue autonome et la
spline cubique naturelle restent ouverts. Backlog : cinq points sur vingt-deux.

<a id="natural-cubic-binding"></a>

## Spline cubique naturelle dans les bindings — T171

U24 demande des passes sélectionnables/composables préservant la physique ;
U25 demande le même service depuis Java, avec profils, quotas et diagnostics.
Le [lot natif](kernel.md#natural-cubic-smoothing), commité en `df3a1b00f`,
définit naturelle temporelle, projection des nœuds libres et attestation cubique
réalisée. Le transport ajoute sa sélection sans recopier l'algorithme.

`PlanSmoothing.Strategy.NATURAL_CUBIC` et `PlanSmoothing.Natural` exposent
le déplacement maximal d'un nœud libre (longueur) et le résidu d'accélération
admissible (longueur/temps²), tous deux explicites. Le constructeur historique
de Settings laisse cette option absente. Même convertisseur C pour appels
directs, profils communs et surcharges autorisées ; aucune seconde résolution.
L'inspection recopie la présence, les deux valeurs, les clés et la provenance
dans des valeurs Java possédées, lisibles après fermeture des profils.
Le plafond de rapport compte le payload variable ; les scalaires fixes sont
séparés, comme les anciens réglages. Le parcours Volume fluide utilise réellement
le profil résolu après fermeture du parent et de l'enfant.

Fragment avec limites et tolérances fournies par l'application :
```java
var smoothing = new PlanSmoothing.Settings(
    List.of(PlanSmoothing.Strategy.NATURAL_CUBIC), smoothingLimits,
    Optional.empty(),
    Optional.of(new PlanSmoothing.Natural(maximumDisplacement, maximumAccelerationError)));
```

La surcharge `SmoothingPass.reshape(knots, CurveConstraints)` et l'entrée C
`rgnSmoothingPassReshapeConstrained` délèguent à la transaction native existante :
contrôle des références réellement préparées, même emprunt synchrone/token,
buffer borné, thread et durée de vie ; aucune seconde autorité. Pour K passes,
conversion des clés O(K) temps/payload ; nouveaux réglages O(1). Pour N nœuds
de callback, conversion O(N) temps/scratch borné, plus coûts physiques natifs.
Le record de contraintes compte aussi dans le plafond de transfert Java.
READY inchangé n'atteste pas une naturelle réalisée ; une passe suivante peut
modifier C². Les dérivées sont vérifiées sous la tolérance publique.

### ABI 4 explicite et conversion unique

Audit actuel : rgnAbiVersion retourne 3, GroundPlanner.loadLibrary exige 3
avant d'ouvrir les propriétaires, et les tests C vérifient ce même numéro.
RgnSmoothingSettings alimente déjà appels directs, créations de profils et
surcharges ; RgnNavigationSmoothingInfo est incorporé au rapport d'inspection.
Ajouter des champs changerait les tailles/offsets. Le numéro d'ABI passe donc
explicitement à 4, annoncé dans le header par une constante extraite, utilisée
dans la bibliothèque et sa façade Java. Un ancien JAR exigeant 3 refuse la
nouvelle bibliothèque ; le nouveau refuse la 3 avant les appels de navigation.
Les clients C doivent vérifier la version avant toute utilisation des DTO ;
la bibliothèque ne peut déduire la taille réelle d'un pointeur C ancien.

La refonte n'est pas une release SDK stable. Choisir la rupture explicite plutôt
que dupliquer les fonctions Ground/Volume/Mixed/session/profil pour chaque
DTO V2, ou introduire une chaîne d'extensions générique pour deux valeurs.
Aucun champ existant n'est réaffecté. Les IDs 0–3, dont HOST=3, sont conservés ;
NATURAL_CUBIC est ajouté après eux. Deux scalaires et une présence typée copient
SmoothingNaturalSettings dans le convertisseur commun, puis l'inspection les
recopie ; aucune seconde résolution ni algorithme Java. Les signatures Java
historiques gardent un constructeur qui laisse le nouveau réglage absent.
Une nouvelle surcharge reshape contrainte délègue au même emprunt/buffer,
avec la même durée de vie et les mêmes quotas, sans moteur de preuve distinct.

Limites : reconstruire et redéployer bibliothèque, JAR, clients C/C++ et
consommateurs locaux ensemble ; le numéro d'ABI n'est pas le numéro SemVer du
produit. Pas de promesse de migration binaire 3→4 ni d'extension indéfinie du DTO.
Un protocole structSize/version serait à définir pour une future ABI stable.

Sources indépendantes revérifiées :
- [WG14 N1570, `6.2.7](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) :
  correspondance/ordre des membres et types compatibles entre unités C ;
  ne fournit pas de mécanisme de version de bibliothèque.
- [Oracle Java 25, Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  layouts et descripteurs doivent décrire l'ABI réellement appelée ; FFM ne
  transforme pas un ancien record en un nouveau.
- [SemVer 2.0.0](https://semver.org/) : rupture publique à communiquer et API de
  développement non stable ; ne dicte pas le choix de notre compteur d'ABI.


### Qualification et limites

Cinq catégories du contrat Java passent en direct **et depuis le paquet installé**
sur Windows et Linux x64 : calcul/réalisation, refus, profils, ressources,
composition/emprunt. Le banc vérifie C0/C1/C² par formules de Hermite sur les
phases publiées, compare l'accélération native, puis intègre les forces jusqu'à
l'arrivée. Il exerce options absentes/NaN/négatives avant callbacks, refus physique
atomique, profil fluide après fermeture des parents, snapshots statique/réparation
sous permissions, crédit exact et un crédit de moins, scratch nul, versions
périmées, gradient puis naturelle, référence non naturelle refusée, emprunt expiré
et erreur ignorée non effaçable. Le volume d'essai est libre et volontairement
raffiné ; ce seul banc ne prouve pas le contournement d'obstacles. Le lot natif
qualifie aussi collisions et corps Ground/3D. Pas de campagne Studio/Paper.

Huit CTests passent par OS : cinq sections de requête, Ground, Volume et Mixed,
avec les nouveaux champs et essais contraints. Les façades Java sections et
Volume passent par OS ; sections sont aussi rejouées dans les paquets isolés.
Le rejet d'ABI incompatible passe dans une VM distincte par OS ; sa bibliothèque
de test exporte seulement le compteur, aucun ancien runtime et aucun paquet
installé. L'ancienne vérification `version == 3` refuserait symétriquement 4,
sans réintroduire un ancien JAR. Les clients C doivent vérifier la version :
la bibliothèque ne peut déduire la taille d'un ancien pointeur C. Java ne tente
pas de décharger une bibliothèque incompatible et continuer silencieusement.

Windows installé utilise PATH System32 ; Linux retire LD_LIBRARY_PATH/LD_PRELOAD.
L'avertissement JVM Linux du contrôle négatif qui essaie de charger un JAR reste
distinct du chargement réussi de la vraie bibliothèque ; aucune protection de
binaire n'est affaiblie. Jextract 25 officiel est régénéré sur les deux OS,
archives SHA256 vérifiées et distributions temporaires supprimées. Les arbres,
paquets et cache Linux distinct existants sont réutilisés.

Clang-format 22.1.8 est conforme sur 442 fichiers possédés ; les six fichiers
Java concernés sont formatés avec garde de tokens et idempotence. Le nommage
des huit unités C/C++ du transport donne zéro diagnostic, 51 fichiers couverts
et 391 hors de cette base ciblée. Le document utilisateur steering.txt est
inchangé. Aucun gain de performance/RSS n'est annoncé. La portée reproductible
figure dans [le guide des tests](../tools/test/DEVELOPMENT.md).
**T171 est close pour ce contrat.** Le backlog global et le DSL général restent ouverts.


<a id="owned-steering-recipe-binding"></a>

## Recette de steering native exposée C/Java — T172 P07–P09

U19/U25 : le builder fluide Java SteeringRecipe.builder(limits).linear(key).build()
publie un vrai propriétaire C++ SteeringRecipe ; aucune formule/registry de
steering n'est dupliquée en Java. Six axes possibles et normalVelocity,
inspection copiée côté Java, fermeture explicite AutoCloseable sur le thread
créateur. La recette conserve seulement les choix, jamais observations, corps,
monde ou autorité. Les snapshots d'inspection Java restent lisibles après close ;
le C emprunte les clés jusqu'à destruction du handle. Pas de finalizer.

Le C ajoute les DTO RecipeInput/Report/Info et quatre fonctions
rgnSteeringRecipeCreate/Inspect/Destroy/Compose. L'ABI reste 4 : les vieux
layouts/signatures sont conservés et jextract 25 régénère les deux plateformes.
Un client utilisant ces nouveaux symboles nécessite le binaire mis à jour ;
ABI 4 signifie ici compatibilité des layouts existants, pas présence de toutes
les futures extensions dans un ancien binaire.

L'overlay de taille fixe remplit uniquement les clés {NULL,0} depuis la recette.
Il ne remplace ni chaîne vide explicite, ni longueur malformée, ni autre clé.
Les blocs facing/normal/drive requis restent fournis par l'hôte. Le décodeur
existant, SteeringRecipe.bind puis NavigationBuilder.composeSteering consomment
le même grant ; spring réutilise ses paramètres typés et son calcul existants.
La liaison ne remet aucune observation à l'heure et ne certifie aucun mouvement.
Les arènes d'appel ne survivent pas au retour et aucun pointeur de celles-ci
n'est retenu par la recette.

Ressources distinctes : maximumBytes borne le payload alloué par le builder
natif, maximumKeyBytes ses caractères totaux ; contrôleur et handle fixes sont
rapportés séparément. Le transport Java a maximumWireBytes, débité avant
publication (buffer d'inspection inclus). Ces compteurs excluent VM, allocateur,
blocs de contrôle standards et RSS. Pour une clé rgn.seek, mêmes mesures sur
Windows/Linux x64 : 13 crédits de création, 8 caractères, 320 octets de
payload/pic, contrôle 48, handle 24, wire Java 272. Ce sont des octets demandés
et des unités de travail, pas une mesure de performance CPU.

Décisions/alternatives : handle possédé plutôt que pointeurs d'arène ou
reconstruction par appel ; snapshot plutôt que référence de membre pendante ;
ajouts plutôt que modification des DTO. Sources indépendantes revérifiées :
[Oracle FFM 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/package-summary.html),
[Core Guidelines R.20/R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership),
[SWIG 4.3, ownership des proxies/références](https://www.swig.org/Doc4.3/Java.html).
Ces références orientent ownership/interop, pas un remplacement de jextract.

Qualification ciblée : cinq catégories axes, ownership/thread, validité,
ressources, composition multi-axes/spring ; cinq CTests C ABI plus deux
régressions C steering/phase par OS. Java testSteeringRecipeJava et
testSteeringRecipePackage passent les cinq catégories, puis testSteeringJava
passe les consommateurs du wire, sur les deux OS. Sont vérifiés notamment
mutation/destruction des clés d'entrée, thread étranger, close répété/refus
après close, clé/axe contraire, observation périmée, grants/octet exacts et
un de moins, refus wire avant publication. Le nouveau test C++ du transport
utilise le même lien runtime statique MinGW que les probes existantes pour ne
pas réintroduire les DLL de toolchain manquantes. Les tests C existants
continuent aussi à compiler le header ajouté.

Ce premier lot ne qualifiait que la préférence. Le raccord de réalisation est
qualifié séparément [ci-dessous](#steering-recipe-execution-binding) ; la
composition conditionnelle durable et la possession par le profil restent
ouvertes. Pas de qualification Studio/Paper déduite, backlog inchangé à 17/22.


Clang-format 22.1.8 : 453 fichiers possédés conformes. Audit de nommage
ciblé via trois unités C++, 41 fichiers couverts, 412 hors de cette base
ciblée, aucun diagnostic/échec de parsing. Ce scope n'est pas un nouvel
audit de tout le dépôt. Arbres/paquets réutilisés ; jextract temporaire
supprimé après génération. Document utilisateur steering.txt inchangé.


<a id="steering-recipe-execution-binding"></a>

## Recettes dans les phases physiques C/Java — T172 P10–P12

Le transport réutilise preparePhase/continuePhase et leurs adaptations de profil.
Seule la conversion de composition choisit decodeComposition ou la liaison
native bindRecipe. La BoundSteeringComposition locale conserve ses entrées
jusqu'au builder physique. La recette ne déclenche aucune préférence provisoire,
deuxième calcul de drive ou nouvelle autorité. La phase ne conserve aucun
handle de recette ; ses observations/candidats sont ceux des owners existants.

Quatre fonctions C sont ajoutées sans changer les DTO ABI 4 :
rgnSteeringRecipePreparePhase, rgnNavigationProfilePrepareSteeringRecipePhase,
rgnSteeringRecipeContinuePhase et rgnSteeringRecipeContinueProfilePhase.
Java expose SteeringRecipe.preparePhase, les surcharges de
NavigationProfile.prepareSteeringPhase et de SteeringPhase.continuePhase/
continueProfilePhase. Elles partagent conversions, callbacks, rapports et
l'ouverture existante. Les anciennes entrées restent consommées/qualifiées ;
elles ne sont pas des runtimes concurrents ni des aliases factices.

Le choix de recette est fourni pour chaque tentative. Les réglages et
mouvements du profil restent résolus, immuables et sélectionnés ; la recette
ne permet ni nouveau mouvement, ni remplacement des settings. Une continuation
reprend la configuration et le reste du grant d'ouverture ; aucun nouveau grant
n'est accepté. Une recette/profil/snapshot de voisins fermé après préparation
n'invalide pas l'exécution. La fermeture de recette pendant un callback est
refusée par CallGuard, sans perdre son handle. Java récupère le handle ouvert
au dernier moment, après conversion, et ne le retient pas dans le plan.

Les refus restent distincts : une clé contraire est refusée avant le builder,
sans effet ni perte de frontière ; un problème pendant la préparation physique
de continuation est mémorisé par l'autorité et impose son arrêt. Ce dernier
cas ne devient pas réessayable par rafraîchissement d'une observation. Le test
confirme STALE, frontière indisponible, propriétaire conservé, puis commande
INTERRUPT et reçu de freinage observé avant libération.

Choix et alternatives : liaison possédée locale plutôt que handle d'arène
retenu ; mêmes helpers/owner plutôt que copie du protocole ; modèle hôte plutôt
que mouvement imposé ; grant restant plutôt que nouvelle demande autonome.
Sources indépendantes revérifiées :
[Reynolds 1999, steering/locomotion](https://www.red3d.com/cwr/steer/gdc99/),
[Oracle Arena 25, scopes et confinement](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html),
[Core Guidelines R.20/R.21, ownership](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership).
Ces références ne certifient ni les collisions, ni nos garanties de reçus.

Cinq catégories de SteeringRecipePhaseContract passent sur Windows/Linux x64,
en direct et dans les paquets isolés : effets physiques, validité, propriété/
réentrance, ressources, continuation. ExecutionDriver intègre les accélérations
avec son état observé ; aucune position finale n'est copiée dans les reçus.
Parcours Ground sur plan et Volume avec déplacement sur trois axes, avec et
sans profil ; spring standalone ; ORCA dans le plan de vitesse déclaré des deux
domaines ; destruction des sources avant effet ; obstacle intérieur avec deux
extrémités libres via bornes de trajectoire conservatrices et corps AABB fixe.
Les continuations passent standalone/profil dans les deux domaines avec une
transition observée, reçu inconnu non rejouable et libération finale.
Le grant exact de la fixture Ground est de 74 crédits d'ouverture sur les
deux OS ; 73 refuse sans publication. Ce n'est pas une mesure de CPU/RSS.

Régressions : douze CTests transport steering/recipe/profile par OS et
testSteeringRecipeJava, testProfileSteeringJava/Package, testSteeringJava.
Le scénario d'évitement conserve sa projection déclarée : ce n'est pas une
qualification d'ORCA volumique non planaire. Le banc de géométrie AABB fixe
ne qualifie pas toutes les formes/rotations ou un serveur Paper/Studio.
Format C++ 22.1.8 conforme sur 453 fichiers ; nommage via l'unité de phase,
46 fichiers couverts et 407 hors base ciblée, aucun diagnostic/parsing échoué.
Le nouveau banc Java est aussi formaté avec 22.1.8 en mode Java, sans changement
de tokens. Arbres/paquets réutilisés et outils jextract temporaires supprimés.

T172 reste ouverte : le profil ne possède pas encore la recette et la
composition durable conditionnelle/les autres familles du DSL restent à traiter.
Le backlog global demeure 17/22 ; aucun point large n'est coché par ce seul lot.


<a id="java-binding-runtime-packages"></a>

## Organisation Java : mécanismes communs et contrôles — T172 P13

La [cible par familles](architecture.md#java-family-packages) répond au retour
utilisateur sur le package fourre-tout. Ce premier lot extrait NativeLibrary
vers internal/runtime et NativeStatus/GeometryWire vers internal/transport.
Le planner Ground ne possède plus le chargement global ni le codage des statuts.
Les 36 consommateurs techniques utilisent ces propriétaires communs ; aucune
méthode du protocole de plan n'est rendue publique.

Le corps du loader est identique après normalisation des espaces : chemin réel,
verrou par classloader, refus d'autre bibliothèque, contrôle ABI 4. Les huit
corps de conversion géométrique/identité/état sont aussi conservés, et les vingt
associations statut/constante C sont identiques à la base 588f9024f.
Le codec vérifie la bijection du catalogue fermé et refuse les codes inconnus.
Il initialise O(S) stockage pour S statuts, puis convertit en O(1), sans tableau
créé par appel. Ces propriétés ne constituent pas une mesure de CPU ou de RSS.

PlanarControls réside désormais dans rgn.motion.controls. L'ancien type racine
est retiré ; les ports/tests clients et ConnectedClient Fabric importent le
nouveau nom. Le codec de valeurs commun est appelé par les adaptations Ground :
la délégation ne copie pas les calculs ni les données persistantes. L'ABI,
jextract, les algorithmes C++ et le graphe Gradle sont inchangés. internal reste
une convention de contrat en classpath, sans promesse de confinement JPMS.

Cinq catégories BindingRuntimeContract passent Windows/Linux x64, direct et
paquet isolé : chargement/ABI, statuts, valeurs/support absent ou zéro, limites/
durées de vie des segments, contrôles directionnels natifs. Le JAR contient le
nouveau type et aucun rgn/PlanarControls.class périmé. Le test d'ABI incompatible
en VM séparée et les régressions Dimension/SteeringRecipePhase passent aussi.

Les cinq cas du client Minecraft directions/freshness/release/refusals/flight
passent hors serveur sur les deux OS ; l'adaptateur Fabric se compile avec le
JAR courant et les dépendances locales vérifiées. Aucun serveur n'est lancé,
aucune dépendance n'est téléchargée. Les JAR d'adaptateur existants sont remplacés,
les sorties temporaires de compilation sont supprimées. Les cinq nouveaux
fichiers Java sont formatés avec clang-format 22.1.8, tokens préservés.

La migration Java reste ouverte : 63 fichiers demeurent au niveau racine,
dont les adapters de familles et owners imbriqués. Les modèles communs encore
sous GroundRequest et les accès de durée de vie doivent être séparés avant
les lots de familles suivants. Aucun SDK fini ou rangement complet n'est
annoncé ; les recettes possédées par le profil restent la suite fonctionnelle
après ce rangement. Sources/alternatives dans l'architecture et objectif.md.


<a id="java-shared-value-packages"></a>

## Valeurs Java communes par famille — T172 P14

Les contrats partagés ne sont plus imbriqués dans le planner ou la demande
Ground : geometry.Vec3/Bounds/Triangle, support.Revision/Status, movement.State.
Les 136 consommateurs Java actifs concernés, dont les contrats et adaptateurs
Minecraft, utilisent ces mêmes types. Les anciens GroundRequest$Revision/
Vec3/Bounds/Triangle/State et GroundPlanner$Status sont retirés sans alias ;
leur absence dans le classpath et les JAR est vérifiée. Le nom binaire Java
change : les clients doivent être recompilés pour cette API encore en refonte.

Les cinq records conservent les noms et l'ordre des composantes ainsi que leurs
types primitifs ; les références de valeurs pointent vers les classes déplacées.
L'enum conserve ses vingt valeurs dans le même ordre, comparées à f3edfce8f.
Aucune validation, tolérance, conversion d'unité ou valeur comportementale
n'est introduite. Le codec de triangle rejoint GeometryWire, avec corps
conservé ; les autres conversions suivent seulement les nouveaux imports.
Les modèles ne dépendent ni du transport ni de Ground. L'ABI C 4, jextract,
les calculs et les sources C++ sont inchangés.

La [décision d'organisation](architecture.md#java-family-packages) s'appuie
sur JLS 25 chapitre 7, Spring Modulith fundamentals et Gradle Java Library
(frontières/imports, familles, produit unique). Alternatives et limites
restent dans objectif.md : ni Common.Types fourre-tout, ni records dupliqués
par domaine, ni façade de compatibilité pour les anciens noms.

Qualification Windows/Linux x64 : cinq catégories BindingRuntime en direct/
paquet (chargement/ABI, statuts, valeurs/support, mémoire/lifetimes, contrôles),
ABI incompatible refusée en VM distincte, Dimension, parité Java/C Ground/
Volume/Mixed, et SteeringRecipePhase direct/paquet avec effets intégrés et
grant restant. Les probes natifs et arbres existants sont réutilisés.
Tous les sources main/contrats sont compilés ; compileTestJava ne possède
pas d'autres sources dans cette configuration. Les six anciennes classes
ne sont plus dans les JAR ; aucune référence de type retiré ne reste dans
les sources Java actifs audités.

Minecraft : cinq cas client par OS, contrats Paper de géométrie/états/
protocole hors serveur et compilation des adaptateurs Paper/Fabric passent
avec les dépendances locales vérifiées. Ces vérifications ne qualifient pas
une nouvelle session serveur réelle. Les JAR de bench existants sont remplacés,
sans nouvelle copie d'arbre SDK ou téléchargement.
Huit fichiers Java nouveaux/concernés sont formatés avec 22.1.8 en mode Java,
avec tokens préservés. Aucune modification du document utilisateur steering.

Le rangement des familles publiques reste ouvert : 63 fichiers demeurent
directement dans rgn ; ce nombre ne mesure pas le découplage des types partagés.
Les déclarations de mouvement encore imbriquées, steering/smoothing, leurs
convertisseurs et les propriétaires d'exécution restent à organiser avant
de reprendre la possession des recettes par les profils. Backlog 17/22 inchangé.


<a id="java-smoothing-family"></a>

## Famille Java smoothing et métadonnées physiques — T172 P15

Le retour utilisateur sur le package fourre-tout devient un déplacement par
responsabilités : PlanSmoothing et SmoothingPass résident sous
rgn.motion.smoothing. Le premier ne contient plus de layouts, codes C ou
conversions FFM. Le second est un contrat de capacités synchrones ; son
implémentation package-private et SmoothingWire sont sous
rgn.internal.transport.smoothing. Aucune méthode du protocole Plan n'est
rendue publique. Les calculs et la réalisation du smoothing restent C++.

Contact et MovementPhase rejoignent movement, retirant GroundRequest.Contact
et GroundPlanner.Phase. MovementWire possède le codage fermé des contacts et
la lecture de phase ; GroundWire délègue. CallbackStatus extrait uniquement
l'encodage borné du travail et le rôle de réception de faute ; HostCallbacks
conserve l'unique faute et ses adaptations de domaine. BindingFailures remplace
la fabrique GroundPlanner.inputLimit ; le constructeur public de diagnostic
ne donne aucun accès au plan/grant. Le diagnostic reste temporairement sous
GroundPlanner, à reprendre avec l'organisation navigation.

Le constructeur et les corps des opérations du pass emprunté sont comparés à
a981c7ead après normalisation des espaces, @Override et délégations de codec :
ils sont conservés. Aucun token constructeur public, nouveau wrapper par
opération ou seconde autorité. Les cinq stratégies gardent les mêmes constantes
C dans l'adaptation interne. Les composantes du nouveau record physique restent
les mêmes ; pas de tolérance, défaut comportemental ou budget modifié.
Les noms binaires Java changent et exigent recompilation. ABI C 4, sources
natives, jextract et graphe Gradle sont inchangés.

Qualification Windows/Linux x64 : onze tâches ciblées par OS, sans campagne
native ou Studio :
- NaturalCubic direct/paquet : mathématiques/exécution, refus, profils,
  ressources, composition/borrow. Ajout du refus depuis un autre thread,
  avec expiration et contraintes du borrow déjà vérifiées.
- SectionRequest direct/paquet : permissions, valeurs/ownership, ressources,
  physique, compositions/réparation ; le pass HOST reste consommé.
- BindingRuntime direct/paquet : chargement/ABI, codes fermés, valeurs,
  mémoire/durées de vie, contrôles natifs. Contacts inconnus refusés ;
  anciennes classes Contact/Phase/PlanSmoothing/SmoothingPass absentes du JAR.
- Parité Java/C Ground, Volume, Mixed : phases physiques, parcours, arrêts
  et réparations conservent les sorties des probes natifs existants.
- SteeringRecipePhase direct/paquet : physique, validité, ownership,
  ressources, continuation. Le coût d'ouverture Ground reste 74 crédits.

Tous les sources main/contrats sont compilés. Minecraft vérifie ses cinq
catégories client et ses contrats Paper de géométrie/états/protocole hors
serveur ; adaptateurs Paper/Fabric recompilés sur les deux OS avec les produits
courants et dépendances locales vérifiées. Aucun serveur ni téléchargement.
Arbres, paquets et JAR de bench existants réutilisés ; onze fichiers ciblés
formatés/vérifiés avec clang-format 22.1.8 en mode Java, tokens préservés.
Le document utilisateur docs/edgn/steering.txt est préservé et exclu des commits.

[Décision, trois sources indépendantes, alternatives et limites](architecture.md#java-family-packages).
Le rangement complet reste ouvert : 61 fichiers directement dans rgn ;
steering, navigation, coordination et autres déclarations attendent leur lot.
Les recettes possédées par le profil restent après cette priorité d'organisation.
Aucun point global large fermé : backlog toujours 17/22.


<a id="java-steering-family"></a>

## Composition Java steering et recette native isolée — T172 P16

Steering, SteeringGuard et SteeringRecipe résident sous motion/steering.
Le contrat de recette expose données, composition, préparation et fermeture,
sans handle FFM. NativeSteeringRecipe, sous internal/transport/steering, est
l'unique objet propriétaire ; création/inspection/cleanup et destruction restent
natifs. Aucun wrapper supplémentaire, map globale de handles ou nouvel owner
de mouvement. L'implémentation externe du contrat est refusée au raccord
physique avant callbacks/publication, plutôt que convertie en token.

SteeringWire possède les conversions, les diagnostics et leur fabrique de refus
unique. Les vingt-quatre associations issue/constante C et leur ordre sont
comparés à 14db3261c, fallback OTHER conservé. Les anciens corps de conversion
sont identiques après normalisation du nom de codec et des getters immuables
de gardes. Le corps création/inspection/cleanup de recette est aussi conservé.
Les signatures publiques n'exposent pas de pointeur ; l'enum d'issues est pure.
Le protocole de GroundPlanner.Plan n'a aucune modification dans ce lot.

Les gardes possèdent une inspection structurelle sans allocation par getter ;
leurs listes de branches restent immuables et les tailles cached ne peuvent pas
être désynchronisées par mutation. Aucune évaluation de garde/steering copiée
en Java. SteeringPhase conserve son propriétaire physique historique ; seuls
ses terminaux de préparation recevant des données métier deviennent publics.
SteeringTargets a un constructeur public de service sans état. Le diagnostic
ExecutionException est constructible sans accorder une authority. Les méthodes
raw du plan ne sont pas ouvertes. Cibles, modes et phase physique restent à
ranger avec les propriétaires qui les alimentent ; ce lot ne clôt pas leur migration.

Neuf tâches ciblées distinctes passent par OS Windows/Linux x64 :
SteeringComposition direct/paquet (valeurs/axes, validité, ressources, gardes,
extensions, plus cibles directement affectées), SteeringRecipe direct/paquet
(axes, ownership/thread, validité, ressources, composition), RecipePhase direct/
paquet (physique, validité, ownership, ressources, continuation), ProfileSteering
et BindingRuntime direct/paquet. Le nouveau runner Composition réutilise les
assertions du contrat existant ; il n'exécute pas ses campagnes Following,
OrientedFollowing ou formation. Les quatre tâches composition/runtime sont
relancées après unification finale de la fabrique de refus et des contrôles JAR.

La régression de propriétaire vérifie une recette Java étrangère via l'entrée
publique de profil : refus avant tout callback physique. Les régressions
existantes conservent fermeture de la source après préparation, fermeture
refusée en callback, budgets exacts/un crédit de moins et continuation sous le
grant restant. BindingRuntime vérifie présence des nouveaux types et absence
des anciens Steering/Guard/Recipe/Wire racine dans les JAR. Tous les sources
actifs et contrats Java sont compilés, sans alias de compatibilité conservé.

Mesures du banc inchangées : recette linear « rgn.seek », 13 crédits, 8 octets
de clé, 320 octets de payload au pic, 48 octets de contrôle quota, 24 octets de
handle et 272 octets de wire ; ouverture physique Ground, 74 crédits.
Le crédit est une unité définie par RGN, appréciée par l'utilisateur durant ce
lot : consommation logique dans WorkBudget, pas microseconde ou coût CPU
universel. Pour cette recette, le transport et quatre étapes natives fixes
coûtent cinq crédits, plus huit pour copier les huit octets de clé. Les recherches
de registre/allocation ont leur coût CPU propre, hors équivalence temporelle
de ce compteur. Aucun gain de performance n'est affirmé par ce rangement.

Minecraft hors serveur : catégories client, géométrie/états/protocole Paper et
compilation Paper/Fabric passent sur les deux OS, avec JAR courant et dépendances
locales vérifiées ; aucune nouvelle session serveur ni téléchargement.
Arbres/paquets existants réutilisés ; neuf fichiers Java du lot formatés/vérifiés
avec clang-format 22.1.8, tokens préservés. Aucun changement natif, ABI C 4 ou
régénération jextract ; document utilisateur steering préservé et non stagé.

[Décisions sourcées, alternatives et limites](architecture.md#java-family-packages).
Le nom binaire Java change et exige recompilation. internal reste conventionnel
en classpath, sans promesse JPMS. Cinquante-sept fichiers restent à la racine ;
cibles/modes, évitement, navigation et coordination restent ouverts. Les recettes
possédées par profil et la composition conditionnelle durable restent dans T172
après cette priorité d'organisation. Backlog global toujours 17/22.


<a id="java-steering-modes"></a>

## Cibles/modes Java, observation et snapshot — T172 P17

Le service SteeringTargets rejoint motion/steering ; FieldSteering,
QueueSteering, SectionSteering, SideSteering, TrafficSteering, YieldSteering
et Flock sont sous motion/steering/modes. Leurs calculs restent ceux du kernel
C++. TargetWire détient les lectures/rapports/arènes bornées partagés, sans
ouvrir un helper FFM sur la façade de cibles. Le champ observé commun à
FieldSteering/DestinationField est encodé une fois dans SteeringWire.

Observation est désormais movement.Observation, avec les composantes exactes
body/source/version/time/state/owner. MovementWire reprend les deux conversions
et ExecutionWire délègue. Une donnée physique déclarée ne donne aucune authority.
Le flag owner absent reste distinct d'un owner dont la révision vaut zéro ;
la relecture d'un même buffer est qualifiée dans BindingRuntime.

AvoidanceSnapshot et AvoidanceTrace sont sous motion/avoidance. Le snapshot
est une interface, implémentée par l'unique NativeAvoidanceSnapshot interne :
aucun wrapper ou état de durée de vie supplémentaire par consommateur. Les
contrôles thread/close et le build, quotas, copie native et cleanup sont conservés.
Le raccord vérifie le type propriétaire, refuse un objet Java externe avant la
preuve native et ne transforme pas l'identité d'un objet en pointeur.
GroupWire est sous internal/transport/coordination, avec préflights, acteurs,
epochs, rapports et callback de bornes ; il ne possède aucun planHandle.

Comparaisons à 8e3a62cb7 après normalisation des imports/espaces et seules
délégations de frontière : les sept corps de modes et les opérations publiques
de cibles sont conservés ; idem codec de groupe, trace, build/cleanup/thread/
close de snapshot, conversions d'observation et encodage de champ. Le record
Observation conserve noms/ordre/types des champs. Les protocoles physiques
GroundExecution, GroupStart, GroupStop et SteeringPhase sont inchangés.
Aucun source C++, DTO/ABI C 4, calcul natif ou grant modifié.

Dix tâches ciblées distinctes passent par OS Windows/Linux x64 :
- SteeringModes direct/paquet : cinq catégories valeurs, physique Ground/Volume,
  validité, ownership et ressources. Le runner réutilise SteeringPhaseContract
  et FlockBatchContract sans Following/OrientedFollowing/Studio.
- SteeringComposition direct/paquet : axes, validité, ressources, gardes,
  extensions, plus prédictions/cibles/collections/exploration directement touchées.
- GroupJava : starts/stops, trace externe, corps indépendants, arrivées, freinage,
  maintien, reçus exacts, révisions et quotas ; Ground Plan et Volume Session.
  Un snapshot Java étranger est refusé avant entrée native ; les refus de
  thread/fermeture existants et la comparaison raw/shared sont conservés.
- RecipePhase direct/paquet : effets physiques, validité, ownership, ressources,
  continuation sous le grant restant. Les sources peuvent fermer après admission.
- BindingRuntime direct/paquet : chargement/ABI, statuts, valeurs, lifetimes,
  contrôles. Les anciens noms racine et GroundExecution$Observation sont absents
  des JAR, et les nouveaux contrats présents.
- DestinationFieldJava : cinq catégories couvrant recherche Ground/Volume,
  ownership/callback/thread, révisions/erreurs/quotas, admission physique et
  préférences ; le corps d'encodage partagé est conservé.

Mesures comparables Windows/Linux : formation, tailles 1/3/16/128, work=4,
wire=432 et conversion=32 octets ; queue, tailles 2/16/128, work=2 et wire=400.
Flock batch A=128/G=16 : work=1164 contre 3084 en appels séparés, wire=1432
contre 22912 octets, scratchPeak=64 ; ces résultats du banc existant n'établissent
pas un nouveau gain CPU de ce rangement. Preuve start partagée, quatre tentatives :
rawWork=8668/sharedWork=2533, buildWork=2045 ; stop 8380/2284, buildWork=2032.
L'ouverture physique de recette Ground reste 74 crédits. Ne pas interpréter ces
unités logiques comme des microsecondes ou une nouvelle limite temps réel.

Tous les consommateurs main/contrats sont compilés. Les adaptateurs Minecraft
touchés par le déplacement Observation sont recompilés sur les deux OS ; leurs
contrats client et Paper géométrie/états/protocole passent hors serveur.
Aucune nouvelle session serveur, dépendance distante ou copie d'arbre SDK.
Arbres, JAR de bench et paquets existants réutilisés ; dix-neuf fichiers Java
du lot formatés/vérifiés avec clang-format 22.1.8, tokens préservés.
Le document utilisateur steering est préservé et exclu du commit.

[Architecture, alternatives, trois sources indépendantes et limites](architecture.md#java-family-packages).
Les noms binaires Java changent et nécessitent recompilation ; internal reste
conventionnel en classpath. GroupStart/GroupStop et leur metadata historique,
le raccord physique, following, navigation et déclarations restent à organiser.
Le nombre de fichiers racine passe de 57 à 46 ; aucun point global large n'est
clos par ce seul rangement. T172 et le backlog global 17/22 restent ouverts.


<a id="java-plan-execution-owners"></a>

## Propriétaires Java de plan/exécution — T172 P18

Les contrats publics génériques sont navigation.NavigationPlan (plan, rapport,
PlanningException) et navigation/execution.MovementExecution (données et opérations
observées). Les anciens types GroundPlanner.Plan/Report/PlanningException/
HostCallbacks, GroundExecution et ExecutionWire racine sont retirés sans alias.
Les deux objets existants deviennent NativePlan/NativeExecution sous
internal/runtime/navigation ; aucun propriétaire ou wrapper supplémentaire.

MovementExecution ne devient pas Closeable : Plan/Session/Phase conserve sa
fermeture et ses arènes. Les signatures publiques ne contiennent ni MemorySegment,
ni Arena, ni enter/leave/planHandle. Les raccords vérifient les owners natifs ;
un faux successeur régional ne modifie pas l'autorité courante.

PlanAccess centralise les scopes inter-familles : borrow reprend enter/leave et
reset de faute ; read vérifie thread/lifetime sans entrer en exécution ni effacer
la faute. La réparation ferme le snapshot staging avant de quitter le scope,
comme avant. Read n'épingle pas le propriétaire ; ses opérations sont refusées
après sa fermeture. Propose/acknowledge/interruption gardent leurs accès directs
privés à NativePlan, sans Borrow par appel. Les scopes inter-familles ajoutent un
objet Java temporaire O(1) : taille JVM et coût CPU non mesurés, hors octets wire
et crédits natifs. Aucun gain de performance revendiqué.

HostCallbacks conserve l'unique faute et les mêmes adapters/arènes ;
NativePlan.open conserve transfert, cleanup et retainNoPath. PlanWire reçoit le
rapport commun. Les six enums publics sont purs ; ExecutionWire conserve leurs
38 codes C explicites et leur ordre. L'ordinal indexe le tableau Java, jamais le
protocole C. Décodage O(S), stockage retenu O(S) pour S valeurs fermées, sans
objet par décodage. FollowingWire possède guide/conversions/admission et réutilise
le scope déjà entré de Plan/Session, sans second borrow réentrant. Les contrats
PathFollowing et PhaseCoordination sont rangés sous motion/following et
coordination ; le permis partagé avec PermitProtection est encodé une seule fois.

Comparaison à e74dd6f6c après normalisation des noms/délégations : les champs et
corps d'opérations NativePlan, dont installation unique et arènes, sont conservés.
Même constat pour buffers/opérations NativeExecution (avec type de successeur
vérifié), adapters/faute/work HostCallbacks, rapports de plan, réglages/
permissions/politiques following et permis. Les scopes des consommateurs sont
refactorés et testés, pas présumés identiques par seule comparaison de texte.
Aucun source C++, DTO/ABI C 4, calcul natif, réglage ou budget modifié.

21 tâches Java ciblées distinctes passent par OS Windows/Linux x64 : OwnerAccess
direct/paquet, FollowingOwners direct/paquet, GroundJava, parités Java/C Ground/
Volume/Mixed, GroundSession, RegionalRoute, Group, RecipePhase direct/paquet,
SteeringModes direct/paquet, BindingRuntime direct/paquet, NaturalCubic,
SectionRequest, MovementRequest et ProfileSteering. Scope exact dans
tools/test/DEVELOPMENT.md ; plus large que P17 parce que le propriétaire commun
et tous ces consommateurs sont directement concernés. Aucune campagne C++/Studio
ou reconstruction SDK complète.

Cinq catégories OwnerAccess : valeurs/contrats, lifetime/thread, réentrance,
erreurs/travail et transfert. Scope expiré, close depuis un autre thread, faute
conservée par read puis remise à zéro à l'entrée suivante, restauration après
exception, travail non dépensé/renouvelé, admission unique, owners étrangers et
fermeture invalide du point de vue d'exécution sont vérifiés. Les deux tâches
OwnerAccess sont relancées après les dernières assertions de read/failure/
lifetime, sans refaire les 21. Les anciens noms sont absents des JAR.

FollowingOwners réutilise les parcours existants : révisions/recovery/arrêt
Ground/Volume, orientation/forecast/sweep, évitement partagé, permis fondés sur
reçus, révocation/freinage/release. Les sessions couvrent LPA*/D* Lite/D*,
révisions, snapshots et reçus ; les régions couvrent transferts roulants,
renouvellements, stops et départ vers le but original. Les parités C/Java
conservent les sorties des probes existants. Modes/groupes/profils/smoothing/
permissions sont qualifiés dans leur scope direct.

Mesures de banc conservées : fixture owner Ground READY, work=236352, une
phase, coût=2/durée=2 ; ouverture de recette Ground 74 crédits ; formation
4 crédits/wire=432, queue wire=400 ; flock A=128/G=16 work=1164/wire=1432.
Ces unités logiques ne mesurent pas le temps CPU de la réorganisation Java.

Minecraft : consommateurs recompilés avec le JAR courant sur les deux OS ;
contrats client/Paper géométrie/états/protocole hors serveur passent. Arbres,
paquets et JAR existants réutilisés, sans téléchargement ou nouvelle session.
17 fichiers Java substantiellement modifiés formatés/vérifiés avec 22.1.8,
tokens préservés. Document utilisateur steering préservé et exclu des commits.

[Décisions sourcées, alternatives et limites](architecture.md#java-family-packages).
Les noms binaires Java changent et exigent recompilation ; internal reste
conventionnel en classpath, sans garantie JPMS. 42 fichiers restent dans rgn.
Déclarations de mouvement, façades physiques SteeringPhase/OrientedFollowing,
providers/profils et coordination attendent leur migration. T172 reste ouverte,
dont recettes possédées par profil et conditions durables. Backlog 17/22 inchangé.


<a id="java-movement-declarations"></a>

## Déclarations Java communes de mouvement — T172 P19

CubicMovement, MovementMetric, EndpointSupport, SampledMovement et
SampledMovementStep appartiennent à movement, indépendamment de Ground.
Les cinq anciens types imbriqués sont supprimés, sans alias. VolumeRequest.Move
conserve sa limite de contrôle et contient la déclaration commune.

MovementWire reprend trois écritures natives ; GroundWire délègue pour ses
consommateurs de domaine. Audit de source : composantes/ordre/types des trois
records, validation du plafond de trace, trois corps d'encodage et cinq
associations d'enums identiques. Les corps des 43 autres consommateurs ne
changent que par les cinq migrations de types/imports, comparés lexicalement.
Le sampled reste emprunté pendant prepare et copié par le natif ; balayage
entier par tick, absence/identité et unités conservés. Aucun nouveau DTO
universel, propriétaire, copie de liste ou algorithme Java.

Les douze tâches ciblées distinctes passent sur Windows et Linux x64 :
BindingRuntime direct/paquet, Ground, parités C/Java Ground/Volume/Mixed,
SteeringRecipePhase direct/paquet, SteeringModes direct/paquet,
MovementRequest et SectionRequest. Les cinq catégories couvrent valeurs,
physique, refus/ressources, ownership/lifetimes, composition/continuation.
Tous les contrats Java compilent. Les nouveaux noms sont présents dans le
JAR et les cinq anciens noms imbriqués sont absents, en direct et paquet.

Les parcours existants réutilisent cubic et sampled : jonctions observées,
refus sur collision/couverture, trace copiée, source fermée après préparation,
quotas exacts, interruption et continuation sous la même autorité. Le banc
Ground reste READY à 236352 crédits, coût/durée 2/2 ; l'ouverture physique
de recette reste à 74 crédits. Les probes de parité C/Java conservent leurs
résultats. Aucun gain de temps CPU ou de mémoire JVM n'est revendiqué.

Les consommateurs Minecraft sont recompilés avec le produit courant sur les
deux OS : contrats client/Paper hors serveur et compilation des adaptateurs
Paper/Fabric passent, sans connexion au serveur ni qualification nouvelle en jeu.
Le terrain conserve 545243 crédits pour ses deux phases et les refus attendus.

Neuf fichiers Java substantiels formatés/vérifiés avec 22.1.8, tokens préservés.
C++ et ABI 4 inchangés ; arbres, probes, paquets et dépendances existants
réutilisés. Le document utilisateur steering demeure intact et hors commit.
[Architecture, trois sources indépendantes, alternatives et limites](architecture.md#java-family-packages).

Les noms binaires Java changent et imposent recompilation. Ce lot ne termine
pas le rangement : 42 fichiers restent dans rgn, dont les façades physiques,
les providers/profils et la coordination. T172, ses chaînes/profils durables
et les cinq obligations globales restent ouverts ; remaining reste à 17/22.


<a id="java-physical-motion-contracts"></a>

## Contrats Java de phase physique et following — T172 P20

SteeringPhase expose les valeurs/callbacks et opérations sous motion/steering ;
NativeSteeringPhase déplace l'objet propriétaire existant sous internal/transport.
L'ouverture typée délègue, le raccord raw de profil reste interne. Le même
plan/exécution possède la phase et ses grants : aucun wrapper/owner ou budget
supplémentaire. Trajectory expose uniquement sample/bounds ; NativeTrajectory
conserve token, thread, buffers et expiration dans finally.

OrientedFollowing range ses valeurs/callbacks sous motion/following ;
OrientedFollowingWire réutilise le validator physique commun. NavigationOptions
est une valeur sous navigation et son codec reste interne. Conversions de
géométrie/mouvements communes, sans dépendance GroundWire dans la phase.

Audit de source : état et opérations complets de l'owner conservés, y compris
préparation/profils, erreur, grants restants, continuation, publication et
fermeture. Les deux requêtes de trajectoire, buffers, thread/token/expiration,
records et règles de validation sont inchangés. Les conversions/adapters
oriented/common options et les corps de 26 consommateurs sont conservés sous
les déplacements de types et dispatch. Les anciens délégués GroundWire
appelaient déjà GeometryWire/MovementWire ; aucun nouveau calcul.

Seize tâches Java ciblées distinctes passent Windows et Linux x64 :
BindingRuntime, SteeringRecipePhase, SteeringModes, FollowingOwners et
ProfileSteering en direct/paquet, trois parités C/Java Ground/Volume/Mixed,
GroundSession, MovementRequest et SectionRequest. Tous les contrats Java
compilent. Cinq catégories : valeurs/API, effets/refus physiques, ressources,
ownership/thread/callbacks, continuation/profils/session.

Les assertions renforcées vérifient les contrats phase/trajectoire sous forme
d'interfaces et l'absence de retour/paramètre FFM dans leurs valeurs/callbacks
imbriqués et les options/following. Le callback valide sur son thread après le
refus de sample ET bounds sur un autre thread ; les deux requêtes sont refusées
après expiration. Les fixtures existantes continuent à vérifier les jonctions,
collision/couverture, quotas exacts, reçus, révocation et arrêt observé.
Les snapshots/live de following conservent leurs durées de vie distinctes.

Les parités conservent les sorties des probes C ; l'ouverture physique de recette
reste à 74 crédits. Modes et flock conservent leurs mesures : formation 4
crédits/wire=432, flock A=128/G=16 work=1164/wire=1432, queue wire=400.
Ces unités logiques ne mesurent pas le coût CPU/JVM de la réorganisation.

Inspection des deux JAR : aucune des trois anciennes classes racine ou classes
imbriquées correspondantes ; nouveaux contrats présents en direct/paquet.
Huit fichiers Java substantiels formatés/vérifiés avec 22.1.8, tokens préservés.
Arbres, probes et paquets existants réutilisés ; C++ et ABI 4 inchangés.
Aucun adaptateur platform-test ne consomme les trois types déplacés : sources
inchangées, pas de campagne Minecraft/C++/Studio pour ce lot. Document utilisateur
steering conservé et exclu du commit.

[Décisions, trois sources indépendantes, alternatives et limites](architecture.md#java-family-packages).
Les noms binaires changent et exigent recompilation ; internal reste conventionnel
en classpath. 39 fichiers restent directement sous rgn : providers/profils,
demandes, régions, coordination et codecs historiques attendent leur migration.
T172 reste ouverte : recettes durables possédées par profil et chaînage général
ne sont pas terminés par ce rangement. Backlog global 17/22 inchangé.


<a id="java-coordination-proof-contracts"></a>

## Coordination et preuves communes Java — T172 P21

GroupStart/GroupStop sont sous coordination : Member et vérifications typées,
transport groupé dans GroupWire. PermitProtection est un contrat avec State/
Report purs ; NativePermitProtection déplace l'enregistrement existant, ses
six buffers, handle/arène et thread. Les quatre états C sont décodés
explicitement sans ordinal transmis ou tableau alloué à chaque lecture.

L'audit des consommateurs corrige aussi la propriété des données partagées :
Actor/Metadata (ancien Snapshot)/Separation appartiennent à AvoidanceSnapshot ;
SeparationProof possède les epochs/limites/résultats et la requête de bornes.
SeparationWire possède les conversions/préflights/callbacks communs et le
transport d'AvoidanceTrace. Évitement public/adaptation n'importent plus
coordination ; GroupWire consomme ce socle. Les anciens types/classes racine
et leurs classes imbriquées sont retirés, sans alias. Les groupes ne gardent
que leur Member, pas les records empruntés par l'évitement.

Audit normalisé : opérations complètes des preuves start/stop, trace indépendante,
préflights, quotas, conversions/erreurs/callbacks, contrôle des owners et cleanup
conservés. Corps de l'owner snapshot et de l'owner protection, données/champs/
ordre/unités/validations et quatre associations d'état C conservés. Huit
autres corps de consommateurs ne changent que par les types/imports communs ;
GroupContract ajoute uniquement l'entrée de vérification de paquet.

Huit tâches distinctes passent Windows/Linux x64 : BindingRuntime, Group,
Coordination, FollowingOwners en direct/paquet. Le nouveau runner figure dans
la liste explicite bindingContract et la vérification Gradle. Cinq catégories :
valeurs/API, physique/refus, ownership/thread, ressources/erreurs et
composition/reçus. Aucun paramètre/retour FFM dans les contrats publics et
leurs valeurs/callbacks imbriqués ; les anciennes familles sont absentes des
deux JAR, y compris les classes imbriquées. Les classes de groupe n'abritent
plus de copie des métadonnées communes.

Coordination réutilise les anneaux à trois corps Ground/Volume de FormationGroup.
La protection est refusée pour identité/cap invalide et manque de mémoire ;
lecture/close depuis un thread tiers sont refusés sans changer le rapport ;
close est idempotent au repos et la lecture après close est rejetée.
FollowingOwners conserve les cas d'offre/engagement/révocation, close refusé
en présence d'effets, perte de preuve et freinage confirmé par reçus.

Les groupes couvrent arrivées/croisements, maintien, freinage, révisions,
voisin indépendant et trace hôte, raw/shared, Ground et Ground Plan/Volume Session.
Mesures conservées sur quatre tentatives : start rawWork=8668/sharedWork=2533,
stop rawWork=8380/sharedWork=2284 ; résidence du snapshot=19368 octets,
scratch start=216/stop=1256. Anneaux Ground/Volume : quatre phases,
gap=2.593003, lookupWork=48, wire=5184/conversion=384/pic=32 octets.
Ces crédits et octets de banc ne prouvent pas un gain CPU ou mémoire JVM.

Les deux adaptateurs Minecraft groupés migrent leurs imports. Contrats
client/Paper hors serveur et compilation Paper/Fabric passent sur les deux OS
avec le JAR courant ; pas de session de jeu ou nouvelle qualification serveur.
Douze fichiers Java substantiels formatés/vérifiés avec 22.1.8, tokens conservés.
Arbres/probes/paquets/dépendances existants réutilisés, C++ et ABI 4 inchangés.
Document utilisateur steering préservé et exclu des commits.

[Décisions, trois sources indépendantes, alternatives et limites](architecture.md#java-family-packages).
Recompilation Java requise ; internal demeure conventionnel en classpath.
36 fichiers restent sous rgn ; demandes/profils/providers et régions attendent
leur migration, puis les recettes durables et sous-chaînes de T172.
Le backlog global reste à 17/22 ; aucune obligation large close par ce rangement.


<a id="java-request-family-packages"></a>

## Demandes Java et choix de recherche communs — T172 P22

NavigationRequest/NavigationSections/MovementRequest sont sous
navigation/configuration : contrats et rapports composites de résolution,
distincts des primitives physiques movement. Copies immuables, absence/zéro,
provenance, validations, permissions et quotas conservés. Les quatre codecs/
rapports vont sous internal/transport/configuration ; budgets d'inspection et
helpers restent privés, conversions communes dans GeometryWire. Résolution
et calculs restent natifs.

SearchStrategy/IncrementalStrategy sous navigation/search remplacent les deux
enums imbriqués de GroundRequest/NavigationSession. SearchWire détient les
cinq codes C ; Issue/Section des demandes sont purs et leurs codecs détiennent
13 diagnostics et 11 bits explicites. Ces choix fermés appartiennent au format
C actuel ; l'enregistrement d'une stratégie utilisateur du registre C++ reste
un écart explicite de l'audit, pas une capacité gagnée par ces enums.

Audit normalisé : corps complets des trois contrats/constructeurs/copies/
builders et quatre codecs/rapports/budgets conservés sous les migrations.
Les 29 associations déplacées sont identiques aux constantes C antérieures.
41 autres corps consommateurs ne changent que de types/imports/dispatch,
avec retrait des anciens enums ; aucun algorithme, owner ou grant ajouté.

Quatorze tâches ciblées distinctes passent Windows/Linux x64 :
BindingRuntime, ProfileRequest, MovementRequest et SectionRequest en direct/
paquet ; Ground, trois parités C/Java Ground/Volume/Mixed, GroundSession et
RegionalRoute. Tous les contrats Java compilent. Cinq catégories : valeurs/
API, permissions/refus, ownership/version/copie, quotas/diagnostics et
réalisation/composition/réparation. Les requêtes conservent leurs snapshots
possédés et rapports après fermeture, refusent les capacités non accordées et
les objectifs/générations invalides ; les sections conservent leur physique
dans les trois domaines. Les sessions exercent LPA*/D* Lite/D* et les régions
les transferts/arrêts/départs vers le but d'origine.

Les signatures des contrats et valeurs/callbacks imbriqués ne contiennent pas
de retour/paramètre FFM. Les sept anciennes racines et classes imbriquées
correspondantes, ainsi que les deux anciennes enums Strategy, sont absentes
des deux JAR. Les nouveaux contrats/configuration/recherche sont présents en
direct et paquet, sans alias. Les parités conservent les sorties des probes.

Les adaptateurs Minecraft migrent leurs imports de stratégies. Contrats
client/Paper hors serveur et compilation Paper/Fabric sont qualifiés sur les
deux OS avec les produits courants ; aucune nouvelle qualification en jeu.
Le terrain conserve ses deux phases à 545243 crédits et les refus attendus.
Dix-neuf fichiers Java substantiels formatés/vérifiés avec 22.1.8, tokens
conservés. Arbres/probes/paquets existants réutilisés, C++ et ABI 4 inchangés.
Document utilisateur steering préservé et exclu des commits.

[Décisions, trois sources indépendantes, alternatives et limites](architecture.md#java-family-packages).
Noms binaires changés, recompilation requise ; internal conventionnel en
classpath. 29 fichiers restent directement sous rgn ; propriétaires de
profil, providers/domaines et régions attendent leur migration avant les
recettes durables et sous-chaînes de T172. Backlog global 17/22 inchangé.


<a id="java-profile-owner-contract"></a>

## Contrat et propriétaire Java de profil — T172 P23

NavigationProfile et Builder sont des interfaces sous navigation/profile,
avec les six records existants. NativeNavigationProfile conserve l'owner et
son builder privé sous internal/runtime/profile, sans objet de façade natif
supplémentaire. Le profil/résolution et ses rapports sont séparés des
ouvertures typées dans les planners Ground/Volume/Mixed. Les descripteurs
communs sont internes à profile ; le descripteur Volume est dans VolumeWire.

ProfileAccess.Borrow pinne le profil pendant encodage/ouverture/résolution/
callback, interdit fermeture et seconde opération, puis expire. La garde
restaure l'accès après exception ; un thread tiers ne la relâche pas.
La préparation steering conserve un résultat refusé REENTRANT avec phase/
préférence absentes et travail zéro avant appel natif ; requête et close
conservent leur PlanningException. Les métadonnées possédées restent
consultables après close, comme avant. Les pointeurs n'entrent pas dans les
contrats publics ou le builder.

Vingt tâches ciblées distinctes passent sur Windows/Linux x64 :
BindingRuntime, ProfileOwner, ProfileRequest, MovementRequest, SectionRequest,
ProfileSteering, SteeringRecipePhase, FollowingOwners en direct/paquet,
trois parités C/Java Ground/Volume/Mixed et GroundSession.
Les huit tâches runtime/requêtes déjà réussies ne sont pas relancées après
la correction du refus structuré de phase ; owner et phases sont revérifiés
en direct/paquet. Tous les consommateurs Java compilent.

Cinq catégories : valeurs/API-builder, thread/lifetime/propriété,
réentrance/exceptions, quotas/diagnostics et physique/transfert/réparation.
Le nouveau ProfileOwner partage les fixtures existantes. Il vérifie :
scope expiré, lecture/close depuis un autre thread refusés sans relâcher
le scope, close/résolution/nouvel emprunt réentrants refusés à travail zéro,
exception qui restaure l'accès et métadonnées lisibles après close.
Un profil externe est refusé avant callbacks/FFM par les trois terminaux
de domaine. Une collection hôte essaie de fermer/réutiliser le profil pendant
la préparation Java : refus, propagation de sa propre exception et
réutilisation du profil ensuite. Un vrai validator natif exerce le même pin.

Les tests existants conservent fermeture parent/enfant et profil/plan,
rapports possédés, permissions/version/quotas, phases et continuation,
following orienté, snapshots/live distincts, reçus, freinage et réparations
LPA*/D* Lite/D*. Les parités gardent les sorties des probes C existants.
Le plan du nouveau fixture est READY, une phase, coût/durée 2/2,
work=236351 ; l'ouverture physique de recette reste à 74 crédits.
Ces crédits ne mesurent pas l'objet de scope Java ou son coût CPU.

Audit normalisé : six records, état/constructeurs/builder, résolution/cleanup,
rapports/budgets, opérations complètes d'ouverture Ground/Volume et quatre
descripteurs conservés sous les scopes/raccords. Dix-neuf autres corps de
consommateurs conservés sous les imports/types ; seule la visibilité de la
limite du fixture steering change pour son partage. Onze terminaux pinés.
Anciennes racines NavigationProfile/NavigationProfileWire et leurs classes
imbriquées absentes des deux JAR ; nouveaux contrat/builder présents, sans
alias. Signatures publiques et types imbriqués sans FFM.

Dix fichiers Java substantiels formatés/vérifiés avec 22.1.8, tokens conservés.
Arbres/probes/paquets existants réutilisés, C++ et ABI 4 inchangés.
Inspection des usages : aucun adaptateur platform-test ne consomme ce profil ;
sources inchangées, aucune campagne Minecraft/C++/Studio pour ce lot.
Document steering utilisateur préservé et exclu du commit.

[Architecture, alternatives, trois sources indépendantes et limites](architecture.md#java-family-packages).
Un scope ajoute un objet Java O(1) temporaire, un flag de pin dans l'owner et
aucune map ; aucun gain CPU/JVM annoncé. Recompilation Java requise, internal
conventionnel en classpath. 27 fichiers restent dans rgn : providers/sessions/
données de domaine, régions et codecs historiques attendent leur migration.
T172 reste ouverte, dont recettes durables et sous-chaînes ; backlog 17/22.

<a id="java-preparation-family"></a>

## Déclarations et encodage de préparation communs — T172 P24

Contexte : les profils communs, Volume et les essais de vol utilisaient encore
les Settings/Limits de GroundSequenceRequest. Ces données décrivent la
préparation physique commune, pas un mesh. Elles sont maintenant dans
rgn.movement.preparation : MovementSequenceRequest/Phase,
PreparationSettings et PreparationLimits. Le graphe fini hôte et ses
Node/Edge/Limits sont sous rgn.navigation.search.SampledSearchRequest.

Le transport quitte GroundWire/GroundPlanner : PreparationWire possède
descripteur/phase et programmes échantillonnés ; SampledSearchWire possède
graphe/descripteur de recherche, avec préparation commune ; MovementWire
possède tableau des cubiques et contrôle de cardinalité. Aucun nouveau
calcul Java, owner ou chemin natif. Les terminaux prepare/open et GroundHost
restent provisoirement dans leurs providers, à migrer ensuite. Les noms C
historiques et ABI 4 sont conservés ; recompilation Java requise.

Qualification Windows x64 et Linux x64 : **14 tâches distinctes par OS** :

- BindingRuntimeJava/Package ;
- GroundJava, GroundParityJava ;
- VolumeJava, VolumeParityJava, MixedParityJava, GroundSessionJava ;
- ProfileRequestJava/Package, ProfileSteeringJava/Package ;
- RegionalRouteJava, DimensionJava.

Chaque tâche porte le préfixe :rgn-java-bindings:test. Exclusions des deux
buildNative et generateFfm, mode offline/no-daemon, cache Linux existant
build/gradle/root/cache ; arbres et probes C réutilisés. Cinq catégories :
API/valeurs sans FFM, réalisation physique/graphe/2D-3D, ownership/copie/thread,
quotas/refus et composition/profils/réparations. GroundJava exerce les
séquences déclarées/cubiques/échantillonnées, la copie des listes et le détour
de graphe. VolumeJava garde les trois réparations, jonctions/reçus et arrêts.
Parités C/Java Ground/Volume/Mixed, profils direct/paquet, route régionale et
niveaux superposés/rampes conservent leurs critères.

Audit normalisé avant/après : quatre contrats/records et leur validation,
surcharge de séquence, trois descripteurs, phase, tableau cubique, compteur
des pas, copie des programmes, contrôle de cardinalité et écriture du graphe
préservés. GroundPlanner complet conserve ses terminaux et appels C ;
GroundWire restant et MovementWire antérieur aussi. Vingt-huit autres corps
consommateurs ne changent que d'imports/types ou appel de cardinalité partagé.
Le diagnostic négatif et l'emprunt des listes sont identiques, sans nouvelle
copie Java ou validation opportuniste.

BindingRuntime vérifie les quatre nouvelles valeurs/records imbriqués sans
FFM et les anciens noms absents. L'inspection des deux JAR confirme les quatre
contrats et les deux codecs, sans anciennes classes GroundSequenceRequest,
SampledSearchRequest ni aucune de leurs classes imbriquées à la racine.
Dix fichiers substantiels formatés avec clang-format 22.1.8 en mode Java ;
tokens conservés et résultat idempotent. Aucun C++ ni générateur/ABI modifié.

Les adaptateurs Minecraft modifiés compilent et passent hors serveur sur
Windows/Linux avec le package correspondant réutilisé :

    python -B platform-test/minecraft/run.py --jdk <jdk-25> --check-client-input --check-contract --build-player-adapters

Les critères existants gardent plafond selon hitbox, balayages, support et
contacts, mouvements hôtes multiples, vol Creative échantillonné, perte
d'observation, entrée/reçus, refus de collision/couverture/quotas et arrêt.
Aucun lancement Paper, campagne Studio ou reconstruction native.
Document steering utilisateur préservé et exclu du commit.

[Architecture, alternatives, trois sources indépendantes et limites](architecture.md#java-family-packages).
Pas de gain CPU/RSS annoncé : les complexités et allocations des transports
existants restent les mêmes. 25 fichiers directement sous rgn ; providers,
sessions, données de domaine, régions et chaînage durable restent ouverts.
T172 et les cinq obligations globales restent ouvertes ; compteur 17/22.

<a id="java-host-validation-contracts"></a>

## Validation physique commune et hosts de domaine — T172 P25

GroundHost réunissait sampling et validation, dont dépendaient aussi Volume,
profils/sessions/régions. MovementValidator sous movement porte maintenant
la validation de phase et son record Validation. AnchorValidator porte la
validation exacte d'état. Les hosts sous navigation/ground et navigation/volume
étendent ce contrat et conservent leurs seules requêtes de domaine ; aucun
nouveau moteur physique ou owner natif. Region est une donnée publique pure.

HostCallbacks conserve l'unique collecteur de faute et les upcalls physiques.
GroundHostWire et VolumeHostWire possèdent adaptation de domaine/assemblage.
Les cinq associations C de Region sont explicites et identiques aux anciennes
valeurs, sans dépendance de l'enum publique à FFM/ordinal. Les noms C et ABI 4
sont conservés. prepare d'une séquence exige seulement MovementValidator :
l'entrée C vérifie validate et ne demande pas de sampler. Les terminaux sont
encore dans GroundPlanner, à ranger ensuite ; pas d'alias public de l'ancien host.

**16 tâches distinctes par OS passent sur Windows/Linux x64** :

- BindingRuntimeJava/Package ;
- GroundJava, VolumeJava, MixedJava, GroundSessionJava ;
- RegionalRouteJava, DestinationFieldJava, GroupJava ;
- ProfileOwnerJava/Package, ProfileSteeringJava/Package ;
- GroundParityJava, VolumeParityJava, MixedParityJava.

Chaque nom porte le préfixe :rgn-java-bindings:test. Mode offline/no-daemon,
exclusions des deux buildNative et generateFfm, cache Linux existant
build/gradle/root/cache. Arbres, probes C, JAR et paquets existants réutilisés.

Cinq catégories : valeurs/contrats avant load, effets/refus/callbacks,
ownership/thread/réentrance, quotas/diagnostics et composition/réparations/
régions. BindingRuntime vérifie le sous-typage des deux hosts vers le même rôle,
Region et résultats utilisables avant tout load natif, contrats imbriqués sans
FFM, anciens noms/classes imbriquées absents. GroundExecution passe un simple
method reference validate au parcours de séquence déclarée, puis garde ses
jonctions et effets observés. Les tests existants conservent collisions,
données absentes, quotas, exceptions de callback et causes, copies, fermeture,
pin de profil, reçu en attente, groupes/champs et réparations des trois stratégies.
Les parités C/Java Ground/Volume/Mixed gardent leurs critères inchangés.

Audit normalisé : contrats de phase/résultat/ancre, Sampler/Sample et
Classifier/Classification conservés ; collecteur commun, conversion d'erreur,
crédits, upcalls et assemblages/arènes identiques après extraction. La session
garde sampler en call, validator snapshot en snapshot et live en lifetime.
Les cinq codes de classification sont comparés à l'ancien enum. VolumePlanner
reste identique après retrait du codec ; 44 autres corps consommateurs
conservent leurs opérations/valeurs, avec nouveaux imports/raccords et la
seule method reference de preuve dans le fixture de séquence.

Deux JAR inspectés : nouveaux hosts, validateurs/résultat et codecs présents ;
aucun ancien GroundHost/VolumeHost ni aucune de leurs classes imbriquées sous
rgn. Onze fichiers substantiels formatés avec clang-format 22.1.8 en mode Java,
tokens conservés et format idempotent. Tous les consommateurs Java compilent.

Minecraft hors serveur passe sur les deux OS, adaptateurs compilés :

    python -B platform-test/minecraft/run.py --jdk <jdk-25> --check-client-input --check-contract --build-player-adapters

Ses critères existants gardent capture, hitboxes/plafond, balayages, supports,
collision/couverture/quotas, phases et vol hôtes, commandes/reçus/observation/
freinage et arrêt. Aucun serveur Paper, campagne Studio ou reconstruction
native. Aucun C++/ABI modifié ; document steering utilisateur préservé et
exclu du commit.

[Architecture, alternatives, trois sources indépendantes et limites](architecture.md#java-family-packages).
Adaptation O(1) hors calcul hôte et buffers fixes existants ; pas de gain
CPU/RSS annoncé. Recompilation Java requise ; internal conventionnel en
classpath sans JPMS. 23 fichiers restent directement sous rgn : providers,
sessions, données de domaine, régions et chaînage durable restent ouverts.
T172 reste ouverte ; aucun point global supplémentaire clos (17/22).

<a id="java-provider-inputs"></a>

## Entrées des providers et préparation commune — T172 P26

Les trois requêtes sont sous navigation/ground, volume et mixed.
GroundRequest possède aussi Attempt/AttemptLimits, valeurs de tentative
auparavant sous GroundProfileHandle ; leur factory from reste la même
conversion, publique dans le nouveau record, utilisée par l'owner et les
fixtures. NamedMove/SetupLimits restent au profil Ground spécialisé encore
consommé. Les copies/emprunts/validations des records ne changent pas.

GroundWire/GroundProfileWire sont internes à transport/ground, VolumeWire à
transport/volume. Douze forwards de valeurs sont retirés ; les consommateurs
emploient directement GeometryWire/MovementWire/PlanWire. Up est pur et ses
six associations C explicites appartiennent au codec Ground.
MovementPreparation est un contrat sans FFM ; load(Path) utilise le chargeur
commun et son unique implémentation stateless NativeMovementPreparation.
Les deux terminaux et leur helper sont réellement transférés depuis
GroundPlanner et supprimés de celui-ci, sans wrapper/ancien chemin conservé.
Les plans et callbacks gardent leur propriétaire natif et leurs ressources.

**Dix-sept tâches distinctes par OS passent Windows/Linux x64** :

- BindingRuntimeJava/Package ;
- GroundJava, VolumeJava, MixedJava, DimensionJava, GroundSessionJava ;
- RegionalRouteJava, DestinationFieldJava, GroupJava ;
- ProfileRequestJava/Package, ProfileOwnerJava/Package ;
- GroundParityJava, VolumeParityJava, MixedParityJava.

Chaque nom porte le préfixe :rgn-java-bindings:test. Mode offline/no-daemon,
exclusions des deux buildNative et generateFfm, cache Linux existant
build/gradle/root/cache. Arbres, probes, JAR et paquets existants réutilisés.

Cinq catégories : valeurs/API avant load, physique/graphe/frames, propriété/
copies/thread, quotas/erreurs et composition/réparation/régions. Runtime
vérifie les axes avant load, les contrats publics sans FFM et l'absence des
terminaux communs dans GroundPlanner. Les fixtures de séquence, graphe fini
et groupes passent par MovementPreparation. La recherche mesh reste au
planner Ground ; plafonds/frames, contacts, trajectoires discrètes/cubiques,
refus, reçus/jonctions/arrêts, parent/enfant, profil pin, régions/champs et
réparations des trois stratégies gardent leurs critères. Parités C/Java
Ground/Volume/Mixed conservées.

Audit normalisé : trois requêtes complètes, records Attempt/AttemptLimits et
factory, quatre corps transférés (deux terminaux, helper et contrat privé),
trois codecs et six codes Up conservés. GroundPlanner et GroundProfileHandle
restants gardent leurs opérations après retrait des éléments transférés ;
46 autres corps consommateurs changent seulement d'imports/types/raccords/
chargement de service. Aucun calcul physique ni quota modifié.

Les deux JAR contiennent les nouvelles familles et l'implémentation :
anciens GroundRequest/VolumeRequest/MixedRequest, codecs racine, leurs classes
imbriquées et deux anciens records de GroundProfileHandle sont absents.
Seize fichiers substantiels du module formatés avec clang-format 22.1.8,
tokens conservés/idempotence vérifiée ; intégrations non formatées.
Tous les consommateurs Java compilent. Guides des séquences déclarées et
échantillonnées et du graphe fini mis à jour vers le terminal actuel.

Minecraft hors serveur et compilation des adaptateurs passent sur les deux OS :

    python -B platform-test/minecraft/run.py --jdk <jdk-25> --check-client-input --check-contract --build-player-adapters

Bancs existants avec capture, plafond/hitbox, balayages, contacts/supports,
phases hôtes, vol Creative échantillonné, collision/couverture/quota et
observation/commandes/arrêt. Aucun lancement Paper, campagne Studio ou rebuild
natif ; C++/ABI 4 inchangés. Document steering utilisateur préservé et exclu
du commit.

[Architecture, alternatives, trois sources indépendantes et limites](architecture.md#java-family-packages).
Une implémentation stateless par load et mêmes parcours/copies bornés ;
aucun gain CPU/RSS annoncé. Recompilation Java requise, internal conventionnel
en classpath sans JPMS. 17 fichiers restent sous rgn : contrats/owners de
sessions, providers, MixedProfileWire, régions/champ et composition durable
restent ouverts. T172 continue ; aucun point global supplémentaire clos (17/22).

<a id="java-session-ownership"></a>

## Contrats publics et propriétaires de session — T172 P27

NavigationSession est sous navigation/session : contrat public, 25 signatures
et onze valeurs communes. Change/Report/Disposition/Repair/Admission ne sont
plus possédés par Ground. GroundSession et MixedSession sont dans leur famille,
avec Input ou Crossing/Ports. Les constructeurs/factories raw et opérations
réelles sont dans NativeNavigationSession/NativeGroundSession/NativeMixedSession
sous internal/runtime/session. SessionWire est sous internal/transport/session.
Aucune façade objet/autorité supplémentaire, ancien chemin ou alias conservé.

**Dix-huit tâches distinctes par OS passent Windows/Linux x64** :

- BindingRuntimeJava/Package ;
- GroundSessionJava, VolumeJava, MixedJava, GroupJava, RegionalRouteJava ;
- GroundParityJava, VolumeParityJava, MixedParityJava ;
- FollowingOwnersJava/Package ;
- ProfileOwnerJava/Package, ProfileRequestJava/Package, SectionRequestJava/Package.

Chaque nom porte le préfixe :rgn-java-bindings:test. Mode offline/no-daemon,
exclusions des deux buildNative et generateFfm, cache Linux existant
build/gradle/root/cache. Arbres, probes C, JAR et paquets existants réutilisés.

Cinq catégories : valeurs/contrats avant load, thread/propriété/fermeture,
snapshot/callback/exception, quotas/diagnostics et physique/composition/
réparation. Runtime vérifie les interfaces communes/spécialisées, données de
réparation avant load, API publique/records sans FFM, décodage explicite et
refus des codes inconnus. Les fixtures gardent scopes réels, snapshot non
remplacé sur refus, ancien scope fermé seulement après adoption, owner thread,
exécution/reçu en attente, réparation/continuation, following orienté,
parent/enfant, permissions/provenance et parités des trois domaines.

Le test de scope lit le même champ privé snapshot sur NativeNavigationSession,
le vrai owner. Aucun hook public ou critère assoupli. Source/graph/request,
snapshot/live worlds, budgets d'entrée et de scratch, copie de chemin et
identités de l'autorité restent ceux des fixtures existants.
Les corps de classe complets ont aussi été comparés, au-delà des seuls
terminaux : état/constructeur/factories, 25 méthodes et helpers, staging,
commit/refus, cleanup et close sont conservés. Les deux propriétaires dérivés
et leur état le sont aussi ; les ports immuables gardent leur lecture après
close. Treize records communs/domaines, 25 signatures, codec entier et six
codes Disposition sont audités ; 18 autres corps consommateurs ne changent
que d'imports/types/raccord vers les propriétaires réels ou réflexion de test.
Aucun grant, reçu, budget natif ou calcul physique modifié.

Les deux JAR contiennent les nouveaux contrats/owners/résultats. Les anciennes
racines NavigationSession/GroundSession/MixedSession/SessionWire et toutes
leurs classes imbriquées sont absentes, ainsi que les anciens résultats
imbriqués dans la nouvelle GroundSession. Huit fichiers substantiels formatés
avec clang-format 22.1.8, tokens conservés/idempotence vérifiée.
Tous les consommateurs Java compilent.

Minecraft hors serveur et compilation adaptateurs passent Windows/Linux :

    python -B platform-test/minecraft/run.py --jdk <jdk-25> --check-client-input --check-contract --build-player-adapters

PaperProbe consomme le nouveau contrat ; capture, hitboxes/balayages,
supports/contacts, phases et vol hôtes, collision/couverture/quota et
observation/commandes/arrêt gardent leurs critères hors serveur. Aucun
lancement Paper, campagne Studio ou reconstruction native ; C++/ABI 4
inchangés. Document steering utilisateur préservé et exclu du commit.

[Architecture, alternatives, trois sources indépendantes et limites](architecture.md#java-family-packages).
Internal est conventionnel en classpath, sans sécurité JPMS ; recompilation
Java requise. Pas de nouveau propriétaire ni coût par opération ajouté, aucun
gain CPU/RSS annoncé. Treize fichiers restent sous rgn : providers, profil
Ground spécialisé, MixedProfileWire, régions/champ et chaîne durable restent
ouverts. T172 continue ; aucun point global supplémentaire clos (17/22).

<a id="java-provider-ownership"></a>

## Contrats des providers et durée d'ouverture du profil Ground — T172 P28

Les trois planners sont des contrats sous navigation/ground, volume et mixed ;
leurs Native*Planner stateless sont sous internal/runtime/planning. Le profil
spécialisé GroundProfileHandle, encore utilisé par le DSL et les fixtures,
est un contrat sous navigation/ground avec un seul NativeGroundProfileHandle.
31 signatures d'instance sont conservées (14/9/4/4), ainsi que trois records
NamedMove/SetupLimits/SessionInput. Les six terminaux techniques de profil
sont internes et appelés par l'owner commun/tests, sans wrappers dans l'API.
MixedWire possède conversion des inputs/frame/port/host et champs Volume
partagés ; MixedProfileWire est un codec pur. Ses deux ouvertures réelles
sont dans les deux terminaux existants de NativeMixedPlanner, sous le même
ProfileAccess.Borrow et les mêmes factories/erreurs/arènes.

Un défaut réel est corrigé : une collection pouvait fermer le profil avant C,
pendant l'encodage. Le reproducer interrompt size par sa propre exception
avant tout appel C et ne réutilise aucun pointeur libéré ; après réglage
d'options valides du fixture, il échoue sur l'assertion de fermeture refusée
avec le code antérieur. Le flag opening protège toute l'ouverture. La suite
du test vérifie réentrance de close/open à travail zéro pendant get, deux
callbacks d'ancre synchrones et restauration après l'exception. Le profil
est ensuite fermé et le plan atteint READY : une phase, coût/durée 2/2,
travail 236355 dans ce fixture avec vérifications d'ancre explicites.
Les validateurs de trajectoire appelés plus tard appartiennent au plan et
n'exigent pas que le profil reste ouvert. Aucun grant ni retry implicite.

**Vingt tâches ciblées distinctes passent par OS sur Windows/Linux x64** :

- BindingRuntimeJava/Package ;
- GroundJava, VolumeJava, MixedJava, GroundSessionJava ;
- RegionalRouteJava, DestinationFieldJava, GroupJava ;
- ProfileOwnerJava/Package, ProfileRequestJava/Package, SectionRequestJava/Package ;
- FollowingOwnersJava/Package ;
- GroundParityJava, VolumeParityJava, MixedParityJava.

Chaque nom porte le préfixe :rgn-java-bindings:test. Après le diagnostic ciblé,
GroundJava Windows est validé seul, puis les dix-neuf tâches restantes, sans
le relancer inutilement ; Linux exécute les vingt tâches. Exclusions des deux
buildNative et generateFfm, mode offline/no-daemon et cache Linux existant
build/gradle/root/cache. Arbres/probes/paquets réutilisés.

Cinq catégories : API/valeurs, thread/propriété/réentrance, ressources/erreurs,
conversions/frames et réalisation/composition/réparation. API sans FFM et
anciens terminaux techniques absents des contrats ; scopes de profil commun,
proxies étrangers refusés, physique/quotas/révisions, copies/fermetures,
snapshots, suivant orienté, régions/champs, groupes et réparations conservent
leurs critères et parités C/Java. Les compteurs des fixtures non modifiés
ne changent pas ; le nouveau fixture ajoute ses propres vérifications d'ancre.

Audit normalisé : trois implémentations de planners complètes, owner/résolveur/
cleanup du profil conservés sous le pin explicite ; trois records, 31
signatures, conversions Mixed et deux flux transférés conservés. Transport
Volume direct/profil partagé sans DTO ou tableau supplémentaire.
33 autres corps consommateurs ne changent que d'imports/types ou sélection
des mêmes terminaux internes. Aucun calcul natif/C++ ou ABI 4 modifié.

Les deux JAR contiennent les contrats/implémentations/codecs actuels ; anciens
GroundPlanner/VolumePlanner/MixedPlanner/GroundProfileHandle/MixedProfileWire
et toutes leurs classes imbriquées à la racine absents. Douze fichiers
substantiels formatés avec clang-format 22.1.8, tokens conservés/idempotence
vérifiée. Tous les consommateurs Java compilent.

Minecraft hors serveur et compilation adaptateurs passent sur les deux OS :

    python -B platform-test/minecraft/run.py --jdk <jdk-25> --check-client-input --check-contract --build-player-adapters

Les imports des probes Ground/Volume/Mixed sont adaptés ; critères existants
de capture, hitbox/balayages, support/contact, séquences/vol hôtes, refus,
révisions, commandes/observations/arrêts conservés hors serveur. Aucun
lancement Paper, campagne Studio ou reconstruction native.
Document steering utilisateur préservé et exclu du commit.

[Architecture, alternatives, trois sources indépendantes et limites](architecture.md#java-family-packages).
Internal conventionnel en classpath, sans sécurité JPMS ; recompilation
Java requise. Un flag par profil, gestion O(1) hors travail/buffers hôte/natif
existants ; aucun gain CPU/RSS annoncé. Huit fichiers restent à la racine :
familles régionales/champ, puis composition durable. Le profil spécialisé
n'est pas retiré sans preuve de remplacement complet. T172 et l'objectif
global restent ouverts ; aucun point global supplémentaire clos (17/22).

<a id="java-regional-field-ownership"></a>
## Régions et champ : contrats et propriétaires Java — T172 P29

Contexte : les huit derniers fichiers Java à la racine mélangeaient les
contrats régionaux/champ avec les arènes et codecs FFM. Ils rejoignent
navigation/regional, navigation/field et les familles internes correspondantes.
Trois interfaces sélectionnent les mêmes objets natifs concrets, sans façade
ou owner supplémentaire ; les données et contrats Provider restent communs.

Six tâches distinctes qualifiées sur Windows x64 et Linux x64, chacune avec
le préfixe :rgn-java-bindings:test :

    BindingRuntimeJava/Package
    DestinationFieldJava/Package
    RegionalRouteJava/Package

Le terminal RegionalRoutePackage est ajouté au même contrat existant ; il
exécute aussi les scénarios restart/repair. Cinq catégories : valeurs et API
avant load ; partage/thread/fermetures/réentrance ; quotas et fautes hôtes ;
révisions/couverture/frames ; réalisation physique/continuité/réparation.
Le champ Ground conserve 39 états et 1000 octets de table, Volume 6 et 208
dans ces fixtures. Aliases, dernier close, préférences soumises à l'admission
du corps courant, bornes wire/work et échecs des callbacks restent vérifiés.
Les guides et fenêtres déclarées/Ground/Volume continuent sous la même
autorité, avec arrêt observé, renouvellement, départ et exclusion/réparation.

Nouvelle régression : un RegionalWorld Java étranger est refusé par les
ouvertures/refinements natifs avant tout appel à son monde ou aux providers ;
le guide et son grant restent identiques. Les fermetures natives croisées
existantes, notamment monde retenu par un plan, restent qualifiées.
Ce refus exprime une capacité de backend, pas une interopérabilité opaque.

Audit normalisé : mêmes corps complets des trois owners, factories et cleanup ;
deux holders purs et trois codecs conservés sous changement de package/
visibilité interne ; 29 signatures publiques et 25 records route/champ.
Trois autres corps consommateurs ne changent que d'imports. Contrats publics
sans FFM, huit anciennes familles/classes imbriquées absentes des deux JAR,
onze nouveaux contrats/owners/codecs présents et aucune classe directement
sous rgn. Seize fichiers Java formatés avec clang-format 22.1.8, tokens
conservés et idempotence vérifiée ; commentaire public de capacité revérifié.

Arbres/probes/paquets réutilisés, exclusions des deux buildNative et generateFfm,
mode offline/no-daemon ; cache Linux existant build/gradle/root/cache.
Aucun changement C++/ABI 4, reconstruction native, adaptateur platform-test,
campagne Minecraft/Paper/Studio ou profilage nouveau. Le warning Linux du
test négatif chargeant le JAR comme bibliothèque est attendu ; ce test refuse
l'entrée et ne concerne pas le lien de la bibliothèque native.

[Décisions, alternatives et trois sources indépendantes](architecture.md#java-family-packages).
Le rangement des familles Java est terminé pour ce périmètre. Internal reste
conventionnel en classpath, sans isolation JPMS ; recompilation requise.
Les références/guards/quotas existants sont conservés, aucun gain CPU/RSS
annoncé. Steering utilisateur préservé et exclu du commit. T172 reste ouverte
pour la composition durable et le DSL ; compteur global inchangé (17/22).

<a id="native-profile-steering-recipe"></a>
## Recette portée par le profil — T172 P30, qualification native

Raccord C++ dans le résolveur existant, NavigationBuilder.composeSteering et
la préparation commune des phases/continuations. Les algorithmes, modèles et
contrats physiques restent ceux des services existants.
[Contrat, décisions, alternatives et trois sources](kernel.md#profile-steering-recipe).

Cinq catégories nouvelles passent sur Windows x64 et Linux x64 :

    rgn.navigation-steering-recipe-resolution
    rgn.navigation-steering-recipe-permissions
    rgn.navigation-steering-recipe-lifetime
    rgn.navigation-steering-recipe-resources
    rgn.steering-execution-configured-recipe

Douze régressions directes passent sur les deux OS : navigation-configuration,
configuration-incremental-resolution/permissions/snapshot ; cinq catégories
steering-recipe axes/ownership/validity/resources/composition ; phases
steering-execution ground/volume/continuation-refusals. Dix-sept contrôles
distincts par OS ; seule la catégorie physique est relancée après son extension.

La catégorie physique couvre Ground/Volume avec translation seule et
translation + orientation (radial, tangentiel, facing), fermeture des
configurations/recettes avant effet, arrivée observée, continuation sur une
cible fraîche sous la même autorité/grant, et refus d'un mode contradictoire
sans nouvel endpoint puis arrêt physique explicite. Les quatre catégories
de configuration vérifient les trois couches/origines, absence/héritage,
recette moved-from invalide même remplacée, permissions indépendantes et
non extensibles, copies/base partageant la même allocation jusqu'à sa dernière
référence, cap des clés de toutes les couches, quota de travail nul, refus
du chemin weighted-terms et compte exact du bind dans la préférence.

Commande de construction ciblée, dans chaque arbre existant :

    cmake --build build/gradle/products/rgn-kernel/native/<OS> --target rgn.navigation-steering-recipe-contracts rgn.navigation-contracts rgn.steering-execution-contracts rgn.steering-recipe-contracts --parallel 2

Windows : PATH du compilateur MinGW configuré fourni à ses sous-processus.
La première invocation sans ce répertoire échouait sans diagnostic ; avec
son PATH, le compilateur a signalé un paramètre en collision, corrigé en
requestedComposition. Aucun assouplissement du contrat ou du test.

Sous Linux, contrôle complémentaire de la catégorie physique seule :
cible existante rgn.steering-execution-sanitized, ASAN_OPTIONS=detect_leaks=1,
UBSAN_OPTIONS=halt_on_error=1, argument configured-recipe. Sortie zéro,
sans diagnostic ASan/UBSan. Arbre sanitized existant réutilisé ; ses objets
dépendants sont recompilés, aucune nouvelle copie SDK ou arbre ajouté.

Formatter 22.1.8 : write puis check, 454 fichiers détenus, zéro écart final.
Nommage : tools/check_cpp_naming.py et clang-tidy 22 sur les commandes de la
base Linux existante, sous-ensemble temporaire inchangé des cinq unités
modifiées, sept chemins changés parsés (deux en-têtes inclus), zéro diagnostic.
Unité physique revérifiée après extension, zéro diagnostic. Aucun chemin
changé non parsé ; 399 autres chemins d'inventaire sont hors de l'audit initial
(419 après la seule revérification physique), couverture globale non revendiquée.
Aucun rapport/capture persistant ou copie de cache créé.

Limites : modèle physique analytique de ces contrats, pas de nouvelle scène
Studio/Paper/Minecraft, profilage ou qualification de tout le produit.
Lors du premier raccord C++ (3b023fd83), les bindings/packages n'étaient pas
encore étendus. Le [raccord suivant](#profile-steering-recipe-binding) expose
depuis cette sélection. C++ : recompiler ses consommateurs. Le compteur
global reste 17/22 et T172 reste ouverte pour les grands chaînages C++,
les gardes durables et leur parité complète dans les bindings.


<a id="profile-steering-recipe-binding"></a>
## Choix de steering par profil : raccord C/FFM/Java — T172 P30

La section native steeringRecipe est exposée dans NavigationSections, sa
permission dédiée historique STEERING_RECIPE et son inspection copiée sous quota.
Le [choix entier actuel](#java-profile-steering-choice) utilise le nom Java
STEERING_CHOICE et une inspection typée, avec le même bit ABI.
NavigationProfile.Builder.configuration(sections, ConfigurationLimits) fournit
une couche profil à la même résolution atomique ; C utilise l'option
configuration de RgnNavigationProfileOptions, sans nouvelle fonction Create
ou publication intermédiaire. Le C++ reste la source de la composition.

    var sections = NavigationSections.builder()
        .steering(steeringSettings)
        .steeringRecipe(recipe)
        .build();
    var profile = NavigationProfile.profile()
        .movements(catalogue, selection)
        .routing(search)
        .execution(preparation)
        .limits(planLimits)
        .configuration(sections, configurationLimits)
        .resolve(profileRevision, catalogueRevision, setupLimits);

Les caps de ConfigurationLimits bornent clés, candidats et table following ;
setup conserve le seul grant de résolution et le quota de wire d'entrée.
Absence hérite, zéro reste explicite. Le remplacement par forRequest exige
sa propre permission ; les origines distinguent profil et requête.
Le setup common/profile/request C++ est plus général que cette façade
historique de création Java. Ce lot ne clôt pas leur assemblage fluide complet.

NativeSteeringRecipe est le même owner, avec pin avant encodage Java et
jusqu'au retour natif/callbacks. Scope O(1) en stockage temporaire, un objet
Java par emprunt présent, aucun nouveau handle C, map ou copie des clés.
Les coûts VM/native/callback restent séparés. Suppression du getter brut
de handle et de tous ses consommateurs ; une recette étrangère/fermée ou
sur un autre thread est refusée avant accès natif. Les rapports de réentrance
gardent le rôle de chaque opération ; le même champ partagé ne force pas
l'échec d'une préparation extérieure lorsque son callback traite le refus.

Témoin négatif sûr : retrait temporaire de la seule garde de close, puis
RecipePhaseJava échoue sur le pin. La liste hôte size interrompt toujours
avant préparation C/utilisation d'un pointeur libéré ; aucune actuation.
Source restaurée octet pour octet, test repassé, pas de hook de test en production.
Succès/refus/exception libèrent ensuite le pin pour la prochaine opération.

Le codec C réutilise l'overlay et décode dans le stockage existant ; le noyau
effectue un seul bind de la recette configurée. Une recette ad hoc ne peut
remplacer un profil déjà configuré, même identique, avant callback physique.
Sans recette fixe, les services précédents restent qualifiés. Les registres,
modèles, géométrie, contrôles physiques et autorités n'ont pas d'algorithme Java.

Cinq catégories qualifiées : sélection/origines, ownership/pin/thread,
quotas/refus/ABI, effets Ground/Volume et continuation. La recette source et
le profil ferment avant arrivée ou continuation ; le même propriétaire/grant
subsiste. Une demande choisissant arrive produit un endpoint plus lent que
seek ; l'inspection des six slots d'axes/normal-velocity est copiée et survit
aux owners. Les conditions natives choisissent branche supportée au sol
et fallback en volume sous le même choix fixe, sans préférence tenant lieu
de certificat physique. Les gardes/branches restent fournies à l'appel ici.

ABI 5 : records modifiés/nouveau, FFM régénéré du même header par les deux
jextract 25 locaux conservés dans binding-probe/tools. NativeAbiJava compare
quinze nombres du témoin C profile_layout aux layouts FFM (version, sizeof,
alignement, offsets), puis refuse la bibliothèque ABI précédente. Aucun
témoin ou hook d'inspection de tests ajouté à l'API de production.
Recompilation requise, aucun alias ABI ancien. Le cas négatif Linux chargeant
délibérément le JAR comme bibliothèque peut produire le warning VM déjà documenté.

Vingt-trois contrats C distincts passent sur chaque OS : cinq profile-steering,
cinq section-request, cinq profile-request, cinq steering-recipe et
ground/volume/mixed-contract. Vingt-deux passent d'abord ; le seul ancien
attendu section-request-resolution fondé sur toutes les permissions est remplacé
par les huit sections réellement fournies, avec assertion d'absence de recette,
puis ce seul cas repasse. Aucune modification des algorithmes ou baisse de sûreté.

Quatorze tâches JVM distinctes par OS, préfixe :rgn-java-bindings:test :

    BindingRuntimeJava/Package, NativeAbiJava
    SectionRequestJava/Package
    SteeringRecipePhaseJava/Package
    SteeringRecipeJava/Package
    ProfileOwnerJava/Package
    GroundParityJava, VolumeParityJava, MixedParityJava

Les deux tâches RecipePhase sont seules relancées après ajout de l'inspection
complète et des conditions ; les autres résultats restent applicables.
Les trois parités conservent leurs traces de recherche, smoothing/suivi,
réparation et reçus observés. Contrats publics sans FFM ; nouveaux types
packagés, getter technique retiré. Tous les consommateurs Java compilent.

Formatter C++ 22.1.8 : write puis check, 455 fichiers détenus, zéro écart final.
Dix fichiers Java substantiels formatés, tokens/idempotence vérifiés.
tools/check_cpp_naming.py et clang-tidy 22 : sept unités des commandes Linux
existantes, dix chemins changés parsés avec leurs trois headers, zéro diagnostic.
Aucun chemin changé non parsé ; 402 autres chemins sont hors audit, aucune
couverture globale revendiquée. Arbres/paquets/outils réutilisés, sous-ensemble
de base naming et sortie ABI temporaires uniquement, aucun SDK neuf par essai.

Aucune campagne Studio/Paper/Minecraft ou nouvelle prétention CPU/RSS.
Le DSL C++/Java entier, la capture possédée des entrées jusqu'à build, la
composition complète des couches communes/profils, les gardes durables et
les autres sous-chaînes restent ouverts dans T172. Compteur global 17/22.
[Décisions, alternatives et sources](architecture.md#java-family-packages).

<a id="native-profile-composition"></a>
## Profil composé en C++ — T172 P31a

Le DSL doit prendre sa définition dans le kernel C++, avant ses façades.
NavigationProfileBuilder possède la configuration résolue et la sélection
de réparation ; il produit les deux snapshots en réutilisant le résolveur.
[Contrat natif et exemple](kernel.md#native-profile-composition) ;
[cartographie, sources et limites](architecture.md#native-profile-composition).

Neuf tests natifs ciblés passent sur Windows et Linux dans les arbres
existants : navigation-profile-{composition,ownership,permissions,resources},
navigation-configuration-incremental-{resolution,permissions,snapshot},
navigation-steering-recipe-{lifetime,resources}. La nouvelle cible est
rgn.navigation-profile-contracts, les deux autres cibles existaient.

Les quatre catégories nouvelles vérifient :
- A*/Dijkstra et LPA*/D* Lite/D*, ainsi qu'une clé d'extension opaque :
  le profil possède les sélections, le registre reste au service de recherche.
  Quotas nuls explicites et révisions distinctes ne sont pas réinterprétés.
- Snapshots temporaires, copie/déplacement du résultat, fermeture des sources
  et du builder : poids following, entrées de mouvements et recette partagent
  leurs vrais owners. Le steering natif utilise encore la recette survivante.
  La dernière copie libère les allocations PMR de setup.
- Permissions des deux sections nécessaires, refus d'une base issue d'une
  demande, révisions invalides/identiques et provenance exacte, sans élargir
  la politique de la configuration initiale.
- Work nul/insuffisant, caps de clés/following/mouvements, publication
  atomique et causes imbriquées préservées. Avec tables inchangées, aucune
  nouvelle allocation PMR même sous quotas de nouvelle mémoire nuls.
  Un modèle de test injecte une réentrance dans revision() : construction
  imbriquée et mutation du builder sont refusées ; un appel ultérieur
  explicite réutilise les données et le même grant restant.

Ces contrôles ne qualifient pas un nouveau grand DSL complet ni un trajet
Studio. Les copies standard de configuration restent hors des compteurs
PMR de tables. Aucun gain CPU/RSS ou quota agrégé exact n'est revendiqué.


Le raccord de création initiale C consomme maintenant NavigationProfileBuilder.
L'ancien bloc de dérivation initiale dans navigation_profile.cpp disparaît ;
le C transporte les paramètres et transfère les deux résultats natifs.
ABI 5 et signatures Java restent inchangées. À la fin de P31a, les demandes
composaient encore leurs deux résolutions dans navigation_request.cpp ;
le [raccord P31b](#native-profile-requests) qualifie maintenant leur déplacement.
Les grandes sous-chaînes restent ouvertes.

Vingt contrôles C passent par OS : profile-steering-* (5),
section-request-* (5), profile-request-* (5), movement-request-{resources,repair}
(2), ground/volume/mixed-contract (3). Ils vérifient les profils et demandes
conservés, refus, recettes, fermetures, continuation et réalisation physique
dans leurs hôtes de contrat. Sept tâches JVM passent par OS :
testProfileOwnerJava/Package, testSteeringRecipePhaseJava/Package,
testGroundParityJava, testVolumeParityJava, testMixedParityJava.
Les traces physiques C++/C/Java concordent encore, avec les trois familles
de réparation dans Ground/Volume ; aucun algorithme n'est composé en Java.
Le warning Linux du test négatif chargeant le JAR comme bibliothèque reste
celui du contrat de package existant ; aucune modification de linker.

Formatter C++ 22.1.8 : write puis check, 458 fichiers détenus, zéro écart.
Audit de nommage ciblé : trois unités (nouvelle composition native, tests,
transport raccordé), quatre chemins changés parsés avec le header public,
zéro diagnostic ; aucun changé non parsé. Les 416 autres chemins d'inventaire
restent hors audit. Contrôle des liens de fichiers Markdown actifs passé.
Édition utilisateur steering, upstreams et intégrations préservés.
Arbres de build, outils et packages réutilisés, aucune nouvelle copie SDK,
campagne Studio/Paper/Minecraft ou mesure FlameGraph : pas de calcul/hot path
modifié ni de gain CPU/RSS revendiqué. Cette tranche ne conclut pas T172 ;
les cinq obligations globales ouvertes restent ouvertes, compteur 17/22.

<a id="native-profile-requests"></a>
## Demandes résolues dans le kernel C++ — T172 P31b

NavigationProfile::request réalise les deux résolutions, la fraîcheur des
révisions, les plafonds combinés et les totaux de tables. Le transport C
conserve directement const NavigationProfile avec ses métadonnées de thread,
frame et permissions externes. Son ancienne dérivation couplée et ses calculs
de pic sont supprimés. L'ABI 5 et le Java n'ont pas changé ; les DLL/SO des
packages existants ont été remplacées par les produits reconstruits.

Onze tests natifs distincts passent par OS : les huit catégories de
navigation-profile et les trois navigation-configuration-incremental-*
directement liées. Les quatre nouvelles catégories couvrent :
- request-resolution : recherche statique/réparation héritée ou remplacée,
  ressource nulle explicite, versions distinctes et tables inchangées partagées.
- request-permissions : précontrôle de versions, présence de réparation,
  permissions non élargies, canal incrémental unique et refus d'une base
  déjà issue d'une demande.
- request-lifetime : nouveaux poids et durées, deux owners de quota survivants,
  copie/move, fermeture du parent et des tableaux d'entrée ; dernière copie
  libérant tous les blocs PMR.
- request-resources : budget cumulatif nul ou trop court, pics combinés des
  deux familles, plafond mesuré puis un octet en moins, faute à CHAQUE
  allocation PMR observée de la résolution couplée et épuisement injecté
  depuis une métadonnée du modèle. Aucun échec ne publie un profil partiel
  ni ne conserve un bloc temporaire de table.

Deux nouveaux cas avaient d'abord des données de fixture invalides : les
poids following doivent être décroissants et dans [0,1], les durées de demande
un sous-ensemble autorisé. La fixture déclare maintenant {1,2,4} puis demande
{2,4}, et utilise {.75,.25}. Les validations de production n'ont pas été
affaiblies ; les huit catégories de profil passent après cette correction.
Un chevauchement de liaison Windows sur l'archive a aussi été résolu en
séquençant les builds dépendants ; les produits finaux ont été reconstruits.

Vingt-trois contrôles C/OS : cinq catégories dans chacune des familles
profile-steering, section-request, profile-request, movement-request, plus
ground/volume/mixed-contract. Treize tâches JVM/OS :
SectionRequestJava/Package, ProfileRequestJava/Package,
MovementRequestJava/Package, ProfileOwnerJava/Package,
SteeringRecipePhaseJava/Package et trois *ParityJava de domaines.
Sélections, générations autorisées/refusées, ownership, thread/réentrance,
grants, fermetures, effets/interruptions et réparations LPA*/D* Lite/D*
restent qualifiés sur les consommateurs concernés. Les traces physiques
C++/C/Java concordent ; aucune campagne Studio/Paper/Minecraft.

clang-format 22.1.8 write/check : 458 fichiers détenus, zéro écart final.
clang-tidy 22 via tools/check_cpp_naming.py : dix unités, douze chemins
changés parsés avec les deux headers, zéro diagnostic ; aucun changé non
parsé. Les 399 autres chemins d'inventaire restent hors audit.
Sonde de layout MinGW x64 temporaire : profil inline 2920 -> 1472 octets,
configuration 1456 et handle partagé 16. Cela exclut les allocations du
snapshot, de ses tables, chaînes et contrôles ; pas de claim RSS ou CPU.
Aucun hot path de recherche/physique n'est modifié, pas de nouveau profil
FlameGraph pour cet assemblage. Arbres, outils et packages réutilisés ;
aucune copie SDK neuve, édition utilisateur et intégrations préservées.

La capture durable des entrées common/profile/request et les autres
sous-chaînes du DSL complet restent ouvertes. Compteur global 17/22.
[Contrat C++](kernel.md#native-profile-requests) ;
[décisions et sources indépendantes](architecture.md#native-profile-requests).


<a id="shared-navigation-configuration"></a>
## Capture partagée C++ — T172 P31c1

Le snapshot résolu partage maintenant toutes ses valeurs, tables et métadonnées
immuables. Les captures configuration/base survivent aux temporaires, et
l'ancien wrapper de réparation est retiré. Aucun algorithme n'a été recopié
dans les bindings Java. [Contrat](kernel.md#shared-navigation-configuration) ;
[décision avant code, sources et limites](architecture.md#shared-navigation-configuration).

Cinq catégories ciblées, 46 CTests natifs distincts par OS Windows/Linux :
les douze navigation-profile (dont les quatre storage-*), configuration et
dérivations incrémentales/snapshots, recettes de steering, profils de mouvements,
sessions natives et following. Les nouvelles catégories vérifient :

- sharing : copies/moves et vues identiques sans allocation, nouvelle révision
  distincte sans mutation, libération finale du bloc partagé.
- builder : réassignation/destruction du source, temporaires, copie/move de
  NavigationBuilder et base du résolveur, puis calcul de steering réel.
- projection : révision et following conservés, aucun parent ni mouvement
  retenu après fermeture de la source, libération des blocs et du contrôle faible.
- resources : grant nul sans draft, refus d'allocation sans publication,
  capture réussie sous upstream refusant, projection refusée sans mutation,
  publication complète avant retrait et refus de réentrance depuis l'allocateur.
- consumers : parcours, demandes couplées, recettes, sessions et autorités
  des consommateurs directs ; ces régressions ne qualifient pas tout le produit.

Les anciennes assertions sans allocation pour une NOUVELLE révision ont été
corrigées : zéro payload de tables reste possible par partage ; son nouveau
contrôle de snapshot doit pouvoir s'allouer. Les assertions conservent identités
des tables, compteurs de payload nuls, refus atomique et libération finale.
Un builder est maintenant un owner réel et doit être libéré avant d'attendre
une résidence totale nulle. Aucun seuil de sécurité de production n'est réduit.

Les 23 contrôles C et 13 tâches JVM par OS de la portée P31b passent avec les
consommateurs reconstruits : sections/profil/mouvements, steering de profil,
domaines Ground/Volume/mixte et parités physiques/réparations. ABI C 5 inchangée ;
les packages existants utilisent les DLL/SO reconstruits, sans génération FFM.
Studio rgn.studio et rgn.studio-following sont reconstruits dans les arbres
existants des deux OS après le changement de layout C++. Deux smokes CPU
profile ground 1 / profile volume 1 passent par OS avec résultats identiques :

| Domaine | Travail navigation | Travail physique | Ticks | Phases | Choix changés | Pic PMR suivi |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 273401 | 1259 | 130 | 6 | 1 | 70884 |
| Volume | 115820 | 4075 | 450 | 3 | 2 | 26088 |

Ce sont les modèles de développement existants, pas une nouvelle qualification
de fenêtre, Paper, Minecraft ou campagne multi-agent.

Mesure comparée sur la même micro-sonde copy-profile, avant changement du
stockage puis après, compilateurs/outils réutilisés : Debug -g, C++20,
MinGW GCC 13.1.0 et Ubuntu GCC 13.3.0. Entrée commune : profil résolu avec
mouvements, following/recette et deux passes de smoothing ; 32768 tours,
lot de 32, soit 1 048 576 acquisitions/captures avec valeurs observées.
Trois répétitions par état, aucun build lourd concurrent aux mesures finales :

| OS | Avant, ms | Après, ms | Médiane avant → après |
| --- | --- | --- | --- |
| Windows | 792.422 / 799.155 / 803.694 | 161.486 / 158.065 / 156.601 | 799.155 → 158.065 |
| Linux/WSL | 815.563 / 809.752 / 821.929 | 175.729 / 175.796 / 183.755 | 815.563 → 175.796 |

Réserve inline observée sur les deux builds x64 : configuration 1456 → 16
octets, profil 1472 → 40, lot de 32 configurations 46592 → 512. Les états,
contrôles, clés/passes et tables partagés restent sur heap : sizeof n'est pas
le RSS. Le compteur pmrCopyAllocations est nul avant ET après ; il ne comptait
pas les anciennes allocations standard de copies et ne prouve donc pas à lui
seul leur suppression. Ces résultats mesurent une acquisition/capture Debug,
pas le débit général de recherche ni une économie totale de mémoire.

FlameGraphs Linux avant/après : même charge de 8 388 608 copies/captures,
cpu-clock:u, 99 Hz, pile DWARF 8192, perf 6.8.12 sur WSL2. Les deux SVG sont
XML valides ; la flamme avant expose notamment copie/destruction des strings
et vecteurs, celle après les acquisitions/libérations du contrôle partagé.
Poids total de périodes 6111111050 → 1323232310 ; ne pas confondre ces poids
avec un nombre de lignes ou d'échantillons. Deux charges finies et trois
répétitions ne constituent pas une étude statistique ni une garantie Release.
[Avant](../test/benchmarks/reports/configuration-capture/before.svg),
[après](../test/benchmarks/reports/configuration-capture/after.svg),
[manifest reproductible et empreintes](../test/benchmarks/reports/configuration-capture/manifest.json).
Traces/script/folded temporaires supprimés ; SVG + manifest sous 512 Kio,
sans collecte runtime ni cache de build-ID implicite.

clang-format 22.1.8 write/check : 458 fichiers propres, zéro écart.
clang-tidy 22 avec les bases existantes : neuf unités, douze chemins changés
avec les trois headers, zéro diagnostic et aucun changé non parsé ; 376 autres
chemins restent hors cet audit. Revue des conventions et coûts aux points
d'implémentation conservée. Édition steering utilisateur, upstreams, licences,
intégrations et arbres hors portée préservés. Pas de nouvelle copie SDK.

Les captures non résolues common/profile/request, quotas agrégés et autres
portions du DSL restent ouvertes. Le contrat natif reste la source du Java.
Compteur global inchangé 17/22 : cette unité ne ferme pas une obligation globale.


<a id="captured-navigation-input"></a>
## Capture native des entrées non résolues — T172 P31c2

NavigationConfigurationBuilder::capture produit un NavigationConfigurationInput
partagé immuable, avec limites cumulées AVANT copie/allocation variable.
input.resolve prépare des records locaux puis appelle le résolveur canonique ;
permissions, fraîcheur, validation de toutes les couches et génération restrictive
des mouvements gardent leur propriétaire existant. Aucun calcul Java ajouté.
[Contrat et exemple](kernel.md#captured-navigation-input) ;
[décisions, alternatives et trois sources indépendantes](architecture.md#captured-navigation-input).

Cinq catégories nouvelles et 22 régressions directes, soit **27 CTests distincts
validés par OS** Windows/Linux x64. Les régressions sont les douze navigation-profile,
navigation-{configuration,selection,validity,resources}, les cinq profile et
navigation-following-configuration. La portée a été déclarée avant code dans
tools/test/DEVELOPMENT.md ; aucun lancement de campagne générale.

- layers : common/profile/request, zéro explicite, origines/révisions, copie des
  passes et poids avant mutation des sources ; refus canonique d'une permission
  absente et d'une couche commune invalide malgré une surcharge ultérieure valide.
- lifetime : clés longues et SSO, trois axes orientés, copie/move du handle,
  source déplacée refusée, destruction de toutes les entrées puis deux résolutions
  distinctes ; fermeture de l'input et conservation du résultat, libération finale.
  Un record temporaire est aussi capturé dans la même expression.
- movements : sélection/clés et catalogue hôte conservés, coûts/priorités sous
  nouvelles révisions, générations profil/demande avec durées copiées ; sélection
  explicitement vide distincte de l'héritage. Des descriptions fixes et modèles
  opaques partagés sont capturés après suppression des variables de définition.
  Base de profil retenue ; base issue d'une demande refusée par le même résolveur.
- resources : trois couches de passes/poids comptées ensemble, plafonds mémoire
  et collections, grant exact puis un crédit en moins, injection à chacun des
  onze appels d'allocation observés du fixture, absence d'input partiel/fuite.
  Items/durées de profil et demande partagent aussi leurs plafonds ; PMR global
  rendu refusant pendant la capture de mouvements, pour contrôler les durées
  imbriquées. Refus d'une réentrance depuis l'allocateur et du terminal à grant court.
- consumers : capture de settings temporaires et listes/catalogues locaux,
  destruction des entrées avant résolution puis des inputs/configurations avant
  fin de plan ; préparation physique Ground et Volume sous gravité par les mêmes
  NavigationBuilder, providers et modèles hôtes. Ce lot ne qualifie pas une
  nouvelle actuation, observation, fenêtre Studio ou intégration Minecraft.

Le fixture ressource à trois couches donne les mêmes compteurs sur les deux OS :
169 crédits, 135 octets de clés, six passes, neuf poids, 5197 octets demandés
résidents/pic de capture et onze allocations upstream observées. Le contrôle
du quota est séparé ; aucun modèle/catalogue externe n'est dans ce fixture.
Ce sont des compteurs d'un input de test, pas un budget recommandé, une mesure
de RSS ou une borne de mémoire globale du moteur.

Deux premières données de test étaient invalides et ont été corrigées : le
suivi orienté simple exige zéro phases de look-ahead et une normale tangentielle ;
chaque surcharge d'objectif exige une nouvelle révision de modèle. Un contrôle
de permissions utilise également un fixture frais après la mutation volontaire
des sources du cas de propriété. La validation de production n'a pas été réduite.
Le témoin natif est lié à la fixture de forces déjà présente ; la configuration
Linux a été régénérée explicitement après cette dépendance, sans inventer un
exécutable sanitizer correspondant. Aucun résultat ASan/UBSan revendiqué.

Reproduction, arbres existants et runtime MinGW configuré avant exécution :

~~~text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target
  rgn.configuration-capture-contracts rgn.navigation-profile-contracts
  rgn.navigation-contracts rgn.profile-contracts rgn.navigation-following-contracts
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure -R
  "^rgn[.](configuration-capture-.*|navigation-profile-.*|navigation-(configuration|selection|validity|resources)|profile-.*|navigation-following-configuration)$"
~~~

Les retours à la ligne ci-dessus servent la lecture ; chaque commande est à
réunir sur une ligne. Après les diagnostics, seuls les cas touchés sont rejoués ;
27 désigne les contrôles distincts, pas une campagne réexécutée inutilement.

clang-format 22.1.8 write/check : 460 fichiers détenus, zéro écart final.
clang-tidy 22 : deux nouvelles unités et header configuration, trois chemins
changés parsés, zéro diagnostic et aucun changé non parsé ; 407 autres chemins
d'inventaire restent hors de cet audit. Revue des emprunts, copies, offsets SSO
et coûts complétée au code. Les vues de clés sont formées après reserve du
conteneur pour rester stables, y compris avec des petites chaînes inline.

API native ajoutée, layout des classes préexistantes et ABI C inchangés.
Les bindings ne sont pas encore exposés à ce nouvel input durable ; aucune
qualification Java/package/Studio/Paper supplémentaire déduite du lot.
Les copies standard temporaires/publication sont hors du compteur PMR de capture :
taille logique bornée, capacité/métadonnées standard distinctes. Pas de gain
CPU/RSS revendiqué, pas de hot path de recherche ou mouvement remplacé ;
les FlameGraphs de P31c1 sont conservés. Arbres/outils/fixtures réutilisés,
aucune copie SDK, rapport/cache/runtime implicite ou modification des licences.

Le vocabulaire fluent de routing/smoothing et du profil complet, les conditions,
agent/monde/but et leur parité Java restent dans T172. Compteur global 17/22.


<a id="native-profile-subchains"></a>
## Sous-chaînes du profil C++ — T172 P32

Les appels routing/search/repair et smoothing/then sont définis dans le kernel.
Un seul builder possède leurs données PMR, puis délègue au résolveur et à
l'assemblage de profil existants. Les algorithmes restent dans leurs registres/
fichiers de famille. [API et exemple](kernel.md#native-profile-subchains) ;
[décision avant code, alternatives et sources](architecture.md#native-profile-subchains).

**29 contrôles natifs distincts validés par OS** Windows/Linux x64 :
cinq navigation-profile-fluent, douze navigation-profile existants,
cinq configuration-capture, six navigation-smoothing et le consommateur
navigation-smoothing-native-integration. Après diagnostic, seuls les nouveaux
cas touchés ont été rejoués ; ce total ne signifie pas une campagne globale.

- composition : A*/Dijkstra croisés avec LPA*/D* Lite/D*, origines/révisions,
  ordre des passes, héritage sans sous-chaîne, zéro explicite et seal du terminal.
- lifetime : clés longues et SSO temporaires, remplacements et doublons,
  proxies copiés et résultat vivant après fermeture de l'input/builder/proxies.
  Contrôles de compilation : appel direct sur parent temporaire refusé,
  enchaînement de proxy retourné par valeur, sans référence à un proxy temporaire.
- permissions : absence d'escalade stratégie/incrémental, choix de profil distinct
  du droit des futures requêtes, section vide/dupliquée et mélange des deux modes
  refusés, source déjà profilée refusée sans masquer son rôle.
- resources : bornes setup/octets/clés/passes, budgets exacts puis un crédit en
  moins, chaque allocation setup ET résultat fautive, résidence/pic des nouvelles
  tables comptés une fois puis partagés par réparation, refus atomique et
  réentrance d'allocateur, épuisement setup non masqué par un nouveau grant terminal.
  Le PMR global refuse pendant le setup pour vérifier les conteneurs imbriqués.
- consumers : A*/Dijkstra réellement utilisés sur les fixtures Ground et Volume
  sous gravité ; quatre passes natives shortcut/Catmull–Rom/gradient/naturelle
  exécutées, publication du guide physiquement validé après fermeture des owners de setup.
  Sans permission reshape, refus explicite et guide original conservé ; avec
  permission hôte explicite, les quatre passes complètent. Deux extensions hôtes
  enregistrées passent dans l'ordre déclaré ; une recherche absente est refusée
  par son vrai registre. Pas de qualification d'une nouvelle actuation/GUI/Paper.

Le premier fixture avait omis l'autorisation de déformation requise par les passes
de courbe. Le test vérifie maintenant son refus, puis donne cette permission
hôte explicitement ; aucun contrôle de production n'est supprimé. Une assertion
de type utilisait aussi SearchLimits{} alors que ses trois limites sont
obligatoires : declval teste maintenant le retour sans constructeur fictif.

Le fixture setup à deux passes donne les mêmes compteurs sur les deux OS :
63 crédits, 56 caractères de clés, deux passes, 516 octets PMR résidents et
556 au pic, cinq allocations upstream setup ; cinq allocations résultat et
111 crédits de résolution. Ces mesures sont des compteurs d'un fixture, pas
des limites recommandées, une économie RSS ou une mesure de vitesse de navigation.
Le contrôle de quota, l'input partagé et les copies standard restent distincts.

Le layout C++ du builder change : le transport a été reconstruit avant ses témoins.
**23 contrôles C et 13 tâches JVM par OS** passent, direct et package existant :
profile-steering, section/profile/movement-request et contrats Ground/Volume/mixte ;
SectionRequest, ProfileRequest, MovementRequest, ProfileOwner, SteeringRecipePhase
en Java/Package, puis les trois parités. Révisions, permis, ressources, fermetures,
thread/réentrance, effets et réparations existantes gardent leurs critères.
ABI C 5 inchangée ; pas de génération FFM ou nouvelle copie SDK.

Ces contrôles prouvent la compatibilité des consommateurs existants du builder,
PAS l'exposition du nouveau vocabulaire dans Java. Le transport utilise encore
configuration résolue/repair ; les sous-chaînes et la capture d'input sont natives.
La prochaine tranche doit raccorder ce contrat à C/Java sans perdre les sections
typées déjà disponibles ni créer une composition Java parallèle.

clang-format 22.1.8 write/check : 463 fichiers détenus, zéro écart final.
clang-tidy 22 : cinq unités, huit chemins changés avec trois headers, zéro
diagnostic et aucun changé non parsé ; 405 autres chemins restent hors cet audit.
Les chemins remplacés d'adaptation fixe du smoothing sont factorisés dans le
detail de leur famille, utilisé par capture et composition. Licences, upstreams,
intégrations et édition steering utilisateur préservés.

Arbres/caches/paquets réutilisés. Aucune écriture runtime implicite ou nouvelle
campagne graphique/Minecraft, aucun gain CPU/RSS revendiqué. Les hot paths de
recherche/smoothing ne changent pas ; leurs FlameGraphs conservés restent des
preuves de leurs périmètres antérieurs. Le DSL complet et ses bindings restent
dans T172 ; backlog global 17/22 inchangé.


<a id="captured-profile-completion"></a>

## Composition native avec une couche profil capturée — T172 P33

Contexte : raccorder le nouveau builder au transport exige de conserver les
sections de profil déjà exposées. Le constructeur accepte common + profile de
même révision et complète cette unique couche par blocs disjoints. Les autres
rôles et collisions restent refusés. [Décision et trois sources indépendantes](architecture.md#captured-profile-completion),
[contrat natif](kernel.md#native-profile-subchains). Le transport C/Java utilise
encore son ancien chemin de résolution ; ce complément ne qualifie pas sa façade.

Windows MinGW et Linux GCC : **29/29 contrôles ciblés par OS** après rebuild
des trois cibles existantes navigation-profile, configuration-capture et
navigation-smoothing. Commande CTest, même portée que P32 :

~~~text
ctest --test-dir <arbre-kernel-existant> -R "^rgn[.](navigation-profile-.*|configuration-capture-.*|navigation-smoothing-.*)$" --output-on-failure --parallel 2
~~~

Les cinq catégories fluent ont été étendues :

- Composition : conservation des douze sections, valeurs nulles explicites,
  origines et révisions common/profile/effective ; ajout recherche/smoothing et
  dérivation de réparation sur une couche capturée disjointe.
- Propriété : les poids et la recette survivent aux sources locales, puis au
  builder/input ; le dernier profil libère les owners partagés. Les copies et
  temporaires de clés restent couverts par les régressions existantes.
- Permissions : collisions strategy/search/smoothing, y compris valeurs égales,
  refus d'une autre révision profil, de base/request/movementRequest et des
  paramètres physiques invalides ; aucune permission de réparation ajoutée.
- Ressources : grant de résolution exact puis réduit d'un crédit, plafond de
  table réduit d'un byte et faute à chacune des cinq allocations de résultat.
  Aucun profil partiel ni table non libérée après refus. Les contrôles setup,
  capture, réentrance et seal antérieurs passent toujours.
- Consommateurs : A* et Dijkstra préparent les parcours Ground et Volume avec
  checks/execution capturés au profil, sequence héritée du commun, puis quatre
  passes de smoothing réelles sous permission hôte explicite de déformation.

Les compteurs du fixture de complétion sont identiques sur les deux OS :
124 crédits de résolution, pic suivant de 128 bytes, cinq allocations de
résultat. Ils servent aux seuils exacts et injections, pas de budget recommandé,
mesure RSS ou gain CPU. Le fixture P32 reste à 63 crédits setup et 111 résolution.
Après ajout du relevé stdout, le témoin resources a été recompilé et repassé
sur les deux OS. Aucun algorithme de recherche/smoothing ou contrat physique
n'est modifié ; pas de nouvelle actuation, GUI, Paper ou campagne globale.

clang-format 22.1.8 : write puis check sur 463 fichiers détenus ; clang-tidy 22 :
trois unités, cinq chemins changés parsés, zéro diagnostic et aucun changé
non parsé ; 407 autres chemins restent hors de cet audit ciblé. Pas de nouveau
layout public ou ABI C, pas de régénération FFM requise pour ce complément.
Arbres réutilisés, aucun rapport/copie SDK/cache ajouté. Sources, licences,
FlameGraph, intégrations et édition steering utilisateur préservés.



<a id="native-profile-composition-transport"></a>

## Transport C/FFM du chaînage natif — T172 P33

rgnNavigationProfileCompose appelle le constructeur composé et le terminal C++
existants ; le transport conserve les options/sections déjà disponibles et les
propriétaires publiés. [Décision, alternatives et quatre sources indépendantes](architecture.md#native-profile-composition-transport),
[contrat source](kernel.md#native-profile-subchains). Cette unité expose les
sous-chaînes natives ; la façade fluide Java reste à réaliser dans T172.

Le descriptor possède des plafonds explicites de capture, setup et longueur
de clé de résolution. input.work couvre toute la création ; input.inputBytes
borne le PMR temporaire agrégé, y compris capture/setup et leurs contrôles
imbriqués. Les allocations durables du profil utilisent l'upstream existant,
distinct du scratch local. Les capacités standard, VM et allocateur ne sont
pas une promesse de RSS total. Les rapports exposent tous les compteurs natifs
de capture/composition, les quatre compteurs de tables et l'issue mouvement.
Les résidences de capture/setup décrivent leur phase, dont les owners temporaires
sont ensuite détruits. Exiger ready avant d'interpréter les tables comme publiées.

common, input.profile et effective restent distincts. La provenance common peut
être nulle comme en C++ ; effective/profile/réparation sont des versions publiées
valides. Aucun fallback de révision ou validateur C concurrent. La demande ne
peut pas reprendre la version effective du profil. La réparation interne ne
donne pas les permissions de demandes externes.

Les sélections utilisent des clés extensibles : recherche + limites, réparation
+ ressources/révision et passes de smoothing ordonnées. Le record de paramètres
du smoothing exige strategies/strategyCount nuls dans ce chemin ; les clés
viennent du tableau de sélection. maximumConfigurationBytes borne ses descriptors
wire et leurs caractères ; les quotas PMR restent séparés. Les collisions avec
les sections du profil sont refusées par le propriétaire natif, même à valeurs
égales. Absence hérite, zéro garde sa sémantique.

Windows MinGW et Linux GCC : **23/23 contrôles C ciblés par OS**, après rebuild
des consommateurs concernés. Cinq catégories section-request enrichies :

- Valeurs/ordre/couches : routing Dijkstra, réparation D* Lite, greedy puis
  spline naturelle ; réglages typés, origines, révisions et compteurs préservés.
- Propriété : les clés locales écrasées et paramètres modifiés après création
  ne changent pas le profil ; demandes et profils ferment indépendamment.
  Le fixture profile-steering construit aussi sa recette par ce nouveau chemin,
  ferme la recette puis prépare/continue et conserve l'autorité existante.
- Permissions/versions : aucune permission externe ajoutée par la réparation,
  collisions et doubles réparations refusées, version effective réutilisée ou
  nulle refusée ; provenance commune nulle conservée conformément au C++.
- Ressources : crédit et pic agrégé exacts, puis un crédit/byte de moins ;
  huit plafonds de capture/setup/résolution réduits et payload wire exact/réduit.
  Aucun profil partiel, retry ou élargissement implicite.
- Réalisation : Ground préparé, deux passes réelles puis commandes/reçus jusqu'à
  arrivée après fermeture du profil ; quota de recherche nul conservé et clé
  inconnue refusée à son usage. Volume A* direct/détour préparés et validés après
  fermeture du profil. Les autres contrôles sont les régressions directes des
  profils/demandes/mouvements et des contrats Ground/Volume/mixte.

Commande CTest, dans chacun des deux arbres bindings existants :

~~~text
ctest --test-dir <arbre-bindings> -R "^rgn[.]java-((profile-steering|profile-request|section-request|movement-request)-[^ ]+|(ground|volume|mixed)-contract)$" --output-on-failure --parallel 2
~~~

Compteurs identiques du fixture composé : 329 crédits, pic PMR temporaire
agrégé 6070 bytes, capture 4872 bytes, setup 574 bytes. Ce sont des seuils
d'injection propres au fixture, pas des budgets recommandés ou gains CPU/RSS.

Génération jextract 25 et compileJava passent sur les deux OS. Le témoin C
profile_layout et une sonde JVM temporaire comparent tailles/alignements/offsets
aux classes générées, en direct et depuis chaque paquet final. Les quinze
valeurs des layouts historiques restent identiques, ABI 5 conservée. Nouveaux
layouts x64 observés, identiques C/JVM et Windows/Linux :

| Record | Taille | Alignement | Champ vérifié : offset |
| --- | ---: | ---: | --- |
| RgnNavigationCaptureLimits | 48 | 8 | maximumBytes : 40 |
| RgnNavigationCompositionLimits | 24 | 8 | maximumBytes : 16 |
| RgnNavigationSearchSelection | 40 | 8 | maximumBytes : 32 |
| RgnNavigationRepairSelection | 48 | 8 | maximumChangedStates : 40 |
| RgnNavigationSmoothingSelection | 24 | 8 | passCount : 16 |
| RgnNavigationProfileComposition | 136 | 8 | search : 112 |
| RgnNavigationCompositionReport | 176 | 8 | status : 168 |

La sonde charge chaque bibliothèque et exerce le nouveau downcall généré avec
une entrée invalide : statut/issue, compteurs et handle de sortie sont nettoyés.
Elle ne prouve pas une façade fluide Java fonctionnelle. Les sources/classes
temporaires de sonde sont supprimées dans le dossier de validation vérifié,
sans nouveau SDK, rapport ou runtime writer.

Quinze tâches JVM distinctes de compatibilité par OS : section/profile/movement
requests, profile-owner, steering-recipe-phase, profile-steering (direct/paquet)
et parités Ground/Volume/mixte. Après le rapport complet et les révisions finales,
les quatre tâches section-request/profile-steering directes et paquet sont
repassées avec génération et paquets rafraîchis. Les tests négatifs de package
Linux chargent intentionnellement un JAR comme bibliothèque ; l'avertissement
VM de stack guard dans ce seul refus est attendu et ne qualifie pas un défaut ELF.

Deux défauts de diagnostic trouvés et corrigés par ces tests : l'épuisement du
quota temporaire enveloppant est maintenant memoryLimit même si un quota imbriqué
avait vu allocationFailure ; une recherche inconnue remonte unsupported plutôt
qu'une erreur native générique. Les créations de recherche préservent aussi les
causes allocation/callback. Le décodeur fixe du smoothing et le mapping des issues
mouvement sont partagés, sans passe fictive ni calcul de navigation supplémentaire.
Une assertion supposait common nul invalide : elle a été corrigée au contrat C++,
sans relâcher le kernel ou ses protections de publication.

Format clang-format 22.1.8 write/check : 463 fichiers, zéro écart final.
Nommage clang-tidy 22 : huit unités, douze chemins changés parsés, zéro diagnostic
et aucun changé non parsé ; 412 autres chemins hors de cet audit. Le filtre des
headers utilise maintenant le nom réel rgn-java-bindings. Le kernel n'a pas changé
dans cette unité ; ses 29 contrôles source précédents ne sont pas rejoués.

API additive : pas de modification des anciens layouts/signatures ABI 5 ; une ancienne
bibliothèque ABI 5 ne promet pas ce nouveau symbole, aucun fallback silencieux.
Les entrées historiques ont encore des consommateurs et restent utilisées.
Cette entrée conserve le périmètre des profils C déclaratifs et des registres
actuels du binding : partage public d'un input capturé, injection de factories
natives et contrôle avancé exhaustif restent des écarts U25. Les statuts C gardent
leur regroupement historique des limites de configuration ; toute la granularité
de ConfigurationStatus n'est pas encore exposée. La façade Java, ses
captures durables et le grand chaînage demeurent ouverts ; backlog 17/22.

Arbres/caches/paquets réutilisés, intégrations/licences/steering utilisateur et
FlameGraph conservés. Pas de nouvelle campagne Studio/Paper, sanitizer ou mesure
de performance : les algorithmes de recherche/smoothing n'ont pas changé.

<a id="java-profile-subchains"></a>

## Sous-chaînes Java du profil C++ — T172 P33

Le vocabulaire routing/search/repair et smoothing/then est défini en C++ dans
NavigationProfileBuilder. NavigationProfile.profile(ProfileComposition.Settings)
en fournit la façade Java : même terminal rgnNavigationProfileCompose, même
résolveur, mêmes tables, registres et autorité. Pas de calcul de navigation Java.
[Décision préalable, alternatives et trois sources indépendantes](architecture.md#java-profile-subchains).

Les setters historiques donnent les valeurs communes. Les nouveaux proxies
routing() et smoothing(Parameters) complètent le profil, end() revient au même
parent. Les révisions common/profile/effective et les grants sont fournis à la
fabrique ; resolve(catalogueRevision) ne les remplace pas. Exemple, où toutes les
variables de configuration et de ressources sont fournies par l'hôte :

~~~java
try (var builder = NavigationProfile.profile(compositionSettings)) {
    builder.movements(catalogue, selection)
        .routing(commonSearch)
        .execution(commonExecution)
        .limits(commonLimits);
    try (var explorer = builder
        .routing()
            .search(SearchStrategy.A_STAR, searchLimits)
            .repair(repairSettings)
            .end()
        .smoothing(smoothingParameters)
            .then(PlanSmoothing.Strategy.GREEDY_SHORTCUT)
            .then(PlanSmoothing.Strategy.NATURAL_CUBIC)
            .end()
        .resolve(catalogueRevision)) {
        // Consommer explorer via les ouvertures natives de plans/sessions.
    }
}
~~~

Les interfaces ProfileRouting et ProfileSmoothing sont dans leurs familles
navigation/search et motion/smoothing ; propriétaire runtime et codecs restent
internes. Le builder extrait remplace l'ancien builder imbriqué, sans second
résolveur. L'ancien mode profile() conserve sa résolution réutilisable et ses
consommateurs. Le mode composé est confiné, fermé au premier terminal ou à une
faute de setup ; un proxy ne renouvelle aucun grant après fermeture.

configuration acquiert immédiatement une copie partagée du SteeringRecipe C++
par rgnSteeringRecipeShare. L'objet utilisateur peut ensuite fermer ; capture,
profil publié et phase préparée possèdent chacun leur durée de vie. Au plus
un handle capturé par builder, libéré au terminal, à la faute ou à close ; pas
de pin utilisateur durable, reconstruction depuis axes() ou copie des clés.
Les erreurs de fermeture conservent leur propriétaire pour un close explicite.
Les fautes d'admission wire sont exposées par PlanningException, sans fuite de
types d'erreur internes. Réentrance interceptée par un getter hôte reste une faute.

Les clés String extensibles et l'ordre/doublons des passes sont conservés.
Les enums intégrés sont traduits au terminal par rgnNavigationBuiltinKey depuis
les catalogues C++, sans copier leurs chaînes en Java. Les collections Java
sont figées sous plafonds avant croissance ; les caractères littéraux UTF-8
sont bornés, tandis que les enums n'ajoutent pas de caractères au setup JVM.
Le quota wire agrégé couvre tous les buffers du terminal ; les sous-codecs
gardent leurs plafonds. Quotas PMR capture/setup, tables et travail natifs sont
distincts des captures/encodages JVM, métadonnées fixes et payloads partagés.
Le wire compte la somme des tailles de segments demandées, hors padding et
métadonnées de l'arène/allocateur. Le rapport ne mesure ni RSS, ni toute la mémoire
du profil ou de l'hôte.

**Qualification ciblée du 10 novembre 2026, Windows et Linux x64 :**

| Portée | Résultat par OS | Preuve couverte |
| --- | --- | --- |
| ProfileCompositionContract direct + paquet | 2 tâches, 5 catégories chacune | Valeurs/ordre/couches, propriété/threads, permissions/versions, ressources/réentrance, effets Ground/Volume |
| Compatibilité JVM directe et paquet | 15 tâches distinctes | Sections, profils/requêtes/mouvements, owners, recettes/phases, steering et parités C/Java Ground/Volume/mixte |
| CTest du transport concerné | 23/23 | Quatre familles de profils/requêtes et contrats Ground/Volume/mixte, avec partage et catalogue ajoutés |

Les témoins préparent réellement des plans Ground/Volume et leur smoothing natif
ordonné, puis exécutent une phase observée sous le propriétaire existant après
fermeture de la recette d'origine, du builder et du profil. Les listes hôtes
modifiées après setter ne changent pas le catalogue sélectionné. Recette déjà
fermée, proxy expiré, mauvais thread, redéclaration/collision de section, clé
malformée, stratégie inconnue à l'utilisation, révision réutilisée et permission
absente restent refusés.

Sur le petit témoin déterministe routing/réparation + deux passes : travail
natif **217**, pic de conversion PMR **5 814 octets**, buffers wire du terminal
**1 030 octets**, identiques dans les quatre exécutions direct/paquet Windows/Linux.
Les trois bornes exactes passent, chacune diminuée d'une unité refuse sans
publication/retry. Les refus pré-natifs wire n'inventent pas de rapport natif ;
les autres conservent leur rapport détaillé dans PlanningException. Ces chiffres
décrivent ce témoin, sans recommandation de budget ni gain CPU/RSS annoncé.

Commandes de reproduction, en réutilisant les arbres et paquets existants :

~~~text
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure -R "^rgn[.]java-((profile-steering|profile-request|section-request|movement-request)-[^ ]+|(ground|volume|mixed)-contract)$"
gradlew :rgn-java-bindings:generateFfm -Prgn.jextract=<outil-local-25> --offline --no-daemon
gradlew :rgn-java-bindings:testProfileCompositionJava :rgn-java-bindings:testProfileCompositionPackage -x :rgn-kernel:buildNative -x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm --offline --no-daemon
~~~

Les quinze régressions JVM sont testSectionRequestJava/Package,
testProfileRequestJava/Package, testMovementRequestJava/Package,
testProfileOwnerJava/Package, testSteeringRecipePhaseJava/Package,
testProfileSteeringJava/Package et testGroundParityJava/testVolumeParityJava/
testMixedParityJava, avec le même préfixe :rgn-java-bindings: et les mêmes exclusions
de rebuild déjà effectué. Sous Linux : JAVA_HOME du JDK 25 et
--project-cache-dir build/gradle/root/cache ; sous Windows : gradlew.bat et le
PATH MinGW avant la compilation/CTest. Les paquets sont réinstallés à leur place,
sans copie SDK par essai. Le warning VM Linux provient du test négatif qui tente
délibérément de charger le JAR comme bibliothèque ; il ne qualifie pas un défaut ELF.

FFM généré/compilé sur les deux OS. Deux exports additifs, layouts ABI 5 inchangés ;
pas de fallback vers une ancienne bibliothèque dépourvue des nouveaux symboles.
Format C++ clang-format 22.1.8 write/check : 463 fichiers, aucun écart ; Java :
19 fichiers modifiés sélectionnés, format 22.1.8 mode Java, tokens préservés et
idempotence contrôlée. Nommage clang-tidy 22 : quatre unités et cinq chemins
modifiés parsés, zéro diagnostic, aucun modifié non parsé ; 419 autres chemins
hors de cet audit. Les algorithmes kernel n'ont pas changé, donc pas de nouveau
rejeu kernel, Studio/Paper, sanitizer ou FlameGraph dans cette unité.

**Limites restantes.** Ce témoin qualifie ces sous-chaînes et leurs consommateurs,
pas le grand DSL entier. Corps/mouvements/domaines, steering/gardes détenues,
conditions, évitement/reprise et ouverture agent/monde/but restent à composer
dans T172, d'abord en C++ puis en Java. L'injection publique de factories et la
granularité complète de ConfigurationStatus au transport restent des écarts U25.
Le backlog global reste 17/22. Licences, intégrations, FlameGraph et édition
steering utilisateur préservés.


<a id="native-profile-steering-subchain"></a>

## Steering fluent du profil C++ — T172 P34, premier raccord

NavigationProfileBuilder expose maintenant le même profil par une sous-chaîne
steering(settings).recipe(sharedRecipe).avoidance(settings).end(). Le raccord
passe ces trois blocs existants à NavigationConfigurationInput::resolveProfile,
sans nouveau registre, résolveur, protocole d'autorité ou calcul de steering.
[Décision avant code, alternatives et quatre sources indépendantes](architecture.md#native-profile-steering-subchain).

~~~cpp
rgn::NavigationProfileBuilder explorer{
    capturedInput, profileRevision, effectiveRevision,
    compositionLimits, setupWork, setupMemory};
auto built = explorer
    .steering(steeringSettings)
        .recipe(sharedRecipe)
        .avoidance(avoidanceSettings)
        .end()
    .build(resolutionLimits, resolutionWork, resultMemory);
~~~

Les réglages et ressources sont fournis par l'hôte. Les valeurs fixes sont
copiées immédiatement ; recipe partage le payload immuable existant. La recette
et l'évitement peuvent être remplacés avant terminal ; une deuxième déclaration
de settings, une collision avec un bloc de profil capturé (même égal), un physique
invalide ou un setter après terminal refuse. common/profile/effective et les
origines restent séparés ; aucun droit de remplacement par requête n'est ajouté.
Le proxy emprunte son parent nommé ; l'accès sur parent temporaire est supprimé.
Le propriétaire PMR de la recette doit survivre à tous ses partages.

**Qualification Windows MinGW et Linux GCC x64 : 28 contrôles distincts par OS.**
Les cinq catégories navigation-profile-fluent existantes sont étendues :

- Composition : trois blocs/origines, réglages copiés, remplacement explicite,
  quota voisin zéro, aucune nouvelle clé/passe pour la recette partagée.
- Propriété : recette temporaire, destruction de l'input et du builder, mémoire
  source/setup libérée, puis retrait du dernier payload avec le dernier profil.
- Permissions : trois collisions égales, réglages invalides, déclaration doublée,
  proxy expiré et requête non autorisée ; aucune publication partielle.
- Ressources : bornes setup/PMR/terminal exactes puis une unité de moins, refus
  atomique sans grant renouvelé ; réentrance pendant le retrait du dernier payload
  d'une recette remplacée, sans fuite ni modification du parent pendant mutation.
- Consommateurs : routing et smoothing Ground/Volume continuent à utiliser le
  profil enrichi. Le témoin steering-execution-configured-recipe prépare des
  phases multi-axes sol/volume, puis observe arrivée et continuation sous la même
  autorité après libération des sources. Les validations hôtes restent requises.

Les autres contrôles sont douze régressions navigation-profile, cinq capture et
quatre configuration de recette ; le témoin physique ci-dessus et le consommateur
public C++20 kernel-build-contract complètent les cinq catégories principales.
Ce consommateur utilise le chaînage natif pour ses réglages, puis appelle les
services réels via RGN::Kernel dans le même arbre configuré. Cette unité ne
reteste pas une installation indépendante ; aucun SDK n'a été copié.

Le petit témoin steering/recette/évitement donne sur les deux OS : **4 crédits
setup, pic PMR composition 760 octets, 17 crédits de terminal**, zéro nouveau
caractère de clé et zéro passe. Capture et création de recette sont préparées
avant ces compteurs ; leur travail/payload, le contrôleur quota, allocations
standard, upstream et métadonnées sont distincts. Ce n'est pas une mesure RSS.
Le bloc fixe grossit de 344 octets par rapport à P32 : le témoin deux passes
conserve 63 crédits setup, 111 au terminal et cinq allocations setup/résultat,
avec 860 octets résidents et 900 au pic, au lieu de 516/556. Aucun gain CPU/RSS
annoncé ; aucune hausse implicite des plafonds pour absorber ce coût.

Commandes, arbres/caches déjà configurés réutilisés :

~~~text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.navigation-profile-contracts rgn.configuration-capture-contracts rgn.navigation-steering-recipe-contracts rgn.steering-execution-contracts rgn.kernel-build-contract
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure -R "^rgn[.](navigation-profile-.*|configuration-capture-.*|navigation-steering-recipe-.*|steering-execution-configured-recipe|kernel-build-contract)$"
~~~

Les 27 premiers contrôles et le consommateur public ont été exécutés séparément.
Les compteurs sont lus dans le log CTest existant, sans nouveau rapport/copie.
Format clang-format 22.1.8 write/check : 463 fichiers, aucun écart final.
Nommage clang-tidy 22 : quatre unités, cinq chemins modifiés parsés, zéro diagnostic,
aucun modifié non parsé ; 395 autres chemins hors de cet audit. L'édition utilisateur
steering reste inchangée et exclue du commit. Licences, intégrations et FlameGraph
préservés ; pas de campagne Studio/Paper, sanitizer ou mesure CPU dans cette unité.

**Limites.** Le contrat est natif ; sa nouvelle sous-chaîne C/Java reste à raccorder.
Les champs de configuration Java existants ne prouvent pas ce nouveau vocabulaire.
SteeringGuards possède déjà un programme, mais SteeringSelection emprunte encore
ses choix et observations par appel : aucun programme durable de profil n'est
prétendu ici. Les gardes, les autres chaînes et le contrôle complet restent dans
T172 ; backlog global 17/22. Aucun changement de layout C/FFM ou d'ABI Java dans
ce premier raccord, et aucun résultat Java P33 n'est réinterprété comme sa preuve.


<a id="profile-composition-reentrancy"></a>

## Rapport de composition non écrit après réentrance — correction P34

Un appel Compose depuis un callback natif est refusé par CallGuard avant de
modifier les sorties. La façade Java lisait pourtant le rapport initialisé à
zéro et comparait son statut READY au retour REENTRANT, transformant le refus
attendu en LinkageError. Le défaut est reproduit dans ProfileCompositionContract :
une validation de phase rappelle le terminal d'un autre builder et conserve
l'exception ; l'assertion attendue échoue avec « RGN composition status/report mismatch ».

NativeNavigationProfile traite désormais REENTRANT avant de décoder le rapport.
La PlanningException expose ce statut avec zéro crédit natif et aucun rapport
de composition inventé ; la phase extérieure reste valide. Le même témoin
conserve ses cinq catégories de valeurs/propriété/permissions/ressources/physique.
Deux tâches ciblées par OS, testProfileCompositionJava et
testProfileCompositionPackage, passent sur Windows/Linux avec les produits
natifs déjà construits, sans rebuild kernel/FFM ni nouvelle copie SDK. Les
répertoires de paquets existants sont réutilisés. Format Java clang-format 22.1.8
sur les deux fichiers changés, tokens conservés et résultat idempotent.

Cette correction de lecture ne qualifie pas le raccord de steering C/Java en
cours. Elle préserve le contrat C de sorties intactes sur réentrance, l'ABI et
les algorithmes natifs ; aucun résultat de performance ou nouvelle qualification
Studio/Paper n'en découle.


<a id="fluent-profile-sections-binding"></a>

## Sous-chaîne de steering C++ exposée en C/Java — T172 P34

La sous-chaîne native est reflétée par NavigationProfile.Builder.steering,
ProfileSteering.recipe/avoidance/end. Les réglages utilisent les records existants
NavigationSections.SteeringSettings et Avoidance ; aucune copie d'algorithme,
projection ORCA ou validation physique n'est ajoutée en Java.
[Décisions avant code, alternatives et trois travaux indépendants](architecture.md#fluent-profile-sections-binding).

L'export additif rgnNavigationProfileComposeSections reçoit RgnNavigationSections
pour les ajouts fluents, en plus de la capture options.configuration. Il réutilise
createProfile/resolve/composeProfile et readNavigationSections, puis appelle le
proxy C++ avant son terminal. Aucun merge Java n'efface une collision. Les
familles d'ajouts non raccordées sont UNSUPPORTED, recette/évitement sans settings
sont INVALID, null/vide n'ajoute rien. Les DTO et layouts ABI 5 restent inchangés.
Compose historique délègue au même calcul, et Java continue à l'utiliser quand
aucun ajout n'est demandé. Aucun fallback sur un ancien comportement si le nouveau
symbole manque ; les entrées historiques restent utilisées et qualifiées.

Fragment, avec tous les réglages, ressources et mouvements fournis par l'hôte :

~~~java
try (var builder = NavigationProfile.profile(compositionSettings)) {
    builder.movements(catalogue, selection)
        .routing(commonSearch)
        .execution(commonExecution)
        .limits(commonLimits);
    var steering = builder.steering(profileSteering)
        .recipe(hostRecipe)
        .avoidance(profileAvoidance);
    hostRecipe.close(); // Le builder détient déjà une acquisition native indépendante.
    try (var explorer = steering.end().resolve(catalogueRevision)) {
        // Préparer une phase avec les observations courantes et l'hôte physique.
    }
}
~~~

Le builder conserve au plus deux acquisitions fixes : recette capturée et recette
fluente, même lorsqu'elles causeront ensuite une collision native. Remplacement =
acquisition avant publication et retrait de la précédente. Utilisateur, builder,
profil et phase ont leurs durées de vie indépendantes ; aucune nouvelle table
ou copie de clés du payload partagé. Chaque capacité est empruntée pendant tout
l'encodage/appel. Les deux retraits sont tentés à la faute, au terminal ou à close.
Une fermeture refusée conserve son propriétaire pour close explicite. La cause
initiale reste primaire, les fermetures refusées sont rattachées comme exceptions
secondaires ; un
résultat publié avant une faute de fermeture est retiré avant propagation.

**Windows/Linux x64 : 23 contrôles C et 17 tâches JVM distinctes par OS**, après
rebuild des sept cibles C directement concernées et génération FFM sur les deux
OS. Les tâches JVM sont les quinze régressions de P33 (sections/requêtes/owners/
recettes/steering et parités Ground/Volume/mixte), plus ProfileCompositionContract
en direct et paquet. Les paquets existants sont réinstallés à leur place ; aucune
copie SDK, campagne générale ou lancement Studio/Paper.

Les cinq catégories existantes sont enrichies :

- Valeurs/couches : remplacement de recette, voisin zéro, retour au même parent,
  trois origines profile, versions et héritage inchangés. Le C garde aussi un
  passage par Compose historique pour le même ensemble de champs capturés.
- Propriété : fermeture de la recette source juste après setter, profils et
  builders fermés avant exécution, deux capacités indépendantes conservées.
- Permissions/collisions : trois blocs égaux déclarés dans les deux entrées
  restent INVALID ; aucune autorisation de requête n'est créée. C refuse aussi
  les autres familles d'ajouts et les combinaisons incomplètes, sans les ignorer.
- Ressources/refus : quotas exacts puis une unité de moins, wire des nouveaux
  descripteurs inclus dans le même allocator agrégé, faute de setup scellée.
  Dans un callback natif, deux fermetures sont refusées : le refus initial reste
  REENTRANT, les deux causes sont conservées, puis close explicite réussit hors
  callback sans rouvrir le builder ou renouveler le grant.
- Réalisation : quatre cas sol/volume avec/sans voisin préparent des phases
  physiques. L'absence d'observation requise refuse avant effet ; un voisin
  indépendant réduit réellement la vitesse admise. L'hôte intègre et confirme
  l'arrivée après fermeture des propriétaires de setup. Routing et smoothing
  continuent aussi à préparer leurs plans Ground/Volume.

Témoin Java routing/réparation + deux passes + steering/évitement : **223 crédits
natifs, 6 158 octets au pic de conversion, 1 262 octets wire**, identiques dans
les quatre exécutions direct/paquet Windows/Linux. Le témoin C composé donne
**333 crédits, pic agrégé 6 414, capture 4 872, setup 918 octets** sur les deux OS.
Ces compteurs décrivent leurs fixtures et phases distinctes, hors métadonnées
standard/VM, payloads déjà partagés et coût hôte ; ni RSS ni budget recommandé.
Aucun gain CPU/RSS ou diminution d'allocations n'est annoncé.

Reproduction : commandes C/FFM des unités précédentes, puis les 17 tâches JVM
listées dans java-profile-subchains avec les mêmes exclusions de rebuild déjà
fait ; inclure generateFfm après changement d'export, avec l'outil 25 local.
Les arbres Windows/Linux existants sont réutilisés. Le warning Linux de chargement
du JAR provient toujours du test négatif de package, pas d'une correction ELF.

Format C++ clang-format 22.1.8 write/check : 463 fichiers, zéro écart. Java : sept
fichiers changés sélectionnés, cinq formatés, idempotence/tokens et imports vérifiés.
Nommage clang-tidy 22 : trois unités, cinq chemins changés parsés, zéro diagnostic,
aucun changé non parsé ; 421 autres chemins hors de cet audit. Les algorithmes
kernel n'ont pas changé dans ce raccord ; ses 28 contrôles P34 natifs ne sont pas
rejoués. Steering utilisateur, intégrations, licences et FlameGraph préservés.

Les gardes persistantes du profil, les autres chaînes et les contrôles avancés
U25 restent ouverts. Le test de conditions existantes ne transforme pas les
spans d'observations en programme durable. Le backlog global reste 17/22.

<a id="owned-steering-program"></a>
### Programme natif possédé de steering — T172 P35a

Le 10 novembre 2026, U06/U19/U25 : `SteeringProgramBuilder` et `SteeringProgram`
composent les gardes/recettes possédées, avec observations fraîches et sélection
par le noyau existant. [Contrat](kernel.md#owned-steering-program),
[décision, alternatives et quatre sources](architecture.md#owned-steering-program).
Les arbres Windows/Linux existants sont réutilisés ; aucun SDK/report/profil créé.

16 contrôles natifs distincts passent **sur chacun des deux OS** :

1. `steering-program-composition` : première branche vraie, seuil inclusif,
   fallback, forêt vide avec fallback explicite, résultats A/B comparés aux
   vrais calculs seek/arrive, aucune allocation au bind.
2. `steering-program-conditions` : gardes imbriquées all/negate, données de
   branche inactive absentes, refus choisi sans fallback, capacités encore
   contrôlées par le registre, clés non remplaçables, forme de table, états non
   finis, cardinalité/fallback et sources déplacées refusés.
3. `steering-program-ownership` : acquisitions avant fermeture des sources,
   destruction builder/grant/registre, snapshots indépendants, copies/moves et
   inspections possédées, programme détruit avant consommation du snapshot,
   libération complète au dernier propriétaire.
4. `steering-program-resources` : mémoire/travail exacts puis un de moins,
   quota de choix incluant fallback, injection de chacune des quatre allocations
   du fixture, réentrance puis exception conservant le premier refus, erreur
   upstream explicite, branche/travail rapportés au refus et bind sans allocation
   même avec les deux upstreams refusants.
5. `steering-execution-owned-program` : Ground et Volume, phase admise puis
   branche différente sur l'observation mobile fraîche, même grant/autorité et
   consommation cumulée ; arrivée observée après fermeture programme/configuration/
   builder. Collision de la phase choisie refusée avant effet, un seul sweep.

S'ajoutent cinq `steering-recipe-*`, cinq `steering-guard-builder-*` et
`steering-execution-configured-recipe` : onze régressions directement concernées.
Le nouveau test physique échouait initialement en Volume : sa cible était
parallèle au mur du modèle hôte. Sa direction est maintenant `cross(axis, arm)`,
comme la normale du mur ; aucun changement d'algorithme ou assouplissement du
contrôle. Les deux catégories physiques Windows ont passé après ce correctif ;
les quatorze autres contrôles ne sont pas modifiés. Linux passe les seize finaux.

Commandes (Windows : cmake/ctest installés, PATH du MinGW CLion configuré ;
Linux : mêmes commandes dans WSL, chemins relatifs ci-dessous) :

```text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.steering-program-contracts rgn.steering-recipe-contracts rgn.steering-guard-builder-contracts rgn.steering-execution-contracts
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> -R "^rgn[.]steering-(program-|recipe-|guard-builder-|execution-(owned-program|configured-recipe)$)" --output-on-failure --parallel 2
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> -R "^rgn[.]steering-(program-resources|execution-owned-program)$" -V
```

Compteurs du fixture à deux choix, identiques Windows/Linux : setup **4 crédits**,
table/bloc partagés **152 octets résidents**, **168 au pic**, quatre allocations
upstream incluant le contrôleur ; bind keyless sélectionnant la première racine
**4 crédits**, **zéro allocation**. Les octets annoncés excluent gardes/recettes
héritées, contrôleur et métadonnées upstream ; ce n'est pas la mémoire totale
d'un agent. Pas de mesure CPU/RSS, de gain de débit ou de benchmark général.

clang-format **22.1.8**, write puis check : **466 fichiers possédés**, zéro écart.
clang-tidy 22 sur les trois unités modifiées, avec leurs six chemins C++/headers
changés parsés : zéro diagnostic, aucun changé non parsé ; **425 autres chemins**
hors de cet audit ciblé. Le premier essai d'audit précédait la régénération de la
base Linux et a refusé ses deux unités absentes ; l'audit final utilise la base
réellement régénérée. Répertoire temporaire d'audit vérifié avant nettoyage.
Steering utilisateur conservé avec SHA256
`611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE`.

Les gardes/recettes héritées restent soumises à leurs upstreams et les grants à
leur usage sérialisé. Aucun profil ne possède encore le programme ; pas de
nouveau binding C/Java, de test Studio/Paper, de sanitizer ou FlameGraph sur ce
lot de composition. Les calculs de steering et l'autorité physique ne changent
pas. Raccord profil, transport et autres sous-chaînes T172 ouverts ; backlog 17/22.

<a id="profile-steering-program"></a>
### Programme conditionnel imposé par le profil natif — T172 P35b

Le 10 novembre 2026, U06/U19/U25 : un même bloc natif steeringChoice détient
recette fixe ou programme immuable. Résolveur, captures, builder fluent,
préférence et préparation/continuation physiques appliquent ce choix sans
protocole d'autorité supplémentaire. [Contrat](kernel.md#profile-steering-program),
[décision et sources](architecture.md#profile-steering-program).

**53 contrôles natifs distincts passent sur Windows et Linux**, dont cinq
catégories de ce raccord :

- `navigation-steering-recipe-program-resolution` : remplacement recette/programme
  common/profile/request, origine et révision, branches différentes sur des
  observations fraîches, refus des termes/composition isolés et des programmes
  déplacés même recouverts par une couche ultérieure.
- `...-program-permissions` : permission des paramètres insuffisante, choix entier
  remplaçable sous sa permission et élévation depuis une base refusée.
- `...-program-lifetime` : source/capture/builders/grant de setup fermés, programme
  toujours détenu par le profil ; setters recipe/program remplaçant une valeur,
  collision recette capturée versus programme fluent refusée atomiquement.
- `...-program-resources` : plafond des clés couvrant toutes les branches par
  métadonnée immuable, travail sélection/liaison/calcul cumulé, grant exact puis
  un de moins, refus sans préférence et index choisi conservé.
- `steering-execution-owned-program` : Ground et Volume, profil fluent réellement
  configuré, programme source fermé avant effets, branche initiale puis fallback
  sur observation mobile ; même autorité/grant jusqu'à l'arrivée après fermeture
  des propriétaires de configuration. Composition isolée/sélection ad hoc
  refusées avant résolution d'endpoint ; collision avant effet, un seul sweep.
  Une continuation isolée ne contourne pas le programme et conserve l'autorité
  engagée jusqu'à l'arrêt explicite observé.

Les 48 régressions directement concernées : 17 profils (cinq fluent inclus),
cinq captures, quatre configurations de recette fixe, quatre programmes de
famille, cinq recettes, cinq gardes, une composition via configuration, une
exécution à recette configurée, cinq continuations et le consommateur C++ public existant. Celui-ci
utilise RGN::Kernel dans l'arbre configuré, sans copie/install SDK indépendante.
Les injections et réentrances des captures/fluent/familles restent couvertes
par ces témoins ; pas de campagne générale des algorithmes ou du Studio.

```text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.navigation-profile-contracts rgn.configuration-capture-contracts rgn.navigation-steering-recipe-contracts rgn.steering-program-contracts rgn.steering-recipe-contracts rgn.steering-guard-builder-contracts rgn.steering-execution-contracts rgn.steering-axes-contracts rgn.kernel-build-contract
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> -R "^rgn[.](navigation-profile-|configuration-capture-|navigation-steering-recipe-|steering-(program-|recipe-|guard-builder-|axes-configuration$|execution-(owned-program|configured-recipe)$)|kernel-build-contract$)" --output-on-failure --parallel 2
```

Compteurs des mêmes fixtures, identiques Windows/Linux : bloc/table programme
**160 octets résidents, 176 au pic**, contre 152/168 avant sa métadonnée de clé
maximale ; setup **4 crédits**, quatre allocations, bind keyless **4 crédits**,
zéro allocation inchangés. Steering fluent : setup **4 crédits**, pic **768**
(avant 760), terminal **17**. Deux passes : **868/908** résidents/pic (avant
860/900), **63** crédits setup, **111** terminal, cinq allocations setup et cinq
publication inchangées. Ces octets excluent payloads hérités, contrôleurs et
métadonnées upstream ; aucun gain CPU/RSS ou de débit n'est revendiqué.

Les consommateurs C++ du binding sont migrés avec les types natifs. ABI C 5,
header public C, symboles/layouts wire et classes Java inchangés ; FFM généré
existant réutilisé. Les noms de wire steeringRecipe désignent toujours une
recette fixe. Le programme n'est pas encore exposé en C/Java.

Compatibilité : **23/23 C et 17 tâches JVM distinctes par OS**, direct/paquet,
passent après reconstruction des mêmes produits. Les commandes C sont celles
de fluent-profile-sections-binding ; les 17 tâches sont celles de
java-profile-subchains. Gradle réutilise le JDK 25, le package par OS et ses caches,
avec exclusions buildNative/generateFfm après compilation explicite. Aucun
nouveau SDK ou téléchargement. Le fixture JVM commun passe à **6190 octets de
pic natif** (avant 6158), **223 crédits et 1262 octets wire inchangés**, dans les
quatre exécutions direct/paquet Windows/Linux. Le warning Linux JAR chargé comme
bibliothèque vient toujours du contrôle négatif de package, pas d'un ELF fautif.

Revue finale : les refus tardifs après préparation conservent maintenant le
rapport déjà calculé (branche, travail, configuration), en supprimant toute
vitesse admise et en gardant les mêmes décisions d'arrêt/autorité. Après cette
seule correction locale, rebuild des mêmes produits, puis **sept catégories
physiques**, **cinq C profile-steering** et **quatre JVM de phases/continuation**
directes/paquet repassées par OS. Les autres contrôles de la première série
concernent les mécanismes inchangés par cet ajustement de diagnostic.

```text
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> -R "^rgn[.]steering-execution-(owned-program|configured-recipe|continuation-(ground|volume|refusals|receipts|permits))$" --output-on-failure --parallel 2
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> -R "^rgn[.]java-profile-steering-" --output-on-failure --parallel 2
```

Premier build Windows : assertion erronée sur le trait de copie non levante du
variant C++20, remplacée par les quatre traits de ses alternatives partagées.
Le [texte N4861](https://timsong-cpp.github.io/cppwp/n4861/variant.ctor) impose les
exceptions des alternatives, sans le noexcept du constructeur de copie ajouté
au draft courant. Windows et Linux compilent les assertions finales. Première
commande Gradle Windows refusée pour citation PowerShell de -Prgn.jextract ;
argument entièrement cité dans la commande valide, aucun rebuild/SDK de secours.

Nommage clang-tidy 22 : **14 unités**, les **20 chemins C++/headers modifiés**
parsés, zéro diagnostic, aucun changé non parsé ; **372 autres chemins** hors
audit ciblé. Répertoire temporaire vérifié avant nettoyage. Le steering
utilisateur conserve SHA256
`611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE`.
L'unité de continuation a été auditée à nouveau après l'ajustement final : zéro
diagnostic, aucun chemin changé non parsé. Format write/check 22.1.8 : 466
fichiers possédés, zéro écart après formatage.
Pas de sanitizer/Studio/Paper/FlameGraph ou qualification générale du DSL dans
ce lot de composition. Transport du programme, autres chaînes et backlog global
17/22 restent ouverts.

<a id="steering-observation-acquisition"></a>
### Acquisition de la seule branche choisie — T172 P35c1

Le 10 novembre 2026, U06/U19/U25 : SteeringObservationSource et
SteeringProgramQuery complètent le contrat natif avant le transport du programme.
[Contrat](kernel.md#steering-observation-acquisition),
[décision et quatre sources indépendantes](architecture.md#steering-observation-acquisition).
Le source reçoit la recette choisie après une seule sélection et retourne son
binding possédé ; le kernel vérifie identité/forme, erreurs et consommation réelle.

**57 contrôles natifs distincts passent par OS**, Windows et Linux, dont cinq
catégories de ce lot :

1. `steering-program-query-order` : une seule acquisition de la première branche
   vraie ou du fallback, seuil inclusif, même vitesse que l'entrée par table et
   vrais calculs seek/arrive. Métadonnée de cardinalité/observation invalide :
   aucun callback, aucune lecture/demande d'une branche inactive.
2. `...-query-validity` : recette étrangère avec les mêmes clés, ready sans
   binding, refus avec binding, statut inconnu et données choisies manquantes
   refusés avec index conservé. Une query ne remplace pas une recette fixe.
3. `...-query-ownership` : programme source retiré pendant acquire, input et
   targetMotion sur le stack du callback, copie/move du résultat après retour.
   Le snapshot survit ; son observation expirée reste refusée, sans retimestamp.
4. `...-query-resources` : rapport de travail du source volontairement faux,
   grant exact puis un de moins, dispatch réservé avant appel, épuisement ignoré
   malgré un binding ready, exceptions bad_alloc/autre contenues et débitées.
   Le chemin avec source de test n'alloue pas sur l'upstream refusant.
5. `steering-execution-owned-program` : mêmes profils Ground/Volume, entrée par
   table ET par source, une acquisition initiale puis une en continuation sur
   une autre branche, même grant/autorité et arrivée observée. Le source est
   détruit avant règlement de la phase préparée. Collision/sélection ad hoc/
   contournement isolé restent refusés ; réentrance du builder et monde changé
   pendant acquire ne publient ni endpoint ni owner ni retry.

Les 52 autres catégories sont les régressions directement concernées du lot
précédent : profils/captures, recette/programme/guard de famille, préférences via
configuration, continuations et consommateur C++ public. Le scope demeure ciblé,
pas une campagne générale du kernel/Studio/Paper.

```text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.navigation-profile-contracts rgn.configuration-capture-contracts rgn.navigation-steering-recipe-contracts rgn.steering-program-contracts rgn.steering-recipe-contracts rgn.steering-guard-builder-contracts rgn.steering-execution-contracts rgn.steering-axes-contracts rgn.kernel-build-contract
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> -R "^rgn[.](navigation-profile-|configuration-capture-|navigation-steering-recipe-|steering-(program-|recipe-|guard-builder-|axes-configuration$|execution-(owned-program|configured-recipe|continuation-(ground|volume|refusals|receipts|permits))$)|kernel-build-contract$)" --output-on-failure --parallel 2
```

Le type d'entrée C++ consommé par le transport change, sans changer le header
public C, ABI 5, ses layouts/symboles ou Java. Les mêmes produits ont été
reconstruits : **23/23 C et 17 tâches JVM distinctes par OS passent**, direct et
paquet réutilisé. FFM existant réutilisé ; exclusions buildNative/generateFfm
après build C++ explicite, caches/JDK 25 existants et mode offline. Commandes et
liste des tâches : profile-steering-program/java-profile-subchains. Le warning
Linux de chargement du JAR est le contrôle négatif de package déjà décrit.

Compteurs identiques Windows/Linux : fixture query à trois choix/deux racines,
première branche, **6 crédits réels**, dont le crédit de dispatch additionnel
par rapport à la table correspondante ; **zéro allocation** par cette acquisition
de test. Son bind de recette est inclus dans les crédits, contrairement aux
coûts arbitraires d'un autre source qui devront être débités en plus. Le fixture
précédent à deux choix/une racine conserve **4 crédits** au bind par table,
programme **160 octets résidents / 176 au pic**, setup 4 crédits/quatre allocations.
La compatibilité JVM conserve **223 crédits, pic natif 6190, wire 1262** dans les
quatre exécutions de composition (direct/paquet Windows/Linux). Ces chiffres ne bornent
pas tous les payloads hérités ni le code d'un source externe ; pas de gain CPU/RSS
ou de débit revendiqué sans mesure comparative.

clang-format 22.1.8 write/check : 466 fichiers possédés, zéro écart. Nommage
clang-tidy 22 : trois unités, **six chemins C++/headers changés parsés**, zéro
diagnostic, aucun changé non parsé ; **425 autres chemins** hors audit ciblé.
Le dernier commentaire du contrat public a été formaté sans changer les tokens
C++ du runtime. Répertoire temporaire d'audit vérifié avant nettoyage.
Steering utilisateur conservé avec SHA256
`611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE`.

Pas de nouveau contrat C/Java du programme, d'upcall Java de ce source, de
qualification GUI/Paper/sanitizers/FlameGraph ou de DSL complet déduits de ces
tests. L'appelant maintient sources/upstreams vivants et respecte leur contrat
de sérialisation/travail/mémoire. Les gardes Java restent des données, pas un
handle natif. Transport/owners/exposition des programmes toujours ouverts ;
objectif global et backlog 17/22 inchangés.


<a id="steering-program-transport"></a>
## Owner C du programme et préférence acquise — T172 P35c2a

U06/U19/U25 : exposer le programme C++ déjà possédé sans réimplémenter son
évaluation en Java. [Contrat](kernel.md#steering-program-transport),
[décisions, alternatives et quatre sources indépendantes](architecture.md#steering-program-transport).
Les types/symboles du programme sont additifs ; ABI 5 et ses anciens layouts
restent inchangés. Les bibliothèques ABI 5 plus anciennes ne fournissent pas
nécessairement les nouveaux symboles.

Qualification Windows et Linux du 10 novembre 2026, mêmes arbres et paquets
réutilisés : **57/57 natifs, 35/35 C et 22 tâches JVM distinctes par OS passent**.
Les cinq catégories C nouvelles sont :

- axes : compteurs/axes/nœuds inspectés, absence indexée, fallback seul ;
- acquisition : branches conditionnelles dans l'ordre, un seul callback,
  même préférence que la composition native explicite, réentrance refusée ;
- validity : forêt incorrecte, cardinalité et recette contradictoires, erreurs
  status/issue exactes et index conservé même avant epoch, statut inconnu ;
- resources : quatre plafonds setup exacts puis un de moins, grant runtime
  exact puis insuffisant, coût externe excessif et deux familles d'exceptions ;
- ownership : recettes et nœuds sources retirés, partage puis fermeture de
  l'owner original, calcul restant valide et refus sur thread étranger.

Les cinq catégories existantes de steering-guard-builder sont étendues pour
forest/capture : même table de vérité, capture immédiate avant build, validation
commune, ajout fluide après une forêt, exact/insuffisant, trois injections
d'allocation avec libération totale et réentrance suivie d'exception.
Les 52 autres natifs ciblent les consommateurs directs : programmes/recettes,
profils/captures, autorité/continuations et consommateur public. Les 30 autres C
couvrent recettes, guards/steering/phases, sections/profils/requêtes et ouvertures
Ground/Volume/mixte. Pas de campagne globale Studio/Paper.

Commandes (CMake/CTest configurés et PATH du compilateur MinGW sous Windows) :

~~~text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.navigation-profile-contracts rgn.configuration-capture-contracts rgn.navigation-steering-recipe-contracts rgn.steering-program-contracts rgn.steering-recipe-contracts rgn.steering-guard-builder-contracts rgn.steering-execution-contracts rgn.steering-axes-contracts rgn.kernel-build-contract
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.](navigation-profile-|configuration-capture-|navigation-steering-recipe-|steering-(program-|recipe-|guard-builder-|axes-configuration$|execution-(owned-program|configured-recipe|continuation-(ground|volume|refusals|receipts|permits))$)|kernel-build-contract$)"
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2 --target rgn_java_steering_program_contract rgn_java_steering_recipe_contract rgn_java_steering_contract rgn_java_steering_phase_contract rgn_java_profile_steering_contract rgn_java_section_request_contract rgn_java_profile_request_contract rgn_java_movement_request_contract rgn_java_contract rgn_java_volume_contract rgn_java_mixed_contract rgn_java_profile_layout
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]java-(steering-(program-|recipe-|contract$|phase-contract$)|profile-steering-|section-request-|profile-request-|movement-request-|ground-contract$|volume-contract$|mixed-contract$)"
~~~

FFM régénéré puis compileJava sur les deux OS avec jextract/JDK 25 locaux,
offline, sans buildNative implicite. Les 22 tâches JVM sont les 17 de
steering-observation-acquisition, plus testSteeringRecipeJava/Package,
testSteeringCompositionJava/Package et testSteeringJava. Cette dernière est
l'entrée existante plus large de steering ; aucun passage général du projet
n'est déduit de cet agrégateur. Les commandes Gradle excluent buildNative
kernel/binding et generateFfm uniquement après leurs exécutions explicites.
Le même installBindingNative/packageBinding remet à jour le paquet existant,
sans copie SDK par essai. Le warning Linux du JAR reste son chargement
négatif délibéré décrit précédemment.

Sondes temporaires C11/Java compilées puis nettoyées sous build/gradle/validation,
chemins canoniques contrôlés avant retrait : comparaison de **tous les 29 offsets**,
tailles et alignements des quatre nouveaux records, direct ET paquet sur les
deux OS. Résultats identiques :

| Record | Taille | Alignement | Offsets dans l'ordre déclaré |
| --- | ---: | ---: | --- |
| RgnSteeringProgramInput | 96 | 8 | 0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88 |
| RgnSteeringProgramReport | 72 | 8 | 0, 8, 16, 24, 32, 40, 48, 56, 64, 68 |
| RgnSteeringProgramInfo | 32 | 8 | 0, 8, 16, 24 |
| RgnSteeringProgramObservations | 24 | 8 | 0, 8, 16 |

Les downcalls générés créent deux recettes puis le programme, ferment les recettes,
mutent les nœuds d'entrée, partagent le programme et ferment son premier handle.
Un vrai upcall FFM reçoit alternativement les branches natives support/fallback
et le crédit, fournit leurs données seek/arrive et retourne un refus missing-data
avec issue exacte. Préférences réelles, un appel choisi, index au refus et
destruction réentrante refusée sont vérifiés ; toutes les exceptions Java restent
contenues dans l'upcall. Sous Windows, la JVM du paquet n'a que System32 au PATH.
Ce test brut de transport n'est pas la future façade publique Java du programme.

Les sondes des layouts ABI 5 antérieurs et des sept records de composition
conservent leurs valeurs ; le downcall existant de composition refuse un input
invalide avec sorties remises à zéro, direct/paquet Windows/Linux.

Compteurs comparables, identiques sur les deux OS : fixture C à trois choix/deux
racines, setup **18 crédits**, pics gardes **240 octets**, programme **224**,
conversion **96**, handle fixe **24** ; préférence choisie **34 crédits** incluant
les trois crédits externes déclarés du callback. La capture native de cinq nœuds
consomme **13 crédits**, pic **384 octets**. Ces valeurs n'incluent pas les
recettes héritées, métadonnées allocateur, stockage/CPU hôte ni RSS. Aucune
amélioration CPU/débit globale ou borne sur un callback arbitraire n'est revendiquée.

clang-format 22.1.8 write/check : **469 fichiers possédés, zéro écart**.
Nommage clang-tidy 22 : cinq unités, **neuf chemins changés parsés**, zéro
diagnostic et aucun changé non parsé ; **420 autres chemins** hors audit ciblé.
git diff --check conforme. Steering utilisateur conservé avec SHA256
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

La façade Java du programme, ses couches/profils C/Java et leur préparation/
continuation physique acquise restent ouverts dans P35c2. Pas de nouvelle
qualification GUI/Paper/sanitizers/FlameGraph ou du DSL complet déduite de ce lot.
Objectif global actif ; backlog 17/22 inchangé.


<a id="profile-steering-choice-transport"></a>
## Programme dans les profils C — T172 P35c2b

U04/U06/U19/U25 : [choix et couches natives exposés](kernel.md#profile-steering-choice-transport)
sans autre résolveur. [Décisions, alternatives, quatre sources indépendantes](architecture.md#profile-steering-choice-transport)
revérifiées avant code. Deux DTO et trois exports additifs, aucun ancien layout
ABI 5 modifié. Les anciens exports délèguent aux mêmes helpers avec choix absent.

Le 10 novembre, **40/40 C et 19 tâches JVM distinctes par OS passent**,
Windows et Linux. Cinq catégories nouvelles profile-steering-program :

- layers : programme commun, remplacement entier par recette du profil capturé,
  programme dans la sous-chaîne native, choix de profil héritant des settings
  communs, absence, origines et snapshot de réparation ;
- permissions : même bit externe/native, changement physique interdit sous une
  permission de choix, requête recette/programme entière et héritage, parents
  immuables, snapshots ordinaire/réparation cohérents, record vide/double,
  collisions anciennes/nouvelles et révision de réparation obligatoire ;
- ownership : sources programme/recettes fermées, héritage puis parent fermé,
  inspection conservée après fermeture du dernier profil, thread étranger
  refusé avec sorties effacées et fermeture interdite ;
- resources : setup travail/octets exacts puis un de moins, requête exacte puis
  crédit insuffisant, aucune publication sur échec et restauration explicite ;
- consumers : inspection ancienne entièrement effacée au refus, programme
  inspecté exécutant les vraies gardes et préférences, inspection/destruction
  réentrantes refusées avec sorties intactes ; phase physique de recette fixe
  réellement préparée, puis intent isolé sur programme refusé sans résolution
  locomotrice/validation ni owner d'exécution.

Les 35 autres C sont les régressions ciblées du transport précédent :
sections/profils/requêtes, owners recette/programme, steering/phases et ouvertures
Ground/Volume/mixte. Aucun code du kernel changé et aucune campagne native,
Studio ou Paper relancée pour ce lot de transport.

~~~text
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2 --target rgn_java_profile_steering_program_contract rgn_java_steering_program_contract rgn_java_steering_recipe_contract rgn_java_steering_contract rgn_java_steering_phase_contract rgn_java_profile_steering_contract rgn_java_section_request_contract rgn_java_profile_request_contract rgn_java_movement_request_contract rgn_java_contract rgn_java_volume_contract rgn_java_mixed_contract rgn_java_profile_layout
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]java-(steering-(program-|recipe-|contract$|phase-contract$)|profile-steering-|section-request-|profile-request-|movement-request-|ground-contract$|volume-contract$|mixed-contract$)"
~~~

FFM régénéré puis compilé Windows/Linux avec jextract/JDK 25 locaux, offline.
Les 19 tâches JVM sont les 17 de steering-observation-acquisition, plus
testSteeringRecipeJava et testSteeringRecipePackage : consommateurs directs
profils/sections/requêtes, propriétaires, partage de recettes, composition,
phases et parités de domaines. Les builds natifs sont exécutés explicitement,
puis exclus de Gradle ; generateFfm exclu seulement après sa vraie génération.
Les paquets existants sont remis à jour, pas copiés à chaque essai. L'agrégateur
plus large testSteeringJava n'a pas été relancé pour ce lot.
Le warning Linux du JAR reste le test négatif décrit dans les lots précédents.

Sondes temporaires C11/Java sous build/gradle/validation, nettoyées après
contrôle canonique : tailles/alignements/tous les offsets des deux nouveaux
records ET des quatre précédents, **35 offsets** identiques, direct/paquet
Windows/Linux. Les nouveaux résultats sont :

| Record | Taille | Alignement | Offsets dans l'ordre déclaré |
| --- | ---: | ---: | --- |
| RgnSteeringChoice | 16 | 8 | 0, 8 |
| RgnNavigationSteeringLayers | 32 | 8 | 0, 8, 16, 24 |

Les trois nouveaux downcalls FFM sont réellement exercés : création d'un profil
avec programme commun, inspection partageant l'owner et requête de remplacement
avec origine request. L'ancien inspecteur refuse avec scalaires/vues effacés.
Le handle inspecté donne encore une préférence native après fermeture du profil.
La sonde réexerce le programme conditionnel et son upcall de données ; elle
n'introduit aucun choix de branche Java. Sous Windows, la JVM du paquet utilise
un PATH réduit à System32. Les layouts ABI 5 antérieurs/sept records de
composition et leur downcall de refus restent vérifiés, direct/paquet deux OS.

Fixture commune d'un mouvement et programme à deux choix/une garde :
**73 crédits** au setup, **6032 octets** au pic de conversion/capture/setup,
**4 crédits** à la requête remplaçant le choix. Valeurs identiques Windows/Linux.
Ce n'est ni le payload total hérité ni une mesure RSS/CPU ; aucune amélioration
de débit ou qualification globale de budget n'est revendiquée.
La composition Java préexistante conserve 223 crédits, pic natif 6190 et wire
1262 dans les quatre exécutions direct/paquet Windows/Linux.

clang-format 22.1.8 write/check : **470 fichiers possédés, zéro écart**.
Nommage clang-tidy 22 : six unités, **dix chemins changés parsés**, zéro
diagnostic/chemin changé non parsé ; **421 autres chemins** hors audit ciblé.
git diff --check conforme. SHA256 du steering utilisateur conservé :
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

Limites : la phase programme C acquise et sa continuation ne sont pas encore
exposées, et la façade publique Java n'accepte pas encore le programme dans son
chaînage. La phase recette de ce lot est une fixture hôte simple ; aucun
déplacement programme C/Java Ground/Volume, GUI, Paper, sanitizer ou gain
FlameGraph n'est qualifié ici. Objectif global actif, backlog 17/22 inchangé.


<a id="steering-program-phase-transport"></a>
## Programme physique C acquis — T172 P35c2c

U06/U19/U25, [contrat](kernel.md#steering-program-phase-transport),
[décisions/alternatives et quatre sources indépendantes](architecture.md#steering-program-phase-transport).
Le kernel reste inchangé ; le source/query natif alimente l'autorité existante.
Quatre exports et un DTO additifs, sans changement d'ancien layout ABI 5.

Qualification du 10 novembre 2026 : **45/45 C et 19 tâches JVM distinctes par OS
passent**, Windows et Linux, direct et paquets réutilisés. Cinq catégories C
nouvelles steering-program-phase :

- realization : préférences réelles puis trajectoires/certificats physiques
  standalone/profil, Ground/Volume, une acquisition initiale et un seul owner ;
- validity : source missing-data, réponse physique modifiée, recette
  contradictoire, collision, couverture endpoints-only, mauvaise révision de
  preuve, cardinalité et callback absent. Aucune exécution sur refus ;
  branche/refus avant epoch conservés, stale avant acquire et réponse explicite
  identique acceptée ;
- ownership : source temporaire détruit après retour, programmes/profils fermés
  avant exécution/continuation, thread étranger et réentrance refusés sans
  écrasement des sorties ou destruction de l'autorité ;
- resources : grant physique exact puis un de moins, crédit source excessif,
  bad_alloc et autre exception contenus/débités, épuisement du grant retenu
  demandant l'arrêt sur le même owner puis Stop proposé et reçu observé ;
- continuation : huit combinaisons Ground/Volume × standalone/profil × succès/
  refus. Nouvelle branche déterminée par la vitesse observée au vrai frontier,
  même programme/exécution et crédits cumulés. Transition avec permis récent,
  erreur de source sans fallback et arrêt observé ; monde publié changé refusé
  sans deuxième acquisition, puis arrêt de cette autorité.

Les 40 autres C sont les régressions ciblées de profils/sections/requêtes,
owners programme/recette, steering/phases et ouvertures Ground/Volume/mixte.
Les 19 tâches JVM restent celles de profile-steering-choice-transport :
consommateurs directs, aucune campagne générale native/Studio/Paper.

~~~text
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2 --target rgn_java_steering_program_phase_contract rgn_java_profile_steering_program_contract rgn_java_steering_program_contract rgn_java_steering_recipe_contract rgn_java_steering_contract rgn_java_steering_phase_contract rgn_java_profile_steering_contract rgn_java_section_request_contract rgn_java_profile_request_contract rgn_java_movement_request_contract rgn_java_contract rgn_java_volume_contract rgn_java_mixed_contract rgn_java_profile_layout
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]java-(steering-(program-|recipe-|contract$|phase-contract$)|profile-steering-|section-request-|profile-request-|movement-request-|ground-contract$|volume-contract$|mixed-contract$)"
~~~

FFM régénéré et compilé sur les deux OS, jextract/JDK 25 locaux et mode offline.
Après build explicite du transport, les tâches JVM excluent buildNative kernel/
binding et generateFfm déjà exécutés ; paquet existant remis à jour sans copie
SDK par essai. Le warning Linux du JAR reste le test négatif documenté auparavant.

Sondes temporaires C11/Java vérifiant **sept records additifs et 38 offsets**,
direct/paquet Windows/Linux ; les six records précédents restent identiques.
Nouveau DTO :

| Record | Taille | Alignement | Offsets dans l'ordre déclaré |
| --- | ---: | ---: | --- |
| RgnSteeringResponseSettings | 24 | 8 | 0, 8, 16 |

Les quatre nouveaux downcalls FFM sont réellement exercés, avec upcalls Java
d'acquisition, résolution locomotrice, validation physique et frontière. Deux
parcours sur hôte Ground simple, standalone/profil : préparation, commande Begin,
reçus, échantillons natifs reproduits jusqu'au frontier, continuation sur même
révision d'exécution sous le grant initial, transition avec permis suivant,
puis interruption explicite/commande/reçu de Stop et autorité Free.
La sonde commence à l'epoch absolu 2 et reproduit les commandes à temps relatif
de phase ; elle contrôle aussi pendingSequence/authority après chaque reçu.
Exceptions des upcalls contenues. La JVM Windows du paquet n'a que System32
au PATH. Le programme de la sonde a une garde de support ; la variation de
branche en Ground/Volume est qualifiée par le banc C à garde de vitesse.
Ces sondes ne constituent pas la future façade publique Java du programme.

Les anciens layouts ABI 5/sept records de composition et leur downcall de refus
restent contrôlés, direct/paquet deux OS. Répertoires temporaires sous
build/gradle/validation, chemins canoniques vérifiés et nettoyage après exécution.

Fixture physique standalone à deux choix/une garde, une unité de durée,
acquisition externe déclarant deux crédits : **44 crédits réels**, identiques
Windows/Linux, incluant la résolution de configuration sous ce même grant.
Le grant exact passe, un de moins refuse sans owner. Ce compteur n'est pas une
mesure CPU/RSS et n'inclut pas le stockage hérité ; aucun gain de débit revendiqué.
La composition Java antérieure conserve 223 crédits, pic natif 6190, wire 1262
sur les quatre exécutions direct/paquet Windows/Linux.

clang-format 22.1.8 write/check : **471 fichiers possédés, zéro écart**.
Nommage clang-tidy 22 : quatre unités, **sept chemins changés parsés**, aucun
diagnostic/changé non parsé ; **418 autres chemins** hors audit ciblé.
git diff --check conforme. Steering utilisateur conservé, SHA256 :
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

Limites : hôtes de test sans géométrie complexe/gravité, leurs certificats
déclarent le sweep/fallback ; pas de qualification Paper, GUI, sanitizer,
FlameGraph ou de tous les modes/corps/mouvements. Monde C explicitement sérialisé,
pas de watcher externe implicite. La façade propriétaire/chaînage Java du
programme reste à réaliser ; pas de DSL complet déduit des sondes internes.
Objectif global actif, backlog 17/22 inchangé.


<a id="java-steering-program-owner"></a>
## Programme Java possédé et préférence acquise — T172 P35c2d1

Qualification du 10 novembre 2026 : **six tâches JVM distinctes par OS passent**,
Windows et Linux x64, en direct et depuis les paquets existants. Le nouveau
SteeringProgramContract exerce cinq catégories, sans mocks de la bibliothèque :

- values : gardes all/any/not encodées en données, premier match et fallback
  natifs, trois choix, une acquisition, axes inspectables, parité des préférences
  seek/flee avec l'appel natif explicite ;
- acquisition : refus stale avec débit, exception et OutOfMemoryError contenus,
  cause et branche conservées, coût déclaré au refus/exception, dépassement ignoré
  ou crédit négatif refusé sans remboursement ni calcul de préférence ;
- ownership : recettes sources fermées avant build, snapshot immuable après close,
  programme partagé indépendant, pins contre close/compose réentrants, thread
  étranger, vue de callback expirée, builder abandonné, Create/close de captures
  réentrants puis libération explicite hors callback ;
- validity : recette contradictoire, couple status/issue inconnu, donnée ready
  absente, résultat source null, garde non finie validée en C++, fallback requis,
  builder terminal non réutilisable ;
- resources : setup et runtime exacts puis crédit/octet de moins, payloads guard/
  program/conversion distincts, wire de setup/capture/partage, plafonds de choix/
  profondeur et zéro crédit. Forêt sans garde acceptée avec son vrai stockage
  natif : zéro nœud ne signifie pas zéro octet du propriétaire.

Les quatre régressions sont SteeringRecipeContract et SteeringCompositionContract,
chacune en direct/paquet ; elles couvrent les codecs d'axes/gardes et leurs modes
consommateurs. Le test programme rejoint aussi le check existant ; cet agrégat
n'a pas été lancé. Aucun C++, ABI ou FFM changé/régénéré, aucune campagne globale
native, Studio ou Paper. Même arbres, binaires générés et paquets remis à jour.

~~~text
:rgn-java-bindings:testSteeringProgramJava
:rgn-java-bindings:testSteeringProgramPackage
:rgn-java-bindings:testSteeringRecipeJava
:rgn-java-bindings:testSteeringRecipePackage
:rgn-java-bindings:testSteeringCompositionJava
:rgn-java-bindings:testSteeringCompositionPackage
~~~

Ces six tâches sont passées ensemble à Gradle 9.7.1/JDK 25, offline/no-daemon,
avec exclusions -x :rgn-kernel:buildNative -x :rgn-java-bindings:buildNative
-x :rgn-java-bindings:generateFfm. Linux réutilise le project-cache-dir
build/gradle/root/cache. Windows direct hérite du runtime MinGW configuré ;
les tests de paquet n'ont que System32 au PATH. Le warning Linux de chargement
du JAR reste le test négatif déjà documenté, pas le chargement de librgn_java.so.

Une première invocation Linux a compilé puis échoué au démarrage du processus
JVM, avant le test. La relance ciblée avec stacktrace puis les six tâches ont
passé sans changement de source ; cause de ce défaut de lancement non établie.
Aucun retry n'est introduit dans le produit ou son code de test.

Fixture à trois choix/deux racines/cinq nœuds, recettes préconstruites exclues :

| Compteur de setup | Windows x64 | Linux x64 |
| --- | ---: | ---: |
| Crédits adaptation + Create natif | 35 | 35 |
| Guard résident / pic | 384 / 384 | 384 / 384 |
| Programme résident / pic | 192 / 224 | 192 / 224 |
| Pic conversion native | 240 | 240 |
| Contrôleurs de quota | 96 | 96 |
| Handle programme | 24 | 24 |
| Octets wire acquis, captures comprises | 456 | 456 |
| Pic handles de recettes capturés | 72 | 72 |

Trois crédits d'acquisition des handles et cinq d'encodage précèdent le restant
fourni au Create natif (27). Les limites exactes simultanées passent ; les
insuffisances refusent sans owner publié. Une réservation impossible ne gonfle
pas used au plafond : elle mémorise exhaustion. VM, stub FFM, allocateurs,
retrait du dernier partage et payloads hérités restent hors ces compteurs ;
aucune mesure de RSS/temps CPU ou amélioration de débit n'en découle.

Les quatre nouvelles classes Java sont formatées/vérifiées avec clang-format
22.1.8 local, langage Java, LLVM/indentation 4/colonne 100, sans tri des imports
ou réécriture des commentaires ; contrôle des espaces seuls et idempotence.
C++ non modifié : pas de prétendu audit clang-tidy ou recompilation kernel.
git diff --check conforme ; steering utilisateur conservé, SHA256
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

[Décisions, alternatives et trois travaux sources](architecture.md#java-steering-program-owner),
[contrat et exemple](kernel.md#java-steering-program-owner).
La composition physique et les couches/chaînes Java du programme restent dans
P35c2d ; ce lot n'est ni leur qualification ni le DSL complet. Backlog global
17/22 inchangé, objectif Codex actif.


<a id="java-profile-steering-choice"></a>
## Choix complets dans les profils Java — T172 P35c2d2

Qualification du 10 novembre 2026 : **30/30 contrats C et 18 tâches JVM distinctes
par OS passent**, Windows et Linux x64, Java en direct et depuis les paquets
réutilisés. Cinq catégories du nouveau ProfileProgramContract :

- layers/order : programme common, profil capturé, sous-chaîne fluent et terminal
  configuré sans composition. Sources fermées avant resolve ; gardes any/not,
  axes, ordre/fallback, choix entier programme→recette et origines natifs copiés ;
- permissions/revisions : requêtes programme→programme et programme→recette,
  principal/réparation, permission unique du choix, physique non accordée refusée,
  révision de réparation obligatoire et effective natif conservé ;
- ownership : capture immédiate, programme/profil parent fermés, rapports possédés
  après retrait de tous les handles, snapshot immuable, thread étranger,
  fermeture réentrante refusée puis reprise explicite hors callback, implémentation
  étrangère refusée avant toute invocation de sa méthode share ;
- resources : deux snapshots partageant les caps de copie, octets/crédits exacts
  puis un de moins, statut MEMORY_LIMIT/WORK_LIMIT et travail natif déjà dépensé
  conservé au refus. Le parent reste utilisable sous un nouvel appel explicite ;
- consumers : un intent simple ne contourne pas le programme configuré et ne
  déclenche aucun resolve/validate hôte. Les consommateurs physiques de recettes,
  profils/composition et leurs demandes restent qualifiés par leurs régressions.

Le banc C profile-steering-program-layers ajoute le terminal configuré sans
composition, ses snapshots principal/réparation et origines, zéro captureWork,
les caps input.work/inputBytes exacts puis insuffisants, et le refus d'un common
fabriqué dans ce mode. Les 30 C comprennent les cinq catégories programme de
profil, cinq phases programme et les vingt steering/profil/sections/mouvements
consommateurs directs. Aucun test de kernel ou Studio/Paper général.

~~~text
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2 --target rgn_java_profile_steering_program_contract
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]java-(profile-steering-|steering-program-phase-|section-request-|profile-request-|movement-request-)"
~~~

Les 18 tâches JVM sont les paires Java/Package des neuf entrées suivantes :

~~~text
:rgn-java-bindings:testProfileProgram{Java,Package}
:rgn-java-bindings:testProfileComposition{Java,Package}
:rgn-java-bindings:testSectionRequest{Java,Package}
:rgn-java-bindings:testSteeringRecipePhase{Java,Package}
:rgn-java-bindings:testProfileOwner{Java,Package}
:rgn-java-bindings:testProfileRequest{Java,Package}
:rgn-java-bindings:testMovementRequest{Java,Package}
:rgn-java-bindings:testProfileSteering{Java,Package}
:rgn-java-bindings:testSteeringProgram{Java,Package}
~~~

La notation ci-dessus abrège deux vrais noms de tâches, pas un wildcard Gradle.
Une invocation par OS a exécuté ces 18 tâches après nettoyage des encodeurs.
Le dernier garde de close, qui refuse avant d'effacer les entrées du parent,
est ensuite revérifié par les six tâches directes ProfileProgram/Composition/Owner
sur chaque OS. Gradle 9.7.1/JDK 25 offline/no-daemon, exclusions des buildNative
kernel/binding et generateFfm : aucun export/layout/signature modifié. Linux utilise
build/gradle/root/cache ; les deux arbres/packages existants sont réutilisés.
La JVM du paquet Windows n'a que System32 au PATH. Le warning du JAR Linux reste
le test négatif de chargement documenté, pas un défaut de la bibliothèque ELF.

Mesures identiques sur Windows/Linux et direct/paquet :

| Fixture / compteur | Valeur |
| --- | ---: |
| Programme à 2 choix, 1 racine any/not, 4 nœuds ; rapport principal + réparation | 858 octets de copie |
| Crédits d'inspection Java, partagés par ces deux snapshots | 14 |
| Travail natif de cette résolution héritée, hors copie Java | 5 |
| Composition de référence sans choix ; crédits / pic natif / wire | 223 / 6 190 / 1 262 |
| Recette : ouverture physique du banc de régression | 74 crédits |

Le développement avait alloué un descripteur de couches vide (wire 1294).
Le garde d'absence retire ses 32 octets : la référence retrouve 1262, avec mêmes
résultat, crédits et pic natif. Pas de gain CPU/RSS revendiqué. Inspection des
programmes sur demande de résolution seulement, aucune copie de toutes les
observations inactives, renouvellement du grant ou retry dans le produit.

Style : clang-format 22.1.8 write/check C++, **471 fichiers possédés, zéro écart**.
Nommage : deux unités, **trois chemins changés parsés**, zéro diagnostic et zéro
changé non parsé ; **426 autres chemins hors audit ciblé**. Java : 19 fichiers
changés formatés/vérifiés, LLVM/4/100/LF, littéraux et commentaires préservés,
deux directives étroites pour non-sealed ; compilations JDK 25 effectives.
Les sources non concernées restent identiques à HEAD ; git diff --check conforme.
Steering utilisateur inchangé, SHA256
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

[Décisions, alternatives, sources](architecture.md#java-profile-steering-choice),
[contrat, migration et ressources](kernel.md#java-profile-steering-choice).
Les nouveaux owners et rapports n'exposent pas encore les prepare/continue Java
pour programmes. Leur C est qualifié ; la façade physique est l'unité suivante,
sans fermeture de P35c2d, du DSL T172 ou de l'objectif global (backlog 17/22).


<a id="steering-selected-data-source"></a>
## Source de données choisi C/FFM — T172 P35c2d3a

Qualification du 10 novembre 2026, Windows/Linux x64 : **27/27 contrats C et dix
tâches JVM par OS passent**, Java direct/paquet. Cinq catégories nouvelles
steering-data-source-phase : realization, validity, ownership, resources et
continuation. Le même banc exerce Ground/Volume standalone/profil, préférence,
axes réellement choisis, source absent/erreur/débit/exception/overspend, réponses
fixes, thread/réentrance avant déréférencement, fermeture des sources, exact puis
insuffisant, périmé avant acquisition et continuation/arrêt observé sur même owner.
Les anciens tests/cardinalités restent exercés par les 22 régressions C directes.

~~~text
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2 --target rgn_java_steering_program_phase_contract rgn_java_steering_program_contract rgn_java_profile_steering_program_contract
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]java-(steering-(program-|data-source-|recipe-|contract$|phase-contract$)|profile-steering-program-)"
:rgn-java-bindings:testSteeringProgram{Java,Package}
:rgn-java-bindings:testProfileProgram{Java,Package}
:rgn-java-bindings:testProfileComposition{Java,Package}
:rgn-java-bindings:testSteeringRecipe{Java,Package}
:rgn-java-bindings:testSteeringComposition{Java,Package}
~~~

Les accolades abrègent deux tâches distinctes. Gradle/JDK 25 offline/no-daemon ;
FFM régénéré et compileJava réussis pour les deux OS avant les tâches ciblées,
qui excluent buildNative/generateFfm. Packages/arbres réutilisés. Le warning du
test négatif de chargement du JAR Linux reste celui documenté précédemment.
Le premier lancement Windows sandboxé n'a pas pu ouvrir le verrou du cache
Gradle ; la même commande avec accès au cache existant passe.

Sonde C11/JVM temporaire, direct/paquet sur les deux OS : huit layouts et
40 offsets comparés (sept antérieurs conservés), RgnSteeringDataSource 16 octets,
alignement 8, offsets 0/8. Les cinq nouveaux exports sont réellement appelés,
avec acquisitions et hôte physiques : Begin/reçus/frontier/continuation/nouveau
permis/Stop/reçu Free, epoch non nul et temps de commande relatifs. La sonde
vérifie aussi les métadonnées natives seek/arrive, refus et réentrance. Ses
fichiers temporaires sont retirés après qualification.

Java SteeringProgramContract vérifie copie paresseuse des axes, même valeur au
second accès et **8 octets wire supplémentaires** pour la seule clé rgn.seek.
Un maximumKeyBytes de 7 refuse cette lecture ; intercepter l'exception ne rend
ni succès ni vélocité, et conserve les deux crédits hôte déclarés. Références
inchangées : setup programme 35 crédits, garde 384 octets, programme 192/pic224,
conversion240, contrôle96, handle24, wire456 ; composition profil 223 crédits,
pic6190/wire1262 ; rapport profil858 octets/copie14 crédits/travail natif5.
Pas de gain CPU/RSS revendiqué ni copie de la forêt par phase.

Style C++ : clang-format 22.1.8 write/check, 471 fichiers possédés, zéro écart ;
six chemins changés parsés par quatre unités, zéro diagnostic/non parsé,
418 autres chemins hors audit ciblé. Cinq fichiers Java formatés puis compilés,
LLVM/4/100/LF, littéraux et commentaires conservés. Git diff --check conforme.
SHA256 steering utilisateur inchangé :
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

[Contrat](kernel.md#steering-selected-data-source),
[décisions/alternatives/sources](architecture.md#steering-selected-data-source).
Aucune campagne kernel/Studio/Paper, aucune nouvelle autorité. Préparation et
continuation publiques Java encore ouvertes ; ni T172 ni le backlog global
17/22 ne sont déclarés terminés par ce seul transport.


<a id="java-steering-program-phases"></a>
## Programme physique public Java — T172 P35c2d3b

Qualification du 10 novembre 2026 : **13 tâches JVM distinctes par OS passent**,
Windows/Linux x64, dont les cinq catégories de SteeringProgramPhaseContract
en direct et depuis les paquets existants :

- realization : Ground/Volume, standalone/profil, acquisition unique des axes
  natifs, validation hôte obligatoire, fermeture programme/profil avant effets,
  arrivée issue de l'intégration indépendante de la fixture de recettes ;
- validity : données absentes avant epoch avec branche et cause natives,
  collision, réponses fixes invalides, spring conservant plane/rendezvous,
  tentative de remplacement de réponse refusée, mauvais type d'intent ;
- ownership : pin avant callback, close réentrant refusé, acquisition interdite
  au thread étranger/après scope, exception d'acquisition contenue et même cause
  transmise à PlanningException sans traverser l'ABI ;
- resources : grants et wire exacts puis un crédit/octet de moins, standalone et
  profil, wire nul, overdraw hôte ignoré restant un WORK_LIMIT ;
- continuation : quatre combinaisons Ground/Volume × standalone/profil,
  sources/profils d'origine fermés, branche seek→arrive après effets observés,
  même grant/autorité, nouvelle révision de permis, Transition puis nouveau
  frontier, refus de données demandant interruption sans effet implicite,
  Propose/Stop avec autorité UNKNOWN en attente, reçu observé puis FREE.

~~~text
:rgn-java-bindings:testSteeringProgramPhase{Java,Package}
:rgn-java-bindings:testSteeringRecipePhase{Java,Package}
:rgn-java-bindings:testSteeringProgram{Java,Package}
:rgn-java-bindings:testProfileProgram{Java,Package}
:rgn-java-bindings:testProfileSteering{Java,Package}
:rgn-java-bindings:testProfileComposition{Java,Package}
:rgn-java-bindings:testSteeringJava
~~~

Les accolades abrègent deux noms de tâches distincts. Le dernier entry point
existant inclut SteeringPhaseContract et ses consommateurs de requêtes ; il
exerce aussi leurs régressions de following/avoidance/permis. Pas de campagne
C/kernel/Studio/Paper : aucun C++/ABI/FFM modifié. Gradle 9.7.1/JDK 25,
offline/no-daemon, exclusions buildNative kernel/binding et generateFfm,
cache Linux build/gradle/root/cache. Les paquets Windows/Linux sont mis à jour
sur place ; aucun SDK supplémentaire. Le warning du test négatif de chargement
du JAR Linux est celui précédemment documenté.

| Fixture publique / ouverture | Crédits natifs | Octets wire logiques |
| --- | ---: | ---: |
| Programme standalone, 2 choix, acquisition de la clé choisie + 2 crédits hôte | 42 | 1 136 |
| Même source dans le profil configuré de cette fixture | 81 | 878 |

Valeurs identiques sur les deux OS, direct/paquet. Les ouvertures ont des scopes
d'adaptation différents : ne pas interpréter les écarts comme un gain CPU/RSS.
Les références de régression restent 74 crédits pour la recette physique,
223/pic6190/wire1262 pour la composition profil et rapport858/copie14/natif5
pour le profil programme. Aucun renouvellement de grant au passage de phase.

Pendant le développement, le banc avait deux mauvais noms/constructeurs de
fixtures, puis tentait d'appliquer un choix à une couche non configurée :
corrigés dans le banc, sans modifier les permissions du produit. Une assertion
attendait MISSING_DATA au niveau global ; le natif retourne UNSUPPORTED avec
préférence MISSING_DATA/issue/branche avant epoch. Une autre attendait OWNED
après proposition de Stop ; l'autorité est légitimement UNKNOWN jusqu'au reçu.
Les assertions finales vérifient ces états et leurs transitions précisément.

Cinq fichiers Java changés formatés LLVM/4/100/LF, idempotence et tokens vérifiés,
puis compilations JDK 25 réelles Windows/Linux. Six helpers du banc recette
rendus visibles au package pour réutiliser son monde/intégrateur, aucun second
simulateur. Git diff --check conforme ; steering utilisateur inchangé, SHA256
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

[Contrats et migration](kernel.md#java-steering-program-phases),
[décisions/sources/limites](architecture.md#java-steering-program-phases).
Les phases programme Java sont qualifiées dans ce périmètre. Le grand DSL
robotique et ses ouvertures agent/monde/but restent natifs à composer ; backlog
global 17/22 inchangé, aucune qualification générale du produit déduite ici.


<a id="native-agent-request"></a>
## Composition de la requête native — T172 P36a

Qualification du 10 novembre 2026 : **19/19 tests natifs ciblés passent par OS**,
Windows/Linux x64. Cinq nouvelles catégories navigation-agent dans le banc
navigation-session existant, avec ses providers, contacts et intégrateur physique :

- composition : Ground/Volume, direct/détour, plan statique A* et session LPA*,
  catalogue d'hôte explicitement sélectionné, main/repair et provenance effectives,
  extrémités possédées, builder d'origine restant non configuré et inchangé ;
- ownership : profil temporaire, destruction builder/requête/sources, conservation
  puis libération des vrais mondes/meshes/Volume, copie des durées et modèles du
  catalogue ; réentrance du builder original refusée avant callback/travail imbriqué,
  puis absence de publication du résultat externe ;
- validity : but absent, current/snapshot null explicites, body incompatible,
  profil statique sans repair, snapshot de session absent, planning explicitement
  refusé au terminal statique qui ne peut pas l'utiliser ;
- resources : ouverture avec grant exact puis un crédit de moins, capacité de
  recherche explicitement nulle restant nulle, aucune croissance implicite ;
- execution : session Ground/Volume, fermeture/réouverture du monde par changesets
  et grants explicites, préparation réparée, admission de l'autorité existante,
  Begin puis interruption et libération après reçu du vrai hôte physique.

Les 14 régressions couvrent navigation selection/validity/resources/journeys,
session native/selection/ownership/resources/authority/stop-canonical et les
quatre catégories de profil composition/permissions/ownership/resources.

~~~text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.navigation-session-contracts rgn.navigation-contracts rgn.navigation-profile-contracts
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]navigation-(agent-|selection$|validity$|resources$|journeys$|session-(native$|selection$|ownership$|resources$|authority$|stop-canonical$)|profile-(composition$|permissions$|ownership$|resources$))"
~~~

Windows a exécuté les cinq nouvelles catégories et les 14 régressions en deux
invocations ciblées ; Linux les 19 en une invocation. Le build Linux a passé
plusieurs minutes en régénération CMake sur /mnt/c (attente p9_client_rpc), puis
ses 12 étapes de compilation/link ont réussi. Le même handle a été suivi sans
relance ni nouvelle copie d'arbre. La première fixture avait omis la politique
de catalogue exigée par le résolveur ; déclaration explicite vide ajoutée au
banc, sans modifier les permissions du produit.

| Fixture / compteur | Windows et Linux |
| --- | ---: |
| Ouverture session Ground, avant toute avance de recherche | 22 crédits |
| Ouverture session Volume, avant toute avance de recherche | 10 crédits |
| sizeof AgentPlanRequest / sizeof NavigationBuilder | 264 / 336 octets |

Ces tailles sont des objets de contrôle C++ x64, pas leur mémoire totale,
RSS ou mesure CPU. Le scope de composition est de taille fixe et ne crée ni
table de catalogue ni géométrie par agent. Recherche, construction des sources,
PMR, objets hôte et retrait du dernier owner gardent leurs coûts propres.
Aucune comparaison de performance ou qualification massive n'est déduite ici.

Format C++ 22.1.8 write/check : 471 fichiers possédés, zéro écart final. Nommage :
trois chemins changés parsés via deux unités, zéro diagnostic/non parsé ;
415 autres chemins hors audit ciblé. Git diff --check conforme. Steering
utilisateur préservé, SHA256
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

Aucun C/ABI/FFM/Java/Studio/Paper modifié ou campagne globale. Arbres réutilisés,
pas de nouveau SDK/rapport de profilage. [Contrat](kernel.md#native-agent-request),
[décisions et sources](architecture.md#native-agent-request). La capture des
providers/registries pour un terminal autonome et la reprise globale restent
P36 ; le grand DSL T172 et le backlog 17/22 restent ouverts.


<a id="native-navigation-context"></a>
## Contexte capturé et terminaux autonomes C++ — T172 P36b

Qualification du 10 novembre 2026 : **24/24 tests natifs ciblés passent par OS**,
Windows/Linux x64. Cinq nouvelles catégories navigation-context et les 19
régressions directes de la requête/builder/session/profil P36a. Après le dernier
renforcement de durée de vie, les cinq nouvelles catégories sont revérifiées
sur chaque OS, sans élargir la campagne.

- composition : Ground/Volume et détour, terminaux statique A*/session LPA*,
  profil/catalogue natif ; 1/16/128 requêtes sans allocation supplémentaire sur
  le PMR capturé ; copie des M choix/D durées/V variants avant modification des
  sources, puis fermeture du contexte avant avance ; source avancée possédée
  avec ses IDs/transitions et D* Lite existants, sans reconfiguration ;
- ownership : destruction des handles de registries et setup, requête pinant le
  contexte, résultat restant utilisable après retrait de la requête/contexte,
  registries inutiles libérés, et retrait de la dernière requête dans un callback
  Ground pendant l'ouverture sans invalider les entrées déjà capturées ;
- validity : registry/provider/world présents mais empruntés refusés avant travail,
  provider/registry manquant, requête autonome sans contexte, capture réentrante
  depuis l'allocator refusée et absence de publication/allocation retenue externe ;
- resources : crédit 1+M+D+V, grant/payload exacts puis un crédit/octet de moins,
  limites de nombres de choix/durées/variants et échec upstream conservés,
  publication atomique et travail consommé non remboursé ;
- execution : deux sessions partageant un contexte avec états/grants indépendants,
  modification du monde et réparation explicite de l'une sans modifier la recherche
  de l'autre, réouverture puis Begin/interruption/reçu et libération par l'hôte
  physique existant. Ceci qualifie l'isolation, pas une coordination multi-agent.

~~~text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.navigation-session-contracts rgn.navigation-contracts rgn.navigation-profile-contracts
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]navigation-(context-|agent-|selection$|validity$|resources$|journeys$|session-(native$|selection$|ownership$|resources$|authority$|stop-canonical$)|profile-(composition$|permissions$|ownership$|resources$))"
~~~

Arbres existants réutilisés ; Linux a terminé la régénération CMake sur /mnt/c,
puis 13 étapes de compilation/link. Le même handle a été suivi pendant l'attente
p9_client_rpc, sans relance ni copie de SDK. Le renforcement final ne recompile
que le banc navigation-session avant ses cinq catégories.

| Capture de fixture, un choix/deux durées | Crédits setup | Payload résident/pic | QuotaResource hors payload |
| --- | ---: | ---: | ---: |
| Ground, aucun variant Volume | 4 | 552 / 552 octets | 48 octets |
| Volume, un variant | 5 | 584 / 584 octets | 48 octets |

Mesures identiques sur Windows/Linux. Le payload couvre le nouveau bloc de
contexte/contrôle et les tables PMR, pas les registres, géométries, modèles hôtes,
configurations héritées ou metadata upstream. Le contrôle standard du quota et
les objets de l'hôte restent aussi séparés. Les requêtes prennent des handles,
pas ces tables ; le vecteur de requêtes du banc a sa propre allocation hôte,
hors PMR capturé. Ces chiffres ne sont ni RSS, ni temps CPU, ni une borne de
mémoire totale de navigation.

La fixture P36a conserve 22/10 crédits d'ouverture Ground/Volume. Les nouveaux
handles font passer sizeof AgentPlanRequest/NavigationBuilder à 280/368 octets
sur ces deux plateformes x64, sans copie de registry ou table par agent. Aucun
gain de vitesse revendiqué, aucun flamegraph ou rapport produit implicitement.

Style : clang-format 22.1.8 write/check, 472 fichiers possédés, zéro écart final.
Nommage : quatre chemins changés parsés via trois unités, zéro diagnostic et
zéro changé non parsé ; 414 autres chemins hors audit ciblé. Diff whitespace
conforme. Steering utilisateur préservé, SHA256
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

[Contrat/exemple natif](kernel.md#native-navigation-context),
[décisions/alternatives/sources](architecture.md#native-navigation-context).
Aucun C/ABI/FFM/Java/Studio/Paper modifié ou campagne globale. Le grand chaînage
et ses politiques de reprise/parité restent T172/P36 ; backlog global 17/22
inchangé, aucun nouveau runtime ou propriétaire de mouvement.


<a id="native-profile-following-chain"></a>
## Sous-chaîne de suivi native — T172 P36c1

Qualification du 10 novembre 2026 : **25 tests natifs, 5 tests C et 2 tâches JVM
par OS passent**, Windows/Linux x64. Cinq nouvelles catégories du suivi fluent :

- values : clé linéaire, trois poids, cap de guideRecovery et octets de policy,
  provenance profil et table partagée avec repair ; axes orientés copiés avant
  modification des strings hôtes, sans stratégie linéaire inventée ;
- ownership : clés/poids temporaires modifiés/libérés avant build, puis fermeture
  complète du builder et de son upstream de setup (zéro octet restant), sortie
  toujours lisible sur l'upstream distinct de résolution ;
- validity : paramètres avec stratégie non vide, déclarations variables répétées,
  sections répétées et combinaisons recovery/oriented incompatibles refusées,
  poids invalides rejetés par le validateur canonique ; aucune permission de
  remplacer following ajoutée aux futures requêtes ;
- resources : caps de clé/nombre de poids/payload et grants de setup/terminal
  exacts puis un crédit/octet/élément de moins, table permanente également
  bornée et jamais publiée partiellement ;
- consumers : même banc physique plan Ground/session Volume, guide réellement
  lissé avec première jonction conservée, suivi admis sur l'autorité existante,
  impulsion observée à la jonction puis raccord physique du suffixe sous le cap
  fourni par la nouvelle chaîne. Même endpoint/durée et reçus que l'entrée directe.

Les vingt régressions natives directes sont les cinq profile-fluent, quatre
profile composition/ownership/permissions/resources, cinq configuration-capture
et six navigation-following existants. Le cas consumers nouveau réutilise
navigation-following-contracts fluent-recovery, sans copier son intégrateur.

~~~text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.navigation-profile-contracts rgn.navigation-following-contracts rgn.configuration-capture-contracts
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.](navigation-profile-(following-|fluent-|composition$|ownership$|permissions$|resources$)|configuration-capture-|navigation-following-)"
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2 --target rgn_java_section_request_contract
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]java-section-request-"
:rgn-java-bindings:testProfileCompositionJava
:rgn-java-bindings:testProfileCompositionPackage
~~~

Les cinq C sont les cas existants resolution/permissions/resources/lifetime/
integration des sections et de leur composition. Les deux JVM sont les parcours
existants direct/paquet. Transport reconstruit contre le nouveau kernel, records
et signatures C/FFM inchangés, aucune génération FFM nouvelle. Gradle/JDK 25,
offline/no-daemon, exclusions buildNative kernel/binding et generateFfm pour ces
JVM ; cache Linux build/gradle/root/cache, paquets/arbre réutilisés. Le warning
Linux du test négatif de chargement du JAR reste celui documenté précédemment.

| Fixture / compteur | Windows et Linux |
| --- | ---: |
| Suivi fluent seek, 3 poids et cap recovery 2 : setup | 17 crédits / pic 1 376 octets |
| Même profil : résolution terminale / table following permanente | 39 crédits / pic 128 octets |
| Pont du guide lissé : plan Ground, entrée directe puis fluent | 21 / 21 crédits |
| Pont du guide lissé : session Volume, entrée directe puis fluent | 17 / 17 crédits |
| PMR résident pendant ces ponts, sans accroissement par recovery | 3 080 / 4 912 octets |
| Ancienne composition C/Java : travail / wire | 223 crédits / 1 262 octets |
| Ancienne composition : pic natif avant / après | 6 190 / 6 206 octets |

Les 16 octets supplémentaires de l'ancienne composition sont le handle de section
optionnelle ; les nouvelles clés/vecteurs ne sont alloués que pour following.
Les réglages/owners C++ élargis sont recompilés ; pas de promesse de compatibilité
binaire C++ de ce SDK en refonte. Les mesures ci-dessus distinguent setup, table
permanente, préparation physique et adaptation : ne pas les sommer en RSS ou en
faire un gain CPU. Aucun profilage/artefact disque implicite ou SDK supplémentaire.

Clang-format 22.1.8 write/check : 472 fichiers possédés, zéro écart final. Nommage :
cinq chemins changés parsés par quatre unités, zéro diagnostic/non parsé ;
409 autres chemins hors audit ciblé. Git diff --check conforme, steering utilisateur
préservé (SHA256 611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE).

[Contrat et exemple](kernel.md#native-profile-following-chain),
[décisions/sources/limites](architecture.md#native-profile-following-chain).
Ni algorithme de suivi ni protocole d'exécution remplacé. Aucun Studio/Paper ou
campagne générale qualifié. guideRecovery n'est pas une classification générique
de déviation par distance ; politiques globales et façade fluent C/Java restent
P36, grand DSL T172 et backlog 17/22 ouverts.

<a id="native-recovery-policy"></a>
## Politique de reprise native — P36c2

Qualification ciblée du 10 novembre 2026, après ajout de
execution(limites).recovery(politique).end() dans NavigationProfileBuilder et
raccord à MovementExecution. Ce lot modifie une politique et son transport
interne de valeurs C++ ; il ne remplace aucun algorithme de recherche/physique.

Les 25 contrats natifs suivants passent sur Windows x64/MinGW et Linux x64/GCC,
dans les deux arbres Gradle/CMake existants :

- Cinq nouveaux navigation-recovery-policy-{configuration,junctions,refusals,
  resources,authority} : copies possédées et provenance native ; permission de
  section execution, remplacement sans merge, absence/zéro/valeurs invalides ;
  seuils inclusifs de vitesse avec vrais ponts Ground/Volume jusqu'à arrivée ;
  seuil de position vérifié en préparation sur observation synthétique sans
  soumettre un faux déplacement au host ; refus au-delà des seuils, enveloppe
  absente, capacités de phase manquantes, vitesse physiquement irréalisable et
  géométrie périmée ; quotas exacts et insuffisants ; décision sans nouvelle
  allocation PMR pour le grand écart.
- Six navigation-following-* existants, cinq navigation-profile-following-*
  et cinq navigation-profile-fluent-* : configuration, détention, permissions,
  setup borné et consommateurs physiques, y compris les ponts après smoothing.
- Quatre navigation-session-stop-{canonical,connector,reopened,refresh} :
  reprise après arrêt, source/épisode, ancrage et connector, planning renouvelé
  explicitement et admission distincte. La nouvelle catégorie authority exerce
  aussi petite déviation en phase et entrée ancienne, stop asynchrone, reçu
  inconnu, observation libre insuffisante avant réconciliation, puis connector
  si nécessaire, même LPA* rafraîchi et arrivée Ground/Volume.

Commande de sélection native sur chaque OS :

```text
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]navigation-(recovery-policy-|following-|profile-(following-|fluent-)|session-stop-)"
```

Les exécutables rgn.navigation-following-contracts,
rgn.navigation-profile-contracts et rgn.navigation-session-contracts sont
reconstruits, sans campagne complète. Les cinq contrats C
rgn.java-section-request-{resolution,permissions,resources,lifetime,integration}
passent également sur chaque OS après reconstruction de rgn_java et du target
rgn_java_section_request_contract. Ils prouvent la régression du consommateur
existant avec l'option native absente, pas l'exposition du nouveau DSL en Java.
Aucun type ou symbole C ABI 5, source Java ou générateur FFM n'est modifié ; pas
de nouvelle campagne JVM, de paquet SDK ou d'intégration Studio/Paper dans ce lot.

Le même banc resources mesure sur les deux OS : setup 3 crédits et pic PMR
872 octets, résolution terminale 58 crédits. Les limites exactement mesurées
passent ; un crédit setup, un octet setup ou un crédit terminal manquant refuse.
Le pont insuffisamment provisionné retourne workLimit sous son grant cumulatif,
sans retry/renouvellement. Ces mesures concernent ce setup/profil précis ; ni
mémoire globale/RSS ni coût de physique hôte ni résultat de benchmark de vitesse.
La mémoire de décision est fixe ; les tableaux et coûts physiques conservent
leurs compteurs distincts. Aucun gain CPU n'est revendiqué, aucun profil disque
ou nouvelle copie de SDK n'est créé implicitement.

Clang-format 22.1.8 write puis check : 472 fichiers possédés, zéro écart final.
Audit de nommage ciblé avec les bases existantes : six chemins changés parsés
par quatre unités, zéro diagnostic/non parsé, 401 autres chemins hors audit.
Git diff --check conforme ; steering utilisateur préservé, SHA256
611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

[Contrat et limites](kernel.md#native-recovery-policy),
[décision, alternatives et quatre sources indépendantes](architecture.md#native-recovery-policy).
Raccord générique en phase, restart statique nécessitant le profil principal et
parité des nouvelles chaînes C/Java restent ouverts ; aucune case globale fermée.

<a id="engaged-phase-retarget"></a>
## Reprise d'une phase engagée — P36c3

Qualification ciblée du 10 novembre 2026. Le noyau prépare maintenant un suffixe
sous le propriétaire existant, avec opt-in de profil et permission de modèle/policy,
endpoint et échéance conservés. La préparation n'est pas l'application : le reçu
reste le point de publication. [Contrat et limites](kernel.md#engaged-phase-retarget),
[décision et quatre sources primaires](architecture.md#engaged-phase-retarget).

| Contrôles distincts | Windows x64 | Linux x64 |
| --- | --- | --- |
| Retarget, recovery-policy et following natifs | 16/16 | 16/16 |
| ForceHost : stopping, capabilities, validity, resources | 4/4 | 4/4 |
| C : Ground et cinq section-request | 6/6 | 6/6 |
| JVM : NativeAbiContract et GroundContract | 2/2 | 2/2 |

Cinq catégories natives nouvelles :

- journeys : plans/sessions, Ground/Volume ; plusieurs perturbations dans la
  première phase puis une dans la dernière. Application sans déplacement ou
  changement de vitesse à la jonction, même owner, index et date globale d'arrivée.
- capabilities : modèle opaque sans opt-in, programmes à impulsions déjà
  appliquées et suffixe physiquement irréalisable malgré enveloppe permissive.
  Le banc d'événements déclare explicitement la capacité kicks de son monde ;
  son interdiction par défaut avait d'abord refusé la préparation du test.
  Aucun garde produit n'est supprimé pour faire passer ce cas.
- receipts : inconnu sans resubmit, interruption pendant l'inconnu, refus hôte
  avant effets et problème après effets. L'arrêt vise le candidat réellement
  appliqué. Une perturbation physique rapportée dans un reçu d'advance peut
  préparer le suffixe sur le prochain propose, puis arriver sans arrêt.
- resources : travail mesuré, quota exact puis un crédit insuffisant, même grant
  cumulatif, aucune nouvelle table PMR retenue par le suffixe.
- epochs : révision de modèle ou monde périmée et observation ancienne ; aucun
  remplacement ne peut être publié depuis ces entrées.

Sélection du noyau :

```text
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure --parallel 2 -R "^rgn[.]navigation-(retarget-|recovery-policy-|following-)"
```

Les consommateurs directs rgn.studio-force et les cibles C
rgn_java_contract, rgn_java_section_request_contract, rgn_java_profile_layout et
rgn_java_abi_mismatch sont reconstruits dans les arbres existants. FFM est
régénéré avec jextract 25 local réutilisé dans
build/gradle/products/rgn-kernel/binding-probe/tools/{windows,linux}/jextract-25 ;
aucun téléchargement, nouvel SDK ou paquet d'intégration. Les deux tâches JVM
sont testNativeAbiJava et testGroundJava, après compilation, avec buildNative et
generateFfm exclus seulement quand ces prérequis sont déjà finalisés.

La régression Java révèle aussi une dette du vérificateur ABI : profile_layout.c
imprimait sept lignes nommées de composition en plus des quinze valeurs historiques,
mais le lecteur tentait de tout convertir en nombres. Le lecteur vérifie maintenant
strictement toutes les lignes (nombre, noms, tailles, alignements, offsets) contre
FFM, sans ignorer le suffixe. Le catalogue de décodage Java est complété avec le
tag retarget ; son garde de complétude reste actif. Le test compare également le
tag C généré et l'enum Java, et conserve le refus d'une bibliothèque ABI incompatible.
Aucun layout C ne change. L'hôte Java de test refuse ce kind sans effets tant que
son actuateur n'existe pas ; l'activation de la politique reste native, sans
présenter cette régression comme sa parité physique Java.

Mesure comparable du banc resources sur chaque OS : préparation du suffixe
19 crédits, delta PMR retenu 0 octet. Le quota exact passe, un crédit manquant
refuse et demande interruption ; physique hôte, sampling/contexte conservé,
allocateur, données externes et RSS restent des coûts distincts. Ce résultat est
celui de ce scénario et de ces bornes, pas un gain CPU ni une qualification à
un million d'agents. Aucun nouveau profil/rapport disque implicite ou campagne
Studio/Paper générale n'est produit par ce lot.

Clang-format 22.1.8 write/check : 473 C++ possédés, zéro écart final. Audit ciblé :
onze chemins C++ modifiés parsés par six unités, zéro diagnostic/non parsé ;
393 autres chemins hors audit. Les quatre Java modifiés sont formatés avec
conservation des tokens et contrôle d'idempotence (table ExecutionWire seulement
sur sa zone modifiée). Git diff --check conforme. Steering utilisateur inchangé,
SHA256 611E43B7E3431198402D001069D207B261FE963E78D66BCF9C530BC280428BAE.

Raccords protégés/coordonnés/régionaux, pose/actuateurs discrets, continuité en
accélération/jerk, redémarrage explicite et nouvelles chaînes C/Java gardent leurs
contrats et qualifications à terminer. Le grand DSL T172 et le backlog 17/22
restent ouverts ; aucune obligation globale fermée par ce seul lot.

<a id="explicit-navigation-restart"></a>
## Requête de redémarrage native — P36c4

Le contrat et les décisions sourcées sont dans
[kernel](kernel.md#explicit-navigation-restart) et
[architecture](architecture.md#explicit-navigation-restart). La composition reste
C++ ; cette tranche ne livre pas encore ses nouveaux owners dans la chaîne Java.

Cinq catégories nouvelles dans le même exécutable navigation-session-contracts :

- values : preuve scellée/copiable, absence explicite refusée avant travail,
  requête possédée après fermeture des anciens owners/contexte et mutation des
  valeurs du caller ; setter/copie sans allocation PMR.
- authority : pas de preuve pour corps libre ou mouvement engagé ; arrêt physique
  sans reçu réconcilié toujours insuffisant ; nouvelle admission distincte, ancien
  identifiant refusé sans travail, puis trajet observé jusqu'à libération.
- journeys : huit parcours Ground/Volume, statique/réparable et arrêt sur/hors
  ancrage ; vrai déplacement et freinage, requiresRestart de LPA*, nouvelle
  génération mesh/SVO sans mapping, connector exigé hors ancrage, suivi natif
  existant jusqu'à destination. Aucun ajustement de position après capture.
- resources : mesure du vrai nouveau solveur, grant exact puis moins un, zéro
  refusé avant allocation, échec upstream typé sans plan ni autorité publiée.
- epochs : anciennes observations, nouveau monde sans connector et ancien
  snapshot refusés ; éditions pendant validation du connector empêchant la
  publication ; observation/snapshots frais avec connector stationnaire, arrivée.

Arbres natifs existants : build/gradle/products/{rgn-kernel,rgn-studio,
rgn-java-bindings}/native/{Windows,Linux}. Aucune copie de SDK, aucun paquet,
reconstruction de scène ou profil disque implicite. Les consommateurs natifs
sont reconstruits après changement des classes C++, sans modification du layout C.

Commandes de qualification à conserver pour ce lot (Windows avec CMake configuré,
Linux sous WSL dans le même checkout) :

```text
cmake --build <kernel> --parallel 2 --target rgn.navigation-session-contracts rgn.navigation-following-contracts rgn.native-regional-contracts
ctest --test-dir <kernel> --output-on-failure --parallel 2 -R "^rgn[.](navigation-(restart-|agent-|context-|session-stop-|following-)|native-regional-restart-)"
cmake --build <studio> --parallel 2 --target rgn.studio-force-regional
ctest --test-dir <studio> --output-on-failure --parallel 2 -R "^rgn[.]studio-force-regional-(restart|passage-fallback|passage-fallback-refused)$"
cmake --build <bindings> --parallel 2 --target rgn_java_regional_route_contract
ctest --test-dir <bindings> --output-on-failure -R "^rgn[.]java-regional-route-contract$"
```

La sonde restart-resources donne sur Windows et Linux x64 **978 crédits**,
**3040 octets de contrôle** et **128 octets de source résidente**, dans le cas
Volume décrit par navigation_session_tests.cpp. Le grant978 réussit,977 échoue
sans prepared/execution ; ce sont des compteurs de ce cas, pas une borne globale
mémoire ni une comparaison de rapidité. La preuve et les métadonnées sont O(1),
les coûts de recherche et de callbacks conservent leurs budgets propres.
Les coûts physiques, géométrie, modèle, allocateur global et RSS sont exclus de
ces deux champs ; aucune nouvelle revendication CPU/FlameGraph n'est faite.

Résultat du 10 novembre 2026 : **33 entrées ciblées réussies par OS**,
Windows/Linux : cinq restart, dix agent/contexte, quatre session-stop, six
following, quatre restart régionaux, trois consommateurs Studio et un contrat C
régional. Ces catégories sont distinctes ; les répétitions de vérification ne
s'ajoutent pas au compteur. Aucun nouveau test JVM : aucune API Java ou C ABI
modifiée, et cette tranche n'expose pas encore afterStop via FFM.

Formatage clang-format 22.1.8 : 474 fichiers possédés, vérification finale sans
différence. Audit clang-tidy 22 des neuf unités C++ changées avec les bases Linux
kernel/bindings/Studio : 11/11 fichiers modifiés parsés, aucun diagnostic ; 381
fichiers hors audit, aucune couverture globale déduite. Les huit liens Markdown
locaux ajoutés sont vérifiés. Le vérificateur documentaire global existant lit
encore un ancien exemple regex de cette page comme un lien ; ce faux positif
n'est pas compté comme un succès global. Steering utilisateur, licences,
FlameGraph et intégrations non concernées sont conservés.

La parité complète, capacités protégées/poses et le produit entier restent ouverts.
remaining.md demeure 17/22. Les tests de ce lot ne qualifient ni tous les scénarios
Studio/Paper ni la coordination entière.

<a id="native-context-transport"></a>
## Contextes et requêtes du kernel dans le transport C — P36d1

[Décision, alternatives et trois sources indépendantes](architecture.md#native-context-transport).
Le C++ reste l'autorité : rgnNavigationContextGround/Volume construisent une fois
la géométrie et capturent NavigationBuilder ; contextAgent crée la vraie valeur
AgentPlanRequest. usingProfile, in, planning, from et goal transmettent ces
contrats. Les terminaux open/openSession natifs créent les RgnPlan existants ;
la recherche, la préparation physique et les commandes ne sont pas recopiées.

La création Ground reçoit RgnGroundGeometryInput (géométrie seule), son réglage
de source, les triangles et le sampler. Elle appelle le builder Recast existant.
La création Volume reçoit sa région, ses variantes et le classify synchrone,
puis appelle le builder sparse existant. Registries partagées une fois par
contexte ; catalogue et sélection restent dans le profil fourni à la requête.
Les quotas de géométrie, conversion, capture, recherche et exécution demeurent
explicites et séparés. Aucun défaut comportemental, fichier ou retry n'est ajouté.

Le sampler Ground et son user restent empruntés pendant toute la dépendance au
contexte ; les triangles peuvent disparaître dès la création terminée. Le
classify Volume et son user ne sont empruntés que pendant le build. Chaque
requête crée ses adaptateurs de monde courant/planning à révision/gravité propres
et conserve les pointeurs de validation/user jusqu'à sa destruction. Les structs
transmis aux setters sont copiés ; le payload de l'hôte n'est pas possédé.

Le profil est un snapshot natif partagé : son handle C peut être détruit après
usingProfile. Le contexte refuse sa destruction lorsqu'une requête le retient ;
la requête refuse mutation/destruction pendant la vie d'un plan dépendant.
Détruire plan, puis requête, puis contexte libère les contrôles dans cet ordre.
Des ouvertures répétées restent indépendantes en solveur et grant, sans refaire
mesh/SVO/registries. Cette restriction de fermeture protège les futurs stubs
FFM ; elle ne modifie pas la transférabilité des valeurs C++ du kernel.

Tous ces handles gardent le confinement owner-thread et CallGuard du transport.
Les callbacks ne peuvent détruire un owner en cours : reentrant et sorties
inchangées. Une modification explicite du monde courant par une session reste
observable par une ouverture future ; elle ne remplace jamais un snapshot de
planning. Les profils orientés sont refusés par cette nouvelle entrée tant que
ses callbacks dédiés ne sont pas fournis ; les APIs existantes restent utilisées.

La traduction d'échec NavigationSessionBuild est commune aux nouveaux terminaux
et aux anciens openResolvedSession. Clé incrémentale inconnue donne unsupported,
entrée invalide invalid, allocation allocationFailure et callback callbackFailure.
Un défaut de factory reste nativeFailure. Une recherche inconnue n'est pas
remplacée par A*, ni un refus physique par un succès.

Qualification C dans rgn_java_navigation_context_contract :

- values : Ground/Volume, requête incomplète et setters invalides sans corruption,
  copies d'endpoints/monde, profil fermé avant ouverture, deux plans partageant
  le setup ; aucun nouvel appel de classification Volume après création.
- ownership : fermeture contexte/requête refusée sous dépendance, mutation
  refusée puis permise après fermeture, mauvais thread et callbacks réentrants.
- journeys : quatre trajets Ground/Volume × statique/LPA*, version/épisode réel,
  admission distincte et arrivée observée. Le host intègre les accélérations
  natives dans les trois axes ; aucune affectation d'endpoint pour fabriquer
  l'arrivée, aucun effet avant les commandes/reçus existants.
- resources : grants de setup et plan exacts puis moins un, capture bytes exacte
  puis moins un, zéro travail et conversion bytes insuffisants sans publication.
- epochs : planning explicitement refusé en statique, monde courant plus récent
  que le snapshot, refus physique menant à noPath, vraie clé inconnue au terminal
  réparable avec statut unsupported et aucun handle publié.

Deux régressions C directes : rgn.java-ground-contract et rgn.java-volume-contract,
qui exercent aussi les anciens terminaux de session. Les mêmes arbres existants
Windows/Linux sont conservés, sans nouveau package SDK. Les signatures/records
C sont additifs, aucun layout existant ni numéro ABI 5 changé. Le [raccord Java P36d2](#java-native-context-chain) expose ensuite ces owners ;
au terme de cette seule tranche C, ne pas confondre
ces contrats C avec une qualification JVM du nouveau chaînage.

```text
cmake --build <bindings> --parallel 2 --target rgn_java_navigation_context_contract rgn_java_contract rgn_java_volume_contract
ctest --test-dir <bindings> --output-on-failure --parallel 2 -R "^rgn[.]java-(context-|ground-contract$|volume-contract$)"
rgn_java_navigation_context_contract resources
```

Résultat du 10 novembre 2026 : **7 entrées C ciblées par OS réussies**, Windows
et Linux. La sonde resources rend les mêmes compteurs sur les deux plateformes :

| Cas | Setup (crédits) | Pic de capture (octets) | Plan (crédits) |
| --- | ---: | ---: | ---: |
| Ground | 127966 | 496 | 756 |
| Volume uniforme | 5 | 528 | 126 |

Le pic de capture exclut géométrie, registry, profil, callbacks, contrôles de
transport/shared_ptr, allocateur et RSS. geometryRetainedBytes et
geometryControlBytes les distinguent dans le rapport ; transportControlBytes
compte les deux objets fixes du contexte, sans prétendre inclure leurs blocs
shared_ptr. Ces mesures caractérisent les cas, sans gain CPU revendiqué ni borne
universelle par agent. Aucun nouveau FlameGraph n'est nécessaire pour une
revendication de performance absente ; les outils restent conservés.

Format clang-format 22.1.8 : 476 fichiers possédés, aucun écart final.
Nommage clang-tidy 22 avec les bases existantes : quatre unités C/C++ analysées,
six fichiers modifiés parsés, zéro diagnostic, 432 fichiers hors audit. Le test
C est aussi compilé/exécuté sur les deux OS ; le parseur Linux ne prouve pas les
branches Windows. Steering utilisateur, FlameGraph et intégrations préservés.
Aucune entrée historique n'est supprimée : leurs consommateurs Java/C restent
actifs. Ne les retirer qu'avec leur migration effective et les registrations.

Le grand DSL et la parité complète restent ouverts. following/recovery/afterStop,
orientation et contexte mixte gardent leurs écarts de transport explicites.
remaining.md demeure 17/22 ; aucune obligation large n'est cochée par ces sept tests.

<a id="java-native-context-chain"></a>
## Chaîne Java des contextes/requêtes natifs — P36d2

[Décision, alternatives et sources](architecture.md#java-native-context-chain).
NavigationContext et AgentPlanRequest sous rgn.navigation.context exposent les
owners C++ par les fonctions C qualifiées. Implémentations sous
internal.runtime.context, encodage sous internal.transport.context. Aucun
algorithme Java ni nouveau NativePlan/session. Le chargement explicite de la
bibliothèque ne requiert plus d'instancier un planner Ground pour ce chaînage.

```java
NavigationContext.load(library);
try (var navigation = NavigationContext.ground(groundSetup, sampler, setupLimits);
     var request = navigation.agent(body, requestLimits)) {
    try (var profile = configuredProfile()) {
        request.usingProfile(profile);
    }
    request.in(currentWorld).planning(planningWorld).from(initial).goal(destination);
    try (var session = request.openSession(revisions, planningWork)) {
        // advance, admission explicite, puis commandes/reçus existants.
    }
}
```

L'hôte fournit Ground (mesh/frame/source/quotas) ou Volume (domaine/variantes/
source/quotas), sampler/classify, corps et validateurs. Les données géométriques
sont consommées une fois, puis partagées par le contexte natif. Le classify n'est
pas retenu après création ; le sampler Ground reste dans une scope jusqu'à la
fermeture du contexte et de ses dépendants. Le profil est réellement copié en
snapshot C++ lors de usingProfile : son wrapper Java peut être fermé avant open.

Les setters in/planning ont chacun une scope remplaçable. Les records sont copiés
par C, les stubs restent empruntés : publier la nouvelle scope seulement après
succès C, retirer l'ancienne ensuite, libérer la remplaçante sur refus. Au plus
deux scopes retenues, ancien+nouveau pendant une publication, sans historique.
Les nouveaux stubs ne sont même pas créés si le record dépasse maximumWireBytes.

Un NativePlan retient explicitement la requête Java, qui retient le contexte.
La racine est retirée après destruction C réussie, avec reachabilityFence en fin
de scope native, y compris refus de fermeture. Une fermeture refusée garde toutes
les arenas. Le nouveau NativeNavigationSession réutilise cet owner et le même
protocole de snapshot/remplacement déjà présent. Aucun Cleaner/GC ne remplace
close : plans/sessions puis requête puis contexte. Le test sous GC vérifie la
présence de la racine avec les appels physiques suivants ; ce seul passage GC
ne constituerait pas une preuve suffisante sans le champ et les fences relus.

HostCallbacks conserve ses comportements existants avec parent nul. La nouvelle
requête utilise un parent unique pour les erreurs du sampler capturé. Deux sinks,
lookup/reset O(1), nettoyage avant appel et erreurs de current/planning/sampler
remontées avec leur cause Java. Le confinement owner-thread et CallGuard C restent
les barrières finales ; création réentrante respecte les sorties C inchangées et
rend le statut REENTRANT, pas un faux rapport READY.

maximumWireBytes borne les records/arrays de conversion, séparément des grants,
geometry/input/capture/search/sequence/sampling natifs. Les contrôles fixes des
owners et le code/métadata des stubs JDK sont exclus du payload logique, ainsi que
padding, VM et RSS. Profil et géométrie ne sont pas copiés par plan. Les sources
commentent O(T) triangles, O(V) variantes et O(1) racines/scopes ; aucune nouvelle
revendication de gain CPU ou RSS, FlameGraph conservé.

jextract 25 local régénère les deux plateformes avec les douze nouvelles signatures
et quatre records. La sonde profile_layout/NativeAbiContract vérifie aussi leurs
tailles/alignements et offsets sélectionnés : ContextLimits.inputBytes,
GroundGeometryInput.cells, ContextReport.status et AgentWorldInput.user. Les
checks de layouts antérieurs et le refus d'une bibliothèque ABI incompatible
restent en place. ABI 5 inchangée, additions seules. Pas de copie manuelle de layout.

Cinq catégories JVM NavigationContextContract :

- values : snapshots de profil après fermeture, endpoints/monde et deux plans
  sur un setup ; aucune nouvelle classification Volume à l'ouverture.
- ownership : refus de fermeture/mutation sous dépendance, thread, réentrance
  depuis la validation et création imbriquée, racine Java gardée sous GC,
  256 remplacements de chaque monde puis arrivée avec les derniers callbacks.
- journeys : Ground/Volume × statique/LPA*, mêmes versions, admission distincte
  et commandes intégrées par ExecutionDriver, sans affecter l'endpoint aux reçus.
- resources : setup/wire/grant exact puis moins un, statique et session, zéro,
  quotas de records du setter et aucun budget relevé implicitement.
- epochs : exceptions current/planning et sampler avec leur cause, nouvelle
  demande explicite après erreur sans contamination, refus physique noPath,
  snapshot ancien et classify synchrone refusé.

Régressions Java directes GroundContract, GroundSessionContract et VolumeContract,
avec leurs parcours, physique, trois stratégies incrémentales, reçus et reprises.
Deux anciennes fixtures réutilisaient le builder consommé au premier terminal :
correction ciblée en recréant explicitement un builder, sans changer la production
ni retirer les assertions WORK_LIMIT/accélération/noPath. Les cinq C du contexte
sont rejoués. Résultat du 10 novembre 2026 : **14 entrées distinctes par OS**,
Windows/Linux : cinq nouveaux JVM + NativeAbi + trois régressions JVM + cinq C.
Les répétitions de vérification ne gonflent pas ce compteur.

```text
./gradlew --offline --no-daemon :rgn-java-bindings:generateFfm -Prgn.jextract=<distribution25-locale>
cmake --build <bindings> --parallel 2 --target rgn_java_profile_layout rgn_java_abi_mismatch
ctest --test-dir <bindings> --output-on-failure --parallel 2 -R "^rgn[.]java-context-"
./gradlew --offline --no-daemon :rgn-java-bindings:testNavigationContextValuesJava :rgn-java-bindings:testNavigationContextOwnershipJava :rgn-java-bindings:testNavigationContextJourneysJava :rgn-java-bindings:testNavigationContextResourcesJava :rgn-java-bindings:testNavigationContextEpochsJava :rgn-java-bindings:testNativeAbiJava :rgn-java-bindings:testGroundJava :rgn-java-bindings:testGroundSessionJava :rgn-java-bindings:testVolumeJava -x :rgn-kernel:buildNative -x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm
```

Sous Windows : gradlew.bat/JDK25. Sous Linux : JDK25 et project-cache-dir
build/gradle/root/cache. Exclusions seulement après construction réelle des
prérequis ; jextract, arbres et paquets existants réutilisés. Aucun paquet ajouté
ou essai Studio/Paper pour ce lot. Mesures identiques sur les deux OS :

| Cas | Setup natif (crédits) | Wire Java setup (octets) | Plan statique (crédits) | LPA* (crédits) |
| --- | ---: | ---: | ---: | ---: |
| Ground | 127966 | 496 | 756 | 46363 |
| Volume uniforme | 5 | 304 | 126 | 496 |

Ce sont des compteurs de ces cas, pas une comparaison CPU ni une borne générale.
Les limites exactes puis insuffisantes sont qualifiées séparément pour ces champs.
Formatage Java clang-format 22 idempotent et tokens conservés sur douze fichiers
modifiés (anciennes fixtures limitées à leurs méthodes) ; C/C++ 476 conformes.
Nommage clang-tidy 22 : sonde C seule parsée, zéro diagnostic, 474 fichiers hors
audit ; ne pas en déduire une revue de toutes les branches/propriétaires.

Les profils orientés, afterStop et le contexte mixte ne sont pas encore exposés
par cette nouvelle chaîne. Les services Java directs déjà disponibles restent
actifs. Les sous-chaînes following/execution/recovery natives et la parité complète
restent à raccorder ; ce lot ne ferme ni T172 ni les cinq obligations globales
(remaining 17/22). Steering utilisateur, licences et intégrations conservés.


<a id="profile-following-recovery-bindings"></a>
## Suivi/reprise du profil et diagnostics C/Java — P36e1

Le 10 novembre 2026, Following/Execution sont raccordés aux mêmes sous-chaînes
NavigationProfileBuilder via les sections C existantes. Java expose
`following(ProfileFollowing.Parameters).linear(...).weights(...).axes(...)
.guideRecovery(...).end()` et
`execution(NavigationSections.Execution).recovery(...).end()`.
Les overloads anciens règlent toujours le niveau commun. Aucune logique de
navigation/récupération n'est copiée en Java. [Décision, alternatives et sources](architecture.md#profile-following-recovery-bindings).

**ABI courante : 6.** Les DTO RgnNavigationExecution, RgnExecutionReport,
RgnNavigationCompositionLimits et RgnNavigationCompositionReport ont changé.
Les anciennes preuves ABI 5 des sections historiques restent historiques ;
elles ne qualifient pas ces nouveaux layouts. Recompiler les consommateurs C,
régénérer FFM et utiliser le JAR avec la bibliothèque de même ABI. Le contrôle
NativeLibrary refuse une bibliothèque ABI 5 avant l'accès aux records. Aucun
nouvel artefact SDK n'est publié et aucun ancien paquet n'est présenté comme
compatible avec ces DTO.

Le bloc Execution optionne NavigationRecoverySettings par valeur : enveloppe
position/vitesse, afterDeviation, afterStaleInput et rejoinDuringPhase. Il
utilise la permission Execution existante. Une substitution entière avec reprise
absente la retire ; les snapshots principal et réparable conservent les origines
réelles. Le rapport natif/Java transmet l'action et stopObserved, en conservant
le problème initial (DEVIATION, source STALE, actionneur UNSUPPORTED). Un reçu
inconnu conserve l'autorité et la commande, ne prouve aucun arrêt et n'est pas
une autorisation de resoumettre l'effet. Seul le reçu appliqué d'interruption
rend stopObserved vrai. STOP_THEN_REPLAN ne lance aucune recherche/admission.

Les cinq catégories nouvelles sont définies avant code dans
[le périmètre de développement](../tools/test/DEVELOPMENT.md) : valeurs/origines/
permissions, ownership, parcours/reprise/reçus, quotas, versions/capacités/refus.
Le banc JVM ajoute cinq tâches testProfileRecovery{Values,Ownership,Journeys,
Resources,Epochs}Java, intégrées à check. Il utilise les mêmes fixtures Ground/
Volume et l'actionneur d'intégration existant : les reçus de déplacement viennent
de l'intégration des accélérations, jamais de l'affectation de la destination.
Le retarget est réellement proposé par le kernel, puis refusé par cet actionneur
sans support ; son arrêt est réellement appliqué sous la même autorité. Les cas
de reprise font BEGIN puis ADVANCE intégré avant la perturbation : la vitesse
observée est non nulle et l'interruption intègre un vrai freinage. Après ce
renforcement, seules Journeys/Epochs sont relancées sur chaque OS et passent.

Preuves Windows x64 et Linux x64 : **43 entrées distinctes par OS**
(12 C, 16 JVM, 15 natives directes).

- C : cinq rgn.java-section-request-* enrichis (composition native, copie de
  clés/poids, deux snapshots, permissions, refus invalides et frontières exactes),
  cinq rgn.java-context-*, rgn.java-ground-contract et rgn.java-volume-contract.
- JVM : cinq testProfileRecovery*Java, testNativeAbiJava,
  testProfileCompositionJava, testSectionRequestJava, cinq testNavigationContext*
  Java, testGroundJava, testGroundSessionJava et testVolumeJava.
- Natif direct : cinq rgn.navigation-profile-following-*, cinq
  rgn.navigation-recovery-policy-* et cinq rgn.navigation-retarget-*.

Le profil de référence suivant/reprise consomme **187 crédits**, **1 238 octets
wire Java** et **1 472 octets au pic du staging natif** sur chaque OS. Les trois
bornes exactes passent et chaque borne moins un refuse, sans profil publié.
Trois poids passent, deux/zéro autorisés refusent. Ce sont des compteurs de
ressources définis, pas une mesure CPU/RSS. Les anciens crédits de contextes
Ground/Volume restent identiques dans leurs régressions directes.

Les probes C/FFM comparent tailles, alignements et offsets, dont les quatre
nouveaux layouts de reprise/Execution, et la bibliothèque incompatible est
refusée. Jextract 25 et JDK 25 déjà présents sont réutilisés sur chaque OS.
Clang-format 22.1.8 : 476 fichiers RGN conformes. Audit nommage ciblé : 6/6
chemins C/C++ modifiés parsés, aucun diagnostic ; 426 chemins hors périmètre,
aucune couverture globale revendiquée. Java formaté avec conservation des
tokens/idempotence ; types qualifiés uniquement dans imports ou par owner
imbriqué importé. Steering utilisateur préservé.

Limites : les blocs nouveaux couvrent profil et requêtes autorisées ; l'entrée
commune historique n'expose pas encore la politique de reprise complète. Aucun
choix de profil n'est annoncé comme origine commune. Pas de campagne globale
Studio/Paper, pas de publication de paquet, aucun gain de performance annoncé.
Le contexte mixte/orienté et afterStop
restent ouverts. Cette unité ne clôt ni T172 ni les cinq obligations globales.


<a id="owned-stop-restart-binding"></a>
## Preuve d'arrêt et afterStop C/Java — P36e2

Le 10 novembre 2026, les trois opérations C additives rgnExecutionCaptureStop,
rgnNavigationStopDestroy et rgnAgentRequestAfterStop raccordent les valeurs et
builders C++ existants. Les layouts antérieurs ABI 6 sont conservés ; quatre
nouveaux records de données sont ajoutés aux probes C/FFM. Utiliser le JAR et la
bibliothèque natifs reconstruits à cette révision : une ancienne bibliothèque
ABI 6 n'a pas forcément ces nouveaux symboles. [Décision et sources](architecture.md#owned-stop-restart-binding).

Java expose `execution.stopped(captureLimits)` puis
`request.afterStop(proof, observed, connector, setupLimits)` ; proof et connector
sont optionnels explicitement. Une preuve vide conserve le problème natif et
l'ouverture refuse, sans ouvrir une demande ordinaire. Une vraie preuve est une
copie native scellée des faits d'interruption appliquée. Elle ne retient ni
ancienne exécution/plan/session, ni callback/monde/arena. Ses Info copiées sont
indépendantes du handle. Fermer les anciens owners après capture, puis la preuve
et le profil de connector après afterStop, laisse la nouvelle demande valide.

Le connector partage par clé un modèle déjà sélectionné du profil hôte explicite,
avec durée propre. Le lookup a maximumWork/maximumKeyBytes publics ; le rapport
de setup expose status/work et le wire Java. L'ouverture consomme un nouveau
grant fourni ; l'admission utilise une nouvelle identité et les commandes sont
appliquées sous cette seule autorité. Un vieux reçu, un diagnostic stopObserved,
une implémentation Java étrangère ou un corps libre ne remplacent pas la preuve.
La géométrie actuelle, les révisions et le corps restent vérifiés par le kernel.

Périmètre qualifié Windows x64 et Linux x64 : **31 entrées distinctes par OS**
(10 C, 16 JVM, 5 C++ natives directes), sans campagne globale :

- C : cinq rgn.java-stop-{proof,ownership,journeys,resources,epochs} dans
  navigation_context_contract.c, puis cinq rgn.java-context-* directs.
- JVM : cinq testStopRestart{Proof,Ownership,Journeys,Resources,Epochs}Java,
  testNativeAbiJava, cinq testNavigationContext*Java et cinq testProfileRecovery*
  Java. Les tâches nouvelles sont inscrites dans check.
- C++ : cinq rgn.navigation-restart-{values,authority,journeys,resources,epochs}.

La catégorie parcours exécute Ground/Volume × statique/LPA* × sans/avec connector :
ancien BEGIN puis ADVANCE réellement intégré, vitesse mesurée non nulle,
interruption UNKNOWN sans preuve, freinage appliqué, capture, fermeture des
anciens owners, nouvelle demande et arrivée observée. Avec connector, le départ
canonique diffère du stop : le raccord est réellement préparé et exécuté ; aucune
affectation de destination ne fabrique son reçu. Les essais couvrent GC,
fermeture du profil/proof après copie, mauvais thread C/JVM, fermeture réentrante
par callback réel, nullopt sans fallback, nouveau source refusé sans connector
et accepté avec préparation, mauvais corps, modèle inconnu, cause callback et
refus de réutiliser l'ancienne identité. Les capacités absentes restent refusées.

Bornes du fixture sur chaque OS : owner de preuve **160 octets**, capture Java
**168 octets wire**, setup avec connector **211 octets wire**, lookup d'une clé
ASCII de 11 octets dans un profil à un modèle : **13 crédits** (1 métadonnée +
11 contenu + 1 publication), sans connector **1 crédit**. Les bornes exactes
passent ; chaque borne moins un refuse. La préparation du nouveau plan est
rejouée avec son travail mesuré exact puis moins un. Les grants nuls natifs
refusent ; aucun owner/effet n'est publié sur manque de ressources de setup.
Ces compteurs excluent contrôles allocateur/VM, coût hôte et ressources des
autres owners ; aucune mesure CPU/RSS ni amélioration de vitesse n'en découle.

Jextract/JDK 25 installés, arbres existants et bibliothèques réutilisés ; pas de
copie SDK ni publication de paquet. C++ : 478 fichiers RGN conformes à clang-format 22.1.8 ; Java : neuf fichiers
modifiés formatés avec conservation des tokens/idempotence. Audit nommage :
8/8 chemins C/C++ touchés parsés, aucun diagnostic et aucune unité touchée non
parsée ; 432 chemins hors périmètre, aucune couverture globale revendiquée.
Les dépendances check/StopRestart/ABI sont vérifiées par dry-run sans exécuter
la campagne globale. Steering utilisateur préservé. Les modèles hôtes non exposables dans
les profils, l'entrée commune complète de reprise et les contextes mixtes/orientés
restent ouverts dans T172 ; ce raccord ne ferme pas les obligations globales.


<a id="common-profile-assembly"></a>
## Assemblage de profil et configuration commune C/Java — T172 P36e3

Qualification du 10 novembre 2026, implémentation `96203c038`.
Les grands chaînages sont définis d'abord par les builders C++, puis représentés
par les bindings. Cette unité complète leur configuration commune ; elle ne
termine pas tout le DSL. [Décision, alternatives et sources](architecture.md#common-profile-assembly).

Le transport possède une seule entrée rgnNavigationProfileAssemble, avec un DTO
de setup agrégé. Les trois variantes Compose et RgnNavigationSteeringLayers
sont retirés avec leurs consommateurs C/C++/Java. ABI **7**, probes C/FFM mises
à jour et incompatibilité refusée avant navigation. Les exports PE et ELF
contiennent Assemble et aucun des trois Compose. Les générations par OS
contiennent Assembly, sans source résiduelle de l'ancien DTO. Les cinq anciennes
fabriques sans consommateur Java quittent la whitelist ; leurs exports C encore
consommés sont conservés. Les packages préexistants ne sont pas republiés.

En Java, le builder composé propose common(NavigationSections, ConfigurationLimits)
à la place de commonSteering. Il possède les valeurs et acquiert le choix natif.
Les blocs communs complets sont construits avant la capture C++, dans le même
NavigationSettings ; les couches profil/requête restent résolues exclusivement
par le kernel. Une reprise commune reste COMMON dans les deux snapshots.
Le remplacement d'un bloc retire ses données legacy inactives, sans désactiver
la validation des couches réelles masquées par une autre couche.

strategy/incremental communs sont exclusifs. Les ressources incrémentales communes
ne créent pas une réparation ; famille/révision/ressources de repair restent
explicites. ProfileComposition.Settings reçoit les deux caps globaux de suivi,
maximumFollowingCandidates/maximumFollowingBytes, sans défaut implicite. La
publication garde aussi le cap du bloc sélectionné. Le banc C vérifie qu'un cap
local insuffisant refuse même si le cap global suffit. Zéro ne renouvelle rien.

**80 entrées distinctes par OS**, toutes passantes sur Windows/Linux x64 :

| Périmètre ciblé | Entrées | Comportements exercés |
|---|---:|---|
| Kernel C++ | 10 | Profil fluent et suivi : valeurs, ownership, validation, quotas, consommateurs |
| Consommateurs C++ du binding | 10 | Profils de programme et phases : couches, permissions, vie, quotas, réalisation/continuation |
| Contrats C | 32 | Section/profile/movement requests, steering de profil, Ground/Volume, contexte et arrêt |
| JVM nouvelles catégories + ABI | 6 | Commun : valeurs, permissions, ownership, ressources, physique ; tailles/alignements/offsets et incompatibilité |
| Régressions JVM directes | 22 | Composition/sections/programme/phases, Ground/Volume, contexte, reprise et afterStop |

Les cinq catégories Common vérifient les snapshots principal/réparable,
les substitutions atomiques, les permissions, une valeur invalide même masquée,
le conflit stratégie/famille, les copies immuables, le remplacement et la
consommation du builder. Les programmes migrés conservent leurs tests de fermeture
de source, remplacement, GC et réentrance. La physique exerce Ground/Volume ×
statique/LPA* : admission réelle, mouvement, déviation, reçu UNKNOWN puis freinage
appliqué sous la politique commune. Aucun succès synthétique ni autorité remplacée.

Le témoin commun Java mesure **178 crédits de travail**, **1 382 octets wire**
et **128 octets de pic de table Following**, identiques sur les deux OS.
Les limites exactes réussissent ; travail/wire/table moins un et candidats
insuffisants ou nuls refusent. Ce sont des compteurs contractuels du témoin,
pas une mesure RSS, de débit ou un nouveau budget implicite. Aucun gain CPU
n'est revendiqué et aucune nouvelle campagne FlameGraph n'est justifiée par
une modification de transport sans revendication de performance.

Reproduction ciblée dans les arbres existants :
- Kernel : CTest `^rgn.navigation-profile-(following-|fluent-)`.
- C++ binding : `^rgn.java-(profile-steering-program-|steering-program-phase-)`.
- C : `^rgn.java-(section-request-|profile-request-|movement-request-|profile-steering-(selection|physics|resources|lifetime|continuation)$|ground-contract$|volume-contract$|context-|stop-)`.
- JVM : les cinq testProfileCommon{Values,Permissions,Ownership,Resources,Physics}Java,
  testNativeAbiJava ; puis testProfileCompositionJava, testSectionRequestJava,
  testProfileProgramJava, testSteeringRecipePhaseJava, testGroundJava,
  testGroundSessionJava, testVolumeJava et les cinq catégories de chacun des
  groupes testNavigationContext*Java, testProfileRecovery*Java, testStopRestart*Java.
  Ces tâches sont dans :rgn-java-bindings. Les exclusions buildNative/generateFfm
  ne s'appliquent qu'après construction/régénération effectivement réussies.

Génération jextract 25 réussie sur les deux OS, avec JDK 25 et outils déjà présents.
Sous Windows, le premier essai crash dans libclang ; diriger TEMP/TMP natifs vers
le scratch canonique existant résout cet essai. Le task applique désormais ce
réglage à son seul enfant. Il retire son output généré possédé avant génération,
sans suivre les liens ; une erreur reste fatale. Pas de nouvelle copie SDK/cache.

Format C++ 22.1.8 : **478 fichiers, zéro modification puis zéro écart**.
Audit de nommage ciblé : **11/11 chemins modifiés parsés, zéro diagnostic** ;
423 chemins hors périmètre, aucune couverture globale annoncée. Dix fichiers
Java : tokens conservés et format idempotent ; pas de types qualifiés hors imports.
Édition utilisateur docs/edgn/steering.txt conservée et exclue des commits.

Les contextes mixtes/orientés, les modèles hôtes non exposés dans les profils,
les autres écarts du grand DSL et les cinq obligations globales restent ouverts.
remaining.md reste **17/22**. Aucune campagne Studio/Paper globale, modification
Foxglove, nouvelle copie de package ou qualification générale n'est déduite.


<a id="oriented-native-context"></a>
## Qualification du contexte C++ orienté — T172 P36f1a

Le 10 novembre 2026, **13 contrôles ciblés par OS** passent sur Windows/Linux :
trois nouvelles catégories context-journeys/capabilities/epochs du banc
oriented-following, cinq régressions owner-plan/session/world-pose/capability/epochs
et les cinq contrats navigation-context existants. Le produit runtime n'est pas
modifié : cette unité ajoute la preuve que le grand chaînage natif conserve les
services physiques orientés, avant leur exposition dans la requête C/Java.
[Décision, audit des écarts et sources](architecture.md#oriented-native-context).

Le parcours couvre les quatre combinaisons corps avec/sans appui × statique/D* Lite,
avec interpolation de pose hôte, préparation, admission explicite, balayage du
corps tournant et arrivée observée. Le builder et le handle de capture initiaux
sont retirés avant l'ouverture ; la requête locale l'est avant advance/admission.
Le snapshot et le live gardent leurs rôles ; l'exécution ne consulte pas le
snapshot et conserve ses services de pose live. Aucun crédit n'est renouvelé.

Les refus vérifient current sans capacité de suivi orienté malgré un snapshot
capable, quota de policy nul, ancien guide après reanchor, seconde admission
sous autorité engagée et frame périmée en mouvement. Le guide et l'autorité sont
préservés selon leur état ; interruption/arrêt passent par les mécanismes existants.

Commandes, dans chaque arbre réutilisé :
```text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.oriented-following-contracts rgn.navigation-session-contracts
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure --parallel 2 -R "^rgn.(oriented-following-(context-|owner-(plan|session|world-pose|capability|epochs)$)|navigation-context-)"
```
Le PATH Windows inclut le MinGW configuré ; Linux s'exécute dans WSL. La
régénération CMake Linux est restée observée via son processus actif jusqu'à
compilation/fin, sans nouvelle copie de build ni redémarrage sur silence.

Format C++ 22.1.8 : 478 fichiers, un fichier formaté puis zéro écart.
Nommage ciblé : un chemin modifié parsé sur un, zéro diagnostic ; 442 chemins
hors périmètre. Aucun gain CPU/RSS, algorithme nouveau, campagne globale,
Studio/Paper, jextract ou package supplémentaire n'est déduit. L'édition
utilisateur de steering reste inchangée et exclue des commits.

**Limites :** ArcSource est une source avancée de test, pas la génération
Recast/SVO. Les providers générés orientés dans le contexte, les callbacks C/Java,
la composition mixte native avec catalogue résolu et le reste du DSL demeurent
à qualifier/implémenter. Le garde source/catalogue est conservé. remaining reste
17/22 ; ce succès de composition ne ferme aucune des cinq obligations globales.


<a id="oriented-context-world-transport"></a>
## Binding C de monde orienté dans la requête — T172 P36f1b

Qualification du 10 novembre 2026 : **26 contrôles ciblés par OS** passent sur
Windows/Linux, soit dix C (cinq contextes étendus et cinq arrêts) et seize JVM
de régression (contexte/reprise/afterStop, cinq chacun, plus ABI existante).
Les [13 contrats C++ préalables](#oriented-native-context) restent une preuve
séparée. [Décision, alternatives et sources](architecture.md#oriented-context-world-transport).

RgnAgentWorldBindings et rgnAgentRequestBindWorld exposent les services existants
HostWorld de suivi/pose live ou de pose snapshot, sous les deux rôles de requête.
Les anciens In/Planning continuent via le même décodeur. Les profils orientés
sont capturés à usingProfile ; capacité et frame sont vérifiés à l'ouverture,
indépendamment de l'ordre des setters. Le frame est aussi remis à zéro lors
du remplacement par un profil non orienté. Aucun modèle ou commande n'est créé
par le setter de monde.

Les cinq catégories C valeurs/propriété/ressources/parcours/révisions vérifient
Ground/Volume générés × statique/LPA*, entrée de monde complète et rôle valide,
refus sur services absents ou frame périmé avant callbacks, descripteurs copiés,
profil source fermé, snapshot indépendant, refus de mutation/fermeture avec
plans dépendants, réentrance et grant de recherche nul sans requête hôte.
Le scénario de parcours admet puis intègre les commandes du guide orienté,
consulte la pose intermédiaire à travers le token temporaire, refuse sa réentrée
et observe l'arrivée/libération. L'exécution ne consulte pas le snapshot de pose.

Un premier scénario demandait à la fois un retarget et une pose finale canonique
changeante sur deux phases. GDB a montré turns/interior/token nuls malgré l'arrivée :
les deux phases sont correctement protégées par phase_semantics. Les tests
séparent maintenant guide à jonction protégée (aucun retarget, pose finale exacte)
et guide à poses canoniques constantes (retarget, balayage, retour à la pose
finale). Les autres catégories vérifient le sampler de planning sur des poses
canoniques changeantes. Aucun garde, quota ou algorithme n'a été modifié pour cela.
Les fixtures orientées et intégrateurs existants sont réutilisés.

La régression Java qui attendait unsupported à usingProfile vérifie maintenant
le refus à open/openSession, avant callbacks, puis une ouverture après remplacement
par un profil ordinaire. Cela qualifie le changement de moment du contrôle et
les APIs existantes ; **la façade Java des nouveaux services n'est pas raccordée**.
Les nouveaux DTO/symbole ne sont pas encore dans la whitelist FFM ; leur probe
et génération viendront avec ce consommateur. Les seize JVM passent avec les
layouts inchangés déjà générés ; aucune nouvelle compatibilité ABI n'en est déduite.

Reproduction C : cible rgn_java_navigation_context_contract dans l'arbre du binding,
CTest `^rgn.java-(context-|stop-)`. JVM : les cinq testNavigationContext*Java,
les cinq testProfileRecovery*Java, les cinq testStopRestart*Java et testNativeAbiJava,
dans :rgn-java-bindings, avec buildNative/generateFfm exclus après produits natifs
construits et générations existantes vérifiés. Aucun check global ni Studio/Paper.

Format C++ 22.1.8 : 478 fichiers, trois puis un formatés au fil de ce lot,
zéro écart au contrôle final. Nommage : **4/4 chemins modifiés parsés, zéro
diagnostic**, 434 chemins hors périmètre. Deux Java : format idempotent et tokens
préservés. Aucun gain CPU/RSS, nouveau package/SDK/cache ou téléchargement.
Steering utilisateur préservé. Le fixture C repose sur les preuves hôtes de son
modèle ; il ne qualifie ni une physique Minecraft ni tous les corps/obstacles.
La façade complète et la composition mixte native avec catalogue restent ouvertes.


<a id="java-oriented-context-worlds"></a>
## Mondes orientés dans la requête Java — T172 P36f1c

Implémentation `e176a7189`, qualification du 10 novembre 2026 : **27 tâches JVM
distinctes par OS**, Windows/Linux x64, toutes passantes. Cinq nouvelles catégories,
une probe ABI C/FFM et vingt et une régressions directes. Le kernel conserve
les calculs, quotas, contrôles de frame et autorité ; Java transporte ses services.
[Décision, alternatives et sources](architecture.md#java-oriented-context-worlds).

World reçoit following/snapshotPose optionnels et exclusifs. Le constructeur à
trois champs reste utilisable. Les deux rôles passent par BindWorld et les mêmes
owners/arènes de requête. Exemple d'entrée live, avec imports des types indiqués :
```java
var live = new World(revision, gravity, validator,
    Optional.of(new Binding(frame, steeringHost, poseSampler, callbackBytes)),
    Optional.empty());
request.usingProfile(profile).in(live).from(start).goal(destination);
```
Le snapshot utilise Optional.empty() pour following et Optional.of(snapshotPose)
pour le second service, puis request.planning(snapshot). Chaque callback décrit
le monde et le corps hôtes ; aucun comportement nommé n'est ajouté au kernel.

| Catégorie nouvelle | Preuve exercée |
|---|---|
| values | Absence de capacité, frame périmé et snapshot manquant refusés avant callbacks ; pose canonique protégée préservée |
| ownership | Remplacement live/snapshot, wrappers retenus par les stubs après GC, profil source fermé, refus de close/mutation sous dépendants, thread et réentrance |
| resources | Caps live/snapshot exacts et moins un, refus conservant l'ancien scope, cap de Binding nul, grant de recherche nul, exceptions de pose/observation et causes Java |
| journeys | Ground/Volume générés × statique/LPA*, admission, correction d'orientation réelle, pose intermédiaire dans le balayage hôte, arrivée et libération observées |
| epochs | Observation périmée sans commande ; UNKNOWN puis APPLIED sur début/avance, pas de resoumission ; arrêt inconnu puis observé sous la même autorité |

Le snapshot de pose n'est pas interrogé par l'exécution. Les helpers existants
OrientedFollowingContract et ExecutionDriver fournissent le même host et le même
intégrateur, sans deuxième calcul de navigation. Une jonction à pose canonique
changeante est distincte d'une jonction éditable : le test conserve sa protection.
Le premier fixture Java avait confondu la distance de génération et l'accélération
de contrôle optionnelle ; son NO_PATH au sol était correct. Les données du test
ont été corrigées vers distance 3,25 et plafond de contrôle 100, comme le banc C ;
aucun garde physique ni algorithme n'a été relâché.

Seuils logiques issus des layouts, identiques sur les deux OS :

| Setup de monde | Octets wire du setup |
|---|---:|
| Sans service orienté | 80 |
| Suivi/pose live | 144 |
| Pose snapshot | 96 |

Les seuils 144/96 réussissent, 143/95 refusent. Après refus, les anciens callbacks
live ou planning sont encore utilisés par une ouverture réelle. Les buffers de
callbacks ont le cap explicite de Binding ; métadonnées/stubs JDK, contrôles natifs,
allocateurs et VM sont exclus. Ces valeurs ne mesurent ni RSS ni performances.

Jextract 25 et le probe C sont reconstruits avec les outils/arborescences existants
sur les deux OS. Le nouveau DTO mesure 24 octets, alignement 8, offset snapshotPose
16 dans les probes C/FFM. ABI incompatible refusée avant navigation. Les anciens
In/Planning sont absents des sources FFM et des classes compilées ; leurs appels
C encore vivants restent disponibles. Aucun SDK/package/cache supplémentaire.

Reproduction : les cinq :rgn-java-bindings:testOrientedContext{Values,Ownership,
Resources,Journeys,Epochs}Java et testNativeAbiJava. Régressions : les cinq de chacun
des groupes testNavigationContext*Java, testProfileRecovery*Java,
testProfileCommon*Java et testStopRestart*Java, plus testFollowingOwnersJava.
Les exclusions buildNative/generateFfm ne sont appliquées qu'après produits/probes
construits et générations effectivement réussies. Les nouveaux tasks sont dans
check ; aucune campagne check globale n'est exécutée.

Format C++ 22.1.8 : 478 fichiers, zéro modification/écart. Nommage ciblé : un chemin
C modifié parsé sur un, zéro diagnostic ; 476 chemins hors périmètre. Six Java :
tokens conservés, format idempotent ; le fixture partagé est formaté sur ses seules
plages touchées. Aucun nom de type qualifié par package hors imports. Les inputs
Studio/FlameGraph, Foxglove, licences et l'édition steering utilisateur sont préservés.

Limites : corpus hôte déterministe, pas une qualification Minecraft ni de toute
physique/forme de corps. La composition mixte native avec catalogue résolu,
les modèles hôtes non exposés et le reste du grand DSL restent ouverts. Aucun
pourcentage de maturité ou clôture d'une obligation globale n'est déduit de ce lot.

<a id="volume-exact-prefix-oracle"></a>
## Oracle des préfixes de coût géométriques Volume

Le 10 novembre 2026, la régression ciblée volume-search-routes retrouve une
assertion antérieure incompatible avec les coûts exacts déjà utilisés par la
recherche : le test additionne les doubles en arrondissant après chaque arête,
alors que les préfixes publiés arrondissent leur somme exacte une seule fois.
Au préfixe 14 : valeur publiée 19.916079783099615, somme itérative
19.916079783099619. Aucun coût/algorithme de production n'est corrigé pour cela.

Le défaut est reproduit en compilant le header VolumeSearchSpace, son source et
le test depuis HEAD 3505eaea3, liés au même noyau de recherche inchangé. Le petit
répertoire temporaire du témoin sous l'arbre Windows existant est vérifié puis
supprimé ; aucun second SDK ou arbre de build n'est conservé.

Le test emploie maintenant le CostOracle bitset indépendant déjà utilisé par les
tests search/cost. Il vérifie chaque préfixe et le coût final par égalité exacte
après un seul arrondi, sans epsilon ajouté ni calcul de production réutilisé.
Les cinq catégories volume-search (routes, anchors, availability, validity,
resources) passent sur Windows et Linux dans les arbres existants, comme les
consommateurs directs sélectionnés lors du travail sur les ports Volume.

<a id="native-volume-ports"></a>
## Ports Volume natifs — T172 P36f2a

Le 10 novembre 2026, la surcharge à table d'ancres de
buildVolumeMovementSource et le mode VolumeSearchPorts réutilisent les noyaux
Volume existants avec des ports ordinaires entrants/sortants. La surcharge
historique conserve ses endpoints dirigés. Le garde source/catalogue du builder
natif reste intact : ce prérequis ne qualifie pas encore le grand raccord mixte.
[Contrat](kernel.md#native-volume-ports),
[décisions, alternatives et trois sources indépendantes](architecture.md#native-volume-ports).

Cinq catégories volume-movement-ports passent sur Windows et Linux :

- values : états complets possédés après destruction/modification des inputs,
  ports coïncidents distincts, un seul port et son centre d'ID 1, endpoints
  hors table/vides, état invalide non terminal, sélection vide et but explicite.
  Le constructeur géométrique historique avec coordonnées {} reste non ambigu.
- incidence : oracle all-pairs indépendant des générateurs natifs, 117 états,
  2 658 propositions, cinq ports, deux variantes et plusieurs choix/durées/horizons.
  Comparaison exacte de outgoing/incoming/describe, modèles, requêtes et IDs,
  avec cellIds ordinaires puis XOR UINT32_MAX et ordre provider variable.
- routes : trajet physique nécessitant cinq ports (centre de feuille hors horizon),
  trajet inverse, deux tables enfants et leurs transferts dirigés dans le join
  réparable existant. Chaque phase choisie est préparée à nouveau et le corps
  validé ; une fermeture collisionne réellement et refuse le chemin.
  LPA* trouve, répare en noPath puis retrouve le chemin sous de nouveaux snapshots
  explicites et la même source. Aucun changement de table/IDs/autorité implicite.
- resources : work et quota retenu exacts puis moins un, libération totale des
  échecs, refus upstream distinct du cap, work incoming exact/moins un, scratch
  nul et stride de propositions insuffisant. Le petit fixture de cinq ports
  retient un pic privé de 560 octets et consomme 8 crédits de construction puis
  331 pour son incoming mesuré sur chaque OS. Géométrie, modèles, contrôles,
  allocateur et recherche ont leurs stockages séparés ; ce chiffre n'est pas le RSS.
- epochs : édition du Volume, mutation de modèle pendant incoming et réentrance
  ignorée par le sink ; refus/latch avant de poursuivre la publication.

Les **52 contrôles ciblés par OS passent** : cinq nouveaux, dix existants
VolumeSearch/VolumeMovement, dix-sept JoinedMovement, quatre MovementSearchGraph,
quinze navigation (dont sessions mobiles et contexte), et le contrat consommateur
C++ du noyau. Les cinq nouvelles catégories passent aussi sous Linux avec
AddressSanitizer, UndefinedBehaviorSanitizer et detect_leaks=1, zéro diagnostic.
Les arbres existants servent tous les builds ; aucun paquet/SDK/cache nouveau.

Reproduction dans build/gradle/products/rgn-kernel/native/{Windows,Linux} :

```text
cmake --build <tree> --parallel 2 --target rgn.volume-movement-contracts rgn.volume-search-contracts rgn.joined-movement-contracts rgn.movement-graph-contracts rgn.navigation-contracts rgn.navigation-session-contracts rgn.kernel-build-contract
ctest --test-dir <tree> --output-on-failure --parallel 2 -R '^rgn[.](volume-(search|movement)-.*|joined-movement-.*|movement-graph-(volume|repair|resources|validity)|navigation-(selection|journeys|validity|resources|repaired-preparation|session-(native|native-dstar|native-original|mobile-native|mobile-original)|context-.*)|kernel-build-contract)$'
```

Sur Windows, le PATH inclut le MinGW configuré avant exécution. Sous Linux,
la cible existante rgn.volume-movement-sanitized est construite, puis exécutée
pour ports-values, ports-incidence, ports-routes, ports-resources et ports-epochs
avec ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 et
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.

Formatter 22.1.8 : --write puis --check, 478 fichiers, aucun écart final.
Audit de nommage ciblé : six chemins C++ modifiés parsés sur six, aucun non parsé,
zéro diagnostic, 445 autres chemins hors périmètre (pas de qualification globale).
Le [défaut d'oracle préexistant](#volume-exact-prefix-oracle) est corrigé dans un
commit distinct ; aucun epsilon ou affaiblissement du noyau n'est utilisé.

Limites : graphe discret et hôte de corps déterministe ; pas de preuve de
complétude continue ni de gameplay Paper/Studio. Les scans de ports sont linéaires,
sans gain de performance revendiqué ; un index spatial demanderait des mesures
sur de vrais nombres de ports. La composition native sous le profil résolu, sa
capture/copie bornée, les modèles hôtes non exposés et la migration C/Java restent
ouverts. Backlog global inchangé 17/22. Licences, FlameGraph, Foxglove et steering
utilisateur préservés ; aucun ancien runtime, stub ou nouveau fichier par situation.

<a id="native-source-composition"></a>
## Composition native sous profil résolu — T172 P36f2b

Le 10 novembre 2026, NavigationBuilder::composition prépare les domaines et
transferts par un seul service natif, commun aux plans et sessions. Les branches
Ground/Volume et leur ownership sont aussi centralisés ; le Proposals de Session
et les deux assemblages dupliqués disparaissent. Le contexte capture possède
les tables/variantes/clés une fois sous quota, puis partage providers et géométrie.
[Contrat](kernel.md#native-source-composition),
[décisions, alternatives et quatre sources indépendantes](architecture.md#native-source-composition).

Cinq catégories navigation-source passent sur Windows et Linux :

- composition : véritable parcours Ground/Volume/Ground à six ports et six liens,
  préparation physique puis arrivée par intégration des commandes existantes.
  Un override de modèle/coût est effectivement sélectionné ; un horizon nul
  supprime les voisins automatiques et produit noPath. Sélection vide, clés
  inconnues/non sélectionnées, doublons et choix explicites concurrents refusés.
- ownership : capture après destruction/mutation des tables et clés originales,
  configuration conservée, deux corps avec leurs samplers distincts, fermeture
  du contexte et refus d'un corps inconnu. Une mutation de révision de modèle
  pendant acquire est reproduite avant correction : le plan était publié malgré
  un profil résolu antérieur. Les clés référencées sont maintenant revalidées
  après acquisition et avant publication ; le même contre-exemple est refusé.
  Les modèles publiés restent immuables par contrat, sans cache de versions.
- resources : work d'ouverture et caps agrégés retenu/scratch exacts puis moins un,
  nombres de ports/transferts/références et octets de clés, mémoire de capture,
  zéro work sans callback, échec upstream et nettoyage complet. Exceptions hôtes
  et réentrance ignorée sont transportées sans publier de résultat partiel.
  Le petit témoin à six ports retient un pic de **3 824 octets**, utilise un pic
  de scratch de **1 232 octets**, **760 crédits** de préparation de source et
  **764 crédits** d'ouverture sur les deux OS. Géométrie, modèles, payloads hôtes,
  contrôles standards et recherche sont séparés ; ce n'est pas une mesure RSS
  ni une revendication d'accélération.
- frames : rotation cardinale puis générale et translation du Volume, endpoints
  locaux transportés une seule fois, départ Volume et parcours Volume seul sans
  acquisition Ground inutile ; bornes de round-trip invalides refusées.
- repair : IDs des ports publiés en lecture, LPA* réparant un transfert fermé
  vers un autre passage sous nouveau snapshot et incidences déclarées. Une
  commande UNKNOWN conserve l'ancienne autorité ; seul l'arrêt appliqué permet
  une nouvelle admission. Aucune reprise ou augmentation de budget implicite.

Le fixture de réparation distingue désormais sampler immuable, snapshot de
planning et monde courant : le solveur trouvait déjà le détour en 13 518 crédits,
mais le fixture présentait planning 2/current 1 à la préparation physique. La
permission incrémentale doit aussi être explicitement donnée au profil. Corriger
ces inputs ne relâche aucune validation de production et n'augmente aucun cap.

Les **73 contrôles ciblés par OS passent** : 66 natifs (cinq nouveaux, 61
régressions directes navigation/session/context/agent/restart/snapshot,
JoinedMovement et consommateur C++), puis sept contrats C Ground/Volume/contexte
reliés au noyau courant. Les cinq nouvelles catégories passent aussi sous Linux
avec AddressSanitizer, UndefinedBehaviorSanitizer et detect_leaks=1, zéro diagnostic.
Les consommateurs C sont des régressions du noyau ; ils n'exposent pas encore
la nouvelle composition. Pas de changement d'ABI C, ni qualification Java déduite.

Reproduction dans les arbres natifs existants :

```text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.joined-movement-contracts rgn.navigation-contracts rgn.navigation-session-contracts rgn.kernel-build-contract
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure -R '^rgn[.](navigation-source-.*|joined-movement-.*|navigation-(configuration|selection|journeys|validity|resources|repaired-preparation|session-.*|context-.*|agent-.*|restart-.*|snapshot-.*)|kernel-build-contract)$'
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2 --target rgn_java_contract rgn_java_volume_contract rgn_java_navigation_context_contract
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure -R '^rgn[.]java-(ground-contract|volume-contract|context-.*)$'
```

Sous Linux, construire rgn.joined-movement-sanitized et exécuter native-composition,
native-ownership, native-resources, native-frames et native-repair avec
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 et
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1. Sous Windows, le PATH du lancement
direct inclut le MinGW configuré. Aucun nouveau SDK, paquet ou arbre de build.

Formatter 22.1.8 : --write puis --check, **481 fichiers**, aucun écart final.
Nommage ciblé : **8 chemins C++ modifiés parsés sur 8**, zéro diagnostic/non-parsé,
428 autres chemins hors périmètre. Steering utilisateur inchangé (SHA-256
611e43b7e3431198402d001069d207b261fe963e78d66bcf9c530bc280428bae), licences,
Foxglove, FlameGraph et références préservés.

Limites : hôte déterministe et graphe discret, sans qualification gameplay
Studio/Paper ni complétude physique continue. La migration du transport mixte
C/Java, les modèles hôtes non exposés et les sources avancées/régionales sous
catalogue restent ouverts. Backlog **17/22**, T172 et objectif global ouverts.

<a id="profile-composition-transport"></a>
## Profils mixtes C/Java sur la composition native — T172 P36f2c

Le 10 novembre 2026, les ouvertures mixtes à profil, statiques et réparables,
consomment NavigationBuilder::composition avec la configuration complète. La
sélection de rôles/modèles/durées et le join réparable C sont retirés de cette
branche, avec withoutMovementSelection et RevisableMixedSource. Les IDs de ports
publiés viennent de la session native. Le témoin C++ mixed_parity passe aussi
par le DSL public avec les owners de géométrie/sampler, sans graphe réassemblé.
[Contrat](kernel.md#profile-composition-transport),
[décisions, limites et trois sources indépendantes](architecture.md#profile-composition-transport).

Le premier essai JVM échoue sur « refusal precedes host queries » : une sélection
invalide atteignait la construction des providers. Ce contre-exemple est conservé.
Le précontrôle checkNavigationSourceSelection réutilise maintenant les mêmes
calculs natifs de clés/rôles/durées sous quota avant la géométrie. La préparation
revalide après les callbacks ; aucun cache ou résultat prévalidé ne remplace les
contrôles physiques. L'assertion Java passe avec ce correctif, sans modification
des tests Java ni réintroduction du sélecteur C.

Le contrat C couvre cinq catégories significatives dans son exécutable existant :

- parcours physiques : cinq phases et arrivée observée, commandes/reçus, maintien
  d'autorité sur receipt inconnu, lissage et validation des corps ;
- sélection/refus : rôles ou transferts inconnus, doublons, liste vide, pointeur
  de clé absent, durée interdite et refus physique. Les refus de sélection/wire
  précèdent sample/classify/validate ; un cap enfant nul reste un vrai refus ;
- frames : translation, rotation cardinale/générale, état local et erreurs de
  round-trip, avec refus explicites plutôt que snap ;
- ressources : overflow de somme des caps avant callback, scratch nul,
  input/count/work insuffisants, ouverture au grant exact puis un crédit de moins.
  Le petit témoin à quatre modèles mesure **269 951 crédits** pour son ouverture
  complète sur les deux OS, providers inclus ; ce n'est pas le coût de recherche
  d'une scène réelle ni une revendication de performance ;
- ownership/réparation : fermeture du profil avant progression de session,
  crossing IDs provenant du kernel, snapshot remplaçable distinct du monde live,
  fermeture des transferts réparant vers noPath sous la même source et grants.

Les cinq navigation-source-* natifs restent verts. Le cas resources vérifie aussi
un précontrôle sans géométrie/sampler, sans callback ou payload retenu, son grant
exact/moins un et son scratch nul. Les trois frames du témoin C++ produisent les
mêmes traces que Java : phases, modèles, états, coûts, supports, commandes et
arrivée. testMixedJava exerce aussi les ouvertures à profil et le smoothing,
les mondes orientés, LPA*/D* Lite/D*, les refus et les receipts.

Les **neuf contrôles ciblés par OS passent** : cinq catégories natives, contrat C,
témoin C++ de parité, testMixedJava et testMixedParityJava. Les cinq catégories
natives passent aussi sous Linux avec ASan/UBSan, detect_leaks=1, zéro diagnostic.
Les bibliothèques et témoins ont été reconstruits contre le noyau courant avant
leurs consommateurs. ABI C **7** inchangée, header C/layouts et Java inchangés ;
la génération FFM existante est réutilisée, aucun algorithme Java ajouté.

Reproduction après builds ciblés dans les arbres existants :

```text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.joined-movement-contracts
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure -R '^rgn[.]navigation-source-'
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2 --target rgn_java_mixed_contract rgn_java_mixed_parity
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure -R '^rgn[.]java-mixed-(contract|parity-native)$'
./gradlew --offline --no-daemon :rgn-java-bindings:testMixedJava :rgn-java-bindings:testMixedParityJava -x :rgn-kernel:buildNative -x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm
```

Sous Windows : gradlew.bat, JDK25 et MinGW configuré dans PATH. Sous Linux :
JDK25, project-cache-dir build/gradle/root/cache. Les exclusions Gradle suivent
la construction réelle des produits/témoins, avec header C inchangé. Pour les
sanitizers, construire rgn.joined-movement-sanitized puis exécuter les cinq
native-{composition,ownership,resources,frames,repair}, options décrites dans
[le lot natif](#native-source-composition). Aucun nouveau paquet, SDK ou arbre.

Formatter 22.1.8 --write puis --check : **481 fichiers**, zéro écart final.
Audit de nommage : **six chemins modifiés parsés sur six**, zéro diagnostic ou
non-parsé, 427 chemins hors périmètre. Liens documentaires et diff whitespace
contrôlés ; steering utilisateur, Foxglove, licences, références et FlameGraph
préservés. Pas de campagne Studio/Paper ou globale.

Limites : hôtes déterministes et graphes discrets. Le DTO historique conserve
deux transferts ; la surface générale à ports arbitraires/contexte n'est pas
exposée par ce lot. Le join raw sans profil reste actif jusqu'à sa normalisation
native ; ses classes encore utilisées ne sont pas supprimées prématurément.
Les modèles hôtes non exposés et le reste du grand DSL gardent T172 et l'objectif
ouverts, backlog global **17/22**. Aucun produit complet déclaré qualifié.

<a id="raw-composition-transport"></a>
## Entrées mixtes sans profil unifiées — T172 P36f2d

Le 10 novembre 2026, les API rgnMixedPlan/InFrame/WithSmoothing normalisent leurs
descriptions dans un catalogue/configuration natifs et utilisent le même décodage
et NavigationBuilder::composition que les ouvertures à profil. MixedSource,
MixedPort/MixedPorts, join et les générateurs directs sont supprimés du transport
mixte, avec l'include JoinedMovementSource. Aucun export C ou consommateur utile
n'est supprimé ; ABI **7**, DTO/layouts et génération FFM inchangés.
[Contrat](kernel.md#raw-composition-transport),
[décisions et sources](architecture.md#raw-composition-transport).

La normalisation partage un modèle immuable pour une révision seulement si les
descriptions canoniques sont exactement égales. Les générations restent distinctes
et bornées, sans produire de couples horizon/durée absents de l'entrée. Les durées
et clés sont possédées après retour, les temporaires PMR retirés et tous les caps
appliqués littéralement. Pas de copie de physique ou de recherche en Java.

Cinq catégories significatives dans le contrat C existant :

- parcours raw/profil et lissage : phases préparées physiquement, arrivée, refus
  d'utiliser un transfert comme modèle de lissage, protection des jonctions,
  collisions et sortie inchangée sur refus ;
- identités/propriété : départ/arrivée partageant un modèle avec durées 2 et 1,5,
  horizon de génération nul du lien explicite, cinq phases de durée totale 9,5.
  Les requêtes originales modifiées après ouverture n'affectent pas les phases ;
  une révision commune avec descriptions différentes est refusée avant callbacks ;
- ressources : grant d'ouverture exact puis un crédit de moins, frontière inputBytes
  exacte puis un octet de moins, overflow des caps et épuisement pendant setup/tri,
  zéro résultat partiel. Le témoin alias mesure **270 029 crédits** d'ouverture et
  un minimum **1 952 octets** pour le plafond local inputBytes, sur chaque OS.
  Ce plafond borne séparément conversion/catalogue/résolution ; ni RSS, ni coût
  d'une scène réelle, ni revendication de performance ne sont déduits ;
- générations/frames : deux choix du même modèle, (horizon 4,durée 2) et (2,1),
  gardent un parcours de durée 9 avec un segment de distance 3. Le couple (4,1)
  n'est pas inventé ; l'ajouter explicitement donne une durée 8. Les générations
  exactement identiques restent refusées avant requêtes hôtes. Translation et
  rotations cardinales/générales conservent leurs oracles d'états/vitesses ;
- physique/autorité : corps/contacts validés, receipt inconnu conservant l'autorité,
  arrêt/réconciliation et réparation sous source stable. Les cinq catégories
  natives du service partagé restent vertes.

GDB isole le premier échec du lissage dans journey(translated, smoothing=1) :
l'ancien fixture donnait (4,1) au transfert et au modèle Volume, malgré des limites,
contacts et contrôle différents. La production conserve son refus générique. Ce
cas ambigu devient un test négatif avant callbacks ; le parcours valide utilise
Volume (5,2), avec sa nouvelle révision pour les limites de lissage modifiées,
aussi dans le fixture Java. Les contrôles de protection, quotas, physique et
arrivée restent exercés ; aucun garde n'est retiré pour faire passer le test.

Les **neuf contrôles ciblés par OS passent** : cinq navigation-source-*, contrat C,
témoin natif mixed-parity, testMixedJava et testMixedParityJava. Les traces des
trois frames C++/Java concordent sur modèles, états, coût/durée, commandes et arrivée.
Les cinq catégories natives passent aussi sous Linux ASan/UBSan avec detect_leaks=1,
zéro diagnostic. Memcheck 3.22.0 sur le contrat C Linux : **0 erreur**, **0 octet / 0
bloc à la sortie**, **9 809 allocations / 9 809 libérations**, aucune suppression.
C'est une preuve ciblée du transport et de ses cas, pas de tout le produit.

Reproduction après construction réelle des arbres existants :

```text
cmake --build build/gradle/products/rgn-kernel/native/<OS> --parallel 2 --target rgn.joined-movement-contracts
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure -R '^rgn[.]navigation-source-'
cmake --build build/gradle/products/rgn-java-bindings/native/<OS> --parallel 2 --target rgn_java_mixed_contract rgn_java_mixed_parity
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure -R '^rgn[.]java-mixed-(contract|parity-native)$'
./gradlew --offline --no-daemon :rgn-java-bindings:testMixedJava :rgn-java-bindings:testMixedParityJava -x :rgn-kernel:buildNative -x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm
valgrind --leak-check=full --show-leak-kinds=definite,indirect,possible --errors-for-leak-kinds=definite,indirect,possible --error-exitcode=91 build/gradle/products/rgn-java-bindings/native/Linux/rgn_java_mixed_contract
```

Windows : gradlew.bat, JDK25 et MinGW configuré dans PATH. Linux : JDK25 et
project-cache-dir build/gradle/root/cache. Exclusions Gradle seulement après builds
réussis ; le header C n'a pas changé. Sanitizers : cible existante
rgn.joined-movement-sanitized puis native-{composition,ownership,resources,frames,repair},
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 et
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1. Memcheck écrit seulement sur la
sortie de commande, sans rapport/paquet/SDK/arbre supplémentaire.

Formatter 22.1.8 --write puis --check : **481 fichiers**, zéro écart final. Nommage :
**six chemins C++/C modifiés parsés sur six**, zéro diagnostic/non-parsé, 432 autres
chemins hors périmètre. Trois lignes du fixture Java sont adaptées dans son style
existant, sans type qualifié hors imports. Diff whitespace et liens documentaires
contrôlés, steering utilisateur, Foxglove, licences, références et FlameGraph
préservés. Pas de campagne Studio/Paper ou de check global.

La surface générale à ports arbitraires/contexte et les modèles hôtes non exposés
restent à raccorder dans les bindings. T172 et l'objectif global restent ouverts,
backlog **17/22**. L'ancien DTO à deux transferts n'est pas présenté comme toute
la composition native ; aucune qualification de gameplay ou complétude continue.

<a id="captured-source-composition-binding"></a>
## Composition capturée C/Java — T172 P36f3

Le transport expose la composition native générale dans les mêmes contextes,
requêtes, plans et sessions. Domaines optionnels, rôles de mouvements, ports et
transferts dirigés ne dépendent plus du DTO historique à deux liens. Le provider
Ground est acquis par corps avec token de politique immuable et buffer multi-états
sous deux plafonds publics. Les IDs des ports et les statistiques sont lus depuis
la session/le plan natifs. [Contrat](kernel.md#captured-source-composition-binding),
[décisions, alternatives et trois sources indépendantes](architecture.md#captured-source-composition-binding).

Validation le 10 novembre 2026, arbres et installations existants :

- C Windows/Linux : cinq nouvelles entrées `^rgn[.]java-composition-` (journeys,
  ownership, resources, frames, repair), plus les cinq `java-context-*` et
  `java-mixed-contract`, soit **11/11 par OS**.
- JVM Windows/Linux : cinq `testSourceComposition{Journeys,Ownership,Resources,Frames,Repair}Java`,
  cinq `testNavigationContext{Values,Ownership,Journeys,Resources,Epochs}Java`,
  `testMixedJava` et `testNativeAbiJava`, soit **12/12 tâches ciblées par OS**.
  Les tâches de build natif sont exclues de ces commandes après compilation
  explicite des bibliothèques/probes ; aucun ancien binaire de package utilisé.
- ABI **8** : neuf nouveaux records comparés aux tailles/alignements/offsets C,
  callbacks/symboles générés par jextract 25 local, ancienne bibliothèque refusée
  avant navigation. Les layouts existants ne sont pas modifiés.
- Memcheck 3.22.0, contrat C `repair` Linux : **0 erreur**, **0 octet/0 bloc** à la
  sortie, **2 894 allocations et libérations**, **857 374 octets alloués au total**.
  Cela vérifie ce trajet et ses owners, pas tous les hosts ni toutes les phases.
- clang-format **22.1.8** : write puis check, **484 fichiers C/C++ possédés, zéro
  à formater** ; six fichiers C/C++ modifiés couverts par les quatre unités de
  compilation ciblées, zéro diagnostic clang-tidy, aucun fichier modifié non parsé.
  **437 autres fichiers hors du sous-ensemble parsé** : aucun audit global annoncé.
  Les cinq nouveaux fichiers Java sont aussi dépliés avec 22.1.8 en langage Java,
  layout LLVM quatre espaces/100 colonnes, imports/commentaires préservés et
  garde-fou espaces seuls. La configuration C++ du dépôt reste inchangée.

Les cinq catégories vérifient des comportements différents :

1. Six ports, trois transferts, profils A*/Dijkstra, deux corps/politiques et deux
   états par point. Le corps 43 refuse le premier transfert et emprunte le second.
   Les tables d'entrée modifiées après création ne changent pas le contexte.
   Java intègre les commandes réellement observées jusqu'à arrivée et libération.
2. Fermeture refusée pendant les dérivés, relecture après refus, réentrance et
   causes Java conservées. Politique invalide, count excessif, flags incomplets,
   exceptions et unsupported n'activent aucune alternative cachée. Une clé de rôle
   inconnue est refusée avant sampling ; un rôle vide conserve zéro mouvement
   intra-domaine et le témoin est NO_PATH, sans activation du catalogue.
3. Travail d'ouverture, capture retenue et wire exacts/moins un, quotas de source
   retenu/scratch exacts/moins un, overflow et limites zéro. Refus de conversion
   avant les requêtes host quand le défaut est décidable. Le témoin Windows donne
   setup **141 115 crédits**, capture peak **1 756 octets**, planning **7 378 crédits** ;
   ce ne sont ni le RSS ni les coûts host complets.
4. Domaines uniques Ground/Volume et mixte, endpoints locaux transformés une fois,
   frame Volume tournée de 180° dans Java et comparaison indépendante des positions ;
   états Volume avec support et quaternion nul refusés côté C.
5. Copie bornée et sans écriture partielle des IDs qualifiés, réparation sous source
   stable avec nouvelles versions de graphe/requête/snapshot, publication séparée
   du monde courant et choix de l'autre transfert. Un reçu UNKNOWN bloque la
   nouvelle admission et tout replay ; seule la réconciliation puis un arrêt
   appliqué libèrent l'autorité existante.

Commandes de sélection : voir tools/test/DEVELOPMENT.md. Les CMake Windows/Linux
compilent `rgn_java_source_composition_contract`, les contrats directs de contexte/
mixte, le probe de layout et le mismatch ; CTest reçoit les regex ci-dessus.
Les tâches JVM consomment ces mêmes produits, sans paquet/SDK/cache supplémentaire.
Le reformatage final Java ne change que les espaces ; compilation et parcours
sont revérifiés sur les deux OS. Aucun test général, Studio, Paper ou profilage
CPU n'est ajouté à cette tranche de transport. Aucune accélération n'est revendiquée.

Les anciennes entrées et leurs consommateurs restent valides ; leurs helpers de
capture/géométrie sont partagés avec le nouveau raccord, sans moteur parallèle.
Aucune suppression de point d'entrée utilisé n'est justifiée par cet ajout.
Les modèles hôtes non exposés et le reste du grand DSL restent ouverts. Backlog
**17/22**, T172 et objectif global ouverts. Steering utilisateur inchangé, hors commit ;
Foxglove, licences, FlameGraph et fixtures utiles conservés.

<a id="profile-gravity-transfer-binding"></a>
## Transferts sous gravité dans les profils C et Java

L’assemblage des profils accepte les quatre intervalles du transfert natif.
Les mêmes vecteurs de changement de vitesse sont disponibles à la validation,
à l’inspection des phases et à l’exécution. ABI 9 versionne le layout de phase
et les records qui le contiennent. [Contrat](kernel.md#profile-gravity-transfer-binding) et [décisions sourcées](architecture.md#profile-gravity-transfer-binding).

Windows et Linux x64 passent chacun cinq contrats C et six contrats JVM
ciblés. Les commandes CTest sélectionnent `java-composition-gravity-table`,
`java-composition-journeys`, `java-composition-repair`, `java-context-journeys`
et `java-mixed-contract`. Gradle génère le FFM avec jextract local et compile
`compileBindingContractJava`. Les classes générées et les contrats sont ensuite
lancés directement avec JDK 25, `--enable-native-access=ALL-UNNAMED` et les
bibliothèques reconstruites dans les arbres existants.

- `SourceCompositionContract gravity` intègre les commandes observées sur un
  trajet Ground–Volume–Ground pour deux corps. Le validateur reçoit les effets.
  Le départ vers le Volume porte des changements de +11,25 et +8,75 le long de
  l’axe vertical, avec des états canoniques au repos. L’actuateur applique les
  changements et l’arrivée libère l’autorité.
- `gravityRefusals` couvre NaN dans la déclaration, une limite de lancement qui
  exclut le trajet avant validation du transfert et le refus de la capacité
  par l’hôte. `gravity-table` couvre indices dupliqués, hors ordre, hors plage,
  pointeur absent, crédits exacts puis moins un et manque d’octets de table.
- `journeys`, `MixedContract` et `NaturalCubicContract` exercent les mouvements
  existants, les reçus et la lecture des phases de lissage. `NativeAbiContract`
  compare les tailles, alignements et offsets de six records nouveaux ou
  modifiés et rejette l’ABI précédente au chargement.

Memcheck 3.22.0 sur `gravity-table` sous Linux signale zéro erreur et zéro octet
à la sortie, avec 104 allocations et 104 libérations. clang-format 22.1.8 vérifie
484 fichiers possédés. L’audit clang-tidy couvre les cinq fichiers C/C++ modifiés
sans diagnostic. Les 435 autres fichiers du périmètre non parsés restent hors
de cet audit ciblé. Les extensions opaques du modèle hôte restent la prochaine
étape. Le backlog global reste à 17/22.

<a id="host-movement-model-binding"></a>
## Modèles de mouvement hôtes dans les profils C et Java

Le profil conserve une extension hôte révisée dans son catalogue natif.
Le modèle produit les prédictions, les échantillons et les enveloppes.
Les phases conservent son jeton de programme jusqu’au validateur et à
l’actuateur. ABI 10 versionne ce champ de `RgnPhase` et les records
qui l’incorporent. Les consommateurs C recompilent avec le header courant.
[Contrat](kernel.md#host-movement-model-binding) et [décisions sourcées](architecture.md#host-movement-model-binding).

Windows et Linux x64 passent chacun six contrats C et huit validations JVM
ciblés. Les produits proviennent des arbres existants. Gradle génère le
binding FFM avec jextract local et compile les contrats. JDK 25 exécute
les classes avec la bibliothèque de l’OS et l’accès natif activé.
[Commandes et sélections](../tools/test/DEVELOPMENT.md).

- Le contrat C `java-composition-host-table` vérifie les octets et crédits
  exacts puis diminués d’une unité, les doublons, le conflit avec un
  transfert sous gravité et le maintien du modèle jusqu’à la fin du profil.
- Le trajet JVM `hostJourney` exécute Ground–Volume–Ground. Il vérifie
  les entrées de prédiction, le jeton de programme jusqu’aux commandes,
  les reçus, la libération de l’autorité, et la rétention du modèle dans
  un plan puis dans une session réparable après fermeture du profil.
- `hostRefusals` contrôle l’exception Java, la surdéclaration de travail
  et l’enveloppe invalide. Le trajet vérifie aussi le refus de fermeture
  réentrante puis la libération après le dernier usage.
- Les régressions couvrent les tables de gravité, les parcours de
  composition et de contexte, la réparation, le mixte, le lissage cubique
  naturel et les parcours de contexte orienté. Le probe C/FFM compare
  tailles, alignements, offsets et refus d’une ABI incompatible.

Memcheck 3.22.0 sur `host-table` sous Linux rapporte zéro erreur et
zéro octet restant sur 102 allocations. Le contrôle clang-format 22.1.8
couvre 486 fichiers. L’audit de nommage couvre les 11 fichiers C/C++
modifiés, tous analysés et sans diagnostic. Les 427 autres sources
étaient hors de cet audit ciblé.

Le lot suivant [expose les capacités avancées](#host-movement-capabilities-binding).
La qualification ci-dessus porte sur le transport et ses
consommateurs directs. Backlog global **17/22**, T172 en cours.

<a id="host-movement-capabilities-binding"></a>
## Référence cubique et reciblage des modèles hôtes

Les profils composés utilisent le modèle fourni par l’hôte pour obtenir
ses contrôles exacts et décider du reciblage. Les capacités s’ajoutent au
même handle sous ABI 11. [Contrat](kernel.md#host-movement-capabilities-binding) et [décisions](architecture.md#host-movement-capabilities-binding).

- Référence cubique en Volume dans un domaine d’origine translatée.
  Les contrôles sont consommés par le lissage naturel et le guide publié
  satisfait les conditions de continuité C0, C1 et C2 et d’accélération
  nulle aux extrémités. Les cas absent, non fini, mauvaise extrémité et
  exception conservent le guide initial.
- Après BEGIN et un ADVANCE intégré par l’hôte, une perturbation de
  vitesse sollicite le prédicat avec l’état observé, les deux programmes,
  leurs révisions et une durée qui conserve l’échéance. Le test applique
  RETARGET sous la même autorité, conserve le temps et l’état observés,
  puis intègre le pas du nouveau suffixe avant un arrêt confirmé.
- Le refus et l’exception de reciblage conservent l’autorité en attendant
  le reçu de l’arrêt. Les autres contrats couvrent la fermeture, les
  quotas, les refus ABI, l’alignement et le layout des deux records
  concernés, ainsi que les usages Ground/Volume précédents.

Windows x64 et Linux x64 passent chacun 17 entrées ciblées, soit six
CTest C du binding, cinq CTest natifs de reciblage et six lancements
JVM. Génération FFM jextract locale et JDK 25. Les CTest du kernel
réutilisent ses exécutables existants, puisque le kernel est inchangé.
Le formatage épinglé contrôle 486 fichiers. L’audit ciblé analyse les
trois fichiers C/C++ modifiés, avec zéro diagnostic. Les 483 autres
fichiers sont hors de cet audit. [Sélections](../tools/test/DEVELOPMENT.md).

Le grand chaînage U25 reste en cours, avec un backlog global à **17/22**.

<a id="agent-endpoint-domains"></a>
## Extrémités typées dans le contexte partagé

Windows et Linux x64 passent chacun **36 validations ciblées**. Douze
CTest C++ couvrent les repères, la réparation de source, les cinq
contrats de contexte et les cinq de redémarrage. Douze CTest C et douze
lancements JVM couvrent les repères et la réparation de composition,
les cinq catégories de contexte et les cinq d’origine d’arrêt.
[Commandes et sélections](../tools/test/DEVELOPMENT.md).

- Une seule capture alimente des requêtes aux extrémités Ground et
  Volume dans les deux sens. Les plans restent utilisables ensemble
  et les remplacements d’extrémité rétablissent le défaut attendu.
- Les variantes C++ translatées, tournées et non cardinales comparent
  les états publiés aux états physiques communs. Les essais Java
  ouvrent un plan mixte et une session à départ Volume.
- Les tests refusent le domaine absent avant l’acquisition du sampler
  et un tag C invalide préserve la valeur précédente. Un plan dérivé
  empêche la mutation C et Java. Le setter Java passe au plafond exact
  d’un état et refuse un octet de moins.
- Les contrats de contexte direct Ground et Volume incluent l’admission
  et la trajectoire observée pour les ouvertures statique et réparable.
  Les régressions de reprise conservent la preuve d’arrêt et l’autorité.

Les arbres existants ont servi aux compilations natives, à jextract et
à JDK 25. L’ABI C reste à 11 et les deux symboles sont additifs. Le
formatage épinglé couvre 486 fichiers. L’audit de nommage couvre les
huit fichiers C/C++ modifiés, tous analysés, sans diagnostic. Les
478 autres fichiers étaient hors de cet audit.
[Contrat](kernel.md#agent-endpoint-domains) et [décisions sourcées](architecture.md#agent-endpoint-domains).

Le choix des domaines autorisés au routage par profil et la composition
complète U25 restent en cours. Backlog global **17/22**.

<a id="profile-routing-domains"></a>
## Sélection des domaines pendant le routage

Windows et Linux x64 passent chacun **45 validations ciblées**.
Cela couvre 24 CTest C++ de source, profil, contexte et routes régionales
jointes, 12 CTest C de composition, contexte et parcours directs, et
neuf lancements JVM. Les arbres de build existants ont servi à CMake,
à la génération jextract et à JDK 25.
[Sélections](../tools/test/DEVELOPMENT.md).

- Les profils Ground, Volume et mixtes partagent la même capture.
  Les essais vérifient le refus d’une extrémité hors politique, les
  clés des seuls rôles actifs, les ports et transferts conservés, et
  l’absence d’acquisition Ground en Volume.
- Les profils statique et réparable conservent la même permission.
  Une demande qui tente de la changer et un profil qui élargit le
  plafond commun sont refusés. Une paire de snapshots incohérents
  est refusée avant la génération de session.
- Les sessions Ground préservent les IDs de leurs ports actifs sur
  une réparation. Les tests rejouent le préflight, les plafonds
  existants, les repères et la réparation du mixte complet.
- Le C refuse les valeurs hors ensemble avant résolution. L’ouverture
  statique mixte historique fonctionne en Ground seul sans classifier
  Volume. La session mixte historique refuse le mono-domaine avant
  les callbacks, car son ABI exige quatre IDs de ports. Les appels
  ordinaires Ground, Volume et mixte passent.

Memcheck 3.22.0 sur `rgn_java_source_composition_contract domains`
rapporte zéro erreur et zéro octet restant sur 373 allocations.
Le formatage épinglé contrôle 487 fichiers. L’audit de nommage analyse
les 24 fichiers C/C++ modifiés avec zéro diagnostic. Les 463 autres
fichiers étaient hors de cet audit.

Les ajouts C sont additifs sous ABI 11. La politique est résolue et
lue depuis le propriétaire C++, avec les mêmes choix en Java.
[Contrat](kernel.md#profile-routing-domains) et [décisions sourcées](architecture.md#profile-routing-domains).

Le chaînage complet U25 reste en cours. Backlog global **17/22**.

<a id="mixed-fluent-chain"></a>
## Parcours fluide mixte C++ et Java

T172 P37c1 couvre cinq comportements avec les points d’entrée publics.

- Le profil résout la sélection des mouvements, les deux domaines et
  les services. Le contexte fournit un trajet Ground–Volume–Ground.
- Une fermeture du premier transfert invalide les transitions sous le
  nouveau snapshot et la session poursuit la planification. La version
  courante de l’hôte est publiée séparément.
- Les deux recettes du programme sont sélectionnées sous quota. Le C++
  lit la préférence locale. Java prépare une phase physique avec
  acquisition de la seule branche, puis la ferme avant le suivi.
- Le lissage refuse une enveloppe de travail nulle, puis publie après
  deux passes avec les jonctions de transfert protégées. L’ancienne
  permission du guide est refusée à l’admission.
- Le suivi conserve la même autorité jusqu’au reçu d’arrivée. Une
  perturbation entraîne une décision d’arrêt puis un freinage intégré
  par l’hôte. Le reçu d’arrêt libère le corps sans résultat d’arrivée.

Windows et Linux, arbres existants. Sept contrats CTest
`rgn.navigation-source-*` et six invocations JVM par plateforme
(`SourceCompositionContract` chain, journeys, repair, frames, domains
et `SteeringProgramPhaseContract`). Les invocations JVM utilisent
les bibliothèques natives déjà construites et Java 25. Gradle résout
le graphe de `testSourceCompositionChainJava` hors ligne en dry run.
Format épinglé sur les 487 fichiers et nommage sur l’unité C++ modifiée,
sans diagnostic ni fichier modifié non analysé. Les 486 autres fichiers
étaient hors du périmètre de l’audit de nommage.

Le test contrôle la publication et les deux passes de lissage.
Le steering conditionnel est exercé via les consommateurs locaux.
La sélection du suivi reste indépendante. Backlog global **17/22**.
[Contrat](kernel.md#mixed-fluent-chain) et [décisions](architecture.md#mixed-fluent-chain).

<a id="conditional-guide-following"></a>
## Suivi conditionnel natif

T172 P37c2a ajoute quatre catégories au parcours P37c.

- `rgn.path-following-program-journey` vérifie la sélection de deux
  recettes distinctes par la vitesse observée pendant une même
  exécution et l’arrivée après intégration des commandes.
- `rgn.path-following-program-refusals` vérifie l’exclusion clé et
  programme, le budget, le refus d’une cible mobile absente et
  l’absence de sélection à une jonction fixe.
- `rgn.oriented-following-conditional-avoidance` vérifie la projection
  avec un voisin et la rotation vers une cible indépendante. Le plan
  Ground et la session Volume partagent le chemin d’admission.
- `rgn.navigation-source-chain` exerce le choix fluent dans la
  session mixte, le refus d’admission directe, la réparation et la
  publication du guide, jusqu’à l’arrivée ou l’arrêt observé.

Les recettes de translation reçoivent le point du guide. L’exposition
de la sélection et des diagnostics via C et Java suit le contrat natif.
Les 32 contrats ciblés de suivi, d’évitement, de composition et du
parcours mixte passent sur chaque plateforme, Windows et Linux.
clang-format 22.1.8 contrôle les 487 fichiers. clang-tidy analyse les
12 sources et headers modifiés sans diagnostic, avec l’unité
consommatrice de `path_preparation.h`. Le reste de l’arbre était hors
du périmètre de nommage.
[Contrat](kernel.md#conditional-guide-following) et [décisions](architecture.md#conditional-guide-following).

<a id="conditional-guide-following-binding"></a>
## Suivi conditionnel via C et Java

T172 P37c2b ajoute les entrées ABI 11 d’assemblage et de demande
avec politique de suivi, ainsi que l’inspection de la sélection.
Le contrat C exerce les couches commune, profil et composition.
Il libère les handles sources, relit les deux snapshots, résout
une demande autorisée et refuse la coexistence d’une clé fixe et
du programme. Le nouveau cas de couche commune a vérifié le portage
du choix scalaire par la capture native.

Le contrat Java `chain` sélectionne le programme via le builder,
lit la valeur effective des deux snapshots d’une demande et exerce
le trajet mixte jusqu’aux reçus. Il vérifie le refus de l’admission
directe. Le parcours perturbé conserve le freinage observé.

Windows et Linux ont chacun passé 11 contrats CTest
`rgn.java-(profile-steering-program|section-request)-*` et six
invocations JVM. Celles-ci couvrent `SourceCompositionContract`
chain, domains et repair, `SectionRequestContract`,
`SteeringProgramPhaseContract` et `NativeAbiContract`. Les bindings
FFM ont été régénérés hors ligne avec jextract local. Le formatage
contrôle les 487 fichiers. Les sept fichiers C/C++ modifiés ont été
analysés sans diagnostic de nommage. Les 480 autres étaient hors
de ce périmètre.

Les recettes à plusieurs axes demandent encore un contrat
d’observations de suivi. Backlog global **17/22**.
[Décisions](architecture.md#conditional-guide-following-binding).

<a id="guide-program-host-observations"></a>
## Observations hôte du suivi conditionnel natif

T172 P37c3a exerce quatre cas dans le noyau C++.

- Le trajet compose une préférence radiale et tangentielle avec
  une cible observée, puis change de recette selon la vitesse
  reçue. L’hôte confirme la vitesse de la jonction et l’arrivée.
- Les refus couvrent la donnée absente, le repère ou la version
  incohérents, le quota consommé et la révocation de l’époque.
  La jonction fixe n’acquiert aucune branche.
- La révocation après l’évaluation de préférence est détectée
  par la validation physique avant publication de la commande.
- L’admission du plan et de la session compose une source de
  translation avec l’orientation indépendante et l’évitement.
  La projection et la résolution gardent le plafond terminal.

Windows et Linux ont chacun passé 28 exécutions ciblées du
suivi, de l’évitement et du trajet mixte. Sous Linux, le cas de
révocation a aussi été lancé directement dans le binaire du contrat.
clang-format 22.1.8 a contrôlé les 487 fichiers. Les six fichiers
C++ modifiés ont été analysés sans diagnostic de nommage.

[Contrat](kernel.md#guide-program-host-observations) et
[décisions](architecture.md#guide-program-host-observations).

<a id="guide-program-host-binding"></a>
## Observations hôte du suivi via C et Java

T172 P37c3b ajoute `rgnFollowingAdmitWithProgramSource` sous ABI 11.
Le contrat Java exerce le symbole et ses upcalls au cours du suivi,
après retour de l’admission.

- Le plan Ground acquiert une recette linéaire avec consigne normale
  et confirme l’arrivée par les reçus de mouvement.
- La session Volume conserve la source après un refus d’admission.
  Après l’arrivée, elle replanifie depuis un autre état canonique et
  réalise un second trajet avec la nouvelle source. L’ancienne ne
  reçoit plus d’acquisition.
- Une version périmée, un transfert au-delà du quota et une exception
  hôte empêchent la publication de la commande. Java restitue
  l’exception d’origine et invalide la portée d’acquisition au retour.

Windows et Linux ont chacun passé 11 contrats C de profil et de
sections et cinq invocations JVM. Le périmètre JVM couvre
`NavigationContextContract programSource` et `chain-journeys`,
`SourceCompositionContract chain`, `SteeringProgramPhaseContract`
et `NativeAbiContract`. Jextract local a régénéré FFM hors ligne.
Le formatage contrôle 487 fichiers. Les quatre fichiers C/C++
modifiés sont analysés sans diagnostic de nommage.
[Décisions](architecture.md#guide-program-host-binding).

<a id="guide-program-facing"></a>
## Regard conditionnel du suivi natif et Java

T172 P37c4 qualifie les recettes angulaires du programme de profil.
Les vérifications utilisent les arbres natifs existants et les mêmes
classes FFM sous ABI 11. Le 11 novembre 2026, Windows et Linux passent
chacun 25 contrats du noyau, 16 contrats C et six invocations JVM,
soit **94 exécutions ciblées** sur les deux systèmes.

- Le noyau fait varier la branche selon la vitesse réellement observée
  pendant un trajet. Il exerce une recette translation/regard, une
  recette de vitesse angulaire seule et une branche de translation seule,
  en plan Ground et session Volume. Le dernier raccord protégé ne fait
  aucune acquisition et restitue la pose finale canonique par les reçus.
- L'évitement planaire et spatial projette la vitesse avant la pose.
  Un pair réduit effectivement sa composante vers l'avant et le regard
  reste soumis au balayage orienté, sous la même autorité.
- Les refus couvrent le service live absent, le quota de politique nul,
  la pose datée périmée et le repère modifié pendant l'acquisition.
  Une consigne de regard incompatible avec le retour final dépasse
  l'accélération autorisée. Le refus conserve l'autorité et l'arrêt
  confirmé la libère sans appliquer la commande refusée.
- Java parcourt Ground et Volume, chacun en plan et session. Le profil
  possède le programme après fermeture de son handle initial. Le support
  observé sélectionne les recettes translation/regard ou regard seul.
  Les données de pose passent par la source de programme et le résolveur
  existants, sans seconde acquisition par le service de regard fixe.
- Le profil C/Java accepte la pose fournie par le monde sans regard fixe.
  Les services live et snapshot manquants restent refusés à l'ouverture
  ou à la préparation. La pose périmée empêche la résolution et la
  publication d'une commande. Les régressions d'autorité, de quotas,
  de snapshots et de durée de vie restent couvertes dans le lot ciblé.

Périmètre du noyau, via CTest `--output-on-failure` dans chaque arbre
`build/gradle/products/rgn-kernel/native/<OS>`.

```text
^rgn[.](oriented-following-(program-facing|adaptive-|conditional-)|path-following-)
```

Périmètre C dans `build/gradle/products/rgn-java-bindings/native/<OS>`.

```text
^rgn[.]java-(profile-steering-program-|section-request-|context-)
```

Périmètre JVM après compilation des classes modifiées avec Java 25.

```text
OrientedContextContract program-facing
OrientedContextContract values
OrientedContextContract journeys
OrientedContextContract epochs
NavigationContextContract programSource
NativeAbiContract
```

Le contrat supplémentaire est enregistré sous
`:rgn-java-bindings:testOrientedContextProgramFacingJava` et inclus dans
`check`. Son enregistrement et ses dépendances sont vérifiés par Gradle
hors ligne en `--dry-run`. Les exécutions JVM ci-dessus sont directes.
Les champs ABI sont inchangés et aucun nouveau passage jextract n'est
nécessaire. clang-format 22.1.8 contrôle 487 fichiers. L'analyse de nommage
couvre les quatre fichiers C++ modifiés sans diagnostic ni fichier non
analysé, avec 483 fichiers hors de ce périmètre.

Ces contrats qualifient le raccord du regard conditionnel. L'audit du
grand chaînage U25 et le backlog global **17/22** restent ouverts.
[Décisions et limites](architecture.md#guide-program-facing),
[contrat natif et façade Java](kernel.md#guide-program-facing).

<a id="native-dsl-delivery-audit"></a>
## Audit du chaînage natif et de sa façade Java

T172 P37c5 réconcilie le tableau de couverture avec les déclarations
publiques et les consommateurs du socle `9eff595b7`. Le 11 novembre,
Windows et Linux passent chacun sept contrats natifs et six
invocations JVM, soit **26 exécutions ciblées** pour cet audit.

- Le trajet composé natif et Java construit le profil, capture les
  sources Ground/Volume et ouvre la session depuis la demande fluide.
  Deux passes de smoothing respectent les transferts protégés et
  publient un nouveau guide. Le programme conditionnel est conservé
  dans le profil et l'admission directe ne le contourne pas.
- La réparation ferme un transfert, publie la nouvelle version puis
  prépare et exécute le guide actualisé. Une permission liée à
  l'ancien guide est refusée. Le trajet perturbé confirme l'arrêt
  physique et la décision de reprise.
- Les permissions et quotas natifs refusent la publication sans
  remplacer l'entrée précédente. Les refus d'ouverture et les bornes
  de capture/profil sont également exercés dans les contrats Java.
- Les durées de vie des modèles, sources et snapshots sont vérifiées
  après retrait des données de setup et dans des demandes distinctes.
- Les opérateurs de garde sont évalués par le noyau. Le raccord de
  regard du programme exerce les quatre ouvertures Ground/Volume,
  plan/session, ainsi que les services de pose absents et la pose périmée.

Périmètre natif, via CTest dans les arbres existants.

```text
^rgn[.](navigation-source-(chain|resources|ownership)|navigation-profile-fluent-(consumers|permissions|resources)|steering-guard-builder-logic)$
```

Périmètre JVM sur chaque bibliothèque native reconstruite.

```text
SourceCompositionContract chain
SourceCompositionContract ownership
SourceCompositionContract resources
SourceCompositionContract domains
SourceCompositionContract repair
OrientedContextContract program-facing
```

Cet audit apporte une correspondance et des preuves de composition,
sans changer de contrat ni de code d'exécution. Les extraits de
l'[usage natif](kernel.md#native-dsl-usage) renvoient aux consommateurs
compilés. Le [tableau de couverture](#binding-contract-coverage)
nomme les entrées avancées et les écarts encore présents. Les
registres personnalisés et les propriétaires avancés non exposés
gardent le point bindings ouvert et le compteur global à **17/22**.
[Méthode et sources](architecture.md#native-dsl-delivery-audit).

<a id="c-steering-registry"></a>
## Registre de steering possédé et callbacks C

T172 P38a ajoute les entrées C d'inscription et d'injection dans le
registre existant. Le 11 novembre 2026, Windows et Linux passent chacun
28 contrats C/C++ et cinq invocations JVM de régression, soit
**66 exécutions ciblées** pour cette fondation.

- La composition utilise réellement un calcul personnalisé dans les
  contributions pondérées, les recettes, l'axe angulaire et un drive
  passif. Le rôle angulaire reçoit sa normale normalisée et sa pose.
  L'absence de la clé dans le registre intégré reste un refus explicite.
- La validation à poids nul est exécutée et son refus conservé. Les
  résultats mal formés, exceptions C++ et axes incompatibles refusent
  la préférence. Le calcul n'est pas appelé pour un rôle incompatible.
- Les plafonds d'inscriptions et de clés et le budget cumulatif de
  setup sont exercés. Les allocations de scratch réussies sont comptées
  par le noyau. Une consommation ou allocation refusée reste effective
  si le callback l'ignore.
- Les clés survivent à la mutation de la source. Le programme conserve
  ses recettes après destruction des handles initiaux. Les tokens
  expirés ne peuvent lire les crédits, en consommer ou allouer. Le
  confinement et la fermeture pendant le callback sont vérifiés.
- Le suivi Ground admet ce registre, appelle son calcul, prépare les
  commandes, les applique avec l'intégrateur existant et confirme
  l'arrivée par les reçus. La fermeture du registre est refusée pendant
  sa rétention par la politique. Elle réussit après destruction du plan.

Les six cibles de base et celle de phases ci-dessous sont reconstruites
avant CTest dans chaque arbre `rgn-java-bindings/native/<OS>` existant.

```text
rgn_java_steering_registry_contract
rgn_java_contract
rgn_java_steering_recipe_contract
rgn_java_steering_program_contract
rgn_java_profile_steering_program_contract
rgn_java_steering_contract
rgn_java_steering_program_phase_contract
```

```text
^rgn[.]java-(steering-registry-|following-shared-driver$|steering-recipe-|steering-program-|profile-steering-program-|steering-contract$)
```

Le filtre sélectionne les phases du programme. Une première commande
avait omis leur cible de build et trois anciens exécutables ont échoué.
La reconstruction de cette cible rétablit les cinq contrats de phases
sur les deux OS. Le périmètre de développement exige maintenant cette
cible avant l'exécution du filtre. La vérification finale des 28 cas
passe sur chaque système.

Les invocations JVM utilisent les façades intégrées existantes et
qualifient leurs régressions sur la bibliothèque modifiée.

```text
SteeringRecipeContract
SteeringProgramContract
SteeringProgramPhaseContract
NativeAbiContract
OrientedContextContract program-facing
```

Les records ABI antérieurs et les layouts FFM existants sont conservés.
Les nouveaux symboles et vues C restent à générer/exposer dans la façade
Java personnalisée. Ce lot ne qualifie pas ce consommateur futur.
clang-format 22.1.8 contrôle 490 fichiers possédés. L'analyse de nommage
couvre les neuf fichiers C/C++ modifiés, sans diagnostic ni fichier
non analysé, avec 481 fichiers hors de ce périmètre.
[Décisions](architecture.md#c-steering-registry) et
[contrat](kernel.md#c-steering-registry).

<a id="steering-registry-ffm"></a>
## Registre de steering : génération et appels FFM — T172 P38b.1

Le 11 novembre 2026, les produits FFM sont régénérés avec les distributions
jextract 25 locales Windows/Linux. `compileBindingContractJava --offline`
compile les nouveaux types et leurs consommateurs sur les deux OS.
Le chemin `-Prgn.jextract` est absolu : les chemins relatifs sont résolus
depuis le module de binding. Aucun téléchargement ni copie de SDK.

**18 invocations JVM ciblées passent**, neuf par OS :

| Contrat | Preuve exercée |
| --- | --- |
| `SteeringRegistryFfmContract composition` | Inscription par valeur, clé copiée puis buffer source muté, upcalls de validation/calcul, préférence linéaire, recette sous registre explicite, axe angulaire et drive passif |
| `SteeringRegistryFfmContract contracts` | Doublon refusé, validation à poids nul sans calcul, refus du validateur, flags malformés, exception Java contenue avec cause conservée par le harnais, axe incompatible refusé avant callback |
| `SteeringRegistryFfmContract resources` | Plafonds de clés/entrées, crédits cumulés de setup sans renouvellement, scratch natif écrit et compté, épuisements ignorés refusant toute préférence |
| `SteeringRegistryFfmContract ownership` | Fermeture réentrante refusée dans le callback, jetons expirés, allocation périmée sans pointeur, confinement et inspection encore valide après refus |
| `SteeringRecipeContract` | Régression de la façade de recette intégrée |
| `SteeringProgramContract` | Régression du programme et de l'acquisition intégrés |
| `SteeringProgramPhaseContract` | Régression des préparations/continuations et reçus existants |
| `NativeAbiContract` | Layouts C/FFM antérieurs et refus de bibliothèque incompatible |
| `OrientedContextContract program-facing` | Régression du suivi conditionnel orienté Ground/Volume, plan/session |

Les JVM utilisent `--enable-native-access=ALL-UNNAMED` et les classes
`classes/java/{main,bindingContract}/<OS>` contre
`native/Windows/rgn_java.dll` ou `native/Linux/librgn_java.so` dans le
même produit `build/gradle/products/rgn-java-bindings`. Aucun code natif
n'est modifié dans ce lot ; les bibliothèques de P38a sont réutilisées.
Une première tentative Gradle Linux a terminé sur une erreur de lecture
`FileHasher` ; l'exécution suivante a réussi dans le même arbre après
la génération Windows, sans suppression de cache ni changement runtime.

Les quatre tâches `testSteeringRegistryFfm*Java` sont enregistrées dans
`check` ; le dry-run de `testSteeringRegistryFfmCompositionJava` confirme
le raccord. Les invocations de qualification ont lancé les JVM ciblées
directement pour éviter le `buildNative` plus large de ces tâches.

La sélection couvre tous les nouveaux symboles, mais ce lot ne prétend
pas exercer chaque combinaison de métadonnées du callback ni le programme
personnalisé et sa rétention dans le suivi depuis une façade Java publique.
La [façade](#java-steering-registry) et les
[phases locales avec registre](#java-registered-steering-phases) sont
qualifiées par leurs lots ultérieurs.
[Décision, alternatives et sources](architecture.md#steering-registry-ffm).

<a id="java-steering-registry"></a>
## Préférences du registre Java typé — T172 P38b.2

Le 11 novembre 2026, **30 invocations JVM ciblées passent**, quinze sur
Windows et quinze sur Linux. Les deux produits sont compilés par
`compileBindingContractJava --offline` avec jextract local. Le dernier
ajustement de fermeture de l'owner est compilé seul avec le `javac` 25
de chaque OS, contre les classes déjà produites, puis ses cinq catégories
sont rejouées. Aucun code C/C++ ni ABI n'est modifié dans ce lot.

| Catégorie `SteeringRegistryContract` | Preuve exercée |
| --- | --- |
| composition | Contributions pondérées par C++, recette fluide personnalisée, absence de registre ambiant, programme conservant ses recettes fermées, choix et fallback acquis une fois, exceptions originales de source/calcul |
| metadata | État/support et unités, deux modèles temporels de cible, tous les réglages optionnels, orbit/rayon/ellipse/frame/lead, facing/attitude/prévision/reversal/vitesse angulaire, plan normalisé et six variantes de drive |
| contracts | Validation à poids nul sans calcul, exception conservée sans préférence, remise à zéro de la cause à l'appel suivant, doublon et rôle incompatible refusés ; liste incohérente refusée par le codec partagé avant lecture native |
| resources | Plafonds d'entrées/clés/travail de setup/wire/lecture du callback ; refus wire conservant les compteurs natifs connus ; scratch ou crédits natifs dépassés puis ignorés sans publication de préférence |
| ownership | Scratch écrit et compté puis inaccessible après retour, snapshot encore lisible, contexte expiré, réutilisation des slots techniques, fermeture/réentrance refusée pendant callback, confinement, fermeture idempotente |

Les quatre catégories `SteeringRegistryFfmContract` sont rejouées, ainsi
que les six consommateurs directs : `SteeringRecipeContract`,
`SteeringProgramContract`, `SteeringProgramPhaseContract`,
`SteeringCompositionContract`, `NativeAbiContract` et
`OrientedContextContract program-facing`. Ces onze premières invocations
(cinq de façade et six régressions) plus les quatre de transport forment
les quinze par OS, sans campagne globale.

Les invocations utilisent les mêmes classes et bibliothèques que
[le lot FFM](#steering-registry-ffm). Les cinq tâches
`testSteeringRegistry{Composition,Metadata,Contracts,Resources,Ownership}Java`
sont enregistrées dans `check` ; un dry-run de la tâche Composition
confirme le raccord. Les JVM de qualification sont lancées directement
pour éviter leur dépendance `buildNative` plus large.

Les dix fichiers Java du lot sont formatés et contrôlés par clang-format
22.1.8 local, avec style explicite LLVM/Java, quatre espaces et 100
colonnes ; le contrôle interdit toute différence hors espaces. Le style
du dépôt est réservé à `Language: Cpp` et reste inchangé. Les essais
initiaux de réemploi direct du fichier C++ ont refusé Java, avant toute
réécriture. Le dernier ajustement de fermeture passe aussi le dry-run
du formatter. Aucune source C++ nouvelle à analyser pour le nommage.

Une première vérification de ressources a révélé que le codec de clé
traitait la capacité de stockage du registre comme une limite syntaxique
par clé. Le raccord transmet désormais les clés sous le plafond wire et
laisse C imposer la capacité native cumulative ; le résultat est bien
`MEMORY_LIMIT`. Les clés UTF-8 invalides restent refusées. Les compteurs
connus restent visibles sur un refus avant entrée dans le noyau.

Ce lot qualifie des préférences personnalisées, y compris les programmes.
Leur [rétention dans le suivi Java](#java-following-registry) et leur
[injection dans les phases physiques locales](#java-registered-steering-phases)
sont qualifiées dans les lots suivants ; les régressions de suivi intégré
de ce lot de préférences ne suffisaient pas à les prouver. Aucun gain de performance ni borne
de mémoire VM totale n'est revendiqué. [Décision et limites](architecture.md#java-steering-registry),
[contrat et usage](kernel.md#java-steering-registry).

<a id="java-following-registry"></a>
## Registre Java dans le suivi physique — T172 P38b.3a

Le 11 novembre 2026, **26 invocations JVM ciblées passent**, treize
sur Windows et treize sur Linux. `compileBindingContractJava --offline`
compile les produits avec les jextract 25 locaux et les arbres existants.
Les bibliothèques de P38a sont réutilisées : aucune source C/C++ ni ABI
modifiée, aucune reconstruction native globale.

| Catégorie `FollowingRegistryContract` | Preuve exercée |
| --- | --- |
| journeys | Huit parcours : Ground/Volume × plan/session LPA* × préférence directe/programme. Le calcul Java est réellement appelé pendant les phases ; commandes intégrées par ExecutionDriver, reçus et arrivée. Admission sans calcul anticipé ; registre retenu avant et après arrivée |
| admission | Clé absente et remplacement refusés sans retirer les anciennes racines ; même registre réemployé sans réentrance. LPA* refuse le déplacement du départ sur les deux domaines. D* Lite permet la nouvelle admission et la fermeture de l'ancien registre après remplacement. Suffixe protégé Ground sans nouveau calcul, suffixe Volume réellement recalculé. Admission simple permise retirant le registre ; programme requis interdisant ce contournement |
| callbacks | Exception de calcul restituée avec identité de cause et autorité libre ; deux plans partageant le registre sans cause périmée ; réentrée entre plans/fermeture pendant callback refusées ; source d'observations en échec avant calcul |
| resources | Épuisements de crédits/scratch ignorés restant effectifs ; plafond de décodage du callback, observations trop grandes/périmées et wire nul ; aucun effet physique ni commande sur refus |
| ownership | Plans Ground et Volume partageant les fonctions ; refus depuis un thread étranger ; un plan ferme sans retirer la dépendance de l'autre ; contexte/scratch périmés ; fermeture du registre seulement après le dernier consommateur |

Les cinq catégories de `SteeringRegistryContract` sont rejouées. Les
trois autres invocations sont `FollowingOwnersContract` (suivi linéaire,
orienté et consommateurs directs de l'autorité),
`NavigationContextContract programSource` et
`OrientedContextContract program-facing`. Soit cinq nouveaux contrats,
cinq de registre et trois de consommateurs directs par OS. Une
invocation regroupe plusieurs assertions ; ce nombre ne représente pas
26 fonctionnalités globales terminées.

Les commandes JVM utilisent `--enable-native-access=ALL-UNNAMED`,
les classes `classes/java/{main,bindingContract}/<OS>` et les bibliothèques
`native/Windows/rgn_java.dll` ou `native/Linux/librgn_java.so` du produit
`build/gradle/products/rgn-java-bindings`. Les cinq tâches
`testFollowingRegistry{Journeys,Admission,Callbacks,Resources,Ownership}Java`
sont incluses dans `check`. Le dry-run de la tâche Journeys confirme
ce raccord ; les qualifications lancent les JVM directement pour éviter
sa dépendance `buildNative` plus large. Les huit fichiers Java du lot
sont formatés/contrôlés par clang-format 22.1.8, LLVM/Java, quatre espaces,
100 colonnes, avec garde contre les différences hors espaces. Aucune
unité C++ modifiée à soumettre à l'analyse de nommage.

Le banc réutilise le monde rectangulaire Ground et le volume dont la
moitié haute est bloquée de `NavigationContextContract`, son sampler,
son modèle cubique hôte et son intégrateur de commandes. Cette géométrie
Volume subdivise les feuilles pour le plafond de génération de mouvement
choisi. Ce n'est pas une qualification de toutes les discrétisations
ou de tous les hôtes. Aucun mouvement métier n'est ajouté au kernel.

Les essais ont confronté les assertions au protocole existant : les
handles de setup encore empruntés refusent leur fermeture ; guide et
état initial sont capturés avant leur transfert à l'exécution ; le refus
de réancrage venait de LPA*, pas du domaine Ground ; la dernière phase
protégée n'appelle pas nécessairement le steering. Ces comportements
restent conservés. Un registre fermé n'est jamais ignoré pour poursuivre
une exécution : l'admission sans suivi retire explicitement sa racine.

Le résultat prouve le raccord au suivi avec ses commandes et reçus.
Les [registres des phases locales SteeringPhase](#java-registered-steering-phases)
sont qualifiés séparément. Les autres obligations du backlog global
**17/22** restent ouvertes. Aucun gain de débit,
RSS total ou campagne Studio complète n'est déduit de ce lot.
[Décisions et sources](architecture.md#java-following-registry),
[contrat](kernel.md#java-following-registry).


<a id="c-registered-steering-phases"></a>
## Qualification du registre dans les phases C — T172 P38b.3b

Le 11 novembre 2026, construction des six cibles concernées dans les arbres
Windows/MinGW et Linux existants. **37/37 tests CTest par OS**, comprenant
les cinq nouveaux rgn.java-steering-registered-phase-* : realization,
validity, ownership, resources et continuation. Les 32 régressions concernent
les programmes/phases historiques, sources modernes, profils à programme,
recettes, registres et le contrat simple de phase. Aucun ancien binaire de
phase substitué à la cible reconstruite.

Le nouveau lot vérifie Ground/Volume, seul/profil, intent direct, recette,
sélection, garde et acquisition conditionnelle. Les callbacks sont réellement
appelés ; les valeurs préparées continuent à vivre après fermeture du registre,
de la recette/programme et du profil. La continuation choisit de nouveau un
registre, garde l'identité d'exécution et consomme le grant restant. Refus sur
combinaisons incohérentes, source périmée, corps bloqué, mauvais thread,
réentrance, quotas ignorés et exception C++ ; arrêt observé après refus.

Portée : fixture C de protocole/ABI. Ses reçus utilisent les références natives ;
elle ne qualifie pas à elle seule un actionneur physique indépendant, Studio,
Paper, tous les modes de steering ou la façade Java personnalisée. Cette
qualification physique indépendante appartient au raccord JVM suivant.

Format épinglé 22.1.8 : 490 fichiers possédés, aucun à formater après write/check.
Nommage sur les deux unités modifiées et leur header consommé : trois fichiers
couverts, zéro non analysé et zéro diagnostic ; 487 autres fichiers hors audit.
Aucun nouveau build tree, copie SDK ou profil produit. Aucun gain de performance
annoncé. [Contrat](kernel.md#c-registered-steering-phases),
[choix sourcés](architecture.md#c-registered-steering-phases).


<a id="java-registered-steering-phases"></a>
## Qualification Java des phases enregistrées — T172 P38b.3b

Le 11 novembre 2026 : jextract 25 local, JDK 25, génération/compilation Gradle
hors ligne dans les arbres existants Windows et Linux. **15 invocations JVM
ciblées passent par OS** : cinq catégories SteeringPhaseRegistryContract
(realization, validity, callbacks, resources, continuation), cinq de
SteeringRegistryContract et les régressions SteeringProgramPhaseContract,
SteeringRecipePhaseContract, SteeringRecipeContract, SteeringProgramContract,
NativeAbiContract. Ce dernier vérifie les layouts historiques et le refus
d'ABI incompatible ; les quatre nouvelles entrées traversent réellement FFM.

La réalisation couvre 20 ouvertures : Ground/Volume × seul/profil × direct,
recette, sélection, garde ou programme. Le calcul personnalisé est appelé,
puis les owners de setup ferment avant les commandes. Le driver physique
partagé intègre le mouvement indépendamment et les reçus confirment l'arrivée.
La continuation couvre 12 parcours (deux domaines × seul/profil × refus
travail/exception/collision), avec registre remplacé explicitement, nouvelle
branche choisie, même autorité, crédits restants et arrêt observé après refus.
Les catégories isolent aussi fermeture en callback, réentrance, mauvais thread,
owner fermé, scratch/contexte expirés, causes d'acquisition/calcul originales,
refus de mémoire et de travail ignorés, puis récupération de l'appel suivant.

La fixture de phase intégrée déclare zéro scratch ; le test personnalisé
configure explicitement 4096 octets pour sa demande autonome. Aucun quota
runtime n'est augmenté implicitement. Le refus mémoire teste une allocation
supérieure à ce plafond. Les comptes natifs ne représentent pas la mémoire VM.
Les anciennes recettes/programmes gardent leurs budgets mesurés.

Les cinq tâches testSteeringPhaseRegistry{Realization,Validity,Callbacks,Resources,Continuation}Java
sont enregistrées dans check et réutilisent bindingTest ; leur dry-run ciblé
passe sans exécuter les dépendances natives plus larges. Les JVM ont été lancées
directement contre chaque bibliothèque construite, pour éviter une campagne
native globale. Les trois fichiers Java sont formatés avec clang-format
22.1.8, style Java explicite ; contenu hors espaces préservé et idempotence.
Le lot C associé passe 37 tests par OS. Pas de nouveau tree/SDK, ni promesse de
débit mesuré, ni qualification générale Studio/Paper ou de tous les modes.
Le backlog reste **17/22** ; recherche/réparation personnalisées, catalogue
Java autonome et autres écarts du tableau restent ouverts.
[Contrat](kernel.md#java-registered-steering-phases),
[décisions sourcées](architecture.md#java-registered-steering-phases).


<a id="static-search-query-transport"></a>
## Qualification de la requête statique C — T172 P39.1

Le 11 novembre 2026, arbres existants Windows/MinGW et Linux : **16 tests
ciblés passent par OS**. Les cinq rgn.java-search-query-* (search, validity,
resources, ownership, publication) construisent et exercent la vraie requête
native. Dix régressions rgn.search-* / rgn.dijkstra-* couvrent paths,
identities, resources, invalidation et composition. Le consommateur C
rgn.java-steering-phase-contract est reconstruit et passe avec le header
étendu. Aucune campagne générale de navigation, Studio ou JVM.

Le lot vérifie les deux modes intégrés sur un graphe pondéré où le chemin
optimal passe par un intermédiaire, avec avances bornées, zéro tranche,
IDs/actions/coûts copiés et source complète/partielle. Refus sur mauvaise clé,
cap de clé, valeurs invalides, exception de calcul/métadonnées, émission depuis
un callback non autorisé ; réentrance refusée avant accès aux inputs/outputs.
Les limites natives de travail, workspace, états et file restent distinctes,
y compris quand le callback ignore l'épuisement de crédits ou de scratch.

La source peut changer de révision entre avances : l'ancienne recherche
refuse Stale. Le mauvais thread n'invoque pas la source et ne touche pas la
sortie. Jetons expirés refusés et annulation terminale vérifiée. La publication
reste atomique sous capacité insuffisante, cap de staging nul, crédit de
copie épuisé et révision changée ; aucune écriture partielle du chemin.

Format épinglé 22.1.8 : 492 fichiers possédés, zéro à formater après write/check.
Audit de nommage des deux nouvelles unités et de leur header consommé : trois
fichiers couverts, zéro non analysé, zéro diagnostic ; 489 autres hors audit.
Les comptes de workspace incluent le scratch natif du callback. Staging,
contrôleurs fixes, graphes hôtes, VM et metadata d'allocateur ont leurs scopes
séparés. Aucun nouveau build tree, copie SDK, profil ou rapport runtime.

Limites : registre intégré uniquement dans rgnSearchOpen. L'[entrée avec
factories](#static-search-registry-transport) est qualifiée séparément ; son
raccord à la chaîne capturée et la façade Java restent à implémenter. Aucune
preuve physique, coordination ou parité globale n'est déduite de ces graphes. Le backlog reste **17/22**.
[Contrat](kernel.md#static-search-query-transport),
[choix sourcés](architecture.md#static-search-query-transport).


<a id="static-search-registry-transport"></a>
## Qualification des factories statiques C — T172 P39.2

Le 11 novembre 2026, arbres Windows/MinGW et Linux existants : **21 tests
ciblés passent par OS**. Cinq nouveaux rgn.java-search-registry-* (search,
validity, resources, ownership, publication), cinq du socle query, le
consommateur C du header rgn.java-steering-phase-contract et dix régressions
rgn.search-* / rgn.dijkstra-* (paths, identities, resources, invalidation,
composition). Cibles concernées reconstruites avant CTest, aucune campagne
générale de navigation, Studio ou JVM.

L'extension de test résout seulement des étoiles à un saut depuis une racine
non-but, avec au plus deux voisins tous buts. Elle choisit le coût minimal
et refuse Unsupported si un voisin exige une recherche plus profonde. Ce
n'est pas une réimplémentation de Dijkstra ni une qualification d'un solveur
général. Sur cette même source, modes intégrés et extension publient les
mêmes IDs/actions/coûts ; leurs compteurs prouvent l'appel réel de la factory.

Le cycle create/advance/copy/cancel/destroy est exercé, dont snapshot initial
de l'état et vraie solution calculée pendant create sans nouvel appel depuis
report ou advance terminal. Vérifications : deux query states indépendants,
fermeture retenue, mauvais thread et tokens expirés avant validation native ;
les métadonnées exhaustion ne peuvent ni prolonger l'ancien jeton ni réentrer
la source pendant le callback. Nettoyage unique du
userdata partiel après exception ; destruction nonthrowing violée enregistrée
sans retry. Rapports malformés, dépassement de tranche, mémoire/crédits ignorés
et staging invalide ne deviennent ni chemin publié ni succès de recherche.

Les tests préservent MissingData avec payload numérique inapplicable,
refusent la provenance invalide avant la factory et n'acceptent pas NoPath sur
exhaustion partielle. Les refus de la copie personnalisée laissent la mémoire
du demandeur intacte. Les tests du socle direct gardent révisions, budgets,
annulation, copies atomiques et refus distincts d'états/file/workspace.

Format épinglé 22.1.8 : 494 fichiers possédés, aucun à formater après write/check.
Audit des trois unités et de leurs deux headers : cinq fichiers couverts,
zéro non analysé, zéro diagnostic ; 489 autres fichiers hors audit. Les
allocations workspace/scratch/staging sont natives et bornées ; les objets
VM/hôtes, metadata et coûts externes restent séparés. Pas de nouveau build
tree, copie SDK ou sortie runtime implicite ; aucun gain de performance annoncé.

Limites : API C directe, sans registre encore sélectionnable par les profils
ou contextes de navigation. Ni façade FFM typée Java, ni réparation incrémentale
personnalisée, ni preuve physique/coordination ne sont qualifiées par ce lot.
Backlog global inchangé **17/22**. [Contrat](kernel.md#static-search-registry-transport),
[décisions et sources](architecture.md#static-search-registry-transport).

<a id="navigation-search-registry"></a>
## Qualification du registre dans les chaînes C — T172 P39.3

Le 11 novembre 2026, **39/39 tests ciblés passent sur Windows et 39/39 sur
Linux**, dans les arbres existants. Six cibles reconstruites :
rgn_java_navigation_context_contract, rgn_java_source_composition_contract,
rgn_java_section_request_contract, rgn_java_search_query_contract,
rgn_java_steering_registry_contract et rgn_java_contract. Filtre CTest :

```text
^rgn[.]java-((context|composition|section-request)-|search-(query|registry)-|steering-registry-)
```

Six nouvelles entrées couvrent cinq catégories de contexte enregistré
(journeys, ownership, resources, epochs, keys) et le parcours mixte enregistré.
Les 33 régressions sont les cinq contextes intégrés, huit compositions, cinq
résolutions de sections, dix recherches query/registry et cinq usages du
registre de steering. Les deux derniers groupes vérifient aussi la garde
commune modifiée. Aucune campagne générale kernel, Studio ou JVM.

L'extension test.native délègue à l'A* natif par les vues de source C, dans le
workspace du query parent. Elle ne connaît ni coordonnées de fixture ni chemin
précalculé. Les compteurs prouvent create/advance/copy et la destruction des
états. Chaque delta de travail du solveur est chargé au grant original avant
publication ; les requêtes de source sont déjà comptées par le service natif.

Les clés commune, profil et routing sont consommées par les parcours statiques
Ground/Volume, jusqu'aux commandes, reçus et arrivée au repos. Les ouvertures
réparables conservent leur LPA* distinct et atteignent aussi l'arrivée. La
composition Ground–Volume–Ground est exécutée pour deux corps, en statique et
en session. L'hôte intègre les accélérations affines des phases cubiques ; il
déduit ses contacts des deux plateformes géométriques. Les poses/vitesses des
reçus ne copient ni cible ni échantillon de position du plan. Ce banc analytique
ne remplace pas une qualification de physique Minecraft ou d'un autre moteur.

Les refus de fermeture du registre/contexte/demande vivant sont vérifiés.
Révisions, mauvais thread, callbacks réentrants, mémoire et budgets exacts ou
insuffisants gardent leurs refus. La requête de clé statique conserve la branche
réparation et son origine. Cap de clé insuffisant, enum/clé simultanés et droit
STRATEGY absent sont refusés ; le dernier cas ne consomme aucun crédit. Une clé
inconnue se compose comme valeur, puis refuse Unsupported à l'ouverture sans
plan ni appel à une factory de repli. Les trois créateurs refusent un registre
null avant préparation, avec sorties remises à zéro.

Échec corrigé : la première composition enregistrée désarmait la garde de
l'appel extérieur après une garde interne. L'assertion de refus réentrant
dans le validateur physique reste active et passe après restauration de l'état
précédent. Autre échec : lancement sans PATH MinGW bloqué avant le test ; les
imports DLL ont été inspectés et ce processus identifié a été arrêté. CTest
transmet maintenant le répertoire du compilateur aux seuls processus de test.
Le lot Windows final passe depuis un PATH parent limité à Windows et System32,
sans DLL copiée, modification de PATH utilisateur ou liaison statique nouvelle.
Ce contrôle ne change pas le contrat d'un lancement direct hors CTest.

clang-format épinglé 22.1.8 : **496 fichiers possédés, zéro à formater** après
write/check. Audit par bases de compilation Linux existantes : **14 fichiers
modifiés couverts, zéro non analysé, zéro diagnostic** ; 482 autres fichiers
hors audit. Les arbres et SDK existants sont réutilisés. Aucune collecte runtime
implicite ni gain CPU revendiqué. Les objets VM/hôtes, métadonnées d'allocateur
et contrôleurs conservent leurs scopes mémoire distincts.

Limites : le protocole n'établit pas l'optimalité d'une extension arbitraire.
La génération FFM/façade Java de ces factories et leur sélection dans ses
chaînes restent à faire ; la réparation personnalisée demeure distincte.
Le backlog global reste **17/22**. [Contrat](kernel.md#navigation-search-registry),
[choix, alternatives et sources](architecture.md#navigation-search-registry).

<a id="static-search-ffm"></a>
## Qualification FFM des recherches statiques — T172 P39.4a

Le 11 novembre 2026, jextract local 25/JDK 25 génèrent puis compilent main et
bindingContract hors ligne sur Windows et Linux. **Dix invocations JVM ciblées
passent par OS** : SearchFfmContract search/contracts/resources/ownership/publication,
les quatre SteeringRegistryFfmContract et NativeAbiContract. Les bibliothèques
natives existantes sont consommées, sans reconstruction, nouvelle copie SDK ou
campagne Studio/navigation. Le lot Windows passe avec un PATH parent limité à
Windows et System32. Aucun nouveau package SDK n'est qualifié.

L'inventaire du header contre les sources générées constate, sur chaque OS,
**24 fonctions, 14 records et 10 types de callback présents**, aucun manquant.
Fichier d'arguments : 55 610 octets Windows, 55 579 Linux, sous le plafond
existant de 65 536. Les listes jextract et le source set incluent explicitement
le banc ; ses cinq tâches testSearchFfm*Java sont rattachées à check. Les classes
générées restent dans l'arbre de build et aucun layout/lookup manuel n'est ajouté.

Les solveurs natifs A*/Dijkstra trouvent le chemin de trois états à coût 2 sur
le graphe Java, en évitant l'arc direct de coût 5. Copie des IDs/actions et
exhaustion complète/partielle sont vérifiées. La factory de protocole ne sait
traiter qu'un arc vers un but : refus explicite du graphe général, état dans le
workspace natif, calcul/source réellement appelés et rapport conservé sans
nouveau callback. L'action uint64 garde ses bits hauts. Les cinq entrées de
sélection contexte/couche sont liées et refusent les arguments invalides ; ces
appels ne prouvent pas une navigation physique enregistrée depuis Java.

Les tests refusent source/rapport malformés, exceptions VM, réentrée de source
depuis le consommateur et clé inconnue. Les causes VM restent observables après
destruction du query. MissingData conserve son payload numérique inapplicable.
Travail/scratch ignorés par source ou factory restent des refus ; les limites
états/frontier/octets ont des diagnostics distincts. Deux query states sont
indépendants, le registre retenu refuse close, le mauvais thread ne touche ni
sortie ni source, les jetons source/factory/consommateur expirent. Le create
partiel est détruit exactement une fois, l'annulation demeure terminale.

La copie conserve intégralement la sortie sur capacité insuffisante, staging
nul, grant de copie épuisé ou payload malformé ; aucune croissance de budget.
Les régressions vérifient aussi les anciens upcalls steering et les tailles,
alignements/offsets natifs des profils, puis le refus de l'ABI incompatible.
Le contrôle C++ de nommage/format ne s'applique pas : aucune source C/C++ changée.
Les bornes natives ne comptent pas les objets VM/hôtes ou métadonnées externes.

Deux défauts du banc ont été corrigés sans modifier le runtime : omission du
fichier dans la liste contractSources, détectée au premier lancement JVM, puis
tentative de réentrée placée dans le scénario réussi. Son refus natif reste
testé dans une catégorie négative séparée. Les compilations et dix exécutions
finales portent la version corrigée sur chaque OS.

Limites : protocole FFM interne. La façade publique typée, les racines de stubs
retenues par ses contextes et leurs parcours physiques restent à réaliser.
Le backlog reste **17/22**. [Contrat](kernel.md#static-search-ffm),
[décisions et sources](architecture.md#static-search-ffm).

<a id="public-static-query"></a>
## Qualification de SearchSpace/SearchQuery publics Java — T172 P39.4b.1

Le 11 novembre 2026, **12 invocations JVM ciblées passent par OS** :
SearchQueryContract search/contracts/resources/ownership/publication (cinq),
SearchFfmContract (cinq), SampledSearchContract et SectionRequestContract.
Compilation main/bindingContract hors ligne avec jextract/JDK 25 existants ;
bibliothèques natives précédentes réutilisées, aucune reconstruction C++ ou
nouvelle copie SDK. Windows est lancé avec un PATH limité à Windows/System32.
Sous Linux, les dix catégories puis les deux régressions sont exécutées
séparément après correction de la fin de script PowerShell/Bash ; aucun test
ni grant produit n'est rejoué implicitement pour obtenir un succès.

Les deux solveurs natifs A*/Dijkstra trouvent le chemin de trois états à coût 2
sur la source publique hôte, face à l'arc direct de coût 5. Les compteurs natifs
et les callbacks prouvent le calcul réel. Les IDs/actions uint64 gardent leurs
bits hauts dans les longs Java, les préfixes copiés et leur provenance restent
corrects. Les copies non modifiables survivent à la fermeture du query/stubs.
Exhaustion complète/partielle et évaluation MissingData avec NaN inapplicable
gardent les diagnostics natifs.

Le banc vérifie absence de fallback, UTF-8 inconnu, UTF-16 malformé, exceptions
de métadonnées/évaluation contenues et cause exacte conservée après close.
Wire nul refuse avant recherche ; cap callback nul avant évaluation hôte.
Débordements crédits/scratch et wire ignorés dans le callback restent effectifs.
États/frontier/octets natifs gardent leurs phases distinctes, sans agrandissement
de grant. Le refus de transport n'est pas présenté comme une fin de recherche.

Mauvais thread, réentrance Java et ouverture native imbriquée refusent avant
callbacks/publication. Context, Sink et segment scratch utilisés après retour
refusent. L'ancien query ne reprend pas sur une révision changée, l'annulation
est terminale, close est idempotent et une lecture après close refuse.
La copie sous cap d'étapes, staging nul ou crédit épuisé publie une liste vide.
Le parcours de 20 états avec wire de 400 octets refuse sa copie avant débit,
conserve FOUND et ses crédits initiaux ; aucune nouvelle recherche cachée.

La façade utilise uniquement le chargeur public existant dans son banc. Le
sampled dispose maintenant d'une entrée main propre sur son run existant,
permettant cette régression sans toute la campagne GroundContract. Les
régressions conservent préparation/validateurs/reçus natifs et résolution des
sections communes/profils/requêtes. Les cinq tâches testSearchQuery*Java et
testSampledSearchJava sont dans check. Contrôle des imports : les noms Java
qualifiés restent dans imports/package ; aucune source C/C++ modifiée, donc
pas de format/audit C++ à revendiquer pour ce lot.

Limites : registre intégré dans cette entrée publique. Les factories Java,
leur rétention dans les contextes et leurs parcours physiques restent ouverts.
Les caps de wire/étapes ne mesurent pas les objets VM, stubs, metadata externes
ou le RSS. Aucun nouveau package ni gain CPU global n'est qualifié. Le backlog
reste **17/22**. [Contrat](kernel.md#public-static-query),
[décisions, alternatives et sources](architecture.md#public-static-query).

<a id="public-static-registry"></a>
## Qualification du registre/factories Java directs — T172 P39.4b.2a

Le 11 novembre 2026, **15 invocations JVM ciblées passent par OS** :
SearchRegistryContract composition/contracts/resources/ownership/publication
(cinq), SearchQueryContract (cinq) et SearchFfmContract (cinq). Compilation
main/bindingContract hors ligne, JDK/jextract 25 locaux, bibliothèques natives
et arbres existants. Windows passe avec un PATH limité à Windows/System32.
Aucune reconstruction C++, nouvelle copie SDK, campagne Studio/navigation ou
qualification de package global. Les cinq tâches testSearchRegistry*Java
sont enregistrées dans check.

Le témoin d'extension est volontairement limité à un arc vers un but ; il
refuse un graphe plus général. Ce n'est pas une réimplémentation Java de
Dijkstra/A*. Les compteurs prouvent create/report/advance/copy/cancel/destroy
réels ; read et l'avance terminale gardent le cache natif. IDs/actions/coûts,
chemin possédé et modes intégrés dans le même registre sont vérifiés. Un mode
intégré utilise zéro slot Java mais conserve le registre C jusqu'à sa fermeture.

Slot VM plein refuse avant host create et n'évince pas l'état vivant. Cap de
callback insuffisant avant publication libère son slot. Wire de setup nul,
clé absente, inscription dupliquée et cap d'entrées gardent leurs refus.
Crédits, workspace et wire ignorés par la factory ne deviennent pas succès.
Les refus/throws de create, report et advance gardent le diagnostic natif ;
les State retournés sont détruits exactement une fois. Un create qui lève
avant de retourner un State ne ferme pas un objet hôte jamais transféré, mais
retire son slot et sa lease à la destruction native du userdata partiel.

Close retenu, callback réentrant et mauvais thread conservent les owners.
Le contexte parent suspendu refuse l'accès depuis le consommateur. Context,
PathSink et scratch consommateur expirent au retour ; workspace parent et
consommateur survivent jusqu'au retirement puis refusent l'accès Java. Le
workspace reste lisible pendant State.close. Les deux queries gardent des
causes isolées. Une exception de destroy void est contenue, comptée une fois
côté Java, avec compteur C++ inchangé ; query et registre conservent sa cause
après close. Annulation normale ou levée restent terminales. Copie tronquée
ou staging nul ne publient aucun chemin partiel.

Échec corrigé : un précontrôle Java des slots masquait Reentrant par
AuthorityUnresolved au close depuis le callback. C reprend l'autorité sur
l'ordre de refus. Les quinze exécutions finales de chaque OS portent ce
correctif. Imports/package vérifiés : pas de nom Java qualifié dans les
méthodes. Aucune source C/C++ modifiée ; aucun audit de format/nommage C++
global n'est déduit. VM, FFM, hôte et metadata externes restent hors compteurs
de mémoire native ; aucun gain CPU mesuré n'est annoncé.

Limites : entrée directe. La rétention Java dans les contextes, les clés par
couche et les parcours physiques personnalisés Ground/Volume/mixte restent
à qualifier. Le backlog reste **17/22** et P39.4b.2/T172 demeurent ouverts.
[Contrat](kernel.md#public-static-registry),
[architecture et sources](architecture.md#public-static-registry).

<a id="captured-java-search-registry"></a>
## Qualification du registre Java capturé — T172 P39.4b.2b

Le 11 novembre 2026, **19 invocations JVM ciblées passent par OS**, Windows et
Linux. Compilation Java
main/bindingContract hors ligne, JDK/jextract 25 locaux, bibliothèques et arbres
natifs existants. Windows utilise un PATH limité à Windows/System32, sans DLL
runtime récupérée dans le shell. Aucune reconstruction native ou copie SDK.

- SearchContextContract : journeys/contracts/resources/ownership/publication.
  Ground/Volume statiques et réparables arrivent par commandes et reçus du
  driver physique existant. Le parcours mixte passe pour deux corps et leurs
  transferts distincts ; la fermeture du registre est refusée pendant capture.
  Les solveurs intégrés utilisent zéro slot Java malgré ce registre partagé.
- Les factories de refus prouvent la sélection personnalisée dans Ground,
  Volume et Composition : create/report/advance en erreur, causes propres au
  plan, état partiel détruit, absence de fallback et retirement unique. Deux
  queries vivantes gardent leurs causes distinctes ; le plan en échec conserve
  sa cause au prochain advance terminal sans rappeler le solveur hôte.
- Slot plein refuse avant create sans éviction ; le premier état reste utilisable
  et sa libération permet une nouvelle demande explicite. Cap wire nul de capture
  rend MEMORY_LIMIT et libère l'emprunt. Mauvais thread, fermeture prématurée,
  GC du propriétaire local et réentrance publique conservent les bons owners.
  Un snapshot planning ne publie aucun chemin exécutable. Une exception close
  est contenue, comptée côté Java, sans contaminer le plan suivant ; sa cause
  reste accessible après fermeture du registre.
- Régressions directes : SearchRegistryContract (cinq catégories),
  NavigationContextContract journeys/ownership/resources/epochs/values (cinq),
  SourceCompositionContract journeys/ownership (deux), FollowingRegistryContract
  callbacks/ownership (deux). Le changement HostCallbacks est ainsi exercé avec
  les chaînes historiques et le registre de suivi.

Le premier test supposait à tort qu'un échec create devait faire échouer open.
Lecture de NavigationBuilder/Plan : create peut rendre une query dont le
snapshot est déjà en échec ; advance du plan propage ce statut. Le test ferme
maintenant son handle même si l'échec est observé à cet advance. Les owners
retiennent le même diagnostic lors des opérations, sans déplacer la création
ou modifier le noyau pour satisfaire le test.

Ces preuves ne qualifient pas une recherche Java générale ni ses parcours
physiques personnalisés. Délégation native depuis la factory et clés par couche
restent ouvertes ; backlog **17/22**, P39.4b.2/T172/objectifs globaux actifs.
Pas de modification C++, campagne Studio ou nouveau gain CPU annoncé.
Les cinq tâches testSearchContext*Java sont inscrites dans check.
[Contrat](kernel.md#captured-java-search-registry),
[choix et trois sources indépendantes](architecture.md#captured-java-search-registry).

<a id="native-search-delegation"></a>
## Qualification C de la délégation — T172 P39.4b.2c

Le 11 novembre 2026, **15 tests C ciblés passent par OS**, Windows et Linux,
sur les sources finales, dont les refus de création eager et de mutation en copie.
Cible unique rgn_java_search_query_contract dans les arbres natifs existants :
cinq rgn.java-search-delegation-{search,validity,resources,ownership,publication}
et les dix rgn.java-search-{query,registry}-* de régression directe. Aucune
campagne Studio, reconstruction de kernel ou qualification JVM globale.

- Chaîne personnalisée -> personnalisée -> A*/Dijkstra natif, sur le graphe
  branchant partagé. Le chemin optimal conserve trois états, coût 2, actions
  originales et deux expansions, copié par les mêmes validateurs natifs.
- Clé absente, dépassement de tranche, source partielle et token de source
  refusent sans succès inventé ; enfant annulé garde sa phase explicite. Une
  factory ne peut sous-déclarer les états/files de ses enfants dans son rapport.
  Une initialisation eager créée pendant une tranche hérite du reste de cette
  tranche avant toute expansion. La copie refuse création et expansion de
  recherches derrière le snapshot cached, sans modifier la sortie.
- Quotas nombre/profondeur/clé, création globale à travers une factory
  intermédiaire, récursion bornée et capacités états/file des frères. Un enfant
  passe sous son peak mesuré ; deux enfants refusent sous cette même enveloppe
  parent. Un crédit en moins refuse avec le grant original, sans renouvellement.
- IDs uniques et accès inter-parent refusé, tokens expirés avant écriture,
  registre retenu et ordre de retirement parent puis enfant. Les assertions des
  destructeurs sont observées via retirementFailures, pas avalées silencieusement.
- Copies enfant et parent trop courtes : aucune publication ni crédit de copie ;
  révision modifiée avant publication : sortie inchangée et Stale. Le premier
  test attendait à tort MemoryLimit pour une capacité de sortie courte ; le
  contrat existant retourne Refused. Le noyau n'a pas été modifié pour ce test.

Format épinglé clang-format 22.1.8, 498 fichiers détenus ; audit ciblé de six
fichiers, trois unités parsées, zéro diagnostic/non-parsé (492 hors scope).
Ces contrôles portent sur la version finale du contrat. Windows
CTest utilise un PATH parent Windows/System32 et son environnement de test
configuré ; le compilateur, lui, requiert le bin MinGW dans le PATH du build.
L'échec initial sans cette configuration ne justifie aucune copie de DLL/SDK.

Aucun gain CPU mesuré, rapport/profil runtime ou dépendance distante ajoutée.
Ce lot C ne qualifie ni les nouveaux stubs FFM, ni leur façade Java, ni les
parcours physiques avec factories personnalisées. Backlog **17/22**, action
P39.4b.2/T172/objectifs globaux actifs.
[Contrat](kernel.md#native-search-delegation), [décisions](architecture.md#native-search-delegation).

<a id="java-search-delegation"></a>
## Qualification de la délégation Java — T172 P39.4b.2d

Le 11 novembre 2026, **27 invocations JVM ciblées passent par OS**, Windows et
Linux, après compilation main/bindingContract hors ligne avec JDK/jextract 25
locaux et les bibliothèques natives existantes. Aucune reconstruction C++ ni
copie SDK ou campagne globale. Windows passe avec un PATH parent Windows/System32.

La génération recherche sélectionne maintenant 30 fonctions, 15 records et dix
callbacks ; les six nouveaux exports et le layout de délégation (24 octets x64)
sont exercés par la façade. Fichiers arguments : 56 002 octets Windows,
55 971 Linux, sous la limite 65 536 ; sorties propres à chaque plateforme et
réécrites dans le scratch existant. ABI 11, anciens layouts inchangés.

- SearchDelegationContract composition : factories Java imbriquées vers les
  vrais A*/Dijkstra, graphe branchant, chemin optimal/coûts/actions uint64.
  Les parcours Ground/Volume et mixte à deux corps vont jusqu'aux commandes
  d'accélération, reçus et arrivée observée avec ces factories ; tous les états
  VM sont retirés une fois. Aucun ranking ou graphe de recherche recopié en Java.
- contracts : source complète/partielle, clé absente sans fallback, enfant créé
  à advance et cause isolée de la racine, nouvelle query non contaminée.
  L'initialisation eager hérite du reste de tranche avant expansion ; collisions
  physiques Ground/Volume restent NoPath, sans phase exécutable.
- resources : plafonds créations/profondeur/clé, slots VM partagés dans l'arbre,
  création historique désactivée, crédit original moins un et refus du staging
  de copie sous cap wire. La query trouvée ne publie aucun chemin partiel.
- ownership : Context expiré, vue sur mauvais thread, Entry étranger, parent
  suspendu depuis la source. Les refus ignorés invalident la bonne opération,
  l'autre query reste utilisable et les snapshots sont des valeurs après close.
- publication : révision périmée, réentrée du sink sur un buffer partagé,
  annulation explicite de l'enfant, retirement imbriqué levé mais contenu/compté
  une fois. Les causes restent sur la query d'origine après fermeture.

Régressions directes : cinq catégories SearchFfmContract, cinq
SearchRegistryContract, cinq SearchContextContract, cinq SearchQueryContract,
et SourceCompositionContract journeys/ownership. Avec les cinq catégories
nouvelles : 27 par OS. Les cinq tâches testSearchDelegation*Java sont dans check.
Le premier essai du contrat utilisait le getter inexistant Copy.steps ; seul le
test a été corrigé vers Copy.path, sans changement de cette API.

Aucune source C/C++ modifiée ni qualification de format/nommage C++ globale
induite. Pas de nouvelle mesure CPU/FlameGraph ou garantie sur le RSS complet ;
la mémoire hôte/VM demeure coopérative. Les clés par couche, réparation
personnalisée et autres écarts gardent bindings, T172 et le backlog **17/22**
ouverts. [Contrat](kernel.md#java-search-delegation),
[choix et sources](architecture.md#java-search-delegation).

<a id="java-search-layers"></a>
## Qualification des clés de recherche Java par couche — T172 P39.4b.2e

Le 11 novembre 2026, le scope de tools/test/DEVELOPMENT.md passe sur Windows et
Linux : **20 invocations JVM par OS, 40 au total**, sur les sources finales.
Compilation FFM/main/bindingContract hors ligne avec JDK 25/jextract existants ;
après le renforcement final d'une assertion NoPath, recompilation des seuls
contrats avec les classes main/FFM finales déjà compilées. Bibliothèques et
arbres existants, sans reconstruction C++, SDK copié, capture de profilage ni campagne globale.

| Contrat | Catégories / invocations par OS | Résultat |
| --- | --- | --- |
| SearchLayerContract | composition, contracts, resources, ownership, publication — 5 | PASS |
| ProfileCommonContract | values, permissions, ownership, resources, physics — 5 | PASS |
| SectionRequestContract | contrat complet ciblé — 1 | PASS |
| ProfileCompositionContract | contrat complet ciblé — 1 | PASS |
| ProfileProgramContract | contrat complet ciblé — 1 | PASS |
| SearchDelegationContract | composition, contracts, resources, ownership, publication — 5 | PASS |
| SourceCompositionContract | journeys, ownership — 2 | PASS |

SearchLayerContract est dans contractSources et ses cinq tâches
`testSearchLayer*Java` dans check. JVM avec --enable-native-access=ALL-UNNAMED ;
classes main/bindingContract et bibliothèque de leur propre OS. Windows s'exécute
avec PATH limité aux répertoires système. Aucun résultat d'une ancienne classe
ou d'une bibliothèque de l'autre OS ne qualifie ce lot.

- Composition : commune < profil < requête, clés UTF-8 exactes et origines
  natives ; absence hérite. Le choix intégré remplace une clé commune et les
  deux ordres des setters restent utilisables. Ancien constructeur du record
  et profil historique sans composition exercent leurs entrées conservées.
  La stratégie/ressources LPA* de réparation restent distinctes.
- Contrats : droit externe STRATEGY absent, y compris après dérivation,
  refuse avant lecture d'une clé vide, UTF-16 mal formée ou trop longue pour
  le wire. Aucune configuration partielle et zéro crédit natif consommé.
  Autorisation explicite ne permet ni stratégie doublée, ni cumul clé/
  incremental, ni seconde dérivation d'un profil déjà issu d'une requête.
- Ressources : plafond UTF-8 exact puis un octet de moins, cap wire exact puis
  un octet de moins, résolution avec crédit exact puis un de moins, copie du
  rapport avec cap exact puis un octet de moins. Même contrôle du wire global
  d'assemblage et des caps de clé commune/profil. Les refus ne modifient pas
  la racine et n'ajoutent aucun grant ou retry.
- Ownership : enfant et rapports possèdent leurs valeurs après fermeture de
  la racine/builder ; les rapports restent lisibles après close de l'enfant.
  Le mauvais thread conserve PlanningException/WRONG_THREAD. L'encodage Java
  copie seulement le bit externe déjà écrit au C, sans accorder de permission.
- Publication : trois factories Java déléguant à A*/Dijkstra C++ sont réellement
  choisies par chacune des couches. Ground/Volume vont jusqu'aux commandes,
  reçus et arrivée ; collision produit précisément NoPath sans phase publiée.
  Clé inconnue produit Unsupported sans factory de remplacement. Le mixte
  exerce deux corps, transferts sous gravité et reçus ; un autre parcours
  conserve modèle hôte, domaines et programme de steering, via son admission
  de suivi. Les états VM sont retirés une fois et reviennent à zéro.

Les premiers tests avaient supposé à tort une dérivation de requête imbriquée,
une exception WrongThreadException et une admission brute pour un programme de
steering : les consommateurs ont été corrigés vers les contrats natifs existants
(Invalid, PlanningException/WRONG_THREAD, follow). Les refus n'ont pas été retirés
et aucun droit ou contrôle physique n'a été relâché pour obtenir le PASS.

P39.4b.2 est qualifié avec ses lots précédents : factories directes, capture,
délégation et clés par couche. Cela ne ferme pas T172, le registre incrémental
personnalisé, le catalogue autonome ni le backlog global **17/22**. Aucune
qualification globale du format/nommage C++ ou de la mémoire RSS n'est induite.
[Contrat](kernel.md#java-search-layers),
[choix, alternatives et trois sources](architecture.md#java-search-layers).

<a id="incremental-query-transport"></a>
## Qualification des sessions incrémentales C — T172 P40a

Le 11 novembre 2026, dans les deux arbres natifs existants, les cibles
rgn_java_incremental_query_contract et rgn_java_search_query_contract sont
reconstruites sur la bibliothèque modifiée. Le filtre ci-dessous passe
**20 contrats C sur Windows et 20 sur Linux**. Cinq SearchFfmContract JVM
(search/contracts/resources/ownership/publication) passent aussi sur chaque
bibliothèque reconstruite : **50 exécutions ciblées au total**.

~~~text
^rgn[.]java-(incremental-query|search-(query|registry|delegation))-
~~~

Les classes Java/FFM précédemment compilées sont réutilisées : aucun record
antérieur n'a changé et leurs cinq tests vérifient cette régression directe.
Les nouveaux types/fonctions incrémentaux ne sont pas encore générés/exposés
en Java ; aucun succès Java personnalisé n'est déduit du présent lot.

Les cinq catégories rgn.java-incremental-query-* vérifient :

- search : vrais LPA*/D* Lite/D*, optimum dirigé avec arc de coût nul, copie
  des IDs/actions/coûts, suppression d'un arc puis réparation sur nouvelle
  version. Entrants/sortants sont réellement appelés. Reanchor accepté par
  D* Lite/D*, refus RequiresRestart par LPA* ; refresh sous grant explicite.
- validity : mutation Busy et ancienne révision sans nouveau grant ; erreur
  de metadata du candidat avec ancienne publication conservée. Refus work,
  scratch, emit mal formé et exception d'arcs restent terminaux ; source
  incomplète ne devient pas NoPath. Une clé absente n'a pas de fallback.
- resources : crédits exacts et un de moins à la recherche initiale ET dans
  l'épisode réparé ; batches sous caps de travail/bytes exacts puis un de moins,
  nombre original avant déduplication et quota de conversion. Preflight à
  zéro crédit garde le grant/publication précédents. Staging de copie nul
  refuse sans écriture et sans restitution ou renouvellement de grant.
- ownership : mauvais thread sur query/batch, réentrée refusée, token vivant
  seulement dans le callback, IDs de batch indépendants du buffer source.
  Deux sessions LPA*/D* Lite adoptent le même batch : refus de budget isolé,
  acceptations explicites et réparation après destruction du handle initial.
- publication : petit buffer avec taille requise, sans écriture ni crédit de
  copie ; version périmée sans écriture ; annulation explicite terminale.

Les quinze autres cas sont les régressions directes query/registry/delegation
statiques, nécessaires à SourceScope et à la conversion SearchReport partagés.
Le scope est écrit avant exécution dans tools/test/DEVELOPMENT.md. Windows est
lancé depuis un PATH parent système seul ; CTest fournit le runtime configuré.
Aucun nouveau répertoire SDK/profil/campagne n'est créé.

clang-format **22.1.8** write/check passe sur l'inventaire de 500 fichiers
possédés. L'audit clang-tidy ciblé sur les trois unités touchées couvre leurs
cinq fichiers C/C++ (deux headers inclus), avec **zéro diagnostic et zéro
fichier non parsé** ; les 495 fichiers hors scope ne sont pas requalifiés.
Les tests de recherche ne constituent pas une preuve physique ni une
qualification de tout le multi-agent/DSL. Le registre incrémental personnalisé,
sa délégation, capture et façade Java restent le travail P40 suivant.
[Contrat](kernel.md#incremental-query-transport),
[décisions et trois sources](architecture.md#incremental-query-transport).

<a id="incremental-registry-transport"></a>
## Qualification du registre incrémental C — T172 P40b.1

Le 11 novembre 2026, sur les sources finalisées, Windows et Linux passent chacun
**25 contrats natifs et cinq invocations JVM**, soit **60 exécutions ciblées**.
Les trois cibles sont construites dans les arbres existants ; le contrôle final
de dépendances ne trouve aucun objet à reconstruire après formatage.

~~~text
rgn_java_incremental_registry_contract
rgn_java_incremental_query_contract
rgn_java_search_query_contract

^rgn[.]java-(incremental-(query|registry)|search-(query|registry|delegation))-
~~~

Cinq SearchFfmContract (search/contracts/resources/ownership/publication) passent
sur chaque bibliothèque reconstruite, avec les classes Java existantes : ils
qualifient la régression ABI antérieure, pas les nouveaux stubs incrémentaux.
Le scope a été écrit dans tools/test/DEVELOPMENT.md avant validation. Windows
est lancé depuis un PATH parent système seul ; CTest fournit son runtime.

Les cinq catégories du nouveau contrat vérifient :

- composition : vraies factories imbriquées vers LPA*/D* Lite/D*, vues du graphe
  et batch, réparation après suppression d'arc, reanchor selon le vrai backend.
  Deux enfants adoptent le même grant ; pending agrégé, préparation propre et
  pas/pops propres restent visibles et bornés, avec comparaison exacte au
  solveur natif de référence. Release remplace explicitement
  LPA* par D* Lite sous le candidat, vérifié par le reanchor ensuite accepté.
- contracts : snapshots hors cap, clé absente sans fallback, exception de create
  partiel/advance et destruction unique. Les intégrés ne sont pas remplaçables.
  Un vrai refus réversible garde la publication précédente.
- resources : créations/profondeur/clé, tranches trop grandes, pas propres
  surdéclarés, retained/scratch insuffisants. Le crédit exact original passe,
  un de moins échoue. Une création imbriquée eager partage le reste de tranche.
- ownership : mauvais thread, réentrée bloquée et token expiré. Enfant adopté
  puis parent refusé, enfant resté sur l'ancien épisode et exception de mutate
  produisent un nouvel épisode terminal sûr, sans rappel du callback en échec.
- publication : chemin mal formé, tentative d'advance ou release depuis copy
  ne modifient jamais le buffer appelant. Le retirement défaillant est contenu
  et compté une fois, sans retry.

Les cinq contrats P40a révisables et les quinze statiques query/registry/
delegation passent en régression directe, après extraction du support partagé
des fixtures. Aucun calcul d'algorithme n'est réimplémenté par la fixture.

clang-format **22.1.8** write/check passe sur 504 fichiers possédés. L'audit
clang-tidy ciblé couvre les quatre unités et leurs headers, **huit fichiers
C/C++, zéro diagnostic, zéro fichier non parsé** ; les 496 autres restent hors
qualification. Aucun nouveau tree SDK, campagne, profil ou cache runtime.

Le protocole vérifie les ressources/IDs/forme et le cycle de vie, pas
l'optimalité de n'importe quelle extension ou sa physique. Le service C possède
ses candidats ; l'injection C++ dans les contextes et ses usages de grants
cumulatifs restent à qualifier avec leurs vrais consommateurs. Java/capture/
clés de réparation et parcours physiques personnalisés restent ouverts dans
P40/T172 ; le compteur global reste **17/22**.
[Contrat](kernel.md#incremental-registry-transport),
[architecture et sources](architecture.md#incremental-registry-transport).

<a id="captured-incremental-registry"></a>
## Registre incrémental dans la navigation capturée — T172 P40b.2, capture

Le 11 novembre 2026, après formatage et reconstruction finale, Windows et Linux
passent chacun **26 contrats natifs et sept invocations JVM**, soit **66 exécutions
ciblées**. Les trois cibles sont construites dans leurs arbres existants ; le
contrôle final de dépendances retourne « no work to do » sur les deux OS.

~~~text
rgn_java_navigation_context_contract
rgn_java_source_composition_contract
rgn_java_incremental_registry_contract

^rgn[.]java-(context-(incremental-.*|registry-.*|values|ownership|journeys|resources|epochs)|composition-(incremental-.*|journeys|ownership|repair|registry)|incremental-registry-.*)$
~~~

Les sept nouveaux contrats parcourent les trois vrais backends LPA*/D* Lite/D*.
La fixture transporte seulement leurs IDs/rapports et les callbacks, sans calcul
de recherche, source factice ou budget indépendant :

- journeys : Ground/Volume avec registres statique et incrémental sélectionnés
  simultanément, puis parcours mixte de deux corps jusqu'aux commandes/reçus
  et à l'arrivée. Les compteurs confirment les créations, advances et copies des
  vraies factories ; leurs états sont tous détruits.
- contracts : descripteur absent refusé avant travail, descripteur vide explicite
  accepté, clé absente sans fallback, révisions planning/courant incompatibles.
- resources : seuils de capture et crédit exact de session, puis un crédit de
  moins refusé. Le registre ne renouvelle aucun grant ou cap par délégation.
- ownership : fermeture du registre refusée pendant capture/session, confinement
  des requêtes et de la sélection, réentrée bloquée, retirement unique.
- publication : collision vers NoPath, admission refusée sans commit et aucune
  commande publiée. Le parcours mixte de réparation valide en plus un nouveau
  chemin pendant un reçu inconnu, refuse le remplacement de l'autorité engagée,
  puis règle le reçu et l'interruption avant sa libération.

Les 19 régressions C directes couvrent les contextes antérieurs, leur registre
statique, la composition et le protocole du registre incrémental direct. Les
sept invocations JVM utilisent NavigationContextContract values/ownership/
journeys/resources/epochs et SourceCompositionContract journeys/ownership,
classes existantes sur la bibliothèque reconstruite. Elles qualifient les
consommateurs de l'ancienne ABI, pas une nouvelle façade Java incrémentale.
Le scope est dans tools/test/DEVELOPMENT.md. CTest Windows part d'un PATH système
seul ; son environnement de test fournit le runtime du compilateur.

clang-format **22.1.8** write/check passe sur 506 fichiers RGN. L'audit naming
ciblé couvre cinq unités et leurs headers, **huit fichiers C/C++, zéro diagnostic,
zéro fichier non parsé** ; 498 fichiers restent hors qualification. Aucun nouveau
SDK/tree, campagne, capture ou cache runtime n'est créé.

La composition expose déjà une clé de réparation ouverte. Les clés par couche
commune/profil/requête et la façade Java du registre restent ouvertes. Les
mutations C testées possèdent un candidat explicite par épisode : la réutilisation
de la même adresse de WorkBudget entre épisodes par un appelant C++ n'est pas
qualifiée par ces seuls parcours. Aucun résultat de production, nouvelle échelle
multi-agent ou performance générale n'est déduit ; le backlog reste **17/22**.
[Contrat](kernel.md#captured-incremental-registry),
[décision et trois sources](architecture.md#captured-incremental-registry).

<a id="native-repair-layers"></a>
## Réparation par couche native — T172 P40b.2b.1

Le 11 novembre 2026, la cible rgn.navigation-profile-contracts est reconstruite
sur Windows/Linux dans ses arbres existants. Les **22 contrats ciblés par OS**
passent, soit **44 exécutions natives** : les cinq nouvelles catégories repair-layers
et les dix-sept régressions principales du propriétaire de profil. Le scope a été
écrit dans tools/test/DEVELOPMENT.md avant validation ; aucun autre binaire de tests
ni campagne générale n'est construit/exécuté.

~~~text
^rgn[.]navigation-profile-(repair-layers-.*|fluent-(composition|lifetime|permissions|resources|consumers)|composition|ownership|permissions|resources|request-(resolution|permissions|lifetime|resources)|storage-(sharing|builder|projection|resources))$
~~~

Les cinq catégories nouvelles qualifient :

- values : priorité commun/profil/requête, conservation du choix hérité malgré
  une nouvelle révision de publication, provenance externe distincte de la
  dérivation interne, recherche statique conservée, ressources zéro littérales.
- contracts : commun invalide même surchargé, révision sélectionnée invalide,
  refus sans permission et refus de requête sans modifier le profil source.
  Un agrégat manuel sans provenance ne reçoit pas une origine inventée.
- resources : compte agrégé de 23 caractères de clé, setup/travail/bytes exacts
  puis un de moins, et cap de résolution du commun surchargé. Aucun quota ajouté.
- lifetime : longues clés possédées après modification et destruction des DTO,
  du builder et du résultat original ; copies/moves du profil.
- consumers : les trois couches choisissent trois factories distinctes qui
  invoquent réellement LPA*/D* Lite/D* sur le provider Ground et le validateur
  physique existants, jusqu'au chemin de mouvement préparé. Pas de calcul natif
  recopié, de fallback ou de clé stockée mais inutilisée.

clang-format **22.1.8** write/check passe sur 506 fichiers RGN. Naming ciblé :
quatre unités, **cinq fichiers C++, zéro diagnostic et zéro fichier non parsé** ;
501 fichiers restent hors qualification. L'édition utilisateur de steering est
préservée. Aucun nouvel arbre SDK, rapport/profil implicite ou dépendance distante.

Ce lot modifie des valeurs/builder C++ : les dépendants C++ doivent être
recompilés contre ce socle. Aucun record C ABI 11 n'est modifié et aucune nouvelle
façade C/Java n'est qualifiée ici. Les parcours de commandes/reçus C par couche
Ground/Volume/mixte restent requis ; les preuves C antérieures ne les remplacent
pas. Aucun nouveau résultat de production/échelle ou performance n'est déduit.
Le backlog reste **17/22** et P40/T172 restent ouverts.
[Contrat](kernel.md#native-repair-layers),
[décision et trois sources](architecture.md#native-repair-layers).

<a id="repair-layer-transport"></a>
## Réparation par couche C qualifiée — T172 P40b.2b.2

Le 11 novembre 2026, Windows et Linux passent chacun **38 contrats natifs et
12 invocations JVM**, soit **100 exécutions ciblées** sur les sources finalisées.
Les cinq cibles ciblées sont reconstruites contre le nouveau kernel ; le contrôle
final de dépendances ne trouve plus d'objet à construire dans les deux arbres.
Aucune copie SDK ni campagne globale n'est produite.

~~~text
rgn_java_repair_layers_contract
rgn_java_navigation_context_contract
rgn_java_source_composition_contract
rgn_java_section_request_contract
rgn_java_incremental_registry_contract

^rgn[.]java-(repair-layers-.*|context-(repair-layers|incremental-.*|registry-.*|values|ownership|journeys|resources|epochs)|composition-(repair-layers|incremental-.*|journeys|ownership|repair|registry)|incremental-registry-.*|section-request-.*)$
~~~

Les cinq nouvelles catégories du contrat vérifient :

- composition : commun/profil/héritage/requête, choix statique simultané distinct,
  origines natives et révisions de déclaration. Le chemin sans composition
  utilise aussi le builder natif ; le binding ne choisit pas le gagnant.
- contracts : bit Incremental vérifié avant lecture d'une adresse de clé
  volontairement invalide, STRATEGY seul insuffisant, doublon legacy rejeté avant
  décodage, révision ancienne refusée, commun nouveau avec profil historique admis.
- resources : plafond agrégé de 23 octets, caps setup/résolution, travail exact
  original puis un de moins en assemblage et requête. Aucune publication sur refus.
- ownership : longues clés possédées après mutation/destruction des DTO,
  inspection confinée, résultat dérivé survivant au parent.
- publication : commun invalide même surchargé, réparation absente explicitement
  Unsupported avec output vidé, impossibilité d'en créer une par requête.

Les deux contrats de parcours réutilisent les drivers Ground/Volume/mixte et
les trois clés test.common/test.profile/test.request, chacune déléguant réellement
à LPA*/D* Lite/D*. Pour chacun des rôles, ils exercent préparation, commandes,
reçus et arrivées, révisions périmées et refus sur collision sans admission ni
commande. Le parcours mixte de réparation produit un nouveau chemin sous reçu
inconnu, refuse de remplacer l'autorité engagée, puis règle le reçu et l'arrêt.
Les compteurs confirment l'appel des trois factories, leur mutation et le
retirement de tous les états ; aucun calcul de recherche n'est recopié en test.

Les 31 régressions natives directes couvrent capture, registre incrémental,
clés statiques et requêtes de sections historiques. Les douze invocations JVM
utilisent cinq SearchLayerContract, cinq NavigationContextContract initiaux et
SourceCompositionContract journeys/ownership, avec les classes existantes sur
la nouvelle bibliothèque. Elles qualifient les anciennes ABI et consommateurs,
pas de nouveaux stubs incrémentaux. Le scope précède les tests dans
tools/test/DEVELOPMENT.md. Windows CTest part d'un PATH système seul.

clang-format **22.1.8** write/check passe sur 507 fichiers RGN. L'audit naming
ciblé couvre six unités, **huit fichiers C/C++, zéro diagnostic et zéro fichier
non parsé** ; 499 fichiers restent hors qualification. L'édition utilisateur de
steering est conservée. Aucun profil/cache runtime ou dépendance distante ajouté.

P40b est qualifié dans ses lots C : sessions directes, factories/délégation,
capture et choix par couche. Les nouveaux stubs FFM et la façade Java complète
restent requis dans P40/T172 ; aucune qualification globale du SDK, de l'échelle
multi-agent ou du RSS n'en est déduite. Le backlog reste **17/22**.
[Contrat](kernel.md#repair-layer-transport),
[décisions et trois sources](architecture.md#repair-layer-transport).

<a id="incremental-search-ffm"></a>
## Protocole incrémental FFM qualifié — T172 P40c.1

Le 11 novembre 2026, generateFfm puis compileJava/compileBindingContractJava
passent hors ligne sur Windows et Linux, avec les outils locaux existants.
Les fichiers d'arguments mesurent respectivement 60 981 / 60 950 octets sous
le cap inchangé de 65 536. Après génération, la compilation ciblée peut exclure
generateFfm ; aucune source native n'a changé ni nécessité de rebuild C++.

Chaque OS passe onze invocations JVM, soit **22 exécutions ciblées** : cinq
IncrementalFfmContract, cinq SearchFfmContract et NativeAbiContract. Ce dernier
vérifie les anciens layouts natifs/FFM et le refus d'une bibliothèque à ABI
incompatible avant navigation. Les nouvelles structures sont utilisées via
leurs accessors générés et vrais appels ; aucun nouveau probe exhaustif de leurs
offsets n'est déduit de ce contrôle historique.

~~~text
:rgn-java-bindings:generateFfm
:rgn-java-bindings:compileJava :rgn-java-bindings:compileBindingContractJava
java --enable-native-access=ALL-UNNAMED -cp <main;bindingContract> \
  rgn.IncrementalFfmContract <bibliothèque native> <catégorie>
~~~

Catégories :

- search : trois backends intégrés puis trois factories déléguées réelles,
  route de coût 1 puis 4 après suppression d'arc, batch trié/dédupliqué détruit
  avant fin de réparation, copie avec action uint64, reanchor et refresh.
- contracts : clé absente sans fallback, exception hôte, données manquantes,
  présence malformée, batch invalide et symboles/descripteurs capture/couches
  appelés avec Invalid. Ces derniers ne qualifient aucun parcours physique.
- resources : grant original exact puis un de moins, intégré et délégué,
  épuisements hôtes work/scratch ignorés mais latched, cap d'enfants nul.
- ownership : fermeture du registre refusée pendant session, thread étranger,
  trois vues expirées, création partielle retirée une fois, annulation,
  contradiction après adoption enfant et changement de métadonnées périmées.
- publication : capacité/staging insuffisants, chemin custom invalide et release
  interdite depuis copy gardent chaque octet appelant intact ; erreur de
  retirement contenue, mémorisée et comptée une fois.

Le premier essai du nouveau test attendait Ready pour un reanchor LPA* ; le
contrat C renvoie explicitement Unsupported/RequiresRestart. L'attente a été
corrigée selon le code natif, sans modification du solveur ni élargissement des
grants. Les tests passent ensuite avec ce refus obligatoire.

Scopes inscrits avant exécution dans tools/test/DEVELOPMENT.md. Le build Gradle
possède les cinq entrées testIncrementalFfm*Java et leur inscription à check ;
ce lot lance les mains directement sur les classes/bibliothèques existantes.
Pas de campagne globale, package copié, profil ou écriture runtime implicite.
Le C++ étant inchangé, aucun format/naming ou résultat natif nouveau n'est
annoncé. L'édition utilisateur de steering est préservée.

La façade Java publique graphe/batch/session/factory, sa capture et les choix
par couche restent à raccorder ; P40c/T172 et backlog **17/22** restent ouverts.
[Contrat](kernel.md#incremental-search-ffm),
[décisions et sources](architecture.md#incremental-search-ffm).

<a id="public-incremental-query"></a>
## Façade incrémentale directe qualifiée — T172 P40c.2

Le 11 novembre 2026, compilation Java main/bindingContract réussie hors ligne
sur Windows et Linux avec JDK 25 et sorties FFM existantes. Les trois dernières
unités modifiées sont également recompilées directement par javac avant les
mains finaux. Aucun changement/rebuild C++, format/naming natif, copie SDK ou
campagne globale. Le scope précède les tests dans tools/test/DEVELOPMENT.md.

Chaque OS passe **20 invocations JVM**, soit **40 exécutions ciblées** :
IncrementalQueryContract, IncrementalFfmContract, SearchQueryContract et
SearchFfmContract, chacun dans ses cinq catégories. Les quinze régressions
par OS couvrent le protocole brut et la source statique après mutualisation
metadata/confinement/diagnostic ; elles ne qualifient pas tout le produit.

Les nouvelles catégories vérifient :

- search : vrais LPA*/D* Lite/D*, route avec arc nul puis suppression d'arc,
  coût 1 puis 4, batch dédupliqué survivant à l'entrée modifiée et fermé avant
  fin de réparation ; ancien graphe muté après remplacement, path uint64 et
  liste immutable, moving-start natif/refus LPA*, refresh, batch partagé par
  deux sessions isolées.
- contracts : clé absente sans fallback, batch invalide/empty valide, exception
  hôte/données manquantes/métadonnées fautives, révision request ancienne refusée
  sans changer grant/publication, candidat fautif ne remplaçant pas le courant.
- resources : grant initial exact puis un de moins, refus work/scratch/visited
  callback bytes délibérément ignorés mais latched, cap wire à zéro, input count/
  bytes, batch retained/wire/work sans handle publié sur refus.
- ownership : read réentrant refusé dans un vrai callback, contexte/sink/scratch
  expirés, thread étranger pour session/batch, close du batch emprunté tenté
  réellement pendant update, candidate stubs retenus, annulation, close répété,
  accès après close et cause hôte consultable après destruction.
- publication : caps path/staging rendent une liste vide avec capacité requise,
  cap Java préflight sans travail natif, aucune publication avant fin, refresh
  à grant nul refusé sans retirer l'ancien résultat, update accepté avec grant
  mesuré moins un puis WorkLimit sans ancien chemin republié.

Le premier essai attendait à tort l'adoption d'un refresh à grant nul. Le natif
refuse avant adoption et garde l'ancien épisode. Le test exige maintenant ce
refus et vérifie séparément un grant de réparation accepté mais insuffisant,
mesuré sur un parcours réel. Aucun grant caché, solveur modifié ou validation
affaiblie pour faire passer le test.

Les cinq tâches testIncrementalQuery{Search,Contracts,Resources,Ownership,Publication}Java
sont enregistrées dans check. Les qualifications de ce lot emploient directement
les mains sur les bibliothèques existantes afin d'éviter leurs dépendances de
build natif sans changement C++. Les stubs incertains sont conservés par le code
sur exception après entrée ; ce chemin exceptionnel de VM/downcall n'est pas
injecté artificiellement par ces tests et ne constitue pas une preuve d'injection
de panne complète. Les refus/adoptions natives normaux sont exercés réellement.

Le registre/factories custom, sa capture et les couches de réparation Java
restent ouverts. Backlog **17/22**, P40c/T172 toujours actifs. L'édition utilisateur
de steering reste intacte. [Contrat](kernel.md#public-incremental-query),
[décisions et sources](architecture.md#public-incremental-query).

<a id="incremental-consumer-workspace"></a>
## Workspace consumer natif qualifié — T172 P40c.3

Le 11 novembre, les deux cibles rgn_java_incremental_registry_contract et
rgn_java_incremental_query_contract sont reconstruites dans les arbres existants
Windows/Linux. Le filtre ^rgn[.]java-incremental-(registry|query)- passe les dix
contrats par OS, soit **20 exécutions natives ciblées**. Le consumer de la fixture
inspectGraph alloue/lit le workspace par son vrai token emprunté. La nouvelle
source Java avait révélé ce manque ; aucun test ni capacité annoncé n'est réduit
pour le contourner. Aucun nouveau package/campagne ou dépendance distante.

clang-format 22.1.8 write/check passe sur 507 fichiers RGN ; un fichier est
reformaté puis le contrôle est propre. L'audit naming ciblé sur les deux unités
modifiées donne zéro diagnostic et zéro fichier non parsé ; 505 fichiers restent
hors qualification naming de ce lot. Les nouveaux callbacks Java et leur
couverture complète sont documentés avec la façade de registre séparément.
Le backlog reste **17/22** ; aucun résultat d'échelle/performance ou qualification
physique nouvelle n'est déduit. [Contrat](kernel.md#incremental-consumer-workspace),
[décision et trois sources](architecture.md#incremental-consumer-workspace).

<a id="incremental-cancel-publication"></a>
## Annulation native qualifiée — T172 P40c.3

Le 11 novembre, les cinq incremental-registry-* et cinq incremental-query-*
passent sur Windows et Linux après reconstruction ciblée des deux cibles
existantes : **20 exécutions natives**. Le contrat ownership couvre pending,
Found, NoPath et callback cancel défaillant ; chaque cas vérifie publication
retirée, grant inchangé, callback non répété, sortie copy intacte/Absent et refus
terminal de refresh. Le statut d'entrée de cancel reste Ready même si son
snapshot est CallbackFailure ; le nouveau test distingue ces deux informations.

clang-format 22.1.8 write/check : 507 fichiers, un reformaté puis zéro restant.
L'audit naming des deux unités modifiées donne zéro diagnostic et zéro fichier
non parsé ; 505 fichiers restent hors qualification. Aucun nouveau package,
quota implicite, campagne globale ou ABI modifiée. La façade Java et ses
régressions sont documentées avec son propre lot. Backlog **17/22** inchangé.
[Contrat](kernel.md#incremental-cancel-publication),
[choix et trois sources](architecture.md#incremental-cancel-publication).

<a id="public-incremental-registry"></a>
## Registre incrémental Java direct qualifié — T172 P40c.3

Le 11 novembre 2026, compilation Java main/bindingContract réussie hors ligne sur
Windows et Linux avec JDK 25 et les stubs FFM existants. Les dernières unités de
test et le seul nettoyage d'import sont aussi recompilés directement par javac.
Les deux corrections C++ nécessaires sont qualifiées dans leurs sections
[workspace](#incremental-consumer-workspace) et [cancel](#incremental-cancel-publication).
Les arbres/outils et bibliothèques existants sont réutilisés, sans nouveau SDK,
package, dépendance distante, campagne globale ni sortie runtime implicite.

Chaque OS passe **35 invocations JVM** et les **10 contrats natifs** du scope,
soit **90 exécutions ciblées** sur les corrections finalisées. Les JVM couvrent
cinq IncrementalRegistryContract, puis cinq de chaque IncrementalQueryContract,
IncrementalFfmContract, SearchRegistryContract, SearchDelegationContract,
SearchContextContract et SearchQueryContract. Le partage des owners/stubs/slots
justifie les régressions statiques et capturées ; elles ne prouvent pas une
nouvelle capture incrémentale Java. Scope inscrit avant tests dans
tools/test/DEVELOPMENT.md.

Les nouvelles catégories publiques vérifient :

- composition : trois factories déléguant aux vrais LPA*/D* Lite/D*, route puis
  réparation après suppression d'arc, batch fermé avant fin de recherche, copie,
  reanchor/refus LPA*, refresh, factories imbriquées, cancel/release explicite
  d'un enfant puis création d'un nouveau sous le même plafond de créations.
- contracts : aucune clé absente/dupliquée remplacée silencieusement, capacités
  vérifiées avant mutate, état partiel dont report lève retiré une fois, parent
  suspendu pendant consumer malgré tentative ignorée, compteurs propres excédant
  le slice refusés.
- resources : cap de définitions, slot Java d'un second query refusé sans retirer
  son pair vivant, caps de bytes callback et d'enfants, vrai grant original
  parent/enfant exact puis un de moins. Aucun grant indépendant ou retry.
- ownership : close du registre retenu refusé, callbacks toujours utilisables,
  contexte/consumer/scratch expirés, workspace vivant jusqu'au retirement, thread
  étranger et alias d'un autre parent refusés sans corrompre son pair, cancel
  après Found et pending, callback appelé une fois, diagnostics par session isolés.
- publication : chemin custom malformé et release interdite depuis copy rendent
  une liste vide ; adoption enfant puis refus parent produit l'épisode 2 terminal
  sans ancienne route ni retry ; erreur de retirement contenue/comptée une fois
  côté Java et natif, consultable après fermeture du query.

Le premier parcours Java a révélé le workspace manquant dans le consumer natif ;
la ressource est transmise, sans réduire le contrat testé. L'attente de cancel
après Found a ensuite révélé une vraie divergence avec les solveurs intégrés :
le correctif natif retire cette publication et le test Java après Found est
conservé en plus de pending. Les tests C distinguent l'ack Ready de cancel et
l'erreur éventuelle de son snapshot, sans masquer la phase CallbackFailure.

Le formatter épinglé et naming des deux C++ modifiés sont propres (zéro fichier
non parsé ; 505 hors scope naming). La revue de qualifications Java couvre 15
fichiers nouveaux/modifiés, hors imports et littéraux : zéro nom de type qualifié
dans le code. Ce contrôle textuel ne remplace pas la revue sémantique. Les
anciennes classes imbriquées déplacées ne subsistent pas dans les sorties
Windows/Linux. Les cinq tâches testIncrementalRegistry*Java rejoignent check ;
la qualification utilise les mains directement sur la bibliothèque construite.

Aucune qualification physique nouvelle ou borne heap/RSS n'est déduite. Capture
incrémentale, clés par couche et parcours Ground/Volume/mixte Java restent ouverts.
P40c/T172 et backlog **17/22** restent actifs ; steering utilisateur est préservé.
[Contrat](kernel.md#public-incremental-registry),
[choix et trois sources](architecture.md#public-incremental-registry).

<a id="captured-java-incremental-registry"></a>
## Capture incrémentale Java qualifiée — T172 P40c.4

Le 11 novembre 2026, compilation Java main/bindingContract réussie hors ligne
Windows/Linux avec JDK 25, FFM et bibliothèques existants. Les deux dernières
unités de diagnostic et le test final sont aussi recompilés directement par
javac. Aucun changement/rebuild C++, génération de layout, package/SDK copié,
campagne globale ou sortie runtime implicite. Scope inscrit avant tests dans
tools/test/DEVELOPMENT.md.

Chaque OS passe **23 invocations JVM**, soit **46 exécutions ciblées** : cinq
IncrementalContextContract, cinq IncrementalRegistryContract, cinq
SearchContextContract, cinq NavigationContextContract initiaux et trois
SourceCompositionContract (journeys/ownership/repair). Les contrats partagent
leurs fixtures physiques et le driver de commandes, sans recopier les solveurs.
Les cinq tâches testIncrementalContext*Java sont enregistrées dans check.

Les nouvelles catégories vérifient :

- journeys : chacun des vrais LPA*/D* Lite/D* via factory incrémentale Java, sur
  Ground, Volume et mixte. Un registre statique distinct calcule aussi les plans
  via délégation A*. Préparation, admission, commandes/reçus et arrivée pour les
  plans et sessions ; mutation sous autorité engagée avec reçu inconnu, refus
  d'une seconde admission, règlement du reçu puis arrêt de l'autorité initiale.
  Le mixte change réellement de transfert/route ; Ground/Volume renouvellent un
  snapshot aux mêmes règles physiques, avec IDs qualifiés copiés du chemin.
- contracts : clé repair absente sans fallback, causes originales de create et
  advance conservées par session, pair propre non contaminé, erreur terminale
  répétée sans relance de factory, slots retirés après échec d'ouverture.
- resources : second état refusé sous cap d'un slot sans évincer le premier,
  grant de préparation mesuré puis exact et un de moins, pour les trois domaines ;
  cap wire nul avant publication du record/setup, emprunts libérés après échec.
- ownership : racine de réparation retenue après abandon de la référence locale,
  close refusé pendant capture, thread étranger et reentrée refusés pour les deux
  rôles, request/contexte non fermables avec descendants. Close d'état garde les
  deux racines empruntées. Une capture dans un callback direct occupe seulement
  la seconde racine : son refus libère réellement la première et conserve la
  cause originale de la requête active.
- publication : collision du monde courant refuse avant publication/admission
  malgré un snapshot libre, phases absentes et aucune commande/owner utilisable ;
  refus d'ouverture également admis comme tel. Erreur de retirement contenue,
  comptée une fois Java/natif et sans contamination d'une nouvelle session.

Le premier essai supposait une plage dense d'IDs Ground : le contrat optionnel
ne la fournit pas. Le test utilise maintenant la copie révisée du chemin pour
la notification conservative du snapshot inchangé ; aucun ID de graphe n'est
fabriqué et aucun test de remesh n'est annoncé. Les helpers exposent les refus
natifs au lieu de convertir un échec de ressources en assertion de réussite.
La collision est acceptée seulement comme Refused/NoPath/Collision ; une requête
sans autorité peut refuser propose par ExecutionException INVALID. Aucun refus
n'est transformé en succès ni aucun quota/algorithme ajusté pour les fixtures.

Les régressions qualifient les anciens callers intégrés/statiques, les scopes
et la composition réparable existante. Le contrôle textuel des neuf Java
nouveaux/modifiés ne trouve ni nom de type qualifié hors imports/littéraux ni
import inutilisé ; il ne remplace pas la revue sémantique. Elles ne constituent pas une campagne
complète de navigation. Aucun nouveau résultat de performance/échelle/RSS n'est
déduit. L'édition utilisateur de steering reste préservée. Les couches common/
profile/request de réparation et leur provenance Java restent à raccorder ;
P40c/T172 et backlog **17/22** restent ouverts.
[Contrat](kernel.md#captured-java-incremental-registry),
[décisions et trois sources](architecture.md#captured-java-incremental-registry).


<a id="java-repair-layers"></a>
## Qualification des couches incrémentales Java — T172 P40c.5

Le 11 novembre : **56 invocations JVM réussies, 28 par OS** Windows/Linux x64,
JDK 25.0.3 existants, FFM ABI 11 et bibliothèques natives existantes. main et
bindingContract compilent via Gradle hors ligne ; après correction/format du
nouveau contrat, javac recompile uniquement les deux nouvelles unités dans les
mêmes destinations. Aucun source C++ changé, rebuild natif, téléchargement,
copie SDK ou campagne globale. Scope fixé dans tools/test/DEVELOPMENT.md.

- Cinq RepairLayerContract : composition, contracts, resources, ownership,
  publication. Priorité/provenance natives, commun invalide même surchargé,
  formes historiques, clé statique distincte, zéros explicites, permissions
  avant encodage (vide, UTF-16 invalide, clé trop longue), absence UNSUPPORTED,
  conflits atomiques, héritage, quotas exacts wire/key/work/report et un de moins,
  staging agrégé des deux clés, valeur possédée et confinement.
- Cinq IncrementalContextContract, cinq SearchLayerContract et cinq
  ProfileCommonContract ; mains SectionRequestContract et ProfileCompositionContract.
- Six SourceCompositionContract : gravity, gravityRefusals, hostJourney,
  hostRefusals, domains, chain. L'assemblage unifié remplace leurs branches
  transferts/modèles/domaines/programmes ; elles sont des régressions directes.

publication invoque réellement trois factories distinctes déléguées vers LPA*,
D* Lite et D*, pour chacune des trois couches et chacun des trois domaines.
Les neuf combinaisons préparent, admettent et exécutent jusqu'aux reçus/arrivée,
puis réparent sous autorité engagée. Les factories non sélectionnées restent
inutilisées ; les états créés sont retirés. Ground/Volume conservent les règles
physiques du snapshot et notifient conservativement les IDs copiés ; le mixte
exerce un changement réel de route. Aucun ID dense n'est inventé en Ground.

Les deux nouvelles unités Java ont été formatées et vérifiées par clang-format
22.1.8 existant, mode Java LLVM, indentation 4/colonne 100, includes/commentaires
préservés. Format/naming C++ sans objet pour ce lot Java. Les grants/ressources
restent explicites ; ces tests ne qualifient pas tout le produit, un remesh sans
mapping, une borne heap/RSS, ni une coordination générale.
[Contrat](kernel.md#java-repair-layers),
[décisions et sources](architecture.md#java-repair-layers),
[audit de P40c](kernel.md#java-incremental-parity-audit).


<a id="smoothing-registry-transport"></a>
## Qualification du registre de smoothing C — T172 P41a

Le 11 novembre : **24 contrôles natifs ciblés réussis, 12 par OS** Windows/Linux
x64, dans les arbres CMake existants. La modification additive de navigation.h
recompile le seul produit rgn-java-bindings et ses quatre exécutables ciblés ;
aucun nouveau build tree, SDK copié ou téléchargement. Pas de qualification
FFM/Java par ces contrôles C/C++.

Cinq smoothing-registry-* :

- composition : plusieurs callbacks réels distincts et builtin natif, ordre et
  doublons conservés, plans statiques et sessions réparables sous profil à clés ;
- contracts : callback nul, doublons et remplacement d'un builtin refusés,
  clé inconnue sans remapping, épisode incorrect, erreur de callback, surconsommation
  et séquence périmée sans publication ; nouvelle tentative explicite ;
- resources : caps exacts de nombre/clé/bytes logiques/work, un de moins pour
  chaque borne, grant opérationnel partagé exact puis un de moins sans adoption ;
- ownership : clé copiée, confinement de thread, refus de mutation/inspection/
  destruction imbriquées, outputs inchangés sur reentrancy et token expiré ;
- publication : shortcut global bloqué par la géométrie, conservation d'une
  séquence valide, destruction du registre puis admission, commandes et reçus
  jusqu'à l'arrivée observée et autorité libérée, en statique et session.

Le banc Volume contient un obstacle 3D et un modèle cubique hôte déclaré. Son
intégrateur avance son état à partir des accélérations begin/end ; il ne fabrique
pas un reçu en copiant position/vitesse de la référence. Les callbacks prennent
les mêmes permissions physiques et crédits que les passes intégrées. Le banc
n'est ni Minecraft ni une preuve pour toutes géométries ou tous modèles.

Sept régressions directes par OS : volume-contract (incluant HOST, commandes et
smoothing autour des réparations), mixed-contract (transferts/jonctions protégées),
puis cinq repair-layers-* (assemblage/provenance). Pas de campagne globale.
Les corrections du banc ont été revalidées dans les seules catégories modifiées.

Format épinglé 22.1.8 appliqué et vérifié. Naming via les bases Linux existantes :
quatre unités C++ modifiées, six fichiers changés couverts avec leurs deux headers,
zéro diagnostic et **aucun fichier changé non parsé** ; 503 autres fichiers hors
scope, aucune prétention d'audit global ou de parsing de branches Windows.
Les deux plateformes compilent et exécutent les contrats ciblés.

Le compteur logicalBytes n'est pas PMR/heap/RSS : voir ses exclusions dans le
header et les [décisions](architecture.md#smoothing-registry-transport). Aucune
amélioration CPU/mémoire chiffrée ou nouvelle qualification multi-agent déduite.
Le registre et les informations complètes de réglages de passe Java restent P41b.
[Contrat](kernel.md#smoothing-registry-transport).


<a id="java-smoothing-registry"></a>
## Qualification de la façade de smoothing Java — T172 P41b

Le 11 novembre : **34 invocations ciblées réussies**, 17 par OS Windows/Linux x64.
FFM et classes main/bindingContract sont générés/compilés hors ligne avec les
JDK/jextract 25 locaux ; aucune dépendance ou distribution téléchargée. Les
bibliothèques et trois exécutables natifs touchés sont reconstruits dans leurs
arbres existants. Pas de copie SDK, nouveau build tree ou campagne globale.

Fichier d'arguments jextract : **61 564 octets Windows**, **61 533 Linux**, cap
inchangé **65 536**. Les huit nouvelles entrées (registre, terminaux, réglages)
et les deux records de registre rejoignent l'unique RgnNative de chaque OS.
Les anciens layouts et ABI 11 sont conservés.

Dix JVM par OS :

- cinq SmoothingRegistryContract : composition, contracts, resources, ownership,
  publication. Vrais callbacks distincts et builtin natif, ordre/doublons,
  paramètres scalaires et gradient/natural exacts, erreur/cause originale,
  surconsommation sans publication, essais explicites, copies exactes puis un de
  moins, setup/wire/work bornés, confinement/reentrancy et tokens expirés ;
- NaturalCubicContract, VolumeContract, SectionRequestContract,
  ProfileCompositionContract et SourceCompositionContract chain. Ils vérifient
  notamment les anciens callbacks, courbes physiques, profils/rapports et reprise.

publication couvre Ground/Volume/mixte, plan statique ET session réparable.
Le registre est fermé après smooth, puis les propositions sont admises et
exécutées jusqu'aux reçus et à l'arrivée avec les intégrateurs existants.
Les gardes d'un autre plan/registre ne peuvent pas réinitialiser les compteurs
ou fermer des stubs encore actifs. Les snapshots copiés sont immuables et
survivent aux tokens/owners. Aucun ordinal dense Ground n'est inventé.

Sept CTests par OS : cinq smoothing-registry-* étendus pour la lecture des
réglages/optionnels/clés et leur expiration, puis volume-contract et mixed-contract.
Le codec déplacé est également exercé par les rapports Java de sections/profils.
La correction du banc de réentrée est recompilée seule avec javac et revalidée
avant la campagne Linux ; les défauts de test ne changent aucune garde native.

Format C++ 22.1.8 appliqué/vérifié ; naming de quatre unités et de leurs deux
headers via les bases Linux existantes : zéro diagnostic, **six fichiers modifiés
couverts, aucun non parsé**, 503 autres fichiers hors scope. Les nouvelles unités
Java et méthodes touchées sont formatées en mode Java LLVM 4/100 ; aucune source
générée, reprise ou intégration n'est formatée. Aucun profil global ni gain CPU/
mémoire annoncé pour ce lot de transport. Les caps logiques excluent metadata
VM/FFM/allocateur et payloads hôtes ; aucune borne heap/RSS ne s'en déduit.
[Contrat et audit](kernel.md#java-smoothing-registry),
[décisions et sources](architecture.md#java-smoothing-registry).


<a id="movement-catalogue-transport"></a>
## Qualification du catalogue possédé C — T172 P42a

Le 11 novembre : **40 contrôles ciblés réussis, 20 par OS** Windows/Linux x64.
DLL/SO et six exécutables reconstruits dans les arbres CMake existants ; aucun
nouveau build tree, SDK copié, téléchargement ou génération FFM/Java.

Cinq movement-catalogue-* :

- composition : durées copiées, ajouts et remplacement versionnés, identité des
  clés/durées héritées, fermeture de la base, inspection complète avec pose et
  transfert sous gravité ;
- contracts : doublons, clé inconnue, versions incompatibles, durées absentes ou
  NaN, aucune inférence de comportement par nom, provenance catalogue/profil ;
- resources : six caps exacts puis un de moins (entrées/clés/durées/payload/
  conversion/work), refus sans handle ; sélection d'une entrée à deux durées
  sous cap explicite insuffisant puis suffisant ;
- ownership : share, fermeture de la base, mauvais thread, modèle hôte retenu par
  catalogue et libérable après fermeture lorsqu'un profil ne le sélectionne pas ;
- publication : sélection partagée, surcharge atomique objectif puis définition
  physique, sélection vide, inspection racine et profils valides après fermeture
  du catalogue. Le modèle hôte de cette catégorie ownership retourne Unsupported :
  il teste la détention, pas une nouvelle qualification physique hôte.

Quinze régressions directes par OS : cinq repair-layers-*, cinq
smoothing-registry-*, volume-contract, mixed-contract et
composition-{journeys,repair,catalogue}. Le dernier utilise le catalogue possédé
pour les trois mouvements déclarés de la fixture mixte puis ferme son handle
après setup. Il exécute les parcours statiques et réparables existants, admissions,
commandes/reçus et changements observés. Il ne convertit pas les tests négatifs
des anciennes tables d'extensions en une autre représentation.

Commandes CTest, dans les arbres
build/gradle/products/rgn-java-bindings/native/{Windows,Linux} :

```text
ctest --test-dir <arbre> --output-on-failure -R '^rgn\.java-(movement-catalogue-|repair-layers-|smoothing-registry-|volume-contract$|mixed-contract$)'
ctest --test-dir <arbre> --output-on-failure -R '^rgn\.java-composition-(journeys|repair|catalogue)$'
```

Les 17 puis 3 entrées passent sur chaque OS. Les deux défauts initiaux du banc
ont été corrigés sans modifier la physique : TakeoffAndLanding exige un appui
final ; un enfant de requête rapporte le partage hérité, pas l'allocation racine.
InspectMovements permet maintenant cette lecture directe.

clang-format **22.1.8**, 512 sources RGN, aucun écart après application. Naming
scopé via les bases Linux existantes : cinq unités C/C++ et leurs deux headers,
**7 fichiers modifiés couverts, zéro diagnostic, aucun non parsé**, 505 autres
hors scope. Ce n'est pas un parsing des branches Windows ni un audit global.
Le dernier ajout au header ne documente que la durée de vie des vues existantes.

La physique riche est inspectée, sans nouvelle qualification de son exécution
arbitraire. Les plafonds sont par nouvelle version/scratch, pas un plafond agrégé
heap/RSS. Aucun gain CPU/mémoire n'est annoncé. Les stubs et la façade fluide Java
du catalogue restent P42b ; T172 et les cinq obligations globales restent ouverts.
[Contrat](kernel.md#movement-catalogue-transport),
[décisions et sources](architecture.md#movement-catalogue-transport).


<a id="movement-catalogue-ffm"></a>
## Qualification du protocole FFM catalogue — T172 P42b1

Le 11 novembre : **12 contrôles distincts réussis, six par OS** Windows/Linux
x64. Génération jextract 25, compilation main/bindingContract et probe C dans les
arbres existants. Les huit nouvelles fonctions et neuf records sont présents
dans le même RgnNative généré. Fichiers d'arguments : **62 812 octets Windows**,
**62 781 Linux**, cap conservé **65 536**. Aucun téléchargement, copie SDK,
nouveau build tree ou nouvelle campagne physique.

testNativeAbiJava compare taille, alignement et offset représentatif des neuf
nouveaux records et des anciens records déjà couverts, puis refuse une
bibliothèque d'ABI incompatible avant navigation. Les anciens layouts et ABI 11
ne changent pas. Le probe rgn_java_profile_layout est compilé seul pour ce lot.

Cinq testMovementCatalogueFfm{Composition,Contracts,Resources,Ownership,Publication}Java :

- composition : description avec gravité/pose/transfert, arena d'entrée fermée,
  clés/durées réellement partagées, deux durées et handle de base retiré ;
- contracts : définition exclusive absente, doublon atomique et diagnostic natif,
  signatures des entrées profil et outputs nuls refusés ;
- resources : six limites natives exactes puis un de moins, aucun handle publié ;
- ownership : share/inspect/destroy réels, mauvais thread avec sortie nettoyée,
  index absent et survie après fermeture du handle source ;
- publication : consommation du catalogue par l'assemblage natif, surcharge
  objectif typée, catalogue fermé et inspection du profil racine encore valide.

Exécution : JDK 25 local, tâches ci-dessus et testNativeAbiJava, --offline ;
-x :rgn-java-bindings:buildNative après validation des produits concernés,
-x :rgn-java-bindings:generateFfm seulement après génération réussie. Linux
réutilise --project-cache-dir build/gradle/root/cache. Le premier appel Linux au
cache Windows a échoué I/O avant compilation ; il n'a pas été relancé dans ce
cache. Le banc a été ajouté à la liste bindingContract et son setup a reçu le
record options requis. Les deux catégories Windows touchées ont été revalidées ;
ces corrections de banc ne changent ni le kernel ni ses gardes.

Les cinq tâches sont dépendances de check, vérifié par dry-run ; check complet
n'a pas été exécuté. Pinned clang-format 22.1.8 write/check : 512 sources C/C++,
aucun écart. Naming du seul probe C modifié via la base Linux existante : **un
fichier couvert, zéro diagnostic, aucun non parsé**, 511 hors scope. Les deux
contrats Java sont formatés LLVM 4/100, tokens conservés/idempotence vérifiés et
types qualifiés limités aux imports. Steering utilisateur inchangé/hors commit.

La façade publique et les lifetimes de callbacks Java du catalogue restent
P42b2. Aucune qualification d'un nouveau trajet physique, du DSL entier ou d'une
borne heap/RSS ne résulte de ces stubs. Le backlog reste 17/22.
[Contrat](kernel.md#movement-catalogue-ffm),
[décisions/sources](architecture.md#movement-catalogue-ffm).


<a id="java-movement-catalogue"></a>
## Qualification de la façade publique du catalogue — T172 P42b2

Le 11 novembre : **22 entrées ciblées distinctes réussies, onze par OS**
Windows/Linux x64. Compilation Java main/bindingContract contre les produits
natifs et stubs P42a/P42b1 déjà qualifiés, sans modification de leurs inputs.
Pas de génération FFM, rebuild natif, nouveau SDK/build tree ou campagne globale.

Cinq testMovementCatalogue{Composition,Contracts,Resources,Ownership,Publication}Java :

- composition : générations multi-durée, versions/ajouts/remplacements, partage
  natif inspecté, fermeture de la base, snapshot complet de transfert/pose après
  fermeture et sélection vide ; ajout au disponible sans activation d'ancien profil ;
- contracts : doublons, remplacements inconnus, collision de version et catalogue
  périmé, aucun comportement implicite par nom, objectif puis définition de setup
  sous résolveur natif, refus de sélection par requête non autorisée ;
- resources : limites exactes puis un de moins pour entrées/clés/durées/native
  payload/conversion/work/wire, lecture copiée et sélection wire exactes puis
  insuffisantes, cap explicite de durées sélectionnées, aucun résultat partiel ;
- ownership : catalogue/sélection caller fermés avant resolve, abandon/remplacement/
  échec de terminal du builder, modèle hôte protégé puis libéré, profil retenant
  seulement sa sélection, mauvais thread, partage et copie après fermeture/GC ;
- publication : Ground/Volume/mixte × plan statique/session réparable, admissions,
  commandes/reçus et arrivée avec les intégrateurs des fixtures existantes. Un
  transfert hôte mixte exécute réellement predict/sample/bounds après GC et après
  refus de fermeture/partage imbriqués ; les owners restent inspectables ensuite.

Les modèles de lifetime seuls retournent Unsupported et ne prouvent pas une
exécution. Le transfert hôte de publication réutilise le TransferModel réel du
banc SourceComposition ; ses deux déclarations deviennent accessibles au même
package de tests. Aucun nouveau modèle physique ou ID dense Ground n'est inventé.
Le catalogue et la sélection caller sont fermés avant les ouvertures physiques.

Six régressions directes par OS : testMovementRequestJava, testSectionRequestJava,
testProfileRequestJava, testProfileCompositionJava, testVolumeJava et
testSourceCompositionChainJava. Elles exercent les anciennes listes, le lecteur
de patches factorisé et l'assemblage canonique unique, dont réparations et arrêt
observé Volume. Les valeurs du banc de profil restent work=223, nativePeak=6582,
wire=1398 sur les deux OS. Aucune amélioration CPU/heap générale n'en est déduite.

JDK 25 locaux, --offline ; exclusions explicites de buildNative/generateFfm après
qualification des mêmes produits/stubs. Linux utilise le cache WSL existant
--project-cache-dir build/gradle/root/cache. Le premier passage a corrigé un
diagnostic de capacité de clé et l'attente REFUSED du banc de permissions,
sans changer les gardes natives. Les seules catégories touchées ont été rejouées
avant les onze contrôles finaux de chaque OS.

Format clang-format **22.1.8** en mode Java LLVM 4/100, commentaires/littéraux et
ordre d'imports préservés, tokens conservés et idempotence vérifiés sur les
**12 fichiers Java modifiés**, puis compilation du résultat formaté. Un premier
essai a refusé le reflow des commentaires avant d'écrire le fichier concerné ;
le mode final le désactive. Aucun C/C++ modifié : naming et formatter C++ sans
objet pour ce lot. Les cinq nouvelles tâches rejoignent check, vérifié par
dry-run sans exécuter sa campagne entière. L'édition steering est inchangée et
hors commit ; aucun fichier source devenu inutile n'est laissé en parallèle.

P42 qualifie ce catalogue et ses consommateurs C/Java ; il ne ferme ni T172 ni
la parité de toute la surface publique C++. Pas de qualification Studio/Paper,
de nouvelles géométries arbitraires, de coordination générale ou de borne
heap/RSS par ces contrôles. Compteur global maintenu à 17/22.
[Usage](kernel.md#java-movement-catalogue),
[décisions, sources et limitations](architecture.md#java-movement-catalogue).


<a id="generic-destination-table"></a>
## Qualification des tables de destination génériques — T172 P43a

Le 11 novembre : **58 contrôles ciblés distincts réussis, 29 par OS**
Windows/Linux x64 : vingt C/C++, neuf JVM. L'audit a relevé le manque de build
sur RevisableSearchGraph et de compteurs complets, puis raccordé le service C++
existant. Aucun algorithme du kernel n'est modifié ou recopié.

Cinq destination-table-{composition,contracts,resources,ownership,publication} :

- graphe dirigé, actions originales, cycle de coût nul et racine distincte de
  l'absence de couverture, traversal inspecté et refus des opérations physiques ;
- graphe incomplet, arcs invalides, exceptions/métadonnées fautives, table périmée
  et aucune publication partielle ;
- états/frontière/payload/work exacts puis un de moins, budget de lookup séparé ;
- tokens expirés, réentrée avec sorties inchangées, destruction/partage refusés
  pendant callbacks, mauvais thread et propriétaire préservé ;
- source C++ détruite, handle initial fermé, alias et statistiques toujours
  consultables sans rappeler les callbacks.

Quinze régressions natives par OS : cinq incremental-query-* pour l'adaptateur
extrait, cinq search-query-* pour le codec de statistiques commun et cinq
destination-field-* pour les constructeurs physiques, lifetime et quotas.

```text
ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> --output-on-failure -R '^rgn\.java-(destination-table-|destination-field-|incremental-query-|search-query-)'
```

Neuf JVM par OS : cinq testDestinationTable{Composition,Contracts,Resources,
Ownership,Publication}Java, testDestinationFieldJava, testNativeAbiJava,
testIncrementalQueryResourcesJava et testSearchQueryResourcesJava. Les nouvelles
catégories exercent notamment zéro, un ID supérieur à 32 bits, un ID/action
uint64 de bit haut actif, source périmée/incomplète, cause originale, wire/callback
et quotas natifs, référence de callback expirée, refus de peer pendant un build,
alias autonome après fermeture des arenas/handle initial et absence de graphe
appelé après publication. La table abstraite ne prétend pas exécuter un corps.

Le contrat physique T167 reste passant : Ground **39 états/table 1000 octets**,
Volume **6 états/table 208 octets**, partage, callbacks, versions/quotas et
préférences jusqu'à l'admission du corps actuel. Cette qualification conserve
les hypothèses de ses fixtures ; elle ne valide pas de nouvelles géométries,
un nouveau multi-agent ou une admission à partir d'un simple ID de graphe.

Deux fonctions et deux records additifs dans l'unique RgnNative par OS, anciens
layouts/ABI 11 inchangés. Le probe C et NativeAbiContract comparent les nouvelles
tailles/alignements/offsets ainsi que les anciens layouts. Jextract 25 local,
arguments **63 098 octets Windows**, **63 067 Linux**, cap **65 536** conservé.
Générations et compilations hors ligne dans les sorties existantes, aucun SDK
copié ou build tree créé. Le callback C a reçu son type de retour RgnStatus
explicite après le premier diagnostic de compilation ; aucune garde de sécurité
n'a été relâchée pour satisfaire le banc.

Les JVM excluent buildNative après les constructions ciblées terminées et
generateFfm après génération réussie ; Linux réutilise
--project-cache-dir build/gradle/root/cache. Les nouveaux tests font partie de
check ; son graphe de tâches est vérifié sans lancer la campagne générale.

clang-format **22.1.8** write/check, **514 sources C/C++**, aucun écart final.
Naming par les bases Linux existantes : cinq unités et leurs trois headers,
**8 fichiers modifiés couverts, zéro diagnostic, aucun non parsé**, 506 autres
hors scope. Les neuf Java modifiés sont formatés LLVM 4/100, commentaires et
littéraux conservés, garde de tokens/idempotence. Les imports des records communs
ont été migrés ; les anciennes classes imbriquées Memory/ReadLimits/Step/Lookup
ne figurent plus dans les sorties compilées des deux OS. Steering utilisateur
inchangé/hors commit ; aucun nouvel algorithme, profil implicite ou rapport runtime.

Ce lot corrige cette ligne de la matrice U25, sans clore T172 ou le backlog
global **17/22**. Pas de mesure de gain CPU/heap, de lecture concurrente qualifiée,
de campagne Studio/Paper ou de parité exhaustive déduite de ces contrôles.
[Contrat](kernel.md#generic-destination-table),
[décisions et sources](architecture.md#generic-destination-table).

<a id="geometry-source-parity"></a>
## Portée de l'audit géométrie/sources — T172 P43b

Audit de lecture du socle 1acce0559 le 11 novembre : les six headers world,
navigation/navigation.h, context.cpp, source_composition.h et leurs
consommateurs C/Java sont examinés dans la [matrice détaillée](kernel.md#geometry-source-parity).
Pas de nouvelle exécution de tests, ni de qualification produit par cet audit.

Preuves ciblées existantes consultées :

- [Contexte natif capturé](#native-navigation-context) : partage possédé,
  demandes indépendantes, refus d'entrées empruntées et quotas de capture.
- [Composition capturée C/Java](#captured-source-composition-binding) : domaines
  optionnels, ports/transferts, sampling par corps, statique/réparable,
  ressources/frames et lifetime. SourceCompositionContract est le consommateur
  Java ; ce nom désigne les sources générées Ground/Volume, pas toute sous-classe
  C++ de MovementSource.
- [Mondes orientés](#java-oriented-context-worlds) : capacités et propriété de
  live/snapshot dans leurs parcours ciblés ; pas toutes rotations/physiques.

Écart prioritaire constaté : pas de callback physique MovementSource C/Java
pour state/expand/describe/modèle/requête, et pas de terminal de profil sans
sélection résolue compatible avec cette source avancée. Restent manquantes les lectures
avancées GroundMesh/Volume, l'injection/réutilisation entre contextes,
CardinalRotation exacte et le résultat complet de PlanarControls. Les DTO de
base ne prouvent pas l'exposition de leurs opérations natives. Aucune de ces
opérations n'est déclarée implémentée par l'inventaire. Le compteur global
reste 17/22 et T172 demeure ouvert.

<a id="host-physical-source-transport"></a>
## Source physique hôte C — T172 P43b1

Le 11 novembre 2026 : **40 contrôles natifs ciblés passent**, vingt par OS
Windows MinGW x64 / Linux GCC x64. Ce sont des consommateurs C/C++ du transport,
malgré le préfixe historique rgn.java des noms CTest ; aucune nouvelle façade
Java n'est déduite de ces résultats. Les deux arbres natifs existants sont
réutilisés ; pas de nouveau package, rapport/profil ou cache créé à l'exécution.

Nouvelles catégories :

| Catégorie movement-source | Preuve exercée |
| --- | --- |
| composition | A*/Dijkstra statiques et sessions LPA*/D* Lite sur source hôte, IDs non contigus de 64 bits dont zéro et bit haut, actions originales dont zéro, modèles dans le répertoire trié, durée de proposition distincte de la durée de génération catalogue ; admission, commandes, intégration des échantillons et reçus jusqu'à l'arrivée libérée |
| contracts | Callbacks requis manquants, présence/entrants optionnels non inventés, exhaustion absent avec NoPath, modèle hors table, mauvais flag et endpoint canonique, exception d'état/métadonnées, révision zéro, réémission aval refusée et latched ; profils concurrents à sélection explicite ou vide refusés avant callbacks ; domaine et révision de session incompatibles refusés |
| resources | Capture bytes/work exacts puis moins un, limite de copie du descripteur, absence de callbacks à la capture ; crédits/scratch épuisés ignorés par l'hôte toujours refusés ; budget de planning mesuré puis exact et moins un |
| ownership | Descripteurs stack copiés, catalogue/profil originaux fermés avant parcours, contexte retenu par demande, demande retenue par plan, mutation/fermeture refusées, thread et réentrance, sorties intactes au refus, tokens/sinks expirés ; retrait explicite du plan avant destruction des userdata de snapshots |
| publication | Dérive de source pendant recherche refusée ; séquence préparée indépendante de la topologie retirée ; snapshots de planning immuables distincts, blocage puis réouverture sous batches et publication explicite du monde live, puis exécution observée du trajet réparé |

Quinze régressions directes par OS : cinq movement-catalogue, cinq
context-{values,ownership,journeys,resources,epochs}, cinq
composition-{journeys,ownership,resources,frames,repair}. Les terminaux existants
restent sur le résolveur commun ; ils conservent leur sélection et leurs refus.

Construction des seules cibles rgn_java_movement_source_contract,
rgn_java_navigation_context_contract, rgn_java_movement_catalogue_contract et
rgn_java_source_composition_contract, avec --parallel 2. Sélection CTest :

```text
^rgn\.java-(movement-source-(composition|contracts|resources|ownership|publication)|movement-catalogue-(composition|contracts|resources|ownership|publication)|context-(values|ownership|journeys|resources|epochs)|composition-(journeys|ownership|resources|frames|repair))$
```

Style : python tools/format_cpp.py --write puis --check, clang-format 22.1.8,
**516 fichiers, zéro écart**. Nommage sur les bases Linux existantes : trois TUs
et un header modifiés, **4/4 chemins parsés**, zéro diagnostic, unparsed [],
512 chemins hors scope. Ce parse Linux ne prouve pas une analyse des branches
Windows. Les builds et tests eux-mêmes passent sur les deux OS.

Le banc de source fournit trois états et deux transitions avec modèle cubique
et validateur hôte déclaré. Il prouve les frontières et les parcours énumérés,
pas toute géométrie ou physique hôte. Pas de gain CPU/RSS annoncé, de lecture
concurrente, de campagne Studio/Paper ou de parité exhaustive. ABI 11 et anciens
layouts conservés ; stubs/layouts des quatre nouveaux records et façade Java
restent à réaliser. Le point bindings, T172 et compteur **17/22** restent ouverts.
[Contrat](kernel.md#host-physical-source-transport),
[décisions et trois sources](architecture.md#host-physical-source-transport).

<a id="host-physical-source-ffm"></a>
## Source physique : FFM et layouts — T172 P43b2a

Le 11 novembre 2026 : **20 tâches JVM ciblées passent**, dix par OS Windows
MinGW x64 / Linux GCC x64, avec JDK/jextract 25 locaux. Les stubs proviennent du
navigation.h actuel ; quatre nouveaux records, leurs trois callbacks et les
trois exports sont sélectionnés. Fichiers d'arguments : **63 743 octets Windows,
63 712 Linux**, maximum existant **65 536** conservé. Sept classes de types
nouvelles sont présentes dans chaque génération ; aucun stub n'est versionné.

Trois catégories testMovementSourceFfm{Composition,Resources,Ownership}Java :

- Composition : capture de source et profil sans sélection par les exports,
  callbacks state/expand/describe et Emit, IDs/actions conservant le bit haut,
  état/corps/requête et modèle dans le répertoire trié, préparation physique,
  durée de proposition distincte du catalogue. Fermeture des handles initiaux,
  descripteur remplacé après copie, flags/indices invalides et dérive refusés.
- Ressources : crédits/scratch épuisés ignorés par l'hôte restent refusés,
  cap de descripteur moins un sans publication/callback, exceptions d'état et
  de métadonnées traitées dans l'upcall avec cause Java conservée. La révision
  sans code de transport fournit zéro puis le C refuse INVALID ; le callback
  d'état renvoie CALLBACK_FAILURE. Aucune exception ne traverse l'ABI.
- Propriété : fermeture refusée avec dépendants, callbacks vivants après GC,
  réentrance refusée, thread propriétaire, retrait dans l'ordre puis tokens
  d'émission/crédits expirés. Pas d'appel sur un pointeur opaque déjà libéré.

Sept contrôles existants par OS : testNativeAbiJava (ABI incompatible refusé,
anciens layouts conservés et TOUS offsets des quatre nouveaux records), cinq
testMovementCatalogueFfm{Composition,Contracts,Resources,Ownership,Publication}Java,
et testDestinationTableCompositionJava. Les trois tâches nouvelles sont aussi
raccordées à check ; check entier n'est pas exécuté.

Commandes : :rgn-java-bindings:generateFfm avec -Prgn.jextract pointant au runtime
local de chaque OS ; compilation de la seule cible C rgn_java_profile_layout.
Puis les dix tâches ci-dessus --offline --console=plain, en excluant buildNative
(production C inchangée et DLL/SO de 69873498a qualifiés). Après génération pour
les mêmes inputs, generateFfm peut également être exclu. Cache WSL existant
--project-cache-dir build/gradle/root/cache ; aucun autre arbre/SDK/package créé.

Style : python tools/format_cpp.py --write puis --check, clang-format 22.1.8,
516 fichiers sans écart. Nommage du probe C : **1/1 chemin parsé**, zéro diagnostic,
unparsed [], 515 chemins hors scope, base Linux existante. Deux Java possédés
formatés avec conservation des tokens et idempotence ; générés non formatés.

Limites : consommateur FFM brut, statique sur deux états et un modèle déclaré.
Pas de façade publique source/profil, de session incrémentale JVM de cette source,
de commande/reçu observé dans ce lot, ni de qualification générale de physique.
Les [parcours C](#host-physical-source-transport) restent une preuve distincte.
Pas de gain de performance, lecture concurrente, campagne Studio/Paper ou produit
complet déduit de ces essais ; T172 et compteur global **17/22** restent ouverts.
[Contrat](kernel.md#host-physical-source-ffm),
[décisions et sources](architecture.md#host-physical-source-ffm).

<a id="local-build-retention"></a>
## Rétention des builds locaux — 11 novembre 2026

À la demande de l'utilisateur, retrait des sorties inutilisées sans nouveau
build ni campagne de tests : **26 812 838 441 octets** retirés du contenu de build.
Inventaire logique avant/après : **30 861 882 700 → 4 049 044 259 octets**,
soit **30,9 → 4,0 Go** (28,742 → 3,771 Gio). Les tailles de fichiers ne sont
pas une mesure des blocs NTFS ou une limite automatique du produit.

Retirés : anciennes archives cumulatives de validation d'octobre et leurs
copies compactées, ancien storage-final, anciens arbres Windows/editor et
Linux/editor-headless (CMake racine et moteur retirés), ancien module rgn-java,
ancienne archive rgn-validation-20261003 et **185 exécutables de tests**
Kernel/Studio actuellement hors scope. Ces derniers se relient de nouveau
par cible à partir des objets conservés ; ne pas reconstruire tous les tests
pour une modification de façade Java. L'inventaire temporaire est lui aussi retiré.

Conservés et vérifiés : DLL/SO du binding courant, probes ABI des deux OS,
archives rgn_kernel, objets et bases de compilation Linux utilisés par le
contrôle de nommage, Studio principal Windows/Linux, outils jextract locaux,
générations/classes Java, références et sauvegardes IDE. Les entrées utiles de
profilage/Studio, sources, licences, Git et worktrees sont préservés.

Avant retrait : chemins canoniques vérifiés sous build, absence de worktree/Git
dans les cibles, vérification des quatre liens Linux internes de l'ancien SDK,
absence de processus utilisant les exécutables visés. Suppression via chemins
littéraux PowerShell. Contrôle final de présence des dix artefacts requis et
du steering utilisateur inchangé. Aucun fichier source ou produit SDK n'est
qualifié par ce nettoyage ; les preuves fonctionnelles précédentes restent
celles de leurs lots. La [règle de rétention](developpement.md#stockage-des-validations)
s'applique aux prochains travaux ; les sorties brutes ne deviennent pas des
archives par défaut. Le lot de façade Java et l'objectif complet restent actifs.

### Complément — 12 novembre 2026

À la nouvelle demande de stockage de l'utilisateur : retrait de **56 exécutables
de tests C du binding hors du scope rotations courant**, soit **135 505 411 octets**.
Mesure logique de build avant/après : **4 050 812 293 → 3 915 306 882 octets**
(4,05 → 3,92 Go). Pas de build, téléchargement, nouvelle archive ou campagne.

Contrôles avant suppression : fichiers ordinaires PE/ELF sous les deux répertoires
natifs canoniques du binding, aucun lien, aucun processus de test actif sous
Windows/Linux ; seul le daemon Gradle Linux reste présent. Retrait de fichiers
précis via chemins littéraux PowerShell. Objets, bibliothèques DLL/SO/import/static,
outils, générations, sources et preuves de profilage conservés. Les probes ABI
et exécutables mixtes, parité mixte, composition de sources et régions du scope
restent disponibles ; ils devront être reconstruits pour la nouvelle ABI avant
utilisation. Les tests retirés restent relinkables par cible.

Le contrôle automatique a refusé le retrait additionnel des dossiers package/libs,
au motif qu'ils peuvent contenir des artefacts réutilisables. Ils sont conservés ;
aucun contournement. Les références et sauvegardes restent également conservées.
Vérification après retrait des artefacts requis et de la modification utilisateur
steering.txt inchangée. Ce nettoyage ne qualifie pas les rotations encore en cours.

### Complément — sorties inactives du lot géométrie

Le 12 novembre, nouvelle demande explicite de limiter le stockage des preuves :
**80 fichiers, 275 776 888 octets retirés**. Taille logique de build :
**3 933 051 613 → 3 657 274 725 octets**, soit 3,93 → 3,66 Go.
Cette mesure ne représente pas les blocs NTFS réellement libérés.

Retirés : anciens exécutables de tests/benchs d'octobre, huit exécutables C
mixtes/régionaux/composition désormais hors scope, deux consommateurs SDK de
validation, une archive temporaire du linker abandonnée, deux archives de
profils bruts et les captures PPM temporaires. Les sources, références,
bibliothèques, objets, outils, SDK, générations Java et sauvegardes sont gardés.
Les FlameGraphs SVG et leurs profils agrégés folded restent disponibles ;
les archives perf brutes retirées ne sont plus rejouables depuis le disque local.

Suppression de fichiers précis par chemins littéraux PowerShell, après contrôle
des chemins canoniques sous build, des liens/parents protégés et de l'absence
de processus de test Windows/Linux. Aucun répertoire source ni worktree supprimé.
Après retrait : 14 emplacements nécessaires vérifiés, dont les tests géométrie,
contextes et probes ABI des deux OS ; 61 SVG et 50 profils folded conservés.
La modification utilisateur steering.txt garde son SHA256. Aucun rebuild,
téléchargement ou campagne de tests déclenché pour ce nettoyage. Les cibles
inactives se relient explicitement au prochain besoin, depuis leurs objets.
Le lot géométrie et le backlog restent ouverts ; ce nettoyage ne les qualifie pas.

### Complément — journaux et caches hors scope

À la nouvelle demande du 12 novembre : **2 182 fichiers, 15 880 876 octets**
retirés, ainsi que **127 répertoires devenus vides**. Taille logique de build :
**3 685 093 401 → 3 669 212 525 octets** (3,69 → 3,67 Go).
Il s'agit de 2 169 anciens journaux bruts de validation, neuf caches Python et
quatre exécutables Ground/Recast Windows/Linux dont les contrôles ciblés sont
terminés. Leurs objets restent disponibles pour une liaison explicite ultérieure.

Chemins canoniques et parents vérifiés sous build, sans liens ni fichiers suivis
par Git ; aucun build/test actif lors du retrait. Les sorties nécessaires à
l'import Ground en cours, les probes ABI, bibliothèques, outils et objets sont
conservés. Les **63 SVG et 52 profils folded**, références, sources et sauvegardes
restent présents ; steering.txt garde son SHA256. Aucun rapport supplémentaire,
build ou campagne n'a été créé pour ce nettoyage. Ces retraits ne qualifient pas
la tranche fonctionnelle en cours.

À la demande suivante du 12 novembre, retrait de **1 332 journaux anciens**
supplémentaires hors des arbres actifs et des références : **12 897 492 octets**.
Taille logique de build après retrait : **3 649 536 419 octets** (3,65 Go).
Chemins et parents contrôlés avant suppression ; aucun fichier suivi par Git
visé. Les **115 fichiers SVG/folded**, outils, objets, bibliothèques, caches de
build réutilisés, sauvegardes et SHA256 de steering.txt sont conservés. Aucun
build, test ou nouveau rapport brut créé pour cette opération de stockage.

Dernier contrôle demandé le 12 novembre : **61 fichiers temporaires, 492 437 octets**
retirés et **7 répertoires vides** supprimés. Il reste **3 654 560 016 octets**
dans build (3,65 Go logiques), contre 3 655 052 453 avant cette passe, chemins
longs Windows inclus. Retraits précis : caches Python, anciennes copies de classes
des transactions de compilation Java terminées et rapport temporaire Gradle.
Les caches incrémentaux, objets, bibliothèques et outils réutilisables restent ;
aucun build ni test lancé. Les dix artefacts requis sont présents, les SHA256
des 115 SVG/folded et de steering.txt sont inchangés. Aucun nouvel archivage brut.



<a id="java-source-profile"></a>
## Profil source public Java — T172 P43b2b1

Le terminal source du builder existant compose un profil sans sélection,
sans ajout au C/FFM ni génération d'un autre moteur. SourceProfileContract
réutilise la fixture physique MovementSourceFfmContract et les owners publics
de plan/exécution. Cinq catégories :

- composition simple/composée, A*/Dijkstra, modèle trié et durée explicite,
  IDs zéro/bit haut et action opaque ;
- contrats : anciens terminaux sans mouvements refusés, sélection explicitement
  vide refusée (table et sélection native capturée), permissions de mouvements
  refusées, révision de factory protégée ;
- ressources : mesure réelle work/conversion/wire, mêmes grants exacts puis
  chaque cap moins un, échec atomique et distinction avant/après appel natif ;
- ownership : thread propriétaire, builder consommé, profil/catalogue fermés
  après capture et refus d'assembly réentrante depuis la validation physique ;
- publication : provenance de réparation et requête, préparation statique,
  commandes appliquées par l'hôte, reçus observés et arrivée avec autorité libre.

Windows et Linux : **28 tâches JVM ciblées passent**, 14 par OS (5 nouvelles
catégories et 9 régressions). Runs terminés avec BUILD SUCCESSFUL, 14 s sous
Windows et 4 min 27 s sous Linux, compilations incluses ; ces temps ne sont
pas un benchmark du kernel.
Les neuf régressions directes sont ProfileCompositionJava, ProfileRequestJava,
MovementCatalogue{Composition,Resources,Ownership}Java, les trois MovementSourceFfm
et NativeAbiJava (dont bibliothèque incompatible refusée).

Commande dans l'arbre existant : gradlew :rgn-java-bindings:testSourceProfile{Composition,Contracts,Resources,Ownership,Publication}Java,
puis les neuf régressions ci-dessus, en développant les noms de tâches. Les deux
runs excluent :rgn-java-bindings:buildNative et :rgn-java-bindings:generateFfm ;
aucun input C/FFM n'est modifié. JDK 25 locaux, offline ; sous WSL ajouter
--project-cache-dir build/gradle/root/cache. Aucun package, copie SDK ou rapport
brut ajouté ; les anciens exécutables Kernel/Studio retirés ne sont pas recréés.
Six Java possédés formatés avec 22.1.8, idempotents et tokens conservés.

Ce lot ne qualifie pas NavigationContext.source public, les callbacks de sa
façade, ni l'exécution réparable via cette façade. Il garde les contrôles natifs
existants et ne relance pas Studio/Paper ou une campagne globale. Le plan demeure propriétaire
de son autorité ; le consommateur ne lui invente pas un second cycle de fermeture.
La requête réparable fournit ses deux révisions requises, sans relâcher le résolveur.
[Contrat](kernel.md#java-source-profile),
[décisions et sources](architecture.md#java-source-profile).


<a id="host-physical-source-java"></a>
## Façade publique de source physique Java — T172 P43b2b2

MovementSource et NavigationContext.source consomment les exports et propriétaires
existants, ABI 11 inchangée. Aucun input C/FFM ni algorithme C++ n'est modifié.
Le scope est fixé dans tools/test/DEVELOPMENT.md avant tests. Cinq catégories :

- Composition : A*/Dijkstra, source minimale statique, catalogue/profil originaux
  fermés après capture, modèles triés et durée proposée hors presets, registres
  statique/réparation capturés, préparation et effets/reçus observés.
- Contrats : état/modèle/action invalides ou absents, physique bloquée, exhaustion
  finie/incomplète, dérive de source, capabilities incrémentales manquantes,
  profil concurrent refusé avant callbacks, sink réentrant refusé et latch,
  exceptions de calcul et révision, diagnostic persistant/isolé entre demandes.
- Ressources : capture work/payload/input/wire exacts puis moins un ; staging de
  callback exact puis moins un ; refus work/scratch/staging ignorés restant
  effectifs ; travail de planning mesuré exact puis moins un. Complément final :
  frontière du scratch natif de séquence, calibration uniquement au test.
- Ownership : thread, close de contexte/demande/modèle refusé conservant les
  ressources, racine de topologie retenue après GC, stubs encore fonctionnels,
  token/sink/vues scratch expirés, arrivée observée et autorité libérée.
- Publication : séquence préparée indépendante de la topologie ultérieure,
  LPA*/D* Lite réparant le même passage bloqué puis rouvert, IDs zéro/bit haut et
  action opaque copiés, snapshot et live séparés, publication et admission
  explicites, puis commandes/reçus observés jusqu'à l'arrivée.

Les 26 tâches JVM ciblées passent sous Windows et Linux, soit **52 validations** :
5 nouvelles catégories et 21 régressions directes par OS. Runs terminés avec
BUILD SUCCESSFUL, Windows 18 s / Linux 4 min 17 s, compilation incluse ; ces durées
ne mesurent pas la vitesse du kernel. Les deux compléments Contracts/Resources
passent aussi sur chaque OS (Windows 14 s, Linux 2 min 56 s, compilation incluse),
sans élargir la campagne. Identité source étrangère : STALE avant callbacks ;
tag Ground : UNSUPPORTED avant callbacks. Scratch natif de séquence minimal
mesuré pour cette trace : **1 208 octets sur chaque OS**, cap exact accepté,
1 207 refusé MEMORY_LIMIT. La calibration inclut les blocs PMR et ne constitue
ni un budget par défaut ni une mesure RSS ; aucun retry n'est ajouté au produit.
Les régressions sont : cinq SourceProfile, trois MovementSourceFfm, NativeAbi
(dont bibliothèque incompatible refusée), NavigationContext{Journeys,Ownership,
Resources}, SourceComposition{Ownership,HostJourney}, MovementCatalogueOwnership,
SearchQuery{Resources,Ownership}, IncrementalQuery{Resources,Ownership},
SearchContextContracts et IncrementalContextPublication.

Commandes : gradlew :rgn-java-bindings:testMovementSource{Composition,Contracts,Resources,Ownership,Publication}Java
puis les noms exacts des régressions du scope, en développant les noms de tâches.
JDK 25 locaux, --offline --console=plain, exclusions explicites
-x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm ; sous WSL,
--project-cache-dir build/gradle/root/cache. Bibliothèques, probes et générations
précédemment qualifiés sont réutilisés ; aucun package, SDK, arbre natif ou
archive brute ajouté. Neuf Java formatés avec 22.1.8 : tokens conservés et
idempotence. Aucun C/C++ changé : nommage/format C++ hors scope.

Le test de deux demandes a reproduit la perte d'une cause après remise à zéro
du sink partagé. La conservation locale du premier diagnostic terminal corrige
ce cas sans conserver l'erreur sur une demande indépendante. Les assertions
natives et les quotas restent inchangés. Pas de campagne Kernel/Studio/Paper.
Le lot ne clôt pas U25 ni le backlog global 17/22 : lectures/injection/partage
GroundMesh/Volume et rotations cardinales restent ouverts ; les
[contrôles planaires complets](#complete-planar-controls) sont raccordés ensuite.
[Contrat](kernel.md#host-physical-source-java),
[décisions et trois sources](architecture.md#host-physical-source-java).


<a id="episode-planning-diagnostics"></a>
## Cause terminale par épisode explicitement commis — T172 P43b2b3

Le contrôle supplémentaire de MovementSourcePublication reproduit deux erreurs
describe successives séparées par une réparation commise et une publication
live explicite : le second advance exposait le premier Throwable. Une première
version du témoin omettait la publication live et rencontrait STALE ; celle-ci
reste obligatoire, aucun contrôle natif n'est affaibli pour provoquer le défaut.
Le témoin correct reproduit la cause périmée, puis passe avec l'adoption du
rapport/diagnostic de la préparation lors du commit natif.

Trois scénarios du témoin : snapshot invalide refusé avant commit avec première
cause conservée ; nouveau défaut après commit avec nouvelle cause ; réparation
saine sans cause périmée, admission puis effets/reçus observés jusqu'à l'arrivée.
Les sources gardent aussi leurs contrôles entre demandes indépendantes.

Windows et Linux : **16 tâches JVM ciblées passent**, huit par OS, BUILD
SUCCESSFUL en 7 s / 3 min 18 s, compilation incluse. Scope : MovementSource{Contracts,Ownership,
Publication}, IncrementalContext{Ownership,Publication}, NavigationContextEpochs,
StopRestartEpochs et SourceCompositionRepair. Pas de campagne générale : ces
consommateurs couvrent les transitions directes du central repairResult.

JDK 25 locaux/offline ; mêmes exclusions buildNative/generateFfm et cache WSL
build/gradle/root/cache que le [lot de façade](#host-physical-source-java).
Quatre Java formatés avec 22.1.8, idempotence/tokens conservés. Aucun input C/FFM,
build natif, package, arbre, SDK ou archive brute nouveau. Le correctif ne
réinitialise pas les grants, ne publie pas le monde et ne relance pas le solveur.
[Décision et trois sources](architecture.md#episode-planning-diagnostics).


<a id="complete-planar-controls"></a>
## Contrôles planaires complets C/Java — T172 P43c, 12 novembre 2026

Trois nouvelles catégories PlanarControls{Frames,Diagnostics,Wire}Java : plusieurs
plans et bases, axes/diagonales/départage axial ; neutral, trois refus natifs et
ordre de validation, seuil de projection public ; tags C nommés, comparaison de
l'ancien export par projection, pointeurs/flags invalides avec sortie nettoyée,
padding inclus. Le probe C compare taille/alignement et les quatre offsets du
nouveau DTO au layout généré ; aucune ligne précédente n'est supprimée.

Les cinq tâches JVM (ces trois catégories, NativeAbiJava et BindingRuntimeJava)
passent sur Windows et Linux avant séparation du codec. CTest
rgn.java-ground-contract passe sur chaque OS avec le consommateur C actif ;
les cinq catégories du client Minecraft --check-client-input passent aussi
sur chaque OS, hors serveur. Après séparation du codec, les cinq tâches JVM et
les cinq catégories client passent de nouveau sur chaque OS (Gradle Windows
14 s, Linux 2 min 46 s, compilation incluse ; pas un benchmark du kernel).
Le total du scope est 22 contrôles distincts, 11 par OS (5 JVM + 1 C + 5 client).
Ce n'est pas une qualification Studio/Paper connecté ou une campagne générale.

Reconstruction explicite dans les deux arbres existants : rgn_java,
rgn_java_profile_layout, rgn_java_contract et rgn_java_abi_mismatch. Le header
commun impose de recompiler le transport ; les anciens exécutables Kernel/Studio
retirés ne sont pas régénérés. La génération utilise les deux jextract 25 locaux,
arguments **64 152/64 121 octets**, sous le cap inchangé **65 536**. Aucun ancien
symbole/type/tag ne disparaît de la whitelist. ABI 11 conservée. Une bibliothèque
incompatible reste rejetée avant navigation.

Gradle : testPlanarControls{Frames,Diagnostics,Wire}Java, testNativeAbiJava,
testBindingRuntimeJava du module rgn-java-bindings, noms développés, avec
-x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm après construction
ciblée/génération. JDK 25 locaux/offline ; WSL garde
--project-cache-dir build/gradle/root/cache. CTest -R '^rgn[.]java-ground-contract$'.
Client : python platform-test/minecraft/run.py --jdk <JDK25-local> --check-client-input.

C++ 22.1.8 write/check : 516 fichiers possédés, zéro à reformater à la fin.
Nommage ciblé par le checker existant : deux TU de la base Linux, trois fichiers
modifiés couverts (navigation.h, planar_controls.cpp, profile_layout.c), aucune
anomalie, unparsed [], 513 fichiers hors scope. Base/inventaire filtrés temporaires,
aucun rapport brut conservé. Quatre Java formatés, tokens conservés et idempotents.
Aucun nouveau package, SDK, arbre de build ou archive. Le compteur global reste
17/22 ; autres écarts U25 conservés.
[Contrat](kernel.md#complete-planar-controls),
[décisions et sources](architecture.md#complete-planar-controls).

<a id="exact-placement-rotations"></a>
## Rotations cardinales exactes C/Java — T172 P43d

Le 12 novembre 2026, **28 contrôles distincts passent**, 14 par OS : quatre
catégories RotationAxes/Values/Wire/PlacementsJava, sept régressions JVM
(NativeAbiJava, BindingRuntimeJava, MixedJava, MixedParityJava,
SourceCompositionFramesJava, SourceCompositionRepairJava, RegionalRouteJava),
et trois contrats C. RegionalRouteJava inclut RegionalRepairContract. Les deux
catégories enrichies Frames/RegionalRoute repassent ensuite sur chaque OS.

- Axes : 216 triples, exactement 24 directs ; réflexions et répétitions refusées.
  Oracle déterminant indépendant au test et images des trois axes vérifiées.
- Valeurs : 24 aller-retours bit à bit sur plusieurs vecteurs finis, dont maximum
  double, subnormaux, minimum normal et zéro signé ; témoin quart de tour explicite.
  Quaternion général et inverse vérifiés, aucun snap ; invalides/non-finis et
  débordement refusés sans valeur partielle.
- Wire : tags nommés, champs inactifs, axes hors ensemble, nulls, direction invalide,
  sortie/flag nettoyés. ABI **12** ; sizeof/alignof et tous les offsets des deux
  nouveaux DTO correspondent au C compilé sur les deux OS. Bibliothèque ABI 11
  volontairement incompatible rejetée avant navigation.
- Placements : séquence mixte préparée, admise puis arrivée observée, positions et
  vitesses world-space contre oracles, composition résolue avec smoothing ; axes
  invalides et bornes négatives/NaN refusés. Les régressions gardent quaternions,
  replanification, reçus et sources composées. Le témoin source 180 degrés conserve
  les deux déclarations quaternion/cardinale. Le corpus régional alterne absence
  de rotation et identité cardinale explicite ; il ne prouve pas à lui seul une
  rotation régionale non triviale.

Arbres natifs existants Windows/Linux, uniquement les cibles :

```text
rgn_java rgn_java_profile_layout rgn_java_abi_mismatch
rgn_java_mixed_contract rgn_java_mixed_parity
rgn_java_source_composition_contract rgn_java_regional_route_contract
```

CTest --output-on-failure -R
`^rgn[.]java-(mixed-contract|composition-frames|regional-route-contract)$`.
JVM : tâches testRotation{Axes,Values,Wire,Placements}Java et les sept tâches de
régression ci-dessus, préfixées :rgn-java-bindings:, -x :rgn-java-bindings:buildNative,
JDK25 locaux/offline. generateFfm tourne avec les jextract25 locaux existants ;
arguments **64653/64622 octets** Windows/Linux sous le cap inchangé 65536.
Le rerun des deux catégories exclut aussi generateFfm, inputs C inchangés.
Linux garde --project-cache-dir build/gradle/root/cache. Aucun ancien type
RgnMixedFrame, MixedRequest.Frame ou RegionalGeometry.Rotation dans les sources
actives, générations ou JAR vérifiés ; références historiques conservées.

Formatter C++ 22.1.8 write/check : 518 fichiers propres. Naming ciblé : sept TU
réelles de la base Linux existante, neuf fichiers C/C++ modifiés couverts,
unparsed [], 509 hors scope et zéro diagnostic. Manifeste filtré temporaire
supprimé ; aucune fausse commande de compilation. Dix-neuf Java formatés avec
tokens conservés/idempotence, puis les deux compléments vérifiés de même.
Pas de nouveau SDK, arbre, package natif, profil ou archive ; objets/bibliothèques
réutilisés et 56 anciens exécutables hors scope retirés dans le nettoyage séparé.

Ce lot ne ferme ni U25 ni l'objectif : compteur **17/22**. Les lectures/injections
GroundMesh/Volume et leur partage entre contextes restent ouverts. Aucune
campagne Paper/Studio/kernel générale, qualification matérielle ou performance
CPU/RSS annoncée. [Contrat](kernel.md#exact-placement-rotations),
[décision et trois sources](architecture.md#exact-placement-rotations).

<a id="jextract-argument-preflight"></a>
## Précontrôle jextract non destructif — T172 P43e

Le 12 novembre, préalable à l'extension des ressources géométriques : le task
supprimait les sources FFM avant de vérifier son quota. Le précontrôle de taille,
du type du fichier d'arguments et de l'encodage natif des chemins précède désormais
ce retrait. Aucun build natif, export, type C ou règle de navigation modifié.

Quatre catégories ciblées sur Windows/Linux, wrapper 9.7.1 et JDK25 locaux :

- `:rgn-java-bindings:testJextractArguments` vérifie via le vrai launcher les
  15 tokens ASCII (simples, vide, espaces, guillemets, backslashes, #, @, contrôles).
  Accent/CJK restent testés : Linux UTF-8 les conserve tous deux ; Windows Cp1252
  conserve l'accent direct et refuse explicitement le CJK avant lancement. NUL,
  surrogate malformé et non-ASCII dans le catalogue sont refusés. Classe de probe
  et arguments temporaires bornés, supprimés dans finally.
- `generateFfm -Prgn.jextractArgumentBytes=1` puis `=58651` refusent sur les deux
  OS, pour la raison de quota attendue. Hashes de contenu, tailles, noms et mtimes
  des **410 fichiers par OS** (409 Java et arguments.txt) identiques avant/après.
  Pas d'archive/copie de ces sorties ; les digests ont été comparés en mémoire.
- `generateFfm` nominal puis `-Prgn.jextractArgumentBytes=58652` réussissent,
  même liste d'inclusions. Arguments **58652 octets** sur chaque OS contre
  **64653/64622** précédemment : 6001/5970 octets retirés du fichier, cap par défaut
  **65536 inchangé**. Les 409 sources générées par OS restent byte-identiques
  à leur génération initiale dans les deux vérifications.
- `testNativeAbiJava` et `testBindingRuntimeJava`, après génération nominale,
  passent sur les deux OS : layouts réels, incompatibilité rejetée avant navigation,
  chargement/statuts/valeurs/lifetimes/contrôles. ABI **12** inchangée ; les sources
  de la dernière génération exacte étant identiques, aucune campagne rejouée.

Empreintes de la liste ordonnée nom relatif/hash SHA256 de chaque source Java :

```text
Windows ccf1a66fe80687f3cdf1d3dce16811f922b0991bb8dc5a793dcb932a0b2687bd
Linux   a05ebc006a1a7eed073abca3fd4daf13bb26c90bc60ca5cca27c4e5126f1c689
```

Commandes JVM avec `-x :rgn-java-bindings:buildNative`, SDK jextract25 local via
`-Prgn.jextract=...`, offline/console plain ; Linux réutilise
`--project-cache-dir build/gradle/root/cache`. Les refus de quota utilisent uniquement
generateFfm, sans effacement de cache ni réinstallation. Sous PowerShell, citer
la propriété entière : `'-Prgn.jextractArgumentBytes=58651'`.

Un Java de test formaté 22.1.8, tokens conservés/idempotence. C++ format/naming
hors scope, aucun input C/C++ changé. Aucun SDK, profil, arbre ou package ajouté.
La limite d'encodage native est une limite de chemins du launcher de génération,
pas une restriction des textes/profils du runtime RGN. Une panne après lancement
de jextract n'est pas rendue transactionnelle par ce correctif. L'exposition et le
partage des géométries restent en cours ; compteur **17/22**, aucune parité globale
déclarée sur ce préalable. [Décision et sources](architecture.md#jextract-argument-preflight).

<a id="geometry-resource-transport"></a>
## Ressources géométriques C — T172 P43e

Le 12 novembre, **16 contrôles distincts passent**, huit par OS : les cinq
catégories C geometry-topology/volume/resources/ownership/consumers, la régression
context-journeys et NativeAbiJava/BindingRuntimeJava. Compléments ciblés :
resources/volume vérifient aussi les quotas, le callback WORK_LIMIT et cellRead
avec référence empruntée au résultat précédent utilisé comme sortie.

- Ground : inspection des paramètres effectifs et de la topologie locale double,
  pages bornées et refus atomique avant copie. Reuse exact avec origine à 1e9,
  données réellement partagées et lecture après fermeture du résident.
- Volume : cinq classifications, fullyKnown distinct de Free, locate/cell/visit/
  classify natifs, IDs qualifiés, stale/outside, quotas build/query/scratch,
  arrêt, dépassement du travail et erreurs du visitor. Aucun classifier retenu
  après construction ; les queries n'en déclenchent pas.
- Ownership : mauvais thread/réentrance, deux contextes retenant le même objet
  natif (weak_ptr), fermeture du handle avant usage, destruction du contexte
  refusée avec une demande vivante, expiration après le dernier consommateur.
- Consommation : deux contextes Ground puis Volume, recherches statiques et
  incrémentales, préparation/admission/commandes/reçus/arrivée observée après
  fermeture du handle. Registre intégré puis factory personnalisée ; mêmes
  samplers physiques et propriétaires existants. Le driver historique à un
  contexte reste qualifié par context-journeys.

Cibles explicites dans les arbres existants Windows/Linux : rgn_java,
rgn_java_geometry_contract, rgn_java_navigation_context_contract,
rgn_java_profile_layout, rgn_java_abi_mismatch. CTest --output-on-failure avec
`^rgn[.]java-(geometry-(topology|volume|resources|ownership|consumers)|context-journeys)$`.
Le complément alias/quotas rejoue seulement geometry-(volume|resources).

ABI **13** : anciens layouts conservés, **18 nouveaux DTO et leurs 119 champs**
sondés (taille, alignement, tous offsets). Probe de 81 lignes, 3067 octets Windows,
sous le plafond 4096 inchangé ; ancienne bibliothèque ABI 12 refusée avant navigation.
15 exports et 37 codes nommés ajoutés à la génération FFM locale. Arguments
**62169 octets par OS**, plafond 65536 inchangé. NativeAbiJava/BindingRuntimeJava
utilisent JDK25 locaux/offline, -x :rgn-java-bindings:buildNative ; après génération,
-x :rgn-java-bindings:generateFfm. Linux réutilise --project-cache-dir
build/gradle/root/cache. Aucun nouveau SDK, arbre, profil ou archive conservé.

C++ 22.1.8 write/check : 524 fichiers possédés propres. Nommage ciblé :
13 fichiers couverts, huit vraies TU, zéro diagnostic, unparsed [], 511 hors scope.
Le manifeste temporaire est supprimé. Un Java formaté, tokens conservés et
idempotence vérifiée. Sources, licences, FlameGraph, foxglove et steering utilisateur
préservés. Le nettoyage séparé retire les exécutables hors scope ; les objets
restent réutilisables. Aucun résultat global CPU/RSS ou produit complet annoncé.

Cette tranche qualifie les ressources intégrées C et contextes simples. Façades
Java de rôle, partage mixte et imports personnalisés restent ouverts ; compteur
**17/22** inchangé. [Contrat](kernel.md#geometry-resource-transport),
[décisions et trois sources](architecture.md#geometry-resource-transport).

<a id="java-geometry-resources"></a>
## Façades Java géométriques — T172 P43e

Le 12 novembre, **20 contrôles distincts passent**, dix par OS : cinq catégories
Geometry{Topology,Volume,Resources,Ownership,Consumers}Java et cinq régressions
directes NavigationContext{Values,Journeys,Ownership}Java et
SourceComposition{Journeys,Repair}Java. Aucun C/ABI/FFM ou algorithme natif modifié.

- Topologie : metadata/settings, indices/voisins, pages locales double bornées,
  fin et offset refusé. buildReusable initial puis buildReusing à origine 1e9,
  topologyReused observé et lecture après fermeture du résident. Le premier
  témoin de test utilisait un mesh ordinaire sans témoin : le backend reconstruisait
  correctement. L'option initiale manquante a été exposée, sans changer ce backend.
- Volume : cinq classifications, fullyKnown distinct de Free, cellules/IDs sous
  révision, stale sans travail/valeur, outside et visite complète. Les callbacks
  reçoivent des valeurs copiées ; aucune nouvelle classification pendant query.
- Ressources : travail/wire exacts et moins un, conversion native, quatre refus
  de build Volume typés, queries sans travail et wire insuffisant. Sur Volume
  Mixed ramifié : scratch nul refuse cell/classify/visit avant valeur/callback.
  CANCELLED, WORK_LIMIT, erreur, surconsommation et exception visitor/classifier
  restent distincts, causes hôtes conservées. Même témoin Ground sur les deux OS :
  work **127965**, wire **496 octets** ; ce ne sont pas des temps CPU ou du RSS.
- Ownership : mauvais thread, close idempotent, accès fermé, close/query pendant
  visitor refusés, fence natif entre ressources pendant un build, état conservé
  après refus. Aucun cleaner/cache global ou arena de callback persistant ajouté.
- Consommateurs : deux contextes Ground puis Volume après fermeture de façade,
  parcours statiques et incrémentaux admis jusqu'aux commandes/reçus/arrivée.
  Registre intégré puis factory Java déléguant au vrai solveur C++, retirement
  complet observé ; sampler par contexte et refus physique NO_PATH conservés.
  Le test de profil composé utilise son terminal existant sans remplacer les grants.

Commande : Gradle :rgn-java-bindings:testGeometry{Topology,Volume,Resources,
Ownership,Consumers}Java (développer les noms), puis les cinq régressions nommées
ci-dessus, -x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm,
--offline --console=plain, JDK25 locaux. Linux conserve --project-cache-dir
build/gradle/root/cache. Après les corrections, seuls Topology/Consumers puis le
complément Resources ont été rejoués Windows ; Linux qualifie le scope complet.

Douze Java formatés avec clang-format 22.1.8, tokens conservés et idempotence.
C++/nommage hors scope de cette tranche Java ; contrôle C précédent conservé.
Pas de nouveau SDK, build natif, génération FFM, campagne Studio/Paper ou archive.
Objets, bibliothèques et outils locaux réutilisés ; steering utilisateur inchangé.
Les sorties temporaires ne sont pas conservées comme nouvelles archives de preuve.

Limites : ressources des backends intégrés, contextes simples, accès owner-thread.
Le partage mixte, import GroundMesh et Volume externe restent ouverts, comme les
autres écarts de parité ; compteur **17/22**, aucun SDK complet déclaré qualifié.
[Contrat](kernel.md#java-geometry-resources),
[décisions et sources](architecture.md#java-geometry-resources).

<a id="shared-composition-geometry"></a>
## Géométries partagées dans les compositions C/Java — T172 P43e

Le 12 novembre, **48 contrôles distincts passent**, 24 par OS : neuf C et quinze
JVM. Les tests consomment la composition/autorité existantes et le driver hôte
de reçus ; aucune reconstruction de trajectoire ou copie d'algorithme en Java.

- Assemblage : quatre combinaisons Construct/Resident indépendantes pour Ground
  et Volume. Un résident conserve sa révision et évite les travaux de build ;
  aucune classification pour Resident. Les branches inactives/non nulles, tags
  inconnus et reserved sont refusés avant callback, jamais ignorés.
- Partage et ownership : deux contextes mixtes, puis contextes simples Ground et
  Volume, consomment les mêmes ressources après fermeture des handles. Mauvais
  thread, capture fermée, contexte avec demande vivante et tentative de fermer
  le mesh pendant le build Volume refusés ; les borrows se libèrent au retour.
- Parcours : deux corps aux politiques distinctes, modes statique et incrémental,
  préparation/admission explicite/commandes/reçus/arrivée. Registre intégré puis
  factory Java déléguant au solveur natif ; tous les états créés sont retirés.
  Les callbacks et profils restent isolés, sans nouvelle classification en query.
- Ressources : grant exact/moins un, wire exact/moins un, input et capture nuls,
  refus sans handle publié ou effet hôte ; owners encore utilisables après refus.
  Le témoin entièrement résident consomme **105 crédits et 1244 bytes wire** sur
  les deux OS ; ces compteurs ne représentent ni le temps CPU ni le RSS.
- Frames : le même Volume résident est placé avec translation indépendante de
  son origine de build et rotation cardinale 180 degrés. Le chemin commence en
  (9,3,-4) et termine en (-3,3,-4), arrivée observée par intégration des commandes
  et reçus hôtes. Les régressions gardent les anciens constructeurs et placements.

Cibles natives explicites dans les arbres Windows/Linux existants :

```text
rgn_java rgn_java_source_composition_contract rgn_java_profile_layout rgn_java_abi_mismatch
```

CTest --output-on-failure -R
`^rgn[.]java-composition-(resident-(journeys|branches|resources)|journeys|resources|ownership|frames|repair|domains)$`.
JVM : :rgn-java-bindings:testSharedGeometry{Assembly,Ownership,Journeys,Resources,
Frames}Java, SourceComposition{Journeys,Resources,Ownership,Frames,Repair,Domains}Java,
Geometry{Consumers,Ownership}Java, NativeAbiJava et BindingRuntimeJava (développer
les noms et leur préfixe). -x :rgn-java-bindings:buildNative et, après génération
locale, -x :rgn-java-bindings:generateFfm ; --offline --console=plain, JDK25 locaux.
Linux réutilise --project-cache-dir build/gradle/root/cache. Aucun SDK/arbre nouveau.

ABI **14** : trois nouveaux DTO et les deux domaines migrés, tous leurs **33
offsets**, tailles et alignements sondés. Ancienne bibliothèque ABI 13 refusée
avant navigation. Probe sous le cap 4096 inchangé. jextract25 locaux : fichier
d'arguments **62487 octets par OS**, sous 65536 inchangé, contre 62169 précédemment.
Aucun export de composition concurrent, ancien layout/stub ou champ silencieusement
ignoré conservé pour la migration.

CPP 22.1.8 write/check : 524 fichiers propres. Naming ciblé : quatre fichiers,
trois vraies TU de la base existante, zéro diagnostic, unparsed [], 520 hors scope.
Six Java formatés, tokens conservés/idempotence ; le manifeste d'audit est temporaire.
Aucune campagne Kernel/Studio/Paper, archive brute ou mesure globale de performance.
Objets/bibliothèques/outils réutilisés ; quatre anciens exécutables C géométrie/
contextes hors scope retirés (**6098908 octets**), cibles actives/probes conservées.
Leurs objets restent relinkables. steering utilisateur, foxglove et FlameGraph préservés.

Le partage mixte est qualifié dans ce lot. L'import de topologie ou de Volume
externe et les autres opérations unitaires restent ouverts ; compteur **17/22**.
Ce lot ne qualifie pas le produit entier. [Contrat](kernel.md#shared-composition-geometry),
[décisions, alternatives et sources](architecture.md#shared-composition-geometry).

<a id="host-ground-topology-import"></a>
## Import de topologie Ground — T172 P43e

Le 12 novembre 2026, le service natif importGroundMesh reçoit une topologie hôte
en doubles locaux, valide ses invariants structurels et possède une seule copie
sous quotas. Il préserve les indices, spans partagés et voisins dirigés. Une
erreur de round-trip dépassant maximumInputError est refusée explicitement.
Les settings généraux sont factorisés sans modifier les bornes du backend Recast.
Ce service ne certifie ni convexité/manifold, ni clearance ou mouvement d'un corps.

Qualification native : **20 contrôles réussis, dix par OS Windows/Linux**.
Cibles explicites rgn.ground-import-contracts, rgn.ground-contracts,
rgn.recast-contracts ; filtre CTest :
`^rgn[.](ground-import-(values|contracts|precision|resources|consumers)|ground-(generation|parameters|precision|resources)|backend-contracts)$`.
Cinq catégories d'import : copie locale/ownership, invariants/refus, précision,
quotas/échecs upstream, consommation par A*/Dijkstra réels. Les régressions directes
Ground/Recast passent ; pas de campagne générale. Sont vérifiés notamment les
six repères, une origine 1e12 et le refus PrecisionLoss à 1e16, l'overflow d'arête,
les grants exacts et un crédit/octet en moins, les allocations libérées sur échec
et un budget déjà consommé. Spans partagés et voisinage dirigé restent acceptés.

Raisonnement et alternatives : copie possédée plutôt qu'emprunt durable de tables
hôtes ou reconstruction Recast ; contrôle structurel borné plutôt que garantie OGC
implicite. Sources indépendantes reconsultées :
[Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr),
[rcPolyMesh](https://recastnav.com/structrcPolyMesh.html),
[Boost.Geometry is_valid](https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/algorithms/is_valid/is_valid_1.html).
Aucun code Boost intégré. Temps O(V+P+C+E), E somme des corners des spans parcourus,
payload O(V+P+C), validation auxiliaire O(1) ; allocateur/contrôle fixe et RSS exclus.
Le raccord C/Java et l'adaptation Volume sont des obligations distinctes de cette
qualification native. Le backlog global reste 17/22.

### Raccord C/Java et consommation

ABI **15**, un export rgnGroundMeshImport, deux DTO entrée/rapport dont les **28
champs** ont tous leurs offsets/size/alignment sondés. Les anciens layouts restent
inchangés. Génération FFM Windows/Linux réussie avec **63 682 octets d'arguments**
par OS sous le cap 65 536 inchangé. La probe complète garde son cap existant.

**12 contrôles C et 22 contrôles JVM réussis**, six C et onze JVM par OS :
CTest `^rgn[.]java-(geometry-(import-(data|contracts|owners)|topology|resources)|composition-journeys)$`.
Cibles : rgn_java, rgn_java_geometry_contract, rgn_java_source_composition_contract,
rgn_java_profile_layout, rgn_java_abi_mismatch. Tâches JVM :
testGroundImport{Values,Contracts,Resources,Ownership,Consumers}Java,
testGeometryTopologyJava, testGeometryConsumersJava, testSharedGeometryJourneysJava,
testSharedGeometryFramesJava, testNativeAbiJava et testBindingRuntimeJava.
Gradle JDK25 offline, après build/génération explicites, avec exclusions
`-x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm` ; Linux utilise
`--project-cache-dir build/gradle/root/cache`. Aucun SDK, arbre ou archive ajouté.

Les tables hôtes manuelles sont réellement importées : aucune reconstruction
Recast. Deux contextes simples puis deux mixtes conservent la ressource après
fermeture du handle, avec plans/sessions, corps 42/43, admission, commandes et
reçus natifs vérifiés. Le sampler par corps et les validations restent appelés.
Mauvais thread, fermeture, entrée invalide, refus réentrant, grants exacts et
chaque quota réduit sont vérifiés. Cas de quota identique sur les deux OS :
**33 crédits, 184 octets de conversion, 184 octets retenus, 504 octets wire**.
Les surcoûts fixes/allocateur/VM et le RSS sont exclus de ces compteurs.

Total du lot : **54 contrôles ciblés réussis**. CPP 22.1.8 write/check : 528 fichiers
propres ; naming de douze fichiers via neuf vraies TU, zéro diagnostic, unparsed [],
516 fichiers hors scope. Six fichiers Java propres, tokens/idempotence et imports
vérifiés. Les exécutables de régression Ground/Recast terminés et les anciens
journaux ont été [retirés séparément](#local-build-retention) ; objets/outils,
bibliothèques, données sources, FlameGraph et steering utilisateur sont conservés.
Le Volume externe et les opérations unitaires restent ouverts, compteur 17/22.
[Contrat](kernel.md#host-ground-topology-import), [décisions et sources](architecture.md#host-ground-topology-import).

<a id="host-volume-transport"></a>
## Volume fourni par l'hôte — unité C, T172 P43e

Le 12 novembre 2026, HostVolume adapte le contrat natif complet sans builder SVO.
Un provider manuel de trois slabs de tailles différentes, IDs **17/203/4097**,
alimente les quatre requêtes et les vrais A*/Dijkstra. Les données restent chez
le producteur ; le transport conserve un descripteur fixe et partage le Volume
entre contextes. Le handle externe refuse sa destruction tant qu'il est capturé.
Les volumes SparseVolume existants gardent leur fermeture indépendante.

**36 contrôles ciblés réussis : 24 C et douze JVM, soit 18 par OS**.
Cinq catégories C nouvelles : values/contracts/resources/ownership/consumers,
avec queries, callbacks mal formés, changement de révision, fenv, tokens périmés,
refus réentrant, grants exacts et réduits, erreurs work/scratch ignorées, arrêt
de sink ignoré et double capture. Les offres invalides n'atteignent pas le sink ;
un espace incomplet peut retourner Unknown, sans être transformé en Free.
La recherche purement ponctuelle ne certifie pas le mouvement d'un corps.

Scope CTest :
`^rgn[.]java-(volume-host-(values|contracts|resources|ownership|consumers)|geometry-(volume|resources|ownership|consumers)|composition-(journeys|resident-journeys|resident-branches))$`.
Cibles explicites rgn_java, rgn_java_volume_host_contract, rgn_java_geometry_contract,
rgn_java_navigation_context_contract, rgn_java_source_composition_contract,
rgn_java_profile_layout et rgn_java_abi_mismatch ; mêmes arbres natifs réutilisés.
Après les ajouts de cas mal formés/budget nul, seules les deux catégories C
contracts/resources ont été rejouées. Pas de campagne noyau, Studio ou Paper.

ABI **16** : deux DTO, leurs **14 champs** et trois champs ajoutés à VolumeInfo
sondés (size/alignment/tous offsets). Stubs locaux générés avec jextract25,
**64160 octets d'arguments par OS** sous le cap 65536 inchangé. Métadonnées Java
coordonnées et six régressions JVM par OS : NativeAbiJava, BindingRuntimeJava,
GeometryVolumeJava, GeometryConsumersJava, SharedGeometryJourneysJava et
SharedGeometryFramesJava. JDK25/offline ; -x buildNative/-x generateFfm après
préparation explicite, cache Linux distinct build/gradle/root/cache.

L'appel locate du cas de référence utilise deux crédits. La visite publique de
trois cellules en consomme onze : entrée/provider, trois offres entrantes, trois
visiteurs sortants et leur travail déclaré. Les statistiques distinguent travail
observé, offres observées, visites déclarées et stockage externe déclaré.
Le scratch est borné et libéré à la sortie ; contrôle fixe/allocator/VM/RSS séparés.
Sur ce provider, contrôle mesuré **520 octets** et scratch observé **1088 octets**
sur les deux OS ; grant exact accepté et un octet de moins refusé. Ces valeurs
ne sont pas des défauts de production ni une borne du stockage hôte.

CPP22.1.8 write/check : 530 fichiers propres. Naming : huit fichiers, six vraies TU,
zéro diagnostic, unparsed [], 522 hors scope. Trois Java formatés, tokens conservés,
idempotence/imports vérifiés. Aucun SDK, archive ou nouvelle dépendance créé.
Après qualification, huit exécutables de tests hors scope sont retirés :
**17663198 octets**, build logique **3684692934 → 3667029736 octets** (3,68 → 3,67 Go).
Chemins canoniques sous build/parents sans liens et absence de processus vérifiés.
Objets, bibliothèques, outils, sources, probes et contrat Volume actif conservés ;
les cibles retirées se relient explicitement au prochain besoin. Pas d'archive
brute ajoutée ; steering utilisateur et FlameGraph préservés.
Les doubles locaux sont préservés ; aucune garantie de partition ou de physique
ne découle de ces tests. La façade Java du provider et ses parcours physiques
simples/mixtes restent à faire, ainsi que les autres opérations unitaires.
Compteur global inchangé **17/22**. [Contrat](kernel.md#host-volume-transport),
[décisions et sources](architecture.md#host-volume-transport).

<a id="java-volume-provider"></a>
## Provider Volume Java consommé physiquement — T172 P43e

Le 12 novembre 2026 : **28 contrôles ciblés réussis, quatorze par OS Windows/Linux**.
VolumeProvider{Values,Contracts,Resources,Ownership,Consumers}Java qualifie le
provider réel à trois slabs/IDs 17/203/4097, sans reconstruire un SparseVolume.
Les neuf régressions directes sont Geometry{Volume,Ownership,Consumers}Java,
SharedGeometry{Ownership,Journeys}Java, SearchQuery{Search,Resources,Ownership}Java
et IncrementalQueryOwnershipJava. Après ajout des négatifs de présence de région,
Values/Contracts sont rejouées sur chaque OS : READY sans région et région
présente sur refus sont rejetés par le natif, sans Free implicite. Les cinq
catégories provider sont ensuite rejouées après le garde de diagnostic actif,
qui protège la cause lors d'une réentrance metadata entre demandes sans registre custom.
Resources est enfin rejoué pour requiredControlBytes : le besoin de préflight
reste **520** avec un plafond nul, alors que les allocations publiées restent
nulles sur refus. Le constructeur précédent du rapport de build est conservé.

Cas vérifiés : quatre queries, révision/metadata déclarées, cellules invalides ou
absentes, Unknown conservé, exceptions/transitoire et metadata persistante,
tokens/vues expirés, thread propriétaire, réentrance, sink arrêté malgré son
refus ignoré, work/scratch/wire exacts et réduits. Les limites de callback sont
des bytes logiques visités, pas un compteur de RSS. Mesures identiques des deux
OS : contrôle natif **520 octets**, wire de création **552**, wire callback locate
**152**. Le cas de visite exige **440 bytes logiques**, avec un slot de cellule
réutilisé ; un byte de moins refuse la troisième offre et interdit le succès.
Ces chiffres ne sont pas des défauts de production. VM/stubs/allocateur, données
hôtes et graphe Throwable sont hors des compteurs natifs.

Deux contextes Volume partagent le provider : plans statiques et sessions,
admissions et vrais reçus via l'hôte d'intégration existant. Deux contextes mixtes
utilisent aussi cette représentation, avec profils/corps 42/43, recherche,
validation physique et exécution. Les classifiers des fixtures restent à zéro :
aucun rebuild SVO. Après refus de fermeture du provider partagé, les callbacks
restent utilisables. La cause d'une demande défaillante ne change pas après le
succès de sa sœur. Une référence faible vérifie la présence de l'owner pendant
une capture après une demande de GC ; ce cas ne prétend pas prouver un délai
déterministe de collecte ni la libération de RSS.

JDK25 locaux, Gradle --offline --console=plain, avec
`-x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm` ; cache Linux
distinct build/gradle/root/cache. ABI16, bibliothèques et stubs existants réutilisés.
Aucun C++/layout modifié, donc aucune campagne native, nouveau SDK ou régénération.
Treize fichiers Java formatés, tokens conservés, idempotence/imports contrôlés.
Deux binaires C terminés retirés après vérification des chemins sous build et
de l'absence de processus : **5128457 octets**, taille logique
**3667687609 → 3662559152 octets** à cet instant (3,67 → 3,66 Go).
Objets, bibliothèques, probes, outils et profils utiles conservés. Aucun nouveau
rapport brut/SDK retenu ; steering utilisateur reste inchangé.

Le raccord d'import/provider est qualifié dans ce périmètre. Le provider garantit
sa partition, sa complétude et la sémantique des régions ; les tests ne certifient
pas un hôte arbitraire ou une lecture concurrente du handle confiné. Les autres
opérations unitaires/parité restent ouvertes ; compteur **17/22**.
[Contrat](kernel.md#java-volume-provider), [décisions et sources](architecture.md#java-volume-provider).

<a id="native-geometry-values"></a>
## Valeurs géométriques C/Java — T172 P43f

Le 12 novembre 2026 : **32/32 contrôles ciblés Windows/Linux** passent, plus
testJextractArguments sur chaque OS. Par OS : cinq CTests geometry-values-
{vectors,bounds,frames,contracts,consumers}, cinq GeometryValuesContract Java,
GroundImportContract {values,consumers}, PlanarControlsContract {frames,
diagnostics,wire} et NativeAbiContract. Aucun passage global demandé/déduit.

Le lot vérifie les dix opérations Vec3 et six Aabb, dont zéros signés, NaN/Inf,
sous-normaux, length non représentable avec unit représentable, corners inversés,
dégénérescence/touching, midpoint sans overflow, six axes Ground avec yaw natif,
les douze champs de settings, helpers planaires et axes entiers. Les refus C
effacent la sortie ; l'alias input/output Aabb est couvert. Les absences natives
restent distinctes des erreurs. Deux threads Java emploient des appels confinés
indépendants, sans qualifier le partage parallèle des handles existants.

Le consommateur C prépare les bornes/centre utilisés pour construire/localiser
un Volume. Le consommateur Java transforme ses triangles et calcule enveloppes
et marges par les services natifs ; ces bornes servent au vrai build Ground.
Après fermeture du handle mesh, le contexte conservé planifie et produit les
reçus d'arrivée statiques puis réparables, avec sampler/validation physique hôte.
Les régressions d'import vérifient aussi le décodeur GroundSettings partagé.

Commandes exécutées dans les deux arbres natifs existants : cmake --build
build/gradle/products/rgn-java-bindings/native/<OS> --target rgn_java
rgn_java_geometry_value_contract rgn_java_profile_layout rgn_java_abi_mismatch
--parallel 2, puis ctest --test-dir <même arbre> -R
'^rgn[.]java-geometry-values-' --output-on-failure. CTest conserve la préparation
du runtime MinGW pour les appels IDE/directs. Les seuls objets nécessaires ont
été compilés ; aucun autre exécutable de test n'a été recréé.

Génération : :rgn-java-bindings:generateFfm, avec -Prgn.jextract pointant vers
les outils locaux Windows/Linux déjà configurés, offline. Les fichiers d'arguments
mesurent **65151 octets chacun**, sous **65536 inchangé** (385 octets disponibles).
Les six exports, deux records et dix-neuf constantes s'ajoutent sans retrait
d'API. ABI **17** ; les probes comparent tailles/alignment et les huit champs
ajoutés, puis refusent la bibliothèque test ABI 16 avant navigation.
Le test d'arguments passe : Windows 15 ASCII/1 Unicode natif/1 refus explicite ;
Linux 15 ASCII/2 Unicode natifs/0 refus explicite, conformément aux plateformes.

Gradle exécute testGeometryValues{Vectors,Bounds,Frames,Contracts,Consumers}Java,
testGroundImport{Values,Consumers}Java,
testPlanarControls{Frames,Diagnostics,Wire}Java, testNativeAbiJava et
testJextractArguments, avec -x :rgn-java-bindings:buildNative
-x :rgn-java-bindings:generateFfm --offline --console=plain et JDK25 locaux.
Linux garde --project-cache-dir build/gradle/root/cache. Les accolades ci-dessus
inventorient les tâches ; elles ne constituent pas une syntaxe PowerShell.
Les packages/SDK de validation antérieurs n'ont pas été réémis comme ABI 17.

Formatter C++ 22.1.8 write/check : 532 fichiers possédés, zéro restant à formater.
Naming via la base Linux existante : six fichiers couverts dans quatre unités,
aucun diagnostic ni fichier non parsé, 526 fichiers hors scope. Neuf fichiers
Java formatés, tokens conservés, idempotence et qualifications/imports vérifiés.
Les deux exécutables du lot terminé sont retirés après contrôle des chemins et
processus : **669686 octets** ; taille logique de build après retrait
**3651292348 octets** (3,65 Go). Objets, bibliothèques, probes, générations, outils,
sources, profils et SHA256 utilisateur steering.txt conservés. Aucun nouveau
SDK/arbre, profil ou archive brute de validation conservé.

Le raccord des valeurs world est qualifié dans ce périmètre ; la parité des
autres familles et le backlog global restent ouverts, compteur **17/22**.
[Contrat](kernel.md#native-geometry-values), [décisions sourcées](architecture.md#native-geometry-values).

<a id="jextract-record-selection"></a>
## Filtres FFM sans doublons de records — T172 P44a

Le 12 novembre 2026, le catalogue de filtres passe de **65151 à 49497 octets**
sur chaque OS : **15654 octets retirés**, sans relever le cap de **65536**.
Marge actuelle : **16039 octets**. Inventaire final identique Windows/Linux :
381 tags de records, 60 typedefs, 357 fonctions et 372 constantes. Quatre
callbacks initialement rangés parmi les structs sont conservés comme typedefs.
Les huit listes de records ne répètent plus le typedef de même nom.

Qualification ciblée en cinq catégories, sans compilation native :

- Catalogue : lecture des déclarations du header pour les 381 tags/typedefs de
  même nom, y compris les déclarations séparées, et les quatre callbacks.
- Surface : noms et SHA256 des **441 sources Java de chaque OS** capturés en
  mémoire avant édition ; **882/882 fichiers byte-identiques** après génération,
  après les refus de quota et après le dernier appel nominal. Aucun fichier
  manquant, ajouté ou modifié ; pas de copie du généré/SDK ni archive de hash.
- Refus/cap : generateFfm avec rgn.jextractArgumentBytes=49496 refuse explicitement
  avant suppression de l'ancienne génération sur chaque OS. L'appel nominal
  suivant aboutit, puis generateFfm est UP-TO-DATE sur les deux OS.
  testJextractArguments passe aussi : Windows 15 ASCII/1 Unicode natif/1 refus
  explicite ; Linux 15 ASCII/2 Unicode natifs/0 refus explicite.
- ABI : testNativeAbiJava passe sur les deux OS avec les probes existantes,
  tailles/alignements/offsets et rejet de bibliothèque incompatible. ABI 17 inchangée.
- Consommateurs : testSteeringProgramJava (cinq catégories internes, acquisition
  comprise), testNavigationContextProgramSourceJava (frame/acquisition du suivi),
  testMovementCataloguePublicationJava et testVolumeProviderConsumersJava passent
  sous Windows/Linux. Ces derniers atteignent leurs consommateurs physiques
  existants ; aucun algorithme n'a été réimplémenté ou requalifié globalement.

Soit **12 tâches de contrôle Gradle réussies** sur les deux OS, en plus des
comparaisons/inventaires et des deux refus attendus. Les noms de tâches ci-dessus
sont exécutés avec le préfixe :rgn-java-bindings:, -x :rgn-java-bindings:buildNative
-x :rgn-java-bindings:generateFfm --offline --console=plain, JDK25 locaux.
Générations nominales et refus : :rgn-java-bindings:generateFfm avec -Prgn.jextract
pointant vers la distribution locale de chaque OS ; le refus ajoute seulement
-Prgn.jextractArgumentBytes=49496. Linux conserve --project-cache-dir
build/gradle/root/cache. Le retour nominal retire cette propriété de refus.

Les résultats des générés ne changent pas avec la déduplication ; ni sources
C++/Java possédées, ni bibliothèques natives, ni probes n'ont été modifiées.
Pas de formatter C++/naming ou de campagne algorithmique sans entrée modifiée.
Les objets, outils, profils, références et le SHA256 utilisateur steering.txt
sont conservés. Aucun exécutable de test natif ou SDK n'a été recréé comme effet
secondaire. Le stockage build reste d'environ **3,65 Go**.

Cette simplification prépare les raccords réels de l'[audit mouvements](kernel.md#movement-binding-parity),
sans fermer ses écarts ni le backlog global 17/22.
[Décisions, alternatives et sources](architecture.md#jextract-record-selection).


<a id="shared-physical-trajectory"></a>
## Validation physique avec trajectoire native — T172 P44b

U03/U04/U19/U25 : MovementValidator.WithTrajectory reçoit pendant son callback
la trajectoire réellement préparée par C++, avec source/modèle/corps/durée,
sample complet (position/vitesse/accélération/hostState/contact/support), bounds
d'intervalle, checkAnchorBoundary et QueryContext work/scratch. Les validateurs
d'enveloppe existants conservent leur interface et n'allouent pas ces slots.
WithTrajectory appelé sans vue refuse UNSUPPORTED. Les queries ne publient
aucun mouvement et ne donnent aucune autorité. Le check de sphère porte seulement
sur la référence ; l'hôte certifie toujours le corps/contact/mouvement complet.
[Choix, alternatives, sources et limites](architecture.md#shared-physical-trajectory).

ABI **18** : RgnValidatePhase reçoit un argument trajectory entre bounds et
available. Recompiler ET migrer les consommateurs C ; aucun ancien callback ne
doit être réutilisé avec cette signature. Les layouts des hosts sont conservés.
Trois records/13 champs sont ajoutés au probe C/FFM, ainsi que quatre exports,
28 constantes et leurs sélections jextract. Il y a **444 Java générés par OS** ;
fichier d'arguments **51 002 octets**, cap inchangé **65 536**, marge **14 534**. Aucun SDK ni outil distant n'est téléchargé pour ce lot.

Le scope emprunté natif commun remplace celui local au steering. Les exports
steering historiques délèguent au même mécanisme. SourceScope porte les crédits,
scratch et erreurs latched ; un refus ignoré de quota ou une récursion dans le
modèle ne peut pas produire READY. La vue Java n'est pas closeable ; son owner
interne ferme les slots et invalide la mémoire empruntée au retour. Les queries
suspendent l'accès pendant les appels de modèle/pose. Validation.work compte
uniquement le travail hôte supplémentaire : les queries ont déjà consommé les
crédits du grant natif. Aucun budget renouvelé ou travail compté deux fois.

**Qualification Windows/Linux x64 avec JDK25, arbres et outils locaux :**

| Contrôles ciblés | Windows | Linux |
| --- | ---: | ---: |
| QuotaResource : limits/arenas/upstream | 3/3 | 3/3 |
| C : trajectory values/boundaries/contracts/resources/consumers | 5/5 | 5/5 |
| C : steering-phase, profile-steering physics/resources, movement-source contracts | 4/4 | 4/4 |
| Tâches JVM : cinq Trajectory et dix régressions directes | 15/15 | 15/15 |

Soit **24 CTests et 30 tâches JVM**, pas une campagne globale. Le corpus inclut
une courbe dont les endpoints rentrent dans une sphère mais l'intérieur sort,
un cas de couverture indéterminée distinct d'une preuve, révision périmée,
sample/intervalle/contact complets, expiration/mauvais thread/scratch échappé,
exception hôte, récursion réelle depuis un modèle opaque et données de sample
manquantes. Les paramètres invalides de frontière restent des diagnostics natifs
mais ne permettent pas de publier READY. Un callback qui
ignore work/scratch refusés ne crée pas de plan utilisable. Les consommateurs
Ground/Volume/mixte statiques et incrémentaux conservent la validation physique
hôte et vont jusqu'aux commandes/reçus d'exécution. Ce lot ne qualifie pas Paper,
Studio ni tous les mouvements, et ne promet pas une collision par échantillonnage.

Commandes natives après construction explicite des cibles nécessaires :
ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> -R '^rgn[.]quota-'
et ctest --test-dir build/gradle/products/rgn-java-bindings/native/<OS> -R
'^rgn[.]java-(trajectory-(values|boundaries|contracts|resources|consumers)|steering-phase-contract|profile-steering-(physics|resources)|movement-source-contracts)$',
avec --output-on-failure. Les cibles sont rgn.quota-contracts,
rgn_java_trajectory_contract, rgn_java_steering_phase_contract,
rgn_java_profile_steering_contract et rgn_java_movement_source_contract.

Les quinze tâches JVM sont testTrajectory{Values,Boundaries,Contracts,Resources,
Consumers}Java, testSteeringPhaseJava, testSteeringProgramPhaseJava,
testSteeringRecipePhaseJava, testNavigationContextJourneysJava,
testSourceCompositionChainJava, testMovementSourceFfmCompositionJava,
testSearchQueryResourcesJava, testIncrementalQueryResourcesJava,
testVolumeProviderResourcesJava et testNativeAbiJava. Développer les noms avec
:rgn-java-bindings: ; utiliser -x :rgn-java-bindings:buildNative
-x :rgn-java-bindings:generateFfm --offline --console=plain après génération et
build natif explicites. Linux ajoute --project-cache-dir build/gradle/root/cache.
NativeAbiJava vérifie les layouts et le refus de la bibliothèque incompatible.
Les quinze objets de fixtures C/C++ migrées compilent sur chaque OS sans relinker
leurs exécutables hors scope. Les changements se limitent à la signature commune
et à l'argument de son appel direct dans le test group ; aucune assertion affaiblie.

C++ : formatter épinglé 22.1.8 write puis check, 536 fichiers possédés, aucun
format restant. Naming ciblé : 25 fichiers couverts par 21 unités de compilation,
aucun non-parsé ni diagnostic après correction de l'appel direct group ; les
511 fichiers hors scope ne sont pas annoncés audités. Java : neuf fichiers,
format/tokens/idempotence vérifiés, types qualifiés seulement dans les imports.
Après le garde final des erreurs
invalidInput/invalidSettings/missingData/phaseLimit, les neuf CTests et quinze
tâches JVM affectés sont rejoués par OS ; QuotaResource inchangé reste qualifié
par ses trois contrôles précédents. Les anciens scopes de steering sont retirés,
pas conservés comme chemin dormant.

Les objets/bibliothèques/outils sont réutilisés, sans nouvelle copie SDK ni archive
de preuve. Les dix exécutables de ce scope désormais terminé sont retirés après
contrôle des chemins/parents/PE-ELF et absence de processus actifs ; **1 525 347
octets** retirés lors de la première passe. Les huit binaires relinkés pour
le dernier garde sont retirés à nouveau après qualification. Les probes ABI restent disponibles et les cibles de tests restent
relinkables depuis leurs objets. Build reste à **3 653 660 929 octets logiques**
(3,65 Go). FlameGraphs, profils agrégés et steering.txt sont préservés. Aucun
gain de performance déduit de ces contrôles fonctionnels.
L'[audit movement](kernel.md#movement-binding-parity) garde ouverts engagements,
préparation directe et diagnostics complets ; backlog global toujours 17/22.


<a id="retained-movement-engagement-transport"></a>
## Engagement observé conservé en C — T172 P44c, unité native

Le transport capture le vrai MovementEngagement depuis executionEngagement,
commun aux propriétaires plans/sessions et aux consommateurs coordination/trace.
L'opaque conserve le candidat/programme et le modèle partagé, sans garder plan,
graphe, géométrie ou grant d'exécution. Inspection : observation appliquée, reçu,
remaining natif et taille fixe de l'owner. Query : bounds natifs sur temps relatifs
à l'observation, détail MovementStatus, présence, crédits consommés et pic PMR.
[Contrat, sources et limites](architecture.md#retained-movement-engagement-transport).

Les quatre fonctions sont rgnExecutionEngagementCapture, rgnEngagementInspect,
rgnEngagementBounds et rgnEngagementDestroy. ABSENT et les refus laissent des
sorties nettoyées ; bounds n'existe que READY. Capture sous cap de payload fixe,
queries sous grants work/scratch publics, thread propriétaire et CallGuard commun.
Le modèle déjà partagé peut conserver ses propres données/quota : retainedBytes
n'est ni le coût transitif de ces données, ni les métadonnées d'allocateur, ni le
RSS. Les callbacks/programmes externes gardent la durée de vie hôte du C++.

ABI **19** : deux nouveaux records, neuf champs avec tailles/alignements/offsets
probed en C et comparés à FFM. Les constantes de détail/refus/couverture sont
réutilisées et leur codec C++ est extrait de trajectory.cpp dans movement/wire.
Génération locale : **446 sources Java par OS**, arguments **51 248 octets**, cap
inchangé **65 536**, marge **14 288**. Aucun nouveau SDK ni téléchargement d'outil.

Windows/Linux x64 : cinq catégories rgn.java-engagement-{values,contracts,
resources,ownership,consumers} passent. Elles vérifient reçu/observation/temps,
bounds sur plusieurs intervalles, absence avant admission et pendant effet
pending/interruption, caps exacts/réduits et grants de query distincts, mauvais
thread et réentrance réelle depuis une validation hôte. Deux captures de reçus
différents restent interrogeables après arrivée et fermeture du plan ; le plan
libère effectivement son autorité. Les enveloppes sont conservatives, pas
minimales : couverture du trajet linéaire connu et queries ponctuelles vérifient
les temps relatifs, sans imposer des extrema serrés au boundCubic natif.

Les six régressions directes passent par OS : cinq trajectory-{values,boundaries,
contracts,resources,consumers} et steering-phase-contract, car le codec est partagé.
NativeAbiJava passe sur les deux OS avec les nouveaux records et la bibliothèque
incompatible refusée. **22 CTests et deux tâches JVM ciblés** ; pas de campagne
Kernel/Studio/Paper ou qualification de tout le produit. Après correction des
seules assertions de serrage du nouveau test, ses cinq catégories sont rejouées ;
les six régressions dont l'entrée n'a pas changé restent celles du premier run.

Commandes natives : cmake --build build/gradle/products/rgn-java-bindings/native/<OS>
--target rgn_java rgn_java_engagement_contract rgn_java_trajectory_contract
rgn_java_steering_phase_contract rgn_java_profile_layout rgn_java_abi_mismatch
--parallel 2 ; ctest dans ce même arbre avec --output-on-failure et -R
'^rgn[.]java-(engagement-(values|contracts|resources|ownership|consumers)|trajectory-(values|boundaries|contracts|resources|consumers)|steering-phase-contract)$'.
Rerun du test seul : cible rgn_java_engagement_contract puis -R '^rgn[.]java-engagement-'.
Génération : :rgn-java-bindings:generateFfm avec -Prgn.jextract sur l'outil local de
l'OS. Puis :rgn-java-bindings:testNativeAbiJava -x :rgn-java-bindings:buildNative
-x :rgn-java-bindings:generateFfm --offline --console=plain, JDK25 locaux ; Linux
conserve --project-cache-dir build/gradle/root/cache.

C++ : clang-format épinglé 22.1.8 write/check, 540 fichiers possédés, zéro restant.
Naming ciblé : sept fichiers couverts par cinq unités, aucun diagnostic ni non-parsé ;
les 533 autres fichiers ne sont pas annoncés audités. Java : seul NativeAbiContract
modifié, format/tokens/idempotence contrôlés. Sources, objets, outils et arbres
existants sont réutilisés ; les exécutables inactifs sont retirés après ce lot.

**P44c reste ouvert.** Ce corpus natif utilise un modèle déclaratif autonome.
Il ne qualifie pas le transfert de durée de vie d'un modèle hôte Java, ni une
façade Java de capture, ni les appels fonctionnels de capture depuis FFM :
NativeAbiJava qualifie ici les layouts et l'ABI. Le shared_ptr natif ne suffit
pas à conserver les stubs d'une arena FFM après fermeture du plan. Il reste à
résoudre cette racine minimale puis qualifier modèles hôtes, limites, lifetimes
et consommateurs physiques Ground/Volume/mixte dans la façade Java. Aucun résultat
n'est déduit pour l'échec global du new de capture ou l'échec PMR d'un modèle tiers
à partir du seul modèle cubique sans allocations de ce corpus. Backlog : 17/22.


Stockage de cette unité : six exécutables désormais hors scope retirés, soit
1 102 029 octets, après contrôle des chemins/parents, PE/ELF et processus actifs.
Build contient ensuite 3 658 098 525 octets logiques (3,66 Go). Objets, bibliothèques,
probes ABI et outils sont gardés ; les 115 SVG/folded et steering.txt gardent leurs
SHA256. Aucune archive brute, cache de captures ou copie SDK par essai.


<a id="java-movement-engagement"></a>
## Engagement conservé dans la façade Java — T172 P44c

MovementExecution.engagement(Limits) expose la capture optionnelle du vrai modèle
natif. Info copie observation appliquée, reçu, remaining et coûts native/wire.
BoundsResult conserve status/détail MovementStatus, présence de bounds et work/pic
PMR sous QueryLimits publics. Info survit à close ; queries/close sont confinés,
avec garde de réentrance et destruction idempotente. Les captures sont historiques,
jamais des permis actuels ou des preuves d'effet futur. Les bounds portent sur la
référence, pas le corps orienté complet. [Décision et sources](architecture.md#java-movement-engagement).

La capture retient directement le modèle hôte et son arena de stubs, sans racine
de plan/contexte/géométrie ajoutée. La collecte synchrone retire son ThreadLocal
à la sortie, y compris sur échec ; elle ne devient pas un cache. L'utilisateur
reste responsable de ses données de programme/IDs/époques externes et des objets
capturés par ses propres callbacks. Le modèle refuse close tant que le snapshot
partage sa référence native ; fermer le snapshot ne ferme pas le modèle utilisateur.

ABI **20** : crochet RgnBorrowHostMovementCallbacks, champ borrowCallbacks et
export rgnEngagementBorrowCallbacks. Tous les **onze champs** du record modifié
HostMovementDefinition sont probed avec taille/alignement et comparés à FFM.
Jextract local : **447 sources Java par OS**, arguments **51 345 octets**, cap
inchangé **65 536**, marge **14 191**. Les deux distributions et arbres existants
sont réutilisés. MovementStatus remplace MovementTrajectory.Detail, sans alias
obsolète ni modification des tags C.

| Qualification ciblée | Windows | Linux |
| --- | ---: | ---: |
| C engagement values/contracts/resources/ownership/consumers | 5/5 | 5/5 |
| C trajectory, cinq catégories et steering-phase-contract | 6/6 | 6/6 |
| JVM Engagement, cinq catégories | 5/5 | 5/5 |
| JVM Trajectory, cinq catégories | 5/5 | 5/5 |
| JVM SourceCompositionChain, MovementCatalogueOwnership, NativeAbi | 3/3 | 3/3 |

Soit **22 CTests et 26 tâches JVM**, 48 contrôles distincts. Après le garde final
sur ABSENT renvoyé par un crochet hôte, les trois catégories Engagement ressources,
ownership et consommateurs sont rejouées par OS et passent ; ne pas les compter
deux fois. Les autres entrées restent inchangées. La normalisation du statut
malformé est également vérifiée par lecture du garde local, sans inventer un
modèle Java sans crochet que la factory ne permet pas de construire.

Valeurs : captures FFM réelles de modèles déclaratifs et de traces échantillonnées,
référence native après arrivée/fermeture du plan, facts copiés après close.
Contrats : absence avant effet et pendant reçu pending/interruption, invalidité
d'intervalle sans bounds, arrêt physique confirmé par reçu. Ressources : caps
native/wire exacts et réduits d'un, work exact/réduit, cube sans scratch, refus
MISSING_DATA/ALLOCATION_FAILURE/STALE déclarés par le modèle hôte et overspend
ignoré ne produisant pas de bounds READY. Le premier essai échantillonné avait
attribué tout inputBytes au cap du modèle : son cap de fixture est ramené à 4096
pour inclure ses descripteurs dans le grant inchangé, sans modifier les contrôles.

Ownership : le modèle hôte est appelé après fermeture de tous les owners d'origine,
close du modèle refuse puis réussit après libération du snapshot ; thread incorrect,
réentrance de query/close et double close sont refusés/traités. Le root minimal
est aussi vérifié structurellement : seul NativeHostMovementModel est conservé,
sans NativePlan ou table de géométrie. Aucune garantie de GC n'est inventée.
Consommateurs : Ground, Volume et mixte, plans et sessions, captures des reçus
appliqués puis progression physique jusqu'à arrivée/libération, queries après
fermeture des owners. Les trajectoires continuent de consommer les algorithmes C++.

Build Kernel : cible rgn_kernel seulement, puis cibles binding du lot C précédent
(rgn_java, engagement/trajectory/steering_phase contracts, profile_layout,
abi_mismatch). Pas de campagne Kernel : le getter inline model() ne change aucun
algorithme. CTest reprend le regex engagement/trajectory/steering-phase du lot C.
Tâches JVM : testEngagement{Values,Contracts,Resources,Ownership,Consumers}Java,
testTrajectory{Values,Boundaries,Contracts,Resources,Consumers}Java,
testSourceCompositionChainJava, testMovementCatalogueOwnershipJava,
testNativeAbiJava, toutes sous :rgn-java-bindings:. Après build/génération explicites,
exclure -x :rgn-java-bindings:buildNative -x :rgn-java-bindings:generateFfm, avec
--offline --console=plain et JDK25. Linux utilise toujours --project-cache-dir
build/gradle/root/cache. Les trois derniers reruns excluent les mêmes dépendances.

C++ : clang-format épinglé 22.1.8 write/check sur 540 fichiers, zéro restant ;
naming ciblé avec bases Linux existantes : sept fichiers couverts par quatre unités,
aucun diagnostic ni non-parsé. Java : treize fichiers formatés, tokens/idempotence
contrôlés ; helper de contact du test mixte simplement réutilisé au niveau package.
Aucun package-qualified type ajouté hors imports. Coordination/trace gardent leur
helper natif inchangé ; leurs campagnes complètes ne sont pas annoncées qualifiées.
Aucun profilage ou gain de performance déduit des seuls contrôles fonctionnels.

**P44c est qualifié dans ce périmètre.** La préparation indépendante générique,
endpoints hôtes et statistiques complètes de préparation restent ouverts dans
l'[audit movement](kernel.md#movement-binding-parity), et le backlog global reste
17/22. Ni SDK publié ni preuve universelle de tous modèles tiers, erreur globale
new/OOM de JVM ou préemption des callbacks hôtes n'est déduite de ce corpus.


Stockage après qualification P44c et demande utilisateur de nettoyage : neuf fichiers
devenus inutiles supprimés (six exécutables du lot et trois sauvegardes temporaires
de compilation Java), soit **1 139 618 octets**. Aucun test actif ; chemins canoniques,
parents non liés et formats PE/ELF contrôlés avant retrait. Build contient ensuite
**3 659 031 297 octets logiques (3,66 Go)**. Les objets de compilation, bibliothèques,
probes ABI et outils réutilisés sont conservés pour éviter de reconstruire à chaque
essai. Les **115 SVG/folded** et steering.txt utilisateur gardent leurs SHA256.
Aucune nouvelle archive de validation ni copie SDK créée.


<a id="shared-movement-model-owner"></a>
## Modèle C commun et captures indépendantes — T172 P44d

Le propriétaire C RgnMovementModel sert aux modèles de catalogue, aux traces et
aux callbacks hôtes. L'ABI passe à **21** : remplacer l'ancien type opaque
RgnHostMovementModel et rgnHostMovementModelDestroy par RgnMovementModel et
rgnMovementModelDestroy. La factory rgnHostMovementModelCreate reste spécifique
à ses callbacks. Le Java existant est migré ; aucune ancienne fonction exportée
ou couche d'alias n'est conservée. [Choix et limites](architecture.md#shared-movement-model-owner).

rgnMovementCatalogueCaptureModel partage uniquement le modèle sélectionné, après
lookup borné par maximumKeyBytes, sous maximumHandleBytes. Il survit à la fermeture
du catalogue sans garder sa clé, ses durées ou son directory. Deux captures peuvent
se fermer indépendamment ; l'owner initial de callbacks refuse toujours tant que
un dépendant existe pour préserver les stubs. rgnMovementModelBorrowCallbacks
réutilise le prêt synchrone existant ; ABSENT est réservé aux modèles autonomes,
UNSUPPORTED à un modèle hôte sans crochet. Garder un modèle n'accorde aucune autorité.

rgnSampledMovementModelCreate consomme une trace complète (firstStep zéro), sa
révision source et son corps. Le convertisseur existant reçoit une ressource
PMR bornée ; le work est cumulé entre conversion et makeSampledMovement. Les caps
handle, scratch de conversion et modèle/trace restent séparés et publics. Le
rapport inspectable copie révision, work, pic de conversion, taille du handle et
détail natif. UNAVAILABLE signifie que la frontière a refusé avant un résultat de
création natif ; le statut de retour garde la cause du refus. Les octets de handle
ne sont ni la mémoire transitive partagée ni le RSS/métadonnées d'allocateur.

La qualification ajoute cinq catégories C : valeurs (révisions, inspection et
prêt), contrats (entrées invalides, clé absente et capability manquante), ressources
(caps exacts/réduits et work cumulé), ownership (captures indépendantes, thread,
réentrance et stubs hôtes), consommateurs (séquence C++ réelle trace + déclaration,
validation de trajectoire, coût et jonctions conservés après fermeture des handles).
Les callbacks hôtes de ce nouveau fixture refusent explicitement la physique ;
leurs effets/commandes/reçus restent vérifiés par les régressions de composition
et d'engagement directement concernées, sans annoncer une campagne universelle.

Commandes : build explicite des seules cibles rgn_java,
rgn_java_movement_model_contract, rgn_java_movement_catalogue_contract,
rgn_java_source_composition_contract, rgn_java_engagement_contract,
rgn_java_profile_layout et rgn_java_abi_mismatch dans les arbres actuels. CTest :
movement-model (cinq), movement-catalogue (cinq), composition-host-table et engagement
ownership/consumers. JVM : testNativeAbiJava, testMovementCatalogueOwnershipJava,
testEngagementOwnershipJava, testSourceCompositionChainJava, testSampledSearchJava,
sous :rgn-java-bindings:. Après génération explicite, exclure buildNative et
generateFfm, --offline --console=plain, JDK25. Linux conserve --project-cache-dir
build/gradle/root/cache. Pas de package/install ou nouveau SDK.

Génération locale : **448 sources Java par OS**, arguments **51 576 octets**, cap
**65 536** inchangé et marge **13 960**. NativeAbi compare taille, alignement et
tous les champs de RgnMovementModelReport puis rejette la bibliothèque incompatible.
C++ : formatter épinglé 22.1.8 write/check sur **543 fichiers**, zéro restant ;
naming ciblé sur **13 fichiers**, **9 unités**, aucun diagnostic ou non-parsé,
530 fichiers hors scope. Java : deux fichiers formatés, tokens et idempotence
contrôlés. L'include explicite sampled_movement.h manquant au premier build est
corrigé ; la reprise réutilise les objets produits, sans reset d'arbre.

Ce préalable ne ferme pas P44d : le terminal de préparation C/Java générique,
les MovementEndpointQueries et les diagnostics/statistiques complets de séquence
restent ouverts dans l'audit movement. Backlog global **17/22**. Aucun nouveau
résultat Studio/Paper, OOM universel ou gain de performance n'est déduit de ce lot.


Résultats terminaux du lot propriétaire commun :

| Scope ciblé | Windows | Linux |
| --- | ---: | ---: |
| C movement-model, cinq catégories | 5/5 | 5/5 |
| C movement-catalogue, cinq catégories | 5/5 | 5/5 |
| C composition-host-table et engagement ownership/consumers | 3/3 | 3/3 |
| JVM NativeAbi, MovementCatalogueOwnership, EngagementOwnership, SourceCompositionChain, SampledSearch | 5/5 | 5/5 |

Soit **26 CTests et 10 tâches JVM, 36 contrôles ciblés distincts**. Les compilations
Java Linux et Windows aboutissent avec les sources générées locales ; aucune
campagne globale n'est inférée. Le cap jextract reste inchangé. Les anciens noms
opaques/destroy ne subsistent pas dans les consommateurs actifs ou la génération.

Stockage : après fin des tests, retrait de huit exécutables devenus inactifs
(**8 924 770 octets**) et deux caches Python de contrôle (**15 856 octets**).
Chemins canoniques, parents non liés, PE/ELF et processus contrôlés avant retrait.
Build contient ensuite **3 661 852 653 octets logiques (3,66 Go)**. Objets, archives,
DLL/SO, probes et outils restent réutilisables ; les **115 SVG/folded** et
steering.txt utilisateur conservent leurs SHA256. Aucune nouvelle archive brute
ou copie SDK ; les exécutables sélectionnés pourront être reliés depuis les
objets actuels si une régression future les rend nécessaires.


<a id="generic-movement-preparation"></a>
## Préparation générique C et endpoints conservés — T172 P44d

rgnPrepareMovementSequence prépare des phases sur les RgnMovementModel communs :
objectif général, endpoint explicite ou query. Le résultat utilise le RgnPlan et
l'unique MovementExecution existants. Le helper natif de préparation est partagé
avec le terminal historique, sans algorithme ou générateur Java/C concurrent.
L'input ne demande aucune géométrie Ground/Volume ; le record historique GroundHost
fournit ici son validateur physique, sans sampling mesh. Le sampler de pose
optionnel réutilise SnapshotPoseHost/HostWorld pour poseFromWorld. [Choix et sources](architecture.md#generic-movement-preparation).

Le plan copie les descripteurs et garde l'adaptateur d'endpoint jusqu'après la
séquence/exécution. Ses callbacks/programmes externes restent hôte-owned et doivent
survivre au plan. Un changement de révision empêche la première commande, même si
l'exécution a déjà été construite ; aucun effet n'est déduit d'un simple dispatch
READY. Les callbacks resolve emploient SourceScope pour work/scratch/latched failures
et leurs tokens expirent après retour. Le résultat donne statut/refus/état natifs,
séparément des erreurs du dispatch.

Le rapport conserve tous les compteurs MovementSequenceStatistics natifs et les
coûts de conversion/fixed owner séparés. Une tentative refusée conserve ses phases
déjà préparées et pics, sans publier de séquence, source/query/cost/duration de
résultat fictifs. rgnPlanMovementPreparation copie ces facts après admission sans
revalidation ni renouvellement de crédits. Les entry points historiques qui ne
produisent pas ce rapport répondent ABSENT. La préparation individuelle et sa
façade restent à auditer ; le résultat de séquence n'en fait pas disparaître le contrat.

ABI **22** : six nouveaux records, tous leurs champs/alignement/taille probed en C
et comparés à FFM. Génération locale : **456 sources Java par OS**, arguments
**52 124 octets**, cap **65 536** inchangé, marge **13 412**. La version stricte
rejette une ancienne bibliothèque avant navigation. Aucune copie SDK ou dépendance
nouvelle ; mêmes arbres et outils réutilisés.

| Scope ciblé final | Windows | Linux |
| --- | ---: | ---: |
| C movement-preparation values/contracts/resources/ownership/consumers | 5/5 | 5/5 |
| C trajectory, cinq catégories | 5/5 | 5/5 |
| C engagement ownership/consumers et ground-contract historique | 3/3 | 3/3 |
| JVM NativeAbi et SampledSearch | 2/2 | 2/2 |

Soit **26 CTests et 4 tâches JVM, 30 contrôles ciblés distincts**. Valeurs : provenance,
statistiques copiées après transfert, token expiré et pose absente puis fournie.
Contrats : query manquante, hasState/statut/refus malformés, collision, refus tardif
avec une phase déjà préparée, métadonnées/dispatch/exception et mutation d'epoch.
Ressources : caps exacts/réduits conversion/retenu/fixed owner, work cumulatif,
phase limit et dépenses/allocations ignorées. Ownership : thread, réentrance,
modèle fermé après capture et refus d'epoch à la première proposition, sans commande.
Consommateurs : séquences déclaratives, trace + déclaration, modèle hôte et endpoint
explicite ; positions intégrées depuis vitesse/accélération de la fixture uniforme,
commandes/reçus jusqu'à arrivée et libération. Les bornes de référence et les poses
ne sont pas une preuve universelle de toute géométrie/corps/physique hôte.

Le premier test d'epoch attendait à tort le refus dans le constructeur ; il est
corrigé pour vérifier la proposition/admission effective et l'absence de commande.
La revue a ensuite raccordé le sampler de pose déjà natif. Ces changements
justifient le nouveau passage ciblé, sans compter deux fois les mêmes catégories.
La probe Windows a révélé la saturation du pipe quand waitFor précédait la lecture.
Son lecteur virtuel draine maintenant en parallèle sous une borne calculée à partir
des records attendus et sous la même échéance de 30 secondes ; dépassement/timeout
ferme les ressources et tue le seul enfant. Pas de fichier, readAllBytes non borné
ou budget produit augmenté. Les sources de ce correctif sont dans l'architecture.

C++ : clang-format épinglé **22.1.8**, write/check sur **546 fichiers**, zéro restant.
Naming ciblé : **10 fichiers**, **6 unités**, aucun diagnostic ou non-parsé,
536 fichiers hors scope. Java : une probe formatée avec tokens/idempotence, aucun
type package-qualified ajouté hors imports. Le fix Java seul n'a pas reconstruit
le natif. Les compilations Java des deux OS doivent se suivre : leurs classes
sont séparées, leur tmp incrémental reste commun. Après compilation explicite sans
nouvelle modification, exclure aussi compileJava/compileBindingContractJava lors
du seul lancement ciblé pour éviter une recompilation liée au changement d'OS.

Commandes : build ciblé rgn_java, rgn_java_movement_preparation_contract,
rgn_java_engagement_contract, rgn_java_trajectory_contract, rgn_java_contract,
rgn_java_profile_layout, rgn_java_abi_mismatch. CTest regex movement-preparation
(cinq), trajectory (cinq), engagement ownership/consumers, ground-contract. JVM :
:rgn-java-bindings:testNativeAbiJava :rgn-java-bindings:testSampledSearchJava,
-x :rgn-java-bindings:generateFfm -x :rgn-java-bindings:buildNative,
--offline --console=plain avec JDK25. Linux garde --project-cache-dir
build/gradle/root/cache. Aucun nouveau test Kernel, Studio/Paper ou profilage :
les algorithmes natifs restent inchangés et aucun gain de performance n'est annoncé.

Stockage après tous les jobs terminés : **66 fichiers inutiles supprimés**
(huit exécutables du lot, 58 sauvegardes de transaction Java), **2 563 300 octets**.
Chemins/parents canoniques non liés, formats PE/ELF/classes et processus contrôlés.
Build contient ensuite **3 671 863 525 octets logiques (3,67 Go)** ; objets,
bibliothèques, probes et outils conservés. Les **115 SVG/folded** et steering.txt
utilisateur gardent leurs SHA256. Aucun nouvel SDK, cache de captures ou archive
brute. Ce lot C est qualifié dans ce périmètre ; la façade Java générique reste
ouverte dans P44d, et le backlog global reste **17/22**.


<a id="java-generic-movement-preparation"></a>
## Préparation générique Java et modèle commun — T172 P44d

La façade expose MovementModel (capture de catalogue, trace native et modèle hôte),
MovementPreparation.Request/Phase/Target, MovementEndpointQueries, les diagnostics
natifs complets et NavigationPlan.preparation après admission. Elle consomme ABI
**22** sans modification C/C++, génération FFM ou reconstruction native ; **456**
fichiers générés par OS et **52 124** octets d'arguments restent inchangés.
[Décisions, complexités et trois sources](architecture.md#java-generic-movement-preparation).

| Scope JVM ciblé | Windows | Linux |
| --- | ---: | ---: |
| GenericPreparation values/contracts/resources/ownership/consumers | 5/5 | 5/5 |
| Trajectory values/boundaries/contracts/resources/consumers | 5/5 | 5/5 |
| EngagementOwnership, MovementCatalogueOwnership, SourceCompositionChain, SampledSearch, NativeAbi | 5/5 | 5/5 |

**30 tâches JVM distinctes passent**, compilations main/contrats comprises dans
le build. Pas de nouveau CTest, campagne Kernel/Studio/Paper ou profilage : aucun
algorithme natif modifié et aucun gain de performance annoncé.

Les cinq nouvelles catégories vérifient : diagnostics/provenance et rapport après
admission ; refus exact, phase tardive partiellement préparée sans séquence, cause
hôte, pose absente/fournie et epoch muté ; plafonds exacts/réduits de wire, conversion,
modèle, séquence, travail et scratch avec erreurs ignorées latched ; fermeture des
entrées/captures, refus de close du propriétaire initial puis libération, thread et
réentrance ; commandes/reçus jusqu'à arrivée/release pour déclarations, trace +
déclaration, modèle hôte et endpoints explicites. Les scopes et scratch expirent.
Un epoch changé après préparation bloque la première proposition sans commande ou
effet ; le dispatch READY ne devient pas un succès d'exécution.

Le validateur de fixture comparait initialement un endpoint cubique flottant par
State.equals. La comparaison utilise maintenant les tolérances position/vitesse
existantes **1e-7**, support/hostState exacts ; aucune tolérance produit n'est changée.
Ce défaut du test avait correctement traversé le callback avec sa cause. La fixture
uniforme intègre vitesse/accélération, sans copier l'état terminal prédit ; elle ne
qualifie pas toute géométrie/corps/physique hôte.

Commandes : :rgn-java-bindings:testGenericPreparation{Values,Contracts,Resources,
Ownership,Consumers}Java, :rgn-java-bindings:testTrajectory{Values,Boundaries,
Contracts,Resources,Consumers}Java, puis testEngagementOwnershipJava,
testMovementCatalogueOwnershipJava, testSourceCompositionChainJava,
testSampledSearchJava et testNativeAbiJava du même module. Gradle JDK25,
--offline --console=plain -x :rgn-java-bindings:generateFfm
-x :rgn-java-bindings:buildNative ; Linux ajoute --project-cache-dir
build/gradle/root/cache. Windows puis Linux séquentiellement, tmp incrémental partagé.
Après compilation explicite inchangée, exclure compileJava/compileBindingContractJava
pour le seul lancement des tests. Aucun SDK copié ni exécutable C retiré reconstruit.

Format Java épinglé : **18 fichiers**, conservation des tokens et idempotence ;
types package-qualified uniquement dans les imports. Aucun C++ modifié, donc pas de
nouvelle campagne de naming/format C++. git diff --check passe.

Après terminaison des jobs : **24 fichiers temporaires retirés**, **269 319 octets**
(23 sauvegardes de transaction Java et le rapport Gradle régénérable), quatre
répertoires devenus vides. Cibles/parents canoniques non liés et non suivis contrôlés.
Build : **3 672 688 379 octets logiques (3,67 Go)** ; objets, bibliothèques, classes,
probes et outils réutilisables conservés. Les **115 SVG/folded** et steering.txt
utilisateur gardent leurs SHA256 ; pas d'archive brute supplémentaire.

Ce terminal est qualifié dans ce périmètre. L'[audit](kernel.md#movement-binding-parity)
conserve préparation individuelle/statistiques, capacités avancées, sampler
indépendant, insertion de modèles communs et richesse du validateur de monde.
Le grand DSL et l'objectif global restent ouverts, compteur **17/22**.


<a id="prepared-movement-transport"></a>
## Préparation/échantillonnage individuels C — T172 P44e

rgnPrepareMovement appelle prepareMovement sur le modèle commun ; le
RgnPreparedMovement résultant possède candidat natif, modèle partagé et
callbacks du monde live. rgnPreparedMovementInspect copie les facts immuables,
rgnPreparedMovementSample appelle sampleMovement sous grants explicites, sans
admission ou effet. BorrowCallbacks/Destroy suivent les owners existants.
[Audit](kernel.md#movement-binding-parity), [choix et sources](architecture.md#prepared-movement-transport).

RgnMovementWorldHost transporte révision/gravité live, validation riche et pose
optionnelle. TrajectoryScope/SourceScope et sampleHostPose sont réutilisés ;
les copies candidat/sample rejoignent movement/wire. Le résultat conserve statut,
refus, candidat optionnel et MovementStatistics, taille fixe de l'owner et check
physique effectivement reçu (source/couverture/refus). Échec : aucun candidat ou
sample de succès inventé. Les ressources épuisées/erreurs ignorées sont latched.
Un sample n'est pas un certificat actualisé du corps ni une autorité.

ABI **23** ; les clients C recompilent. Quatre nouveaux records, tous champs,
tailles et alignements probed C puis comparés à FFM sur les deux OS. **462 Java
générés par OS**, argfile **52 602 octets**, plafond **65 536** inchangé, marge
**12 934**. Ancienne bibliothèque refusée avant navigation ; aucun SDK copié,
téléchargement de sources ou nouvelle dépendance. La façade publique Java du
candidat individuel reste la prochaine action, même si ses stubs sont générés.

| Scope ciblé | Windows | Linux |
| --- | ---: | ---: |
| C prepared-movement values/contracts/resources/ownership/consumers | 5/5 | 5/5 |
| C movement-preparation et trajectory, cinq catégories chacun | 10/10 | 10/10 |
| C movement-model ownership/consumers | 2/2 | 2/2 |
| JVM NativeAbi et GenericPreparation, cinq catégories | 6/6 | 6/6 |

**34 CTests et 12 tâches JVM, soit 46 contrôles distincts**, tous réussis.
Candidat/provenance/diagnostics copiés, scope expiré, refus landing conservé,
couverture endpoints refusée, source retournée incohérente, mutation live,
métadonnées/dispatch/exception, records malformés et pose absente/fournie sont
exercés. Caps work/scratch/handle exacts et réduits, dépense/allocation ignorée,
sample invalide/non fini, erreur de métadonnées puis nouvelle tentative explicite,
thread/réentrance et stubs hôtes conservés sont vérifiés. Fermer un handle de
modèle capturé n'invalide pas le candidat ; le modèle hôte initial refuse close
pendant dépendance, puis se libère après destruction du candidat.

Consommateurs : preview d'une déclaration, trace et modèle hôte, puis sélection
d'une séquence ordinaire avec ces facts et le même modèle. Cette séquence est
préparée/admise à son tour ; les commandes/reçus réels atteignent arrivée/release.
La fixture uniforme intègre vitesse/accélération, sans assigner un terminal prédit.
Ce parcours ne transfère pas une autorité depuis le candidat de preview et ne
qualifie pas toute physique hôte.

Trois attentes initiales des nouvelles fixtures étaient erronées : contact supposé
présent pour un modèle qui ne le prédit pas, coût de sampling réduit au wrapper,
et interpolation imposée à une trace discrète. Les tests respectent maintenant le
contrat natif existant : absence de contact, comptage réel avec cap exact/réduit,
validation aux knots avec sweep, et refus UNSUPPORTED entre ticks. Aucune
interpolation, tolérance ou sécurité produit modifiée pour faire passer les cas.
Les douze régressions C Windows déjà vertes n'ont pas été rejouées après le seul
correctif de fixture ; les cinq nouvelles catégories l'ont été. Pas de double compte.

Commandes : cmake --build build/gradle/products/rgn-java-bindings/native/<OS>
--target rgn_java rgn_java_prepared_movement_contract rgn_java_movement_preparation_contract
rgn_java_trajectory_contract rgn_java_movement_model_contract rgn_java_profile_layout
rgn_java_abi_mismatch --parallel 2. CTest --output-on-failure avec regex
'^rgn[.]java-(prepared-movement-(values|contracts|resources|ownership|consumers)|movement-preparation-(values|contracts|resources|ownership|consumers)|trajectory-(values|boundaries|contracts|resources|consumers)|movement-model-(ownership|consumers))$'.
Génération : :rgn-java-bindings:generateFfm -Prgn.jextract=<chemin absolu outil local>.
JVM : :rgn-java-bindings:testNativeAbiJava et testGenericPreparation{Values,Contracts,
Resources,Ownership,Consumers}Java du même module, --offline --console=plain
-x :rgn-java-bindings:generateFfm -x :rgn-java-bindings:buildNative. Linux garde
--project-cache-dir build/gradle/root/cache. Compilations Java séquentielles par OS.
Aucune campagne générale Kernel/Studio/Paper ni nouveau profil de performance.

Style C++ 22.1.8 write/check : **548 fichiers**, zéro restant. Naming ciblé :
**8 fichiers couverts par 6 unités**, aucun diagnostic/non-parsé ; le contrat
retouché a son contrôle final dédié. Les autres fichiers ne sont pas annoncés
audités. Une probe Java formatée, tokens/idempotence conservés ; git diff --check
passe. Algorithmes du kernel et réglages comportementaux inchangés.

Après tous les jobs terminés : **9 fichiers inutiles retirés**, **4 623 502 octets**
(huit exécutables ciblés et rapport Gradle régénérable), chemins/parents canoniques
non liés et non suivis, formats PE/ELF contrôlés. Build conserve **3 674 197 493
octets logiques (3,67 Go)** ; objets/bibliothèques/outils/probes/classes réutilisables
restent en place. Les **115 SVG/folded** et steering.txt utilisateur conservent
leurs SHA256. Pas d'archive brute. La parité Java individuelle et les autres
écarts avancés restent ouverts ; backlog global **17/22**.


<a id="movement-world-metadata-failure"></a>
## Métadonnées physiques refusées avant callback — T172 P44e

Le test Java de cause a exposé un défaut du nouveau bridge individuel C : après
une exception metadata, le diagnostic était latched mais une révision vide pouvait
encore devenir le snapshot de départ du noyau. La validation hôte était alors
rappelée sur ce candidat invalide, avec une exception secondaire masquant la cause.
Aucun candidat n'était publié, mais ce callback supplémentaire était incorrect.

Le bridge refuse maintenant l'initialisation metadata invalide avant la préparation.
Après une erreur plus tardive, validate/samplePose ne rappellent pas l'hôte. Le
noyau garde ses getters noexcept, algorithmes et budgets ; pas de révision inventée,
retry ou renouvellement. Les [choix de propriété/callback](architecture.md#prepared-movement-transport)
et leurs trois sources restent applicables. Le correctif de frontière est O(1),
sans mémoire retenue supplémentaire ; lectures metadata pures et coûts hôtes exclus.

Les **5 CTests prepared-movement passent par OS**, Windows/Linux : la régression
vérifie metadata manquante/exception/invalide au départ sans travail ni validate,
et erreur à la seconde lecture sans rappel de validate. Les autres catégories
valeurs/ressources/ownership/consommateurs restent vertes. ABI **23** et FFM inchangés ;
seuls rgn_java et rgn_java_prepared_movement_contract reconstruits/reliés.
clang-format 22.1.8 write/check sur 548 fichiers, zéro restant ; naming des deux
fichiers par deux unités, zéro diagnostic/non-parsé. La façade Java et son passage
final sont qualifiés séparément ; ce correctif C ne ferme pas la parité globale.


<a id="java-prepared-movement"></a>
## Candidat individuel Java, physique et diagnostics — T172 P44e

MovementPreparation.prepare(PreparedMovement.Request, MovementWorld) compose
le modèle commun avec requête/contrôles/caps explicites. PreparedMovement expose
inspection native et sampling borné avant admission. Le rapport conserve detail,
refusal, candidat optionnel, check corporel réellement reçu, statistiques, taille
du handle et wire ; Sampling conserve état complet/contact/accélération, détail,
compteurs et cause. Aucun algorithme, certificat du corps ou autorité Java ajouté.
[Décisions et sources](architecture.md#java-prepared-movement), [audit](kernel.md#movement-binding-parity).

Request/Candidate/Sample sont maintenant communs sous MovementModel. Les anciens
records HostMovementModel et le Sample/Coverage de MovementTrajectory sont retirés ;
MovementCoverage est partagé et les consommateurs sont migrés. Les cinq anciens
noms de classe sont absents des sorties main Windows/Linux et des deux JARs.
Recompiler les consommateurs Java après cette migration de noms binaires. Les
capacités et algorithmes natifs ne changent pas ; ABI **23**, FFM **462 fichiers
par OS**, argfile **52 602 octets**, cap **65 536** inchangé, sans régénération.

MovementWorld fournit metadata live, check physique riche et PoseSampler existant.
La validation utilise TrajectoryCall/QueryContext sous cap explicite, avec scopes
et scratch expirés. Les callbacks predict/sample/bounds hôtes ont un diagnostic
borné et protégé, composé avec le sink du candidat. La vraie capsule de stubs est
retenue après fermeture du wrapper de capture, sans catalogue/plan/monde copié.
Une erreur de sélection du sampler (y compris PlanningException) conserve sa cause
et donne CALLBACK_FAILURE + UNAVAILABLE/statistiques nulles : le natif n'a pas été
appelé. Les erreurs metadata initiales/tardives conservent leur cause grâce au
[correctif C séparé](#movement-world-metadata-failure), sans callback physique invalide.

| Scope final distinct | Windows | Linux |
| --- | ---: | ---: |
| JVM PreparedMovement values/contracts/resources/ownership/consumers | 5/5 | 5/5 |
| JVM Trajectory et GenericPreparation, cinq catégories chacun | 10/10 | 10/10 |
| JVM EngagementOwnership, MovementCatalogueOwnership, SourceCompositionChain, NativeAbi | 4/4 | 4/4 |
| C prepared-movement, cinq catégories après le correctif metadata | 5/5 | 5/5 |

**38 tâches JVM et 10 CTests, soit 48 contrôles ciblés distincts**, tous réussis.
Les cinq catégories individuelles ont été rejouées après le dernier correctif
Java de sélection ; les quatorze autres, dont les composants n'ont plus changé,
gardent leur passage précédent. Aucun double compte des reruns.

Valeurs : candidat/provenance/check/statistiques copiés, inspection et sample sans
nouvelle validation. Contrats : landing exact, couverture endpoints READY conservée
comme check mais préparation refusée COVERAGE/UNSUPPORTED, source incohérente,
mutation live, metadata initiale/tardive en erreur sans validate, causes monde et
trois callbacks modèle, pose absente/fournie/erreur et nouveau sample explicite.
Ressources : handle/wire/callback/scratch/work exacts puis réduits séparément,
wire préalable UNAVAILABLE sans travail natif, dépenses/allocations/queries invalides
ignorées latched et scratch expiré. Ownership : thread/non-réentrance, fermeture
entrée/capture, original hôte refusé puis libéré, diagnostic non réinitialisable
pendant callback, nettoyage sur refus et close idempotent.

Consommateurs : preview déclaration, trace et modèle hôte, puis séquence ordinaire
préparée/admise avec ces facts et le même modèle. ExecutionDriver intègre les
vitesses/accélérations, commandes/reçus jusqu'à arrivée et libération ; aucun
terminal prédit assigné comme effet. Le preview survit au plan fermé, sans autorité.
Une trace reste UNSUPPORTED entre ticks et prédit son contact aux knots ; une
déclaration peut ne pas prédire de contact. Fixture : monde vide, corps ponctuel et
dynamique uniforme ; pas de qualification générale de toute physique/forme hôte.

Deux erreurs de branchement du nouveau test ont été corrigées à la compilation :
utilisation d'une méthode absente du pilote et capture d'une variable Java réaffectée.
Le test de cause a ensuite révélé le vrai défaut metadata C décrit séparément.
Le dernier correctif Java isole la sélection hôte du catch de quota wire. Aucun
résultat initialement refusé n'est déclaré réussi sans passage corrigé.

Commandes JVM : :rgn-java-bindings:testPreparedMovement{Values,Contracts,Resources,
Ownership,Consumers}Java, testTrajectory{Values,Boundaries,Contracts,Resources,Consumers}Java,
testGenericPreparation{Values,Contracts,Resources,Ownership,Consumers}Java,
testEngagementOwnershipJava, testMovementCatalogueOwnershipJava,
testSourceCompositionChainJava et testNativeAbiJava du même module. Gradle JDK25
--offline --console=plain -x :rgn-java-bindings:generateFfm
-x :rgn-java-bindings:buildNative ; Linux ajoute --project-cache-dir
build/gradle/root/cache. Compiler Windows puis Linux séquentiellement. Exclure
compileJava/compileBindingContractJava uniquement si aucune source n'a changé
depuis la compilation explicite. Le dernier changement de sélection a recompilé
ses sources, puis rejoué seulement les cinq catégories individuelles par OS.

C : seulement rgn_java et rgn_java_prepared_movement_contract reconstruits/reliés
pour le défaut constaté, cinq CTests par OS. Aucun autre exécutable retiré n'a
été recréé. C++ : clang-format 22.1.8 write/check, 548 fichiers, zéro restant ;
naming des deux fichiers corrigés, deux unités, zéro diagnostic/non-parsé.
Java : **22 fichiers** formatés avec tokens/idempotence, puis les trois retouchés
à nouveau ; types package-qualified seulement dans imports. NaturalCubicContract
est aussi reformatté lors de sa migration d'imports, sans changement de calcul.
Pas de nouvelle campagne Kernel/Studio/Paper ou de performance ; FlameGraph conservé.

Après terminaison des jobs : **252 fichiers retirés**, **1 934 112 octets**
(249 sauvegardes de transaction Java, deux exécutables ciblés et rapport Gradle),
quatre répertoires vides. Chemins/parents canoniques non liés, non suivis et formats
PE/ELF contrôlés. Build : **3 674 937 924 octets logiques (3,67 Go)** ; objets,
bibliothèques, classes, outils et probes réutilisables gardés. Les **115 SVG/folded**
et steering.txt utilisateur conservent leurs SHA256 ; aucune archive brute ou copie SDK.

Le candidat individuel C/Java est raccordé dans ce scope. L'insertion Java de
modèles communs, WorkContext/scratch/sampleInWorld avancés, le sampler indépendant
du builder et les checks riches dans les consommateurs historiques restent dans
l'audit ; l'objectif et le grand DSL restent ouverts, compteur **17/22**.

<a id="movement-snapshot-callback-loans"></a>
## Prêts de callbacks des snapshots C/FFM — T172 P44f

Préalable aux insertions Java communes, qualifié le 12 novembre 2026 : ABI **24**,
trois exports metadata et aucun record nouveau. [Contrat et sources](architecture.md#movement-snapshot-callback-loans).
Les cinq catégories C movement-catalogue (composition/contracts/resources/ownership/publication)
exercent les slots de catalogue et de profil principal/réparation, modèles natifs
sans callbacks, erreurs de hook, indices invalides, thread/réentrance, compteurs
inchangés et fermeture des entrées non sélectionnées. Régressions directes :
movement-model ownership/consumers. **7/7 CTests par OS** Windows/Linux.

**9/9 tâches JVM par OS** : NativeAbi, MovementCatalogueOwnership,
PreparedMovementOwnership, SourceCompositionChain et les cinq MovementCatalogueFfm.
FFM ownership appelle réellement les trois nouveaux exports : il retrouve la
capsule initiale du modèle Java, ferme le catalogue avant le prêt de profil,
vérifie l'index invalide et le refus de fermer l'hôte avant son dernier dépendant.
Total : **32 contrôles ciblés distincts**, tous réussis. Ce n'est pas une
qualification générale de l'insertion Java, encore typée HostMovementModel.

CMake : seules cibles rgn_java, rgn_java_movement_catalogue_contract,
rgn_java_movement_model_contract, rgn_java_profile_layout et rgn_java_abi_mismatch.
CTest --output-on-failure -R '^rgn[.]java-(movement-catalogue-(composition|contracts|resources|ownership|publication)|movement-model-(ownership|consumers))$'.
Gradle : testNativeAbiJava, testMovementCatalogueOwnershipJava,
testPreparedMovementOwnershipJava, testSourceCompositionChainJava,
testMovementCatalogueFfm{Composition,Contracts,Resources,Ownership,Publication}Java
du module rgn-java-bindings, JDK25 --offline --console=plain ; génération locale
jextract puis compilation Windows et Linux séquentielle. Linux emploie
--project-cache-dir build/gradle/root/cache. Génération : **462 Java par OS**,
cap 65536 inchangé, sans copie SDK ni source téléchargée.

C++ : clang-format 22.1.8 write/check, 548 fichiers, zéro restant ; naming ciblé
sur quatre fichiers/trois unités, zéro diagnostic ou fichier non parsé. Java :
un fichier de test formaté avec conservation des tokens et idempotence. Aucun
benchmark/Studio/Paper relancé ; aucune affirmation de performance nouvelle.
Les exécutables de ce composant restent actifs pour la suite directe Java ;
objets, bibliothèques, outils, probes, profils et fixtures restent réutilisés.
Le raccord des racines aux owners Java, les insertions communes et les autres
écarts physiques restent ouverts. Backlog **17/22**, objectif actif.

<a id="java-shared-model-insertion"></a>
## Insertion de modèles communs Java — T172 P44f

U03/U04/U19/U25, ABI24 inchangée : Hosted/HostedMove consomment MovementModel.
[Décisions, ownership et complexités](architecture.md#java-shared-model-insertion).
Qualification ciblée Windows/Linux du 12 novembre 2026 : **15/15 tâches JVM par
OS, soit 30 contrôles distincts**, tous réussis.

Les cinq MovementCatalogue (composition/contracts/resources/ownership/publication)
exercent captures déclarées/traces/hôtes réinsérées, wrappers entrants fermés,
révisions, remplacement des deux anciennes racines, share O(1), sélection vide
ou explicite, configuration principale/réparation dédupliquée et enfant de requête.
HostedMove direct accepte le modèle capturé. Une capture déclarée réinsérée est
opaque : la surcharge de son objectif reste UNSUPPORTED. Comptes Java négatifs/
non représentables refusés avant visite, hook UNSUPPORTED et READY sans capsule
refusés ; les prêts suivants fonctionnent encore. Quotas natifs/wire exacts puis
réduits et compteurs stables gardent leurs tests existants.

Publication recapture chaque modèle d'un catalogue temporaire, le réinsère et
ferme les captures avant les vrais parcours Ground/Volume/mixte, statiques et
réparables. Le modèle hôte de transfert est aussi recapturé ; commandes/reçus
observés consomment ces modèles. La requête et le plan possèdent la capsule
originale, vérifiée directement sans test GC aléatoire ; le profil est fermé avant
l'ouverture réparable. GenericPreparationConsumers réinsère une trace discrète,
ferme le modèle entrant et le catalogue, puis prépare/exécute ses ticks avec le
modèle recapturé et le pilote physique existant. Aucune interpolation inventée.

Régressions directes : SourceCompositionChain/HostJourney/HostRefusals,
PreparedMovementOwnership, GenericPreparationOwnership/Consumers,
SteeringPhaseRegistryRealization/Continuation et MovementSourceOwnership/Publication.
Ce dernier vérifie que le contexte source conserve sa racine disponible après
fermeture du catalogue, même quand le profil n'utilise pas cette entrée, puis
vide ses racines après close. Les diagnostics conservés ne gardent pas le
snapshot de setup transféré. Le relais NativeHostMovementModel.handle spécifique,
devenu inutilisé, est supprimé ; l'accès commun reste unique.

Trois erreurs de fixture ont été révélées et corrigées sans relâcher le moteur :
révision de réparation égale à l'effective, requête de profil réparable dépourvue
de sa révision de réparation, et deux déclarations différentes assignées à la
même identité/révision. Le profil du catalogue dérivé reçoit aussi sa vraie version.
Deux raccords de compilation initiaux (signature steering et insertion d'une
affectation dans la mauvaise portée) ont été corrigés avant les passages ci-dessus.

Gradle : testMovementCatalogue{Composition,Contracts,Resources,Ownership,Publication}Java,
testSourceComposition{Chain,HostJourney,HostRefusals}Java,
testPreparedMovementOwnershipJava, testGenericPreparation{Ownership,Consumers}Java,
testSteeringPhaseRegistry{Realization,Continuation}Java,
testMovementSource{Ownership,Publication}Java, module rgn-java-bindings.
JDK25 --offline --console=plain -x :rgn-java-bindings:generateFfm
-x :rgn-java-bindings:buildNative ; Linux ajoute --project-cache-dir
build/gradle/root/cache. Compilation Windows puis Linux séquentielle.
**18 fichiers Java** formatés avec clang-format22, tokens conservés/idempotence.
Pas de génération ABI, reconstruction C, campagne générale Kernel/Studio/Paper
ou nouvelle mesure de performance. Objets/bibliothèques/classes/outils réutilisés.

Le lot d'insertion est raccordé dans ce périmètre. WorkContext/scratch/sampleInWorld,
sampler indépendant du builder et checks riches historiques restent ouverts ;
le grand DSL et l'objectif restent actifs, compteur **17/22**.

Après terminaison des jobs : **67 fichiers retirés**, **4 159 435 octets**
(62 sauvegardes de transaction Java, quatre exécutables C inactifs et rapport
Gradle), quatre répertoires vides. Chemins/parents canoniques non liés,
non suivis et PE/ELF vérifiés ; objets/bibliothèques/probes restent réutilisables.
Build : **3 676 327 029 octets logiques (3,68 Go)**, sans SDK copié ou archive brute.
Les **115 SVG/folded** de build et steering.txt utilisateur conservent leurs SHA256.
Les consommateurs Java doivent recompiler : les records Hosted/HostedMove ont
un paramètre MovementModel commun ; aucune couche d'alias binaire historique.

<a id="host-model-physical-context"></a>
## Crédits/scratch et monde des modèles C/Java — T172 P44g

Qualification ciblée Windows/Linux du 12 novembre 2026. ABI **25** : signatures
physiques vers token réel, champ optionnel evaluateInWorld et exports metadata/pose.
Les probes C/FFM contrôlent taille, alignement et tous les offsets de définition,
y compris le champ ajouté ; refus de l'ABI incompatible avant navigation.
[Décisions, sources et limites](architecture.md#host-model-physical-context).

| Scope | Windows | Linux |
| --- | --- | --- |
| C prepared-movement, cinq catégories enrichies | 5/5 | 5/5 |
| C movement-model ownership/consumers | 2/2 | 2/2 |
| C movement-preparation ownership/consumers | 2/2 | 2/2 |
| C movement-catalogue ownership, composition host-table | 2/2 | 2/2 |
| JVM PreparedMovement, cinq catégories enrichies | 5/5 | 5/5 |
| JVM neuf régressions directes ci-dessous | 9/9 | 9/9 |

**11 CTests + 14 tâches JVM par OS, soit 50 contrôles distincts**, tous réussis.
Les cinq catégories C ont été rejouées après la précision finale de fallback ;
aucun double compte des passages répétés. Les cinq catégories couvrent :

- Valeurs : metadata cohérentes, vraie pose intérieure 77 distincte du sample
  autonome, pose absente explicitement UNSUPPORTED et fallback C sans hook monde.
- Contrats : temps de pose invalide ignoré refusé, changement de révision pendant
  query refusé STALE, refus/causes des callbacks historiques conservés.
- Ressources : consume dans le vrai contexte vérifié sans double facturation ;
  scratch réel dans predict/sample/bounds, grants exacts, allocation/overspend
  ignorés empêchant READY. C teste aussi un octet scratch manquant.
- Ownership : token, contexte, monde et segments expirés après retour ; mauvais
  thread sans corruption du propriétaire, racines après fermeture/refus et scopes
  de validation parent inaccessibles pendant le callback du modèle.
- Consommateurs : candidat preview, préparation/admission et commandes/reçus du
  pilote physique, plus parcours hôtes statiques/réparables Ground/Volume/mixte
  via les régressions. Aucun terminal prédit assigné comme effet physique.

JVM : testPreparedMovement{Values,Contracts,Resources,Ownership,Consumers}Java,
testNativeAbiJava, testTrajectoryConsumersJava, testEngagementOwnershipJava,
testSourceComposition{HostJourney,HostRefusals}Java,
testGenericPreparation{Ownership,Consumers}Java,
testMovementCatalogue{Ownership,Publication}Java, module rgn-java-bindings.
Gradle JDK25 --offline --console=plain, génération locale jextract25 puis
-x :rgn-java-bindings:generateFfm -x :rgn-java-bindings:buildNative.
Linux ajoute --project-cache-dir build/gradle/root/cache ; compilation Windows
puis Linux séquentielle. Compile tasks exclues seulement après compilation
explicite inchangée. Génération : 462 Java par OS, cap65536 inchangé, aucun SDK copié.

CMake : seulement rgn_java, contrats prepared_movement/movement_model/
movement_preparation/movement_catalogue/source_composition, profile_layout et
abi_mismatch. CTest filtre prepared-movement cinq catégories,
movement-model et movement-preparation ownership/consumers,
movement-catalogue ownership et composition-host-table. Aucun test hors scope
ou exécutable retiré recréé comme effet d'un changement Java.

C++ : clang-format22.1.8 write/check, 548 fichiers, zéro restant ; naming huit
fichiers/sept unités, zéro diagnostic/non-parsé, puis les deux modifiés à nouveau.
Java : 13 fichiers formatés, tokens conservés/idempotence ; imports vérifiés.
Les occurrences rgn.seek/rgn.natural-cubic étaient des clés conformes, conservées.
Un défaut de compilation initial (retour enum/uint de lambda) a été corrigé par
un type RgnStatus explicite. La revue a resserré le prêt monde au seul hook
world-aware, avec test de fallback. Les algorithmes de smoothing n'ont pas changé ;
leur fixture a seulement migré la signature/facturation, sans campagne générale.
Aucun profil de performance nouveau, Studio/Paper relancé ou qualification globale.

La vue monde reste limitée à l'observation/pose du candidat, sans validation
arbitraire depuis le modèle. Sampler indépendant du builder et checks riches
historiques restent ouverts. Grand DSL/objectif actifs, backlog **17/22**.
Les consommateurs C et Java doivent recompiler/migrer : available/used et
Result.work des modèles ont disparu, au profit du contexte natif unique.

Après terminaison de tous les jobs, **10 exécutables de test inactifs supprimés**,
**9 656 437 octets** récupérés, sans suppression récursive de répertoire.
Chemins/parents canoniques non liés, fichiers non suivis et signatures PE/ELF
contrôlés. Objets, bibliothèques, probes, générations, classes et outils gardés.
Build : **3 677 206 393 octets logiques (3,68 Go)** ; aucun SDK copié/rapport brut
cumulé. Les **115 SVG/folded** de build et steering.txt utilisateur gardent leurs SHA256.

<a id="jni-movement-foundation"></a>
## Preuve JNI directe sur les mouvements — T172 P45

L'autorisation de refaire le binding et la [décision sourcée](architecture.md#jni-binding-refoundation)
conduisent à éprouver le cas qui bloquait P44h : un MovementPoseSampler Java
retenu par le vrai MovementBuilder C++ partagé. Aucun algorithme Java, ABI C
ou appel FFM dans cette preuve. Le produit public reste FFM/ABI25 ; l'essai ABI26
non qualifié est sauvegardé dans le stash local
`b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c`, sans réapplication automatique.

Le source set jniFoundation est isolé. javac -h génère les signatures ; CMake
consomme le package kernel configuré et l'archive retenue, sans SDK copié.
Seuls rgn_kernel et rgn_jni_foundation sont construits, aucun ancien test relinké.
Le banc n'appartient ni au JAR livré, ni aux tâches assemble/check/package.
Ses limites de mouvement et son monde vide sont des données de fixture.

```text
./gradlew :rgn-java-bindings:testJniFoundation --console=plain --no-daemon -Prgn.jobs=2
```

Windows : gradlew.bat, JDK25 local et PATH du MinGW configuré. Linux/WSL :
JDK25, `--project-cache-dir build/gradle/root/cache`. Compilations Java séquentielles
Windows puis Linux ; GCC13.1.0/MinGW et GCC13.3.0/Linux, C++20. Aucun jextract.
Les tâches testJniFoundationValues/Ownership/Errors/Resources/Scopes sont aussi
sélectionnables séparément. JVM : -Xcheck:jni et native access explicite.

**5/5 catégories par OS, 10/10 validations ciblées, sans avertissement JNI :**

- Valeurs/replay : préparation et échantillonnage natifs aux endpoints/intérieur,
  courbe cubique, vitesse et identités de pose 64 bits conservées.
- Possession : captures partageant un adaptateur après fermeture de l'entrée ;
  dernier propriétaire libérant les références JNI, close répété/handle fermé.
- Erreurs : même Throwable Java réémis après nettoyage natif ; refus d'identité
  aux endpoints, temps NaN et callback nul.
- Ressources : budget exact accepté, un crédit/un octet de moins refusés ;
  scratch natif compté/borné et refus consume/allocation ignorés conservés.
  Chunks et metadata PMR inclus, allocations VM exclues.
- Scopes : vues expirées, mauvais thread, close/réentrance pendant callback ;
  gardes Java et tokens natifs vérifiés séparément par un bypass de test remainingWork.

Le premier essai ressource fabriquait une exception Java pour un quota natif
épuisé. Corrigé : allocation nullable et statut natif mémorisé, distinct de la
véritable exception hôte. Le scope entier a ensuite repassé sur les deux OS,
sans augmenter les budgets pour contourner le refus.

Formatage C++22.1.8 write/check : **549/549 conformes**. Naming : une unité et sept
headers propres parsés, zéro diagnostic, aucun fichier modifié non parsé.
Les **541 autres fichiers**, hors scope de cette DB, ne sont pas déclarés audités.
Deux Java formatés, tokens conservés et idempotence vérifiée ; steering.txt préservé.

**Limites.** Fixture de calcul en espace vide : pas de certification physique,
contacts/commandes, parité globale, Studio/Paper ou nouvelle performance.
Handles privés confinés et close déterministe ; cycles, worker natif/arrêt JVM,
quotas retenus de création et API publique restent à qualifier. Les accès scratch
par JNI sont une sonde de sûreté, pas une API de buffers à haut débit. Aucune
comparaison CPU/RSS JNI/FFM. Les 8 min 46 s Linux incluent CMake/IO WSL et rebuild
du kernel après restauration des timestamps ; ce n'est pas un coût d'appel JNI.

Les deux arbres JNI retenus totalisent **4 400 213 octets** (Windows 2 747 219,
Linux 1 652 994), objets/bibliothèques/configuration compris. Pas de rapport brut
ou archive de preuve ajouté. Backlog **17/22**, migration et parité encore ouvertes.

<a id="jni-common-support"></a>
## Support JNI commun et retrait des protocoles de fixture — T172 P46

**Contexte et choix.** Le [graphe de dépendances](architecture.md#jni-common-support)
interdit de déplacer le seul handle du modèle sans ses captures/consommateurs.
Le support commun est donc réalisé avant ce raccord public. Les six sources/
headers C++ et deux classes Java sont sous src/main ; le banc les consomme et
supprime ses anciens propriétaires/contextes. Il n'y a pas de nouvel algorithme
Java ou de prêt temporaire RgnMovementModel. Le produit public reste FFM/ABI25.

NativeOwner centralise fermeture, thread et appel engagé. Call conserve la
première exception Java après promotion hors frame locale ; le garde des valeurs
permet les appels purs dans un callback, sans second propriétaire ou diagnostic
remplacé. Les opérations propriétaires restent non réentrantes. GlobalReference
garde JavaVM, obtient JNIEnv à la libération et peut attacher temporairement un
worker pour le seul nettoyage. Aucun callback métier n'est déclenché au destructeur.

QueryScope transmet le WorkContext réel, compte aussi la metadata PMR et mémorise
les refus. Son identité ne reboucle pas ; suspension/reprise partage les crédits.
NativeQueryContext conserve l'API mémoire MemorySegment/Arena, sans Linker ou
accès JNI par octet. L'arena ferme les vues avant que le C++ libère le scratch.
Une exception technique de quota n'est absorbée qu'avec un refus natif réel ;
une autre exception hôte garde son identité, même après un refus de crédits.
Après tout refus mémorisé, une nouvelle allocation ne contacte plus l'upstream.

**Qualification finale : 5/5 catégories par OS, 10/10 validations ciblées.**
Même tâche Gradle testJniFoundation et JVM -Xcheck:jni. Le kernel inchangé a
réutilisé configuration/archive ; -x :rgn-kernel:configureNative évite sa génération
globale inutile ici. Aucun ancien exécutable, FFM, SDK, Studio ou Paper reconstruit.
Compilation Java Windows puis Linux, jamais concurrente.

- Valeurs : vrais prepareMovement/sampleMovement et replay du sampler ; appels
  de valeur JNI imbriqués autorisés, erreur de valeur interceptable et réentrance
  d'opération propriétaire refusée sans invalider le contexte.
- Possession : captures après fermeture d'entrée, dernière référence libérée,
  refus fermé/thread/engagé ; nettoyage de référence JNI sur worker temporairement attaché.
- Erreurs : identité exacte du Throwable après PopLocalFrame, absence de mélange
  avec les refus natifs, null/NaN/endpoints ; 10 000 frames locales libérées.
- Ressources : budget exact/moins un, opérations typées et copie bulk sur le vrai
  scratch, refus ignorés conservés ; après crédits refusés, pic scratch nul.
- Scopes : contextes, slices et ByteBuffer dérivés expirés, mauvais thread rejeté
  par les vues mémoire et par les tokens natifs ; scopes imbriqués sous suspension
  avec même WorkBudget, sans remise à zéro.

Formatter C++22.1.8 write/check : **555/555 conformes**. Naming : quatre unités et
dix headers réellement parsés, zéro diagnostic ; aucun source modifié non parsé,
**541 autres fichiers hors scope**. Le premier contrôle, lancé trop tôt pendant
la régénération javac, voyait deux symboles JNI sans leurs déclarations ; le
contrôle final séquentiel sur les headers générés passe, sans renommer ces symboles
imposés. Quatre Java formatés, tokens/idempotence contrôlés. steering.txt préservé.

**Limites et suite.** Le support est intégré au banc, pas encore aux API publiques
du produit. Pas de qualification globale, ni comparaison CPU/RSS ou gain chiffré.
VM vivante requise jusqu'à libération des références ; les échecs catastrophiques
d'attachement/arrêt VM ne sont pas qualifiés. Les quotas retenus de factory,
publication atomique des peers Java en cas d'OOM, cycles et graphe public complet
restent à résoudre dans le raccord réel. La factory privée de fixture retournant
un entier avant construction du peer Java ne doit pas être reprise en production.

Arbres JNI retenus : **5 939 995 octets** (Windows 3 576 915, Linux 2 363 080),
objets/bibliothèques/configuration inclus ; pas d'archive brute ajoutée.
Les temps finaux 9 s Windows/24 s Linux sont des temps de build/test, pas de
performance d'appel JNI. Backlog **17/22**, migration P46 toujours ouverte.


<a id="jni-public-values"></a>
## Premier raccord public JNI : valeurs et chargement — T172 P46

**Contexte.** Les valeurs et le chargeur étaient une dépendance FFM des callbacks
que le futur raccord de propriétaires doit supprimer. Le [choix et ses sources](architecture.md#jni-public-values)
précèdent le code dans objectif.md. La bibliothèque rgn_java unique conserve les
autres familles C/FFM pendant leur migration ; ABI C25 inchangée, JNI revision1.

**Qualification ciblée du 12 novembre 2026 : 16/16 Windows + 16/16 Linux.**
Toutes les tâches JVM utilisent -Xcheck:jni. Les noms ci-dessous sont préfixés
:rgn-java-bindings: ; aucune campagne générale n'a été lancée.

| Famille | Tâches et comportement |
|---|---|
| Géométrie, cinq catégories | testGeometryValues{Vectors,Bounds,Frames,Contracts,Consumers}Java : scalaires/limites, enveloppes, six axes/repères/settings, refus et consommateurs physiques existants |
| Rotations, quatre catégories | testRotation{Axes,Values,Wire,Placements}Java : cardinales exactes/quaternions, valeurs/refus, régression C encore active et placements mixtes/régionaux |
| Contrôles, trois catégories | testPlanarControls{Frames,Diagnostics,Wire}Java : axes/reconstruction, refus/neutralité et compatibilité C encore active |
| Isolation publique | testJniValueIsolationJava : un ClassLoader séparé interdit rgn.internal.ffm.*, puis charge JNI et appelle les vraies valeurs publiques ; zéro tentative FFM |
| Runtime/ABI/package | testBindingRuntimeJava, testNativeAbiJava, testBindingRuntimePackage : chargement canonique/concurrent, états et contrôles, layouts C25, DLL incompatible refusée, package installé sous recherche de bibliothèques isolée |

JDK Windows Temurin25.0.3+9, MinGW CLion2025.3 ; Linux OpenJDK25 sous Ubuntu/WSL.
Même liste de 16 tâches dans tools/test/DEVELOPMENT.md, Windows puis Linux :
`gradlew.bat <tâches> -x :rgn-kernel:configureNative --console=plain --no-daemon '-Prgn.jobs=2'`
et `./gradlew <tâches> -x :rgn-kernel:configureNative --console=plain --no-daemon --project-cache-dir build/gradle/root/cache '-Prgn.jobs=2'`.
Dans les deux cas, propriété rgn.jextract vers les outils25 locaux déjà présents
sous build/gradle/products/rgn-kernel/binding-probe/tools/<windows|linux>/jextract-25.
L'exclusion de configuration kernel réutilise son archive/configuration vérifiée ;
ne pas l'appliquer à une modification du kernel. JAVA_HOME et le chemin MinGW sont
explicites dans les commandes Windows ; aucun téléchargement ni SDK copié.

buildProduct kernel : aucun travail natif. Premier buildProduct binding : huit
unités JNI et 64 transporteurs C, puis deux probes ABI seulement. Les anciens
exécutables Kernel/Studio n'ont pas été recréés. Les probes de parité hors scope
n'ont pas été exécutées. Le package fixe de chaque OS est réutilisé, bibliothèque
strippée et licences conservées ; l'arbre natif garde ses symboles de développement.
Les temps Gradle (3min05 Windows, 10min39 Linux) incluent compilation/IO, sans
interprétation en performance d'appel. Linux avertit sur la tentative délibérée
de System.load(JAR) de BindingPackageContract.rejectBinary ; ce refus fait partie
du test de binaire invalide, pas du chargement du .so qualifié ensuite.

C++ formatter22.1.8 write puis check : **562/562 conformes**. Naming22 : huit
unités, 23 fichiers couverts, zéro diagnostic et **aucun fichier JNI du lot non
parsé**. Les 539 autres fichiers de l'inventaire sont hors base ciblée ; aucune
revue globale n'est déduite. Vue compile_commands réutilisable limitée à128KiB,
aucune archive de résultats. Java : 12 fichiers, tokens conservés et idempotence.
JAR Windows3 081 811 octets ; Linux3 080 835 ; sept classes internal/jni chacune,
aucune classe GeometryOperations/PlanarControlsWire/downcall retiré. Le dossier
transport/controls vide est retiré. steering.txt utilisateur garde son empreinte
611e43b7e3431198402d001069d207b261fe963e78d66bcf9c530bc280428bae hors staging.

**Utilisation actuelle.** :rgn-java-bindings:packageBinding génère d'abord les
headers javac puis la bibliothèque et le paquet. Un appel CMake direct exige
RGN_JAVA_HOME et RGN_JNI_HEADERS correspondants ; Gradle les fournit depuis le JDK
et le source set compilés. buildNative garde son sens de campagne entière et les
commandes anciennes ci-dessus restent des preuves liées à leurs anciens commits,
pas des consignes pour répéter des campagnes. Le parcours courant Java dépend de
buildProduct, avec probes explicites seulement si demandées.

**Limites et suite.** Ce lot ne valide que les valeurs, le chargement et leurs
régressions directes. Modèles/candidats, catalogues/profils, contextes/agents,
plans/sessions et engagements doivent être migrés comme graphe de propriétaires
fermé. Sampler indépendant PUBLIC et checks physiques riches restent ouverts.
Aucune parité JNI globale, qualification serveur/Studio ou gain CPU/RSS annoncé ;
backlog inchangé **17/22**, P46 et objectif actifs.


<a id="owned-movement-allocation"></a>
## Allocation commune modèle/sampler avant fermeture JNI — T172 P46

**Contexte.** L'[audit des captures](architecture.md#jni-common-support) nécessite
une vraie ressource native possédée, sans taille privée estimée par le binding.
Le [contrat C++ et ses trois sources](kernel.md#owned-movement-allocation) ajoutent
l'overload MovementBuilder avec PMR possédé et promeuvent l'allocateur existant
au support public, sans deuxième interpréteur ni nouveau protocole C transitoire.

**Qualification ciblée : 9/9 Windows et 9/9 Linux, 18/18 au total.**
Cinq catégories `rgn.movement-allocation-{composition,resources,lifetime,failures,consumers}` :

- Composition : mêmes prédiction/courbe/objectifs via allocation standard et PMR,
  vrai sampler indépendant et aucune exécution de callback pendant création.
- Ressources : octets réels modèle/contrôle, limite exacte et un octet en dessous,
  refus d'un deuxième modèle au cap, réutilisation sans augmentation, cap commun
  sampler/modèle et récupération complète après tentative refusée.
- Durée de vie : captures survivantes après fermeture des entrées ; sampler détruit
  exactement au dernier propriétaire fort ; ressource et contrôles conservés jusqu'à
  la dernière référence faible, puis zéro octet demandé restant dans l'upstream suivi.
- Échecs : settings/pose owners invalides avant allocation, ressource absente refusée,
  OOM upstream distinct du quota, exception PMR personnalisée contenue par noexcept,
  callback réel en échec traité par la préparation native commune.
- Consommateurs : vrai catalogue retenant le modèle ; fermeture catalogue/entrées/
  sampler/builder d'origine, préparation et replay via le modèle capturé ; obstacle
  et source périmée restent refusés. Le monde de fixture déclare gravité nulle,
  absence de contacts et enveloppe conservatrice du corps, sans qualification hôte générale.

Régressions directes : rgn.movement-validity, rgn.movement-world-pose,
rgn.catalogue-resources et rgn.profile-resources. Seuls les quatre exécutables
rgn.movement-allocation-contracts, rgn.movement-contracts, rgn.catalogue-contracts,
rgn.profile-contracts sont construits dans les arbres kernel existants, avec leurs
objets/libs nécessaires. Aucune campagne entière, SDK copié ou binaire Studio/Paper.

Commandes CMake identiques sur chaque OS : `cmake -S modules/rgn-kernel -B <arbre>` ;
`cmake --build <arbre> --target rgn.movement-allocation-contracts rgn.movement-contracts rgn.catalogue-contracts rgn.profile-contracts --parallel 2` ;
`ctest --test-dir <arbre> --output-on-failure -R '^rgn[.](movement-allocation-(composition|resources|lifetime|failures|consumers)|movement-(validity|world-pose)|catalogue-resources|profile-resources)$'`.
Arbres build/gradle/products/rgn-kernel/native/Windows et /Linux ; Windows conserve
CMake et MinGW configurés dans le cache, PATH compilateur explicite. Depuis
PowerShell vers WSL, le filtre est transmis comme argument structuré de subprocess,
sans réinterprétation shell des parenthèses. Le premier appel shell a échoué avant
tout démarrage de test ; l'appel structuré ci-dessus passe les neuf catégories.

Formatter clang-format22.1.8 write puis check : **563/563 conformes**. La première
passe s'est arrêtée sur le chemin suivi supprimé du header ; déplacement enregistré
dans l'index puis passe complète réussie. Naming22 sur bases existantes : quinze
unités produit/76 fichiers couverts, puis nouvelle unité de test/11 couverts ;
zéro diagnostic et aucun fichier modifié non parsé. Le reste de l'inventaire est
hors base de chaque passe (487 et 552 fichiers) ; aucune revue globale déduite.
Deux petites vues compile_commands bornées à128KiB chacune, sans archive brute.

L'audit mécanique confirme quatorze consommateurs sans changement de calcul :
uniquement include, qualification et espaces. La logique d'allocation reste dans
declaration.cpp. L'ancien header privé est retiré ; CMake installe son propriétaire
public. Le dossier src/support garde binary_cost.h et n'est donc pas vide.
steering.txt utilisateur et foxglove sont préservés hors staging.

**Limites.** Contrôleur du quota, allocateur, état hôte/VM et scratch sont distingués
du cap payload décrit dans le contrat. Un PMR partagé n'est pas rendu thread-safe.
Pas de nouvelle preuve Java/JNI, acte physique publié ou performance CPU/RSS.
Le sampler public Java, les checks physiques riches et les propriétaires du graphe
restent à porter ; ABI C25/JNI1 et backlog **17/22** inchangés, objectif actif.


<a id="jni-model-adapters"></a>
## Vrais modèles hôtes et sampler dans le banc JNI — T172 P46

**Contexte.** Les [adaptateurs de modèles](architecture.md#jni-model-adapters)
remplacent l'ancien Pose spécifique de fixture. Ils appellent les contrats C++
réels avec les valeurs publiques Java et le [PMR possédé](kernel.md#owned-movement-allocation).
L'interface Java MovementPoseSampler et ses données sont raccordées à ce composant ;
le terminal public de création et la fermeture du graphe restent à porter.

**Version finale : 5/5 Windows et 5/5 Linux, dix validations ciblées.**
:rgn-java-bindings:testJniFoundation exécute cinq catégories sous -Xcheck:jni :

| Catégorie | Preuve réelle du composant |
|---|---|
| values | Request complet, révisions, support présent zéro/absence, IDs/body/extension à bit haut ; cubic natif avec sampler ; HostModel linéaire hôte, Program/Candidate/Sample/Bounds, contexte monde live, cubic/advance/retarget |
| ownership | Partages natifs survivant aux façades fermées, références libérées au dernier propriétaire ; trois GlobalReference par sampler, quatre par HostModel indépendamment du nombre de captures ; nettoyage sur worker attaché temporairement |
| errors | Throwable original après frame locale, incohérence d'endpoint, temps NaN, null, sample non fini ; refus physique stale/missing-data/exception ignorés restent finaux ; exception de capacité noexcept conservée ; constructeur Java OOME avec rollback sans racine perdue |
| resources | Grant de travail exact et un crédit en dessous pour sampler et hôte ; scratch/bulk/alignement/vues ; refus ignorés mémorisés, aucune allocation après grant refusé ; cap natif sampler/modèle exact puis un octet en dessous/zéro et aucune référence perdue |
| scopes | Réentrance/fermeture en callback et mauvais thread refusés ; scopes imbriqués sous le même grant ; QueryContext/MemorySegment/ByteBuffer/MovementWorld.View expirés ; thread virtuel suspendu entre 32 étapes pour les deux types de modèles |

Le monde de fixture est vide avec un service de pose déterministe et contrôle de
révision ; ses modes de faute restent exclusivement dans le test. Le mouvement
linéaire Java est un modèle fourni par l'hôte de test, pas un algorithme du binding.
Aucune validation d'actuation, de corps/contact générique ou d'API publique complète
ne découle de ces dix catégories. Le test virtuel ne prétend pas forcer chaque
migration de carrier possible. Une revue a remplacé l'identité std::thread::id
initiale avant ces résultats finaux ; les anciens passages ne sont pas recomptés.

Commandes Windows, JDK Temurin25.0.3+9 et MinGW CLion2025.3 sur PATH explicite :
`gradlew.bat :rgn-java-bindings:testJniFoundation -x :rgn-kernel:configureNative --console=plain --no-daemon '-Prgn.jobs=2' '-Prgn.jextract=<outil Windows25 local>'`.
Linux : même tâche/propriétés sous OpenJDK25, ./gradlew avec
`--project-cache-dir build/gradle/root/cache` et l'outil jextract25 Linux retenu.
Les outils sont sous build/gradle/products/rgn-kernel/binding-probe/tools/<windows|linux>/jextract-25.
Compilation Java Windows puis Linux, jamais simultanée. Main javac -h précède
la compilation de la fixture ; ses classes consomment main.output, sans support
copié. Les répertoires javac de fixture contiennent seulement rgn_jni_Foundation.h
sur les deux OS, et aucune classe Foundation$Pose/support parallèle n'est conservée.

Kernel retenu : ninja aucun travail. Seul target natif rgn_jni_foundation ;
aucun transporteur C, ancien exécutable ou campagne générale construit. generateFfm
et generateNativeCompatibility restent UP-TO-DATE (ABI C25/JNI1 inchangés).
Version finale : Gradle26s Windows, 3min24 Linux, incluant compilation/IO ; aucune
interprétation en performance JNI. Pinned clang-format22.1.8 : **569/569 conformes**.
Six Java formatés LLVM/Java4/100 avec tokens conservés et idempotence. Naming22,
base réelle du banc Linux : neuf unités, 26 fichiers couverts, zéro diagnostic,
aucun C++ du lot non parsé ; 543 autres fichiers hors base ciblée. Aucun audit global.

Arbres de preuve réutilisés : Windows6 375 409 octets, Linux2 808 518, total
**9 183 927 octets**, objets/bibliothèque/configuration compris. Aucun SDK copié,
rapport brut archivé ou output runtime implicite. Les huit exécutables des quatre
tests natifs du lot précédent, désormais inactifs, sont retirés après contrôle
canonique/absence de reparse point/non-suivis/non-exécution : **87 236 623 octets
libérés**. Objets/libs/outils conservés pour relink ciblé futur. Aucun arbre de
travail, source utilisateur, fixture/profilage retenu ou licence supprimé.

**Suite.** Migrer les vrais propriétaires modèles/candidats/catalogues/profils/
contextes/plans/sessions/engagements et leurs consommateurs ensemble. Les racines
Java historiques et codecs C encore consommés n'ont pas été cachés par une
passerelle ; leur retrait reste requis. Le grand DSL, sampler public et checks
physiques riches restent ouverts. Backlog **17/22**, P46 et objectif actifs.

<a id="common-movement-description"></a>
## Déclaration de mouvement commune au binding

T172 P46, U03/U14/U25 : MovementDescription est maintenant le record commun de
rgn.movement. Le catalogue ne possède plus un type de déclaration imbriqué alors
que création autonome et catalogue consomment les mêmes paramètres. Les champs,
optionnels et validations null restent identiques ; les règles numériques sont
celles du kernel. MovementCatalogue.Declared/EntryInfo et le codec encore actif
consomment ce record. Les quatre contrats de préparation/source/catalogue sont
migrés ; aucun alias de l'ancien type n'est conservé.

Les cinq catégories publiques MovementCatalogue{Composition,Contracts,Resources,
Ownership,Publication}Java passent sur Windows et Linux, **10/10** contrôles,
avec compilation de tous leurs consommateurs Java. Il s'agit d'une extraction
de données commune, sans changement d'ABI C25/JNI1, ni de l'algorithme natif.
Pas de campagne noyau, Studio ou Paper. Le choix et les alternatives appartiennent
à l'[architecture des propriétaires JNI](architecture.md#jni-movement-owners).

<a id="jni-movement-owners"></a>
## Modèles et préparation JNI possédés

T172 P46, [architecture et limites](architecture.md#jni-movement-owners).
Les vrais propriétaires main NativeModel/NativePrepared et leur World/Trajectory
raccordent création, partage, préparation, inspection et replay aux contrats C++.
Le terminal reste interne pendant la fermeture du graphe public : aucune factory
publique historique n'est basculée vers un owner que ses consumers ne savent
pas encore capturer. P46, le grand DSL et la parité restent ouverts.

Scope avant exécution : cinq catégories testJniModelOwners{Creation,Captures,
Physics,Resources,Diagnostics}Java ; cinq MovementCatalogue pour le record commun ;
FoundationErrors/Scopes pour Call et Dispatch. Windows puis Linux, -Xcheck:jni.
Aucun nouveau factory natif de fixture : tests des owners main, résultats et monde
publics ; pas de C DTO pour les calculs. La physique du témoin reste un mouvement
uniforme dans un monde ponctuel vide, plus réponses de refus/coverage/source
contrôlées ; cela ne qualifie pas les hitboxes ou l'actuation d'un jeu.

Les catégories couvrent :

- Création déclarative, callback hôte et trace réelle de deux ticks, validations
  numériques natives, coûts/priorités/extension et identités 64 bits conservés.
- Captures après fermeture des deux sources, confinement, reentry/close refusés,
  vues et mémoire expirées, thread virtuel suspendu entre ses replays.
- Physique : sample/bounds/boundary réels, collision et endpoints insuffisants,
  monde live stale, faits d'inspection immuables ; pose indépendante et provider
  du monde capturé une fois, contexte physique imbriqué du modèle hôte. Les
  getters du parent suspendu sont refusés aussi, via la même QueryScope native.
- Quotas natifs : peer exact/un octet court, modèle hôte exact/un octet court,
  travail exact/un crédit court, zéro travail de création/sampling, scratch de
  trace nul. Aucun quota élargi pour faire passer un témoin.
- Diagnostics : première cause hôte conservée dans Result/Sampling avec travail,
  succès suivant indépendant, work/scratch ignorés mémorisés, query invalide
  ignorée et metadata hôte en erreur. Les refus de pose réutilisent le mapping
  de callback existant, y compris COLLISION vers REFUSED, sans table parallèle.

La publication transactionnelle utilise le support publishPeer précédemment
qualifié pour rollback de constructeur ; ce lot ne prétend pas injecter un OOM
JVM dans chaque constructeur public. Les VM/allocateurs/hôtes restent hors caps
natifs et aucun comportement de nettoyage automatique n'est ajouté : les owners
AutoCloseable se ferment explicitement sur leur Thread propriétaire.

Commandes Windows : JDK Temurin25.0.3+9, MinGW CLion2025.3 sur PATH explicite ;
`gradlew.bat :rgn-java-bindings:testJniModelOwnersCreationJava :rgn-java-bindings:testJniModelOwnersCapturesJava :rgn-java-bindings:testJniModelOwnersPhysicsJava :rgn-java-bindings:testJniModelOwnersResourcesJava :rgn-java-bindings:testJniModelOwnersDiagnosticsJava -x :rgn-java-bindings:generateFfm -x :rgn-kernel:configureNative --offline --console=plain '-Prgn.jobs=2'`.
Linux : mêmes tâches sous OpenJDK25, ./gradlew avec --no-daemon et
--project-cache-dir build/gradle/root/cache ; les sept régressions directes
nommées dans tools/test/DEVELOPMENT.md utilisent les mêmes exclusions.
Les compléments/corrections rejouent seulement le composant concerné ; un rerun
n'ajoute pas un nouveau contrôle distinct au total.

Les essais ont corrigé deux témoins avant qualification : nombre de ticks versus
durée, et pose identique aux deux endpoints (le kernel élide alors le sampler).
La revue a corrigé une signature de rapport d'erreur JNI, la priorité des refus
natifs de ressources et le contrôle natif des getters de parent suspendu. Le
naming a signalé un suffixe d'état d'instance appliqué à une variable statique ;
les deux unités concernées sont revérifiées après correction. Aucune règle du
kernel, tolérance physique ou budget n'a été assoupli.

Résultat : **24/24 contrôles distincts**, douze par OS (cinq owners, cinq catalogue,
deux support), sans avertissement -Xcheck:jni. Les cinq owners sont rejoués après
les dernières corrections de physique/scopes ; les autres régressions directement
concernées sont conservées, sans campagne supplémentaire. Le complément captures
vérifie aussi le vrai modèle hôte après fermeture du Hosted puis de son share,
pas seulement un interpréteur sans callbacks. Pas de nouveau factory de fixture.

C++ : clang-format22.1.8 write puis check, **577/577 conformes**. Naming22 sur
quinze unités JNI Linux, treize sans diagnostic initialement ; le membre statique
active corrigé, les deux unités trajectory/world sont revérifiées sans diagnostic.
Elles couvrent vingt fichiers, dont trajectory.h ; les autres familles restent
hors scope. Tous les C++ modifiés de ce lot sont parsés via ces unités, sans
prétendre à une couverture de tout le produit ou des branches Windows inactives.
Douze Java formatés LLVM/Java4/100, tokens conservés et idempotence, puis mêmes
contrôles ciblés sur les derniers compléments ; imports Java sans qualifications
de packages dans les méthodes. Diff whitespace propre.

Main javac -h précède la compilation JNI. Seuls targets rgn_java et
rgn_jni_foundation sont construits, kernel rgn_kernel inchangé/réutilisé ; ABI C25
et JNI1 inchangées, generateFfm exclu. Le premier Linux reconstruit les objets
transport qui dépendent des headers communs : aucun ancien test exécutable n'est
relié pour cela. Les suites kernel/Studio/Paper ne sont pas relancées. Les arbres,
objets, bibliothèques et outils existants restent réutilisés ; aucune copie SDK,
archive brute, sortie de profiling ou écriture runtime implicite créée.

Suite : raccord des catalogues/sélections/profils puis de leurs consommateurs
natifs, retrait des anciens prêts/racines/transporteurs avec le dernier usage.
Le compteur global reste **17/22** et la migration publique complète reste ouverte.

<a id="jni-catalogue-owner"></a>
## Catalogue JNI et captures réelles

T172 P46, [décisions, sources et limites](architecture.md#jni-catalogue-owner).
Le owner main NativeCatalogue construit, dérive, partage, inspecte et capture
les vrais snapshots/modèles du kernel. Les callbacks sont conservés par leurs
modèles C++ partagés ; aucune façade/racine Java de modèle ou catalogue parent
n'est ajoutée. Les consumers de preuve utilisent NativePrepared et les interfaces
publiques de mouvement/monde. Ce terminal est encore interne : la sélection,
le profil et le basculement des factories publiques ne sont pas clos.

Scope défini avant exécution : cinq testJniCatalogue{Composition,Contracts,
Ownership,Resources,Consumers}Java ; cinq JniModelOwners, JniFoundationErrors et
SteeringRecipeJava comme régressions directes. Douze tâches initiales par OS, Windows puis
Linux, -Xcheck:jni. Aucun nouveau factory de fixture ou calcul de catalogue en Java.

- Composition : descriptions complètes (contrôle, métrique, contacts, endpoints,
  transfert gravitaire), clés UTF-8 exactes avec NUL/caractère supplémentaire,
  tri natif, dérivation immutable, partage des entrées inchangées et absence.
- Contrats : doublons, identités/révisions incohérentes, remplacement inconnu,
  surrogate isolé, statut UNAVAILABLE sans faux modèle en cas d'absence, exception
  de producteur de liste conservant son identité après la frame JNI, source fermée
  et type de modèle non natif refusés avant tout accès de pointeur.
- Ownership : snapshots après fermeture de source, mauvais Thread d'un owner et
  d'un modèle source, dérivation dans un thread virtuel suspendu, listes tentant
  de fermer les sources pendant build. La barrière commune refuse ces close,
  tandis que l'alias d'un même shared_ptr garde la bonne identité native.
- Ressources : peer/catalogue payload/conversion/work exacts puis réduits,
  limites d'entrées/durées et de sortie ; zéro crédit refuse avant toute allocation
  PMR des lignes. Les sorties ne prétendent pas compter le heap JVM en wire bytes.
- Consumers : modèle hôte puis interpréteur préparés réellement ; replay après
  fermeture des façades modèle, catalogue, share et capture intermédiaire ; monde
  courant stale toujours refusé. Monde de test ponctuel et dynamique uniforme :
  aucune qualification de corps Minecraft, d'actuation, de Studio ou de multi-agent.

**28/28 contrôles distincts passent**, quatorze par OS. Le complément zéro travail
rejoue seulement Resources sur chaque OS après déplacement de l'admission avant
reserve ; il n'augmente pas le total de contrôles. Les cinq régressions owners
qualifient le remplacement de begin/end par readPeer/peerValue commun, incluant
close réentrant, physique/causes, quotas et virtual-thread ; Recipe qualifie le
codec UTF-8 extrait de SteeringWire sans changement de ses statuts actifs.

Commandes Windows : JDK Temurin25.0.3+9, MinGW CLion2025.3 sur PATH explicite,
`gradlew.bat :rgn-java-bindings:testJniCatalogueCompositionJava :rgn-java-bindings:testJniCatalogueContractsJava :rgn-java-bindings:testJniCatalogueOwnershipJava :rgn-java-bindings:testJniCatalogueResourcesJava :rgn-java-bindings:testJniCatalogueConsumersJava :rgn-java-bindings:testJniModelOwnersCreationJava :rgn-java-bindings:testJniModelOwnersCapturesJava :rgn-java-bindings:testJniModelOwnersPhysicsJava :rgn-java-bindings:testJniModelOwnersResourcesJava :rgn-java-bindings:testJniModelOwnersDiagnosticsJava :rgn-java-bindings:testJniFoundationErrors :rgn-java-bindings:testSteeringRecipeJava -x :rgn-java-bindings:generateFfm -x :rgn-kernel:configureNative --offline --console=plain '-Prgn.jobs=2'`.
Linux : mêmes tâches sous OpenJDK25, ./gradlew avec --no-daemon et
--project-cache-dir build/gradle/root/cache. Compilation Java séquentielle entre
OS, headers javac -h avant build JNI. Après le dernier garde, seule la tâche
Resources est rejouée avec les mêmes exclusions.

Clang-format22.1.8 write/check : **581 fichiers conformes**. Naming22 Linux :
**17 unités JNI**, 47 fichiers parsés, zéro diagnostic, aucun C++ modifié non
parsé ; 534 fichiers d'autres familles hors scope. Vue de compilation filtrée
depuis l'arbre natif existant dans naming/current, sans archive brute. Dix Java
formatés LLVM/Java4/100, tokens conservés et idempotence, puis même vérification
sur le complément de test. Pas de qualifications de packages Java dans les méthodes.

Targets rgn_java/rgn_jni_foundation, puis la petite fixture rgn_java_abi_mismatch et kernel rgn_kernel inchangé/réutilisé.
ABI C25 inchangée ; JNI2 rejette la signature JNI1 incompatible ; generateFfm exclu, aucun ancien exécutable de contrat
relié ni SDK recopié. Objets/libs/outils/arbres existants réutilisés. Pas de rapport
brut, FlameGraph supplémentaire ou écriture runtime implicite ; les références
et matériaux de profilage conservés restent intacts.

Suite requise : sélection/profils C++ possédés, puis contextes/plans/sessions/
engagements et basculement cohérent du graphe public. Retirer les anciens prêts,
racines et codecs avec leurs derniers consumers. Backlog **17/22**, P46 ouvert.

La signature native de préparation passe d'un long à un objet modèle. La révision
JNI passe donc à **2**, depuis la constante Java @Native et le header javac -h ;
le C reste 25. testJniCompatibilityJava charge le vrai produit courant, puis une
petite fixture JNI_REVISION-1 dans un classloader isolé. Son entrée JNI abiVersion
lèverait AssertionError si appelée : le LinkageError prouve le rejet avant ce point,
y compris au second essai sur le même chemin. Aucun fallback après mismatch.
JniValueIsolationJava et les consumers/captures positifs sont rejoués sur JNI2.
Seul target supplémentaire rgn_java_abi_mismatch, avec son C rgnAbiVersion inchangé ;
aucune copie d'un ancien SDK/binaire de produit. Ce complément porte le scope à
quatorze contrôles distincts par OS. Sources et limites : architecture ci-dessous.

Le test d'incompatibilité exige aussi un LinkageError sans cause et le message
du garde de révision : un UnsatisfiedLinkError de symbole absent enveloppé par
le chargeur ne constitue pas une preuve acceptée. Les deux exports de la fixture
sont compilés depuis le header généré ; le symbole C existant garde sa génération.

Le complément JNI2 ajoute le contrôle de nommage de la seule unité C abi_mismatch,
après génération des headers Linux, sans rejouer les dix-sept unités JNI déjà
analysées. La fixture est construite par buildJniCompatibilityProbe et les quatre
JVM du complément sont exécutées sur chaque OS avec les exclusions précédentes.
Les exécutables de layout/parité restent hors scope.


<a id="owned-movement-selection"></a>
## Qualification de la sélection possédée C++

T172/P46, [contexte, décisions et limites](kernel.md#owned-movement-selection).
Le binding JNI doit capturer une vraie sélection C++ plutôt que doubler
le protocole de copie des configurations. Le nouveau propriétaire et
NavigationConfigurationInput partagent maintenant CaptureWork/CapturedMovements.
La sélection branche le builder commun, qui résout ensuite les permissions,
révisions, descriptions et générations. Aucun terminal Java n'est basculé par
ce lot ; aucune qualification du SDK, de Paper ou de Studio n'en découle.

Périmètre fixé avant exécution dans tools/test/DEVELOPMENT.md : cinq catégories
rgn.movement-selection-{capture,contracts,resources,ownership,consumers}, plus
rgn.configuration-capture-{layers,lifetime,movements,resources,consumers}.
Les premières vérifient clés courtes SSO/longues et durées modifiées après copie,
modèles opaques conservés après disparition des sources, sélection vide explicite,
clé inconnue et paramètres physiques invalides refusés par le vrai résolveur.
Les consommateurs construisent une vraie configuration puis un NavigationProfile,
en dérivent une requête restreinte avec provenance native, vérifient l'immuabilité
du parent et refusent d'élargir les générations. Les ressources mesurent le vrai
pic et le travail, puis testent les caps exactes, une unité en dessous, zéro
crédit sans allocation, caps combinées et refus de chaque allocation upstream.
Chaque refus reste atomique et toutes les allocations sont libérées. Les cinq
régressions qualifient l'extraction du mécanisme existant.

Résultat : **20/20 contrôles distincts**, dix Windows (MinGW CLion2025.3)
et dix Linux (GCC de l'arbre retenu), tous passés sur l'état final. Les réexécutions
Windows après renforcement de l'injection de pannes ne sont pas additionnées.
La génération Linux a attendu les accès fichiers CMake sur le montage Windows ;
la pile du processus de configuration a été inspectée en lecture seule, sans
changer les réglages système ni lancer de compilation concurrente. La compilation
reste limitée aux deux cibles explicitement définies.

Le formatage final clang-format22.1.8 est conforme sur 585 fichiers possédés.
L'audit de nommage22 utilise quatre vraies unités de compilation Linux, couvre
63 fichiers et ne rapporte aucun diagnostic ; aucun fichier C++ modifié non
parsé. Les 522 autres fichiers sont hors scope, sans prétention d'audit global.
La vue de compilation est réutilisée dans naming/current ; aucun rapport brut
n'est conservé. Revue sémantique des responsabilités, vues/SSO, quotas et durées
de vie complétée par ces contrôles, sans revendication de gain CPU/RSS.

Commandes : configureNative kernel dans l'arbre retenu de chaque OS, puis
`cmake --build build/gradle/products/rgn-kernel/native/<OS> --target rgn.movement-selection-contracts rgn.configuration-capture-contracts --parallel 2` ;
`ctest --test-dir build/gradle/products/rgn-kernel/native/<OS> --output-on-failure -R '^rgn[.](movement-selection-(capture|contracts|resources|ownership|consumers)|configuration-capture-(layers|lifetime|movements|resources|consumers))$'`.
Aucun buildNative, campagne globale, SDK recopié ou rapport brut. Les
objets/bibliothèques/outils et arbres sont réutilisés ; FlameGraph, références,
steering.txt utilisateur et foxglove restent intacts. Les deux exécutables du
scope actif sont conservés.


<a id="jni-selection-owner"></a>
## Qualification du propriétaire JNI de sélection

T172/P46, [architecture/sources/limites](architecture.md#jni-selection-owner).
Le catalogue JNI compose maintenant une vraie sélection possédée C++ ; création,
partage, inspection et capture explicite de définition consomment les owners
main. Les métadonnées PatchInfo/DefinitionInfo ne fabriquent pas de modèle ni de
ressource cachée à fermer. Les factories publiques de sélection/profils restent
à migrer ensemble avec leurs consommateurs ; cette preuve interne ne clôt pas
P46, le sampler public ou le backlog **17/22**.

Périmètre fixé avant exécution : cinq testJniSelection{Composition,Contracts,
Ownership,Resources,Consumers}Java, cinq testJniCatalogue{Composition,Contracts,
Ownership,Resources,Consumers}Java pour les conversions communes extraites,
cinq testJniModelOwners{Creation,Captures,Physics,Resources,Diagnostics}Java pour
createDeclaredModel commun et testJniFoundationErrors. Le banc Java n'a aucune
factory native parallèle : il utilise la bibliothèque main sous -Xcheck:jni.

Résultat : **32/32 contrôles distincts**, seize par OS, tous passés. Après la
revue du classificateur local DefinitionReader, les dix catégories Selection/
Catalogue concernées sont rejouées par OS ; elles n'augmentent pas le total.
Linux réutilise pour ce rejeu les classes/JAR/headers inchangés : seule la cible
rgn_java est reconstruite, puis les dix JVM sont lancées directement avec le
JAR linux-x64 et classes bindingContract/Linux, mêmes flags et arguments que
les tâches Gradle. Aucun nouveau cycle javac ou SDK n'est nécessaire.

Clang-format22.1.8 write/check : **589 fichiers conformes**. Naming22 final :
cinq unités JNI réelles, **50 fichiers parsés**, aucun diagnostic et aucun C++
modifié non parsé ; 539 autres fichiers hors scope. Un premier filtre par suffixe
confondait les fichiers transport/movement/model.* avec ceux de JNI : le rapport
final utilise les chemins JNI exacts, sans modifier ces fichiers transport.
La vue de compilation naming/current est réutilisée, aucun rapport brut conservé.
Six Java formatés LLVM/Java4/100, tokens conservés et idempotence vérifiée ; audit
des qualifications : seulement package/imports, types imbriqués par leur owner.
Aucune revendication de gain CPU/RSS ; seule la borne structurelle des recherches
de classes JNI (O(1) par lot) est établie par le code.

Les cinq catégories sélection couvrent :

- Patches complets (définition/objectifs/génération), UTF-8 exact comprenant NUL
  et caractère supplémentaire, données sources modifiées, métadonnées/listes
  immuables et sélection vide explicite.
- Capture distincte de résolution : clé inconnue conservée mais aucun certificat
  implicite, paramètres physiques refusés au vrai MovementBuilder, définition
  absente sans modèle fictif, surrogate mal formé, mutation de taille, exception
  hôte d'identité conservée et entrée null = NullPointerException. Le même refus
  null est exercé pour le catalogue après extraction de Sequence.
- Snapshots partagés après fermeture du parent/catalogue, fermeture idempotente,
  mauvais Thread, fermeture réentrante du catalogue et du modèle source refusée,
  métadonnées opaques sans owner, thread virtuel après suspension.
- Pics/compteurs réels puis caps exactes, une unité en dessous pour stockage,
  conversion, peer et travail ; admission d'items avant allocation, caps combinées
  des clés+patches, octets/durées agrégés, inspection plafonnée et grant explicite
  de création de définition.
- Vrais modèles hôtes conservés par les shared_ptr puis préparation physique et
  échantillonnage après fermeture de catalogue/sélection/modèle source ; vraie
  déclaration interprétée et coût d'origine conservé. L'objectif du patch n'est
  pas appliqué par ce terminal de définition brute ; le profil doit le résoudre.

Commandes : JDK Temurin25.0.3+9/MinGW configuré Windows, OpenJDK25/Linux ;
`gradlew :rgn-java-bindings:testJniSelectionCompositionJava :rgn-java-bindings:testJniSelectionContractsJava :rgn-java-bindings:testJniSelectionOwnershipJava :rgn-java-bindings:testJniSelectionResourcesJava :rgn-java-bindings:testJniSelectionConsumersJava :rgn-java-bindings:testJniCatalogueCompositionJava :rgn-java-bindings:testJniCatalogueContractsJava :rgn-java-bindings:testJniCatalogueOwnershipJava :rgn-java-bindings:testJniCatalogueResourcesJava :rgn-java-bindings:testJniCatalogueConsumersJava :rgn-java-bindings:testJniModelOwnersCreationJava :rgn-java-bindings:testJniModelOwnersCapturesJava :rgn-java-bindings:testJniModelOwnersPhysicsJava :rgn-java-bindings:testJniModelOwnersResourcesJava :rgn-java-bindings:testJniModelOwnersDiagnosticsJava :rgn-java-bindings:testJniFoundationErrors -x :rgn-java-bindings:generateFfm -x :rgn-kernel:configureNative --offline --console=plain -Prgn.jobs=2`.
Linux ajoute --no-daemon --project-cache-dir build/gradle/root/cache. La compilation
Java/headers est séquentielle entre OS. Seuls rgn_java/rgn_jni_foundation et
rgn_kernel retenu sont construits ; aucun ancien exécutable de test, nouveau SDK,
rapport brut ou profilage implicite. ABI C25/JNI2 inchangée : les nouvelles entrées
sont additives, aucune signature native existante n'a changé. FlameGraph,
steering.txt utilisateur, foxglove, références, objets/bibliothèques et outils
restent intacts. Les conversions doublonnées sont retirées du catalogue.


Rétention après ce lot : les quatre exécutables des contrats kernel de sélection/
configuration-capture du lot précédent (Windows/Linux) sont hors scope actif et
retirés après vérification des chemins canoniques, absence de liens et de fichiers
suivis. **115 963 929 octets** récupérés ; objets, bibliothèques, arbres configurés
et outils restent réutilisables. Les commandes du lot C++ relient ses deux cibles
à nouveau si nécessaire ; aucune preuve brute ni copie SDK n'est conservée.


<a id="jni-steering-choice-owner"></a>
## Qualification du choix de steering JNI

T172/P46, [contexte, décisions, sources et limites](architecture.md#jni-steering-choice-owner).
NativeChoice possède le vrai variant C++ recette/programme, pour la capture par
les profils. Les factories publiques de steering/profils, registres personnalisés,
évaluation complète et admission physique restent à migrer ; select ne qualifie
que la sélection des gardes. Le total global demeure **17/22**, P46 ouvert.

Scope fixé avant exécution : testJniChoice{Composition,Contracts,Ownership,
Resources,Consumers}Java ; cinq catégories catalogue et cinq sélection comme
régressions de Sequence commun dans support, plus testJniFoundationErrors.
Le banc n'a aucun factory natif parallèle et consomme main sous -Xcheck:jni.

Résultat : **32/32 contrôles distincts**, seize par OS, tous passés. Les deux
catégories Choice Contracts/Resources rejouées après le mapping et les assertions
finales ne sont pas ajoutées à ce compte. Le passage Linux comprend l'état final.
Clang-format22.1.8 write/check : **592 fichiers conformes**. Naming22 sur quatre
unités JNI réelles : **43 fichiers parsés**, aucun diagnostic, aucun fichier C++
modifié non parsé (les trois headers kernel compris) ; 549 autres fichiers hors
scope. Vue de compilation naming/current réutilisée, aucun rapport brut archivé.
Quatre Java formatés LLVM/Java4/100 avec tokens préservés et idempotence vérifiée ;
qualifications de types hors imports absentes (les clés rgn.* sont des données).
Aucune mesure de gain CPU/RSS ; les complexités annoncées sont structurelles.

Les cinq catégories vérifient :

- Axes radial/tangentiel/facing et autres rôles normal, drive, normalVelocity ;
  inspection copiée et immutable, forêt ALL/ANY/NOT avec parent/end natifs,
  fallback inclus, clés/prédicats et données sources modifiées après capture.
- Clé inconnue, axe incompatible et conflit de rôles réellement refusés par le
  registre/builder ; UTF-16 mal formé et mesure de phase absente plutôt qu'un
  faux zéro ; prédicat invalide natif, programme refusé comme recette, fallback
  seul, exceptions d'identité conservée, null et taille de producteur négative.
- Captures/programme/share après fermeture de toutes les recettes et du programme
  source, fermeture idempotente, refus de réentrance à la fermeture des sources,
  mauvais Thread et thread virtuel après suspension.
- Mesures réelles puis caps exactes, une unité de moins pour recette, guard,
  programme, conversion, handle et travail ; caps d'inspection agrégées, profondeur
  et nombre d'occurrences. Le test de premier refus donne zéro mémoire aux gardes
  et seulement trois crédits : MEMORY_LIMIT doit précéder conversion/get() du
  producteur et tout dépassement de travail ultérieur. Il exerce le nouveau getter
  de statut des builders dans une vraie composition, sans test miroir.
- Sélecteur C++ sur support/vitesse : ALL, ANY, NOT et fallback, pas de grant
  implicite, observation NaN refusée, arbre de 1 501 nœuds sans récursion native.
  Il s'agit de choix de branche, sans préférence de vitesse ou preuve physique.

Le premier montage du test plaçait arrive sur un axe incompatible : le vrai
registre l'a refusé ; la fixture utilise ensuite maintain-range sur l'axe radial.
Le noyau n'est pas affaibli. La revue de parité conserve unknownStrategy comme
UNSUPPORTED + UNKNOWN_STRATEGY et termLimit comme MEMORY_LIMIT + TERM_LIMIT ;
les assertions de Contracts/Resources le vérifient. Un doublon de noms locaux de
la fixture a été corrigé avant exécution. Les réexécutions n'augmentent pas le
nombre de contrôles distincts.

Commandes : gradlew :rgn-java-bindings:testJniChoiceCompositionJava
:rgn-java-bindings:testJniChoiceContractsJava :rgn-java-bindings:testJniChoiceOwnershipJava
:rgn-java-bindings:testJniChoiceResourcesJava :rgn-java-bindings:testJniChoiceConsumersJava,
les cinq testJniCatalogue...Java, les cinq testJniSelection...Java et
:rgn-java-bindings:testJniFoundationErrors, avec -x :rgn-java-bindings:generateFfm
-x :rgn-kernel:configureNative --offline --console=plain -Prgn.jobs=2.
Windows : Temurin25.0.3+9/MinGW configuré ; Linux : OpenJDK25, --no-daemon
--project-cache-dir build/gradle/root/cache. Compilation Java séquentielle par OS.
Après le mapping final, seuls Contracts/Resources Choice sont rejoués Windows.
Les headers des getters déclenchent les recompilations normales de rgn_kernel
puis rgn_java ; seuls ces produits et rgn_jni_foundation sont construits. Aucun
ancien exécutable de contrat ou SDK n'est recréé. ABI C25/JNI2 inchangée : API
additive et aucune signature JNI existante modifiée. Aucun nouvel algorithme
natif n'est ajouté dans le binding. Les références, FlameGraph, foxglove et
steering.txt utilisateur restent intacts ; objets/libs/arbres/outils réutilisés.


Le rapport Gradle de l'échec de compilation de JniChoiceContract est retiré après
succès final et vérification du chemin/non-lien/non-suivi et de son contenu :
167 964 octets, puis son dossier devenu vide. Aucun objet, bibliothèque, outil ou
arbre de compilation réutilisable n'est retiré ; aucune archive de validation
supplémentaire n'est conservée.


<a id="native-profile-request-policy"></a>
## Politique externe de profil commune C++/transport

T172/P46, [décision, sources et limites](architecture.md#native-profile-request-policy).
**38/38 contrôles ciblés**, 19 par OS (Windows/MinGW puis Linux/GCC) :

- Quatre navigation-profile-request-{resolution,permissions,lifetime,resources} :
  matrice des douze droits, grants internes de réparation distincts, héritage
  inchangé sans droit de remplacement, choix explicite incremental indépendant
  de strategy, capture du builder par valeur/copies et refus avant work,
  allocation ou callback. Onze sections et remplacement de réparation refusés
  avec grant nul ; le rôle incremental ambigu reste invalidSettings.
- Quatre régressions natives navigation-{configuration,selection,validity,resources}
  pour l'inclusion commune et les permissions du résolveur existant.
- Neuf contrats C : section-request-{resolution,permissions,resources,lifetime,
  integration}, profile-request-{permissions,repair}, repair-layers-{composition,
  contracts}. Ajout : hériter la réparation avec zéro droit externe ; modifier
  sa sélection sous le seul droit incremental ; strategy reste refusé. Droits
  explicites sans capacité de réparation restent unsupported.
- Deux JVM réelles : SectionRequestContract et ProfileRequestContract, avec
  permissions/ressources, captures et parcours physiques/réparés/orientation.
  JDK25 -Xcheck:jni --enable-native-access=ALL-UNNAMED, classes bindingContract/OS
  et JAR OS existants, argument DLL/SO reconstruite. Java et layouts inchangés :
  aucun javac/jextract/JAR/SDK ou terminal alternatif créé pour ce lot.

Builds ciblés dans les arbres retenus : kernel rgn.navigation-profile-contracts
et rgn.navigation-contracts ; binding rgn_java, rgn_java_section_request_contract,
rgn_java_profile_request_contract et rgn_java_repair_layers_contract, --parallel 2.
CTest limité aux noms ci-dessus, --output-on-failure. Les dépendants des headers
publics sont recompilés normalement, sans relink des anciennes cibles hors scope.
Le premier build a détecté quatre fixtures utilisant une construction sans
paramètres interdite : elles fournissent maintenant leurs zéros explicitement.
Aucun assouplissement du contrat de production. Ce build échoué n'est pas un
contrôle réussi et les replays ne grossissent pas le total.

Nommage : sept TU réelles filtrées des deux compile_commands Linux existants,
66 fichiers analysés, 526 hors scope, zéro diagnostic, aucun fichier modifié
non analysé. clang-format 22.1.8 --write puis --check : 592 fichiers, zéro
changement final et zéro restant à formater. Les dix exécutables de tests de ce
scope (deux kernel et trois C par OS) sont retirés après validation : 152658344
octets libérés, chemins canoniques/non liés/non suivis contrôlés ; objets,
bibliothèques, arbres et outils conservés. Le premier contrôle PowerShell avait
échoué avant toute suppression ; corrigé avec arrêt sur erreur et parcours
borné des parents. Aucun autre build, worktree ou fichier utilisateur nettoyé.
ABI C25/JNI2 et exports inchangés ; le wrapper opaque C ne possède
plus de masque de droits. Aucun gain CPU/RSS ni qualification du graphe JNI
public, Studio/Paper ou de toute une famille n'est revendiqué. Le profil JNI
reste le prochain raccord requis ; ces contrôles ne ferment pas P46 ni 17/22.


<a id="jni-profile-owner"></a>
## Profil JNI natif : configuration, requêtes et consommateurs

T172/P46, [architecture, sources et limites](architecture.md#jni-profile-owner).
Périmètre : **40/40 validations distinctes**, 20 par OS Windows/MinGW et Linux/GCC,
JDK25 avec -Xcheck:jni et --enable-native-access=ALL-UNNAMED. Les replays après
corrections de fixtures/guard/getter ne sont pas de nouvelles validations.

Cinq JniProfileContract :

- Composition : sections complètes, doubles/quotas/zéros, douze surcharges et
  origines PROFILE, révisions/permissions/lignées de mouvements et diagnostics
  de suivi. Recette/programme réel, axes orientés et sélection native de garde ;
  chaîne extensible de smoothing/gradient/naturelle avec NUL/Unicode conservés.
  Source physique sans sélection/politique et sélection vide explicite distinctes.
  Réparation common -> profile -> request, avec origine/révision externes ; le
  remplacement sous le seul droit incremental laisse la recherche statique inchangée.
- Contrats : premier refus avant décodage/travail (clé UTF-16 invalide et grant nul),
  héritage sans droit de modifier, refus de requête imbriquée, sélection inconnue,
  définitions physiques et durées nouvelles interdites, objectifs révisés sans
  changement physique, sources fermées et indices absents. Poids/passes mal typés
  lèvent ClassCastException avant opération JNI spécialisée, sans crash de la VM.
- Propriété : sources modèle/catalogue/sélection/choix fermées, partage de profil
  indépendant, capture explicite d'un vrai choix après fermeture des entrées,
  refus de mauvais Thread et Thread virtuel après suspension. Inspection copiée
  et collections immuables, aucun modèle/choix caché à fermer dans les valeurs.
- Ressources : mesures natives séparées capture/staging/tables ; caps exactes et
  inférieures d'un octet/crédit pour conversion, capture, staging, peer et travail.
  Grant nul distinct de métrique absente ; refus de setup conservé avant une
  réparation malformée ; caps de sortie clés/durées/travail et modèle/share explicites.
- Consommateurs : modèles déclarés et hôtes résolus, génération restreinte puis
  capture depuis le snapshot de réparation. Préparation, trajectoire/échantillonnage
  natifs après fermeture de toutes les sources ; adapter hôte retenu, réentrance
  d'un owner refusée depuis son callback et première exception conservant son identité.
  Monde synthétique libre du banc existant, pas un parcours Studio/Paper ou une
  preuve de recherche/réparation de chemin dans un nouveau contexte JNI.

Quinze régressions directes par OS : cinq catégories composition/contracts/
ownership/resources/consumers de JniSelection, JniCatalogue et JniChoice. Les
contrats Catalogue/Selection ajoutent une durée non Double et une clé non String :
les contrôles communs protègent aussi ces consommateurs préexistants. Les mappings
ConfigurationIssue/MovementRequest.Issue sont partagés, sans changement de calcul.

Les premiers refus ont révélé des fixtures incompatibles : récupération avec
évitement, puis look-ahead/récupération dans un suivi orienté qui les exclut.
Le consommateur demandait aussi une durée nouvelle (4 hors {1,2}) au lieu d'une
restriction. Données corrigées, contrôles natifs conservés et extension refusée
explicitement testée. Le lecteur a ensuite été corrigé pour valider les types
effacés avant GetStringLength/CallDoubleMethod ; aucun cas mal typé n'a été lancé
sur la version non protégée. Builds/tests échoués exclus du total réussi.

Commandes initiales : cinq tâches testJniProfile{Composition,Contracts,Ownership,
Resources,Consumers}Java, puis vingt tâches de ces mêmes catégories pour les
quatre familles ; --offline --console=plain --continue -Prgn.jobs=2,
-x :rgn-java-bindings:generateFfm -x :rgn-kernel:configureNative. Linux utilise
--no-daemon --project-cache-dir build/gradle/root/cache. Seuls rgn_kernel et
rgn_java construits ; les dépendants des headers sont recompilés normalement,
sans créer les anciens exécutables de tests natifs.

Pour les guards finaux, Linux a réutilisé main/JAR/headers : cmake --build cible
rgn_java, javac explicite des trois contrats modifiés, puis vingt JVM avec
classpath classes/java/bindingContract/Linux + JAR Linux et argument librgn_java.so
puis catégorie. Le dernier complément de Composition utilise seulement javac
JniProfileContract et cinq JVM par OS sur les produits finaux. Aucun SDK copié,
archive de validations, campagne Kernel/Studio/Paper, IO runtime ou gain CPU/RSS.
clang-format 22.1.8 --write puis --check : 598 fichiers, aucun changement final
ni restant à formater. Nommage : huit TU du vrai compile_commands Linux retenu,
52 fichiers analysés, 546 hors scope, zéro diagnostic et aucun modifié non analysé.
Quatre fichiers Java formatés avec tokens/idempotence vérifiés ; aucun type
qualifié par package hors imports. Après jobs terminés, seul le rapport HTML
identifié de l'échec de sélection Gradle est retiré (146091 octets), avec chemins
canoniques, ascendance non liée et absence de suivi Git vérifiés. Objets/libs,
classes/outils et arbres conservés ; aucun exécutable natif de test recréé.
Les résultats restent internes : factories publiques, builder à captures par
mutation, registres/contextes/plans/sessions/engagements sont encore à migrer.
ABI C25/JNI2 inchangés ; ce lot ne ferme ni P46 ni le backlog **17/22**.


<a id="jni-erased-input-types"></a>
## Types JNI de collections et issues partagées

[Contexte, décision, trois sources et limites](architecture.md#jni-erased-input-types).
Sous-ensemble qualifié : **30/30** catégories Windows/Linux de JniCatalogue,
JniSelection et JniChoice (composition/contracts/ownership/resources/consumers).
CatalogueContracts transmet une durée non Double, SelectionContracts une clé
non String ; ClassCastException attendue avant l'opération JNI spécialisée.
Les catégories existantes conservent UTF-8 exact, quotas, ownership et vrais
consommateurs physiques. JVM JDK25 -Xcheck:jni, mêmes classes/JAR par OS et DLL/SO
reconstruites, aucune factory native de test. Les helpers d'issues utilisent les
enums C++ existants. ABI C25/JNI2 inchangés, pas de campagne générale ou gain perf.
Ce périmètre ne qualifie pas le DSL public ou toute la migration.


<a id="jni-volume-owner"></a>
## T172/P46 — propriétaire JNI du volume sparse

Le 13 novembre 2026, **20/20 catégories distinctes** passent, dix par OS
Windows/Linux, avec JDK25 et -Xcheck:jni. Les cinq catégories JniVolumeContract
geometry/contracts/ownership/resources/callbacks utilisent les owners de main,
SparseVolumeBuilder et les requêtes réelles Volume. Les cinq catégories
JniProfileContract composition/contracts/ownership/resources/consumers sont les
régressions directes du graphe JNI commun. Les replays ne gonflent pas ce total.
[Contrat et sources](architecture.md#jni-volume-owner).

- Géométrie : arbre réellement subdivisé, classifications nombreuses, cellules
  libres/bloquées/mixed/unknown/mixedUnknown, raffinement d'inconnu partiel,
  totalité des feuilles et reproduction de tous les IDs visités. Bounds fermées,
  contact dégénéré, grands offsets doubles conservés sans conversion implicite.
- Contrats : provenance non nulle, CellRef stale avant work, uint32/nœuds absents,
  points et envelopes invalides/non finis, dépassement refusé sans clipping.
- Propriété : vrai partage après fermeture source, inspection copiée, double close,
  mauvais Thread refusé puis owner encore utilisable, Thread virtuel suspendu.
  Le classifier n'est pas conservé dans le peer ; aucun callback au cleanup.
- Ressources : limites mesurées exactes de build admises, chacune réduite refusée
  (work/scratch/retained/cellules/peer), preflight peer avant callback/work,
  locate sans scratch dynamique, cell/visit avec caps exactes puis réduites.
- Callbacks : première exception identique, refus STALE explicite sans région,
  résultat classifier/visitor nul, crédits négatifs et dépassement sans croissance,
  région malformée inutilisée après refus work, CANCELLED immédiat, diagnostic
  visitor distinct, close et autre owner réentrants refusés, valeurs géométriques
  pures autorisées en callback, owner réutilisable après échec. Les frames locales
  restent bornées sur les nombreuses classifications/offres.

Deux défauts du premier passage Windows ont été corrigés dans le nouveau raccord,
sans modifier le kernel ni affaiblir les fixtures : révision nulle non filtrée
(le binding public exige une provenance non nulle) ; résultat hôte nul traité par
checked comme allocation échouée au lieu d'une NullPointerException conservée.
Après correction, le passage complet est vert sur les deux OS. Les deux cas
complémentaires Java seuls de callbacks ont ensuite été recompilés par javac
ciblé et rejoués sur chaque OS, sans reconstruire main/JAR/headers.

Commandes : depuis la racine, JDK Windows temurin-25.0.3+9, PATH MinGW CLion
2025.3 ; Linux /usr/lib/jvm/java-25-openjdk-amd64. Dix tâches ciblées :

```text
:rgn-java-bindings:testJniVolume{Geometry,Contracts,Ownership,Resources,Callbacks}Java
:rgn-java-bindings:testJniProfile{Composition,Contracts,Ownership,Resources,Consumers}Java
```

Les accolades ci-dessus abrègent les cinq noms, ce n'est pas une commande shell. Les tâches ont été
exécutées avec `--offline --console=plain --continue '-Prgn.jobs=2'`,
`-x :rgn-java-bindings:generateFfm -x :rgn-kernel:configureNative` ; Linux ajoute
`--no-daemon --project-cache-dir build/gradle/root/cache`. buildProduct seulement,
kernel inchangé/réutilisé, binding rgn_java, javac -h puis JAR OS. Aucune génération
FFM ni campagne kernel/Studio/Paper. Aucun exécutable de test natif nouveau.

C++ clang-format **22.1.8**, `tools/format_cpp.py --write` puis `--check` :
**602 fichiers possédés, zéro changement restant**. Naming depuis les deux vraies
TU Linux geometry/volume/{volume,values}.cpp, headers JNI générés finaux :
**15 fichiers analysés, zéro diagnostic, zéro modifié non analysé** ; 587 autres
fichiers hors scope, pas une qualification globale de nommage. Base bornée
réutilisée dans build/gradle/products/rgn-java-bindings/naming/current.
Java formaté avec garde tokens/idempotence, UTF-8 et types qualifiés seulement
dans les imports. JNI2/C25 inchangés ; aucune promesse de performance CPU/RSS.

Arbres, objets/libs, classes et outils existants conservés ; aucune copie SDK,
archive de preuves ou writer runtime. docs/edgn/steering.txt reste l'édition
utilisateur, inchangée ; le stash ABI26 b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c
n'a pas été appliqué. Ce lot ne bascule pas la factory VolumeGeometry publique,
ne porte pas encore son provider externe, ni Ground/mixte ou les contextes/plans.
P46 et le backlog global restent ouverts.


<a id="jni-context-plan-owners"></a>
## T172/P46 — contextes, requêtes et plans statiques JNI

Le 13 novembre 2026, **30/30 catégories distinctes** passent, quinze par OS
Windows/Linux, JDK25 et -Xcheck:jni. Cinq JniContextContract
composition/contracts/ownership/resources/consumers, cinq JniVolumeContract
geometry/contracts/ownership/resources/callbacks, cinq JniProfileContract
composition/contracts/ownership/resources/consumers. Les deux derniers lots
sont les régressions directes des inputs réellement capturés. Les replays ne
s'ajoutent pas au total. [Architecture et sources](architecture.md#jni-context-plan-owners).

La chaîne main testée est : NativeRegistries + NativeVolume → NavigationBuilder
capture → NativeContext → vrai AgentPlanRequest capturant NativeProfile et World
→ NavigationPlan → vraie séquence et candidats physiques. Aucun probe natif
spécial ou prêt Rgn* ; le kernel et ses algorithmes restent inchangés.

- Composition : A* et Dijkstra sélectionnés par le profil, aucune avance à open,
  états exacts, corps/modèle/monde conservés, vraie trajectoire échantillonnée et
  enveloppe intégrale depuis le callback physique, égalité coûts et comptes de
  phases, copie des candidats, chemin vide seulement pour égalité de l'état complet.
- Contrats : paramètres manquants refusés, domaine explicite incorrect puis bon,
  état invalide, stratégie inconnue sans fallback, cap variantes avant get du
  producteur. SourceRevision requête nulle conservée jusque dans la séquence.
- Propriété : fermeture registre/géométrie par helper après capture, fermeture
  contextes/profils avant open, fermeture requête avant advances, deux snapshots
  de goal isolés, mauvais Thread, Thread virtuel suspendu, copie après cancel.
  Une nouvelle capture d'un profil fermé échoue sans perdre le snapshot précédent.
- Ressources : caps peers registres/requête/contexte/plan, conversion/capture
  et work exacts admis puis réduits refusés ; mémoire PMR et grant du plan mesurés
  jusqu'à préparation, limite totale exacte admise puis une unité en moins refusée.
  Slices 0/1/1 conservent le work cumulatif ; inspection ne recharge ni ne débite.
- Consumers : première exception physique identique dans le résultat, views de
  trajectoire expirées après callback, réentrée vers autre owner rejetée puis
  nouvel appel valide ; collision hôte → NO_PATH, monde révisé → STALE. Échec du
  setter World dans poseSampler conserve sa première cause et le précédent World
  utilisable. Aucun mouvement n'est commandé/admis par ces inspections.

Au premier passage Windows, le test supposait à tort qu'une révision de requête
nulle était interdite. Lecture de SourceRevision et des terminaux C++/C : seule
l'égalité exprime la provenance ici. La fixture vérifie désormais le trajet
complet et le token nul exact, sans ajouter une restriction au kernel/binding.
Le filtre non nul des sources géométriques demeure son contrat propre.

Exécution avec quinze tâches nommées `:rgn-java-bindings:testJniContext…Java`,
`testJniVolume…Java`, `testJniProfile…Java` (suffixes des catégories ci-dessus),
`--offline --console=plain --continue '-Prgn.jobs=2'`,
`-x :rgn-java-bindings:generateFfm -x :rgn-kernel:configureNative`.
Linux ajoute `--no-daemon --project-cache-dir build/gradle/root/cache`,
JAVA_HOME=/usr/lib/jvm/java-25-openjdk-amd64. Windows JAVA_HOME temurin-25.0.3+9
et MinGW CLion 2025.3 dans PATH. BuildProduct rgn_java seulement avec kernel
réutilisé ; javac -h avant configuration JNI. Les cas supplémentaires ownership/
consumers ont ensuite été compilés par javac sur JniContextContract.java seul et
rejoués directement, JAR/main/headers retenus inchangés, sans compilation inter-OS
inutile. Aucun buildNative ou nouveau test exécutable natif, Studio/Paper/SDK copie.

Naming sur la base réelle finale Linux, cinq unités navigation/{values,
search/registry,context/context,context/agent,plan/plan}.cpp : **58 fichiers
analysés, zéro diagnostic, zéro modifié non analysé** ; 553 autres fichiers hors
scope. Base bornée naming/current réutilisée, pas de rapport brut accumulé.
Java clang-format22.1.8 avec tokens/idempotence/imports et UTF-8 vérifiés.
Format C++ épinglé write/check : **611 fichiers possédés, zéro changement restant**.
JNI2/C25 inchangés,
aucune revendication CPU/RSS et aucun calcul nouveau en Java.

Ce lot interne ne porte pas encore Ground/mixte/providers/custom registries,
sessions ni admission/exécution/smoothing/suivi/public DSL. L'interface publique
NavigationPlan n'est pas implémentée avec des stubs pour masquer ces manques.
Les anciens consumers restent en place tant que leurs remplaçants ne sont pas
raccordés. P46 reste ouvert, backlog global 17/22. steering.txt utilisateur et
stash ABI26 b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c préservés.


<a id="jni-common-callback-dispatch"></a>
## T172/P46 — extraction du dispatch JNI commun

Le 13 novembre 2026, **20/20 catégories de régression directe** passent sur
Windows/Linux : JniModelOwnersContract creation/captures/physics/resources/
diagnostics et JniContextContract composition/contracts/ownership/resources/
consumers, cinq par lot et par OS. C'est un sous-ensemble du lot Ground 34/34,
**pas vingt validations supplémentaires**. Les calculs kernel sont inchangés.

CallbackDispatch extrait la mécanique actuelle de movement/detail/dispatch.h ;
NativeCallback partage les helpers Thread hérités, les noms/signatures JNI
existants sont conservés. Les mêmes vrais modèles, samplers, World, préparations,
contextes, requêtes et plans sont utilisés. Les catégories vérifient notamment
première cause identique, fermetures avant usage, accès/arena expirés, budgets
refusés sans fake succès, mauvais Thread et propriétaires virtuels suspendus.
[Choix et limites](architecture.md#jni-common-callback-dispatch).

Tâches `:rgn-java-bindings:testJniModelOwners{Creation,Captures,Physics,Resources,Diagnostics}Java`
et `:rgn-java-bindings:testJniContext{Composition,Contracts,Ownership,Resources,Consumers}Java`,
accolades comme abréviation des cinq noms, -Xcheck:jni, JDK25, --offline,
--console=plain --continue '-Prgn.jobs=2', -x generateFfm et configureNative kernel.
Linux --no-daemon --project-cache-dir build/gradle/root/cache. BuildProduct rgn_java,
kernel et arbres réutilisés, javac -h ; aucun test exe natif, SDK copie ou campagne
complète. Les maps de racines et chemins de prêt ne sont pas réintroduits.

La qualification de nommage/format du lot englobant couvre les handlers qui
instancient le nouveau support et ses headers, pas seulement les déclarations.
Sources primaires et contrat dans docs/architecture.md ; aucune mesure CPU/RSS
revendiquée. Ce refactor technique ne ferme pas le basculement du DSL public.


<a id="jni-ground-owners"></a>
## T172/P46 — Ground JNI et son sampler complet

Lot du 13 novembre 2026, [contrat et sources](architecture.md#jni-ground-owners).
**34/34 catégories distinctes passent sur Windows/Linux**, dix-sept par OS :
JniGroundContract geometry/contracts/ownership/resources/consumers ;
JniModelOwnersContract creation/captures/physics/resources/diagnostics ;
JniContextContract composition/contracts/ownership/resources/consumers ;
GeometryValuesContract frames/contracts. Les vingt contrôles du dispatch commun
sont inclus, pas additionnés. Les replays de Ground ne créent pas de nouveaux cas.

- Géométrie : vraie rasterisation Recast, topologie valide, pages vertices/
  polygons/corners, import en doubles locaux et six frames avec origine 1e12,
  copies indépendantes d'une liste source ensuite modifiée, vraie réutilisation
  opt-in avec nouveau token de géométrie et topologyReused natif.
- Contrats : plage/capacité/work de pages, refus atomique sans donnée, variante
  de réutilisation explicite, provenance géométrique, triangle cap avant get d'un
  producteur hostile, indices uint32 non représentables refusés sans coercition,
  vrai diagnostic natif ImportIssue.CORNER pour l'indice représentable invalide.
- Ownership : mesh share après fermeture source, contexte partagé puis fermé
  avant avance du plan, mêmes contrôles callback partagés, sampler multi-états,
  QueryContext/sink/scratch expirés au retour, Thread et Thread virtuel suspendu.
- Ressources : build raster et import aux caps réellement mesurés exacts, puis
  réductions de work/input/temp/retained/cells/peer refusées. Pages sous grant
  exact, sampler control refusé avant appel hôte, ni données ni budgets cachés.
- Consumers : même contexte/requête/profil/plan C++ que Volume, séquence physique
  réellement préparée, frames WORLD de six axes jusque dans endpoints et grande
  origine, raster et import ; première cause identique, refus work/scratch et
  MISSING_DATA sans fausse cause, invalidation par révision sampler, réentrée owner
  rejetée, support absent refusé. Un hôte ignorant sink=false ne produit aucun
  état ni débit supplémentaire ; le refus stateLimit reste MEMORY_LIMIT.

La vue GroundSampling.View lit le vrai mesh pendant le callback : inspect et
lookups polygon/corner/vertex, copies d'éléments sous crédit natif, indices
invalides sans donnée/travail, WORK_LIMIT sans renouvellement si grant épuisé.
Vue/sink et arena expirent ensemble ; metadata inspectée reste un record durable.
Les cinq catégories Ground sont rejouées après ajout de cette capacité ; les douze
régressions de sources inchangées restent acquises. Les helpers de fixtures de
JniContextContract exposent seulement leurs données, sans nouvel algorithme Java.

Le premier passage avait repris les données du vol : anchors sans support et
modèle EndpointSupport.FORBIDDEN. Ground StateSink exige support ; corriger les
fixtures et utiliser EndpointSupport.REQUIRED, pas le kernel. Le point transmis au
sampler est LOCAL, mais les états offerts sont WORLD : documentation et fixtures
corrigées, puis six frames physiques explicitement vérifiées. L'audit de nommage
a aussi refusé active_ (champ statique soumis à VariableCase), renommé active sans
changer .clang-tidy ; Ground rejoué après recompilation ciblée du sampler.

Commandes : `:rgn-java-bindings:testJniGround{Geometry,Contracts,Ownership,Resources,Consumers}Java`,
les cinq `testJniModelOwners…Java`, cinq `testJniContext…Java` et
`testGeometryValuesFramesJava` / `testGeometryValuesContractsJava`, accolades comme
abréviation. --offline --console=plain --continue '-Prgn.jobs=2',
-x :rgn-java-bindings:generateFfm -x :rgn-kernel:configureNative. Linux ajoute
--no-daemon --project-cache-dir build/gradle/root/cache, JDK25 /usr/lib/jvm/java-25-openjdk-amd64 ;
Windows temurin-25.0.3+9 et MinGW CLion 2025.3 dans PATH. BuildProduct rgn_java,
javac -h, kernel réutilisé inchangé. Le replay après renommage C++ utilise cmake
--build <arbre existant> --target rgn_java puis cinq JVM directes -Xcheck:jni,
main/JAR/classes conservés. La vue callback nouvelle nécessite javac -h puis les
cinq tâches Ground. Aucune génération FFM, exe natif, campagne Studio/Paper ou SDK copie.

Qualité finale : clang-format22.1.8 write/check, 617 fichiers possédés, zéro
changement restant. Naming sur neuf vraies TU finales (operations ; ground values/
mesh ; context ground_sampler/context ; navigation values ; mouvement callbacks/
model/world), headers javac Linux finaux : 68 fichiers analysés, zéro diagnostic,
zéro modifié non analysé ; 549 autres hors scope. Base naming/current réutilisée,
JSON conservé en mémoire seulement. Java tokens/idempotence/imports/UTF-8 vérifiés.
JNI2/C25 inchangés ; aucun compteur n'est présenté comme CPU ou RSS. Les replays
Ground après la vue callback n'augmentent pas 34/34 ; modèles/contextes/valeurs
non modifiés conservent leurs passages précédents dans ce lot.

Les propriétaires restent internes avant bascule publique. GroundHost.Sampler
historique n'est pas prétendu multi-états ; ses consumers actifs restent en place.
Mixed/providers/sources/custom registries, sessions/autorité/smoothing/suivi et DSL
public demeurent requis. Aucune mesure CPU/RSS ni certification Minecraft/production.
Les licences Recast, steering.txt utilisateur et le stash ABI26 sont préservés.

<a id="jni-ground-sink-refusal"></a>
## T172/P46 — conserver les refus du sink Ground

Le 13 novembre 2026, correction du [passage natif/Java](architecture.md#jni-ground-sink-refusal).
Les cinq categories JniGroundContract geometry/contracts/ownership/resources/
consumers passent sur Windows et Linux, **10/10**. Le test resources ajoute un
GroundSource.bytes=500 : le sampler a bien commence, la croissance du vrai sink
PMR est refusee, resultat MEMORY_LIMIT sans Throwable Java fabrique. Le test mixte
a initialement reproduit CALLBACK_FAILURE avec une OOME fabriquee ; ce symptome
a motive la correction generique, aucune exception de fixture dans le produit.

Apres recompilation ciblee rgn_java, les cinq categories Ground sont rejouees.
Le dernier ajout resources est compile seul avec javac -cp <classes:jar> -d
<classes> JniGroundContract.java, puis JVM directe -Xcheck:jni, native access
explicite, rgn.JniGroundContract <rgn_java.dll|librgn_java.so> resources.
Sous Windows, separateur de classpath point-virgule ; Linux deux-points.
JDK25, memes arbres/classes/libs que le lot Ground precedent, aucun SDK copie,
exe de test natif, regeneration FFM ou campagne generale. Les replays ne sont
pas des categories supplementaires. Aucune mesure CPU/RSS revendiquee.
Le vrai OOME explicite de l'hote est aussi verifie dans le lot composition ;
il n'est pas absorbe par ce catch limite au sink C++.
