# Stratégie et décisions de développement

Consolidation du **19 octobre 2026**. Ce document porte les décisions et objectifs,
pas un journal de livraison. [tickets.md](tickets.md) est l'état courant,
[remaining.md](remaining.md) les actions, [debt.md](debt.md) les diagnostics.
[Passation et commandes](docs/HANDOFF.md).

Règle permanente : hard coding métier interdit, choix utilisateur transmis sous contrat, défauts omis issus du schéma partagé. Cinq défauts C++ du follower migrés et fabrique Java d’arrivée centralisée ; schéma/audit16, follower3, mouvement12/12 et Gradle FFM passent. [Défauts du follower sous contrat](test/benchmarks/reports/follower-config-source-20261012/README.md). Préréglages/fallbacks Studio et classification des coefficients techniques de suivi restent à migrer/vérifier dans leurs propriétaires ; aucune qualification globale.

## Ordre d'exécution actuel

Cycle de vie du contrôleur séparé sous son contrat existant : sept méthodes déplacées, 15 corps conservés ; garde CMake de 600 lignes rétabli sans exception. Validation/commandes restent dans le noyau ; aucun détour géométrique livré par cette extraction. [Cycle de vie et garde CMake](test/benchmarks/reports/controller-lifecycle-build-20261018/README.md).

Qualification de tous les tests Studio du15octobre :110/110 enregistrés et24scènes Windows GCC13 Release,plus baseline164 ; aucun échec/skip ni délai modifié,desktop compilé, sans session GUI interactive. [Quatre catégories](test/benchmarks/reports/studio-reservation-timing-20261015/README.md). Ce passage complet précède le lot courant ciblé77/13Studio ; les nouvelles mesures natives sont détaillées ci-dessous.

Le port Java CBS et ses consommateurs possèdent leurs entrées explicites dans
la carte des packages ; les dépendances inverses restent refusées. Le transport
partagé garde la durée de vie du ledger et ne recopie aucun algorithme natif.
[Garde et qualification](test/benchmarks/reports/java-cbs-transport-20261009/README.md).

Le launcher Studio doit produire son exécutable avec les warnings stricts du
toolchain configuré. Les invariants d’accès emprunté sont explicites, la
publication reste sur le propriétaire et les clés du graphe conservent leur
ordre canonique. Les contrats publics et stratégies natives restent partagés ;
la restauration Windows ne démontre pas SRP globale ni performance.
Les adaptateurs GUI des réglages natifs appartiennent aux panneaux ; les valeurs
de vue restent indépendantes du SDK et des backends. La garde des dépendances
reste stricte, y compris par transitivité ; anciens chemins retirés après
recompilation et contrôle de l'archive. Son résolveur réutilise les préfixes
d'un seul snapshot, suit les liens avant `..` et délègue leur résolution au
système ; aucune observation n'est réutilisée entre audits. Le garde Studio
repasse sous le même délai30s sur WSL, sans retirer de règle ni qualifier
toute l'architecture. [Preuves et limites](test/benchmarks/reports/studio-boundary-resolution-20261018/README.md).
[Frontière CBS qualifiée](test/benchmarks/reports/studio-cbs-panel-boundary-20261009/README.md).
[Qualification bornée](test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Deux refus GCC historiques des fixtures CBS corrigés (copie de boucle et masquage du membre mémoire), rouge/vert conservé, trois layouts et capacité3, CTest de domaine et launcher3/captures inspectées ; seuils inchangés. [Preuve GCC actuelle](test/benchmarks/reports/cbs-fixture-portability-20261006/README.md). Quatre contextes historiques de fixtures CBS corrigés par alias de types de callbacks :12 refus GCC13 Linux reproduits puis corrigés,Clang avant/après et revue stricte inchangée ;CBS/Studio16/16 Windows et16/16 Linux Release. Source de production inchangée,aucun scan global actuel. [Types de callbacks, quatre catégories](test/benchmarks/reports/cbs-callback-type-portability-20261008/README.md).

`IScenePreparer` distingue erreur globale et refus d’acteur du rapport courant.
Un import valide reste éditable ; pas de prévision initiale sur rapport échoué
ni publication de continuation refusée. I/O, tâche, stratégie et publication
restent dans leurs propriétaires, sans branche de fixture ni nouvel algorithme.
[Régression et consommateurs](test/benchmarks/reports/studio-actor-import-20261005/README.md).

La demande du 2 octobre place la migration des identités vers RGN avant la
reprise de PLAN-001. Elle porte sur les contrats et tous leurs consommateurs,
sans modifier les modes ni les quotas. Les archives historiques restent lisibles ;
les captures et l’intégration Foxglove protégée restent intactes.
[Contrat et périmètre](docs/product_identity.md).

Les contrats publics précisent leur propriétaire, validation, unités et ownership.
Les setters enregistrent une configuration ;les consommateurs la valident. Les
points d'entrée de compatibilité ne dupliquent pas le framework ;les identités
protocolaires restent fixes. Garde documentaire182/15 et36 flux C++20/macros
identiques, sans qualification statique globale ni changement comportemental.
[Périmètre validé](test/benchmarks/reports/public-header-contracts-20261007/README.md).

Travail seul sur `main`, une unité validée par commit. Terminer PLAN-001 dans
l'ordre congestion/réservations, incrémental/champs, formations/CBS, GPU ;
appliquer ARCH-001 dans chaque lot. La consigne historique « architecture avant
toute fonctionnalité » est remplacée par cet ordre. Ne pas rouvrir une équipe.

Objectif actif demandé le 17 octobre : conclure `remaining.md` par unités
cohérentes validées, avec commits sur `main` et pushes réguliers. Une case ne
se ferme que sur son contrat et ses preuves ; une hypothèse rejetée reste
documentée sans devenir un correctif livré. Conserver l’ordre des chantiers,
les paramètres utilisateur, les anciens consommateurs et les limites acceptées.

La projection géométrique du suivi est commune, indépendante de l'acceptation
finale : le rayon ne sélectionne plus une projection grossière. Les deux corpus
Recast et l'escalier transformé passent aux quotas conservés, ainsi que 375/375
fonctionnels Linux et Java FFM/publication. La prévision physique reste commune
aux modes optimisés : la courbure géométrique ne certifie pas la réponse filtrée.
Les 21 contrats de benchmark séparés passent ; les mesures comparées et refus
temporels historiques restent ouverts. Les contacts, mutations et modèles
physiques exigent encore leurs contrats propres. La migration
fige les identités numériques intégrées ; le hash des noms applicatifs reste inchangé.
[Qualification et limites](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).

La validation des autres cartes Studio utilise le même runner et les oracles
existants. Le témoin natif de conflit est conservé pour l'admission commune des
affectations configurées, sans recopier CBS ni masquer les erreurs de capacité.
Douze scènes coordonnées passent ; huit grands graphes fins Volume restent
refusés au quota. Un mode ordinaire explicitement choisi ne qualifie pas la
capacité du graphe fin. [Preuves](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

La sélection CBS physique est composée explicitement derrière un concept
statique : aucune allocation de callback ou dispatch virtuel dans le choix.
L'admission des bornes racine/enfants est commune ; le moteur ne connaît que
les contrats de domaine et de sélection. MAPF topologique conserve ses propres
sémantiques. Moteur 39 → 22 ; la préparation se découpe par phases sous le
contrat de transaction existant, sans changer les budgets.
La préparation compose des contrats de valeur : fenêtre/horizon (3/13),
étendue/leases de sortie (5/5), scratch possédé/copie standard (3/1/4) et
certificat des extrémités fixes (12). Le contrôle d'occupation dépend du concept
`CbsOccupancyOracle` : parcours physique (8) et diagnostic consommateur (3)
distincts, callbacks/vues empruntés, aucune allocation supplémentaire.
La capacité retenue est une valeur PMR non copiable : identités possédées,
comptage des tiers/caps partagé, calcul 6 ; snapshot et verrou restent empruntés.
La capture des indices possède conteneurs/bornes PMR mais emprunte les points ;
ordre, identités et charges du builder partagé conservés, calcul 6.
Les contacts des paires séparent géométrie, premier contact/témoin sous contrats,
diagnostic (1) et enrichissement positif (2), sans copie du kernel continu.
L'admission des départs est un service sous contrats ordinaire/route imposée,
acceptation injectée et kernel partagé (10). Le repos physique est partagé avec
le mode prioritaire sans modifier son admission collective.
Travail, arrivée physique et capacité des nœuds satisfont des contrats
consommés par le contexte commun ; services synchrones sans allocation, ordre
configuré/appelant/hôte/quota conservé, aucune copie de l’algorithme.
La composition mémoire stable possède ledger local, propriétaire partagé et
ressources ; le pic PMR appartient au framework, sans dépendance métier.
Complexité de préparation 125 → 11.
Scratch et leases restent vivants jusqu'au contrôle final ; la publication
reste dans l'orchestrateur existant. Un certificat de buts fixes n'impose pas
ces buts aux catalogues à région variable et ne certifie pas les mouvements.
A11 est intégré dans ce périmètre ; ARCH-001 et l’audit transversal restent ouverts.
[Composition mémoire et caractérisation](test/benchmarks/reports/cbs-memory-composition-20261003/README.md).
Le retour optional du mode prioritaire conserve directement son type ; ce
correctif LINT-002 ne change ni stratégie ni ordre de validation. Son code
généré diffère ; contrats, catalogues et comparatif sont rejoués séparément.
[Preuve locale](test/benchmarks/reports/prepared-optional-return-20261003/README.md).
[Services de paires](test/benchmarks/reports/cbs-pair-contact-20261003/README.md).
[Capacité retenue](test/benchmarks/reports/cbs-retained-capacity-20261003/README.md).
[Capture des indices](test/benchmarks/reports/cbs-trajectory-capture-20261003/README.md).
[Occupation et diagnostics](test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md).
[Extrémités fixes](test/benchmarks/reports/cbs-fixed-endpoints-20261003/README.md).
[Matérialisation](test/benchmarks/reports/cbs-output-payload-20261003/README.md).
[Admission de sortie](test/benchmarks/reports/cbs-output-admission-20261003/README.md).
[Sources et critères CBS](docs/cbs_scalability.md) : les dix profils attribuent
toutes les charges, avec quatre originaux et six variantes reproduits sans
instrumentation. Matching disjoint et deux sélecteurs d’impact sont rejetés :
aucun 24 résolu, surcoût ou nouveau refus à 12. Les comptes ne mesurent pas le temps
CPU ; aucun gain ni progrès des huit cas à 24 annoncé.
[Mesures retenues](test/benchmarks/reports/cbs-work-profile-20261003/README.md).
[Essais et contrats finis](test/benchmarks/reports/cbs-impact-experiments-20261003/README.md).
[Phase temporelle](test/benchmarks/reports/cbs-time-domain-20261003/README.md).
[Décision et preuves](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
Les replays Studio Volume coûteux s'exécutent seuls dans CTest, tout en
conservant les autres workers du scope : ressources de validation explicites,
sans augmenter les timeouts ni réduire la charge. `coordination-maps` passe
6/6 à deux workers ; [preuve](test/benchmarks/reports/studio-volume-isolation-20261003/README.md).
Les limites de ressources des comparatifs sont décimales exactes ; l'égalité
fonctionnelle conserve le texte brut, les politiques de timing restent
séparées. [Contrat de précision](test/benchmarks/reports/resource-integer-guard-20261003/README.md).

Les anciens lots sont rejoués sur b89937cf : 400/400 CTest Linux x86_64
(379 fonctionnels, 21 benchmarks), outillage et Java/publication locale passent.
Les 396 anciens tests et leurs timeouts sont conservés. Les quatre catalogues
archivés vérifient deux arrivées à 12 et deux refus à 24 ; l'objet CBS antérieur
aux captures reproduit exactement les métriques actuelles. Les écarts face à
Windows ARM64 et la cause des anomalies d'horloge restent sous REG-002 ; aucune
conformité architecturale globale déduite des passes.
[Qualification datée b89937cf](test/benchmarks/reports/historical-replay-20261003/README.md).

Les adaptations des régions d’arrivée réservées et réactives partagent le
contrat natif `motion/control/arrival/controller.h` et son implémentation propriétaire ;
aucun header de feature ajouté à plat parmi les primitives du contrôle.
[Propriété vérifiée](test/benchmarks/reports/arrival-controller-package-20261017/README.md).

Guidance stationnaire composée dans Studio sous permission distincte, désactivée par défaut : contrats privés de sélection et de préparation, terrain/corps retenus, quota de préparation et publication atomique partagés. 84 replays Windows et 12 rôles Linux ; mode1 original40→64 fins observées, inversé33→44, rotation25→44 ; événements et verdicts failed conservés. 48 variantes, neuf refus généraux, douze refus de coûts/direction et quatre révocations finales ; neuf contrats finaux sur chaque plateforme, GCC/Clang et sanitaires partiels passent. Les 21 anciens contrats de benchmark passent sur des exécutables identiques au parent reconstruit aux mêmes options. Aucun gain CPU, pic RSS ou progrès universel revendiqué. [Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md) ABI1.131/561 exports ; capacité de sortie issue du registre natif. Passages étroits du proposant stationnaire sous contrat commun : coins puis sorties de paires après noPath, quotas cumulés et graphes libérés séquentiellement. 72 variantes nouvelles et 216 détours, 144 cas C/Java identiques sur Windows/Linux ; 57 contrats puis 15 finaux par plateforme, FFM/publication, revue stricte et sanitaires partiels. Douze grands replays sûrs : mode9 tourné26→40 fins observées,24 non terminés ; cinq autres configurations identiques. 72 anciens rejeux identiques ;21 exécutables de benchmarks identiques, preuves réutilisées par identité. Checkpoint du cas amélioré99 612→250 024octets, sans gain CPU ni pic RSS revendiqué. [Passages, cinq catégories et limites](test/benchmarks/reports/stationary-narrow-passages-20261018/README.md). [Sortie admise héritée](test/benchmarks/reports/stationary-owned-output-20261018/README.md) Le proposant natif reste partagé C++/C/Java ; les coûts/états cinématiques non représentés sont refusés avant freinage. Le quota géométrique couvre proposition et fitting par plan ; le support installé est sans recherche et borné par les corps retenus. Ledgers par propriétaire et destruction après les swaps, sans plafond global de scène.

Point de reprise PLAN-001 au 19 octobre : CBS borné livré dans le [périmètre accepté](docs/cbs_delivery_scope.md), contrats exacts et refus conservés. Composition initiale placement/réservations livrée dans son périmètre fini : 16 cohortes de quatre par plateforme, 64 arrivées Windows et 64 Linux, plus quatre reprises/16arrivées par plateforme avec des membres déjà arrivés gardés immobiles ; le catalogue conserve la place et sa précision. Contrats initiaux77 puis consommateurs finaux15 par plateforme, FFM/publication locale et trois unités strictes passent ; noyau et ABI inchangés. [Composition et limites](test/benchmarks/reports/ground-initial-reservations-20261018/README.md). Le diagnostic antérieur conserve 72 démarrages Linux sans trajet collectif admis et 264 alternatives refusées à la reconstruction géométrique ; ses preuves de paires concernent les anciennes routes fixes. Le correctif Ground sous contrat commun de propositions finies permet maintenant neuf replays sûrs par plateforme Windows/Linux, 96/96 arrivées et 82 296 contrôles natifs des tubes chacune : six variantes à huit agents et trois périmétriques à seize. Les plafonds sont inchangés ; les trois grilles à seize refusent à 1M contrôles, les six cas à 64 restent refusés (préparation du catalogue ou placement). 79 contrats par plateforme et Java/publication passent ; onze benchmarks modifiés requalifiés, dix identiques par SHA-256, quatre profils sans perte/inconnu et faits conservés. Contacts continus intégrés depuis les primitives et les deux rayons : 10 787 cas rationnels sans écart et 120 000 tangences sans perte ; 105 contrats Windows et 105 Linux, FFM/publication, 324 variantes mixtes C11/Java et MAPF public corrigé. Les 18 scènes Ground par plateforme conservent 96 arrivées, 82 296 checks de tubes et 27 rapports identiques hors CPU ; les huit catalogues CBS bornés conservent 192 arrivées par plateforme. Deux benchmarks modifiés requalifiés, 19 identiques, quatre comparatifs réels et quatre profils passants ; préparation +1,4 à +4,3 % sous les gardes conservés. [Cinq catégories et limites](test/benchmarks/reports/continuous-contacts-20261018/README.md). Lecture logique des points intégrée sous contrat de valeur empruntée, sans contiguïté promise : 105 contrats par plateforme et FFM/publication, 27 rapports Ground identiques hors CPU et huit catalogues bornés par plateforme ; 21 entrées de benchmarks (20 identiques, une requalifiée), quatre préparations contrôlées et quatre profils passent. [Qualification et limites](test/benchmarks/reports/logical-point-read-20261018/README.md). Prévisions ordinaires compactes qualifiées dans les catalogues Engine/Studio : mêmes primitives et points logiques, propriétaire PMR et pic ancien/nouveau ; préparation périmétrique16 :2838080→2583488octets (−8,97%), index+8octets. Après105contrats initiaux puis29consommateurs,31contrats finaux et FFM/publication passent par plateforme. Par plateforme :18Ground/96arrivées/82296checks de tubes,27rapports ne changeant que sur deux compteurs audités et huit catalogues bornés/192arrivées sûres.21benchmarks :19identiques, deux remesurés ; quatre comparatifs réels et quatre profils passants, sans gain CPU global revendiqué. [Contrats, mesures et limites](test/benchmarks/reports/owned-forecast-points-20261018/README.md). Lecture de position partagée qualifiée sans courbure inutilisée dans la projection : 107 contrats Windows et 107 Linux, FFM/publication, 425280 échantillons complets identiques bit à bit et 288000 lectures partielles vérifiées. Par plateforme, 27 rapports Ground identiques hors temps, tous compteurs mémoire inclus, 96 arrivées et 82296 checks de tubes ; huit catalogues bornés/192 arrivées conservés. Les 21 anciens contrats/comparatifs sur clients recompilés, quatre mesures réelles, quatre profils et sanitaires ciblés passent. [Contrat, mesures et limites](test/benchmarks/reports/trajectory-position-read-20261019/README.md). Refus de préparation des trois grilles à 64 attribués au quota logique de points : prévision suivante ramenée à 136/638/110 pas, pic admis inférieur à 4 Mo sous 64 Mio, aucun état CBS. Les 18 rapports initiaux restent identiques hors temps ; les périmètres à 64 refusent au placement et les grilles à 16 au quota de travail CBS. [Trace, contrats et limites](test/benchmarks/reports/catalogue-point-admission-20261019/README.md). Détours après refus ordinaire noPath corrigés sous le contrat existant :54 variantes natives,107 contrats par plateforme et FFM/publication,21 contrats/comparatifs et quatre profils sans perte/inconnu. Les24 capsules conservent20 navigations et24 audits sûrs par plateforme, sans arrivée perdue ; les27 rapports Ground sont identiques hors temps,96 arrivées/82296 tubes et huit catalogues bornés/192 arrivées conservés. Quatre observations après alerte atteignent32 états terminaux, tous dans les régions courantes, avec28 événements d’arrivée et quatre verdicts failed conservés. Le coin dédié n’est rejoué qu’en C++ ; sa parité spécifique C/Java reste sous ARCH-001/PLAN-001. [Contrats, diagnostics et limites](test/benchmarks/reports/ground-terrain-detours-20261019/README.md). Arrondi cinématique corrigé sous la même borne exacte, identité du pas publié conservée : 150 variantes, oracle rationnel GCC/Clang 116 362 cas sans écart,109 contrats par plateforme et FFM/publication passent. Les24 capsules gardent20 navigations/24 audits sûrs et les quatre échecs lents ; refus numériques et temporisés supprimés dans ces quatre cas. Ground conserve96 arrivées/82 296 checks de tubes par plateforme ;12/27 rapports changent sur la géométrie et trois mesures dynamiques, écart maximal 0,279 mm par coordonnée, autres faits/coûts/ressources identiques. Huit catalogues bornés/192 arrivées,21 contrats/comparatifs et quatre profils passent ;32 fins tardives/28 événements conservés, sans succès perdu ni gain CPU global revendiqué. [Arrondi, contrats et limites](test/benchmarks/reports/kinematic-affine-rounding-20261019/README.md). Diagnostic séparé : les quatre identités lentes exécutent l’évitement local, sans CBS ; deux catalogues explicitement coordonnés sont indépendamment prouvés sans solution dans leur fenêtre de départ de 1,67 s. Le prototype coopératif à six directions passe les24 capsules Linux/192 arrivées, sans perte historique ; capture seule20/24, directions alternées18/24 avec16arrivées perdues. Prototype antérieur, remplacé par le lot coopératif qualifié ci-dessous. [Causes, ablations et limites](test/benchmarks/reports/ground-queue-causality-20261019/README.md). Propriétaire des captures extrait :110 contrats Windows et110 Linux, FFM/publication, 16 frontières mémoire exactes conservées et 48 rapports capsules identiques hors temps ; 21 contrats/comparatifs protégés passent après reprise ciblée d’un résultat inconclusif conservé. La variante privée à deux captures tardives garde 24/24 capsules Linux/192 arrivées. Les trois anciens refus au pas601 sont conservés dans le [diagnostic des captures](test/benchmarks/reports/intent-controller-capture-20261019/README.md). Réponse réactive partielle corrigée sous un contrat pur commun, sans réglage ajouté :432 variantes,111 contrats par plateforme puis quatre finaux,FFM/publication,18/18 scènes proches et72 arrivées par plateforme ; trois anciens flux passent au pas599. Les24 capsules gardent20 navigations/24 audits sûrs, quatre refus lents au pas582 et aucun succès perdu. Ground garde27 rapports identiques hors CPU à sa référence par plateforme,96 arrivées/82296 tubes ; huit catalogues bornés/192 arrivées conservés. Les21 contrats/comparatifs et quatre profils passent, sans gain CPU global revendiqué. Les écarts multiplateformes Ground et la parité spécifique des432 variantes C/Java restent ouverts. [Contrat, cinq catégories et limites](test/benchmarks/reports/ground-reactive-response-20261019/README.md). Coopération locale intégrée après admission du groupe ordinaire complet : journal des conflits initiaux, deux captures sources tardives par paire, certification commune et remplacement atomique ; un partenaire fixe ou sans capture ne supprime plus les essais suivants. 88 scénarios transactionnels, 113 contrats Windows et 113 Linux avec FFM/publication ; par plateforme, 24/24 capsules historiques et 192 arrivées (quatre anciens refus lents résolus), 36/36 capsules maintenues et 288 arrivées, 48/48 variantes sur trois cartes et 288 arrivées sans succès individuel perdu. 32 frontières mémoire inchangées ; Ground conserve 27 rapports hors CPU, 96 arrivées et 82 296 contrôles de tubes, ainsi que huit catalogues CBS bornés/192 arrivées par plateforme. Ce périmètre fini ne prouve ni progression universelle ni gain CPU global ; la coopération relève de l’évitement local, sans recherche CBS supplémentaire. [Transaction, cinq catégories et limites](test/benchmarks/reports/ground-cooperative-transaction-20261019/README.md). Grands flux rejoués sur le lot livré d74fbc0f : 27 scènes Linux/54 exécutions sûres, 18/27 navigations par rôle et 18 succès préservés, neuf refus maintenus. Diagnostic distinct à 1800 pas sur le passage inversé : 24 arrivées/26 fins observées contre 27/27, mais quatre arrivées et cinq fins individuelles perdues ; garde de progression rouge, verdicts failed conservés. Réservations désactivées et aucun épuisement local de quota dans les neuf refus. [Contre-exemple, quatre catégories et limites](test/benchmarks/reports/ground-historical-cooperation-20261019/README.md). Ablation privée confirmée : retirer uniquement l’étape coopérative, en gardant journal et services partagés, retrouve tous les faits natifs par acteur du parent hors CPU et ses 24 arrivées/26 fins ; le groupe reste failed. [Causalité isolée et limites](test/benchmarks/reports/ground-cooperation-order-ablation-20261019/README.md). Entrée du rollout préservée sous contrat privé partagé : mode restauré avant moniteur/curseurs, O(1) sans allocation ni mémoire retenue ajoutée. 104 scénarios natifs, 32 frontières de quota identiques, 113 contrats Windows et 113 Linux avec Java/FFM/publication ; par plateforme, 108 replays/768 arrivées et Ground 27 rapports hors CPU/96 arrivées/82 296 contrôles de tubes conservés, plus huit catalogues CBS bornés/192 arrivées. Les 21 contrats/comparatifs et quatre profils sans perte/inconnu passent, sans gain CPU global revendiqué. [Cinq catégories et limites](test/benchmarks/reports/ground-rollout-input-20261019/README.md). Les critères locaux de vitesse/checkpoint restent non qualifiés comme correction générale ; restauration totale exclue après pertes individuelles. [Contre-exemples](test/benchmarks/reports/ground-cooperation-merit-20261019/README.md). Pic de préparation après admission partielle corrigé : régression rouge sur référence, cinq contrats Windows et cinq Linux, quatre variantes de stockage par plateforme ; 18 refus initiaux conservent tous leurs faits hors CPU sauf deux pics corrigés. Audit : six premières alertes avant toute arrivée, trois après 18–23 ; guidance jamais exécutée dans les 18 activations refusées. Témoin géométrique compact vérifié sur 162 variantes ; la déduplication privée des snapshots ne suffit pas au plafond inchangé. [Cinq catégories, refus et limites](test/benchmarks/reports/ground-recovery-capabilities-20261019/README.md). Observations Studio allégées après préparation : samples de corridor bruts libérés, points/topologie/diagnostics et plans complets indépendants conservés ; préparation32 −16,48 à −17,51 %, heap Massif sur deux scènes environ −4 %. Trois contre-flux64 avec placement explicitement activé admettent64 routes sous2Mio, pic1805312octets ; leurs replays1800pas restent sûrs mais failed. Par plateforme :108 replays/768arrivées, Ground96arrivées/82296tubes et huit catalogues bornés/192arrivées préservés, écarts limités aux baisses de mémoire prévues ; bindings/FFM/publication et corpus Recast édité/inversé passent. [Cinq catégories, mesures et refus](test/benchmarks/reports/ground-route-observation-20261019/README.md). Aucun gain CPU global ni passage global Studio annoncé. Prime Studio requalifiée : l’assertion confondait calcul à froid et prévision conservée ; décision/statuts et états physiques vérifiés séparément,16 paires/32 mutations et huit contrats par plateforme. [Contrat et limites](test/benchmarks/reports/studio-prime-decision-20261019/README.md). Attente Studio à échéance choisie par le propriétaire : stopping passe en62,70s Windows/38,83s Linux sous180s, neuf contrats par plateforme ; 14 anciens rapports complets identiques hors durées, profil CPU final sans perte/inconnu. [Complétion et limites](test/benchmarks/reports/studio-intent-completion-20261019/README.md). Aucun algorithme, défaut ou budget natif modifié ; pas de qualification globale Studio. Le prototype compact privé reste exclu ; le témoin à rayon0,2 ne prouve pas la faisabilité des six grands groupes réels à rayon0,3. Guidance : routage indépendant explicitement choisi sous `arrival_placement.guidance_routing`, omission/null compatible, capture fine source conservée ; schéma5 et migration de cadence4 préservés. Treize contrats ciblés puis deux renforcés passent par plateforme, desktop Windows et six contrôles GUI stricts passent ; sept contrôles stricts sur huit, complexité31>25 du codec de formations reproduite sur référence et conservée. Par plateforme :108 replays/768arrivées,27 rapports Ground/96arrivées et huit catalogues bornés/192arrivées inchangés hors durées et numéro de schéma. Six demandes héritées et six indépendantes sûres : retour23→44fins, mélange28→43, aucune réussite individuelle perdue ; tous les grands verdicts restent failed. Noyau/ABI/défauts/plafonds inchangés, aucun gain CPU global ni passage GUI interactif revendiqué. [Contrats, cinq catégories et limites](test/benchmarks/reports/studio-guidance-routing-20261019/README.md). Observation native prolongée sous les mêmes plafonds : six replays sûrs par plateforme, préfixes individuels et premières alertes conservés, rapports Windows/Linux identiques hors durées. Avec finalisation explicite, aller64fins au pas1677 et retour64au pas1840 (30,67s) ; les 20 non-terminaux à30s au retour n'étaient pas tous bloqués. Mélange à60s :46fins/18actifs stalled/15hors région. Les16acteurs au repos ont chacun une proposition spatiale native, sans certificat collectif. Profil49Hz sans perte/inconnu : prévision d'arrêt65,9% inclusifs, amélioration par paire23,4%, sans gain CPU revendiqué ; essai99Hz avec pertes exclu. [Diagnostic, cinq catégories et limites](test/benchmarks/reports/ground-guidance-dependencies-20261019/README.md). Transaction atomique généralisée sous contrat emprunté commun : 72 variantes de sous-groupes, 84 appels historiques par paire identiques bit à bit, quatre revues strictes et sanitaires ciblés passants. Par plateforme : 41 contrats consommateurs et Java/publication, 108 replays/768 arrivées, 27 rapports Ground/96 arrivées, huit catalogues bornés/192 arrivées et six grands replays/124 événements conservés hors durées. Vingt exécutables de benchmarks identiques et avoidance requalifié sous les gardes conservés ; profil49Hz sans perte/inconnu, aucun gain CPU revendiqué. Ce socle ne choisit aucun nouveau mouvement collectif et ne clôt aucun refus. [Contrat, cinq catégories et limites](test/benchmarks/reports/intent-subgroup-transaction-20261019/README.md). Diagnostic privé de coordination : partenaires libres ou seulement stalled résolvent le mélange mais régressent sur l'aller ; variantes exclues. Une phase ouverte au blocage collectif puis conservée donne64 terminaux sur aller/retour/mélange (1677/1840/1849pas), événements et premières alertes préservés, trois audits sûrs et observateur natif64au repos dans les régions d'origine. Profil49Hz sans perte/inconnu, aucune qualification CPU comparative. Montage Linux mono-monde avec état statique explicitement exclu du produit. [Ablations, cinq catégories et limites](test/benchmarks/reports/ground-subgroup-coordination-20261019/README.md). La phase possédée candidate et la recherche de dépendances sont retirées des sources après qualification étendue rouge : six grands replays sûrs par plateforme, trois finalisations64/64, mais le mélange sans finalisation passe46→58terminaux en perdant une ancienne fin individuelle ; la restriction aux partenaires stalled perd sept fins et reste exclue. 108replays/768arrivées,27rapports Ground/96arrivées et huit catalogues bornés/192arrivées sont conservés par plateforme, hors durées et huit octets de contexte audités ; contrats ciblés/41consommateurs/Java et revues strictes passent dans ce périmètre candidat, sans autoriser son intégration. Instantané natif : cible fine libre mais route restante traversant un corps garé, deux jeux voisins d'environ0,133mm ; le mérite de projection locale ne prouve pas l'accessibilité restante. [Contre-exemple, retrait et limites](test/benchmarks/reports/ground-owned-recovery-20261019/README.md). Prochaine action : prouver un détour faisable autour des occupations fixes sur l'instantané, puis qualifier une réparation de route sous contrats partagés de requête/exécution ; préserver les corps garés, régions, permissions, plafonds et réussites individuelles, sans nouvel ajustement de commandes par identité de scène. Respecter la tentative de guidance unique par propriétaire, sans relance aveugle ni renouvellement caché de budget. Préserver corps garés, réussites individuelles, ordres et plafonds. Les neuf refus locaux restent ouverts ; PLAN-001/ARCH-001 restent partiels. La parité dédiée des scénarios coopératifs publics reste à qualifier sous ARCH-001/PLAN-001. Modèles pilotés/actions et admission mémoire transversale restent partiels. La suppression affine avant délai est exclue après contre-exemple natif ; les séries de bits sont exclues pour leur coût de lecture. [Prototypes et limites](test/benchmarks/reports/forecast-representation-20261018/README.md). Aucun quota logique réinterprété ; les refus à seize/64 restent ouverts. [Détours et limites](test/benchmarks/reports/ground-policy-detours-20261018/README.md). Les previews de 64 routes fixes restent refusés ; les relances privées régressives restent exclues. [Freinage, cinq catégories et limites](test/benchmarks/reports/ground-occupation-recovery-20261018/README.md) Les passages étroits sont livrés dans leur périmètre fini, sans clôture de Ground. Capsules lentes, grandes réservations, topologies C/Java à huit, corps mixtes/inclinés et physique hôte restent ouverts ; puis incrémental/fields, formations et GPU. Huit grands optimums CBS exacts hors critères de clôture. [Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md)
[Cinq catégories et limites](test/benchmarks/reports/cbs-route-support-20261004/README.md).

Collecteur de preuves, normalisation et sélection unaire sont des responsabilités
distinctes sous contrats. Le domaine relatif compose ces services ; le moteur
commun fige les contraintes/options à l’admission et conserve le plancher parent.
Chaque réduction stricte recommence le matching depuis l’objectif unaire actuel.
Les preuves sont empruntées sur un snapshot immuable et une fenêtre validée ;
1 024 octets de stack, aucun callback/indice alloué ou conservé. Cette réduction
de domaines ne certifie ni faisabilité globale ni optimalité hors catalogue.
Le général, les budgets, les modes/identités ABI et les consommateurs C/Java/Studio
restent partagés ; aucun algorithme Java ajouté. Les allocations PMR du cache
compact gardent les charges et la capacité ; les coûts conservent tous leurs bits.

Les essais différés restent rejetés avec régression permanente rouge/verte ;
les refus historiques d’impact, parcours, complétions, caches, partitions,
relaxation et égalités restent archivés. Ne pas réintroduire ces changements sans
nouvelle preuve ; conserver workloads, seuils et objectif exact.
[Refus différés](test/benchmarks/reports/cbs-lazy-bound-rejected-20261004/README.md),
[phases](test/benchmarks/reports/cbs-chronological-contact-20261004/README.md),
[lecture partagée](test/benchmarks/reports/cbs-shared-probe-20261004/README.md),
[parcours/complétions](test/benchmarks/reports/cbs-completion-experiments-20261003/README.md),
[partitions/caches](test/benchmarks/reports/cbs-cache-experiments-20261003/README.md),
[oracles larges](test/benchmarks/reports/cbs-wide-catalogs-20261003/README.md),
[relaxation](test/benchmarks/reports/cbs-fractional-bound-20261003/README.md),
[égalités](test/benchmarks/reports/cbs-priority-experiments-20261004/README.md).
Puis traiter les blocages de foule et les autres limites des quatre lots selon
le suivi actif. Aucun ancien rejeu ne qualifie globalement l’architecture actuelle.

## Décisions acquises à conserver

- Contrat explicite, orchestration et implémentation séparées ; une unité par
  stratégie sélectionnable, catalogue typé et primitives communes.
- Les hôtes fournissent géométrie, observations, capacités et exécution physique ;
  le natif reste générique. Java transporte les contrats, sans algorithme recopié.
- Congestion guide les coûts ; la certification physique autorise un mouvement.
  Avoidance locale, réservations, CBS et formations ont des responsabilités distinctes.
- LPA*/D* Lite gardent leurs politiques séparées et un moteur de réparation partagé.
  Vulkan calcule les champs Bellman–Ford ; ni build terrain ni réparation GPU livrés.
- Les replans et publications utilisent snapshots/révisions, budgets et ownership
  communs. Une erreur ne publie pas de groupe partiel.
- Studio GUI/headless partage le runner. Une arrivée ne certifie pas une physique
  hôte arbitraire ; garder les statuts de simulation et les audits de corps.
- Les alternatives CBS tiennent compte des corps de départ/but ; ne pas confondre
  pression de coût et certificat de collision. La fusion expérimentale des
  branchements est rejetée ([preuve](test/benchmarks/reports/cbs-occupancy-20261002/README.md)).

## Portée des objectifs ci-dessous

Les sections suivantes conservent les choix de conception, objectifs de qualité,
mesure et sources. Les formulations « doit », « cible » et les budgets p95 sont
des **exigences**, pas des capacités universelles déjà certifiées. Consulter
la carte des frameworks pour l'implémentation actuelle et la dette pour les écarts.
Les chiffres de performance historiques appartiennent aux rapports versionnés.

## Ambition

Pour les familles appelées à accueillir beaucoup d'algorithmes, séparer le contrat,
le catalogue et les implémentations. Les choix intégrés utilisent un dispatch
immuable indexé par des IDs explicites ; les extensions hôtes gardent leurs
registres retenus et callbacks existants. Les primitives, objectifs, budgets et
oracles ne sont pas recopiés par stratégie. Les identités et inscriptions sont
contrôlées jusqu'à C/Java. [Découpage et audit transversal](docs/algorithm_strategies.md).

RGN doit fournir une navigation plus simple à intégrer que les middlewares spécialisés,
sans sacrifier la qualité des chemins, la diversité des domaines ni le passage à l'échelle. Le
produit cible n'est pas « Detour avec davantage d'options » : c'est un kernel qui transforme une
description du monde et d'un agent en un mouvement continu, explicable et directement exécutable.

La comparaison avec Mercuna sert de référence fonctionnelle, pas de preuve automatique de qualité.
Mercuna documente publiquement un Ground hybride quadtree/polymesh, le streaming par invokers, les
reconstructions locales, le pathfinding hiérarchique, les chemins asynchrones, les courbes
polynomiales, le look-ahead, l'évitement et les mises à jour de chemins. Leurs algorithmes internes,
leurs budgets exacts et leur pipeline de QA ne sont pas publics. Nous devons donc mesurer nos propres
résultats au lieu de prétendre à une parité invérifiable.

## Décision structurante : cinq pipelines propriétaires

| Package | Transformation | Responsabilités exclusives |
|---|---|---|
| `world` | données hôte → snapshot spatial | géométrie normalisée, chunks, index spatiaux, obstacles, révisions, zones sales |
| `navigation` | snapshot + forme d'agent → données navigables | Ground, Surface, SVO, régions, tuiles, LOD, portails, links automatiques |
| `planning` | données navigables + politique → corridor | recherche, hiérarchie, coûts, filtres, funnel/string-pulling, multi-domain |
| `motion` | corridor + capacités → plan de mouvement | splines, vitesse, courbure, look-ahead, transitions, steering, avoidance, recovery |
| `engine` | requête produit → lifecycle atomique | sessions, jobs, cache, streaming, publication, diagnostics, façade et ABI |

Les forks Recast/Detour et les stockages SVO sont des backends de `navigation`, pas des couches du
produit. `bindings/java` transporte les contrats et possède les ressources natives.
L’hôte capture le monde, fournit les observations physiques et applique les commandes natives.
Le SDK Java reste un binding maintenu, indépendant des intégrations applicatives.
Java et les applications hôtes ne doivent jamais réimplémenter une recherche, une trajectoire générique ou un
état de progression déjà connu du kernel.

La dépendance autorisée suit strictement le flux :

```text
world -> navigation -> planning -> motion -> engine -> ABI/bindings/platform
```

Une interface partagée descend dans le package qui possède son sens. Aucun `common`, `utils` ou
`internal` global ne peut devenir une frontière implicite. Les utilitaires numériques restent près
de leur algorithme, sauf lorsqu'au moins deux pipelines partagent réellement le même contrat.

## Les quatre représentations d'une route

La conception distingue quatre rôles (les noms ci-dessous sont conceptuels ;
les contrats livrés sont recensés dans docs/frameworks.md) :

1. `NavigationCorridor` : polygones, portails, clearance, domaines et transitions ordonnés.
2. `GeometricPath` : coins issus du funnel/string-pulling, toujours contenu dans le corridor.
3. `MotionPlan` : courbes continues, enveloppe de vitesse et actions physiques explicites.
4. `MotionCommand` : direction, facing, vitesse et action à appliquer pendant la frame courante.

Les échantillons de rasterisation et les croisements de chaque polygone sont des diagnostics. Ils ne
doivent piloter ni le joueur ni le rendu `medium`. Cette séparation reproduit le principe visible
dans Mercuna : la recherche trouve un chemin, puis une courbe lissée est produite et suivie.


## Invariant produit : mouvement toujours naturel

Un chemin techniquement valide mais visuellement robotique est un échec. Toute route publiée pour
exécution doit sembler fluide, intentionnelle et prévisible pour un observateur : pas de zigzag issu
de la tessellation, pas de mini-boucle, pas de demi-tour sans gain réel, pas de rotation brutale vers
un point trop proche et pas d'arrêt à chaque waypoint.

Les portions continues visent au minimum une continuité de tangente `C1`; les profils qui le
nécessitent visent une courbure continue `C2` et un jerk borné. Les discontinuités ne sont admises
qu'aux actions physiques explicites (`jump`, `fall`, changement de domaine), avec anticipation avant
l'action et reprise progressive après l'atterrissage. Le chemin le plus court n'est choisi que parmi
les solutions exécutables et naturelles selon la fonction de coût multi-critère.

La caméra suit une cible de look-ahead continue, filtrée dans le temps et distincte de la cible de
déplacement. Elle peut anticiper un virage, mais ne doit ni osciller avec les points du mesh ni
modifier les touches nécessaires au suivi physique.

## Stratégies algorithmiques

### World : traiter moins de géométrie

- snapshots immuables et révisions monotones ;
- partition spatiale indépendante du découpage de l’hôte ;
- hash de géométrie et de configuration par tuile ;
- invalidation des seules tuiles touchées et de leur bordure de raccordement ;
- capture priorisée autour des agents et du corridor prévisionnel ;
- publication coarse-to-fine atomique ;
- stockage compact et coordonnées locales rebasables pour les mondes immenses.

Cette stratégie correspond aux avantages documentés des nav invokers et des reconstructions locales
de Mercuna. Elle permet le facteur de vitesse le plus important : un monde inchangé ne doit provoquer
aucune reconstruction.

### Navigation : une représentation adaptée à chaque domaine

- Ground : polymesh pour la recherche globale, index hiérarchique compact pour les requêtes spatiales
  détaillées, tuiles raccordées par portails stables ;
- Volume : SVO/octree sparse multi-résolution, sans « fly links » entre cellules voisines ;
- Surface : graphe orienté par normales et transitions de domaine explicites ;
- LOD superposés choisis automatiquement selon l'agent et la distance ;
- links Ground générés depuis la géométrie, projetés sur le navmesh final, regroupés et dédupliqués ;
- transitions spéciales conservées comme actions, jamais absorbées par le lissage.

Mercuna documente un Ground hybride quadtree/polymesh et un octree sparse pour la 3D. Nous adoptons
la même séparation de responsabilités, sans imposer la même structure interne lorsque nos mesures
montrent qu'un BV-tree, un quadtree ou une autre hiérarchie est préférable.

### Planning : produire un corridor propre avant de lisser

- A* standard, recherche hiérarchique et recherche cinématique sélectionnées par politique ;
- funnel/string-pulling déterministe par portion continue ;
- suppression des doublons et cycles de coût nul ;
- coûts de hauteur, clearance, transitions et changement de direction configurables ;
- filtres composables, sans constantes métier dispersées ;
- chemins partiels terminés sur le véritable frontier ;
- réparation locale du suffixe après une modification au lieu d'un recalcul global.

Le corridor est l'oracle : une optimisation ou une spline ne peut jamais sortir de son enveloppe.
Une route plus courte n'est pas meilleure si elle ajoute une transition fragile, une rotation inutile
ou une clearance insuffisante.

### Motion : obtenir la qualité visible dans les captures Mercuna

`NavigationTrajectory` devient indépendante du stockage Volume grâce à un contrat
`TrajectoryConstraint`. Les implémentations sont la clearance du corridor Ground, les raycasts SVO,
la projection Surface et, si nécessaire, une combinaison de contraintes.

Les stratégies de courbe sont sélectionnées selon l'agent :

- piéton : Hermite/Bézier corridor-aware avec vitesse limitée par la courbure ;
- animal : tangentes plus longues et virages amples, avec réduction locale près des passages serrés ;
- véhicule : courbe bornée par le rayon de braquage, accélération, freinage et marche arrière ;
- vol : courbe 3D avec pitch, roll anticipation et accélération ;
- jump/fall/transition : segment balistique ou action dédiée entre takeoff et landing exacts.

La validation est adaptative : subdivision selon longueur de corde et erreur de courbe, puis réduction
locale des tangentes si une contrainte est violée. Si le lissage échoue, seul le span concerné revient
à une ligne droite valide ; le chemin complet n'est pas détruit.

La progression utilise la longueur d'arc du `MotionPlan`. Les index du chemin brut, du corridor et du
plan restent séparés. Un jump ne devient terminé que lorsque l'état et la position d'atterrissage le
confirment. Le look-ahead de déplacement et celui de caméra sont exprimés en distance ou en temps,
jamais en « nombre de nodes » dépendant de la densité du mesh.

### Engine : presque rien à faire côté utilisateur

Le workflow public cible est :

```text
engine.world().submit(geometry/change)
engine.createAgent(profile)
engine.navigate(agent, destination)
engine.update(agent, state, dt) -> MotionCommand
```

`navigate` orchestre automatiquement sélection du domaine/LOD, corridor, trajectoire et cache. Les
requêtes sont asynchrones et annulables. La publication est atomique : un ancien plan valide reste
actif jusqu'à ce que son remplacement soit complet. Le C ABI expose des handles opaques et des accès
bulk ; le binding Java ne reconstruit pas les objets point par point lorsque cela peut être évité.

## Comparaison vérifiable avec Mercuna

| Capacité publiquement documentée | RGN actuel | Stratégie retenue |
|---|---|---|
| Ground quadtree + polymesh | polymesh, BV-tree, streaming Ground | mesurer BV-tree/quadtree puis garder l'index le plus compact et rapide |
| courbes polynomiales lisses | trajectoire Volume et Ground continu certifié ; MotionPlan multi-spans/actions exposé C/Java ; suivi raccordé à l’agent Engine | vérifier le naturel en jeu et compléter la présentation des courbes |
| look-ahead temporel | look-ahead natif et hôte partiellement séparés | progression en longueur d'arc, anticipation mouvement/caméra configurables |
| recherche asynchrone | disponible dans Engine | unifier build/query/repair dans le scheduler Engine |
| hiérarchie grande distance | disponible, streaming encore à fiabiliser | portails stables, LOD superposés, réparation de suffixe |
| invokers et rebuild local | Ground stream persistant et zones sales | capture prédictive, priorité agent/corridor, zéro rebuild sur cache hit |
| mise à jour automatique des chemins | invalidation et repath présents | validation de spans puis petit ajustement ou repath borné |
| obstacles stationnaires intégrés | promotion temporaire disponible | lifecycle Engine unique et invalidation locale |
| multi-waypoints | exposé dans Engine/ABI | continuité de trajectoire et append sans arrêt de l'agent |
| ORCA/context steering | les deux existent | composer avoidance et trajectoire dans `motion`, sans modifier le corridor global |
| debug spécialisé | snapshots complets mais trop bruyants | rendu sémantique `low/medium/high` décrit ci-dessous |

Mercuna reconnaît aussi publiquement certaines limites de Surface Navigation, notamment les escaliers,
les liens automatiques et les invokers. Notre architecture multi-domain peut dépasser cette limite si
les transitions restent des contrats communs et si l’hôte fournit correctement ses observations physiques. Cela
reste un objectif à prouver, pas une victoire acquise.

## Audit du kernel actuel

Cet inventaire est fondé sur le code présent dans le dépôt, pas sur l'architecture souhaitée.

| Brique existante | Preuve | Verdict |
|---|---|---|
| politiques de recherche typées, validées et comparables par valeur | [`query_options.h`](native/include/rgn/planning/core/query_options.h) regroupe A*, Theta*, Lazy Theta*, A* cinématique, clearance, post-process, hiérarchie, annulation et deadline | **conserver** : c'est une bonne base de contrat et de cache |
| configuration centralisée | [`navigation_defaults.h`](native/include/rgn/navigation/configuration/navigation_defaults.h) alimente déjà une grande partie des budgets et presets | **renforcer** : finir la migration des tunables encore locaux |
| hiérarchie Volume sparse et mises à jour incrémentales | [`volume_hierarchy.cpp`](native/src/world/hierarchy/volume_hierarchy.cpp) stocke masks de feuilles/enfants et répare les ancêtres modifiés | **conserver l'incrémental**, **refaire le full build** pour éviter les `unordered_set` répétés par niveau |
| snapshots immuables, révisions et clearance mise en cache | [`volume.h`](native/include/rgn/world/volume/volume.h) expose snapshot stable, révision, archive, hiérarchie et statistiques | **conserver** : fondation saine pour jobs asynchrones |
| Ground persistant, tuilé et synchronisable | [`navigation_engine.h`](native/include/rgn/engine/navigation_engine.h) expose stream, LOD, synchronisation et remplacement stable | **renforcer** : l'assemblage aux coutures doit devenir identique au build monolithique |
| Engine asynchrone, prioritaire, annulable et caché | [`navigation_engine_scheduler.cpp`](native/src/engine/navigation_engine_scheduler.cpp) et [`managed_navigation_provider.cpp`](native/src/engine/managed_navigation_provider.cpp) | **conserver** : bonne couche d'orchestration, à couvrir par tests de charge |
| invalidation locale, repath, obstacles temporaires et multi-waypoints | [`navigation_engine_world_updates.cpp`](native/src/engine/navigation_engine_world_updates.cpp) et [`navigation_engine.h`](native/include/rgn/engine/navigation_engine.h) | **conserver le contrat**, **durcir les invariants** et les replays |
| trajectoire Hermite adaptative, collision-checkée, longueur d'arc et courbure | [`navigation_trajectory.cpp`](native/src/motion/trajectory/navigation_trajectory.cpp) | **généraliser** : les mathématiques sont bonnes, la dépendance exclusive à `Volume` ne l'est pas |
| réparation locale bornée avec fallback global | [`navigation_dynamic_replanner.cpp`](native/src/planning/dynamic/navigation_dynamic_replanner.cpp) | **remplacer l'algorithme interne** par une vraie recherche incrémentale si les benchmarks D* Lite/LPA* gagnent ; garder le contrat d'escalade |
| ORCA et context steering | [`local_avoidance.cpp`](native/src/motion/avoidance/local_avoidance.cpp) et [`context_steering.cpp`](native/src/motion/avoidance/context_steering.cpp) | **conserver**, puis composer avec `MotionPlan` au lieu de corriger le corridor global |
| suite de benchmarks multi-domain | [`native/benchmarks`](native/benchmarks) couvre Ground, Volume, trajectoire, streaming, Engine, avoidance et scalabilité | **refaire les scènes et seuils**, pas l'infrastructure : ajouter corpus réel, cold/warm/dirty et contrôles de résultat |

Le kernel a donc une base avancée. Sa dette principale est une dette de **composition** : plusieurs
briques correctes ne partagent pas encore le même corridor, le même plan de mouvement et les mêmes
oracles. Ce diagnostic est préférable à une réécriture globale qui jetterait des composants valides.

## Fondations mathématiques

### Une fonction objectif explicite

La qualité ne sera plus confondue avec la seule distance. Pour une trajectoire `r(s)` et une suite de
transitions `a`, le planificateur minimise une fonction normalisée du type :

```text
J = wL L + wT T + wC ∫ φ(clearance(s)) ds
  + wK ∫ κ(s)² ds + wJ ∫ ||d³r/dt³||² dt
  + Σ transitionPenalty(a) + Σ riskPenalty(a)
```

avec contraintes dures : position dans le corridor, clearance de l'agent, collisions, pente,
rayon de braquage, accélération et validité des actions. Les poids sont dimensionnés et regroupés
dans un profil d'agent ; aucun poids métier ne doit rester caché dans un `.cpp`. Cela empêche un
petit gain de distance de justifier un saut fragile, un demi-tour ou un passage sans marge.

### Recherche et optimalité

- A* ordonne par `f(n) = g(n) + w h(n)`. Avec `w = 1` et une heuristique admissible/consistante, la
  recherche conserve l'optimalité sur le graphe. `w > 1` est un mode explicitement sous-optimal,
  réservé aux profils qui acceptent ce compromis.
- Theta* et Lazy Theta* sont pertinents dans le Volume : ils retirent la contrainte artificielle des
  directions de la grille par des tests de ligne de vue. Lazy Theta* reporte ces tests, avantageux en
  3D où ils sont nombreux. Ces implémentations existent déjà et doivent rester.
- Le Ground cherche d'abord une bande de polygones adjacents. Le funnel maintient les deux chaînes
  gauche/droite des portails et n'émet un coin que lorsque l'entonnoir s'inverse. Chaque point produit
  doit donc appartenir à la fermeture du corridor : c'est un invariant testable, pas un effet visuel.
- Polyanya calcule un plus court chemin euclidien optimal en ligne sur un navmesh de polygones
  convexes. Il doit devenir un **benchmark de référence Ground** face à A* + funnel avant toute
  adoption ; il ne remplace pas automatiquement les coûts sémantiques ni les transitions.
- La hiérarchie réduit l'espace exploré : les portails inter-régions donnent un corridor grossier,
  puis la recherche fine est bornée à ce corridor. HPA* publie un gain pouvant atteindre 10× dans
  ses scènes pour des chemins à moins de 1 % de l'optimal ; ce chiffre est une piste, pas notre budget.
- Pour un monde modifié localement, D* Lite/LPA* réutilise les valeurs de la recherche précédente.
  Notre replanificateur actuel réutilise des points, mais pas encore l'état de recherche : il faut
  comparer les deux sur les replays `dirty-tile`.

### Corridor, courbe et commande

Une courbe cubique Hermite existante suit :

```text
r(t) = (2t³-3t²+1)p0 + (t³-2t²+t)m0
     + (-2t³+3t²)p1 + (t³-t²)m1,  t ∈ [0,1]
```

Sa courbure est `κ = ||r' × r''|| / ||r'||³`. Une enveloppe physique simple impose
`v(s) ≤ sqrt(a_lat_max / max(κ(s), ε))`, puis une passe avant/arrière applique accélération et
freinage. Le code calcule déjà Hermite, longueur d'arc et courbure ; il manque le contrat Ground et
une optimisation explicite du jerk aux raccords. Une quintique minimum-jerk sera benchmarkée pour
les agents/caméras qui en bénéficient, sans la forcer sur les transitions balistiques.

Le look-ahead est continu : `s_target = clamp(s + max(d_min, v τ), 0, L)`. Le mouvement et la caméra
ont des horizons `τ` différents, filtrés en temps et bornés par les prochains virages/actions. Il ne
dépend jamais d'un nombre de points, puisque leur densité est un détail de tessellation.

### SVO/octree et grands volumes

- La mémoire doit être proportionnelle aux nœuds matérialisés, pas au volume englobant. Les masks
  `64-bit` des feuilles et `8-bit` des enfants existants vont dans ce sens.
- Codes de Morton + tri radix permettent de construire les feuilles et niveaux parents par plages
  contiguës. Le full build actuel par `unordered_set` à chaque niveau est correct mais devient la cible
  principale à remplacer par une construction triée, compacte et parallèle.
- Les nœuds uniformes stockent une valeur de tuile et permettent de sauter les grands espaces vides
  ou pleins. OpenVDB valide industriellement cette séparation topologie/valeur et les accessors
  locaux cachés ; on emprunte ces principes sans importer toute la bibliothèque.
- NanoVDB/LBVH GPU restent des expériences isolées. Les transferts, la topologie dynamique et la
  portabilité peuvent annuler leur gain ; aucune dépendance GPU n'entre dans le kernel sans benchmark.

### Triangles, terrain et robustesse numérique

Pour `T` triangles et `K` tuiles, balayer chaque triangle pour chaque tuile coûte `O(TK)`. Un binning
par AABB calcule une fois les tuiles recouvertes et vise `O(T + Σ overlaps)`, puis chaque job rasterise
un span contigu de références. Les triangles axis-aligned de Minecraft gardent leur chemin rapide ;
les formes générales passent par le test triangle/boîte.

Les trois partitionnements du fork Ground restent des politiques mesurées : `layers` pour les petites
tuiles dynamiques, `watershed` pour une qualité précalculée, `monotone` pour une preview très rapide.
Recast avertit que monotone produit parfois des polygones longs et fins et donc des détours : il ne
doit pas devenir le preset haute qualité.

Les décisions topologiques critiques (orientation, croisement, triangulation, fusion de contours)
doivent utiliser un filtre flottant rapide puis un prédicat adaptatif exact seulement près de zéro.
Les travaux de Shewchuk montrent pourquoi un simple epsilon peut inverser une orientation et casser
un mesh. Cette stratégie cible directement les triangles solitaires, coutures et dégénérescences sans
faire payer l'arithmétique exacte au cas général.

### Millions de triangles sans explosion mémoire

Mercuna ne publie ni son nombre de triangles par seconde, ni le layout exact de ses allocations.
Les faits publics sont toutefois suffisants pour identifier son modèle : le Ground conserve le
détail dans un quadtree compact et utilise un polymesh comme accélérateur de pathfinding ; les nav
invokers ne gardent que des patches autour des agents ; les patches inutiles sont retirés derrière
eux ; les octrees 3D sont chunkés, streamés et purgés au déchargement ; les grands espaces homogènes
sont compressés ; un LOD grossier peut être construit avant le plein détail ; un même octree gère
plusieurs tailles d'agent. Leur vitesse apparente vient donc surtout de la réduction du **working
set**, pas d'une conservation permanente des triangles sources.

RGN adopte le lifecycle borné suivant :

```text
geometry source
  -> batch transient borné
  -> binning AABB vers les seules tuiles recouvertes
  -> raster/voxel compact local
  -> contours + polymesh/quadtree/SVO persistant
  -> libération immédiate des triangles et buffers intermédiaires
```

La mémoire de pointe doit respecter `Mpeak = Mpersistent + J×Mscratch + Mpending`, où `J` est le
nombre de jobs simultanés. Les trois termes ont des budgets explicites. Les arenas scratch sont
réutilisées, les références de triangles sont des indices compacts, les sommets identiques sont
partagés localement et aucun `TriangleSoup` global n'est recopié pour chaque tuile ou LOD.

Pour ne jamais abîmer un chemin actif, une tuile n'est pas modifiée en place :

1. capturer le snapshot/révision actuellement utilisé par les routes ;
2. construire la nouvelle tuile dans un buffer privé ;
3. valider topologie, portails, clearance et corridors actifs affectés ;
4. publier par remplacement atomique de snapshot ;
5. réparer uniquement les suffixes touchés et conserver les autres routes ;
6. libérer l'ancienne tuile lorsque plus aucune requête ou route ne la référence.

Mercuna documente les rebuilds locaux et le recalcul des chemins proches après publication, mais pas
son protocole atomique interne. Le protocole ci-dessus est donc notre conception, fondée sur des
snapshots immuables/ownership partagé déjà présents dans le kernel. Son oracle est strict : une route
non intersectée reste bit-identique ; une route intersectée garde son préfixe exécuté et reçoit un
suffixe valide sans frame intermédiaire vide.

### Low-memory dans chaque pipeline

Le low-memory est un invariant du produit, pas une optimisation tardive. Chaque type persistant doit
documenter sa taille, son propriétaire, sa révision, sa condition d'éviction et son maximum. Chaque
allocation temporaire appartient à une arena bornée par job ou par thread.

| Pipeline | Stratégie mémoire obligatoire |
|---|---|
| `world` | ingestion par batches, meshes indexés, coordonnées locales quantifiables, déduplication des sommets et aucun miroir global de la géométrie hôte |
| `navigation` | arrays contigus/SoA, bitsets et masks pour occupancy, tuiles indépendantes, detail mesh optionnel, LOD fins uniquement dans le working set actif |
| `planning` | arena réutilisable par worker, records de recherche sparse, generation stamps plutôt que remise à zéro de grands tableaux, corridor compact sans copie des polygones |
| `motion` | segments et coefficients de courbe conservés, samples denses produits à la demande, table de longueur d'arc adaptative et bornée |
| `engine` | snapshots copy-on-write, anciennes versions libérées après les lecteurs, caches limités en **octets** et non seulement en nombre d'entrées |
| C ABI/Java | handles opaques, remplissage de buffers bulk fournis par l'appelant ou vues natives à durée contrôlée ; aucune reconstruction objet-par-objet inutile |
| observabilité | compteurs toujours disponibles, primitives lourdes seulement si demandées, ring buffers bornés et zéro allocation de debug lorsque le niveau est désactivé |

L'éviction suit une politique pondérée : routes et tuiles actives sont épinglées, puis sont
évincés d'abord diagnostics, résultats de query, detail meshes lointains et LOD fins inactifs. Une
pression mémoire ne peut jamais supprimer une donnée encore référencée ni invalider silencieusement
un chemin ; elle provoque une dégradation explicite de LOD ou un statut `budgetExceeded`.

### Scanner très vite sans sacrifier la géométrie

Le contrat géométrique natif doit accepter plusieurs formes de source dans un même `GeometryBatch` :

- `AabbPrimitive` pour les blocs pleins et obstacles orthogonaux ;
- `VoxelColumnRun` pour une suite verticale ou horizontale homogène ;
- `IndexedTriangleMesh` pour les formes arbitraires sans répéter les sommets ;
- `HeightPatch` pour les terrains représentables comme champ de hauteur ;
- attributs sémantiques séparés de la position afin de ne pas dupliquer la géométrie par agent.

L’hôte fournit la primitive la plus compacte correspondant à la collision réelle. Le kernel
choisit automatiquement le rasterizer spécialisé ; la triangulation générale reste le fallback exact.
Ainsi, un cube plein n'est plus obligatoirement matérialisé en douze triangles, sans perdre les
escaliers, dalles, coins de blocs ni collision particulière.

La chaîne rapide est :

```text
revision/hash reject
  -> broadphase AABB hiérarchique
  -> binning Morton/radix par tuile
  -> classification de primitives en batches homogènes
  -> kernels axis-aligned/SIMD ou fallback triangle
  -> merge déterministe des sorties locales
```

Les accélérations prioritaires sont :

1. **zéro travail inchangé** grâce aux hashes de sources, révisions et settings ;
2. **culling spatial avant lecture détaillée** par AABB de chunk/source/meshlet ;
3. **suppression des faces internes** entre voxels/blocs adjacents avant toute triangulation ;
4. **batches homogènes** pour éviter branchement virtuel et dispatch triangle-par-triangle ;
5. **données contiguës** et ordre Morton pour localité cache ;
6. **workers locaux sans contention**, chacun avec scratch arena, puis merge stable ;
7. **calcul coarse-to-fine**, le LOD grossier ouvrant rapidement la navigation tandis que le détail
   se construit uniquement là où il apporte une nouvelle traversabilité ;
8. **débit adaptatif**, limité par temps de frame et pression mémoire sans publier un demi-résultat.

Une optimisation de scan n'est acceptée que si la soupe de référence et les primitives compactes
produisent la même occupancy, les mêmes contours, les mêmes portails et le même corridor à tolérance
définie. Le chemin naturel final reste l'oracle principal.

### Avoidance

ORCA transforme chaque interaction proche en demi-plan de vitesses admissibles et choisit la vitesse
la plus proche de la vitesse préférée par un petit programme linéaire. Le module existant est donc une
bonne fondation locale. L'avoidance peut déformer temporairement la commande, jamais réécrire le
corridor ; une violation durable remonte au replanificateur.


## Critères de qualification

La boucle Java de développement conserve les sorties et verrous de projet
avec le build natif de l’hôte ; les caches de dépendances restent partagés sur
cet hôte, le choix utilisateur explicite est conservé. Les commandes Gradle
directes gardent leur contrat propre. [Preuve et limites](test/benchmarks/reports/gradle-default-isolation-20261018/README.md).

### Qualité

Les gardes de valeurs publiques comparent les déclarations complètes après
raccordement du préprocesseur, sans dépendre de leur formatage ; littéraux,
suffixes et opérateurs restent significatifs. Une migration de baseline exige
une comparaison aux entrées déjà revues, sans accepter un changement de valeur
par simple régénération. [Preuve](test/benchmarks/reports/numeric-default-format-20261002/README.md).

- 100 % des reports rejouables deviennent des tests déterministes ;
- aucun saut, step, fall ou changement de domaine ne peut être ignoré par le curseur ;
- zéro cycle de coût nul et zéro sortie du corridor validé ;
- continuité `C1` sur tous les spans ordinaires, avec courbure/jerk bornés selon le profil ;
- réduction mesurée de variation d'angle, courbure maximale, jerk, marche arrière, arrêts et
  nombre d'actions ;
- aucun zigzag, mini-boucle ou changement de direction causé uniquement par la tessellation ;
- comparaison visuelle automatisée et replay temps réel pour détecter une route valide mais
  perceptuellement mauvaise ;
- scénarios dédiés : plaine, virage étroit, escalier, jump diagonal, drop, canopée, frontières de
  tuiles, LOD, obstacle ajouté et destination mobile.

### Performance

- distinguer capture, normalisation, rasterisation, régions, contours, polymesh, detail mesh, links,
  query, corridor et motion plan ;
- publier pour chaque stage temps, débit, octets persistants, pic scratch, allocations et octets
  copiés ;
- cible chaude : monde inchangé = zéro rebuild ;
- cible scan inchangé : rejet par révision/hash sans parcourir triangles ou blocs ;
- cible scan modifié : travail proportionnel aux primitives recouvrant les tuiles sales, jamais à
  la taille totale du monde chargé ;
- cible dirty-tile : publication locale sous 20 ms au p95 sur la machine de référence ;
- cible query locale : sous 2 ms au p95 ;
- cible `MotionPlan` : sous 1 ms au p95 ;
- la cible 250 000 triangles sous 20 ms est un objectif de pipeline mesuré, pas une promesse de cold
  build tant que capture et construction ne sont pas séparées dans les résultats ;
- mémoire, allocations et débit sont mesurés sur des scènes de millions de triangles streamées, pas
  sur un unique mesh monolithique irréaliste.
- chaque cache possède un budget en octets, un taux de hit, un coût d'éviction et une preuve qu'une
  entrée active reste épinglée ;
- le benchmark publie octets par mètre carré navigable pour Ground, octets par nœud actif pour SVO,
  octets par route et pic total du working set.

Chaque optimisation issue d'un flamegraph doit conserver les oracles fonctionnels et produire un
commit `[TICKET-ID] perf(flamegraph): <amélioration> <gain mesuré> et cause`, selon
[convention.md](convention.md). Une suppression de travail est valide
uniquement si elle retire un calcul redondant, jamais une capacité.


## Corpus de référence

Ce corpus privilégie les documentations des produits et les publications originales. Une technique
n'entre pas dans RGN parce qu'elle est connue : elle entre si elle gagne sur nos scènes,
respecte nos invariants et reste portable.

### Middlewares et moteurs

- Mercuna : [Ground Navigation Features](https://mercuna.com/ground-navigation/features/),
  [Ground UE User Guide](https://mercuna.com/documentation/ground-nav-ue4-user-guide/),
  [3D UE User Guide](https://mercuna.com/documentation/unreal-user-guide/),
  [Any Surface UE User Guide](https://mercuna.com/documentation/any-surface-navigation-ue-user-guide/),
  [3D Navigation Features](https://mercuna.com/3d-navigation/features/).
- Recast/Detour : [architecture, corridor et string-pulling](https://recastnav.com/md_Docs_2__1__Introduction.html),
  [navmeshes tuilés](https://recastnav.com/),
  [comparaison watershed/monotone/layers dans le code officiel](https://github.com/recastnavigation/recastnavigation/blob/main/RecastDemo/Source/Sample_SoloMesh.cpp).
- Unity : [mise à jour asynchrone, hash des sources et rebuild incrémental](https://docs.unity3d.com/6000.0/Documentation/ScriptReference/AI.NavMeshBuilder.UpdateNavMeshDataAsync.html).
- Unreal Engine : [Navigation System](https://dev.epicgames.com/documentation/en-us/unreal-engine/navigation-system-in-unreal-engine).

### Recherche de chemin et réparation

- Hart, Nilsson, Raphael : [A Formal Basis for the Heuristic Determination of Minimum Cost Paths](https://ai.stanford.edu/~nilsson/OnlinePubs-Nils/PublishedPapers/astar.pdf).
- Nash, Daniel, Koenig, Felner : [Theta*: Any-Angle Path Planning on Grids](https://ocs.aaai.org/Library/AAAI/2007/aaai07-187.php).
- Nash, Koenig, Tovey : [Lazy Theta* en 3D](https://ojs.aaai.org/index.php/SOCS/article/view/18152).
- Botea, Müller, Schaeffer : [Near Optimal Hierarchical Path-Finding](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf).
- Koenig, Likhachev : [D* Lite](https://aaai.org/papers/00476-aaai02-072-d-lite/).
- Cui, Harabor, Grastien : [Polyanya, chemin euclidien optimal sur navmesh](https://www.ijcai.org/proceedings/2017/70).

### Volumes, index spatiaux et millions de triangles

- Laine, Karras : [Efficient Sparse Voxel Octrees](https://research.nvidia.com/publication/2010-02_efficient-sparse-voxel-octrees)
  et [rapport technique étendu](https://research.nvidia.com/sites/default/files/pubs/2010-02_Efficient-Sparse-Voxel/laine2010tr1_paper.pdf).
- Karras : [construction parallèle de BVH, octrees et k-d trees](https://research.nvidia.com/publication/2012-06_maximizing-parallelism-construction-bvhs-octrees-and-k-d-trees).
- OpenVDB : [structure sparse hiérarchique](https://www.openvdb.org/about/) et
  [topologie, tiles, voxels et accessors](https://www.openvdb.org/documentation/doxygen/overview.html).
- Intel Embree : [kernels géométriques CPU](https://www.embree.org/), utilisés uniquement comme
  candidat/référence de benchmark avant toute dépendance.
- NVIDIA OptiX : [build, update et compaction des structures d'accélération](https://raytracing-docs.nvidia.com/optix9/api/group__optix__host__api__acceleration__structures.html),
  candidat GPU volontairement différé.

### Géométrie, mouvement et avoidance

- Shewchuk : [prédicats géométriques adaptatifs robustes](https://people.eecs.berkeley.edu/~jrs/papers/robust-predicates.pdf).
- Flash, Hogan : [minimum jerk](https://pubmed.ncbi.nlm.nih.gov/4020415/).
- van den Berg et al. : [Optimal Reciprocal Collision Avoidance](https://gamma-web.iacs.umd.edu/ORCA/).
