# Inventaire natif configuré : 814 sources sans diagnostic

Lot LINT-002/ARCH-001 du 25 octobre 2026, source `d8a54269`.
**814/814 fichiers passent, 843 recettes couvertes, zéro diagnostic et zéro
timeout**. Les **65 anciens fichiers en refus passent**, les **749 anciens
passages sont conservés**, sans régression d'analyse dans ce périmètre.

La configuration racine et la base de compilation sont identiques octet par
octet au [relevé initial `c42ccf5b`](../native-static-inventory-20261025/README.md) ;
l'analyseur expose exactement la même sortie `--version` Clang22. L'ancien
relevé ne conservait pas de hash du binaire de l'analyseur : aucune identité
octet par octet de ce binaire n'est affirmée.
Les politiques par recette, exceptions numériques héritées et chemins système
restent identiques. Le tag historique de49 fichiers n'en exclut aucun du run.
Les corrections et exceptions locales de source restent documentées dans leurs
[lots propriétaires](../../../../debt.md#lint-002) ; aucun changement de règle,
de recette ou de comportement n'est livré par cet inventaire.

| Catégorie | Preuve conservée |
| --- | --- |
| Couverture configurée | Les mêmes 814 sources et 843 recettes : 810 sources à une recette, une à deux, deux à cinq, une à 21. Chaque index de recette multiple est observé dans les journaux de l'analyseur. Aucun fichier ajouté/retiré de la comparaison. |
| Immutabilité | 1 781 empreintes de sources/headers inchangées pendant le run et revérifiées ; même politique, même base, même version déclarée d'analyseur. Quatre bibliothèques SDK/C restent identiques. |
| Diagnostics et contrôles | 814 journaux bruts, résultats et empreintes retenus. Contrôles à deux puis 21 recettes : toutes passent lorsqu'elles sont valides ; une erreur en première, médiane ou dernière position est toujours observée. |
| Réconciliation | 65 refus→passages, 749 passages conservés, zéro nouveau refus. Les 21 constats historiques restent distingués : 17 non émis dans cette configuration, deux lacunes de plateforme et deux de headers système non requalifiées. |
| Frontières et stockage | Les onze sources hors base principale sont conservées avec leur vrai propriétaire CMake et restent non qualifiées. Aucun build,SDK,sourceclone ou nouvel exécutable ; preuves compactées et copies terminées retirées. |

Le périmètre comprend les recettes présentes pour `native/src`, `tests`,
`benchmarks`, `tools` et les sources Lab/benchmark liées à cette configuration
Linux Release. Il ne constitue pas une analyse statique globale de Windows,
Studio, Java ou des branches Vulkan absentes. `SystemHeaders: false` et les
exceptions de compilation restent explicites dans `recipe-policies.json`.
Une absence d'émission ne clôt pas les anciennes lacunes hors de ce périmètre.
Ces résultats ne certifient pas davantage navigation, physique, architecture,
mémoire ou performance à l'exécution ; les qualifications antérieures restent
datées dans leurs rapports.

L'analyse complète dure **1 356,24 s**, avec les six workers du producteur
précédent. Aucun gain CPU du moteur n'est déduit. Le premier contrôle de harnais
attendait à tort une sortie vide malgré les lignes de progression de Clang ;
ses sorties et son producteur restent conservés. La réconciliation initiale
supposait au plus deux recettes par source : cette hypothèse est remplacée par
la vérification de chaque index effectivement présent, jusqu'à 21. Son refus
est conservé aussi. Aucun parcours de l'inventaire n'est rejoué pour ces
corrections de métadonnées ; les diagnostics source restent ceux de l'unique run.

L'archive vérifiée contient **856 fichiers**, **2 553 256 octets décompressés**,
pour **345 001 octets**. Retraits vérifiés : **4 566 674 octets Windows** et
**2 013 418 octets Linux logiques**, dont trois scratchs `/tmp`. Les arbres
CMake actuels restent intacts ; aucune réduction du VHD WSL n'est revendiquée.

```text
python test/benchmarks/reports/native-static-refresh-20261025/verify.py
python test/benchmarks/reports/native-static-refresh-20261025/verify.py --check-source --check-build
```

Le second mode exige les empreintes et binaires de cette qualification.
Prochaine action : qualifier les onze consommateurs SDK/Lab/benchmark hors
base principale avec leurs projets et recettes réels, puis traiter les autres
portées suivies. LINT-002/ARCH-001 restent ouverts ; suivi global inchangé :
**120 validés / 102 ouverts**, onze tickets actifs, aucun ticket clos par ce lot.

[Qualification](qualification.json) · [Preuves](evidence.zip) ·
[Cycle de vie du stockage](../../../../docs/storage_lifecycle.md).
