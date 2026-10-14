# Ground : arrivée finale sur les chemins discrets

PLAN-001, 14 octobre 2026. Premier correctif de comportement issu du
[diagnostic de congestion](../ground-congestion-diagnosis-20261014/README.md).
Les neuf grands blocages restent ouverts ; ce lot ne clôture pas Ground.

## Défaut et correction

Un groupe de quatre acteurs autour du trou terminait à **3/4** : le dernier
acteur, sur un chemin discret, restait bloqué à environ 0,54 m du point final
malgré un rayon d'arrivée utilisateur de 5 m. Le follower exigeait encore le
dernier waypoint. Le suivi de courbe et le contrat de proposition d'arrivée
acceptaient déjà une courte fin de route à l'intérieur du rayon final.

Le follower discret consomme maintenant cette fin quand la **distance ordonnée
restante et la distance au point final** respectent le rayon utilisateur. Il
conserve le préfixe d'une longue boucle, les étapes intermédiaires et la
sémantique de rayon nul. Le curseur et sa somme de suffixe sont mis à jour
ensemble. Aucun défaut, quota, watchdog, mode public ou ABI ajouté/modifié.

Le même groupe arrive à **4/4**, avec ses paramètres d'origine. Le point final
observé de l'acteur corrigé reste à 4,29 m du but demandé. Aucun déplacement
instantané, relâchement de collision ou exception par nom de scène.

## Cinq catégories de validation

| Catégorie | Périmètre | Résultat et limite |
| --- | --- | --- |
| Régression native | Trois échelles, courte fin, préfixe de boucle et étape intermédiaire | Même fixture corrigée : rouge sur archive de référence GCC13 Linux, verte sur candidate ; verte Windows GCC13 |
| Studio ciblé et corps | 12 variantes sphériques : deux dynamiques, deux transformations, trois ordres ; 12 capsules verticales plus hautes | Toutes arrivent à 4/4 avec audit ; nouveau garde Studio permanent pour les 12 variantes sphériques |
| Matrices et densité | Deux matrices de 27 scènes/ordres et 15 sous-groupes de 2 à 32 acteurs, plus neuf replays originaux | Matrices 18/27 chacune, audits 54/54 ; sous-groupe du trou à quatre corrigé ; autres refus conservés |
| Consommateurs | 151 contrats par union de 62 puis 89, dont 103/103 Studio et catalogue 24/24 ; Recast édité aller/retour, C/Java FFM et publication locale ; huit grands catalogues CBS bornés, 192 arrivées | Reçus complets conservés ; aucune physique hôte ou GUI interactive qualifiée |
| Coût et profils | Contrat historique `path-following`, mesures contrôlées via `regression.timing` ; nouvelle flamme des flux opposés | Non-régression : médianes 92,50 → 92,69 ms, contrôle 94,08 ms ; aucun gain CPU général revendiqué |

Les seuils du framework historique restent inchangés. Le comparatif passe ses
contrôles de référence et son contrat absolu. Il couvre le benchmark du suivi,
pas les 21 anciens benchmarks ni une campagne native globale.

Le nouveau test `rgn.editor-crowd-arrival-region` utilise le runner et l'audit
communs. Il conserve 1 800 pas, le timeout de chaque enfant et les budgets des
fixtures. Il fait partie du profil `editor-crowd-diverse` ; les neuf cas ouverts
restent dans la matrice complète, sans xfail ni résultat converti en succès.
Ce même nouveau garde passe de **9/12 sur le runner de référence à 12/12** sur
la candidate ; il ne s'agit pas de douze échecs initiaux.

Les huit grands catalogues CBS bornés conservent facteur 1,25, 1 s et 64 Mio,
sans plafond caché d'expansions/nœuds. Les 192 arrivées sont vérifiées par le
replay partagé. Les huit grands optimums exacts ne sont pas rejoués ici et
restent hors critères de clôture ; aucun refus historique n'est effacé.

[Flamme actuelle](counterflow64/flamegraph.svg) : `cpu-clock:u`, 199 Hz, DWARF
65 528 octets, 0 % de parents/feuilles inconnus. Tous les champs natifs hors
durées sont identiques au replay non profilé de la candidate. Largeur = période
CPU échantillonnée, hauteur = pile ; les couleurs ne mesurent pas la gravité.
Elle couvre construction et exécution jusqu'au blocage, pas une preuve de gain.
La flamme et le comparatif de trajectoires ont été inspectés visuellement.

Le retour Volume à 28 reste à 104,65 s simulées ; son replay actuel compte
983 091 contrôles, contre 980 494 dans la preuve ancienne. Cette différence
reste visible dans les preuves et le suivi, sans seuil assoupli ni gain de
fluidité revendiqué. Le journal Studio complet est conservé dans son archive.

## Corps et hypothèses vérifiées

L'audit partagé reste strict pour les capsules réduites à des sphères.
Les douze capsules plus hautes utilisent un certificat séparé : mêmes rayon
et hauteur, axes verticaux parallèles, étendue globale des hauteurs de pieds
inférieure à la longueur des axes. Ce recouvrement persiste pendant chaque
interpolation linéaire ; la distance entre axes est donc exactement leur
distance XY. La projection XY réutilise l'oracle de balayage existant, sans
changer ses seuils ni les entrées réellement simulées. Les champs de dynamique
et contrôles natifs des vrais corps sont conservés.

Cela ne qualifie pas les capsules inclinées, les axes verticalement disjoints,
les escaliers ou les corps de dimensions différentes. Douze premiers essais
étiquetés « capsule » utilisaient en réalité l'identité 1, donc des boîtes :
leurs quatre arrivées ne sont pas qualifiées par l'oracle sphérique. Ils sont
conservés avec leurs refus. Une première condition de plan Z exactement constant
a aussi refusé des variations numériques ; elle n'est pas utilisée comme preuve.
Le certificat retenu repose sur le recouvrement géométrique, sans epsilon ajouté.

Le premier montage de régression native n'amorçait pas le waypoint de départ.
Il a été corrigé avant le rouge/vert retenu sur les deux archives. Les essais
initiaux restent distincts des preuves finales.

## Architecture et suite

Correction dans le follower propriétaire, sous le même contrat C++ consommé par
le contrôleur, C, Java et Studio. Le scalaire de suffixe existant est réutilisé :
aucun nouveau stockage ou algorithme dans les bindings. L'auteur de fixture passe
une scène privée au runner de test commun ; les autres scénarios gardent leur
générateur et leurs paramètres. Aucun framework de production déplacé.

Les matrices initiale et transformée restent refusées, malgré les audits sûrs.
Le passage atteint 20/21/21 sur l'original et 18/23/21 après transformation ;
le trou et les flux opposés restent à zéro arrivée au premier blocage.
La prochaine étape porte sur les dépendances entre acteurs et la coordination
persistante sous les budgets existants. PLAN-001/ARCH-001 restent ouverts.

## Preuves

[Comparaison mesurée](arrival-region.png), générée avec
`tools/visualization/render_crowd_arrival_region.py`, axes identiques : vert arrivé,
rouge échec de progression, pointillés région finale. Les traces sont natives,
pas une trajectoire inventée.

[Identité native](identity.json), [synthèse vérifiée](summary.json) et
[manifeste des archives](manifest.json). Les archives retiennent scènes, rapports,
refus, sources des recettes, rouge/vert, JUnit, publication et mesures contrôlées.
Les liens et chaque membre d'archive sont vérifiés avant intégration.
