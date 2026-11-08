# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T141 — Chaîne mixte et mouvements de liaison sélectionnés

### Contexte et exigences

U18–U25 demandent une composition native unique pour les domaines, avec
des mouvements fournis par l'hôte et la même maîtrise côté Java.
[T140](docs/build.md#shared-native-navigation-profile) a qualifié le
profil partagé par Ground et Volume. Le transport mixte prépare déjà
un trajet sol–volume–sol et conserve une seule autorité. Il reçoit
encore des tableaux de mouvements anonymes et construit à chaque
ouverture les deux modèles de liaison. Les sessions incrémentales,
opérateurs et conditions restent dans le backlog.

### Décisions à éprouver

Composer Ground, Volume et ports dirigés à partir du profil résolu.
L'hôte choisit explicitement les clés compatibles avec chaque source,
ainsi que le mouvement et la durée de chaque liaison. La configuration
résolue reste immuable. Les états des ports, les repères, les variantes,
la géométrie, les callbacks et les quotas de tentative restent propres
à la demande. Conserver la validation de l'ensemble du corps, les
tolérances de transformation et la protection des liaisons au lissage.

`mixed_navigation.cpp` assemble déjà deux sources via
`JoinedMovementSource`. Le builder refuse actuellement une sélection
résolue associée directement à une source avancée. Vérifier la voie
existante `withoutMovementSelection()` après la résolution des rôles,
en conservant les modèles autorisés dans les sources et la provenance
nécessaire au diagnostic. Reprendre le même chemin de composition et
d'exécution dans les appels historiques et dans la nouvelle chaîne.
Un second moteur mixte doublerait les validations et les durées de vie.
Une sélection implicite des rôles pourrait attribuer un mouvement
valide à un port que l'hôte n'a jamais autorisé.
[Fowler et Evans, composition fluide](https://martinfowler.com/bliki/FluentInterface.html) ·
[C++ Core Guidelines, propriété explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#r20-use-unique_ptr-or-shared_ptr-to-represent-ownership) ·
[Oracle, arènes FFM et durée de vie](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html).

### Validation et prochaine action

Auditer les limites, la conversion des ports, les transformations et
les permissions de lissage du transport mixte avant de définir l'entrée
commune. Qualifier un trajet sol–volume–sol avec les états exacts aux
jonctions et un reçu d'arrivée. Exercer une clé ou durée incompatible,
un refus physique de liaison et un budget de tentative insuffisant.
Comparer les traces des clients C++ et Java sur Windows et Linux.
Rejouer les contrats mixtes directs et les régressions du profil
commun. Documenter la matrice, l'exemple et les limites dans
[docs/build.md](docs/build.md).
