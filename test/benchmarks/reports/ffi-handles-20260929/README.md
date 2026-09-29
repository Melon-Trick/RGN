# Handles et conversions FFI par famille — 29 septembre 2026

ARCH-001, suite de `944e9b2c`. Suppression de `ffi/abi/native_api_internal.h`.
Ses 24 handles sont répartis entre leurs propriétaires ; les conversions ont des
headers dédiés. L'ancien `native_api_core.cpp` est remplacé par les unités de
version ABI, conversion des vecteurs/chemins/états de requêtes, volumes et chemins C.
Aucun header global de remplacement ni forwarding header privé.

Les adaptateurs importent directement les contrats qu'ils utilisent. CMake refuse
le retour du header central et les dépendances métier depuis les sources de version
et dispatch ABI. Les fixtures positives/négatives existantes restent exécutées.

## Validation

Windows ARM64 Release, ABI 1.119 inchangée :

- 25 contrats natifs, Java `check` / `nativeTest` : checkpoint final 28,43 s,
  compilation comprise (`ffi-handles-final/20260929-141850-40f65c95`).
- Build minimal sans modules optionnels : 7/7, 33,61 s
  (`ffi-handles-minimal/20260929-142000-16a90922`).
- 143 contrôles clang-tidy, dont les headers FFI compilés isolément : 132 passent
  au premier scan, les onze refus d'includes directs/dupliqués sont corrigés et
  repassent avec les mêmes checks. Aucune désactivation de diagnostic.
- Formatage vérifié avec le `.clang-format` du dépôt.
- 136 comparaisons de tokens avec `944e9b2c` confirment les corps conservés,
  y compris les 24 handles et la concaténation des six unités issues de `core`.

Les premières compilations ont révélé des dépendances cachées derrière `auto`
(handles et paramètres de lissage) et un helper de streaming dépendant de l'ordre
des includes. Définitions directes ajoutées ; les échecs initiaux et corrections
d'include-cleaner sont conservés. Les pragmas IWYU sur les définitions opaques
préservent les types complets requis à la compilation, sans masquer les diagnostics.

## Portée

Aucun algorithme de navigation, layout public, symbole C ou configuration Java
n'est changé. Cette preuve de découplage local ne certifie pas l'architecture de
tout le projet. Java `internal`, la racine Studio, les fondations techniques et
l'audit global restent ouverts dans `remaining.md`.

`validation.tar.xz` conserve rapports, politiques, journaux, inventaire de
l'extraction et vérification des tokens avec sa référence Git figée.
`manifest.json` contient les SHA-256 des fichiers conservés.
