# Contrats des fixtures de graphes déterministes

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `890823b2`.
Deux entrées de l'inventaire daté et leurs **34 diagnostics** sont qualifiées :
31 dépendances directes et trois diagnostics intentionnels de tests négatifs
ou reproductibles. Les corps exécutables et assertions sont inchangés.

Les seeds MT19937 `20102026` et `260620` définissent les topologies/éditions
reproductibles des oracles. Les remplacer modifierait la régression observée.
Chaque déclaration porte donc une justification et une annotation locale du
seul checker de seed constante.

`ConversionOnlyEdge::edge` masque volontairement le port valide de sa base
par un résultat convertible en `Edge`, sans avoir exactement ce type. Le
contrat natif `RouteGraphView` exige précisément `Edge` : le test négatif
`static_assert(!RouteGraphView<ConversionOnlyEdge>)` doit rester présent.
Renommer la méthode ferait réapparaître le port valide hérité et casserait
le sens du test. Une annotation locale documente ce masquage délibéré.
Aucune règle globale, signature du port ou condition d'acceptation ne change.

| Catégorie | Validation conservée |
| --- | --- |
| Sources et abstraction | Dépendances directes ajoutées, include inutilisé retiré ; corps exécutables, seeds, oracles et assertions identiques. Le même kernel continue de tester les deux adaptateurs matérialisé/procédural et le refus de l'adaptateur mal formé. |
| Analyse stricte | Les deux recettes passent toutes les règles Clang 22 racine. Retirer les annotations fait revenir exactement deux diagnostics de seed et un de masquage, sans autre erreur. |
| Anciens consommateurs | Deux contrats avant/après par OS : huit passages Windows/Linux. Sorties complètes identiques ; visibilité différée : 512 variantes, 1 772 évaluations, puis dix paires/14 expansions au parcours public. Refus de quota, admission mémoire et backend non supporté conservés. |
| Contrôles et mémoire | Rendre le résultat du faux adaptateur conforme provoque bien l'échec de son assertion négative, sous GCC et Clang. Les deux fixtures instrumentées ASan/UBSan passent avec les mêmes sorties ; le SDK lié reste non instrumenté. |
| Frontières et stockage | Quatre objets de fixture et quatre bibliothèques SDK/C identiques. 193 headers publics et trois fichiers de configuration inchangés. Preuves compactées et copies fermées retirées après comparaison intégrale. |

Ce lot documente des fixtures du contrat existant ; il ne crée ni nouvelle
stratégie, ni nouveau propriétaire, ni autorité de publication. Les calculs
purs et adaptateurs conservent leurs préconditions, budgets et cycle de vie.
Aucun gain CPU/mémoire, passage global Studio ou nouveau scan statique propre
n'est revendiqué. FFM/publication n'est pas rejoué sur un SDK identique.

L'archive vérifiée contient **77 fichiers**, **2 133 277 octets décompressés**,
pour **197 864 octets**. Retraits vérifiés : **4 078 784 octets Windows** et
**5 029 907 octets Linux logiques**, dont quatre scratchs `/tmp` et deux
exécutables ASan reconstructibles. Les builds configurés restent réutilisés ;
aucune copie SDK n'est créée et aucune contraction du VHD WSL n'est déduite.

```text
python test/benchmarks/reports/graph-fixtures-20261025/verify.py
python test/benchmarks/reports/graph-fixtures-20261025/verify.py --check-source --check-build
```

**35/39 fixtures** de la base datée sont couvertes par leurs lots ciblés ;
**quatre restent ouvertes**, avec les onze sources non configurées et les
autres portées de LINT-002. Le suivi global reste **120 validés / 102 ouverts**,
onze tickets actifs ; aucun ticket ni case globale clos par ce lot.

[Preuves](evidence.zip) · [Qualification et reçus](qualification.json) ·
[Inventaire daté](../native-static-inventory-20261025/README.md).
