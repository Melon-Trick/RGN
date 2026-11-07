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

### P02 — Transport explicite du Volume

Ajouter une entrée C compatible avec l'ABI existante. Le classificateur
d'AABB locales est emprunté pendant la construction ; le validateur
de corps reste sous la durée de vie du plan commun. Les ancres, leurs
vitesses, les variantes, la gravité et les phases restent en coordonnées
locales. L'origine situe le domaine et l'hôte gère ses conversions.
Un état de couverture incertain ne certifie jamais un espace libre.
Les quotas bornent séparément la conversion, l'arbre, la source et la
recherche. La limite d'accélération de contrôle reste une donnée du modèle.

Transférer une grille dense imposerait le coût du domaine entier à
l'hôte. Réutiliser le sampler Ground masquerait la couverture et
inventerait des supports. Le classificateur conserve les distinctions
de l'arbre, avec une responsabilité hôte sur les régions fermées et
la stabilité de la révision pendant ses callbacks.
[Museth, volumes hiérarchiques](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf) ·
[LaValle, planning avec contraintes différentielles](https://lavalle.pl/planning/ch14.pdf) ·
[OpenJDK, upcalls générés](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md)

### P03 — Un propriétaire Java et deux durées de vie

Ajouter la requête et l'hôte Volume avec les records générés depuis
le même en-tête. Le classificateur et les buffers de transfert vivent
dans l'arène d'ouverture ; le validateur vit dans l'arène du plan.
Le plan, ses statuts et ses phases réutilisent les types de la façade
Ground pour garder la compatibilité des consommateurs existants.
Un second propriétaire Java dupliquerait les règles de fermeture,
de thread et de traitement des exceptions. Le nom qualifié du type
partagé reste lié à la façade historique pendant cette tranche.
[OpenJDK, upcalls jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md) ·
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) ·
[Microsoft, passage des records x64](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention)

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

Le [raccord C](docs/build.md#c-volume-preparation) passe avec la
régression C Ground sous Windows et Linux x64. Générer les types et
les upcalls Volume, brancher la façade Java sur le propriétaire de
plan existant, puis qualifier la parité et le rejet après fermeture.
