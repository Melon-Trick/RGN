# Développer le SDK C++ et Java

Commencer par le contrat de la fonctionnalité et son propriétaire, puis composer
les validations correspondantes. La [passation](HANDOFF.md) décrit les limites
actuelles ; la [carte des frameworks](frameworks.md) sert à trouver un service
existant. Ce guide ne déclare pas le projet entièrement simplifié.

Le [graphe de build commun](gradle_build.md) expose trois modules Gradle avec
CMake comme propriétaire natif ; les dossiers actuels restent mappés sans
déplacement physique. Les commandes ciblées et les frontières de clean y sont précisées.

## Pipeline globale de navigation multi-agent

Le [mandat de composition](../CODE_REVIEW.md#composition-par-cinq-contrats) définit
les cinq rôles obligatoires et leurs invariants. Ils sont réalisés par les
propriétaires existants ; aucun nouveau type public ou Engine parallèle n'est
imposé. L'orchestration multi-agent compose les services individuels et sélectionne
une stratégie de coordination, dont CBS. L'application reste au-dessus.

```mermaid
flowchart TD
    H[Application C++ / Java / Studio] --> I[Intent : objectif, contraintes et permissions]
    I --> S[Capture cohérente et contexte de tentative]
    S --> D[Provider : Ground / Volume / Surface selon capacités]
    D --> C[Candidate Preparation : routes et mouvements privés]
    C --> P[Coordination et certificats : CBS, priorité, formation]
    P --> A[Admission : revalidation et publication interne atomique]
    A --> E[Execution Authority : un propriétaire actif par corps]
    E --> O[Observe : état réel et acquittement hôte]
    O -->|Continue si valide| E
    O -->|Replan nécessaire et autorisé, crédits cumulés| S
    O -->|Stop sous contrat physique| F[Arrêt ou refus explicite]
```

Les flèches décrivent l'ordre des opérations ; les dépendances de code vont des
orchestrateurs vers les contrats. Les providers gardent leurs capacités propres ;
les services individuels restent utilisables seuls. C et Java transportent les
mêmes opérations natives ; Studio les compose et présente leurs résultats.

| Rôle | Où commencer dans l'existant |
| --- | --- |
| `Intent` | Requêtes et observations de `NavigationEngine`, configurations/grants de cohorte. |
| `Candidate` | `MotionPlan`, prévisions et préparations possédées ; catalogue privé Engine. |
| `Certificate` | Contraintes géométriques et certifications de réservations, avec des portées distinctes. |
| `Admission` | Transactions natives de publication, revalidation des sources et adaptateurs hôtes. |
| `ExecutionAuthority` | Contrôleur actif Engine ou continuation réservée, avec transfert explicite et publication physique hôte. |

Pour un appel concret, cartographier ces rôles avant de modifier son comportement.
La [carte des frameworks](frameworks.md), les [frontières natives](native_architecture.md)
et les [familles d'algorithmes](algorithm_strategies.md) donnent leurs propriétaires.
Un appel public composite peut couvrir plusieurs étapes ; le SDK n'exige pas cinq
appels pour une navigation. La publication interne et l'acquittement du moteur
physique externe gardent leurs contrats distincts.

### Pose observée et ancre projetée

`navigate` prépare une route dont le provider peut projeter les extrémités ;
il ne déplace pas le corps de l'application. `update` doit recevoir sa pose
physique réelle. Une première ancre valide ne certifie pas le raccordement
depuis la position demandée, ni la faisabilité de la première commande depuis
sa vitesse et son accélération. Une navigation acceptée peut donc conserver
un refus physique explicite au premier pas.

Pour placer un nouvel agent, l'hôte choisit une pose supportée sous son contrat
physique. Pour un corps déjà présent, il confirme une vraie relocalisation ou
conserve l'observation et son refus ; remplacer seulement la position transmise
par le premier point du chemin falsifierait cette observation. Aucun snap,
retry ou renouvellement de quota n'est implicite. Les [comparaisons ciblées
des poses initiales](../test/benchmarks/reports/initial-pose-contract-20261028/README.md)
séparent les observations brutes des parcours démarrant explicitement à l'ancre.

La [matrice de composition](extensibility_audit.md#qualification-des-compositions)
sépare les points d'entrée disponibles des parcours réellement qualifiés. Le
[premier témoin C++](../test/benchmarks/reports/ground-composition-journey-20261022/README.md)
compose deux routes Ground croisées puis une fermeture de passage, avec refus
conservés. Les [parcours individuel/dense/perturbé et capacités composées](../test/benchmarks/reports/composition-closure-20261022/README.md)
sont maintenant qualifiés dans leur périmètre ; les crédits de commandes
indépendantes gardent leurs portées explicites. Cette campagne ne qualifie pas
toutes les combinaisons ou limites mémoire transversales. Les raccordements Ground restent partiels, avec neuf grands
refus ouverts ; le CBS borné conserve son [périmètre accepté](cbs_delivery_scope.md).

### Candidat de mouvement et réponse de l’hôte

Le contrôleur ordinaire certifie `position + desiredVelocity * dt` dans le
support retenu. `PhysicsWorld::step` du Lab reçoit cette vitesse comme consigne
d’un servo de force bornée ; gravité et contacts peuvent produire un autre
déplacement. Son observation réelle ne reprend donc pas automatiquement le
certificat du candidat. Le [diagnostic Ground Windows](../test/benchmarks/reports/ground-execution-gap-20261030/README.md)
conserve sept contre-exemples, refusés aussi par la surface baked complète,
et distingue cinq blocages physiques de deux plafonds encore mobiles sous
intégration exacte. Aucun ajustement du seul corridor n’est qualifié comme remède.

Les [entrées d’actionnement Lab](../test/benchmarks/reports/lab-actuation-config-20261030/README.md) sont désormais
choisies dans le scénario et capturées par World, avec défauts générés préservés.
Le garde refuse une réponse libre ou des bornes non représentables avant Update ;
il n’applique pas cette pose calculée et n’ajoute aucun certificat de contact.
La [préparation complète du pas](../test/benchmarks/reports/lab-step-preparation-20261030/README.md)
est séparée de son application dans World. La commande privée contient force,
cible d’obstacle, activation et intervalle ; un refus ne porte pas de commande
applicable. Elle ne quitte pas l’appel sérialisé qui la prépare et la consomme :
aucune capacité publique ou persistante n’en découle. L’application ne refait
pas de servo, avance le backend une fois puis observe sa vraie réponse. Une
future exposition d’un candidat retenu devra définir provenance, péremption et
revalidation ; cette extraction ne lui accorde pas implicitement ces garanties.

Pour composer une réponse pilotée, examiner d’abord `INavigationMotionModel`,
`driveMovement` et leur certification de l’état complet proposé. Leurs contrôles
normalisés doivent correspondre au véritable actionnement. Le
[raccord expérimental](../test/benchmarks/reports/ground-driven-bridge-20261030/README.md)
reproduit 54 réponses libres via les contrôles choisis et conserve 30
contre-exemples lorsque la vitesse prédite est réinjectée comme consigne du
servo. Pour un pas ordinaire réellement ajusté au modèle,
`NavigationDrivenMovement.next.control` porte l’entrée sélectionnée du modèle ;
`movement.desiredVelocity` décrit sa réponse prévue. Cette correspondance ne
s’étend pas automatiquement au parking ou aux actions fournies par l’hôte.
L’hôte réalise la proposition complète sous son contrat, après ses contrôles ;
recalculer un autre servo depuis une réponse prévue ne conserve pas sa certification.
Les 36 parcours composés restent incomplets : un modèle libre ou un
chevauchement actuel ne représente pas le solveur de contacts. L’hôte garde
l’unique autorité, les observations brutes et l’acquittement. Toute adaptation
doit expliciter source, état et limites de validité, rester pure pendant la
préparation et conserver les refus hors capacités ; ne pas capturer un World
mutable dans une prévision ou transformer un refus en replanification implicite.

Le [contrat de maintien/réveil](../test/benchmarks/reports/physical-parking-20261030/README.md)
distingue aussi la capture et le repos : avec une promesse explicite de parking,
`driveMovement` peut retourner `advanced` pendant la mise à vitesse nulle,
sans appel au modèle, avant de retourner `parked` à dérivée linéaire nulle.
Les contrôles antérieurs peuvent rester dans `next.control` ; les rejouer seuls
ne réalise pas nécessairement cette proposition. Le statut ne décrit donc pas
à lui seul l’actionneur utilisé, et le nombre d’évaluations n’est pas une commande.
`parkingEnabled` est une promesse de réalisation du corps complet, pas une
permission de remplacer une observation par un état prédit. Le caller ne doit
pas l’activer si son hôte ne sait pas la tenir sous les hypothèses du certificat.
Un corps endormi, une vitesse proche de zéro ou une compensation de gravité ne
créent pas cette capacité. Les tests physiques conservent les observations brutes ;
aucun contrôleur de contact ou backend de parking n’est livré par cette qualification.
La [préparation du corps piloté](../test/benchmarks/reports/driven-body-owner-20261030/README.md)
est maintenant isolée dans son propriétaire natif : elle reçoit des valeurs et
le contrat du modèle, puis produit un candidat privé portant son origine
modèle/parking. Un refus ne contient pas de candidat et conserve le travail
mesuré renvoyé. Le contrôleur, les oracles et la transaction de publication
restent hors de ce calcul. Le [reçu interne par appel](../test/benchmarks/reports/driven-origin-20261030/README.md)
transporte désormais l'origine effective jusqu'au service : modèle, parking,
attente réservée, prédiction d'action ou observation d'acquittement. Source,
certificat et travail restent distincts ; refus/exception vident la sortie.
Le [contrat C++ commun](../test/benchmarks/reports/driven-public-contract-20261030/README.md) remplace les accès privés par
`NavigationDrivenStepOrigin` et `NavigationDrivenStepReceipt`, dans
`rgn/motion/control/navigation_driven_step_receipt.h`. Les surcharges
`driveMovement(..., origin)` et `executeReservedDrivenMovement(..., origin)`
fournissent uniquement l'origine. Les surcharges `NavigationService::drive` et
`NavigationEngine::drive` fournissent aussi le certificat optionnel du segment
préparé. Les anciennes signatures et structures de résultat sont conservées.
Pas d'autre runtime, état retenu par agent ou autorité d'actionnement.

```cpp
std::optional<NavigationDrivenStepReceipt> receipt;
const auto frame = engine.drive(agent, forecast, deltaTime, receipt);
```

Le reçu est absent sans commande applicable et vidé avant validation/callbacks,
y compris sur exception. Il décrit cette proposition uniquement ; l'hôte garde
les contrôles de contact, l'application et l'observation fraîche. Ne pas appliquer
un ancien reçu, traiter une observation acquittée comme une nouvelle prédiction,
ou transformer une promesse de parking en contrôles suffisants pour un backend.
Les 54 pas du modèle libre permanent appliquent réellement ses contrôles et
conservent 33 contre-exemples quand sa réponse devient une nouvelle consigne ;
les 18 contre-exemples de capture par les anciens contrôles restent présents.
Ces tests ne livrent pas de modèle de contact ni de backend de parking.
La [façade Native](../test/benchmarks/reports/engine-driven-origin-20261030/README.md)
transmet maintenant le même reçu sous ses portes asynchrones et de publication.
Un corps préparé conservé dans une frame à commande vide ne reçoit aucun reçu
applicable. Les sorties sont vidées avant callbacks ; aucune origine retenue
par agent. Le [transport C séparé](../test/benchmarks/reports/driven-receipt-abi-20261030/README.md) est qualifié en ABI1.141 :
`rgn_driven_step_with_receipt`, `rgn_driven_reserved_step_with_receipt` et
`rgn_navigation_engine_driven_step_with_receipt`. `RgnDrivenStepReceipt` est
séparé des résultats V1 ; stockage valide vidé avant validation/callbacks,
absence sur refus ou commande masquée. L'ancien résultat garde son contrat.
Le [contrat Java public](../test/benchmarks/reports/java-driven-receipt-20261030/README.md) expose maintenant
`controller.driveWithReceipt`, `controller.reservedDriveWithReceipt` et
`agent.driveWithReceipt`, avec leurs surcharges fluentes. `DrivenStepResult<T>`
conserve le résultat historique et un `Optional<DrivenStepReceipt>` du même
appel ; les trois anciens records sont inchangés. Le décodeur partagé ne déduit
jamais l'origine du statut ou du travail. Le chargeur exige1.141 avant liaison.
Le [raccord Studio](../test/benchmarks/reports/studio-driven-receipt-20261031/README.md) utilise le même reçu : `ActionFrame`, puis
`DynamicsFrame` candidat/publié, `ActorObservation`, timeline et rapport. Le
read-set compare aussi les faits ; l'ancien alias natif est remplacé par la
valeur possédée des acteurs. Ne jamais employer une capture historique comme
nouvelle commande ou déduire une capacité physique de l'origine.
Les scopes `studio-driven-receipt` (sept contrats) et
`studio-driven-receipt-journeys` (un seul composé) gardent leurs portées explicites.
Le [rejeu physique isolé](../test/benchmarks/reports/lab-contact-replay-20261031/README.md) qualifie la piste d’un
contexte de rollout avec état solveur :1170 pas réels conformes par OS, cinq
catégories et90 rollouts de six pas, sans mutation de la source. Aucun modèle
SDK ou parking livré. L’[évaluation du driver](../test/benchmarks/reports/motion-driver-rollout-20261031/README.md)
est maintenant derrière `IMotionDriverRollout`, dans le propriétaire existant ;
la composition conserve l’adaptateur stateless et les modèles publics. Les
branches horizon/immédiat et la sélection finale comptent chaque intégration
sans retenue d’observation ou de crédit. Objectif et recherche restent communs.
La [préparation physique Lab](../test/benchmarks/reports/lab-step-context-20261031/README.md)
consomme une source/observation et un temps explicites ; son concept d’admission
sépare les lectures Jolt du calcul commun. Seul World applique sa commande privée.
Le [contexte physique privé](../test/benchmarks/reports/lab-context-owner-20261031/README.md)
sépare maintenant le concept de cycle de vie commun du propriétaire Jolt :
`physics/context.h` et `physics/jolt_context.h/.cpp`, sans allocation ou mode
public supplémentaire. World compose les services ; sources, jobs, bodies et
observations restent chez le backend non déplaçable.
La [branche privée Lab](../test/benchmarks/reports/lab-branch-state-20261031/README.md) possède désormais capture fermée solveur/propriétés,
observations et temps ; `PhysicsBranchReplay` dans le même owner orchestre un
rejeu synchrone sans Jolt, `JoltPhysicsBranch` possède payload et worker fourni.
Ledger d'opérations parent sans refund et budget partagé métadonnées/payload
restent distincts des ressources du worker/géométrie/solveur/CPU. Source lue
seulement, refus typés et phases explicites, aucun certificat de fraîcheur future.
Le scope `lab-physics-branch` sélectionne son seul contrat ; les quatre contrats
Lab directs sont ajoutés seulement si leur contexte backend est modifié.
Le [raccord privé au vrai ajusteur](../test/benchmarks/reports/lab-driver-branch-20261031/README.md) utilise maintenant la branche possédée : 90 variantes et 15 fits physiques par OS.
Source/gravité fermées liées exactement ; refus et reçus réels conservés.
Objectif/recherche/stateless inchangés.
Le [pas transactionnel privé](../test/benchmarks/reports/driven-step-composition-20261031/README.md) reçoit maintenant ce backend : suivi/support communs,
offset centre/ancre obligatoire et admission extérieure sous le checkpoint existant.
Six seuls CTests avant/après par OS, 48 tentatives physiques par OS et douze revues
strictes/cognitives passent ; les anciens résultats restent identiques.
Les permissions restent chez l’hôte de fixture ; la revalidation physique
est désormais possédée par contexte/branche.
Les [ressources des workers](../test/benchmarks/reports/lab-worker-admission-20261031/README.md) sont maintenant admises par un contrat substituable :
octets déclarés/instances/threads, bail jusqu’à destruction et opération cumulée
avant construction. Backend vide sans copie de maillage ; cinq seuls CTests
Lab avant/après par OS, cinq catégories nouvelles et quatorze revues ciblées.
Pools Jolt, géométrie retenue, piles/RSS et plafonds manuels historiques restent
hors de cette borne. Le [read-set physique privé](../test/benchmarks/reports/lab-source-readset-20261031/README.md) est maintenant possédé par contexte/branche :
backend/entrées fermés, identité épinglée sans World, version avant écritures
et refus sans renouvellement. Cinq catégories par OS, dont24 contre-exemples
au snapshot solveur seul ; cinq seuls CTests puis branche seule, douze revues
strictes/cognitives et témoin de confidentialité rouge/vert. La [tentative World privée](../test/benchmarks/reports/lab-world-attempt-20261031/README.md) possède désormais la branche et son application unique :
réserve d’owner/capture avant backend, permission/source vérifiées, reçu World
original ou exception sans rejeu.48 tentatives natives migrées vers le vrai
World, cinq catégories par OS dont12 erreurs et12 exceptions après vrai Update ;
cinq seuls CTests puis replays directs,22 revues strictes/cognitives. Les
déplacements de World invalident les anciennes préparations ; témoin négatif
avec le seul ancien objet conservé comme preuve puis retiré.
Le [parcours réservé privé](../test/benchmarks/reports/reserved-physical-journey-20261101/README.md)
compose maintenant une porte empruntée avant les applications de suivi et de
séquence : trois allers-retours individuels et deux invalidations sur corps en
mouvement par OS. Son tube certifie les segments sphériques proposés, aucune
enveloppe physique continue entre observations.
L’[entrée Service privée](../test/benchmarks/reports/service-preparation-entry-20261101/README.md)
réunit les mêmes gardes d’agent/formation/entrée/action et étapes d’exécution sous
`ServiceUpdate`. La requête non admise `ServiceDrivenPreparation` emprunte le
producteur, ses réglages et son observation ; sa présence avec producteur nul est
invalide, son absence reste le mouvement ordinaire. Après validation seulement,
`StepContext::DrivenInput` conserve sa référence nonnull. Le propriétaire public
lie son adaptateur modèle sans nouvel appel de modèle ou allocation ; toute
utilisation d’un producteur capturé doit lier la même source/horloge et garder
sa sérialisation jusqu’au retour. Cela ne fournit ni prédicteur d’action,
validation vivante, enveloppe continue, permission d’application ou acquittement.
Les propositions d’action restent chez leur propriétaire existant ; les effets
externes ne sont pas une transaction de publication interne.
La [capture Lab via Service](../test/benchmarks/reports/lab-service-capture-20261101/README.md)
qualifie maintenant le producteur capturé réel sur cette entrée : trente variantes,
cinq catégories et six applications World par OS. La fixture fournit son terrain,
ses réglages et ses bornes sous une vue immuable ; le Service utilise son propre
provider/curseur, et le contrôleur de référence le même leaf. Mêmes contrôles,
états, intégrations/crédits et provenance ; revalidation et acquittement restent
chez WorldAttempt. Un stamp terrain/origine reste un fait logique : la mutation
de World après préparation peut toujours refuser l’application sans effet physique.
La [séparation terminale](../test/benchmarks/reports/terminal-prepared-step-20261101/README.md)
permet maintenant `GroundTerminalExecution::prepare` sans argument World, puis
`PreparedStep::apply` sur la même tentative. Le certificat couvre toujours tout
le suffixe ; la première commande est copiée du callback de rejeu existant, sans
nouvelle évaluation. L’objet est non copiable/non déplaçable ; exécuteur et
capture restent vivants jusqu’à son retour/destruction. Présence de commande ou
certificat ne vaut pas permission : `prepared()` ne signifie pas `succeeded()`.
Abandon ou double préparation rendent l’owner terminal ; répétition d’apply
ne renvoie aucun nouveau reçu et ne consomme rien. Le point `step()` existant
compose ce même chemin, sans garde ou implémentation d’application concurrente.
Le [producteur terminal privé](../test/benchmarks/reports/service-terminal-candidate-20261101/README.md)
réutilise maintenant la réponse linéaire et la finalisation Motion natives :
aucun nouveau fit/replay dans Service. Carte exactement représentable,
accélération source et intervalle restent liés à la lease. Soixante-six cas par
OS, dont six séquences complètes et trente refus après début réel de mouvement,
traversent le même grant fixé avant exécution. Le dernier repos physique reste
advanced sans promesse hôte de parking ; il ne termine pas logiquement Service.
La [préparation interne au callback Service](../test/benchmarks/reports/service-owned-terminal-20261101/README.md)
emploie maintenant le contrôleur actif pour le certificat du suffixe, puis
matérialise la même lease dans un emplacement fourni par la frame. Ni World,
policy ni contrôleur ne sont conservés par cet emplacement ; seul l’owner et
la tentative capturée doivent rester vivants jusqu’à l’application/destruction.
Les deux placements réutilisent le même parcours de test, vérifient chaque réponse
à sa commande certifiée et conservent exactement coûts/nombres de pas ; slot occupé,
exception et quota ne réarment rien. Le [suivi/arrêt préparé](../test/benchmarks/reports/tracking-prepared-stop-20261102/README.md)
sépare maintenant `prepareAdvance` sans World, `applyAdvance` sur le port hôte
et `rejectAdvance` sans effet physique. Les contrats préparation/arrivée/application
sont distincts ; le Journey historique les compose encore avec les mêmes replays,
coûts et acquittements. Une lease étrangère reste intacte et n’appelle aucun gate ;
la lease consommée disparaît avant son owner.42 cas/cinq catégories et486 pas
réels par OS qualifient ce protocole privé. Le [raccord du suivi puis arrêt](../test/benchmarks/reports/service-tracking-stop-20261102/README.md)
compose maintenant `GroundCapturedTrackingSource` avec le contrôleur effectif
du Service : pas de World ou de faux port d’arrivée dans la préparation ; origine
écrite par le noyau natif, observation/grille/contrôle reliés à la capture.
`GroundStoppingServicePreparation` prépare le même suffixe retenu dans la lease
de la frame. Un préfixe effectivement appliqué puis arrêt explicitement choisi,
avec tube entier réservé avant publication, passe dans six parcours complets ;
réservation/source/gate/quota refusent aussi avant/après mouvement. Le [choix d’arrêt composé](../test/benchmarks/reports/service-selected-stop-20261102/README.md)
complète maintenant ce protocole dans un unique callback : `GroundTrackingChoice::stopping`
appelle le préparateur existant avant toute admission native. La frame fournit
son slot vide ; le résultat conserve la cause de choix, le travail payé et
l’origine du seul corps complet. Un refus natif ne relance rien.30 nouveaux
cas/cinq catégories par OS, dont six préfixes/arrêts complets, qualifient cette
transition et ses refus mobiles. L’[arrivée différée composée](../test/benchmarks/reports/service-deferred-arrival-20261102/README.md)
partage maintenant `GroundCapturedArrivalSource` avec le trajet historique ;
familles/ordre/recherche et reporter restent identiques, sous le même ledger.
`GroundJourneyServicePreparation` compose les ports de suivi, arrivée et arrêt :
seul le différé courant choisit l’arrivée, seul un refus de candidat choisit l’arrêt
retenu avant admission. Une exécution sélectionnée refusée ne recherche rien.
Chaque claim initialise ses faits ; les ports inactifs et leases étrangères ne
sont pas effacés.36 cas/cinq catégories par OS couvrent six approches/arrivées
physiques complètes et les refus mobiles, sous région réservée exclusivement
pour un agent. La publication reste model/advanced ; le [reçu privé de fin observée](../test/benchmarks/reports/service-observed-completion-20261102/README.md)
la lie maintenant au propriétaire/requête/génération et à l’intervalle réservé.
L’hôte applique et observe avant d’acquitter, dans le même ordre sérialisé ;
MovementStep revalide repos, préfixe ordonné, route/support et réservation, puis
réutilise la fin logique existante. Aucun nouveau corps, temps physique, maintien
ou parking implicite.30 parcours/cinq catégories par OS : six fins logiques,
24 refus et six contrôles mobiles ;3245 pas physiques. Ce reçu privé suppose que
l’implémentation Service lui survive ; mauvaise autorité préserve le reçu,
claim valide consomme même sur refus/exception. Champ générationnel admis,
saturation sans réutilisation ; budget/defaults publics inchangés. Actions,
formations et routes composites sont explicitement hors de cette portée.
La [lecture physique acquittée](../test/benchmarks/reports/ground-observed-source-20261102/README.md)
provient maintenant du WorldAttempt : crédit cumulatif, application réussie et
identité/génération toujours courantes. Le composite hôte appelle Native seulement
après cette lecture, sans renouveler de stamp, de contrôle ou de réservation.
Le contexte partagé conserve World/ledger/grant ; chaque jambe libère son worker.
30 cas/cinq catégories par OS qualifient60 trajets :24 refus de source puis une
nouvelle intention de retour explicite,36 clôtures et5881 pas réels. Le même
budget et la même réservation finie sont conservés ; taille WorldAttempt inchangée.
L’[admission collective Studio](../test/benchmarks/reports/cohort-publication-gate-20261102/README.md)
partage maintenant le même contrôle final entre publication stationnaire et freinée :
les sources natives sont lues, le read-set/parent est réobservé, puis les contrôles
sont relus avant le commit sans callback. Une annulation pendant l’inspection de
l’autorité ne peut plus publier la cohorte. Le read-set est emprunté sous contrat
synchrone, sans mutation des acteurs/tables ni référence échappée. Aucun nouveau
champ, grant ou exécuteur ; échecs natifs/précoces/source conservent leur priorité.
30 cas/cinq catégories par OS,36 arrivées denses et24 non-publications, cinq seuls
CTests directs et dix revues passent. Oracle plat fourni/cinématique exacte ;
le raccord des contacts physiques au consommateur Studio reste à qualifier.
La [lecture appliquée indépendante](../test/benchmarks/reports/applied-motion-read-20261102/README.md)
sépare maintenant la provenance/observation physique de la clôture Service :
`PhysicsAppliedMotionInput` ne contient aucun Service/reçu natif ;
`PhysicsAppliedMotionObservation` possède stamp et valeurs, sans validité future.
Le composite historique réutilise ce lecteur ; aucune conversion concurrente.
30 paires/cinq catégories par OS,60 pas Jolt et anciennes sorties exactes ;
deux Worlds indépendants, pas un contact partagé. L’[admission collective Service](../test/benchmarks/reports/service-collective-admission-20261102/README.md)
prépare désormais toutes les validations avant la publication sous l’autorité
existante, sans promettre une transaction de physique externe.
La [rétention/publication terminale](../test/benchmarks/reports/service-destination-publication-20261102/README.md)
est maintenant extraite dans `MovementStep::DestinationCompletion`, partagé par
les chemins ordinaire/modèle. Sa construction prépare le diagnostic optionnel ;
`publish()` transfère le clear, invalide le reçu et installe les faits sans
allocation/query/réclamation. `ControllerPreparationAccess::ClearPublication`
garde les anciens payloads jusqu’à destruction du scope ; réglages/profil ne
changent pas. Agent/contrôleur sont empruntés exclusivement et restent immobiles
jusqu’à la fin ; construire ce propriétaire ne donne aucune admission.
30 clôtures et30 cas de rétention par OS, cinq seuls CTests directs, huit revues
et ancien objet causal qualifiés. L’[admission collective privée](../test/benchmarks/reports/service-collective-admission-20261102/README.md)
est maintenant `ServiceUpdate::acknowledgeAll` : vues de claims/sorties empruntées,
validation des identités et ressources, puis prise de tous les claims avant les
queries, contrôles communs, préparation complète et publication sans échec.
Le résultat indique cause/index original et prise des claims ; les sorties
restent intactes sur refus/throw. Les payloads des sorties et contrôleurs retirés
survivent à tous les swaps ; aucune autorité physique ou validité future n’est
créée. Le budget Service existant admet O(N) metadata, sans nouvelle limite.
30 cohortes/cinq catégories et10 sous-cohortes de1/2/3/4/6 membres par OS ;
la référence individuelle conserve5 succès avant1 refus. L’API individuelle
reste utile et n’est pas présentée comme atomique en groupe. Le [raccord privé
aux observations physiques](../test/benchmarks/reports/physical-cohort-completion-20261102/README.md)
lit maintenant chaque application réelle avant le batch, sans prendre de claim
sur refus de source. Les scopes de session possédés/empruntés partagent le même
parcours ;30 cohortes/cinq catégories et180 jambes par OS. Les trois Worlds ont
des contacts, horloges et réservations indépendants : qualifier les pas/contacts
partagés et les parités physiques publiques avant toute exposition générale.
Le [noyau privé du pas de scène](../test/benchmarks/reports/physics-scene-step-kernel-20261102/README.md)
compose désormais source invalidée, commandes stagées, un seul Update puis
observation/résultat. Le backend conserve le sens des corps, erreurs et coûts ;
aucun retour emprunté ou retry. Le contexte Jolt compose maintenant les commandes
des bindings corporels sous ce contrat privé. Ses [ressources/source de scène](../test/benchmarks/reports/jolt-scene-owner-20261102/README.md)
sont désormais embarquées séparément des rôles/observations corporels : même
layout/quotes et même registration du parent. Les [bindings corporels privés](../test/benchmarks/reports/jolt-body-binding-20261102/README.md)
possèdent maintenant réglages/IDs/faits de contact et lisent le backend emprunté ;
l’environnement ne possède plus les réglages de l’agent. Le cache de sortie reste
au Context ; les captures fermées gardent leur format compact possédé. Cette
séparation conserve les contrats et le layout, sans API publique de scène multi-corps.
Le [témoin physique partagé](../test/benchmarks/reports/jolt-shared-scene-20261102/README.md)
qualifie maintenant les contacts couplés entre trois agents : cinq situations,
120 paires avec/sans collision et15 360 Updates par OS. Les commandes des corps
supplémentaires de ce premier témoin appartenaient à la fixture ; le raccord
natif ci-dessous les possède maintenant. La branche individuelle
`JoltPhysicsBranch` garde son refus `unsupportedSource` pour cette scène ; le
propriétaire collectif distinct ne transforme pas ce refus en fallback.
Les [mécanismes de capture communs](../test/benchmarks/reports/jolt-scene-capture-20261102/README.md)
remplacent maintenant le recorder et la création corporelle privés de la branche.
120 captures de cinq corps par OS conservent état initial, horloge et32 frames de
rejeu exact après destruction source, sans remboursement de travail. La
[lecture cohérente de cohorte](../test/benchmarks/reports/cohort-physical-observation-20261102/README.md)
porte maintenant version/identité/instant communs et corps ordonnés ; le même
noyau de champs sert le port individuel d’actuation et le port complet. Toute
revalidation contrôle valeurs et entrées d’actionnement, même sans changement
du backend. Aucun Update ou grant ; l’hôte fournit l’instant déclaré et possède
le stockage privé. La [tentative native Lab](../test/benchmarks/reports/jolt-service-cohort-owner-20261102/README.md)
compose maintenant capture/bindings/read-set, fit et admission derrière les
contrats Service existants. La fixture garde configuration et fautes ; contexte
Jolt seul propriétaire de l’application réelle. Le propriétaire de capture passe
de6 912 à2 304 octets sans l’historique attendu, worker/payload distincts.
Les [portes de composition](../test/benchmarks/reports/service-cohort-capabilities-20261102/README.md)
sont exercées avec ce producteur : trente cas à un membre par OS, six
publications/Updates et24 refus avant préparation. Le garde natif reste unique ;
aucune allowlist n’est recopiée dans Java ou Studio. Les [groupes mixtes](../test/benchmarks/reports/mixed-service-capabilities-20261103/README.md)
conservent désormais leurs propriétaires après refus :30 cohortes/trois membres
par OS, six actions actives et six formations de deux membres, zéro préparation
ou application physique du batch. Le [contrat de progression](../test/benchmarks/reports/formation-progress-contract-20261103/README.md) corrige le succès scalaire nul et retire
cet assemblage de contournement :30 variantes/cinq catégories et neuf seuls CTests
par OS,11 010 anciennes lignes Lab exactes. Support, dérivées, séparation, quotas
et autorité de publication gardent leurs portes indépendantes. Les [phases privées](../test/benchmarks/reports/formation-candidate-phases-20261103/README.md) séparent maintenant capture membres/support, layouts, exécution et scellement
dans le même propriétaire, avec quatre seuls contrats directs par OS et sorties
historiques exactes. Les stratégies et la publication ne sont pas déplacées. Le [corpus public C/Java](../test/benchmarks/reports/formation-progress-public-20261103/README.md) qualifie les opérations de formation existantes :30 cas/cinq catégories par port
et OS, fermeture des entrées puis rejeu exact de12 programmes à deux membres,
18 refus natifs conservés. Scope `moving-formation-api` et main Gradle
`JavaMovingFormationTest` directs. Le [consommateur Studio](../test/benchmarks/reports/studio-formation-progress-20261103/README.md)
qualifie15 cas/cinq catégories par OS via son seul CTest : six rejeux/neuf refus.
Sa fenêtre reste dérivée de `Runner::timeStep` et `reservationRecovery` ; ce n'est
pas le même CSV que C/Java. Sa [publication partage les propriétaires existants](../test/benchmarks/reports/studio-formation-publication-20261103/README.md) : proposition native via `proposedMotion`, admission collective par
`commitActorFrame`, métadonnées terminales préparées puis échangées sans allocation.
Quinze balayages et15 compositions terminales par OS ; refus avant publication
distinct des erreurs de rapport après frame complète. Un retour refusé du Runner
ne promet pas le rollback de la frame déjà appliquée et n'autorise aucune reprise
implicite. Le [refus stopping nominal est corrigé dans l'admission partagée](../test/benchmarks/reports/native-nominal-support-20261103/README.md) :
égalité avec la préférence ne vaut pas certificat de continuation. Six seuls
contrats passants par OS, sans simulation physique externe ou garantie générale
d'arrivée. La [parité publique du support nominal](../test/benchmarks/reports/nominal-support-public-20261103/README.md)
rejoue90 cas/cinq catégories par port/OS :36 parcours au repos et6 060 frames
identiques, y compris états complets, travail et mémoire. Provider/Engine fermés
avant exécution, oracles retenus et callbacks libérés ; refus sans retry, quota de
prévision distinct du pas réactif effectivement publié. Budget de publication de
formation positif encore explicitement non supporté.
La [préparation par phases](../test/benchmarks/reports/studio-formation-preparation-20261103/README.md)
sépare capture des membres et conservation des traces sous le callback d'admission
du bail existant. La formule de quota et le pas de publication restent identiques.
Deux seuls CTests par OS, douze Recast à64 MiB et111 injections gardent leurs
résultats, travail et mémoire ; aucune nouvelle capacité SDK ou stratégie.
Le port collectif Service/Lab demeure privé et n'est pas une nouvelle capacité SDK. Le CSV des
capacités stationnaires décrit une autre composition, sans qualifier ce raccord.
Le scope `lab-physical-cohort` sélectionne ses cinq catégories ; le composer
avec `lab-physics-branch` si les propriétaires communs changent. [Sélection
qualifiée séparément](../test/benchmarks/reports/physical-cohort-scope-20261102/README.md), sans nouveau passage natif.
Le même clear préparé est [réutilisé par l’interruption Action](../test/benchmarks/reports/action-interruption-publication-20261102/README.md) :
diagnostic best effort avant annulation, rétention jusqu’au résultat. Une faute
de diagnostic ne peut plus faire sortir une exception après annulation partielle ;
les contrôles de réservation et la commande admise gardent leurs contrats.
Aucune nouvelle capacité SDK/C/Java/Studio ni identité flottante inter-OS déduite.
Le scope `java-driven-receipt`
sélectionne trois seuls gardes Java/ABI ; le main Gradle ciblé est
`JavaDrivenReceiptTest`. Le scope C distinct `driven-receipt-abi` garde ses
cinq seuls contrats ; son main minimal `JavaDrivenReceiptAbiTest` reste utile
pour catalogue/ancien consommateur. Les qualifications Java et Studio restent distinctes.

## Retrouver le bon étage

| Besoin | C++ | Java | Retour ciblé |
| --- | --- | --- | --- |
| Navigation hôte, agents, monde | `engine/navigation_engine.h` ; [contrat Engine](navigation_engine.md) | `NavigationEngine`, types `navigation.*` ; [SDK](../modules/rgn-java/README.md) | `session-actions`, puis contrats du domaine concerné |
| Préparer et publier un catalogue CBS depuis les agents | `NavigationEngine::navigateReservationCatalog` / `replanReservationCatalog` ; `engine/routing/navigation_reservation_route_catalog.h` | Mêmes opérations de `navigation.engine.NavigationEngine` | `reservation-recovery` ; ce parcours ne qualifie pas toutes les foules |
| Coordonner des prévisions déjà préparées | `previewCbsReservationCatalog` / `publishCbsReservationCatalog` dans `motion/control/navigation_reservation_catalog.h` | `navigation.coordination.Reservations.previewCatalog` / `publishCatalog` | `reservation-recovery` ; le producteur reste responsable des sources et de la physique |
| Routage incrémental et champs | `planning/incremental/navigation_incremental_routes.h` | `navigation.world.IncrementalConfig` et `IncrementalSetup` | `incremental`, ou `incremental-kernel` pour le noyau isolé |
| Préparer un mouvement | `motion/control/movement_preparation.h` | `navigation.movement.PreparedMovement` | `movement-preparation-core`, puis `movement-preparation` |
| Préparer/publier un pas d'avoidance | `motion/avoidance/prepared_avoidance_intents.h` | `navigation.avoidance.PreparedAvoidanceIntents` | `motion-plan-admission` et `bindings` |
| Maintenir la capture d'intentions | `motion/avoidance/intents/intent_preparation.h` sous `modules/rgn-engine/internal/rgn/` | Même producteur natif derrière `AvoidanceSystem` | `intent-preparation-core`, puis composer `bindings` pour FFM/publication |
| Préparer une cohorte au repos | `motion/control/stationary_cohort_preparation.h` | `navigation.coordination.guidance.PreparedStationaryCohort` | `stationary-cohort-preparation` ; variante `-headless` selon le build |
| Modifier le noyau de cohorte / ses ports | Contrats `planning/coordination/serial_cohort.h` interne et `motion/control/stationary_cohort_preparation.h` public | Même noyau derrière `PreparedStationaryCohort` | `stationary-cohort-core` puis composer `bindings` ; aucune dépendance Studio |
| Exécuter des mouvements réservés | `motion/control/reserved_movement_continuation.h` | `navigation.movement.ReservedMovementContinuation` | `movement-continuation` |
| Configurer/publier la cohorte Studio | `modules/rgn-studio/include/rgn_editor/coordination/cohorts/cohort_publication.h` ; [contrat](studio_reserved_execution.md) | Consommateur du SDK natif, aucun algorithme Java à ajouter | `stationary-cohort-publication` ; `stationary-cohort-policy` requiert le GUI |

Les chemins C++ de la table sont relatifs à `modules/rgn-engine/include/rgn/`, sauf Studio
et le propriétaire interne indiqué explicitement ;
les packages Java sont relatifs à `fr.vriege.rgn`. Les scopes comprennent leurs
gardes et consommateurs déclarés dans le catalogue, pas tout le projet.

## Une modification, un pipeline partagé

La restructuration architecturale précède actuellement les nouvelles fonctionnalités.
Chaque famille, quel que soit son domaine, explicite son contrat substituable,
ses commandes et ses événements/transitions typés selon [le mandat](../CODE_REVIEW.md).
La composition câble leurs propriétaires ; les résultats synchrones existants
peuvent porter ces événements. La traversée privée des catalogues Engine/Studio
est un exemple : [port producteur commun](../modules/rgn-engine/internal/rgn/motion/control/reservation/catalog/acquisition.h),
étapes de domaine dans les adaptateurs et publication séparée. Le reçu de préparation expose la couverture et les points fournis en C++/C/Java ;
le préfixe C historique reste accepté. La qualification suit le lot fonctionnel,
distinct des extractions de propriétaires précédemment validées.

L'héritage des interruptions appartient à
[`inheritQueryInterruption`](../modules/rgn-engine/internal/rgn/planning/core/query_interruption.h) :
minimum des échéances absolues, rétention des signaux dans l'ordre, sans transfert
de ledger/observer ni changement de quota de travail. Les six consommateurs
Engine/Studio réutilisent ce contrat de données ; les règles de mémoire restent
dans leurs propriétaires. La concaténation préadmise des signaux de cohorte et
le contrôle propre du scheduler gardent leurs contrats distincts.
[Qualification bornée et portées](../test/benchmarks/reports/query-interruption-composition-20261022/README.md).

Le replan collectif utilise `ServicePlanning::ReservationReplanPreparation` dans
son [fichier propriétaire](../modules/rgn-engine/src/engine/session/navigation_service_reservation_replan.cpp).
Ce contexte synchrone stable possède remplacements/playbacks et prévisions ; il
emprunte contrôles et stratégie d'admission jusqu'au retour. Génération externe,
interruption puis routes proposées/courantes gardent leur ordre ; un refus de
stratégie termine avant attribution finale/installation. La table précède le
transfert des identifiants de requête. [Qualification et limites](../test/benchmarks/reports/collective-replan-owner-20261022/README.md).


Le [trafic réservé Engine](../modules/rgn-engine/src/engine/navigation_engine_reserved_traffic.cpp)
utilise `ReservedTrafficAttempt` : capture complète et source retenue, enregistrement
de tentative avant le port `ServicePlanning`, metadata de remplacement seulement
après publication native. Un refus garde l'horloge ; les callbacks synchrones et
les critères intervalle/cooldown/requête/source ne changent pas.
[Qualification du propriétaire et limites](../test/benchmarks/reports/reserved-traffic-owner-20261022/README.md).

Le remplacement Studio possède `CohortAttemptContext` dans le propriétaire de
publication existant : grant figé avant callback, autorité retenue, identité du
contrôle et trois portées de travail explicites. Les refus ne remboursent aucun
crédit ; une exception inconnue épuise le grant restant. Read-set et certificats
restent natifs, C/Java transportent leurs reçus ; commandes publiques indépendantes
distinctes, aucun plafond global caché. Entrée cognitive27→17, héritage5 et compte3.
Huit variantes adversariales passent avant/après,23 contrats/FFM/publication par OS
et revue stricte passent. Capacités composées et parcours complets sont maintenant qualifiés dans le lot
de composition ; la revue transversale reste ouverte.
[Contexte, preuves et limites](../test/benchmarks/reports/cohort-attempt-context-20261022/README.md).

Les portes du protocole de composition sont qualifiées sur les contrats
existants :48 variations de capacités par port/OS depuis les opérations natives,
24 parcours Ground individuels/denses,84 arrivées et24 refus sans publication
par OS, huit perturbations typées et autorité conservée.51 contrats historiques
Windows/31Linux, puis13 finaux/FFM/publication et deux contrats de capsules par OS ;
12 étapes Clang courantes propres. La réconciliation des propriétaires alors signalés est désormais achevée
dans le lot de revue finale ci-dessous ; les obligations plus larges
ARCH-001/PLAN-001 restent ouvertes.
[Composition, preuves et limites](../test/benchmarks/reports/composition-closure-20261022/README.md).

Les modèles véhicule et six degrés de liberté ont maintenant leurs fichiers
`motion/models/built_in/` derrière `INavigationMotionModel`, avec kernel partagé
et validation de données commune. Les209 lignes remplacées sont retirées ;
19 contrats/FFM/publication et exports par OS passent,486 configurations et7776
pas sont bit à bit identiques avant/après par OS. Six étapes Clang et Memcheck
97 allocations libérées passent ; somme d'instructions des deux pas conservée
sur le probe Linux, aucun gain CPU global revendiqué. L'inspection réconcilie
les descriptions périmées de Volume/géométrie/comportements Studio.
Le contrat partagé de partition Ground et ses trois producteurs sont qualifiés :
192 requêtes et24 refus identiques avant/après par OS,12 étapes Clang et
Memcheck104413 allocations libérées.26 contrats Linux/FFM/publication passent ;
Windows25/26 puis ports/FFM et gardes passent. Le contrat long `undulating-links`
reste non validé à600s, également dépassées par le builder original.
Le fitting possède maintenant une tentative synchrone privée et ses phases
de validation/certification/réparation partagées.1800 reçus par OS et les
callbacks/ressources sont identiques avant/après ; trois tests permanents
de durée de vie passent sur les deux versions.50 contrats/FFM/publication
par OS,12 étapes Clang et Memcheck62633+5326 allocations libérées passent.
Entrée cognitive120→2, raffinage12, bordure34→16 ; aucun seuil relevé.
Le profil conserve un surcoût mesuré de+0,0443% dans le build inclusif,
pas un gain CPU. ABI1.138 et header public conservés.
Le codec de formations compose maintenant ses étapes privées avant une seule
publication :524 reçus identiques et9 contrats avant/après par OS,137 artefacts
de parcours concordants par OS ; garde25 et Memcheck243602 libérations passent.
[Codec, cinq catégories et limites](../test/benchmarks/reports/formation-codec-stages-20261023/README.md).
Le Runner compose maintenant les phases de frame dans son propriétaire :
faits privés pending/ready/refused, ports existants et publication conservés.
43 contrats Windows dont commandes GUI de cohorte,42 Linux et desktop
Windows passent ;2863 tokens de corps/contrat conservés et garde25 passant.
[Phases Runner, preuves et limites](../test/benchmarks/reports/studio-frame-pipeline-20261023/README.md).
Les extractions de propriétaires identifiées et leur réconciliation finale
sont achevées dans ces périmètres. ARCH-001/PLAN-001 restent ouverts pour
leurs dettes globales et fonctionnelles ; aucune perfection universelle
ou progression des neuf grands Ground annoncée. [Revue finale](../test/benchmarks/reports/architecture-migration-20261023/README.md).
L’objectif général remaining reste suspendu ; aucune fonctionnalité ajoutée.
[Fitting, cinq catégories et limites](../test/benchmarks/reports/trajectory-fitting-owners-20261022/README.md). [Contrat Ground et limites](../test/benchmarks/reports/ground-partition-owner-20261022/README.md).
[Propriétaires des modèles et limites](../test/benchmarks/reports/motion-model-owners-20261022/README.md).




L'adaptateur [Engine des réservations](../modules/rgn-engine/src/engine/navigation_engine_reservations.cpp)
possède sa capture et ses files privées dans `ReservationReconciliation`, sous le
même verrou d'opération. `ReservationAdmissionPolicy` contraint le port statique
ordinaire/catalogue ; résultats typés et callbacks restent synchrones, empruntés
et non réentrants. Les alternatives de formation réutilisent leur contrôle
cumulatif ; seules les admissions réussies publient observations/destinations.
[Contrats, tests communs et limites](../test/benchmarks/reports/engine-reservation-owner-20261022/README.md).

Les contextes privés `ServicePlanning::ReservationCatalogPreparation`
([Engine](../modules/rgn-engine/src/engine/session/navigation_service_reservation_catalog.cpp))
et `Runner::ReservationCatalogPreparation`
([Studio](../modules/rgn-studio/src/runner_reservation_catalog.cpp)) possèdent les
ressources, candidats et vues pendant leur appel synchrone. Ils composent le
même `CatalogAcquisitionDriver` ; chaque domaine garde ses captures, certificats et
contrôles existants. Non copiables/non déplaçables, ils détruisent les données
avant les leases et installent seulement après publication réussie. Les refus
conservent l'autorité antérieure ; aucun type public ni nouveau grant.
[Qualification Studio et limites](../test/benchmarks/reports/catalog-studio-owner-20261022/README.md).
Le contexte de tentative entre opérations, ses provenances et portées de quotas
restent à restructurer/qualifier.

1. Décrire entrées, résultats/refus, unités, ownership, capacité, contrôle et
   budget dans le contrat de la fonctionnalité. Conserver les refus explicites
   des domaines incompatibles. Les réglages utilisateur et défauts appartiennent
   au [schéma partagé](configuration_architecture.md).
2. Composer les services du propriétaire. Un nouvel algorithme implémente le
   [contrat de sa famille](algorithm_strategies.md), avec inscription centrale ;
   ses consommateurs n'ajoutent pas leur propre dispatch. Un adaptateur ou une
   transition de publication ne justifie pas de recopier un algorithme.
3. Exposer les valeurs à la frontière C dans le [souspackage propriétaire](../modules/rgn-engine/src/ffi/readme.md).
   Faire suivre Java par son transport `internal`, puis son type public sous
   `navigation`. Les noms qualifiés Java restent dans les imports. Garder les
   contrats de durée de vie et les refus natifs ; aucun solveur recopié en Java.
4. Ajouter la régression au propriétaire et rejouer ses consommateurs historiques.
   Combiner le parcours natif et `bindings` si nécessaire. Les contrats natifs,
   ABI, FFM, styles et Javadoc sont ainsi demandés dans une commande, avec un seul
   graphe Gradle. Un scope qui inclut déjà Java ne le lance pas deux fois.
5. Vérifier les autres consommateurs exposés : Studio, codec, contrôles, rapports,
   rendu. Supprimer les chemins remplacés après découverte CMake/CI/scripts/docs
   et tests ; conserver les anciens contrats encore utiles. Documenter le lot
   validé et les limites dans le suivi existant.

La cohorte illustre une frontière à conserver : **préparer → revalider les
sources et l'état hôte → publier atomiquement → exécuter les réservations**.
Dans Studio, `CohortPublicationWorkspace` porte ce transport commun ;
`PreparedCohortTrajectories` fournit les résultats natifs immuables. Un nouveau
préparateur réutilise le workspace et conserve son propre contrat d'admission.
Il ne recopie pas les contrôles, bindings ou swaps du composite stationnaire.
Le [freinage initial explicite](initial_braking_cohort.md) constitue un second
consommateur de ce même port : capture de tous les contrôleurs, prévisions
natives, publication, puis maintien des occupations. Son scope `initial-braking`
compose les nouveaux contrats avec les consommateurs stationnaires et historiques.
Pour continuer après l'arrêt, appeler `prepareRestedStationaryCohort` avec le
grant total et les modes autorisés : les contrôles hérités et le débit sont pris
en charge par le préparateur. Le port `restedHandoff` vérifie l'observation
attendue native ; aucune reconstruction d'état d'exécution n'est demandée à
l'application. [Contrat de transfert](initial_braking_cohort.md#transfert-explicite-depuis-le-repos).
Pour une évolution du moteur, conserver la parité C++/C/Java ; pour une composition
propre à Studio, étendre son adaptateur C++ et ses rapports sans recopier le moteur
dans les bindings Java. Déclarer précisément la portée publique du nouvel appel.
Publication et exécution lisent le grant figé du résultat, sans relire ses valeurs
chez l'appelant après un callback. [Propriétaires, preuve et limites](../test/benchmarks/reports/cohort-publication-workspace-20261022/README.md).
`PreparedStationaryCohort` ne publie ni réservation ni pose. L'hôte revalide les
identités, permissions et observations réelles, puis utilise l'exécuteur natif.
La préparation exige le repos exact ; un arrêt physique n'est pas un setter de
vitesse. Voir les [garanties de capture](stationary_cohort_preparation.md) et
la [continuation](movement_continuation.md) avant d'étendre cette composition.

## Situer un refus avant de modifier le noyau

En C++, lire `PreparedStationaryGroundCohort::info()` ; en Java,
`PreparedStationaryCohort.info()` expose les mêmes compteurs natifs. Conserver
le statut, le grant demandé, les observations complètes et les compteurs d'une
seule tentative. Une préparation privée réussie doit encore passer la revalidation
hôte et la publication ; les transports ne doivent pas réinterpréter les refus.

| Observation | Étage à examiner |
| --- | --- |
| Aucun ordre ni pas physique, mais contrôles de certificat consommés | Admission initiale ; lire `initialConflict` pour le premier couple de tubes incompatible |
| Ordres/candidats essayés | Préparation spatiale, fitting et prévision sous leurs quotas cumulés |
| Candidats complets mais refus à la publication | Sources, intentions/poses hôtes, permissions et transaction |
| Publication réussie puis exécution refusée | Horloge, occupation complète et fidélité physique au certificat |

Le [diagnostic Ground](../test/benchmarks/reports/ground-early-admission-20261021/README.md)
illustre ce parcours : augmenter le travail de recherche ne corrige pas des
enveloppes initiales déjà en contact. Distinguer le rayon physique, la clearance
du terrain et la marge de réservation ; leur propriétaire et leur contrat diffèrent.
Un blocage observé n'autorise pas à déplacer un corps fixe ou à effacer son élan.

Le même reçu se lit avec `prepared.info().initialConflict` en C++,
`owner.info().initialConflict()` en Java et `has_initial_conflict`/indices à la
frontière C 1.138. Conserver le snapshot d'entrée pour traduire ces indices :
les espaces membres et corps fixes sont distincts. Le résultat refusé ne garde
aucune trajectoire à inspecter ; ce reçu évite de reconstruire un préparateur
privé pour identifier le couple. Le rapport Studio le transporte directement.
[Contrat et exemples mesurés](stationary_cohort_preparation.md).

Un catalogue qui ne conserve que ses bases ne démontre pas un problème CBS :
vérifier d'abord où ses alternatives sont refusées. Le raffinement des stratégies
natives fournissant `QueryWaypointProposals` est partagé entre provider direct
et matérialisation Ground retenue. Cette dernière utilise les portions du
corridor choisi ; elle n'invente ni autre graphe ni plafond de recherche.
Étendre le contrat et le noyau commun, sans recopier le raffinement dans Studio
ou Java. [Régression, contrôles et limites](../test/benchmarks/reports/retained-waypoint-refinement-20261022/README.md).
Compter séparément routes préparées, membres complets et publication : un
catalogue peut épuiser son plafond de points en préparant des alternatives
avant d'avoir couvert le groupe entier. Les plafonds par candidat et communs
gardent leurs propriétaires, sans crédit remboursé ni retry caché.

Pour un pas d'avoidance préparé, distinguer **entrée capturée**, **sortie certifiée**
et **état effectivement publié**. `execute` réussit sans déplacer le monde ;
`admitPreparedIntents` revalide puis publie un pas. À l'index zéro, conserver la
préférence d'entrée capturée ; la prévision peut légitimement produire une autre
vitesse. Pour `controllerObservation`, cette entrée est la première commande
dérivée du contrôleur, à fournir à l'admission. Un suffixe déjà avancé exige
l'alignement exact sur sa prochaine commande. Ne pas remplacer l'entrée par la
sortie pour contourner `stale`. Le [contrat partagé et ses régressions](../test/benchmarks/reports/prepared-initial-admission-20261021/README.md)
montrent ces deux cas en C++/C/Java : commencer par la régression du port avant
d'ajouter une récupération propre au consommateur.

Lire les consommateurs exécutables plutôt que recopier un exemple non testé :
le [contrat natif varié](../modules/rgn-engine/tests/include/prepared_intent_admission_contract.h)
compare admission explicite et synchrone ; le [client C](../modules/rgn-engine/tests/prepared_avoidance_api_tests.cpp)
vérifie le transport et la publication ; le [client Java FFM](../modules/rgn-java/src/test/java/fr/vriege/rgn/JavaIntentPreparationTest.java)
utilise les mêmes opérations publiques et conserve la commande native dérivée.
Ces tests appartiennent aux scopes ci-dessus et restent les exemples maintenus
avec le contrat, sans wrapper de démonstration supplémentaire.

## Trouver et lancer le retour utile

```sh
python tools/test/development.py --list-scopes cohort
python tools/test/development.py --scope stationary-cohort-publication --scope bindings --build build/Windows/editor --plan
python tools/test/development.py --scope stationary-cohort-publication --scope bindings --build build/Windows/editor --publication
```

Sous Linux, remplacer `--build` par l'arbre configuré correspondant ; sous Windows,
utiliser JDK25 et les outils du toolchain configuré. Aucun arbre n'est reconfiguré
ou téléchargé par ce runner. Les caches Java suivent le build natif. Les options
et limites sont dans [la boucle de développement](../tools/test/DEVELOPMENT.md).

Le catalogue est la source des sélections : aucune liste de cibles à recopier
dans ce guide ou un nouveau script. `--plan` n'exécute aucun test. Un retour
ciblé réussi ne clôt pas un comportement ou une performance : corpus externe,
replays et comparatifs restent nécessaires selon la modification.

Les gardes de dépendances résolvent toujours les chemins et liens des headers
locaux. Ils évitent les canonicalisations de racines sans objet pour les headers
système non résolus localement ; aucun cache persistant de propriété n'est ajouté.
Le [profil du garde](../test/benchmarks/reports/sdk-include-resolution-20261021/README.md)
sépare les opérations supprimées du temps global de compilation. Les frais Git
et les métadonnées WSL sur `/mnt/c` restent distincts et peuvent dominer ce retour.

Les gardes CMake partagent un inventaire des arbres possédés pendant chaque
configuration. L'ajout ou la suppression d'un fichier déclenche toujours la
régénération au prochain build ; les contrôles de nom, propriété, dépendance et
fuite privée restent obligatoires. Déclarer un chemin supplémentaire dans les
`ROOTS` du module conserve son propre inventaire surveillé. Les chemins extérieurs,
alias, liens et motifs gardent le glob CMake d'origine. Ne pas modifier
`CMakeFiles/VerifyGlobs.cmake` pour contourner un refus. Le contrat
[`source_inventory.cmake`](../modules/rgn-engine/cmake/source_inventory.cmake) exige des arbres
immuables après capture, sans cache conservé entre configurations.
[Équivalence, mesures et limites](../test/benchmarks/reports/source-inventory-20261022/README.md).
Ce retour bénéficie aux builds natifs utilisés par C++ et Java ; il ne change
pas leurs API et ne garantit pas une compilation globale plus rapide.

## Construire les entrées de cohorte

En C++20, utiliser les initialisations désignées de `StationaryGroundCohortMember` :
chaque expression indique son champ, dans l'ordre de déclaration. Les vrais
consommateurs [Studio](../modules/rgn-studio/src/coordination/cohorts/cohort_publication.cpp),
[transport C](../modules/rgn-engine/src/ffi/coordination/native_api_stationary_cohort.cpp) et
[contrat natif](../modules/rgn-engine/tests/stationary_cohort_owner_tests.cpp) montrent cette
construction sans introduire une seconde représentation des données.

En Java, `StationaryCohortMember.builder()` fournit les mêmes entrées par leur nom.
Tous les champs sont requis. Les six champs numériques ont une présence distincte
de leur valeur : `identity`, `intentionRevision`, `bodyRadius`, `clearanceRadius`,
`arrivalPrecision` et `maximumPairChecks`. Renseigner explicitement un zéro reste
possible ; omettre un champ numérique refuse `build()` avec son nom. La validation
native conserve ses règles de valeurs et de permissions. Le constructeur existant
reste compatible et porte l'unique validation Java et la copie immuable des modes.

Le builder peut être réutilisé ; sérialiser ses setters et appels à `build()`.
Un membre déjà construit garde ses valeurs et sa
liste de modes. Construire ces données n'appelle ni terrain ni préparation native.
Les ressources empruntées doivent rester vivantes jusqu'à la préparation native.
Le [client FFM](../modules/rgn-java/src/test/java/fr/vriege/rgn/JavaStationaryCohortTest.java)
emploie cette construction sur les vrais cas de cohorte.
[Qualification et limites](../test/benchmarks/reports/cohort-named-inputs-20261021/README.md).

## Modifier la capture d'intentions

La composition native reste dans un seul propriétaire,
[`IntentPreparation`](../modules/rgn-engine/internal/rgn/motion/avoidance/intents/intent_preparation.h),
avec ses étapes dans [le même fichier source](../modules/rgn-engine/src/motion/avoidance/intents/motion_intent_preparation.cpp) :

| Étape | Responsabilité et frontière |
| --- | --- |
| `workerSourcesCapable` | Vérifier les capacités annoncées avant l'allocation privée ; aucune soumission de tâche |
| `account`, puis `captureSources` | Admettre le stockage, copier le graphe retenu, vérifier ses capacités et revalider le read-set complet |
| `captureControllerCommands` | Pour l'entrée par observation uniquement, dériver les premières commandes sur les contrôleurs privés, puis revalider la physique hôte |
| `captureIntentPreparation` | Composer ces étapes et remettre un propriétaire seulement après le dernier contrôle d'interruption |

Une capacité vérifiée avant copie ne dispense pas de vérifier le graphe réellement
retenu : deux observations peuvent retourner des supports différents. Garder les
exceptions et refus sous la frontière commune, sans publication partielle.
L'exécution différée et l'admission restent deux opérations distinctes, avec leur
propre contrôle de thread et de read-set. Aucun nouvel état de capture n'est ajouté.

Le transport C et Java consomment cette composition. En Java, les ports publics
`AvoidanceSystem.captureIntents`, `beginIntentStep` et `stepWithIntents` gardent
leurs usages distincts ; modifier l'algorithme dans le propriétaire natif plutôt
que reproduire ces étapes dans un builder ou un wrapper Java.

```sh
python tools/test/development.py --scope intent-preparation-core --build build/Windows/editor
python tools/test/development.py --scope intent-preparation-core --scope bindings --build build/Windows/editor --publication
```

Le premier retour rejoue quatre exécutables natifs/C et quatre gardes ; le second
compose le même noyau avec la suite Java complète dans un seul graphe Gradle.
Étendre ensuite aux consommateurs Studio et aux corpus externes avant de qualifier
un changement de comportement ; ce retour court ne les remplace pas.
[Qualification de la composition et limites](../test/benchmarks/reports/intent-capture-pipeline-20261022/README.md).

## Simplification encore nécessaire

Le [contrat de freinage initial](../modules/rgn-engine/tests/reserved_movement_continuation_tests.cpp)
compose préparation native, publication complète sur une table vide et continuation
jusqu'au repos. Le [rejeu sur captures Ground](../test/benchmarks/reports/braking-cohort-pipeline-20261021/README.md)
réussit cette transition, sans intégration automatique du propriétaire hôte.
Ce chaînage C++ ne constitue pas une nouvelle qualification du chaînage Java.

Conserver la portée de chaque plafond : `prepareMovementController.maximumSteps`
est partagé entre les essais de modes d'un contrôleur ;
`reservationRecovery.maximumSteps` borne chaque acteur ;
`StationaryCohortGrant.forecast.maximumSteps` borne tous les membres/ordres du groupe.
Un même entier ne transporte pas la même permission entre ces ports. Un refus de
cohorte peut aussi épuiser les ordres après `noPath`, avant toute prévision du
membre refusé ; ne pas l'attribuer automatiquement au compteur de pas.

La récupération Ground et la publication hôte restent à composer. Le parcours
C++ emprunte plusieurs ressources dont les durées de vie doivent être garanties ;
l'orchestration de capture d'intentions est maintenant décomposée : complexité
cognitive centrale de 12 contre 47, étapes de 7/19/8 dans le même propriétaire.
Poursuivre la simplification de la publication hôte sous ses contrats et avec les
consommateurs réels, en préservant grants explicites, quotas cumulés, observations
et publication atomique.

Le quota d'ordres compte les essais effectivement visités. Un `noPath` ordinaire
sur un préfixe réutilisable exclut toutes ses permutations suffixes : le noyau
les saute, sans recopier ce raisonnement dans C ou Java. Un refus de ressource,
de source ou de contrôle reste final ; un certificat collectif négatif ne prouve
pas qu'un préfixe plus court est impossible. La préparation sérielle peut encore
exclure des mouvements simultanés faisables. [Contrat et preuves](stationary_cohort_preparation.md).
