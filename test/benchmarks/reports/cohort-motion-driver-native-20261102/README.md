# Driver collectif natif Lab

Qualification du 2 novembre 2026, parent de sources `4e501a707`.
ARCH-001/KIN-001 restent ouverts. Le commit documentaire RFUI intermédiaire
ne change aucun input compilé. Aucun mode SDK, transport ou algorithme ajouté.

## Propriétaire et frontière

`test/lab/src/physics/motion_cohort_driver_rollout.h` possède désormais
`PhysicsCohortMotionDriverRollout<N, Branch>`, derrière le contrat Motion
`IMotionDriverRollout` et le concept statique `CohortDriverBranch`. La source est
une vue synchrone des seuls faits mouvement/gravité/intervalle ; aucune intention
Service, fixture, observation mutable externe ou autorisation de publication
n'est retenue. Branche, source, carte et autres contrôles doivent rester stables
pendant le fit ; aucun replay/application concurrent ou réentrant n'est permis.

Motion garde recherche, objectif, limites et travail ; la branche native garde
solveur/payload, quotas et refus. Le driver calcule sans modifier la scène source.
Les réponses de tous les membres sont réadmises ensemble après le fit ; l'hôte
garde permission, application unique et acquittement. La composition collective
préparation/réponse/admission reste dans le consommateur privé et doit encore
être extraite avant qualification des capacités/parités publiques.

L'ancien `test/lab/tests/support/shared_scene/driver.h` est supprimé, son seul
include actif remplacé. Découverte dans CMake, CI, scripts, modules et Lab ; la
carte courante des frameworks est corrigée. Les rapports historiques restent
intacts. `capture.h` expose sa branche native sans ajouter de champ ; l'historique
attendu reste dans la fixture. Aucun déplacement global de `support/` n'est déduit.

## Validation ciblée

Cinq seuls CTests `rgn.lab-shared-scene-{0..4}` avant/après, sous Windows et Linux,
via `tools/test/development.py --scope lab-shared-scene` avec les cinq chemins
explicites du plan. Arbres configurés réutilisés, un seul job ; chaque build
candidat recompile réellement `shared_scene_tests.cpp`, puis lie l'exécutable.
Les snapshots/hashes des quatre inputs compilés concordent entre OS et revues.

Les **10 890 anciennes lignes de sortie sont exactement conservées par OS**,
sans normalisation CPU ni autre exception ; trente nouvelles lignes s'ajoutent.
Les trente parcours Ground arrivent au repos (soixante corps), comme les trente
Volume ; maxima de travail effectivement observés 1 276 et963 respectivement.
Les anciennes captures gardent 6 912 octets de métadonnées. Aucun budget/défaut
relevé. Aucun test Engine, Java, Studio ou corpus externe supplémentaire lancé.
Les161 artefacts des campagnes précédentes ne sont pas régénérés ici.

Trente nouveaux essais à un acteur par OS, cinq catégories et six variantes
0/4/8/12/16/20 :

| Catégorie | Vérifications | Travail modèle/parent |
| --- | --- | --- |
| Application | horizon/immédiat identiques, une intégration et une application exacte | 1/7 |
| Requête décodée | champ de contrôle inutilisé différent, même requête binaire, résultat réutilisé | 1/5 |
| Entrée invalide | source, gravité, horizon, compteur saturé et absence de frame refusés avant intégration | 0/3 |
| A/B/A | trois intégrations, retour exact à A, pas de cache historique | 3/9 |
| Quota | second essai débité puis refusé ; ancienne clé/frame inutilisables après échec | 2/6 |

Toutes les ressources admises sont libérées ; le travail n'est jamais remboursé.
Les trente contrats de branche native et les consommateurs historiques à trois
acteurs restent identiques. Ces matrices finies ne prouvent pas une composition
générale ni des propriétés physiques extérieures aux observations testées.

Les quatre unités passent huit revues strictes/cognitives ; formats contrôlés
contre les hashes compilés. La première revue du nouveau header utilisait la
recette `jolt_branch.cpp`, sans les includes internes Motion : échec conservé,
puis revue propre avec la vraie recette du consommateur `shared_scene_tests.cpp`.
La première assertion du vérificateur confondait l'ancien plafond2305 avec le
maximum Volume observé963 ; diagnostic conservé et assertion corrigée, sans
changer source, test ou seuil. La première image aux libellés trop longs est
archivée ; la table finale est inspectée.

## Complexité, mesure et limites

Le cache exact d'une requête consécutive existait déjà : il est déplacé avec son
contrat, pas présenté comme une nouvelle optimisation. Pour Q appels, U requêtes
consécutives distinctes et B corps, O(Q×3) de validation/clé, U restaurations et
Updates physiques ; frame O(B×3), clé O(3). Coûts solveur, callbacks, verrouillage,
allocation et libération distincts, explicités à l'implémentation. Aucun gain CPU
ou RSS annoncé. Le compteur saturé refuse au lieu de reboucler ; une branche
échouée ne rend plus une ancienne frame comme résultat courant.

![Travail mesuré](capture.png)

Chaque ligne montre les compteurs identiques des six variantes sur les deux OS.
Modèle = tentatives d'intégration ; parent = tous les crédits physiques cumulés ;
intégrations = évaluations réussies ; réutilisations = requêtes évitant un nouvel
Update. La catégorie quota garde donc deux tentatives pour une seule réussite.

## Preuves et rétention

`evidence.tar.xz` conserve commandes, sources avant/après, stdout complets compactés,
rapports du runner, revues y compris échecs initiaux, métriques et scripts de
collecte/rendu. `archive.json` authentifie chaque fichier logique, avec déduplication
des octets identiques. `storage.json` indique le volume et la suppression vérifiée
du seul scratch du lot (budget32 MiB) ; arbres CMake et références conservés.
Les familles de rapports physiques communes non produites par ce lot sont intactes.

Rejeu indépendant des preuves, sans rebuild :

```powershell
python -X utf8 test/benchmarks/reports/cohort-motion-driver-native-20261102/verify.py
```

Le vérificateur compare chaque ancien stdout, les trente nouveaux compteurs,
les cinq sélections de tests et la provenance des builds/revues/formats. Un
passage ciblé ne qualifie ni tout le moteur ni la fin d'ARCH-001/PLAN-001.
