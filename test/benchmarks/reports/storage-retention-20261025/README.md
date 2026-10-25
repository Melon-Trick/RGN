# Rétention des validations — 25 octobre 2026

Deux gros lots historiques sont recompressés sans perte, fichier par fichier :
**1 664 687 458 → 309 555 144 octets**, avec **959 120 octets** de reçus locaux.
Réduction nette de ces archives et reçus : **1 354 173 194 octets Windows**.
Les **4 228 fichiers**, représentant **14 002 597 072 octets décompressés**,
gardent leurs noms et leur SHA-256. Aucun résultat d'échec n'est écarté.

Huit anciennes copies Recast sous `/tmp` WSL sont également retirées :
**1 177 884 124 octets**, soit 1 920 rapports identiques à leurs archives et
16 anciens clients ELF reconstructibles. Tous les rapports ont été comparés
avant le premier retrait ; les fichiers supplémentaires sont uniquement les
exécutables `candidate` et `reference`, identifiés par leur signature ELF.
Les références de comparaison encore nécessaires au lot Ground restent présentes.

Ces nombres sont des tailles logiques de fichiers : les octets Linux ne sont
pas ajoutés à l'espace libre Windows annoncé, ni présentés comme une contraction
du VHD WSL. Le relevé Windows après retrait compte **34,167 Go** dans le dépôt,
sans suivre les deux liens WSL de bibliothèque ; aucune erreur de relevé.
Cette photographie précède l'ajout du petit rapport versionné présent.

## Retrouver les preuves historiques

Les anciens ZIP `support-forecast-generality` de
[l'inventaire initial](../storage-cleanup-20261024/archive-manifest.json)
sont remplacés localement par :

- `build/retained-validation-solid-20261025/Windows--editor--tools--editor--support-forecast-generality.tar.xz`
- `build/retained-validation-solid-20261025/Linux--editor-headless--tools--editor--support-forecast-generality.tar.xz`

Extraire uniquement le membre ou le lot nécessaire dans son ancien dossier
`build/Windows/editor/tools/editor/support-forecast-generality` ou
`build/Linux/editor-headless/tools/editor/support-forecast-generality`.
Les chemins internes sont conservés ; les timestamps et attributs ZIP originaux
figurent dans les reçus, plutôt que dans les timestamps normalisés du TAR.
Les gros conteneurs restent locaux et ne sont pas ajoutés à Git. Les 763 autres
archives initiales restent disponibles à leurs chemins précédents.

## Vérification et limites

L'encodage travaille en flux, un conteneur à la fois, avec dictionnaire de
64 Mio et buffers bornés ; aucun arbre de 14 Go n'est extrait. Chaque entrée ZIP
est lue intégralement avec contrôle CRC et calcul SHA-256, puis chaque entrée TAR
est relue et comparée. Avant retrait du ZIP, son identité, sa taille, sa date de
modification et son SHA-256 sont revérifiés, ainsi que le SHA-256 du nouveau
conteneur. Les chemins de retrait sont bornés et les liens refusés.

Les reçus et scripts sont eux-mêmes conservés par le propriétaire existant
`tools/editor/campaign/evidence.py`, qui vérifie les fichiers avant publication.
Le vérificateur de ce rapport contrôle les reçus indépendamment des ZIP retirés :

```text
python test/benchmarks/reports/storage-retention-20261025/verify.py
python test/benchmarks/reports/storage-retention-20261025/verify.py --local
```

La seconde commande relit tous les membres des deux TAR.XZ locaux. Les builds
Windows/Linux courants sont conservés pour les reconstructions incrémentales ;
les 18 entrées figées du correctif Ground restent identiques. Aucune nouvelle
compilation ni campagne de performance n'est nécessaire pour ce nettoyage.
Ce lot ne qualifie pas l'ensemble des writers persistants du produit et ne clôt
aucun ticket : `remaining` reste à **120 validés / 102 ouverts**.

[Reçus et empreintes](summary.json) · [Preuves compactes](evidence.zip) ·
[Cycle de vie obligatoire](../../../../docs/storage_lifecycle.md).
