# Rétention des comparaisons closes

Sous ARCH-001, le 25 octobre 2026, à partir de main `8c05cb99` avec un prototype
fonctionnel non intégré. Aucun changement de navigation n'est livré par ce lot.
Le relevé de `build/` passe de **21.726 à 19.713 Go logiques**.
Le scratch WSL perd **184.93 Mo logiques** dans 63 répertoires terminés.
Le VHD n'est pas compacté et aucune réduction de son allocation n'est déduite.

## Périmètre retiré

Huit campagnes déjà intégrées sont retirées : raster clipping, coût multidomaine,
raster encoding, detail sampling, detail height, region identity, intent capture
et anciennes variantes support. Leurs 4423 entrées,
sources de reproduction, commandes, profils et résultats non compilés restent
dans le ZIP local vérifié `build/storage-final-20261025/closed-inputs-outputs.zip`,
avec leurs anciens chemins préfixés par `build/`. Les
56 produits compilés reconstructibles sont retirés ;
leurs tailles et SHA-256 figurent dans les reçus. Le retrait brut porte sur
652,575,208 octets ; le nouveau ZIP occupe 66 650 083 octets.
Les diagnostics Linux supplémentaires occupent 6 463 314 octets dans le ZIP local
`linux-closed-extra.zip`, au même emplacement. Tous leurs membres sont vérifiés.

Huit ZIP historiques deviennent des TAR.XZ : **1,622,628,824
→ 476,734,100 octets**, hors reçus. Les
**14,134 fichiers / 10,004,281,113
octets décodés** gardent leurs chemins, métadonnées enregistrées et SHA-256.
Ces remplacements sont sous `build/retained-validation-solid-20261025/`.
La liste exacte des anciens et nouveaux conteneurs est dans les huit reçus
`repacked-*.json` de l'archive de preuves. Ils complètent les remplacements
antérieurs sans modifier leurs reçus ni compter leurs gains une seconde fois.

Les deux anciens conteneurs de transfert `rgn-validation.tar` et
`rgn-matrix-restored-update.tar` sont compactés sans extraction :
852,940,800 → 558,840,632 octets.
Les fichiers `.tar.xz` sont conservés sous `build/storage-final-20261025/` ;
la décompression restitue exactement le SHA-256 du TAR original, y compris
ses en-têtes et son bourrage. Aucun tri ou filtrage de membre n'est appliqué.

## Cinq contrôles

1. **Conservation** : chaque entrée/résultat est relu après archivage ; les
   huit TAR.XZ sont comparés membre par membre et les deux conteneurs bruts
   octet pour octet avant retrait. Pas de nouvelle copie de SDK par tentative.
2. **Propriété des chemins** : huit racines explicites sous `build/`, absence
   de fichier suivi, liens/jonctions refusés, taille/date/hash revérifiés avant
   suppression. Aucun producteur de build/test concerné n'était actif ; le
   compactage possédait ses sorties séparées. Les dossiers devenus vides sont retirés.
3. **Travail courant** : 27 empreintes des sept sources en attente, des références
   actives, SDK courants et caches CMake restent identiques. La référence native
   `geometry-reference` et les deux Lab de comparaison restent présents. Aucun
   build/test natif n'est relancé pour ce nettoyage. Le fichier utilisateur
   `docs/edgn/steering.txt` est laissé hors lecture, copie et indexation.
4. **Rejouabilité des preuves** : les sept vérificateurs historiques concernés
   passent après retrait, dans leur mode daté. Cela ne requalifie pas leurs
   anciennes mesures sur le prototype courant. Les scripts exécutés et logs
   sont figés dans l'archive de preuves.
5. **WSL et mesure** : 37 miroirs strictement concordants puis 26 dossiers aux
   diagnostics supplémentaires archivés sont retirés. Les métadonnées des ELF
   reconstructibles restent conservées. Le bilan Windows ignore quatre liens
   WSL explicitement listés ; tailles logiques, pas allocation NTFS ou VHD.

## Vérification et limites

```text
python test/benchmarks/reports/storage-final-20261025/verify.py
python test/benchmarks/reports/storage-final-20261025/verify.py --local
```

Le premier contrôle relit les reçus versionnés ; le second relit aussi tous
les conteneurs locaux retenus. Pour un rejeu ancien, utiliser la correspondance
de remplacement et restaurer seulement les fichiers nécessaires. Les binaires
retirés demandent une reconstruction depuis leur source/commande enregistrée.
Le staging de publication des métadonnées est aussi retiré après comparaison
avec l'archive versionnée : 36 fichiers, 6 178 010 octets supplémentaires,
[reçu](payload-retirement.json). Les deux arbres configurés courants sont conservés.

La reprise après échec conserve le même build et les outils CMake/CTest du
cache, selon le [garde déjà livré](../storage-build-toolchain-20261025/README.md).
Un échec n'entraîne ni clean automatique ni nouveau SDK. En production,
la navigation ordinaire ne doit pas créer de rapport/cache persistant implicite ;
les writers explicites exigent destination, limites et comportement disque plein
selon le [contrat de stockage](../../../../docs/storage_lifecycle.md).
Le raccordement de tous les wrappers/writers reste ouvert sous ARCH-001.
Ce nettoyage local ne constitue pas un audit exhaustif du produit.

Aucun ticket ni case clos : **120 validés / 102 ouverts**.
[Mesures et reçus](summary.json) · [Preuves compactes](evidence.zip).
