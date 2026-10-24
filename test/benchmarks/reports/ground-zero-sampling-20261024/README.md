# Contour Ground sans échantillonnage de détail — 24 octobre 2026

Une configuration publique autorisée, `detailSampleDistance=0` ou0,5, provoquait une lecture avant le tableau de contour : `nhull` restait nul et le triangulateur lisait `hull[-1]`. ASan confirme le débordement depuis `GroundNavigationProvider::build`. Le relevé statique initial complet est conservé dans le [lot d’inventaire](../native-static-inventory-20261024/README.md).

Le noyau conserve maintenant le contour des sommets originaux lorsque les échantillons de hauteur sont désactivés, puis réutilise le même triangulateur. Il refuse aussi un nombre de sommets incompatible avec un polygone et son espace fixe, avant copie. Aucun nouveau mode, marge, budget, défaut ou ABI :1.139 et baseline164 conservés. Le seuil historique de désactivation n’est pas modifié. La source [Recast amont](https://github.com/recastnavigation/recastnavigation/blob/main/Recast/Source/RecastMeshDetail.cpp) a été consultée pour vérifier la séparation contour/échantillonnage ; la reproduction locale instrumentée établit le défaut RGN.

Le travail ajouté porte sur V sommets originaux :O(V) écritures, O(1) mémoire auxiliaire/retenue supplémentaire, dans le tableau de contour existant. Aucun callback de hauteur ni allocation dans cette branche ; les coûts de construction et triangulation extérieurs restent distincts. C’est une correction de sûreté, sans revendication de gain CPU.

## Contrats et propriétaires

`GroundBuildSettings` porte l’Intent transmis par C++/C/Java/Studio. Le helper numérique privé prépare le Candidate ; le résultat n’est pas un certificat de séparation physique. Les contrôles et propriétaires de publication de `GroundNavigationProvider` restent ceux de l’Admission existante. Les quotas refusés conservent le maillage précédent. Aucune ExecutionAuthority n’est créée ou transférée par un maillage ; les propriétaires d’exécution et leurs événements restent inchangés. La borne triangulaire et la taille du workspace sont des invariants structurels, pas des réglages utilisateur cachés. Aucun chemin concurrent remplacé ni nouvelle hiérarchie n’est introduit.

## Cinq catégories de qualification

| Catégorie | Preuve et portée |
| --- | --- |
| Régression rouge/verte | Ancien noyau :ASan sous0/0,5 ; contrôles positifs0,9/6 conservés. Le test permanent nouveau échoue sur l’archive native originale et passe avec le noyau corrigé sous ASan/UBSan. |
| Contrats et ports | Par OS :720 constructions,1440 routes aller/retour et144 refus de remplacement ;20 contrats natifs et six Studio, Gradle/FFM/publication. C vérifie deux niveaux LoD0/0,5 ; Java15 constructions/30 routes. Trois réglages Studio0/0,5/6 terminent deux acteurs par plateforme ; cinématique uniquement. Desktop Windows compilé, aucune session GUI interactive qualifiée. |
| Revue et mémoire | Propriétaire numérique, fixture C++ et fixture Studio propres sous Clang22. Le C conserve quatre diagnostics hérités des initialiseurs `memset`, déjà dans l’inventaire ; pas de règle supprimée. Memcheck156020 allocations/libérations, zéro erreur/fuite. L’import final de la fixture garde les deux objets GCC identiques. |
| Corpus externes | Recast Dungeon, NavTest et Undulating, modes marche et liens, avant/après édition et dans les deux sens. Références complètes1.139 et candidat, sans substitution d’objet. 432 comparaisons monolithique/streaming par SDK et OS ;280 paires de captures conservées. Seules quatre mesures CPU et des identités de sources locales diffèrent :bijection injective et géométrie/payload intégralement égaux, différences brutes conservées. Aucun identifiant de production n’est réécrit. |
| Benchmarks protégés |21 entrées,18 binaires identiques. Les trois clients Ground modifiés utilisent huit triplets après chauffe et les contrôles de référence du framework, sous les seuils originaux. Médianes processus référence/candidat :Ground208,652/211,149ms, streaming358,523/365,594ms, scénarios15,774/15,600ms. Ces durées processus sont distinctes des métriques internes et de leurs plafonds absolus. Aucun gain CPU global revendiqué. |

La matrice varie trois échelles, rotation/translation, pente, ordre des triangles, trois partitions, deux tailles de polygones et cinq réglages d’échantillonnage. Elle ne prouve pas une progression universelle de foule ni une certification physique générale. Les replays Studio renvoient3 par contrat :navigation `succeeded`, `physics=not_simulated`, deux arrivées à6,100000318s. Le [visuel](journey.png) provient du runner natif :gris=terrain, vert=corridor, bleu=trajet, orange=application cinématique ; configuration nulle explicite.

## Écarts et limites conservés

Le premier essai de matrice comportait une limite de saut inférieure à la marche sur certaines échelles ; le test a été corrigé pour respecter la validation publique, sans changer les paramètres produit. Les premiers essais Gradle refusent le verrou hors workspace puis le format Java ; les passes finales utilisent le même cache autorisé et le formateur du dépôt. Un guard CTest absent de ces builds et deux PATH MinGW incomplets sont conservés comme erreurs de préparation.

L’audit des commandes a aussi retrouvé une erreur de variable dans le runner privé de corpus :après Dungeon, les trois références utilisaient le candidat. Ces sorties sont retenues sous `candidate-control-records`, distinctes des vraies références rejouées sous le même plafond600s. Le vérificateur contrôle désormais les chemins et empreintes des exécutables avant d’accepter les comparaisons. Les comparatifs de benchmark utilisaient déjà leurs deux archives distinctes et n’ont pas été invalidés.

Les points de support discrets et refus de réservation déjà présents dans les corpus restent explicites ; pas de déclaration de sûreté physique globale. Les neuf grands refus locaux Ground, le scan statique global et ARCH-001/PLAN-001 restent ouverts.120 cases cochées/102 ouvertes,11 tickets actifs :aucune clôture artificielle. Les huit optimums exacts CBS restent hors critères de livraison acceptés.

Preuves complètes et commandes :[qualification](qualification.json), [archive](evidence.zip), [vérificateur](verify.py). Les références de validation privées restent sous `build/ground-zero-sampling-20261024` ; les historiques de source sont dans Git. Aucun code algorithmique livré ne dépend des outils de preuve.
