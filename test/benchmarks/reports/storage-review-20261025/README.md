# Nettoyage complémentaire des validations

Sous ARCH-001, le 25 octobre 2026 : quatre archives historiques de rapports
passent de **1 122 724 774 à 217 390 376 octets**, plus **2 972 998 octets**
de reçus locaux. Réduction nette : **902 361 400 octets Windows**.
Les **12 079 fichiers**, soit **7 832 317 477 octets décompressés**, gardent
leurs noms et SHA-256 ; aucun diagnostic ni résultat échoué n'est écarté.

Douze scratchs WSL terminés sont retirés après comparaison intégrale avec leurs
copies conservées dans `build/` : **309 724 700 octets Linux**, comprenant
999 fichiers identiques et 214 exécutables ELF reconstructibles. Le premier
contrôle a refusé un profil sans copie de `candidate-buffered.stacks`, avant
tout retrait. Les deux scratchs de profils concernés restent exclus du nettoyage.

Le relevé après retrait compte **33,459 Go dans le dépôt**, dont environ
**22,634 Go dans `build/`**, avec **167,160 Go libres sur C:**. Il précède
l'ajout du petit rapport présent. Ces chiffres sont des tailles logiques,
sans parcours des liens ; les octets Linux ne sont pas ajoutés à l'espace
libre Windows ni présentés comme une contraction du VHD WSL.

## Conservation et reconstruction

Les quatre ZIP de [l'inventaire initial](../storage-cleanup-20261024/archive-manifest.json)
portant les noms suivants sont remplacés par les TAR.XZ et reçus de mêmes
racines sous `build/retained-validation-solid-review-20261025/` :

- `Windows--editor--tools--editor--crowd-diverse-contracts`
- `Windows--editor--tools--editor--arrival-subregion-contracts`
- `Windows--editor--tools--editor--crowd-smoothing-2`
- `Windows--editor--tools--editor--reactive-capsule-contracts`

Les chemins internes sont conservés. Pour rejouer un historique, restaurer
seulement ses fichiers nécessaires dans le chemin d'origine ; les reçus WSL
indiquent aussi le miroir conservé. Les anciennes commandes mentionnant `/tmp`
ne justifient pas une nouvelle copie complète du SDK. Les clients objets mis
en cache restent dans leur miroir ; les binaires supprimés se reconstruisent.
Les références du correctif Ground ouvert et les arbres CMake Windows/Linux
courants sont conservés. Six entrées source en attente restent identiques.

## Vérifications et limites

Un seul conteneur est traité à la fois, en flux, avec dictionnaire de 64 Mio ;
aucun arbre de 7,8 Go n'est extrait. Chaque membre ZIP est lu avec contrôle CRC
et SHA-256, puis relu depuis le TAR.XZ. Identité, taille, date et hash de
l'ancien ZIP sont revérifiés avant retrait, ainsi que le nouveau conteneur.
Les suppressions WSL sont bornées aux douze chemins explicites sans lien,
avec comparaison de tous les fichiers avant le premier retrait et contrôle
des processus utilisant ces répertoires. Les reçus sont publiés par le
propriétaire existant `tools/editor/campaign/evidence.py`.

```text
python test/benchmarks/reports/storage-review-20261025/verify.py
python test/benchmarks/reports/storage-review-20261025/verify.py --local
```

La seconde commande relit les quatre archives locales membre par membre.
Aucune recompilation ni campagne CPU répétée n'est requise pour ce nettoyage.
L'installation SDK énumère bibliothèques, headers, métadonnées et notices
dans `native/CMakeLists.txt` ; elle n'installe pas tout `build/`.
L'audit global des writers et la rétention des autres wrappers restent ouverts.
Ce lot ne change aucun comportement produit ni case de `remaining` :
**120 validés / 102 ouverts**.

[Reçus](summary.json) · [Preuves](evidence.zip) ·
[Cycle de vie obligatoire](../../../../docs/storage_lifecycle.md).
