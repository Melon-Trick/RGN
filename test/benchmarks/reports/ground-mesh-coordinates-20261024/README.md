# Ground : coordonnées encodées et métriques exactes — 24 octobre 2026

LINT-002 / ARCH-001, référence complète `0db302402228106702424bd1fe998ea14e868572`.
Windows MinGW et Linux GCC13 x86_64 Release ; ABI1.139,193 headers publics,schéma et
baseline164 conservés. Aucun défaut,quota,marge ou mode public modifié.

La référence produit trois erreurs vérifiées sur les deux OS :orientation131071
au lieu de−4294836225,fusion−1 au lieu de8589672450,et succès après conversion du
contour(65536,…,65536) vers(0,…,0). UBSan reproduit le débordement signé du kernel
inline de référence ;SDK de référence non instrumenté dans cette sonde.

Le propriétaire privé existant partage désormais des mesures int64 exactes pour
les coordonnées locales non négatives int32 :différences élargies avant produits,
2×INT_MAX² tient dans int64. Orientation,pontage des trous,triangulation et scores
de fusion utilisent ce même kernel ;ordre de parcours et départage inchangés.
Le score et le candidat de fusion privés passent de4/20 à8/24octets ;aucune ABI
publique changée. Corpus et benchmarks lient chaque client au SDK complet de son
rôle ;aucun mélange de layouts privés anciens/nouveaux.

La préparation pure des contours refuse les coordonnées actives hors uint16
avant triangulation,allocation ou mutation du maillage. Les trois composantes sont
contrôlées ;les contours inutilisés courts ne requièrent pas de stockage. Les sommes
de comptes sont contrôlées avant addition et la limite historique des entrées reste
65533 sommets. Une dimension raster supérieure à65535 ne refuse pas à elle seule
une géométrie active encodable. Les sorties candidates ne publient rien :Intent et
contrôles existants conservés,admission atomique du provider inchangée,aucune
intervention dans l’autorité d’exécution.

Une boîte de projection peut dépasser uint16 alors que le maillage tient dans
l’encodage :la référence convertit65516..65536 en65516..1. Le propriétaire de
quantification retourne désormais une capacité booléenne sans sortie partielle ;
les boîtes non encodables emploient le visiteur flottant existant,sans saturation
ni élargissement de la projection physique. Les bornes linéaires incluent aussi
les sommets de détail,comme le producteur BV. Le visiteur conserve l’exclusion
off-mesh et l’arrêt anticipé ;chemin BV encodable et ordre historique conservés.
O(1) pour l’essai de quantification ;O(P×(V+D)) pour P polygones et leurs V coins/D
sommets de détail en parcours linéaire,O(1) de scratch,sans rétention ni allocation
hors visiteur. Aucun gain asymptotique/CPU revendiqué.

Cinq catégories permanentes de `rgn.ground-mesh-coordinates` :

| Catégorie | Preuve |
| --- | --- |
| Mesures |25 couples de dimensions,jusqu’à INT_MAX ;orientation et diagonales exactes |
| Triangulation |64 variantes d’un contour concave,8 symétries,4 échelles,2 translations ;ordre des oreilles,aire et winding conservés |
| Fusion |5 dimensions,score entier complet jusqu’à8589672450 et candidat cohérent |
| Encodage |8 maillages aux grandes bornes,12 coordonnées refusées avant allocation/mutation,comptes/contours courts/null vérifiés ;quantification,hauteurs de détail,BV/linéaire et arrêt anticipé concordants |
| Admission publique |12 grandes grilles clairsemées et12 maillages proches de la limite admis ;12 candidats non encodables refusés,24 parcours conservés et12 projections hors portée refusées |

La fixture initiale employait à tort le stride du maillage publié pour le scratch
de fusion ;corrigée avant la campagne retenue. Conversions explicites des fixtures
et indentation héritée du builder réparées après revue. Le contrôle de limite a ensuite révélé le bouclage BV :17/18 contrats conservés et un refus par OS avant le correctif partagé ;ces échecs sont retenus. Les essais sont conservés.
Les complexités O(1) des mesures et O(C+V)/O(1) de la préparation sont commentées ;
un parcours de validation supplémentaire n’est pas présenté comme un gain CPU.

Validation finale :18 contrats natifs et5 contrats de ports par OS,puis Gradle check/nativeTest/build/verifyPublication dans un seul graphe par OS. Huit revues strictes Linux passent,avec fixture finale et headers audités directement.

ASan/UBSan/float-cast instrumente tous les kernels adaptés de build et query,le provider et la fixture ;reste du SDK non instrumenté. Memcheck du SDK lié :3,929 allocations/libérations,471,751,748 octets alloués au total,zéro erreur/fuite.

Douze tailles privées préexistantes et24 identités de timers conservées par OS ;le changement du score/candidat privé de fusion est qualifié séparément(4/20→8/24octets). 193 headers publics et schéma inchangés. Trois cartes Recast Dungeon/nav_test/undulating,mondes édités et deux sens :208 paires concordantes après retrait des quatre seules durées et bijection contrôlée des identités de source propres à chaque processus.

Les21 contrats absolus de benchmark Linux et les comparatifs des exécutables modifiés passent leurs seuils originaux,sans inconclusif ni réglage modifié. 18 exécutables sont identiques.

| Processus (médiane ms,8 échantillons/rôle) | Référence | Candidat |
| --- | ---: | ---: |
| ground-navigation | 229.347 | 228.730 |
| ground-streaming | 402.738 | 399.465 |
| ground-scenarios | 18.009 | 18.332 |

Il s’agit de durées du processus,distinctes des métriques internes du solveur ;aucun gain CPU revendiqué. Le premier essai est conservé :contrôle de référence instable pour ground-navigation et plafond streaming dépassé dans les deux rôles. Une unique reprise isolée avec mêmes binaires,seuils et recettes donne la qualification finale ci-dessus ;le premier refus ne devient pas un passage.


Les deux images inspectées proviennent des sorties natives Dungeon phase0/query13,
avec mêmes axes et relief×4. Orange=monolithique,bleu=streaming,gris=géométrie ;
les durées affichées décrivent ces captures,sans verdict CPU.

Limites : coordonnées locales non négatives int32,aucune promesse de déplacements
sur tout l’intervalle signé int32. Rasterisation verticale,conversions et entrées
optionnelles merge/copy restantes,autres identités/champs,parité de configuration
Java,scan statique global,GUI complète et grands refus Ground restent ouverts.
La préparation des entrées ne prouve pas tous les encodages régionaux/polygones.
ARCH-001/LINT-002/PLAN-001 ne sont pas clos ;aucun nouveau décompte global.

Voir qualification.json,manifest.json,evidence.zip et verify.py. Les scripts et
recettes conservent leurs paramètres ;SDK complets figés sous
build/ground-mesh-coordinates-20261024/reference,identifiés par SHA et commit.
Les rapports WSL sont produits dans /tmp avant copie. Le passage instrumenté
indique explicitement son périmètre ;les autres consommateurs utilisent le SDK
complet actuel ou celui de référence.
