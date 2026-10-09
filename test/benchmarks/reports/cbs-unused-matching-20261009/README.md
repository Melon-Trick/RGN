# Retrait d'un wrapper CBS sans consommateur

PLAN-001 / ARCH-001, **9 octobre 2026**, référence `141d7fe6`.

Le header privé `cbs/pair_matching/integral_triangle_disjoint.h` définissait
uniquement `CbsIntegralTriangleDisjointMatching`, wrapper de 22 lignes autour
du parcours de groupes triangulaires. Aucun include, instanciation, registre,
commande, test ou documentation active ne le consomme dans les fichiers suivis.
Il est supprimé ; ses kernels et stratégies réellement utilisés restent en place.
Le sous-package contient encore des sources, aucun répertoire ne devient vide.

## Discovery et contrôles

- Recherche de l'ancien nom de fichier et du type dans tous les fichiers suivis
  (`git grep -n -E 'integral_triangle_disjoint|CbsIntegralTriangleDisjointMatching'`) :
  seules les deux déclarations du header, plus les inventaires historiques
  retenus dans `test/benchmarks/reports`. Aucun point d'entrée optionnel.
- CMake : l'index lexical `native/cmake/include_resolution.cmake` découvre les
  headers, mais ne compile/instancie pas leur comportement ; installation sous
  `native/include/rgn` uniquement. Le fichier retiré n'est pas une API installée.
- Les sources, tests, outils, scripts, CI et imports suivis ne référencent pas
  cette stratégie. Les inventaires datés restent des preuves historiques.
- Garde des includes, cycles et propriétaires, sept fautes de frontières
  (dont EES), garde IDE et contrôle de diff passent après retrait. Ce contrôle
  concerne les frontières ; il ne prétend pas requalifier les algorithmes.

Les changements EES simultanément dans le checkout ne sont pas inclus dans le
commit de retrait. Les anciens tests sont conservés. Aucun gain de comportement,
de mémoire ou de temps, aucun ticket clos ni audit global annoncé.
