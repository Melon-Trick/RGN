# Ground : continuation après correction réactive

Qualification du **15 octobre 2026**, PLAN-001/ARCH-001. Une cause commune de
commande invalide est corrigée ; **Ground reste partiel**. Les nouvelles scènes
à buts distincts passent de **33/54 à 48/54**, sans réussite antérieure perdue.

## Contrat et architecture

Une correction réactive pouvait avancer dans le sens demandé tout en compromettant
la commande suivante du contrôleur. Le certificat du pas physique ne prouve pas
que le contrôleur pourra reprendre son corridor avec sa dynamique.

`IntentStep::needsRecovery` conserve le déclencheur d’accélération opposée et
examine aussi le cap corrigé sur la distance de preview choisie par l’utilisateur.
`MotionPlan` fournit support et clearance ; `ControllerIntentAccess` expose le
réglage du contrôleur propriétaire. Cette sonde **déclenche** la récupération,
elle ne constitue pas une preuve de continuation ou de terminaison. Capture,
stratégies destination/arrêt, quotas, certification et publication atomique
restent propriétaires de ces garanties et de leurs refus.

Le service commun dépend de `IntentRuntime`, derrière `IPhysicalAvoidanceIntents`,
pour les chemins synchrones et différés. Aucun stockage retenu, fichier
d’algorithme, mode, réglage, défaut généré ou ABI ajouté. Une requête de support
supplémentaire peut être effectuée pour un cap corrigé. Aucune exception de scène,
position, effectif ou ordre en production.

## Cinq catégories de validation

| Catégorie | Résultat retenu | Portée |
| --- | --- | --- |
| Natif et propriété | Ancien code rouge, candidat vert ; **18 variantes** | Trois axes × trois échelles × deux prévisions ; limites physiques, support, arrivée au repos et contrats de préparation/annulation |
| Studio et généralité | **155/155 contrats**, dont **107/107 Studio** et catalogue **24/24**, aucun skip | Garde permanent de 18 scènes à quatre ; 54 nouvelles variantes, trois dynamiques/deux transformations/trois ordres : **33→48**, 54 audits sûrs. Groupes à 4/8/16/64 : **1/12→5/12**, anciens pilotes **5/11→5/11** |
| Rejeux antérieurs | Matrices **18/27 chacune**, 54 audits sûrs ; sphères **29/36** et capsules **9/18** conservées | Aucune réussite perdue, entrées des anciennes variantes identiques par SHA-256 ; Recast édité dans les deux sens avec refus attendus conservés |
| Consommateurs | C++/C et Java FFM/publication locale passent ; CBS borné **8/8, 192 arrivées** | Paramètres, marges, plafonds et ABI conservés ; aucune session interactive GUI ou physique hôte externe qualifiée |
| Coûts et revue | Cinq unités Clang strict ; **21/21 contrats de benchmark**, **20/21 chronos passants et 1 inconclusif** ; scénario réel contrôlé passant ; deux profils CPU | `snapshot-cow` reste inconclusif. Deux images de traces et deux flammes inspectées ; aucune qualification temporelle globale revendiquée |

Les 155 tests sont une sélection sur **412 enregistrés**, pas une qualification
globale du projet. Le nettoyage d’includes est suivi d’un rebuild Windows et
2/2 contrats natifs ciblés. Les **29 sections chargeables ELF** sont identiques
au candidat comportemental testé, hors identité de build/debug. Sources et hashes
avant nettoyage sont conservés avec la qualification élargie.

Les capsules sont égales et verticales, avec recouvrement des axes prouvé sur
toute la trace. Boîtes, corps inclinés et dimensions mixtes restent hors de
cet oracle indépendant. La physique hôte reste `not_simulated`.

Les buts distincts sont des **requêtes de test supplémentaires**, construites dans
les régions originales avec la précision de waypoint comme rayon final. Le garde
conserve `original-regions.json` après les mêmes transformations/permutations et
vérifie les positions finales dans ces régions. Cette fabrique de fixtures ne
livre pas un allocateur natif de stationnement.

## Coût mesuré et limite temporelle

Sur le flux opposé à quatre déjà passant, tous les champs hors temps sont
identiques : **181 182 pas de prévision**, **19 782 paires**, pic retenu
**28 080 octets**, aucun refus de budget. Le contrôle de bout en bout, rapport
natif et audit indépendant inclus, donne **564,27 → 556,67 ms**, contrôle de
référence **569,52 ms**. Huit paires, un échauffement, plafond relatif 10 % / marge
5 ms inchangés : non-régression, sans gain CPU revendiqué.

`snapshot-cow` donne 123,33 ms pour la référence, 110,54 ms pour le candidat et
110,99 ms pour le contrôle de référence. Le contrôle inverse échoue :
**inconclusif, jamais converti en pass**. Les deux exécutables ont le même SHA-256 ;
20 des 21 paires sont identiques bit à bit. Le benchmark d’évitement, seule paire
différente, passe. L’inventaire a été terminé sans répéter les sept premières
mesures et sans changer charges, baselines ou seuils.
[Mesures complètes](benchmark-timing-summary.json).

Deux captures `cpu-clock:u`, 199 Hz, DWARF 64 Kio conservent leurs champs hors temps
et **0 % de piles inconnues**. Le cas court représente environ 236 ms CPU, le flux
dense 5,27 s ; le premier a une résolution d’échantillonnage limitée. Sur le flux
dense : validation des contraintes de vitesse ≈15,92 % du coût propre et
projection alternée ≈12,20 %. Ce sont des pistes partagées à mesurer, sans nouveau
défaut CBS démontré. [Flamme dense](historical-counterflow64-flamegraph.svg),
[flamme du passage](parking-4-doorway64-local-flamegraph.svg),
[identités](profile-results.json). Les copies texte affichées des hotspots ont leurs
espaces finaux retirés ; les sorties brutes restent dans `profiles.tar.xz`.

## Propositions exclues

Prévoir pour **toute** vitesse différente passait 51/54 variantes privées mais
échouait à la qualification : **153/155 contrats**,105/107 Studio ; perte du
contrat `editor-intent-job` et timeout original de 180 s de
`editor-intent-step-stopping`. Java n’a pas été lancé après cet échec. Cette
activation systématique est retirée. Une règle limitée à l’horizon de réponse
restait rouge au nouveau test natif et est aussi exclue.

Un premier lancement avait doublé le préfixe `rgn.` : build réussi mais aucun test
exécuté, erreur de harnais conservée. Deux passages Clang ont demandé un retrait
d’include inutilisé et trois imports directs du test ; refus et passage strict
final sont conservés. Aucun timeout, quota, watchdog ou attente assoupli.

## Limites et suite

Six flux opposés lents à quatre et sept populations à buts distincts stagnent
encore. Les neuf grands blocages historiques, sept variantes sphériques à seize
et neuf capsules à huit restent ouverts. Un flux lent restant admet **984 prévisions
sans refus de budget**, avec deux agents déjà arrêtés près des destinations.

Construire les places finales et leurs approches sous contrat natif partagé
Engine/C/Java/Studio, puis coordonner l’ordre d’accès des groupes concernés.
Le [diagnostic de placement terminal](../ground-routing-policies-20261015/README.md)
reste conservé ; augmenter un quota ne répare pas un catalogue incompatible.

Les travaux des auteurs sur [ORCA et MAPF local](https://arxiv.org/abs/2107.00246)
coordonnent des sous-groupes bloqués : direction de composition, pas preuve de
garanties identiques dans notre domaine physique. Les garanties
[ORCA cinématiques](https://gamma-web.iacs.umd.edu/ORCA-DD/) restent liées à leur
modèle. Le [périmètre CBS accepté](../../../../docs/cbs_delivery_scope.md) reste
inchangé ; les huit grands optimums exacts ne sont pas annoncés résolus.

## Rejeu et preuves

```powershell
python tools/test/development.py --scope editor-crowd-diverse --build build/Windows/editor --configuration Release --jobs 2
python tools/test/development.py --scope editor-intents --build build/Windows/editor --configuration Release --jobs 2
```

[Résumé](summary.json), [comparaisons](comparison.json),
[manifeste SHA-256/CRC64](manifest.json). Les archives conservent scènes, rapports,
sorties de processus, sources et recettes ; chaque membre est relu et vérifié.
Les recettes WSL utilisent les arbres `/home/riege` et les références épinglées
dans les identités ; rapports vivants sous `/tmp`, copie une fois complets.
Outputs Windows retenus : Recast, catalogue24, nouvelles cibles et replays
synchrones/asynchrones ; autres contrats Studio par JUnit et journaux de commande.

![Passage : traces mesurées](doorway64.png)
![Îlot : traces mesurées](island64.png)

Axes identiques par comparaison. Traits : trajectoires ; disques : corps finaux ;
tirets : régions demandées. Turquoise : arrivé, rouge : échec, ambre : non terminé.
Les durées des images sont simulées, sans mesure de performance comparative.
