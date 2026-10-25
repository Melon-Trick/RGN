# Réduction des archives historiques

Sous ARCH-001, le 25 octobre 2026 : huit anciens ZIP locaux sont remplacés
par des TAR.XZ vérifiés membre par membre. Les conteneurs remplacés sont
supprimés, avec leurs reçus de retrait conservés. **2 301 897 804
octets → 936 205 695 octets**, reçus compris :
**1.366 Go logiques récupérés**.

Les **15 409 fichiers**, soit **13 789 334 264 octets
décompressés**, gardent leurs chemins et SHA-256, y compris les expériences
refusées et diagnostics. Aucun résultat échoué n'est supprimé. Les métadonnées
ZIP d'origine figurent dans chaque reçu. Les archives restent locales sous
`build/retained-validation-compact-20261025/`, avec les mêmes racines internes
que les ZIP de l'[inventaire initial](../storage-cleanup-20261024/archive-manifest.json).
Pour restaurer un ancien résultat, utiliser ce remplacement et extraire seulement
les fichiers nécessaires ; ne pas reconstruire toutes les copies historiques.

## Vérifications et conservation

Le propriétaire de recompression du [nettoyage précédent](../storage-review-20261025/README.md)
est réutilisé sans modification. Un conteneur est traité à la fois, en flux,
avec un dictionnaire de 64 Mio et sans arbre décompressé sur disque. Chaque
membre est lu avec CRC et SHA-256 depuis le ZIP puis relu depuis le TAR.XZ.
Le chemin absolu, l'absence de lien/jonction, la taille, la date et le hash de
l'original sont vérifiés avant retrait ; le nouveau conteneur est également
revérifié. Le budget temporaire estimé est 500 Mo, sans nouvelle copie du SDK.

Les deux arbres CMake courants, Studio, les sources en attente et les 42 objets
de comparaison du lot de dépendances restent conservés. Ce nettoyage ne change
aucun code de production et ne nécessite pas de rejouer les campagnes CPU.

```text
python test/benchmarks/reports/storage-compact-20261025/verify.py
python test/benchmarks/reports/storage-compact-20261025/verify.py --local
```

La seconde commande relit chaque fichier des huit conteneurs locaux. Les reçus
sont publiés par `tools/editor/campaign/evidence.py`. Le relevé après retrait compte **21,101 Go sous `build/`** et **168,437 Go
libres sur C:**. Le périmètre est le stockage local Windows, sans déduire
allocation NTFS ni contraction du VHD WSL.
L'audit de tous les writers et la rétention des autres wrappers restent ouverts.
Aucun ticket ni case n'est clos : **120 validés / 102 ouverts**.

[Reçus et mesures](summary.json) · [Preuves](evidence.zip) ·
[Cycle de vie obligatoire](../../../../docs/storage_lifecycle.md).
