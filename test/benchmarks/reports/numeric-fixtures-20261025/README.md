# Arithmétique des fixtures incrémentales et voxel

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `d5abe2ee`.
Deux fixtures et douze diagnostics de l'inventaire daté sont qualifiés.

La grille incrémentale nomme son quotient entier avant conversion en coordonnées
flottantes : la division doit garder les rangées discrètes. La fixture voxel
importe ses deux propriétaires directs et partage deux calculs purs de taille
et d'index. Les opérandes sont élargis avant multiplication et addition ; une
conversion du résultat final laisserait déborder l'arithmétique signée int32.
Ces helpers ne valident pas des entrées arbitraires : dimensions/cellules
non négatives, cellules dans la grille et produit représentable dans `size_t`
restent leurs préconditions explicites. Aucun clamp ou fallback ne cache un
accès invalide du consommateur testé.

`CountedOccupancy` reste l'adaptateur de test du contrat statique existant
`ReadonlyVoxelOccupancy` ; son oracle scalaire, ses observations de probes et
les assertions historiques sont conservés. Les calculs purs n'introduisent
aucune autorité de publication, interface concurrente ou événement par appel.
Aucun fichier de production, réglage, défaut, budget ou ABI ne change.

| Catégorie | Preuve conservée |
| --- | --- |
| Contrats et sources | Transformations exactes des deux sources ; division entière conservée, indexation partagée dans le seul adaptateur de fixture. Douze diagnostics originaux retenus. |
| Analyse stricte | Deux recettes configurées passent toutes les règles Clang 22 racine, sans nouvelle suppression. |
| Consommateurs historiques | Quatre contrats avant/après sur Windows et Linux : seize passages, incluant Dungeon et Undulating Recast. Sorties complètes identiques par OS : 530/534/534 lignes incrémentales et six lignes voxel ; le JUnit seul tronque l'incrémental, `LastTest.log` conserve la sortie entière. |
| Arithmétique et mémoire | GCC et Clang UBSan vérifient chacun 91 125 cellules, cinq grands volumes, 135 grands indices et 5 625 216 coordonnées de rangée. Oracle Python entier pour les grandes valeurs, sans allocation de grille. Rétablir l'ancien produit fait échouer les deux contrôles avec débordement signé. La fixture voxel instrumentée ASan/UBSan passe, SDK lié non instrumenté. |
| Frontières et stockage | Quatre bibliothèques SDK/C, 193 headers publics et trois fichiers de configuration inchangés. Deux objets incrémentaux identiques ; les deux objets voxel changent. Preuves compactées, copies fermées retirées après comparaison intégrale. |

L'indexation large est vérifiée sur les hôtes x86_64 à `size_t` 64 bits,
dans le domaine représentable décrit ci-dessus. Ce lot ne démontre ni
l'allocation possible de ces grilles, ni la gestion d'entrées négatives/hors
grille, ni un gain CPU/mémoire du moteur. Les sorties de routes et refus
historiques sont conservées ; aucun benchmark de performance n'est revendiqué.
FFM/publication reste dans son périmètre daté du lot précédent, sans rejeu
inutile puisque les bibliothèques de production sont identiques.

Le ZIP vérifié contient **77 fichiers**, **2 456 109 octets décompressés**,
pour **239 503 octets**. Les doublons retirés représentent **4 709 958 octets
Windows** et **3 658 864 octets Linux logiques**, dont quatre scratchs `/tmp`
et cinq exécutables de sondes reconstructibles. Les builds configurés actuels
restent réutilisés ; aucune copie de SDK n'est créée et aucune contraction du
VHD WSL n'est déduite de ces retraits.

```text
python test/benchmarks/reports/numeric-fixtures-20261025/verify.py
python test/benchmarks/reports/numeric-fixtures-20261025/verify.py --check-source --check-build
```

La seconde commande contrôle aussi les sources et bibliothèques locales.
**33/39 fixtures** de la base datée sont désormais couvertes par leurs lots
ciblés ; **six restent à qualifier**. Aucun nouveau scan global propre n'est
déduit. Les onze sources non configurées et les autres portées restent ouvertes.
`remaining` conserve **120 validés / 102 ouverts**, onze tickets actifs.

[Preuves](evidence.zip) · [Qualification et reçus](qualification.json) ·
[Inventaire daté](../native-static-inventory-20261025/README.md).
