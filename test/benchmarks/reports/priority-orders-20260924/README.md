# PLAN-001 — priorités de réservation bornées

24 septembre 2026, Windows ARM64 Release, ABI 1.85.

Un agent immobile peut bloquer le trajet d'un autre tant que son départ n'est
pas planifié. `.delay().orders(n)` en C++ et `.delay(true).orders(n)` en Java
essayent au plus `n` permutations de priorité, en commençant par l'ordre fourni.
Chaque tentative conserve les mêmes départs occupés, corps tiers, quotas et
limites d'attente. Les routes ne sont pas changées. Table et horaires ne sont
publiés qu'ensemble, dans l'ordre des observations d'origine.

Studio expose ce budget dans la Chronologie et l'utilise dès l'admission initiale
du groupe ; scène, snapshot, rapport et headless conservent la même option.
Le défaut reste un seul ordre. Les préfixes C ABI antérieurs restent acceptés.
Les annulations et échéances des replans sont revérifiées pendant les tentatives
et avant publication, sans appeler les providers sous le verrou de la table.

## Validation retenue

- L'ordonnanceur de `7b71d89b` échoue au test des deux priorités. Le probe adapte
  uniquement sa signature privée au quota ajouté ; son algorithme reste intact.
- Deux agents arrivent avec le deuxième ordre ; trois agents interdépendants
  exigent le sixième. Dix arrivées natives au total dans les deux directions,
  séparation vérifiée à chaque pas. Un quota trop petit ne publie aucun fragment.
- Le contrôle tardif d'interruption refuse un horaire déjà calculé et conserve
  la table ainsi que le buffer de sortie. Les quotas de points et corps tiers
  restent couverts par les anciens contrats.
- Windows **205/205**, dont les 96 replays Recast initiaux/édités, deux directions.
  Après ajout du contrôle d'interruption : **10/10** contrats ciblés, dont les
  corpus Studio réservations/reprise/recalage/freinage/départs temporels.
  Après explicitation des paramètres internes : **3/3** contrats ciblés.
- Profil minimal **132/132** ; Java FFM/layout, exécution de deux agents
  réordonnés et publication Gradle passent. Les messages `libunwind` restent
  conservés dans la sortie Java terminée avec succès.
- Parité **457 fonctions / 42 configurations** ; trois tests du garde de parité,
  génération de configuration et contrôle des racines IDE passent.
- Douze unités clang-tidy passent. jscpd conserve quatre clones d'imports Java,
  **0,05 %**, donc refuse encore le seuil zéro. L'audit AST final retrouve les
  **157 erreurs de parsing** antérieures, 1 401 fichiers / 8 117 méthodes ; aucun
  nouveau groupe substantiel de corps exactement identiques en production.
- navigation-engine, path-following et trajectory passent huit tours alternés,
  contrôles référence et seuils inchangés : `diagnostic_passed: true`. Le verdict
  global faux indique une comparaison bornée, pas une campagne complète. Ces
  benchmarks mesurent les consommateurs historiques, pas toutes les permutations.

Les 96 cas physiques Recast gardent le bilan du lot précédent : 40 arrivées,
un refus de suivi, 35 routes à transitions non prises en charge et 20 refus
initiaux. Ce lot ne transforme pas les contrats verts en 96 arrivées physiques.
Pas de nouvelle campagne WSL/macOS ni d'inspection CLion.

## Portée et rejeu

Recherche bornée de priorités sur routes cinématiques fixes, pour corps au repos.
Ce n'est pas CBS ni une preuve d'optimalité ou d'absence de solution. Actions,
modèles dynamiques, autres chemins, arbitrage de congestion, adaptateurs fins,
formations/CBS et GPU restent ouverts dans PLAN-001. Les quotas de points restent
appliqués ; le scratch n'est pas encore admis dans le budget transversal en octets.

Rejouer CTest `reservation-batch`, `reservation-recovery`, `reservation-replan`,
`editor-reservations` puis les corpus existants. La régression Java fait partie
de `JavaBindingTestSuite`. L'archive conserve commandes et sorties, y compris les
diagnostics corrigés ; les grandes listes AST sont remplacées par leur résumé,
leur empreinte et la liste des fichiers non parsés.

L'image est issue du rapport natif Studio. Les deux agents peuvent démarrer en
même temps : c'est la priorité d'allocation qui libère le passage, pas une attente
imposée. Les temps affichés sont des mesures uniques, pas un comparatif.

![Horaires exécutés](timeline.png)
