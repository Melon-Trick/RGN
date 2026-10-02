# Identité publique RGN

Décision du 2 octobre 2026, suivie sous ARCH-001. Les contrats et propriétaires
restent ceux de la [carte des frameworks](frameworks.md).

| Ancienne identité | Identité actuelle |
| --- | --- |
| BeyondTheStars / BeyondTheStar | RGN |
| beyond_the_stars / beyond-the-stars | rgn |
| BEYONDTHESTARS / BTS_* | RGN / RGN_* |
| Bts* / bts* | Rgn* / rgn* |
| fr.vriege.beyondthestar | fr.vriege.rgn |
| BeyondTheStars::Native / PluginSDK | RGN::Native / PluginSDK |

Les consommateurs recompilent leurs includes, namespaces, symboles C et plugins.
Java utilise `fr.vriege.rgn.RGN`, le module `fr.vriege.rgn`, les coordonnées Maven
`fr.vriege.rgn:navigation` et les propriétés `rgn.native.library` /
`rgn.native.abi.layout.tool`. Le chargement accepte `RGN_NATIVE_LIBRARY`.
Les options CMake portent le préfixe `RGN_` ; les cibles et exécutables `rgn`.
Les tailles, offsets, valeurs de modes et quotas des contrats sont conservés.
Les domaines et actions intégrés conservent leurs IDs numériques persistés dans
`navigation_identity_values.h` ; utiliser leurs constantes C++/C/Java. Le hash
FNV-1a des noms applicatifs ne change pas avec le produit.
Le renommage de symboles est une migration explicite d'API ; ce lot ne fournit
pas d'alias sous les anciennes identités.

Les nouveaux fichiers binaires commencent par `RGNVOL01`, `RGNCHK01` ou
`RGNWLD01`. Les lecteurs acceptent toujours les signatures précédentes, avec
les mêmes versions, limites, identités et checksum. Les constantes historiques
et leurs quatre régressions sont exclusivement des adaptateurs de lecture.

Les captures, rapports datés et corpus sous `test/benchmarks/reports` et
`test/fixtures` restent inchangés : leurs SHA-256 et références décrivent les
anciennes exécutions. Les copies vendored et l'intégration Foxglove protégée
ne font pas partie du renommage. Le dépôt canonique est désormais
[Melon-Trick/RGN](https://github.com/Melon-Trick/RGN), et `origin` utilise cette
adresse. Le nom du dossier local de checkout peut rester indépendant du produit.
Les anciens packages vides sont supprimés après vérification de leur contenu.

`tools/lint/check_product_identity.py`, enregistré dans CTest et couvert par
des fixtures négatives, refuse les anciennes identités dans les sources et
chemins propriétaires. Il n'accorde aux tests d'archives que les quatre lignes
exactes de lecture historique. Les rapports datés portent la validation et
les limites du lot ; aucune clôture globale de PLAN-001 n'en découle.
[Qualification RGN du 2 octobre](../test/benchmarks/reports/rgn-identity-20261002/README.md).
