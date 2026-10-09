# Transport CBS C : refus GCC réparé

LINT-002, 9 octobre 2026. La validation `coordination` sur Windows GCC13
refusait `native_api_cbs.cpp` : le paramètre `table` du callback masquait celui
du point d'entrée. Le callback emploie désormais `reservations` ; signature,
appel natif et résultat restent identiques.

La compilation isolée reprend les flags CMake Release avec `-Wshadow -Werror` :
[avant refusé](native_api_cbs-before.log), [après accepté](native_api_cbs-after.log),
[commandes et empreintes](native_api_cbs.json). La référence est `9b1e26f5`.
Cette preuve couvre la compilation du transport ; la campagne consommateurs
C/Java est reprise séparément. Aucun scan global ni ticket clos.
