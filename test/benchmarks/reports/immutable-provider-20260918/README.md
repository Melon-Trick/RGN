# Vues Volume immuables — 18 septembre 2026

Base : `9aa44b7b`, Windows ARM64, LLVM MinGW 20260826, JDK 25.0.3.
[Contrat](../../../../docs/immutable_volume_views.md). Les preuves sont dans
`evidence.zip`, avec manifeste SHA-256 ; les échecs intermédiaires sont conservés.

- CTest ciblé : **8/8 complet, 8/8 minimal** : nouveaux contrats immuables,
  Surface, plugins historiques, préfixes/disposition/signatures/exports et parité.
- Java FFM complet/minimal : **passent**, `javac -Xlint:all -Werror`.
- Spotless et Javadoc : passent. Clang-tidy : huit unités finales sans diagnostic
  propriétaire ; le premier scan avait trouvé quatre includes directs manquants.
- Parité : **259 fonctions C**, onze configurations. Défauts numériques inchangés
  (72 candidats), une seule racine Git IDE, `git diff --check` propre.

Les tests vérifient captures avant/après édition, conservation après destruction,
requêtes dans les deux sens, métadonnées et callbacks, coordonnées invalides,
structures trop courtes, sortie nulle sur erreur, refus Surface, lecture Java
hors scope ou autre thread et refus de fermeture réentrante. Le provider et les
plugins partagent réellement la fabrique de vue.

Un premier build a refusé une déduction de type de retour de lambda ; elle est
maintenant explicite. Une invocation mentionnait une cible CMake inexistante ;
les cibles réelles ont ensuite été compilées et exécutées. Aucun seuil changé.

Ce lot ne modifie aucun algorithme de recherche et ne relance pas les mesures
comparatives. Le refus précédent `volume-query` (20/21), WSL indisponible,
LINT-002 et les clones d'imports connus restent ouverts. Pas de nouvelle
revendication de zéro duplication globale ni de validation Linux.
