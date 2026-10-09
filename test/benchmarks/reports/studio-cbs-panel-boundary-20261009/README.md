# Frontière du panneau CBS — 9 octobre 2026

Sous ARCH-001 / EDIT-001, référence `557df8203aba74273d3aaaec2e65fa84793973b3`.
La compilation GUI passait, mais le scope `editor-architecture` refusait
le header `view/reservation_cbs_controls.h` : les valeurs de vue isolées
dépendaient des réglages natifs CBS. Résultat initial conservé : 21/22.

Le contrat et son adaptateur GUI sont maintenant sous `panels`, liés dans
`rgn_editor_interaction`. L'adaptateur emprunte les réglages pendant le dessin,
retourne leur modification et consomme le catalogue natif partagé. Le corps
est identique hors include propriétaire, vérifié dans [ownership.json](ownership.json).
Les deux consommateurs et CMake utilisent le nouveau chemin. Aucun wrapper
aux anciens chemins ; le package `view` contient toujours ses valeurs utiles.
L'archive reconstruite contient un seul objet de cet adaptateur et aucun ancien
`runner_cbs_search_panel.cpp.obj` : [inventaire](interaction-archive.log).
La garde reste inchangée ; une injection vérifie que réimporter le panneau dans
les valeurs de vue refuse aussi sa dépendance native transitive.

Quatre catégories bornées, GCC13 MinGW x86_64 Release, GUI/Ground/Avoidance
activés, Vulkan désactivé, deux workers et délais CTest inchangés :

| Catégorie | Résultat et preuve |
| --- | --- |
| Compilation desktop réelle | `rgn.editor` et dépendances recompilés, flags stricts ; [build](after/build.log) |
| Contrats Studio historiques | 22/22, incluant lancement headless, intention asynchrone, édition, persistance, acteurs et frontières ; [workflow](after/regression.json), [CTest](after/tests.xml) |
| Frontières et injections | Garde actuelle passante ; 24/24 fixtures positives/négatives ; [garde](boundaries.log), [injections](negative-boundaries.log) |
| CBS partagé et consommateurs | 22/22 : exact, borné, EES, compositions, oracles finis, persistance/rapport Studio ; [workflow](cbs/regression.json), [CTest](cbs/tests.xml) |

[Refus initial](before/regression.json), [diagnostic](before/tests.log),
[IDE limité au checkout principal](ide-vcs.log).
Commandes : `development.py --scope editor-architecture --build build/Windows/editor --jobs 2`
puis `development.py --scope cbs-bounds --build build/Windows/editor --jobs 2` ;
`check_studio_boundaries.py` et unittest `test_studio_boundaries.py`.

Pas de nouvelle capture interactive, de mesure de vitesse ni de qualification
globale/macOS. Aucun algorithme, ABI, Java, quota ou seuil modifié ; leurs campagnes
précédentes ne sont pas annoncées comme de nouveaux passages.
Les trois refus EES retour à 24 et les huit refus exacts historiques restent
ouverts sous PLAN-001 ; l'ablation minimale rejetée reste documentée
[séparément](../cbs-minimal-large-ablation-20261009/README.md).
