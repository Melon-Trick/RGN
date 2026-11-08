# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T139 — Première chaîne robotique native et son binding Java

### Contexte et exigences

U19–U25 demandent des chaînes de composition C++ qui s'étendent
aux profils réutilisables, demandes par agent ou groupe, opérateurs,
conditions et politiques de reprise. L'utilisateur a approuvé la
direction `profile(...).body(...).movements(...).routing(...)`
puis `navigation.agent(...).usingProfile(...).in(...).goal(...).open(...)`.
Java expose le même contrat via de vrais appels natifs. Un DSL
textuel reste possible au-dessus du modèle et relève d'un lot ultérieur.
Minecraft reste un adaptateur hôte et sort de la qualification de base.
T138 reste ouverte dans [remaining.md](remaining.md).

### P01 — Assembler un profil, une demande et un propriétaire existant

Séparer la composition réutilisable d'un profil, la demande portant le
but et l'agent, et l'exécution avec observations et reçus. Commencer
par une chaîne Ground avec mouvements sélectionnés, recherche, passes
ordonnées de lissage et suivi. Réutiliser la résolution des profils,
le constructeur de navigation, le registre et l'autorité existants.
Le corps, le monde et les mouvements sont fournis par l'hôte. Les
quotas et la politique d'admission restent explicites. Protéger les
durées de vie des vues, profils, callbacks et états préparés.
Faire apparaître les séquences de passes, la composition par canal
et les conditions comme des concepts distincts, sans promesse
d'opérateurs actifs avant leur qualification. Un interpréteur séparé
introduirait une deuxième sémantique et des coûts supplémentaires.
Une collection de setters indépendants laisserait les combinaisons
incompatibles difficiles à diagnostiquer.
[Fluent Interface, exemple de Fowler et Evans](https://martinfowler.com/bliki/FluentInterface.html) ·
[C++ Core Guidelines, interfaces et durées de vie](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) ·
[ROS 2 Actions, identité de requête, progrès et annulation](https://design.ros2.org/articles/actions.html).

### P02 — Faire fonctionner la même chaîne en Java

Ajouter la façade Java organisée par rôle et par famille de catalogue.
Les adaptateurs Java construisent les entrées typées et délèguent
l'ouverture, la validation, les opérations et la libération au noyau
par le transport C et les liaisons FFM générées. Auditer les symboles
existants avant d'en ajouter. Les nouveaux symboles couvrent les
capacités ou durées de vie que le transport existant ne représente
pas. Le constructeur Java peut vérifier la forme d'une entrée. Le
noyau reste l'autorité des règles métier, des quotas et des refus.
La façade conserve l'accès aux propriétaires natifs existants et
aux réglages avancés. Tenir dans la documentation des bindings une
matrice des capacités C++, C et Java, avec les symboles de transport,
les tests de parité et les manques précis. Inclure les révisions,
les budgets, les phases, les callbacks, les commandes et reçus,
l'arrêt et la reprise, et la fermeture des handles. Une capacité
exposée par la chaîne doit rester pilotable par le consommateur Java.
Vérifier une ouverture réelle de bibliothèque, les callbacks vers
l'hôte, les statuts, la fermeture et la parité avec le parcours
C++ sur le même corpus. Un banc Minecraft seul ne prouverait pas
la portabilité de la chaîne.
[OpenJDK, FFM et contrôle des durées de vie](https://openjdk.org/jeps/454) ·
[OpenJDK, génération de bindings C](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) ·
[C++ Core Guidelines, frontières et propriétaires](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines).

### Critères de fin

1. Une chaîne Ground concrète crée un profil réutilisable, prépare
   un trajet, compose lissage et suivi, et exerce l'arrêt observé.
2. Le même parcours passe en C++ et en Java par la bibliothèque
   native. Comparer les états, phases, reçus, callbacks et résultats
   de refus, notamment profils incompatibles, quota et fermeture.
3. Livrer des exemples et tests ciblés sur Windows et Linux. Garder
   dans le backlog les autres domaines, opérateurs, conditions
   et coordinations qui ne sont pas encore qualifiés.

### Prochaine action

La première demande `agent(...).from(...).goal(...)` ouvre le
plan existant dans le noyau. Ground, Volume, mixte et graphe
déclaré utilisent ce chemin dans le transport C. La façade
Ground Java permet de réutiliser les entrées du profil et
renvoie le plan natif pour le lissage, le suivi et les reçus.
Les contrats ciblés passent sur les deux OS, avec génération
FFM Linux depuis l'en-tête courant et appels natifs.
[Matrice initiale et validation](docs/build.md#java-robotics-dsl-control).

L'annulation explicite du plan avant admission est exposée via
`Plan.cancel()`, avec un rapport consultable et une fermeture séparée.
Le noyau possède la transition et le transport C renvoie son état.

La chaîne Ground expose la résolution d'un profil natif avec sélection
nommée et budget de préparation propre. Chaque ouverture donne à son plan
le monde, les observations et les callbacks hôte. Les tables de mouvements
et de suivi sont partagées par les propriétaires natifs existants et les
plans restent valides après fermeture du profil. La préparation d'un
handle opaque permet de libérer les entrées FFM après l'appel et évite la
reconstruction à chaque ouverture. Le chemin direct demeure pour les
entrées anonymes et les options orientées. [Contrat, alternatives et sources](docs/build.md#java-robotics-dsl-control).

Le corpus Ground compare directement cinq scénarios C++/Java, de la
sélection des mouvements aux reçus d'arrêt. La sonde C++ utilise les
propriétaires publics. Le test JVM passe par la bibliothèque FFM et
compare les traces en mémoire. Les budgets restent vérifiés par interface.
[Corpus, portée et sources](docs/build.md#java-robotics-dsl-control).

Étendre la comparaison directe au lissage et au suivi du même trajet.
Exercer une permission de guide valide et un refus sur révision ou
permission incompatible, comparer la publication, l'admission et la
preuve d'arrêt. Vérifier ensuite les critères de fin de T139 avant de
remplacer ce bloc.
