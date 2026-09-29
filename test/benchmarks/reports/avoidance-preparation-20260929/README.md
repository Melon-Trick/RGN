# Préparation native des intentions - 29 septembre 2026

Tranche PLAN-001 / ARCH-001, intégrée en ABI 1.119, 549 fonctions C raccordées
à Java. Windows ARM64 Release : les 27 tests fonctionnels de la campagne passent,
dont patrouilles, vol, foule et anciens replays. Le garde des exports refuse les
six nouvelles entrées absentes du manifeste ; après mise à jour, le checkpoint
12/12 et Java `check` / `nativeTest` passent en 38,33 s. Le build minimal passe
7/7 en 61,76 s, compilation incluse. Les 18 unités C++ modifiées passent clang-tidy
(17 dans le scan final, puis le test C après restauration de ses définitions opaques).
Les échecs initiaux de lint et de compilation du test restent dans l'archive.

Trois benchmarks historiques sont comparés avec huit alternances et contrôles.
`path-following` et `trajectory` passent. `avoidance` est refusé : médiane
80,30 ms contre 62,70 ms, plafond inchangé 68,97 ms. Le contrôle référence passe.
La boucle de certification quadratique sans participants physiques, déjà présente
dans le code commité, doit être corrigée séparément. Aucune réussite temporelle
globale n'est annoncée par ce lot.

`validation.tar.xz` conserve les campagnes, logs et politiques ; le manifeste
permet de vérifier leurs octets. Les sondes isolées ci-dessous précèdent le
checkpoint intégré ; leurs propres hashes restent distincts.

## Contrat

La capture possède les snapshots natifs et tous les propriétaires retenus.
Le worker emprunte le travail; il ne publie aucun mouvement et ne devient jamais
le dernier propriétaire d'un objet hôte. Toute fermeture attend la fin ou le
retrait d'un emprunt planifié. Les oracles doivent annoncer la capacité de
lecture concurrente sur leur graphe complet; cette capacité ne certifie pas
la destruction d'un deleter hôte. Les pins sont libérés sur le thread
propriétaire, y compris après annulation, obsolescence et exception.

`retainPreparedIntents` publie un candidat sans mouvement. Le contrôle du job
s'applique jusqu'à ce retour réussi; l'annuler ensuite ne rétracte pas
le candidat. Les pas ultérieurs utilisent leur contrôle courant.
`admitPreparedIntents` certifie un suffixe exact et un pas collectif; il conserve
les contrôles du job et du pas jusqu'à la publication physique atomique.
La priorité réactive livrée est inchangée: la préparation
spéculative est consommée au déclencheur de reprise existant seulement.

## Sondes retenues

- `tests.log`: contrats natifs historiques, 60 polls non bloquants pendant un
  oracle volontairement suspendu; équivalence exacte position/vitesse/accélération/support;
  suffixe exact, refus stale, affinité et annulation avant publication;
  pins propriétaires sous succès/annulation/stale/exception;
  quotas locaux et partagés exacts puis refus avec un octet de moins.
- `scene-tests.log`: six allocations scalar new refusées successivement,
  dernière allocation de façade incluse, sans fuite de ledger ni mouvement.
  Deux acteurs Ground puis Volume: exécution non primée, primée headless et
  primée via SceneJob ont les mêmes états complets jusqu'au repos
  (3,38333 s simulées). Soumissions 0,1852 / 0,2007 ms; 2 / 30 polls hôte.
  Annulation puis revision modifiée: résultat en 17,8878 ms, aucune publication
  de mouvement et diagnostic interrompu.

La sonde d'allocation publique a d'abord refusé une fixture `setPath` sans
plan certifié requis. La fixture corrigée utilise un oracle explicite et
`MotionPlan::buildConstrained`; aucun contrat produit ni seuil n'a été assoupli.

## Rejeu permanent et limites

Nouveaux tests: `beyond-the-stars.intent-preparation` et
`beyond-the-stars.editor-intent-job`; `physical-intents` conserve toutes ses
assertions avec une fixture partagée. `prepared-avoidance-api` et la suite Java
exercent aussi les emprunts, sources fermées, propriétaire, annulation, admission
exacte et refus des callbacks non concurrents. Java refuse un propriétaire virtuel
avant l'appel natif mais accepte un worker virtuel explicitement autorisé.

SceneJob réutilise son worker existant pour la préparation initiale d'un Runner
privé. Il n'exécute pas deux fois les actions, les événements ou les
réservations. `cancelPreparation` ne promet pas d'interrompre import/rebuild:
le destructeur conserve leur jointure existante et signale l'annulation du calcul
optionnel. Un oracle hôte bloquant borne encore la latence d'annulation.
Aucune garantie universelle de latence froide ni préparation continue automatique
pendant simulation n'est annoncée par cette tranche.
