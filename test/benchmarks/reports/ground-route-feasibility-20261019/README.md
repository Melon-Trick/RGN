# Détours Ground : preuve physique conditionnelle et limites historiques

Diagnostic du 19 octobre 2026 sur `71f7908d`, Linux x86_64 GCC 13 Release.
**Aucun comportement de production modifié ou intégré.** Les neuf refus locaux
restent ouverts. Ce lot précise la suite du
[contre-exemple collectif retiré](../ground-owned-recovery-20261019/README.md).

## Résultat et portée

Le service natif de guidance stationnaire sait déjà construire un graphe de
visibilité, ajouter des propositions de passages et utiliser le routeur
incrémental partagé. Son adaptateur possédé, le fitting, le contrôleur et
l'évitement physique existants permettent de terminer les six agents restants
de la capture candidate : **58 → 64 fins**, en 507 pas supplémentaires après
deux pas d'arrêt certifiés. Le même essai est reproduit après découverte des
commandes de compilation et de lien dans le build configuré.

![Trajectoires physiques et corps fixes](conditional-repair.png)

Gris : corps déjà garés ; couleurs : trajectoires natives exécutées ; étoiles
et cercles : cibles et tolérances fines originales. Les deux panneaux utilisent
des axes métriques avec un rapport d'aspect égal ; celui de droite agrandit la
poche de départ de l'agent 56. Le jeu minimal audité est de **0,105 mm**.

Cette capture provient de la variante **rejetée**, après sa divergence : ce
succès ne réhabilite pas cette variante. Le client reconstruit un monde à partir
de l'observation et effectue une nouvelle préparation explicite. Il ne reprend
ni le propriétaire, ni les quotas déjà consommés, ni les curseurs et moniteurs
complets de la session Studio. Il ne qualifie aucune relance en production,
aucune échéance initiale, ni les permissions de remplacement dans Studio.

## Rejeu des captures de production

Les captures finales historiques sans finalisation sont reprises avec le même
client, les mêmes limites configurées et les corps garés conservés.

| Capture | Préparation et exécution conditionnelles | Résultat conservé |
| --- | --- | --- |
| Candidate retirée, mélange | Six routes et six suivis isolés réussis, puis groupe complet | 58 → 64 fins, audit physique complet vert |
| Production, aller | 17 routes préparées, puis acteur 59 au quota de 100 000 contrôles | Refus atomique avant toute reprise du groupe |
| Production, retour | Cinq routes préparées, puis acteur 38 au même quota | Refus atomique avant toute reprise du groupe |
| Production, mélange | 18 contrôleurs préparés, puis 3 600 pas du groupe | 46 → 59 fins ; cinq agents restent en attente ; audit physique complet vert |

Les contrôles de préparation sont cumulatifs entre propositions et fitting
pour chaque route, sous le plafond configuré. Les préparations d'une cohorte
partagent un ledger de **2 Mio** et un unique snapshot des corps fixes.
Ce sont les valeurs de ces fixtures, pas de nouveaux défauts. Le ledger de
diagnostic est neuf : aucune conservation de quota d'une ancienne session
n'est revendiquée. La mémoire des traces JSON, du client, du monde reconstruit
et les allocations exclues des contrats ne sont pas une borne de RSS.

Le premier essai sur les captures de production exigeait aussi un suivi isolé
complet avant l'essai collectif. Il s'arrêtait sur un refus de commande, malgré
une route géométrique trouvée et un plan courbe certifié. Le client final garde
ce diagnostic, puis mesure la composition différente avec l'évitement local :
**seule l'admission native du groupe complet publie un pas**, avec ses contrôles
inchangés. Cette différence ne transforme pas un refus isolé en succès isolé.

Sur le mélange historique, les cinq agents encore en attente sont 3, 14, 22,
51 et 59. Une réparation spatiale unique ne suffit donc pas à qualifier la
progression collective lorsque d'autres agents deviennent stationnaires.
Ces résultats ne démontrent pas que toute attente restante a cette seule cause.

## Cinq catégories de preuves

1. **Identité du noyau.** L'archive native est identique à la référence restaurée :
   SHA-256 `12d116a28182bfc54d23a65fa21269c51b078205abcb40606a290762d39e8dc4`.
   Avant chaque lien du client, le lien témoin du rapporteur original reproduit
   exactement son ELF :
   `5c40be1a9f4d5495e85be49a9ad409144ff31560b7ac2811596c3862fa522550`.
   Aucun objet natif de remplacement ni nouvel algorithme de recherche.
2. **Six routes et six suivis isolés.** Cibles fines, arrêt exact, corps fixes
   balayés, vitesse, accélération et jerk audités. Deux plans courbes certifiés,
   quatre fallbacks discrets avec contrôles par pas ; distinction conservée.
   Le stop à vitesse nulle traite aussi l'accélération entrante : chaque commande
   est certifiée, sans effacer arbitrairement la cinématique observée.
3. **Composition physique complète.** Deux pas d'arrêt préparés et admis par le
   port natif, puis évitement ordinaire avec intentions d'arrêt. Les 509
   observations simultanées passent l'audit de toutes les paires et des mises à
   jour float. Les 58 corps fixes ne bougent pas ; les 64 cibles fines sont
   satisfaites au repos exact. Répétition identique à 507 pas de reprise.
4. **Contre-exemples historiques.** Aller et retour refusent sans publication
   partielle au plafond original. Le mélange conserve ses 46 corps fixes et
   termine 13 agents supplémentaires, mais reste incomplet. Ses 3 602 observations
   passent l'audit ; jeu minimal 0,008 mm. Le premier stop réactif libre est
   également conservé : il ne respectait pas l'hypothèse supplémentaire d'ancres
   inchangées du client ; il a été remplacé par la préparation/admission native,
   sans prétendre qu'un certificat physique natif avait échoué.
5. **Architecture, limites et reproductibilité.** Le client compose
   `proposeOwnedStationaryGroundPath`, `StationaryGuidanceSupport`,
   `MotionPlan::buildConstrained`, le contrôleur d'arrivée commun et
   `LocalAvoidanceSystem`. Aucune recherche copiée dans Studio. Sources,
   configurations, commandes, refus et audits sont archivés et vérifiés par
   membre. Image inspectée. Aucune nouvelle qualification Windows, C/Java, GUI,
   campagne globale ou performance ; les sources de production sont inchangées.

L'audit indépendant utilise les centres physiques additionnés en float, puis
des projections en `long double` de toutes les paires de sphères entre deux
observations. Il vérifie aussi les identités float position/vitesse/accélération
et les limites configurées, sans ajouter de tolérance. Les certificats natifs
de terrain restent utilisés, sans réimplémentation indépendante du terrain.
Ces scènes ont des corps sphériques et un mouvement planaire ; aucun gabarit
mixte ou monde hôte externe n'est qualifié.

## Prochaine action

Réutiliser le service de visibilité natif existant. Mesurer et réduire ses
contrôles géométriques, puis contractualiser la réparation face à une nouvelle
occupation fixe : propriété du support, invalidation, publication atomique,
permissions et quotas cumulatifs. La tentative de guidance reste unique par
propriétaire : pas de relance aveugle ni de ledger implicitement renouvelé.
La capture de six agents établit une possibilité physique locale ; elle ne
justifie pas d'intégrer une stratégie qui échoue sur les captures de production.

La validation paresseuse des arêtes est une piste documentée dans
[LazySP](https://www.ri.cmu.edu/pub_files/2016/3/paper-lazysp.pdf) et
[LazyPRM des auteurs](https://kavrakilab.rice.edu/publications/bohlin-kavraki2000path-planning-using.html).
Elle vise à éviter des tests d'arêtes inutiles ; elle n'est ni implémentée ni
qualifiée par ce lot. Étudier d'abord les primitives partagées existantes,
leurs budgets et le coût des réparations, sans recopier un moteur de recherche.

## Vérifier et rejouer

```powershell
python test/benchmarks/reports/ground-route-feasibility-20261019/verify.py
```

`evidence.tar.gz` conserve les sources du client sous `sources/` et les entrées
et observations sous les dossiers nommés ci-dessus. Extraire dans
`build/ground-route-repair-20261019`, en plaçant les sources à sa racine. Avec
un build Linux headless déjà configuré et construit à `71f7908d` :

```sh
python3 build/ground-route-repair-20261019/build_probe.py joint
python3 build/ground-route-repair-20261019/run_joint.py \
  build/ground-route-repair-20261019/joint-final replay
python3 build/ground-route-repair-20261019/audit_joint.py replay
```

Le script de lien exige Ninja et `compile_commands.json`, conserve les
identités et vérifie le rapporteur témoin avant le client. Les sorties en cours
restent dans `/tmp` Linux, puis sont copiées après terminaison. Les commandes
originales absolues et leurs codes de retour sont conservés. Les refus
historiques ont un code non nul ; `physics_passed` n'implique pas `all_terminal`.
