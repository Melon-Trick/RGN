# PLAN-001 — Lots natifs de chemins, 22 septembre 2026

Référence : `6e4365e6da0ea0033cdbb380f891b6b518c39fa8`. Windows et Linux ARM64,
Release. [Contrat public et exemples](../../../../docs/path_batches.md).

Le lot autonome retient son provider et les politiques des requêtes. Il exécute
des chemins complets avec un nombre borné de workers, conserve l'ordre des entrées
et expose annulation, échéances, statuts individuels et quota de résultats. Un
changement de révision invalide tous les chemins du lot. C++/ABI C 1.68/Java
partagent l'implémentation ; les trois réglages disposent d'une configuration
chaînée. Les providers Ground capturés restent utilisables après fermeture de
leur propriétaire C/Java.

## Défaut reproduit et correction

Les premiers lots concurrents du corpus Recast sous Linux ont produit deux
segfaults et une boucle dans `getPathToNode`. Le backtrace montre deux recherches
utilisant le même pool de nœuds mutable Ground. Le provider loue désormais son
scratch exclusif ; une requête concurrente ou réentrante obtient un scratch privé,
admis par le budget disponible avant allocation. Aucun verrou bloquant ne traverse
un callback hôte. Les builds Ground C++ restent à sérialiser contre les requêtes.

La régression réentrante échoue avec l'ancienne unité de requête Ground et passe
avec la correction : une recherche imbriquée sans budget doit être refusée, une
recherche normalement admise et sa requête parente doivent réussir. Le fixture
initial sur une seule face déclenchait son callback après la recherche ; il a été
remplacé par un anneau à contourner, avec callback pendant l'expansion.

## Validation conservée

- Windows : 153/154 contrats dans la première campagne fonctionnelle. L'unique
  échec était le manifeste des exports C, oublié puis corrigé. Son rejeu et les
  21 benchmarks historiques isolés passent : **175 tests distincts validés au
  total**, sans prétendre à une unique invocation verte de 175 tests.
- Linux : **4/4** (lots et trois corpus Recast). Les échecs initiaux et le
  backtrace sont conservés. Le corpus vérifie **736 comparaisons** lot/unitaire,
  monolithique/streaming, deux sens et terrain initial/modifié.
- Contrat natif : Ground, Volume, Surface, workers 1/2/4, quotas, annulation avant
  et pendant l'exécution, entrées invalides, échéances et révisions périmées.
- Profil minimal Windows : **2/2** (lots et exports). Suites Java complètes sur
  profils complet et minimal : réussies, dont ownership, callbacks et résultats
  indépendants. Spotless réussi ; parité **395 fonctions C / 28 configurations**.
- Clang-tidy : **8 unités, zéro diagnostic**. Audit AST : 1 240 fichiers,
  7 251 méthodes et 141 fichiers avec erreurs de parse ; aucun doublon exact
  substantiel de production détecté. Cela ne clôt pas le lint global LINT-002
  ni ne prouve l'absence universelle de duplication.
- Générateur de configuration, propriétés des sources, mappings IDE et
  `git diff --check` : réussis. L'éditeur graphique est recompilé ; les tests
  headless et visuels historiques passent, sans lancement de l'interface.

## Coût mesuré de la correction Ground

Comparaison isolée de l'ancienne unité `ground_navigation_query.cpp` avec la
nouvelle, liée aux mêmes objets candidats. Ce ne sont **pas deux builds complets
du dépôt**. Huit tours alternés avec contrôles de référence, via le framework et
les seuils inchangés de `native-common.json` ; les quatre comparatifs passent.

| Benchmark | Référence médiane (ms) | Candidat médiane (ms) |
| --- | ---: | ---: |
| Ground navigation | 180,226 | 190,423 |
| Ground streaming | 328,171 | 331,601 |
| Ground scénarios | 28,991 | 30,250 |
| Navigation Engine | 54,695 | 55,959 |

Le correctif a un coût mesurable ; aucun gain de vitesse des lots n'est revendiqué.
Les charges courtes peuvent coûter davantage avec plusieurs workers. REG-002 et
la fiabilité temporelle WSL restent ouverts.

## Preuves et limites

[Archive](evidence.zip) : journaux initiaux et corrigés, XML CTest, résultats Java,
parité, lint/duplication, comparatifs, scripts de rejeu, sources du lot et manifeste
SHA-256. [Image](obstacle-3d.png) : régression native historique d'obstacle,
conservée pour vérifier le rendu et les chemins ; ce n'est pas une mesure de débit
des lots.

Le quota borne les résultats retenus, après retour du backend, et non la mémoire
de pointe, les requêtes stockées, les piles ou le scratch de recherche. Un provider
mutable doit honorer son contrat de génération et de concurrence. Les requêtes
groupées Engine, les commandes de lot dans l'éditeur et la résidence anticipée
restent ouvertes. Congestion, réservations, LPA*/D* Lite, flow fields, formations,
CBS/MAPF, carving et GPU ne sont pas livrés par ce lot.
