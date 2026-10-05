# CBS : groupes entiers, gardes de ressources refusés

PLAN-001 / ARCH-001 / REG-002, **5 octobre 2026**, référence `58e60173c81fdf87e19f3eb3df5b84d76458baaf`.
Les dix compositions restent hors moteur. Le dernier essai conserve les deux
arrivées à12, réduit le travail aller704224→668487 et garde le retour163975,
mais le premier24 reste refusé au million et son scratch augmente de576 octets.
Le garde échoue : arrêt avant24 retour, variantes, corpus élargi et timings.
Aucun quota, seuil ou ancienne référence modifié.

## Trois catégories qualifiées

1. **Admissibilité de l’objectif** : deux substitutions chacune4536 cas,
   1347192 feuilles faisables énumérées indépendamment. Tailles3/4/8/12/24/64/128,
   six échelles, trois ordres et quatre graphes.126 gains stricts dans la famille
   entière,114 avec le hint privé limité aux indices représentables sur64 bits ;
   les autres indices gardent la borne de paire et tous les cas restent contrôlés.
   Les2744 triangles du helper sont aussi comparés à un optimum entier exhaustif.
2. **Budgets et états** : familles cache/hints, chacune1974 préfixes payés
   budget/cancel,144 transitions d’oracle et48 seuils PMR ; substitutions exactes,
   aucune mémoire PMR vivante après retour/refus. Les autres variantes retiennent
   leurs1920/1968 préfixes propres. Ces modèles testent l’agrégation et les ports,
   pas toutes les géométries ni toutes les allocations ordinaires.
3. **Conversions numériques et plateformes** :32832 contrôles du helper
   sur huit exposants, Clang22/Linux et GCC13/Windows O2 strict. Le prototype
   acceptait12 valeurs hors lattice sous-débordant vers zéro et six conversions
   après changement d’arrondi ; rouge conservé, zéro après réparation. Ce défaut
   concerne le nouveau prototype, absent de production. Helpers purs liés sans
   navigation ; aucun nouveau passage global des autres plateformes.

## Gardes refusés et architecture

La dérivation entière utilise les contraintes `d_i+d_j≥g_ij`, avec `d_i`
entiers sur la lattice certifiée : le gain est au moins le plus grand poids
et la moitié de leur somme arrondie au supérieur. La preuve d’objectif vient
du scan complet de l’horloge, jamais des seuls scalaires de cache.
Cette relaxation reprend la motivation des
[graphes de dépendance pondérés](https://www.ijcai.org/proceedings/2019/63) ;
son adaptation au domaine physique RGN et sa preuve numérique sont spécifiques
au lot, sans qualification du solveur WDG complet.

Les lectures retenues refusent les minima de masques partiels : ceux-ci sont
des majorations du minimum, et ne prouvent pas une amélioration positive.
Seuls les certificats complets de la même identité autorisent le calcul.
Une absence externe signifie inconnu, une absence interne complète noPath.
Les hints ne prouvent ni coût ni couverture. Les sources expérimentales sont
archivées : injection des contrats et admission mémoire totale restent à revoir.
Le dernier hint possède4096 octets fixes hors PMR ; sa mémoire totale n’est
pas certifiée par le seul `search_bytes`. Aucun code expérimental intégré,
aucun ABI/Java modifié, aucun package possédé vidé.

| Essai | Scène | Contrôles | Delta scratch PMR | Garde |
| --- | --- | ---: | ---: | --- |
| Complet | 12 aller | 704224→620066 | -61672 | passe |
| Complet | 12 retour | 163975→179660 | -760 | refus |
| Contacts d’abord | 12 aller | 704224→624169 | -61672 | passe |
| Contacts d’abord | 12 retour | 163975→180104 | -760 | refus |
| Une tentative | 12 aller | 704224→624169 | -61672 | passe |
| Une tentative | 12 retour | 163975→180077 | -760 | refus |
| Routes fixes | 12 aller | 704224→714002 | 0 | refus |
| Cache complet | 12 aller | 704224→667379 | -38688 | passe |
| Cache complet | 12 retour | 163975→167070 | 0 | refus |
| Labels courants | 12 aller | 704224→704602 | 0 | refus |
| Graphe historique | 12 aller | 704224→659693 | -38688 | passe |
| Graphe historique | 12 retour | 163975→163986 | 0 | refus |
| Sommets indexés | 12 aller | 704224→654491 | -38688 | passe |
| Sommets indexés | 12 retour | 163975→163981 | 0 | refus |
| Premier passage | 12 aller | 704224→652619 | -38688 | passe |
| Premier passage | 12 retour | 163975→163978 | 0 | refus |
| Identités complètes | 12 aller | 704224→668487 | -23520 | passe |
| Identités complètes | 12 retour | 163975→163975 | 0 | passe |
| Identités complètes | 24 aller | 1000000→1000000 | 576 | refus |

![Gardes mesurés](resource-guards.png)

Vert : baisse/égalité ; rouge : hausse refusée. Échelles communes pour chaque
métrique ; cases24 non exécutées après refus ne sont pas des réussites.
Configurations natives identiques, métriques issues des rapports et images
inspectées. Aucun gain CPU ou mémoire totale revendiqué.

La bibliothèque et le runner de production sont identiques à`58e60173` :
[CBS11/Recast18/coordination35/Java, dix Studio et timings](../cbs-certified-objective-20261005/README.md)
gardent leur qualification datée, sans répétition large inchangée. Les huit24
et le refus/inconclusif streaming restent ouverts. Gardes IDE/imports/RGN/diff
passent ; aucune clôture de ticket ni conformité globale annoncée.

Prochaine action : qualifier une représentation compacte des identités du cache
partagé sous contrat, avec fallback64 bits, collisions et lectures payées
inchangées. Rejouer ensuite les gardes physiques et leurs variantes ; conserver
les plafonds et ces refus, sans compenser une régression de groupe par un autre lot.

`evidence.zip` : **387 entrées /25676828 octets**,
SHA-256 `8c172fa1eba90cce4d639842f79a5b1e233fe45999b04ad455e1d77ff6bbdd7f` ; CRC et hashes de chaque entrée vérifiés.
