# Générateurs de géométrie Studio — ARCH-001

Les huit identités d'objets utilisent un contrat pur et une table exhaustive ;
box/slab/wall partagent la même géométrie locale. Ramp, stairs, ladder, column et
bridge ont leurs propres implémentations. Admission, visibilité et transformation
restent communes ; le helper de boîte existant est réutilisé. Aucun enum ni format
persisté ne change. Une nouvelle identité sans registration échoue à compilation.

Le probe public passe sur l'ancienne façade et les implémentations extraites :
32 variantes (huit types, deux résolutions, identité/rotation-échelle-translation),
comptes de triangles, normales, ordre des sommets et refus invalides. L'empreinte
des coordonnées binaires est identique. Le probe lie les primitives existantes ;
il ne constitue pas deux rebuilds complets. [Avant/après](before-after.json).

Le contrat permanent `beyond-the-stars.editor-scene-geometry` passe dans
`tools/test/development.py`. Neuf unités passent clang-tidy.
[Lint](clang-tidy.json), [checkpoint intégral](checkpoint.log) : 14/15 passent,
avec le plafond CBS Undulating à 16 agents conservé comme échec indépendant.
Ce refactoring ne clôture ni PLAN-001 ni la revue globale d'architecture.
