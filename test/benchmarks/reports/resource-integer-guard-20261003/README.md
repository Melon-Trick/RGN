# Garde exact des compteurs de ressources

REG-002, **3 octobre 2026**, référence `d3328540`. Python 3 / WSL Ubuntu.
Le mécanisme partagé `regression/core.py` convertissait les limites et compteurs
de ressources en `float`. Une hausse de 9 007 199 254 740 992 à
9 007 199 254 740 993 octets était alors acceptée : deux valeurs distinctes
avaient la même représentation flottante.

`compare_metrics` utilise maintenant `Decimal` pour cette comparaison,
avec finitude et signe contrôlés, sans opération d'arrondi. Les schémas,
patterns, seuils, validation initiale et calculs de timing restent identiques.
Les métriques fonctionnelles conservent leur texte original et étaient déjà
comparées exactement, y compris un digest numérique de 256 bits. Ce rapport
corrige le diagnostic trop large du rapport temporel CBS ; seul le garde de
ressources présentait ce défaut de précision.

## Régression et validation

Trois tests ajoutés : quatre familles de compteurs à 2^53, 2^63, limite uint64
et 2^256, hausses d'une unité refusées, valeurs égales/réduites acceptées ;
décimales et exposants exacts, notations équivalentes ; digest fonctionnel
pleine largeur conservé. **Avant : 18 échecs de sous-cas** dans deux tests,
digest déjà conforme. **Après : 145 tests recensés, 142 exécutés, trois ignorés**,
suite d'outillage Linux conforme, incluant les anciens contrats CMake/métriques.

```sh
python tools/test/development.py --scope tools --output /tmp/rgn-resource-integer-tools-20261003
```

Les **52 logs bruts** des deux comparatifs CBS sont rejoués avec le garde
renforcé : toutes leurs **41 métriques hors timing** restent conformes.
Il s'agit d'un rejeu de données retenues ; aucune mesure de timing n'est
relancée et aucun résultat négatif antérieur n'est supprimé. Production native,
ABI et Java ne changent pas dans ce lot.

[Archive](evidence.zip), [manifest SHA-256](manifest.json) : **65 entrées**,
42 962 octets, SHA-256
`839e0efefc223a09049156de9c35de0125d8c71123e94b520dc1a3d523a125fe`.
Sources avant/après et hashes normalisés UTF-8/LF, régression rouge, reçus de
suite, logs natifs retenus, résultat de rejeu et producteurs conservés.
Intégrité, contenu et correspondance des deux sources vérifiés.

REG-002 reste partiel : anomalies d'horloge, refus de timing historiques et
qualification multiplateforme restent ouverts. Cette correction ne démontre
ni conformité architecturale globale ni progrès universel des agents.
