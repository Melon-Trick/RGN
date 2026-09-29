# Framework de transport FFI — 29 septembre 2026

ARCH-001. Extraction des contrôles de structures, métadonnées de tailles ABI et
frontière d'erreur hors du header central. Les templates de copie et d'ownership
ne dépendent plus des handles métier. La traduction d'exception backend est
dans une unité `.cpp` ; pas de duplication d'état d'erreur par consommateur.

`ffi-transport` se compile et se lie sans Engine, provider ni bibliothèque native
agrégée. Il vérifie allocation refusée, backend non supporté, exception inconnue,
diagnostics isolés par thread, refus réentrant et reprise après exception.
Le garde CMake refuse un include métier depuis un header de transport/ownership,
avec fixture négative et anciennes fixtures d'ownership conservées.

Windows ARM64 Release : 25 contrats natifs et Java `check`/`nativeTest` passent
en 62,81 s compilation comprise ; checkpoint après nettoyage des includes :
4/4 en 27,53 s. Build minimal : 7/7 en 31,89 s. Clang-tidy passe sur les trois
unités directement extraites/modifiées après ajout des includes directs et retrait
d'un include inutilisé ; aucune nouvelle suppression de diagnostic.

ABI 1.119 et exports inchangés. Le header de handles central reste ouvert pour
une tranche distincte. Aucun gain de performance ou audit architectural global
n'est déduit de ces contrôles ciblés. Logs/politique dans `validation.tar.xz`,
hashes dans `manifest.json`.
