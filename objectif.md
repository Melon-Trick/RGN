# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U04/U07 gardent
configurations publiques commune/par profil et ressources bornées. U20 garde les
mouvements et requêtes physiques chez l'hôte. La composition mixte et la parité
complète restent dans T172 ; le backlog demeure 17/22, cinq obligations ouvertes.

Les contrats et preuves actuels sont dans [le profil natif](docs/kernel.md#native-profile-following-chain),
[la requête](docs/kernel.md#native-agent-request), [le contexte possédé](docs/kernel.md#native-navigation-context),
[l'assemblage commun C/Java](docs/build.md#common-profile-assembly) et
[la qualification du contexte orienté C++](docs/build.md#oriented-native-context),
avec [son audit sourcé](docs/architecture.md#oriented-native-context).
Ce dernier utilise ArcSource : ni Recast/SVO générés ni leur raccord C/Java
ne sont démontrés par ce témoin natif. Ne pas réduire le produit à ces tests.

### Action courante — P36f1b — services de monde orienté de la requête C/Java

#### Problème et ordre de travail

Les contrats MovementWorld.samplePose/SteeringFollowingWorld fonctionnent dans
le contexte C++ existant. Le transport de requête ne configure pourtant que
validate/gravité/révision dans HostWorld et refuse usingProfile dès que le profil
possède orientationFrame. Le raccord doit exposer ces services natifs prouvés,
sans nouveau calcul de pose/suivi et sans mettre les callbacks dans les profils.
Ce monde sert aussi la future composition mixte ; il ne remplace pas le contrat
manquant de préparation des sources et d'application du catalogue.

La composition mixte native reste ensuite à faire : ground/volume se remplacent,
source avancée/catalogue résolu est refusé, le mixed du binding prépare lui-même
ses enfants puis retire la sélection de sa configuration. Conserver ce refus
jusqu'à un vrai contrat natif de préparation des sources pour corps/requête et
modèles sélectionnés. Aucun factory/provider nouveau n'est décidé ici, et la
procédure spécialisée du binding n'est pas la cible du grand DSL.

#### Décision documentée avant code

1. Réutiliser AgentData, AgentPlanRequest et HostWorld, leurs mondes current et
   planning partagés. Ajouter un agrégat C de binding de monde contenant l'entrée
   RgnAgentWorldInput existante, un éventuel RgnOrientedFollowingHost et un éventuel
   RgnSnapshotPoseHost. Ces deux derniers sont exclusifs pour éviter deux services
   de pose concurrents dans le même setup. Un rôle fermé current/planning choisit
   le setter natif ; pas un endpoint par champ ou par domaine.
2. Garder les layouts ABI 7 existants : nouveau DTO/symbole additif, probes/FFM
   régénérés sur les deux OS. Les entrées C In/Planning encore consommées passent
   par le même décodeur avec services absents. Après migration Java, retirer leurs
   entrées FFM sans appelant, pas les exports C vivants. Aucune compatibilité avec
   un ancien binaire ABI 7 dépourvu du nouveau symbole n'est supposée.
3. Valider le descripteur complet avant publication : rôle connu, entrée de monde
   valide, callbacks de suivi complets et frame valide si présents, sampler de
   snapshot non nul si fourni. Construire/configurer le prochain HostWorld puis
   publier et retirer l'ancien sous le garde existant. Échec garde l'ancien monde.
   Les descripteurs sont copiés, les callbacks/user restent empruntés jusqu'à la
   fin des dépendants. Le setter n'appelle aucun de ces services ni action physique.
4. usingProfile copie aussi le frame metadata déjà porté par le handle C, y compris
   sa remise à zéro ; le profil peut être fermé ensuite. Retirer le refus global
   orienté. Vérifier lors de open/openSession, après composition de tous les setters :
   profil orienté exige un live doté de suivi/pose, et son frame doit correspondre
   (absent = unsupported ; différent = stale). La session exige aussi un sampler
   de pose planning. Contrôles avant callbacks de source/physique de la requête.
   L'ordre des setters reste libre. Des services supplémentaires d'un monde ne
   sélectionnent aucun comportement absent du profil et restent autorisés.
5. Pour le snapshot, réutiliser le contrat RgnSnapshotPoseHost existant : sa
   cohérence relève de la révision du monde de planning et du modèle interrogé,
   sans lui inventer une frame d'observation live. HostWorld peut exposer un
   prédicat de capacité de pose fixe, sans appeler le sampler ou garder un second
   état parallèle. Le suivi et les observations restent sur current uniquement.
6. Java World reçoit des options typées pour OrientedFollowing.Binding et
   OrientedFollowing.PoseSampler, exclusives. Le constructeur existant à trois
   champs exprime leur absence structurelle. La même méthode de binding C sert
   in/planning, sans resolver ni algorithme Java. Réutiliser OrientedFollowingWire,
   HostCallbacks et les arènes staged/current/planning ; aucun historique/owner
   supplémentaire. Une publication refusée ferme seulement le staging et conserve
   les callbacks précédents ; un plan dépendant empêche mutation/fermeture comme avant.
7. Les records logiques et descripteurs de setup passent par le Payload de requête,
   y compris le descripteur de suivi. Adapter si nécessaire le writer interne de
   Binding pour accepter un SegmentAllocator : Arena reste un appelant valide.
   Les buffers de callbacks gardent le cap explicite de Binding ; les métadonnées
   fixes JDK/stubs et contrôles natifs sont distincts. Ne pas perdre la limite
   agrégée en allouant directement dans l'arène. Zéro et insuffisance refusent,
   aucun cap ni travail n'est augmenté implicitement.

Nombre de rôles/descripteurs fixe : O(1) adaptation et état supplémentaire, au
plus ancien/nouveau monde pendant publication. Payloads/contrôles fixes, PMR,
allocations standard/VM et travail hôte restent distincts. Aucun gain CPU/RSS
n'est annoncé. Reprendre les calculs exacts de wire du layout généré plutôt que
hardcoder une taille supposée. Les crédits de callbacks restent cumulatifs.

Alternatives rejetées : élargir WorldInput sans version, copier les callbacks
vers le profil, garder un monde global pour les agents, fusionner planning/live,
ou implémenter l'orientation en Java. Le pipeline natif existant rend ces copies
inutiles. Une nouvelle API publique n'est pas un besoin de validation utilisateur :
les décisions techniques sont déléguées dans le produit approuvé.

Sources primaires indépendantes consultées le 10 novembre 2026 :
- [OMPL API overview](https://ompl.kavrakilab.org/api_overview.html) : setup partagé,
  validité propre à l'hôte et distinction des ressources de query. Ne prescrit pas
  nos callbacks FFM ni notre confinement de thread.
- [MoveIt PlanningScene](https://moveit.picknik.ai/main/api/html/classplanning__scene_1_1PlanningScene.html) :
  modèle partagé, géométrie et état de scène distincts ; motive les rôles de monde,
  pas une actualisation automatique du snapshot lors d'une observation live.
- [JDK 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html) :
  fermeture et confinement des segments/stubs. Un owner natif ne protège pas une
  arène close ; l'arène doit rester retenue par le même propriétaire Java existant.
- [Detour dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) : partage du
  navmesh et query bornée ; référence de séparation, pas preuve de pose ou admission.

#### Prochaine action concrète

Relire intégralement HostWorld, AgentData, les ouvertures orientées de profil,
OrientedFollowingWire et les owners de requête Java. Vérifier le protocole ci-dessus
contre les consommateurs, puis implémenter C et tests avant façade Java. Définir
avant tests cinq catégories dans tools/test/DEVELOPMENT.md :
- valeurs/capacités/frames, refus avant callbacks et indépendance de l'ordre ;
- propriété des callbacks/descripteurs, replacement/close/reentry/thread/GC ;
- limites wire exactes/insuffisantes et erreurs hôtes sans retry ;
- parcours générés Ground/Volume statiques/réparables, pose de planning distincte,
  suivi/facing réels et validation du corps ; aucune simple réussite d'ouverture ;
- révisions/autorité : frames périmées, admission explicite, UNKNOWN et arrêt,
  mutation/fermeture refusées sans retraite prématurée des callbacks.

Réutiliser les fixtures orientées physiques et géométries existantes ; pas de
nouveau simulateur. Tests ciblés du composant et seules régressions directes,
Windows/Linux. Pas de Studio/Paper global ni package/SDK/cache par essai. Formatter
C++ --write puis --check ; nommage via bases existantes et non-parsés explicites.
Java lisible, noms qualifiés seulement dans imports. Commenter toute optimisation
avec tailles, temps/mémoire, hypothèses/exclusions et preuve mesurée si gain annoncé.

#### Base qualifiée pour le raccord Java

Le transport C est qualifié dans son périmètre sur les deux OS ;
[contrat, preuves et limites](docs/build.md#oriented-context-world-transport).
La jonction canonique protégée et le guide orientable sont exercés séparément.
Le nouveau DTO/symbole, sa whitelist/probe FFM et la façade Java restent à raccorder
selon les décisions ci-dessus. Ne pas compter les JVM de régression existantes
comme une preuve de ces options Java absentes.

#### Frontières conservées

DSL d'abord C++ ; mouvements déclarés par l'hôte ; une seule autorité. Une fermeture
ou annulation n'est pas un arrêt appliqué. UNKNOWN ne resoumet aucun effet.
Planning/current et grants restent distincts. afterStop exige preuve scellée,
nouvelle demande et admission ; remesh sans mapping impose restart. Le raccord
n'invente ni RETARGET supporté par ExecutionDriver, ni composition mixte avec
catalogue déjà fonctionnelle, ni modèles hôtes absents. Préserver steering
utilisateur, Foxglove, licences, FlameGraph et tous inputs utiles.

### Critères de fin et cycle

Conserver tout T172 : corps/mouvements/domaines, recherche/réparation, smoothing,
steering/gardes, évitement/reprise, quotas et agent/monde/but ; grands chaînages
possédés natifs puis parité Java et réalisations physiques. Aucune unité de
transport ou de tests ne qualifie tout le produit ni un service absent.
À chaque unité achevée, archiver contexte/décisions/sources/preuves dans docs/,
commiter/pousser conventionnellement puis remplacer entièrement la tâche courante.
Pas de journal de tâches closes ici. L'objectif global reste actif tant que ses
exigences complètes ne sont pas démontrées.
