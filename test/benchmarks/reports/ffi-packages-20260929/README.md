# Souspackages FFI et repérage des frameworks — 29 septembre 2026

ARCH-001, Windows ARM64 Release. 68 sources et 33 headers privés quittent la
racine FFI pour leurs responsabilités métier. Les mécanismes de transport partagés
sont dans `ffi/framework/{ownership,transport,execution}`. Aucun header public,
symbole C, enum, layout ou algorithme n'est modifié ; ABI 1.119 conservée.

Une comparaison des 101 fichiers avec `6c23483d`, après substitution des seuls
chemins d'include, confirme des corps identiques. Les 18 tests consommateurs privés
et les 68 inscriptions CMake suivent les nouveaux chemins. Les rapports historiques
gardent leurs chemins et hashes d'origine ; ils ne constituent pas des imports actifs.

| Validation | Résultat | Temps total |
| --- | --- | ---: |
| Build normal, cinq gardes ABI/configuration, Java `check` / `nativeTest` | Passe | 48,45 s |
| 18 consommateurs privés, ownership et exports | 20/20 | 11,62 s |
| Build minimal sans modules optionnels, gardes ABI/ownership | 6/6 | 33,48 s |
| Clang-tidy sur les sources FFI déplacées | 68/68 | Journaux conservés |

Le contrat CMake ajoute deux cas négatifs (source/header FFI à plat) et un cas
positif imbriqué. Les fixtures historiques d'ownership restent exécutées.
La première configuration a refusé le nom `README.md` dans l'arbre natif, dont
la convention est lower_snake_case ; renommé en `readme.md`, sans exception ajoutée.
L'échec initial est conservé. Aucune comparaison de performances n'est revendiquée
pour cette migration de chemins.

`validation.tar.xz` conserve rapports, logs, politique, mapping des déplacements,
équivalence source et lint. `manifest.json` contient leurs hashes SHA-256.
La [carte des frameworks](../../../../docs/frameworks.md) distingue les services
existants de la future extraction du kernel. Le header interne de handles reste
couplé ; Java `internal`, la racine Studio et l'audit architectural restent ouverts.
