# Identités enum inconnues : représentation et refus métier

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `98772a80`.
Trois entrées de la base statique, **25 diagnostics** : 21 dépendances directes
et quatre conversions d'identités volontairement inconnues. Le dernier diagnostic
provient du header de production partagé `engine/plugins/plugin_query_configuration.h`,
pas d'un header de fixture. Les trois consommateurs directs découverts sont
le port C, l'hôte de plugins et leur test de contrat ; ils sont tous requalifiés.

`MovementPredictionMode` a une base fixe `int32_t`. `SearchAlgorithm` et `Heuristic`
sont des enums scoped à base fixe `int` par défaut. Une conversion définie vers
leur représentation n'autorise pas une identité inconnue dans l'API.
Le décodeur conserve zéro comme refus immédiat de champ ; les autres identités
sont projetées puis soumises à `QueryOptions::valid()`. Aucun fallback, choix
de mode admis ou normalisation d'entrée de test n'est ajouté.
Voir le [cast C++](https://eel.is/c%2B%2Bdraft/expr.static.cast#8),
la [base des enums scoped](https://eel.is/c%2B%2Bdraft/dcl.enum#5) et
le [checker exact LLVM 22.1.8](https://raw.githubusercontent.com/llvm/llvm-project/llvmorg-22.1.8/clang/lib/StaticAnalyzer/Checkers/EnumCastOutOfRangeChecker.cpp).
Celui-ci compare aux constantes déclarées, ce qui ne suffit pas à qualifier
la représentation des identités inconnues de ces frontières.

Quatre annotations `NOLINTNEXTLINE` ne visent que ce checker, avec justification
locale. Les casts `-1`, `99` et le décalage wire restent présents ; annulation
avant préflight, gel avant callback et refus d'une identité inconnue restent testés.
Les imports pointent sur les déclarations propriétaires ; le header de fonctions
`navigation_path.h`, non consommé, est remplacé par celui du modèle `Path`.
La politique Clang racine, les réglages, budgets, ABI et catalogues restent inchangés.

| Catégorie | Résultat conservé |
| --- | --- |
| Contrat et sources | Modifications exactes revérifiées ; calculs, assertions et entrées invalides préservés. Projections privées sans publication, validation par l'owner existant, pas de second convertisseur. |
| Analyse stricte | Cinq consommateurs configurés passent toutes les règles Clang racine : deux fixtures de mouvement, test de plugins, hôte et port C. |
| Contrôles des annotations | Retirer les quatre annotations dans des copies bornées fait revenir exactement les quatre diagnostics. Le même LLVM22 signale aussi un vrai enum non fixé hors plage ; ce cas indéfini est analysé seulement. Les cas nommés passent ; 18 conversions à base fixe passent GCC puis Clang sous UBSan, soit 36 observations. |
| Consommateurs historiques | Cinq contrats avant par OS ; 14 après par OS, puis FFM/publication. Cinq derniers contrats Windows après restauration de l'entrée de reconstruction : 43 passages au total. Vrais plugins legacy/étendus, préfixes ABI, refus et callbacks restent exercés. |
| Binaires et configuration | Deux archives natives complètes et bibliothèque C Linux identiques ; neuf objets sur dix identiques. Le dixième garde code/données/flags et relocations nommées identiques après résolution COFF. 193 headers publics et trois fichiers de configuration inchangés. |

La DLL C Windows est reliée à nouveau et change de hash ; aucune identité binaire
de cette DLL n'est annoncée. Les ports C/Java et FFM/publication passent.
L'objet Windows du test de prévision réordonne les métadonnées RTTI de
`std::runtime_error` et `std::bad_optional_access`. L'ancien objet est reconstruit
exactement, avec hash égal au relevé avant. Les deux objets sont conservés dans
l'archive et leur contenu est comparé indépendamment par sections nommées et
cibles de relocation, sans confondre cette normalisation avec une identité brute.
Ce vérificateur est borné à ces objets COFF x86_64 et refuse les aliases faibles.

Une première reconstruction depuis une copie ne reproduisait pas le hash ancien ;
aucune conclusion n'en est tirée et ses commandes/erreurs sont conservées.
La reconstruction exacte utilise temporairement l'entrée historique à son chemin
initial, sans lecteur natif concurrent ; le compilateur termine, les octets
qualifiés sont restaurés, puis cinq contrats Windows sont rejoués. Aucun SDK ni
arbre de sources n'est copié. Aucune optimisation CPU ou qualification globale
de mémoire/Studio/GPU n'est revendiquée.

`evidence.zip`, produit puis relu par `tools/editor/campaign/evidence.py`, conserve
119 fichiers et 3 404 349 octets décodés dans **395 702 octets compressés**.
Les sources avant/après, commandes, logs/JUnit/Gradle, annotations/probes et
preuves COFF sont reliés par leurs hashes dans `qualification.json`.
Les copies de rapports et exécutables de sondes terminés sont retirés après
vérification ; les SDK configurés restent réutilisables.
Reçus compressés : **6 196 940 octets Windows** et **1 517 123 octets Linux**
de copies terminées/sondes retirés après comparaison. La taille allouée NTFS
et la contraction du VHD ne sont pas déduites de ces octets logiques.

```sh
python test/benchmarks/reports/enum-contracts-20261025/verify.py --check-source --check-build
```

Il reste **10 fixtures de la base**, ainsi que les portées globales déjà ouvertes.
Ce n'est pas un nouveau scan statique global ; LINT-002/ARCH-001 restent ouverts.
Remaining reste à **120 cochées / 102 ouvertes**, 11 tickets actifs.
