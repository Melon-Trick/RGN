# Studio : un refus d'acteur ne devient pas une erreur d'import

EDIT-001 / ARCH-001, **5 octobre 2026**, référence `370e2a43`.
Après restauration du [build GCC](../studio-gcc-launch-20261005/README.md), le
smoke d'import quittait avec « Navigation reconstruite » et ne créait aucune
capture. Quatre essais script/direct et répertoires/espaces reproduisent le refus.
Le préparateur assimilait un rapport d'acteur refusé à une erreur de construction.

`IScenePreparer` conserve le document et le rapport typé courant. Seules les
erreurs de préparation/globales alimentent `PreparedScene.error` ; le refus
d'acteur empêche la prévision initiale et reste dans son rapport. Les erreurs
globales, fichiers invalides, continuations refusées et révisions périmées
conservent leurs contrôles ; aucun algorithme de navigation n'est modifié.

## Cinq catégories

1. Régression finale liée au préparateur précédent : rouge à l'assertion ciblée,
   puis verte après. Huit admissions build/import Ground/Volume et ordre inverse.
   Ground : objectif extérieur refusé ; Volume : vol demandé sans autorisation
   correspondante, profil Ground valide et sérialisable. Aucun cas particulier
   ajouté à la production. L'objectif extérieur Volume étant projetable, ce
   premier fixture et le profil vide non sérialisable sont des refus de tests
   conservés ; ils ne sont pas présentés comme des régressions de navigation.
2. Windows `development --scope editor-jobs` : **6/6**, build desktop strict,
   tâches, input, intentions, frontières et jobs ; quatre continuations historiques
   Ground/Volume aller/retour et anciens cas d'import/build/failure/retry conservés.
3. Linux `development --scope editor-intents` : **7/7** ; le test jobs complet,
   construit dans le même arbre, passe aussi directement. Sans desktop Linux.
4. Vrai launcher Windows : **3/3**, build/default, skip-build avec import et
   chemins relatifs/espaces, refus explicite du build absent. Deux captures
   1 600×1 000 validées puis inspectées, terrain procédural et importé visibles.
5. Clang-tidy strict **deux unités** ; préparation13, nouvelle fixture17, main14.
   Substitution `IScenePreparer`, ownership, frontières et gardes partagés passent.

## Limites de la revue

Import I/O, tâche et publication restent dans leurs propriétaires ; seule
l'implémentation du contrat de préparation change. Pas de dépendance graphique
introduite, d'algorithme copié, de branche de domaine ou d'ABI ajouté.
La fixture historique de continuation est encore à32, sans seuil assoupli ni
prétention SRP globale. Élargissement des imports, sauvegarde intermittente,
annulation native complète et distributions/plateformes restent EDIT-001.
Le lancement/capture ne certifie pas une session interactive longue ou toutes
les situations physiques ; aucune nouvelle qualification CPU n'est annoncée.

![Lancement par défaut, terrain procédural](desktop.png)
![Import par le launcher, terrain et acteur visibles](imported.png)

Rejeu : `python tools/editor/tests/launcher_smoke.py --build-directory
build/Windows/editor --output <dossier> --powershell <pwsh.exe>` ; les lignes
exactes, sources, refus antérieurs et sorties de continuation sont dans l'archive.

Archive : 97 entrées, 843,730 octets, SHA-256 `b0d8020533ff022cdc20da6eff90426f30ab599caf91c880336636773c6db877`.
