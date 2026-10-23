# Inventaire statique natif — 24 octobre 2026

Sur `8fea4def`, Clang-tidy22.1.8 analyse **804 fichiers /833 recettes** du catalogue Linux Release configuré : **678 passent,126 échouent, 458 diagnostics uniques**. Aucun timeout ni source modifiée pendant les919secondes de lecture. **LINT-002 reste ouvert** ; ce relevé rouge remplace l'ancien compteur comme état courant, sans annoncer un projet propre.

Quatre catégories vérifiées : couverture exacte du catalogue, empreintes sources/configuration stables, journaux bruts complets et dédoublonnage, réconciliation des21 anciens diagnostics avec limites explicites. Chaque fichier conserve toutes ses recettes associées dans la base ; six processus d'analyse, un seul agent. Plafond d'analyse240s par fichier, sans modification d'un budget de navigation ni du timeout des tests.

Le périmètre historique de sélection comporte753 fichiers et 113 refus. Les51 sources Ground adaptées autrefois exclues sont analysées en supplément : 13 refus. Les déclarations `-isystem` et exceptions de compilation existantes sont conservées ; les headers système ne sont donc pas qualifiés globalement. Les adaptations ORCA sont incluses à leur chemin actuel. Les dépendances tierces hors sources détenues restent distinctes.

Les11 fichiers absents de cette base sont listés dans `qualification.json` : consommateurs SDK construits séparément et consommateurs Lab/benchmark optionnels. Les sources GUI Studio, Windows/LLVM-MinGW historique et Java ne font pas partie de cet inventaire. Deux alertes de bibliothèque standard Windows et deux anciens headers Ground système ne sont pas déclarés corrigés par absence d'émission Linux. Les autres rapprochements sont des occurrences par fichier/règle, pas une preuve automatique de résolution.

Priorité tirée des constats : `ground_builder_mesh_detail.cpp:463` lit `hull[-1]` lorsque l'échantillonnage est désactivé. Une reproduction instrumentée privée confirme le défaut via la configuration publique0/0,5 ; son correctif et sa validation forment un lot séparé. Les imports, copies/options et alertes des fixtures sont conservés dans l'inventaire, sans suppression de règle.

Aucun code produit, défaut, ABI ou baseline changé dans ce lot ;120 cases cochées/102 ouvertes et11 tickets actifs restent inchangés. Pas de qualification de navigation, mémoire globale, performance ou architecture par un scan statique.

Preuves : [qualification](qualification.json), [archive complète](evidence.zip), [vérificateur](verify.py). L'archive conserve runner, base, configuration, empreintes,804 journaux, reçus et correspondances historiques. Rejouer le runner depuis un arbre configuré avec Clang-tidy22 ; il écrit d'abord sous `/tmp` puis copie les résultats terminés sous `build/`.

```powershell
python test/benchmarks/reports/native-static-inventory-20261024/verify.py
```
