# Import du garde de parité Studio après déplacement

3 novembre 2026, ARCH-001/REG-002. `tools/test/test_gui_parity.py`
importe maintenant le propriétaire réel `modules/rgn-studio/tests/gui_parity.py`.
L'ancien calcul relatif visait encore `tools/editor/tests/gui_parity.py`, retiré
par la migration. L'import échouait avant toute assertion ; les deux contrats
historiques restaient donc inaccessibles. La production n'est pas modifiée.

## Validation limitée

- Rouge Windows sur le seul fichier exact : `FileNotFoundError` reproduit.
- Vert Windows et Linux/WSL : les **deux mêmes tests** passent par
  `tools/test/development.py --scope tools --python-test test_gui_parity.py
  --path tools/test/test_gui_parity.py --jobs 1`.
- Les variations de temps CPU restent exclues ; les changements de calendrier,
  durée simulée, algorithme, trajectoire, affectation et nombre d'évaluations
  restent détectés. Corps des assertions et consommateur Studio inchangés.

Aucune compilation native/Java, GUI ou campagne générale n'est qualifiée ici.
Le défaut avait aussi été détecté par une découverte Python trop large lors de
la préparation du rejeu Ground ; cette campagne incidente n'est pas réannoncée
comme une validation du projet. ARCH-001/REG-002 restent ouverts, compteur
`remaining` 128/222 inchangé.

## Architecture et conservation

Le test importe le consommateur propriétaire de la comparaison de rapports ;
aucune copie de sa normalisation ou nouvelle abstraction n'est introduite.
Le changement corrige uniquement la résolution du module déplacé.
`evidence.zip` conserve sources avant/après, consommateur et journaux rouge/verts.
`manifest.json` porte taille et SHA-256 de chaque entrée, relue après archivage.
