# Contrôles guidés par l’objectif après refus de faisabilité

1 novembre 2026, ARCH-001/KIN-001, parent `d6f6ad59b`. Le noyau réutilise son
raffinement local pour proposer des contrôles depuis l’objectif lorsque toutes
ses anciennes phases de faisabilité ont échoué. L’évaluation réelle garde
l’unique décision d’admissibilité ; aucun réglage ou crédit n’est augmenté.

| Même matrice physique,48 cas/OS | Parent Windows / Linux | Candidat Windows / Linux |
| --- | ---: | ---: |
| Allers réellement terminés | 26 / 26 | 29 / 29 |
| Allers-retours réellement terminés | 21 / 19 | 24 / 22 |
| Anciennes fins entièrement exactes, CSV/mesures/logs acquittés | 21 / 19 | 21 / 19 |
| Refus natifs | 23 / 24 | 18 / 19 |
| Refus de support | 4 / 4 | 4 / 4 |
| Refus de certificat terminal | 0 / 1 | 2 / 3 |

Les phases physiques finales `qualified-*` sont identiques aux premières
phases `final-*` pour les48 CSV et mesures par OS. Les résultats de Recast
et Callgrind finaux sont `recast-qualified-*` et `profile-qualified`.

Aucun aller ou retour acquis perdu, aucun plafond de pas. Les trois nouvelles
fins complètes, identiques entre OS, sont `barrier-spline-10` et
`barrier-natural-1` (725 updates chacune), puis `barrier-natural-5` (670).
Trois échelles, deux modes et plusieurs orientations/sens sont couverts.
Les deux nouveaux refus terminaux proviennent de cas qui refusaient beaucoup
plus tôt ; ils ne sont pas transformés en arrivées. Le certificat Linux déjà
refusé reste conservé. Aucun refus restant n’a de témoin soutenu dans la grille
historique ; cette grille finie ne prouve aucune impossibilité physique.

## Cause et correction

Le [diagnostic parent](../support-refusal-20261031/README.md) établit un pas
physiquement admissible que la recherche manque. Tant que son meilleur score
reste refusé, la recherche dirige ses interpolations par la violation. Une
porte binaire peut rester plate ou infinie hors d’une petite région admissible,
alors que l’objectif fini contient encore une information exploitable.

Un test indépendant reproduit cet îlot non présent dans le stencil, avec coût
quadratique pouvant être négatif et refus plat. Le parent échoue. Le correctif
factorise l’interpolation existante par métrique : mêmes rayons, clamp, requêtes
et ordre pour la violation ; la préparation supplémentaire réutilise exactement
ce calcul avec le coût. Aucun algorithme recopié, fichier de production ou
nouveau paramètre. La phase utilise S parcours avec le même réglage S fourni
par le demandeur, à l’intérieur de sa réservation préexistante.

La projection locale considère tous les contrôles normalisés comme candidats
au sens de l’objectif seul. Elle ne représente pas une admission physique.
Chaque requête passe d’abord le véritable évaluateur, et seuls ses résultats
réels alimentent la sélection extérieure. La sélection intérieure n’est jamais
publiée ou retournée comme certificat. Après un premier échantillon admissible,
les échantillons réellement refusés ne passent pas dans le backtracking
extérieur. Les autres échantillons admissibles peuvent améliorer le résultat.
Exceptions originales, crédits cumulés et dernière évaluation immédiate du
driver restent conservés. Aucun refus retourné à l’hôte n’est relancé.

Le parcours original franchit maintenant son refus au tick332 : mêmes états
physiques jusqu’à cette capture, étape auparavant refusée maintenant admise.
Il avance jusqu’au tick355, puis refuse encore le support. Ce cas n’est donc
pas annoncé comme terminé. D’autres anciens refus progressent aussi, notamment
`barrier-linear-1` de4 à539 updates, sans arrivée ; les limites restent visibles.

## Architecture et ressources

Propriétaire : `motion/models/motion_driver_search.h`,570 lignes. Même
`MotionControlEvaluator`, mêmes valeurs `MotionControlScore/Selection` et
provenance. `refineMetric` partage le calcul ; `runObjective` est appelé
uniquement avec la projection locale de coût qui admet son domaine normalisé.
La composition synchrone emprunte l’évaluateur, sans source ou World retenu,
registre, nouvelle hiérarchie ou allocation propre. L’observation de ses vrais
résultats ne modifie que l’état local de recherche, jamais le monde publié.

Intent demeure le target ; Candidate les contrôles proposés. Les scores
d’objectif ne deviennent pas des Certificate. Admission/revalidation et
ExecutionAuthority restent chez mouvement/World. Le driver possède validation,
objectifs/limites, rollout et travail. SRP/ISP/DIP et substitution par le même
contrat sont conservés ; la nouvelle projection réutilise les mêmes primitives,
sans branche par scène ou consommateur. Aucun mode, API/ABI, choix Java/Studio,
configuration ou baseline numérique modifié. La revue est limitée à ce composant.

Avec D=7 champs, R=5 rayons existants et S parcours demandés : au plus
2+DS(4R+9) nouvelles évaluations, soit205 pour S=1 ; O(SD²(R+1)) de calcul/copies
et O(D) de stack supplémentaires, sans allocation/rétention propre. Le scratch
quadratique antérieur reste O(D²). Coûts des providers, callbacks, intégration,
verrouillage, allocations et libération exclus. Le préfixe entièrement refusé
S=1 passe au plus de820 à1025 appels, sous la réservation existante2233.
Les anciens fits réussis n’atteignent pas cette phase et gardent leurs traces.

Le travail augmente : deux refus historiques `reserved_work kind=0`, S=2,
passent de4560 à6110 intégrations chacun ; les deux `kind=1` à violation
infinie passent de1550 à3100. Ce dernier modèle ignore tous les contrôles
et retourne la même position hors domaine ; ce contrat opaque ne fournit
pas de preuve globale permettant de court-circuiter la nouvelle phase.
Dans les quatre cas, actual=reported, état et refus restent préservés ;
les bornes de travail existantes restent contrôlées, sans hausse de quota.
Travail total de la matrice :10 269 918→11 339 770 Windows,
10 289 784→11 372 536 Linux, avec davantage de déplacements réalisés. Maximum
observé913 614, sous le plafond original81 920 000. Aucun remboursement ni
relèvement de sweeps, horizon ou budget pour faire passer un cas.

Callgrind driven-motion historique complet :5 313 277 419 Ir contre
5 304 241 546 dans la référence conservée (+0,170 %), avec les quatre coûts de
refus supplémentaires explicités. Pas de paire reconstruite depuis le parent
documentaire immédiat, de gain CPU ou de performance Jolt déduite. Les sources
natives du parent documentaire et de la référence sont vérifiées identiques.

## Validation ciblée

48 nouveaux cas par OS :42 îlots admissibles sur les sept actuateurs, deux
positions non dyadiques et sweeps1/2/4 :21 violations finies constantes
et21 violations infinies, avec coût fini négatif autorisé ; trois exceptions
et trois quotas tardifs dans la nouvelle phase. Avec21 refus finis et21 refus
non finis déjà présents,
ce sont90 vérifications citées en cinq catégories ; les42 refus ne sont pas
comptés comme nouveaux. Les autres régressions restent actives. Rouge/vert
conservé ; les36 traces historiques et la sortie entière du modèle, sauf le
nouveau résumé, restent exactes. Les trois autres stdout consommateurs sont
exacts ; driven-motion ne change que les quatre coûts de refus cités.

Cinq seuls contrats par OS : motion-model-api, driven-motion, driven-motion-api,
movement-controller, lab-physics-branch. Les phases `qualified-windows` et
`qualified-linux` reconstruisent effectivement les entrées modifiées et
exécutent chacune ces cinq contrats sur la variante finale. Les phases
pilotes/green/final et `qualification-precheck.json` restent conservées
comme prévalidation de la première variante ; elles ne qualifient pas
le déplacement final du garde de violation infinie. Quatre revues Clang
strictes/cognitives et format des deux headers passent ; test594 lignes,
seuils de complexité et de taille inchangés. Aucun fichier/helper devenu mort.

48 parcours physiques par OS avec délais2048/jambe inchangés ; les anciennes
fins gardent aussi leurs applications terminales exactes. Recast du fitter :
trois meshes épinglés, originaux/édités, deux sens ;60 requêtes,48 candidats et
12 refus de route par OS, stdout identiques. Ce n’est pas une qualification
d’arrivées Recast. Aucun Java/Studio, autre benchmark ou passage global exécuté.
Links Windows600 s reste sous REG-002 et n’est pas rejoué.

![Parcours Windows observés](journeys.png)

Courbes : trois échelles, observations acquittées et applications terminales,
avance/vitesse normalisées et même axe de frames. Barres : vert=aller-retour,
orange=aller seul, gris=aucun aller ; parent puis candidat Windows. Figure
générée par le renderer du dépôt et inspectée, sans trajectoire synthétique.

Les commandes, entrées/source et images exécutables identifiées, logs, profils
et scripts sont conservés dans `evidence.tar.xz`, indexés/vérifiés via
`archive.json`. `qualification.json` porte les comparaisons ; les CSV compactés
référencent un contenu retenu et vérifié. Scratch prévu16MiB, arbres configurés
réutilisés, aucun SDK/worktree/binaire dupliqué ; `storage.json` porte le retrait
après vérification. Le contrôle Linux final n’atteste pas la rétention historique
intégrale de `/tmp` si ce scratch est déjà absent.

Suite : examiner les nouveaux refus de support et de certificat depuis leurs
captures actuelles, puis la continuation physique avant les frontières.
Le coût fini peut proposer malgré une violation infinie ; cette dernière
n’est jamais interpolée comme une parabole de faisabilité. Le noyau demeure
borné et incomplet pour un provider opaque ; ni optimum global
ni sûreté future ne découlent d’un seul pas admissible. Cases composites,
ARCH-001/KIN-001 et compteur128/222 restent ouverts/inchangés.
