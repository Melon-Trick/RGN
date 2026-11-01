# Un refus physique prédit choisit le freinage commun

1er novembre 2026, ARCH-001/KIN-001 ; parent `416ebe770`.

Le retour Ground naturel11 sous gravité oblique, auparavant refusé à481
updates sur Linux, termine maintenant à**750 updates physiques** avec deux
arrivées au repos. La matrice corporelle passe de14/15 Windows,13/15 Linux
à**14/15 sur chaque OS**. Les27 réussites initiales sont préservées.
Le refus de masse3/sans amortissement reste identique au pas390 sur les deux
OS ; il n’est ni masqué ni reclassé en succès. Compteur128/222,11 tickets actifs.

## Cause partagée et correction

La préparation recevait le fait « le préfixe physique a refusé », puis choisissait
une intention différente selon `hasTrajectory()`. Une trajectoire retenue
recevait encore l’anticipation géométrique du suivi ; un chemin discret recevait
le freinage de support. Un changement de représentation ne doit pas transformer
un refus du modèle en une nouvelle intention de suivi de la même continuation.

Le propriétaire existant choisit désormais le même **freinage transitoire de
support** après ce refus, pour les deux représentations. Le booléen privé est
nommé `prefixRefused`, sans changement de type ou d’ABI. L’état de freinage
choisi par l’utilisateur reste chez le contrôleur ; le candidat ne déclare
aucune arrivée. Modèle,limites natives,support balayé,réponse finale,source,
admission et unique application World conservent leurs portes indépendantes.
Une intention n’est pas un certificat d’arrêt futur. Aucun retry,reset de
crédits,default ou réglage de comportement ajouté. Trois fichiers Native
existants sont modifiés ; aucune nouvelle famille ou façade de production.

`hasTrajectory()` ne signifie pas « courbe cubique ». Les polylines optimisées
7/8 peuvent aussi posséder cette représentation retenue, comme le confirme
la suite étendue. Le catalogue de lissage n’est pas modifié et ces modes
restent des polylines. Aucun branchement sur une scène,une masse,un OS ou
une identité de fixture n’est ajouté à la production.

## Validation bornée et écarts conservés

- Rouge/vert sur les deux OS : le nouveau contrat échoue avant correction
  sur la sélection de l’intention transitoire,avant tout fit, puis passe.
  Les12 cas discrets historiques restent ;48 variantes retenues couvrent
  Hermite,polylines optimisées7/8 et naturel11,sur trois échelles,deux signes
  et deux axes. Cinq catégories communes : déclenchement/différé avant fit,
  réponse physique non coopérative,refus spatial,rollback et préflight/hints.
  Les contrats antérieurs d’erreur/quota/provenance continuent de passer.
- Six seuls CTests directs Native/Lab par OS passent : `driven-motion`,
  `driven-motion-api`,`movement-controller`,`lab-physics-branch` et les deux
  régressions terminales. Le stdout historique des six est exact après retrait
  du seul nouveau compteur de contrat du test natif. Le contrat natif est rejoué
  seul après son extension aux polylines optimisées ; aucune autre compilation
  ou campagne Java/Studio/CBS n’est lancée.
- Les cinq groupes corporels restent une investigation non intégrée. Sur les
  onze CTests combinés par OS,dix passent et **masse/amortissement échoue**.
  Ce statut global n’est pas déclaré vert. Chaque assertion de réussite de
  la matrice reste intacte ; son wiring/source demeure dans le working tree
  pour le correctif suivant et ne fait pas partie du commit natif.
- Trois meshes Recast,leurs deux snapshots et les deux sens :60 requêtes par
  OS,48 candidats acceptés et12 refus de route. Consommateur de support à un
  pas,prévision explicitement désactivée dans cette ancienne fixture : cela
  ne qualifie ni une arrivée physique Recast ni toutes les courbes.
- Les96 anciens parcours privés terminent :46/48 par OS gardent exactement
  métriques,prédictions et CSV. Deux parcours de polyline optimisée7 changent
  sur chaque OS,comme attendu quand leur préfixe refuse :

| Fixture historique, sur chaque OS | Updates avant → après | Crédits avant → après |
| --- | ---: | ---: |
| `barrier-spline-6`,mode7 | 733 →748 | 335951 →335448 |
| `barrier-spline-11`,mode7 | 727 →733 | 670940 →506551 |

Les noms « spline » de ces deux fixtures restent historiques. Ce ne sont pas
des replays identiques : commandes/intention et positions changent. Leurs deux
arrivées au repos,limites réelles,support,ordre et acquittements sont contrôlés
par le protocole natif inchangé ; échéances2048/jambe,plafond81 920 000 crédits
et8+64 pas terminaux conservés. Les différences sur frames communes et les
anciennes captures sont retenues dans `historical-comparison.json` ; aucun
seuil de benchmark assoupli ni référence remplacée. Un nombre inférieur de
queries ne constitue pas ici une mesure de gain CPU.

Deux anciens corps Hermite,identiques dans leurs compteurs d’updates et de
contacts de suivi,ont aussi des poses différentes : capsule large740 updates,
écart maximal par coordonnée observée1,068 mm ; sphère1424 updates,5,424 µm.
Ils passent toujours les mêmes contrôles physiques ; crédits2 224 643→2 215 831
et3 560 552→3 560 479. Le nouveau succès naturel Linux dépense407 538 crédits ;
comparer un trajet achevé à son ancien refus n’est pas une mesure de performance.
Les CSV/stdout complets restent dans la preuve,avec les écarts et leurs limites.

Six revues finales strictes/cognitives des trois fichiers Native passent ;
le consommateur privé de matrice passe aussi ses deux revues. Les quatre
entrées sont formatées. Les snapshots de source,compilations,tests et images
finales exécutées sont conservés ; aucun hash de binaire initial rouge n’avait
été enregistré,ce qui limite cette provenance. Le binaire Lab final est hashé
avant/après ses48 replays par OS. Arbres configurés réutilisés,aucune copie SDK.

## Observation et limites de continuation

![Retour réel corrigé](prefix-braking.png)

Rouge : observations avant refus ; bleu : observations et reçus acquittés après
correction. La croix marque la source refusée,le gris l’obstacle. Axes XY
normalisés à la même échelle ; le cercle n’est que la projection XY du rayon
du but.751 frames natives jointes sans trou,deux arrivées et vitesse finale
nulle. Rendu depuis le lecteur de `tools/visualization`,inspecté ; aucune
trajectoire synthétique ni application de commande refusée.

La [Dynamic Window Approach](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf)
filtre des vitesses selon l’arrêt admissible dans son modèle de robot.
Les notes de [MPC de Tedrake](https://underactuated.mit.edu/trajopt.html)
exposent les conditions de faisabilité récursive. **Déduction pour RGN** : un
préfixe fini de suivi,et même une intention de freinage,n’établissent pas à eux
seuls une continuation physique sûre sous contacts et observations changeantes.
Ces travaux ne sont pas une preuve pour Jolt ; aucun nouvel algorithme n’est
importé ou ajouté dans ce lot.

Suite prioritaire : le cas de masse faible ne déclenche toujours pas de
prévision. Réutiliser les séquences/certificats existants pour vérifier une
continuation physique avant le point où l’ajustement ne trouve plus de candidat,
avec mêmes crédits/source/admission. L’essai antérieur de prévision32 systématique
reste écarté : il régressait en progression. Ne pas assimiler une recherche
finie infructueuse à une impossibilité,ni ajouter une exception de fixture.
Dense,actions,mutations et capacités physiques publiques restent ouverts.

Les sources de la matrice et ses quatre fichiers de wiring restent préparés
dans le checkout : `test/lab/tests/ground_body_contract_tests.cpp`,CMake Lab,
`tools/test/development.json`,`test_development_scopes.py` et `DEVELOPMENT.md`.
Ils réutilisent le même build ; ne pas les supprimer/recréer à chaque correctif.
La preuve est indexée dans `archive.json` et compressée dans `evidence.tar.xz` ;
stockage/rétention dans `storage.json`. Le scratch terminé est retiré après
vérification,les produits du diagnostic encore actif sont conservés.
