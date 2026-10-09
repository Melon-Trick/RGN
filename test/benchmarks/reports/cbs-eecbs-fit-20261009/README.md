# EECBS : adéquation à RGN et limites de consolidation

Étude du **9 octobre 2026**, PLAN-001 / ARCH-001, sur RGN `f1d557cd` et
EECBS `06ec70585dc4ad73177580a4ef91138335fd4d24`. Lecture du papier et des
sources des auteurs, copie de recherche isolée sous `build/references`.
**Aucun comportement intégré, aucun solver externe exécuté, aucun gain RGN
démontré dans ce lot.** Les composants Boost requis ne sont pas présents dans
l'inventaire WSL consulté ; cela ne bloque pas cette revue des contrats.

## Décision

EECBS est un candidat sérieux pour améliorer la sélection des nœuds de notre
recherche bornée. Son algorithme EES peut être adapté derrière nos contrats de
recherche ; sa distribution actuelle n'est pas un remplacement directement
compatible avec le CBS physique de RGN. Le mode RGN `boundedArrival` utilise
actuellement un focal guidé par coût d'arrivée/plancher/serial, sans estimation
apprise : il **n'est pas EECBS**.

Le [papier AAAI2021](https://idm-lab.org/bib/abstracts/papers/aaai21a.pdf),
§3.2–3.4, distingue estimation de coût restant, estimation de distance et borne
admissible. EES combine trois files et apprend des erreurs observées pendant
la recherche. L'estimation guide ; elle ne certifie jamais le coût final.
La garantie bornée repose sur le coût réel comparé au facteur multiplié par
le plancher admissible global. Ce mécanisme est pertinent pour explorer
d'autres branches tout en conservant la garantie publique. Il ne prouve ni
un gain dans notre domaine ni le respect de nos plafonds.

## Taille : moins de fichiers, davantage de code dans les unités

[Inventaire reproductible](inventory.json), lignes comprenant commentaires et
lignes vides. Les périmètres sont explicitement différents.

| Périmètre | Fichiers | Lignes |
| --- | ---: | ---: |
| EECBS `inc` (`.h`/`.hpp`) | 19 | 1 924 |
| EECBS `src` (`.cpp`) | 19 | 9 189 |
| RGN privé `motion/control/cbs` (`.h`) | 170 | 6 850 |
| Sous-ensemble RGN `cbs/search`, rétention incluse | 13 | 693 |

Les 38 fichiers EECBS regroupent moteur, bas niveau, contraintes, MDD,
heuristiques et raisonnements de symétrie. Le périmètre RGN exclut scheduler
`.cpp`, services partagés, API publique, transports et tests. Ce tableau ne
compare donc pas la taille complète des deux produits. Il invalide cependant
l'équivalence « peu de fichiers = peu de code ou peu de mémoire ».

Notre découpage reste excessivement fin pour plusieurs helpers : 41 headers
dans `pairs`, 33 dans `coupling_bounds`. Les règles du projet demandent des
contrats et une unité par stratégie sélectionnable ; elles n'imposent pas un
header par petite opération. Regrouper les valeurs/helpers cohérents reste
compatible avec ces règles. Réécrire seulement les 13 headers de recherche
ne simplifierait pas ces services périphériques.

Le graphe lexical rejoint 160 headers privés CBS depuis `native/src`, neuf
seulement depuis les tests/outils étudiés, et laisse un header de 22 lignes
non rejoint (`pair_matching/integral_triangle_disjoint.h`). Ce n'est pas une
preuve d'usage à l'exécution, ni de disuse : prétraitement, instanciation,
includes relatifs et consommateurs optionnels ne sont pas établis par ce scan.
Les neuf headers et le header non rejoint sont des candidats à une revue de
placement/discovery complète ; aucune suppression automatique.

## Compatibilité des contrats

Les liens suivants ciblent la copie des auteurs au SHA étudié.

| Aspect | Source EECBS vérifiée | Conséquence RGN |
| --- | --- | --- |
| Monde et déplacement | [`Instance.h`](https://github.com/Jiaoyang-Li/EECBS/blob/06ec70585dc4ad73177580a4ef91138335fd4d24/inc/Instance.h) : grille non pondérée à quatre voisins ; `PathEntry` contient une position entière | Garder l'adaptateur physique et ses unités. L'idée EES n'exige pas cette grille ; l'implémentation complète l'utilise. |
| Conflits et objectif | [`CBS.cpp`, `findConflicts` / `validateSolution`](https://github.com/Jiaoyang-Li/EECBS/blob/06ec70585dc4ad73177580a4ef91138335fd4d24/src/CBS.cpp) : coïncidence de sommet, échange d'arête à pas entier, présence au but ; coût = longueur des chemins | RGN certifie les corps balayés, prévisions et arrivées au repos. Remplacer cet oracle par les collisions de grille ferait perdre notre contrat physique. |
| Replanification | [`SingleAgentSolver.h`](https://github.com/Jiaoyang-Li/EECBS/blob/06ec70585dc4ad73177580a4ef91138335fd4d24/inc/SingleAgentSolver.h) et `ECBS.cpp` : interface virtuelle de recherche de chemins sous contraintes ; chemin et plancher retournés | RGN choisit dans un catalogue fourni, avec départs quantifiés/horizon borné. EES ne crée pas de nouvelles routes ni d'attentes intermédiaires dans ce catalogue. Un low-level générateur serait une capacité distincte. |
| Sélection et apprentissage | [`ECBS.cpp`, `selectNode`](https://github.com/Jiaoyang-Li/EECBS/blob/06ec70585dc4ad73177580a4ef91138335fd4d24/src/ECBS.cpp), [`CBSHeuristic.cpp`](https://github.com/Jiaoyang-Li/EECBS/blob/06ec70585dc4ad73177580a4ef91138335fd4d24/src/CBSHeuristic.cpp) : trois files ; statistiques après expansion | Le port Open existe, mais `push/pop` seul ne fournit pas les observations parent/enfants. Définir explicitement ownership, observations payées/incomplètes et mises à jour des priorités avant un prototype. |
| Mémoire et durée de vie | [`CBS.h`](https://github.com/Jiaoyang-Li/EECBS/blob/06ec70585dc4ad73177580a4ef91138335fd4d24/inc/CBS.h), `ECBS.cpp` : allocations STL/Boost, nœuds conservés dans `allNodes_table`, trois handles par nœud ; limite temps/nœuds | Aucun budget d'octets partagé n'est exposé dans les interfaces étudiées. Peu de fichiers ne qualifie pas la mémoire. Tous les index/estimations d'une adaptation doivent être admis par notre PMR et libérés à la fin de la requête. |
| Réutilisation du code | [USC Research License](https://github.com/Jiaoyang-Li/EECBS/blob/06ec70585dc4ad73177580a4ef91138335fd4d24/license.md) | Les usages éducatifs, recherche et non lucratifs sont autorisés sous conditions ; la licence prévoit une permission distincte pour l'usage commercial. Ne pas traiter cette distribution comme une dépendance commerciale sans restriction. |

Les contrats RGN concernés sont `cbs/search/contract.h`,
`planning/coordination/frontier/open_contract.h`, `cbs_frontier.h`,
`cbs/domain_composition.h` et `cbs/search/kernel.h`. L'adaptation doit réutiliser
admission, domaine, objectif, budgets, annulation, déduplication, rétention et
certification. Aucun moteur copié dans Java, aucune branche EES dispersée dans
le scheduler ou Studio. Un prototype EES avec bas niveau RGN reste une
**adaptation du guidage**, pas une qualification du solver EECBS complet.

## Ce que les mesures RGN permettent déjà de décider

Le [comparatif minimal précédent](../cbs-minimal-composition-20261009/README.md)
conserve 3 456 paires physiques avec oracle indépendant : le domaine relatif
paie plus de mémoire dans toutes les paires, plus de travail dans 3 320. Les
pics mesurés atteignent 400 777 octets pour le minimal et 649 672 pour le
relatif. Ces valeurs PMR incluent leurs services communs ; elles ne sont pas
des mesures RSS d'EECBS ni une comparaison CPU.

Le [profil des scopes](../cbs-work-scopes-20261007/README.md) attribue
645 078–691 603 unités aux préparations des trois retours à un million.
L'hypothèse utile est donc double : éviter des branches coûteuses et réduire
le coût des préparations/caches. EES traite la sélection ; son intégration
seule ne résout pas le second problème. Ni les observations anciennes ni cette
revue n'établissent que tous les modules actuels améliorent la production.

## Prochaine expérience et critères d'intégration

1. Caractériser les observations déjà payées et l'admission/dimensionnement des
   caches. Fixer un contrat d'estimation possédée, sans calcul physique gratuit
   ni remise à zéro des compteurs. Les observations partielles restent visibles.
2. Construire une adaptation EES privée sur la composition minimale : trois
   priorités sur un même propriétaire de nœuds ; estimation séparée du plancher
   certifié ; observations parent/enfants disponibles avant rétention ; arrondis,
   estimations non finies et mise à jour des index explicitement contrôlés.
   Pas d'activation publique avant comparaison, pas de WDG/bypass supplémentaire
   simultané qui masquerait l'effet du guidage.
3. Qualifier quatre catégories avant toute sélection en production : oracle
   exhaustif et transformations aux facteurs 1/1,25/2 ; grands catalogues
   historiques aux plafonds originaux ; anciens contrats/Studio et parité
   C++/C/Java si exposition ; régression mémoire/travail/temps contrôlée avec
   références figées et ablation minimal/relatif. Les refus restent distincts
   de `noPath`, les leases libérées et les coûts certifiés.
4. Consolider les helpers selon leurs responsabilités et leurs consommateurs
   vérifiés. Conserver les stratégies sélectionnables dans leurs unités et les
   tests utiles ; retirer les essais sans consommateur confirmé plutôt que les
   conserver dans la composition de production.

Ces critères sont **à réaliser**, pas quatre nouvelles campagnes vertes. Les
huit grands cas exacts refusés restent ouverts ; une arrivée à facteur 1,25
ne les clôt pas. Aucun choix universel, progrès garanti ou conformité globale.

## Reproduction et validation de cette étude

```sh
git clone --depth 1 https://github.com/Jiaoyang-Li/EECBS.git build/references/eecbs-20261009
git -C build/references/eecbs-20261009 fetch --depth 1 origin 06ec70585dc4ad73177580a4ef91138335fd4d24
git -C build/references/eecbs-20261009 checkout --detach 06ec70585dc4ad73177580a4ef91138335fd4d24
python test/benchmarks/reports/cbs-eecbs-fit-20261009/audit_inventory.py
python tools/lint/check_ide_vcs.py
python tools/test/development.py --scope docs --build build/Windows/editor
git diff --check
```

L'inventaire fournit les SHA-256 et le nombre de lignes de chaque fichier.
Pour rejouer exactement les chiffres RGN, utiliser `f1d557cd` ; les révisions
ultérieures sont signalées par le script, sans qualification implicite.
Le scope `docs` vérifie le retour du workflow sans compiler ni lancer de test
natif. Inventaire, garde IDE, contrôle de diff et résultat du workflow sont
retenus dans ce répertoire. Aucun nouveau résultat fonctionnel/performance.
La première invocation avec l'argument invalide `--build-dir` est conservée
dans `development-invocation-refused.log` ; l'invocation corrigée utilise
`--build` et son résultat distinct est retenu.
