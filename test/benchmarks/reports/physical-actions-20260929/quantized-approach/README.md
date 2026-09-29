# Approche et quantification des coordonnées

Le cas Undulating traduit autour de 5000 restait immobile pendant 16 384 pas de 0,03125 s : une intention non nulle était inférieure au demi-ULP des coordonnées publiées. Le budget de prévision était correctement refusé ; ignorer cette alternative aurait masqué ce défaut.

Le helper interne relève seulement une intention dont le déplacement est perdu par arrondi, sans dépasser le plafond de vitesse courant ni la distance à la cible en un pas. Le contrôleur certifie ensuite les mêmes vitesse, accélération, jerk et balayages du corps. Aucun déplacement ni état physique n’est réécrit. L’appel est réservé aux plans contraints, hors freinage et hors arrivée.

La régression `quantizedApproach` de `movement_controller_tests.cpp` échoue avant et passe après, avec contrôle indépendant des normes v/a/j et repos final exact. Les entrées sous-normales et un plafond insuffisant restent finies. Les logs avant/après sont conservés ; les vérifications extrêmes supplémentaires du nouveau helper sont exécutées après son introduction.

Les sondes isolées réutilisent les flags du build commun et sa bibliothèque cohérente, avec uniquement le contrôleur remplacé et une instrumentation du diagnostic de prévision. Undulating 2, 4 et 8 agents passent dans les deux sens, avant/après édition : 12/12. À 16 agents, les 64 prévisions passent désormais ; la recherche CBS atteint ensuite son plafond inchangé de 16 millions d’expansions. Ce cas reste ouvert. Aucun résultat temporel comparatif n’est revendiqué.

Le checkpoint commun `build/plan-team/quantized-replay/20260929-102236-db0a16a8/tests.log` passe 14/15 tests : contrat de mouvement, les 22 arrivées Recast historiques, huit replays de foule, Dungeon 2/4/8/16 et Undulating 2/4/8. L’unique refus reste Undulating 16 au plafond de recherche. La garde finale refuse aussi un facteur double supérieur à FLT_MAX avant conversion ; le test ciblé de mouvement et ses entrées extrêmes passent après cet ajout.
