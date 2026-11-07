# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T66 — Qualifier la préparation Volume depuis le binding généré

### Contexte et exigences

U05, U18, U19 et U21 demandent une API de navigation commune,
avec des bindings Java vérifiables et des mondes sur support
ou en volume. La [préparation Ground en Java](docs/build.md#java-ground-preparation)
utilise déjà le contrat C et les appels FFM générés. Le
[provider Volume](docs/kernel.md#volume-provider) et sa
[recherche de mouvements](docs/kernel.md#volume-movement)
ont leurs contrats C++ qualifiés.

### P01 — Réutiliser le noyau et le transport existants

Auditer les champs, les callbacks et la propriété de la
préparation Ground avant de proposer la frontière Volume.
Réutiliser le contrat généré pour les éléments communs.
Les régions, ancres et variantes Volume restent explicites
et les opérations physiques restent dans le noyau et l'hôte.

Un solveur Java dupliquerait les décisions physiques et les
limites numériques. Une façade qui masquerait les paramètres
Volume derrière ceux de Ground perdrait les distinctions de
couverture et d'occupation. Une API C avec des records
versionnés et des arènes bornées doit conserver ces
distinctions et les échecs observables.
[OpenJDK, guide jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) ·
[Oracle, arènes Java 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[Microsoft, ABI x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention)

### Critères de fin

1. Préparer depuis C et Java un trajet Volume avec le même
   noyau, en conservant les ancres, les phases et le statut.
2. Vérifier la parité sur un trajet direct, un détour et un
   refus de couverture, de quota ou de données invalides.
3. Prouver les limites et durées de vie des données hôtes
   et des callbacks, y compris après fermeture ou révision.
4. Générer et rejouer les tests ciblés Windows et Linux x64,
   avec les régressions directes de préparation Ground.

### Prochaine action

Auditer l'en-tête C, le générateur Gradle et le propriétaire
du plan Ground. Suivre les données du provider Volume et
identifier les représentations communes réutilisables.
