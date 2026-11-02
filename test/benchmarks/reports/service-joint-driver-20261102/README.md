# Driver natif sur la scène physique commune

Base `5b047b303`. Les six anciens refus numériques Ground sont corrigés dans
le **producteur privé de la fixture**, en composant le fitter Motion existant
avec un rollout du solveur fermé. Aucun algorithme de recherche n’est copié,
aucun fichier de production ou port public n’est modifié. Les offres refusées
initialement et le prototype arrêté au quota restent archivés.

## Résultat borné

Les cinq seuls CTests `lab-shared-scene` passent sur Windows MinGW et WSL Ubuntu.
Par OS, les **30/30 parcours Ground arrivent au repos**, soit 60 corps, contre
24/30 et46 corps à la référence. Un, deux ou trois agents Service partagent
toujours les trois corps du même solveur. Cinq catégories/six variantes gardent
les échelles, formes, rotations et ordres originaux : individuel, dense,
permission retirée, source invalidée, direction inverse. Les douze refus
intermédiaires puis continuations hôte restent explicites, sans renouvellement
de crédits, arrêt instantané, publication partielle ou fallback implicite.

![Résultats Ground Windows](ground.png)

Les colonnes donnent les arrivées/essais, corps arrivés, vrais Updates vivants
et maximum de crédits cumulés par parcours. La consommation maximale est
**1 276 sur les 2 305 crédits conservés**, sous les256 tentatives inchangées.
Par OS : 1 626 Updates réels, 2 724 prévisions communes, 3 356 reçus corporels,
98 observations de paires en contact (non uniques). Chaque publication a une
seule application puis un acquittement observé ; chaque arrivée exige repos
linéaire/angular, accélération observée nulle et destination résolue dans la
tolérance effective publique. Aucune augmentation de vitesse, tolérance,
plafond mémoire/travail ou assouplissement du garde natif.

Les7 352 anciennes lignes de scènes et parcours Volume sont exactes. Les24
anciens parcours Ground réussis gardent aussi leurs résumés/traces ; les six
anciens préfixes refusés sont conservés. Les7 997 lignes de trajectoire du
premier fitter sont identiques jusqu’à son arrêt au quota. Les sources finales
correspondent aux reconstructions, dix revues stricte/cognitive qualifiées et
cinq contrôles de format. La première revue a trouvé trois includes directs
manquants, corrigés sans nouvelle campagne générale.

## Propriétaires et calculs

`JourneyAttempt` reçoit les intentions et profils effectifs. Une offre déjà
admissible garde son unique prédiction initiale ; sinon le même driver natif
ajuste ses commandes à la réponse réellement intégrée. `JointSceneDriverRollout`
implémente `IMotionDriverRollout` : seul le contrôle du membre ajusté varie,
mais chaque évaluation réintègre tous les corps et contacts depuis la même
source. Les autres contrôles sont fixés pour ce fit, pas les corps physiques.
Une passe d’ajustements ne prouve pas la faisabilité universelle d’un groupe :
l’admission native recontrôle toutes les réponses après tous les fits.

`CapturedScene::evaluate` partage le worker et les octets déjà admis. Les corps
sont créés une fois ; chaque calcul restaure le solveur et ses sidecars complets.
Les dernières commandes évaluées avec succès sont l’unique payload applicable.
Une session échouée est fermée/poisonnée ; une ancienne réponse en cache ne peut
la réouvrir. Source/permission restent revalidées avant publication et application.
L’ancien `predict` unique et le replay historique restent utilisés et protégés.

La composition de fixture choisit explicitement horizon=`interval`=1/32s,
une étape prédictive et une sweep. Ce rollout refuse les autres horizons au lieu
de les approximer. Ces choix appartiennent à `JourneyNavigation.driver`, pas
à un override caché dans un consommateur ou à des défauts SDK modifiés.

Pour cette source fermée, horizon et immédiat demandent le même calcul. Les
commandes successives qui décodent vers les mêmes trois composantes binary32
réutilisent aussi le dernier résultat réussi ; la clé distingue les zéros signés.
Le cache reste local à un fit, sans allocation ni état persistant. Par OS,34 fits
sur26 frames comptent **934 réutilisations consécutives** ; les intégrations
réellement demandées seules débitent leur travail, sans remboursement. La
complexité et les coûts exclus sont détaillés au code : O(Q·D) validation/clé
pour Q appels/D=3 axes, U restaurations/intégrations pour U requêtes distinctes
successives, stockage O(D) de clé plus la frame O(B·D). Les coûts Jolt, source,
callbacks et allocations restent séparés. Aucun gain CPU n’est revendiqué.

## Cinq contrats de rejeu complémentaires

Trente essais par OS vérifient, six variantes dans chaque catégorie :

1. A/B/A retrouve exactement toutes les observations/contact pairs ; seule la
   dernière commande retenue est appliquée une fois.
2. Une prévision unique ne devient pas silencieusement une session de fitting.
3. Le quota de quatre crédits refuse et ferme la session, sans remboursement.
4. La permission refusée après les calculs conserve le refus typé et zéro Update.
5. La source invalidée après les calculs garde `staleSource` et zéro Update.

Les trois derniers scénarios d’application interdisent un nouveau calcul après
la tentative consommée. Libérer le worker/payload ne rembourse aucun crédit.
Les scènes vivantes restent intactes pendant tous les calculs isolés.

## Limites et suite

Cette qualification concerne les mêmes scènes privées Volume/Ground, avec corps
droits et translation centre/ancre explicite, pas Ground arbitraire, CBS ou toutes
les physiques. Le temps reste déclaré par l’hôte. Le domaine provider, les
certificats natifs, le solveur et l’application gardent leurs garanties distinctes.
Engine/C/Java/Studio publics, formations/actions et replan restent à qualifier.

La suite architecturale est de partager ce propriétaire de rejeu fermé avec le
producteur physique individuel existant avant un raccord public, sans nouveau
moteur ni nouvel algorithme. ARCH-001/KIN-001/PLAN-001 restent ouverts ; compteur
global128/222 et onze tickets inchangés. Aucune qualification générale déduite.

## Reproduction et stockage

`python -X utf8 test/benchmarks/reports/service-joint-driver-20261102/verify.py`
contrôle l’archive, les entrées compilées, sorties, issues, comparaisons, revues,
métriques et retrait du scratch sans build. Les scripts retenus utilisent seulement
`tools/test/development.py --scope lab-shared-scene` et les cinq chemins explicites,
avec les arbres configurés existants. Aucun SDK ou binaire copié. Le scratch
budgété à16Mio est retiré après vérification exacte de tous ses fichiers.
L’absence finale de `/tmp` ne prouve pas sa rétention historique complète.
`archive.json` donne les membres canoniques dédupliqués ; voir `storage.json`.
