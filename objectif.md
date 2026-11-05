# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T17a.1 : séparer stratégies et backend partagé

### Contexte et exigences

L'utilisateur rappelle explicitement : un fichier par algorithme de recherche,
incrémental, smoothing et steering ; implémentations dans un sous-package dédié,
sans les mélanger aux registres/composition/backend. La règle précédente était
incomplètement appliquée : A*/Dijkstra dans best_first.cpp et modes steering au
même niveau que leur registre. Corriger maintenant avant toute extension ORCA.
T17a est [terminée dans son périmètre](docs/kernel.md#observed-neighbors) ; son
essai d'inlining a été rejeté et le runtime restauré. Les arbres/SDK utilisés
pendant l'essai seront actualisés par la validation de cette tranche.

U05/U07/U12 : familles extensibles, mémoire sobre, petits commits/push et retrait
des chemins remplacés. U02 reste la cible multi-agent ; cette organisation ne
qualifie ni un nouveau solveur, ni un évitement. Préserver steering utilisateur,
upstreams/licences/Foxglove, main et travail seul ; aucune nouvelle API publique.

### D54 — Décisions avant code

L'organisation est une exigence utilisateur, pas une conclusion scientifique.
Réaliser dans les propriétaires existants :

- steering/algorithms : neuf implémentations nommées ; smoothing/algorithms :
  greedy_shortcut. Registre et déclarations privées restent à la racine ; helpers
  communs sous detail, sans copie de physique ou nouvel owner.
- planning/search/algorithms : a_star.cpp et dijkstra.cpp. Leurs fichiers portent
  réellement le calcul du classement g+h / g, pas seulement un alias de factory.
  Le moteur best-first demeure unique sous search/detail, avec heap, budgets,
  calcul exact, réouvertures et gardes communs. Le registre compose les factories.
- planning/incremental/algorithms : lpa_star, d_star_lite, d_star ; session et
  récurrence consistante communes sous detail. Aucun solveur recopié par fichier.
- avoidance/algorithms : bvh_neighbors ; composition du builder dans
  avoidance/neighborhood.cpp, déclarations privées communes. Identités, indices,
  observations et quotas inchangés ; pas d'alternative factice.
- Actualiser CMake (cible normale et instrumentée), includes, outils/scripts et
  documentation active. Git garde les anciennes preuves attachées à leurs bases.
  Retirer les anciens chemins et dossiers vides, sans toucher aux références.

Le moteur statique reçoit une fonction de classement native immutable, sans
capture/allocation/état par agent supplémentaire. Appel indirect par état relaxé,
coût constant hors calcul exact ; ce coût n'est pas présenté comme un gain CPU.
Alternatives : instancier tout le moteur par template (duplique le propriétaire
compilé), déplacer seulement les factories (fichiers vides de logique), recopier
les solveurs (divergence de garanties). Conserver un backend et un contrat privé
minimal est préférable. Aucun changement des clés de registre ni de sémantique.

Trois sources indépendantes relues :
[Core Guidelines SF/I](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-source)
(cohésion/dépendances/interfaces), [ISO dcl.fct](https://eel.is/c++draft/dcl.fct)
(contrat typé des fonctions, pas de framework requis),
[CMake target_sources](https://cmake.org/cmake/help/latest/command/target_sources.html)
(propriété et chemins explicites des unités de compilation). Elles motivent
mécanismes/frontières, sans prétendre imposer ce layout. Les algorithmes existants
et leurs sources restent documentés dans docs/kernel.md ; pas de nouvel algo.

### Réalisation et critères de fin

1. Inventorier stratégies/calculs/backend ; vérifier les chemins dans CMake,
   scripts et consommateurs avant déplacement. Écrire le scope ciblé avant tests.
2. Déplacer les implémentations et helpers, séparer le classement A*/Dijkstra
   dans leurs fichiers réels. Une seule boucle best-first et un seul propriétaire.
3. Rebuild et tests des seules familles touchées Windows/Linux et instrumentation
   ciblée, package/SDK existants et consommateurs. Rejouer les scopes des familles
   déplacées ; aucun full run par défaut. Formatter et naming sur fichiers concernés.
4. Vérifier absence d'anciens chemins actifs et de dossiers vides ajoutés. Documenter
   organisation/résultats/limites dans docs/, actualiser remaining sans cocher ORCA,
   commits/push segmentés puis remplacer cette tâche par l'évitement T17b.

### Prochaine action

Séparer les implémentations conformément à D54, puis compiler/valider leurs
familles. Aucun besoin d'approbation supplémentaire ni blocage identifié.
