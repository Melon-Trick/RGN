# Reprendre RGN

Passation du **19 octobre 2026**. Le lot de migration a validé Clang 22 Release,
le SDK installé C++/C/plugin et ses contrats de frontière ; qualification datée.
Transport CBS Java : propriétaire et six packages consommateurs déclarés,
13 gardes et bindings7/7, FFM/publication locale passent.
[Périmètre Java](../test/benchmarks/reports/java-cbs-transport-20261009/README.md).
Arrivées proches corrigées : six flux lents, 18/18 replays Windows/Linux ; extension Linux 54/54 navigations et 216 arrivées, sans succès perdu ; 76 contrats Windows, 63 Linux, FFM/publication, 21 contrats/21 comparatifs et quatre profils. Qualification stricte des courbes 45/54 : neuf entrées de l’îlot ont deux plans courbes sur quatre, sans échec de navigation. ABI 1.128, défauts et baseline164 inchangés. [Qualification ciblée](../test/benchmarks/reports/ground-nearby-arrivals-20261017/README.md). Ce lot ne constitue pas un passage global des 125 tests Studio ; le desktop est compilé, sans session GUI interactive. L’essai trop large a été rejeté après 137 passages et un échec sur 138 contrats exécutés ; les 16 contrats non exécutés sont repris dans le périmètre final.
CBS borné livré dans le [périmètre accepté](cbs_delivery_scope.md) : huit catalogues/192 arrivées, modes exacts et refus conservés. Les huit grands optimums exacts ne conditionnent plus la clôture CBS. PLAN-001/ARCH-001 restent partiels. Composition initiale placement/réservations livrée dans son périmètre fini : 16 cohortes de quatre par plateforme, 64 arrivées Windows et 64 Linux, plus quatre reprises/16arrivées par plateforme avec des membres déjà arrivés gardés immobiles ; le catalogue conserve la place et sa précision. Contrats initiaux77 puis consommateurs finaux15 par plateforme, FFM/publication locale et trois unités strictes passent ; noyau et ABI inchangés. [Composition et limites](../test/benchmarks/reports/ground-initial-reservations-20261018/README.md). Le diagnostic antérieur conserve 72 démarrages Linux sans trajet collectif admis et 264 alternatives refusées à la reconstruction géométrique ; ses preuves de paires concernent les anciennes routes fixes. Le correctif Ground sous contrat commun de propositions finies permet maintenant neuf replays sûrs par plateforme Windows/Linux, 96/96 arrivées et 82 296 contrôles natifs des tubes chacune : six variantes à huit agents et trois périmétriques à seize. Les plafonds sont inchangés ; les trois grilles à seize refusent à 1M contrôles, les six cas à 64 restent refusés (préparation du catalogue ou placement). 79 contrats par plateforme et Java/publication passent ; onze benchmarks modifiés requalifiés, dix identiques par SHA-256, quatre profils sans perte/inconnu et faits conservés. Contacts continus intégrés depuis les primitives et les deux rayons : 10 787 cas rationnels sans écart et 120 000 tangences sans perte ; 105 contrats Windows et 105 Linux, FFM/publication, 324 variantes mixtes C11/Java et MAPF public corrigé. Les 18 scènes Ground par plateforme conservent 96 arrivées, 82 296 checks de tubes et 27 rapports identiques hors CPU ; les huit catalogues CBS bornés conservent 192 arrivées par plateforme. Deux benchmarks modifiés requalifiés, 19 identiques, quatre comparatifs réels et quatre profils passants ; préparation +1,4 à +4,3 % sous les gardes conservés. [Cinq catégories et limites](../test/benchmarks/reports/continuous-contacts-20261018/README.md). Lecture logique des points intégrée sous contrat de valeur empruntée, sans contiguïté promise : 105 contrats par plateforme et FFM/publication, 27 rapports Ground identiques hors CPU et huit catalogues bornés par plateforme ; 21 entrées de benchmarks (20 identiques, une requalifiée), quatre préparations contrôlées et quatre profils passent. [Qualification et limites](../test/benchmarks/reports/logical-point-read-20261018/README.md). Prévisions ordinaires compactes qualifiées dans les catalogues Engine/Studio : mêmes primitives et points logiques, propriétaire PMR et pic ancien/nouveau ; préparation périmétrique16 :2838080→2583488octets (−8,97%), index+8octets. Après105contrats initiaux puis29consommateurs,31contrats finaux et FFM/publication passent par plateforme. Par plateforme :18Ground/96arrivées/82296checks de tubes,27rapports ne changeant que sur deux compteurs audités et huit catalogues bornés/192arrivées sûres.21benchmarks :19identiques, deux remesurés ; quatre comparatifs réels et quatre profils passants, sans gain CPU global revendiqué. [Contrats, mesures et limites](../test/benchmarks/reports/owned-forecast-points-20261018/README.md). Lecture de position partagée qualifiée sans courbure inutilisée dans la projection : 107 contrats Windows et 107 Linux, FFM/publication, 425280 échantillons complets identiques bit à bit et 288000 lectures partielles vérifiées. Par plateforme, 27 rapports Ground identiques hors temps, tous compteurs mémoire inclus, 96 arrivées et 82296 checks de tubes ; huit catalogues bornés/192 arrivées conservés. Les 21 anciens contrats/comparatifs sur clients recompilés, quatre mesures réelles, quatre profils et sanitaires ciblés passent. [Contrat, mesures et limites](../test/benchmarks/reports/trajectory-position-read-20261019/README.md). Refus de préparation des trois grilles à 64 attribués au quota logique de points : prévision suivante ramenée à 136/638/110 pas, pic admis inférieur à 4 Mo sous 64 Mio, aucun état CBS. Les 18 rapports initiaux restent identiques hors temps ; les périmètres à 64 refusent au placement et les grilles à 16 au quota de travail CBS. [Trace, contrats et limites](../test/benchmarks/reports/catalogue-point-admission-20261019/README.md). Détours après refus ordinaire noPath corrigés sous le contrat existant :54 variantes natives,107 contrats par plateforme et FFM/publication,21 contrats/comparatifs et quatre profils sans perte/inconnu. Les24 capsules conservent20 navigations et24 audits sûrs par plateforme, sans arrivée perdue ; les27 rapports Ground sont identiques hors temps,96 arrivées/82296 tubes et huit catalogues bornés/192 arrivées conservés. Quatre observations après alerte atteignent32 états terminaux, tous dans les régions courantes, avec28 événements d’arrivée et quatre verdicts failed conservés. Le coin dédié n’est rejoué qu’en C++ ; sa parité spécifique C/Java reste sous ARCH-001/PLAN-001. [Contrats, diagnostics et limites](../test/benchmarks/reports/ground-terrain-detours-20261019/README.md). Arrondi cinématique corrigé sous la même borne exacte, identité du pas publié conservée : 150 variantes, oracle rationnel GCC/Clang 116 362 cas sans écart,109 contrats par plateforme et FFM/publication passent. Les24 capsules gardent20 navigations/24 audits sûrs et les quatre échecs lents ; refus numériques et temporisés supprimés dans ces quatre cas. Ground conserve96 arrivées/82 296 checks de tubes par plateforme ;12/27 rapports changent sur la géométrie et trois mesures dynamiques, écart maximal 0,279 mm par coordonnée, autres faits/coûts/ressources identiques. Huit catalogues bornés/192 arrivées,21 contrats/comparatifs et quatre profils passent ;32 fins tardives/28 événements conservés, sans succès perdu ni gain CPU global revendiqué. [Arrondi, contrats et limites](../test/benchmarks/reports/kinematic-affine-rounding-20261019/README.md). Diagnostic séparé : les quatre identités lentes exécutent l’évitement local, sans CBS ; deux catalogues explicitement coordonnés sont indépendamment prouvés sans solution dans leur fenêtre de départ de 1,67 s. Le prototype coopératif à six directions passe les24 capsules Linux/192 arrivées, sans perte historique ; capture seule20/24, directions alternées18/24 avec16arrivées perdues. Prototype antérieur, remplacé par le lot coopératif qualifié ci-dessous. [Causes, ablations et limites](../test/benchmarks/reports/ground-queue-causality-20261019/README.md). Propriétaire des captures extrait :110 contrats Windows et110 Linux, FFM/publication, 16 frontières mémoire exactes conservées et 48 rapports capsules identiques hors temps ; 21 contrats/comparatifs protégés passent après reprise ciblée d’un résultat inconclusif conservé. La variante privée à deux captures tardives garde 24/24 capsules Linux/192 arrivées. Les trois anciens refus au pas601 sont conservés dans le [diagnostic des captures](../test/benchmarks/reports/intent-controller-capture-20261019/README.md). Réponse réactive partielle corrigée sous un contrat pur commun, sans réglage ajouté :432 variantes,111 contrats par plateforme puis quatre finaux,FFM/publication,18/18 scènes proches et72 arrivées par plateforme ; trois anciens flux passent au pas599. Les24 capsules gardent20 navigations/24 audits sûrs, quatre refus lents au pas582 et aucun succès perdu. Ground garde27 rapports identiques hors CPU à sa référence par plateforme,96 arrivées/82296 tubes ; huit catalogues bornés/192 arrivées conservés. Les21 contrats/comparatifs et quatre profils passent, sans gain CPU global revendiqué. Les écarts multiplateformes Ground et la parité spécifique des432 variantes C/Java restent ouverts. [Contrat, cinq catégories et limites](../test/benchmarks/reports/ground-reactive-response-20261019/README.md). Coopération locale intégrée après admission du groupe ordinaire complet : journal des conflits initiaux, deux captures sources tardives par paire, certification commune et remplacement atomique ; un partenaire fixe ou sans capture ne supprime plus les essais suivants. 88 scénarios transactionnels, 113 contrats Windows et 113 Linux avec FFM/publication ; par plateforme, 24/24 capsules historiques et 192 arrivées (quatre anciens refus lents résolus), 36/36 capsules maintenues et 288 arrivées, 48/48 variantes sur trois cartes et 288 arrivées sans succès individuel perdu. 32 frontières mémoire inchangées ; Ground conserve 27 rapports hors CPU, 96 arrivées et 82 296 contrôles de tubes, ainsi que huit catalogues CBS bornés/192 arrivées par plateforme. Ce périmètre fini ne prouve ni progression universelle ni gain CPU global ; la coopération relève de l’évitement local, sans recherche CBS supplémentaire. [Transaction, cinq catégories et limites](../test/benchmarks/reports/ground-cooperative-transaction-20261019/README.md). Grands flux rejoués sur le lot livré d74fbc0f : 27 scènes Linux/54 exécutions sûres, 18/27 navigations par rôle et 18 succès préservés, neuf refus maintenus. Diagnostic distinct à 1800 pas sur le passage inversé : 24 arrivées/26 fins observées contre 27/27, mais quatre arrivées et cinq fins individuelles perdues ; garde de progression rouge, verdicts failed conservés. Réservations désactivées et aucun épuisement local de quota dans les neuf refus. [Contre-exemple, quatre catégories et limites](../test/benchmarks/reports/ground-historical-cooperation-20261019/README.md). Ablation privée confirmée : retirer uniquement l’étape coopérative, en gardant journal et services partagés, retrouve tous les faits natifs par acteur du parent hors CPU et ses 24 arrivées/26 fins ; le groupe reste failed. [Causalité isolée et limites](../test/benchmarks/reports/ground-cooperation-order-ablation-20261019/README.md). Entrée du rollout préservée sous contrat privé partagé : mode restauré avant moniteur/curseurs, O(1) sans allocation ni mémoire retenue ajoutée. 104 scénarios natifs, 32 frontières de quota identiques, 113 contrats Windows et 113 Linux avec Java/FFM/publication ; par plateforme, 108 replays/768 arrivées et Ground 27 rapports hors CPU/96 arrivées/82 296 contrôles de tubes conservés, plus huit catalogues CBS bornés/192 arrivées. Les 21 contrats/comparatifs et quatre profils sans perte/inconnu passent, sans gain CPU global revendiqué. [Cinq catégories et limites](../test/benchmarks/reports/ground-rollout-input-20261019/README.md). Les critères locaux de vitesse/checkpoint restent non qualifiés comme correction générale ; restauration totale exclue après pertes individuelles. [Contre-exemples](../test/benchmarks/reports/ground-cooperation-merit-20261019/README.md). Pic de préparation après admission partielle corrigé : régression rouge sur référence, cinq contrats Windows et cinq Linux, quatre variantes de stockage par plateforme ; 18 refus initiaux conservent tous leurs faits hors CPU sauf deux pics corrigés. Audit : six premières alertes avant toute arrivée, trois après 18–23 ; guidance jamais exécutée dans les 18 activations refusées. Témoin géométrique compact vérifié sur 162 variantes ; la déduplication privée des snapshots ne suffit pas au plafond inchangé. [Cinq catégories, refus et limites](../test/benchmarks/reports/ground-recovery-capabilities-20261019/README.md). Observations Studio allégées après préparation : samples de corridor bruts libérés, points/topologie/diagnostics et plans complets indépendants conservés ; préparation32 −16,48 à −17,51 %, heap Massif sur deux scènes environ −4 %. Trois contre-flux64 avec placement explicitement activé admettent64 routes sous2Mio, pic1805312octets ; leurs replays1800pas restent sûrs mais failed. Par plateforme :108 replays/768arrivées, Ground96arrivées/82296tubes et huit catalogues bornés/192arrivées préservés, écarts limités aux baisses de mémoire prévues ; bindings/FFM/publication et corpus Recast édité/inversé passent. [Cinq catégories, mesures et refus](../test/benchmarks/reports/ground-route-observation-20261019/README.md). Aucun gain CPU global ni passage global Studio annoncé. Prime Studio requalifiée : l’assertion confondait calcul à froid et prévision conservée ; décision/statuts et états physiques vérifiés séparément,16 paires/32 mutations et huit contrats par plateforme. [Contrat et limites](../test/benchmarks/reports/studio-prime-decision-20261019/README.md). Attente Studio à échéance choisie par le propriétaire : stopping passe en62,70s Windows/38,83s Linux sous180s, neuf contrats par plateforme ; 14 anciens rapports complets identiques hors durées, profil CPU final sans perte/inconnu. [Complétion et limites](../test/benchmarks/reports/studio-intent-completion-20261019/README.md). Aucun algorithme, défaut ou budget natif modifié ; pas de qualification globale Studio. Le prototype compact privé reste exclu ; le témoin à rayon0,2 ne prouve pas la faisabilité des six grands groupes réels à rayon0,3. Guidance : routage indépendant explicitement choisi sous `arrival_placement.guidance_routing`, omission/null compatible, capture fine source conservée ; schéma5 et migration de cadence4 préservés. Treize contrats ciblés puis deux renforcés passent par plateforme, desktop Windows et six contrôles GUI stricts passent ; sept contrôles stricts sur huit, complexité31>25 du codec de formations reproduite sur référence et conservée. Par plateforme :108 replays/768arrivées,27 rapports Ground/96arrivées et huit catalogues bornés/192arrivées inchangés hors durées et numéro de schéma. Six demandes héritées et six indépendantes sûres : retour23→44fins, mélange28→43, aucune réussite individuelle perdue ; tous les grands verdicts restent failed. Noyau/ABI/défauts/plafonds inchangés, aucun gain CPU global ni passage GUI interactif revendiqué. [Contrats, cinq catégories et limites](../test/benchmarks/reports/studio-guidance-routing-20261019/README.md). Observation native prolongée sous les mêmes plafonds : six replays sûrs par plateforme, préfixes individuels et premières alertes conservés, rapports Windows/Linux identiques hors durées. Avec finalisation explicite, aller64fins au pas1677 et retour64au pas1840 (30,67s) ; les 20 non-terminaux à30s au retour n'étaient pas tous bloqués. Mélange à60s :46fins/18actifs stalled/15hors région. Les16acteurs au repos ont chacun une proposition spatiale native, sans certificat collectif. Profil49Hz sans perte/inconnu : prévision d'arrêt65,9% inclusifs, amélioration par paire23,4%, sans gain CPU revendiqué ; essai99Hz avec pertes exclu. [Diagnostic, cinq catégories et limites](../test/benchmarks/reports/ground-guidance-dependencies-20261019/README.md). Transaction atomique généralisée sous contrat emprunté commun : 72 variantes de sous-groupes, 84 appels historiques par paire identiques bit à bit, quatre revues strictes et sanitaires ciblés passants. Par plateforme : 41 contrats consommateurs et Java/publication, 108 replays/768 arrivées, 27 rapports Ground/96 arrivées, huit catalogues bornés/192 arrivées et six grands replays/124 événements conservés hors durées. Vingt exécutables de benchmarks identiques et avoidance requalifié sous les gardes conservés ; profil49Hz sans perte/inconnu, aucun gain CPU revendiqué. Ce socle ne choisit aucun nouveau mouvement collectif et ne clôt aucun refus. [Contrat, cinq catégories et limites](../test/benchmarks/reports/intent-subgroup-transaction-20261019/README.md). Diagnostic privé de coordination : partenaires libres ou seulement stalled résolvent le mélange mais régressent sur l'aller ; variantes exclues. Une phase ouverte au blocage collectif puis conservée donne64 terminaux sur aller/retour/mélange (1677/1840/1849pas), événements et premières alertes préservés, trois audits sûrs et observateur natif64au repos dans les régions d'origine. Profil49Hz sans perte/inconnu, aucune qualification CPU comparative. Montage Linux mono-monde avec état statique explicitement exclu du produit. [Ablations, cinq catégories et limites](../test/benchmarks/reports/ground-subgroup-coordination-20261019/README.md). La phase possédée candidate et la recherche de dépendances sont retirées des sources après qualification étendue rouge : six grands replays sûrs par plateforme, trois finalisations64/64, mais le mélange sans finalisation passe46→58terminaux en perdant une ancienne fin individuelle ; la restriction aux partenaires stalled perd sept fins et reste exclue. 108replays/768arrivées,27rapports Ground/96arrivées et huit catalogues bornés/192arrivées sont conservés par plateforme, hors durées et huit octets de contexte audités ; contrats ciblés/41consommateurs/Java et revues strictes passent dans ce périmètre candidat, sans autoriser son intégration. Instantané natif : cible fine libre mais route restante traversant un corps garé, deux jeux voisins d'environ0,133mm ; le mérite de projection locale ne prouve pas l'accessibilité restante. [Contre-exemple, retrait et limites](../test/benchmarks/reports/ground-owned-recovery-20261019/README.md). Prochaine action : prouver un détour faisable autour des occupations fixes sur l'instantané, puis qualifier une réparation de route sous contrats partagés de requête/exécution ; préserver les corps garés, régions, permissions, plafonds et réussites individuelles, sans nouvel ajustement de commandes par identité de scène. Respecter la tentative de guidance unique par propriétaire, sans relance aveugle ni renouvellement caché de budget. Préserver corps garés, réussites individuelles, ordres et plafonds. Les neuf refus locaux restent ouverts ; PLAN-001/ARCH-001 restent partiels. La parité dédiée des scénarios coopératifs publics reste à qualifier sous ARCH-001/PLAN-001. Modèles pilotés/actions et admission mémoire transversale restent partiels. La suppression affine avant délai est exclue après contre-exemple natif ; les séries de bits sont exclues pour leur coût de lecture. [Prototypes et limites](../test/benchmarks/reports/forecast-representation-20261018/README.md). Aucun quota logique réinterprété ; les refus à seize/64 restent ouverts. [Détours et limites](../test/benchmarks/reports/ground-policy-detours-20261018/README.md). Les previews de 64 routes fixes restent refusés ; les relances privées régressives restent exclues. Les passages étroits sont livrés dans leur périmètre fini, sans clôture de Ground. Capsules lentes, grandes réservations, topologies C/Java à huit, corps mixtes/inclinés et physique hôte restent ouverts ; puis incrémental/fields, formations et GPU. Huit grands optimums CBS exacts hors critères de clôture.
Freinage sans cible visible corrigé dans le noyau commun, livré par `7ab416df` : 72 variantes avec préfixe consommé et 18 anciens cas de bordure ; 61 contrats Windows et 61 Linux, Java FFM/publication locale, GCC/Clang et sanitaires partiels passent. Douze grands replays conservent tous leurs faits natifs ; deux benchmarks modifiés remesurés passent, 19 identiques conservent leurs preuves datées. [Cinq catégories, recettes et limites](../test/benchmarks/reports/ground-occupation-recovery-20261018/README.md). La relance privée reste exclue après deux régressions de cohorte ; utiliser la composition de démarrage explicitement choisie et étendre les grands flux sans relance locale, en conservant crédits cumulatifs, repos exact et réussites individuelles. Guidance stationnaire composée sous permission distincte désactivée par défaut ; ABI1.131/561 exports. [Contrat Studio](studio_stationary_guidance.md), [passages finis livrés](../test/benchmarks/reports/stationary-narrow-passages-20261018/README.md). Les recettes finales composent motion-tracking/support-consumers/studio-stationary-guidance ; Linux headless omet seulement la cible desktop absente, les 61 tests restent identiques. Desktop Windows compilé ; aucune session GUI interactive qualifiée.

Règle permanente : hard coding métier interdit, choix utilisateur transmis sous contrat, défauts omis issus du schéma partagé. Cinq défauts C++ du follower migrés et fabrique Java d’arrivée centralisée ; schéma/audit16, follower3, mouvement12/12 et Gradle FFM passent. [Défauts du follower sous contrat](../test/benchmarks/reports/follower-config-source-20261012/README.md). Préréglages/fallbacks Studio et classification des coefficients techniques de suivi restent à migrer/vérifier dans leurs propriétaires ; aucune qualification globale.
La projection continue commune corrige les deux arrivées Recast à 1 800 pas
et l'escalier transformé : quatre replays originaux et neuf variantes passent.
Le rejeu historique sur b89937cf passe le build complet et **400/400 CTest Linux
x86_64** : 379 fonctionnels, 21 benchmarks dans la même campagne ; les 396 anciens
tests sont conservés avec leurs timeouts. Outillage : 142 exécutés / trois
ignorés ; Java FFM/Javadoc/publication locale passent. Les deux catalogues
archivés à 12 arrivent ; les deux cas à 24 restent au million de contrôles,
333/183 états. Une substitution isolée de l'objet CBS antérieur aux deux
captures reproduit exactement leurs métriques ; les écarts avec Windows ARM64
restent à expliquer, sans qualification globale d'architecture ou d'horloge.
[Rejeu complet daté b89937cf et limites](../test/benchmarks/reports/historical-replay-20261003/README.md).
GCC 13 compile seulement l'objet contrôleur modifié, sans qualification globale GCC.
[Projection, contre-exemples et rejeux](../test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
Le comparatif antérieur s'arrête sur sa référence à 369/373 ; son résultat
20/21 (streaming 363,485 ms > 320) reste conservé. Le contrôle numérique
sensible au formatage est corrigé ; les mesures comparées manquantes et
les autres plateformes/configurations restent ouvertes.
[Contrôle numérique et refus conservés](../test/benchmarks/reports/numeric-default-format-20261002/README.md).
La suite Java FFM passe après
[correction du consommateur de formation](../test/benchmarks/reports/java-formation-endpoint-20261002/README.md).
[Rapport, reproductions et limites](../test/benchmarks/reports/rgn-identity-20261002/README.md).
Le lot Studio du 3 octobre conserve le conflit natif catalogue pour l'admission
des autres affectations configurées : régression rouge avant, quatre cas occupés
verts après. Douze nouvelles scènes coordonnées / 36 arrivées et le catalogue
24/24 passent. Les huit graphes fins Volume dépassant leur quota vérifient un
refus explicite ; les quatre arrivées Volume choisissent le mode ordinaire.
Validations ciblées : 5/5, consommateurs historiques 5/5, Studio élargi 10/10,
coordination 35/35 avec Java/publication, benchmarks séparés 21/21. Ce lot ne
réannonce pas les 375 tests précédents comme une campagne globale actuelle.
[Cartes, avant/après et limites](../test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
Les quatre chantiers PLAN-001 restent **partiels**.
CBS physique : choix de conflit sous contrat statique, borne commune,
complexité moteur 39 → 22 ; contrats CBS ciblés 10/10, élargis/Recast 17/17,
parité 35/35 et Java/publication validés. Phase temporelle isolée depuis (3/13),
préparation 125 → 11 : admission de sortie (5/5), matérialisation (3/1/4),
extrémités fixes (12), occupation/diagnostic sous contrat statique (8/3) et
capacité retenue (6), capture des indices sous contrat de valeur PMR (6) et
services de paires sous contrats premier contact/témoin, diagnostic (1),
enrichissement positif (2), départs (10), travail (4), arrivée (2), capacité
des nœuds (5), sous contrats consommés ; composition mémoire RAII stable (3),
pic PMR dans le framework. A11 intégré dans ce périmètre, ownership/verrou/budgets
conservés ; charges attribuées sur dix scènes, quatre originaux et six variantes
exactement reproduits sans instrumentation. Les huit cas à 24 restent refusés ;
aucun verdict de vitesse. [Mesures](../test/benchmarks/reports/cbs-work-profile-20261003/README.md).
Le comparatif des huit catalogues conserve 41 métriques
exactes et respecte les gardes existants. Le timeout Studio à deux workers
(5/6, Volume 240,02 s) reste conservé. L'isolation CTest du seul test Volume
qualifie ensuite ce scope à deux workers : 6/6, Volume 176 s, délais inchangés.
[Isolation et rejeu](../test/benchmarks/reports/studio-volume-isolation-20261003/README.md).
[Phase actuelle et cinq catégories](../test/benchmarks/reports/cbs-memory-composition-20261003/README.md) :
framework isolé 1/1, CBS 10/17, coordination 35 et Java, quatre catalogues
historiques exactement conservés. Studio 6/6 appartient au lot précédent. Les deux refus à 24 restent au million de contrôles ; le 400/400
global sur b89937cf précède cette extraction, aucune qualification globale actuelle.
Départs : 36 864 domaines finis, capacités de repos partagées avec la priorité,
charges/exclusions/annulation conservées ; binaires identiques après partage
final du prédicat. Le diagnostic optional prioritaire est ensuite corrigé sous
LINT-002 : lint strict propre sur deux unités, 10/35 et Java, catalogues et
comparatif contrôlé rejoués. Les binaires diffèrent ; aucun scan global actuel.
[Correction distincte et preuve](../test/benchmarks/reports/prepared-optional-return-20261003/README.md).
[Contrats et limites](../test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
[Phase temporelle](../test/benchmarks/reports/cbs-time-domain-20261003/README.md).
[Admission de sortie et périmètre actuel](../test/benchmarks/reports/cbs-output-admission-20261003/README.md).
[Matérialisation et qualification actuelle](../test/benchmarks/reports/cbs-output-payload-20261003/README.md).
[Extrémités fixes et qualification actuelle](../test/benchmarks/reports/cbs-fixed-endpoints-20261003/README.md).
[Occupation, diagnostics et qualification actuelle](../test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md).
[Capacité retenue et qualification actuelle](../test/benchmarks/reports/cbs-retained-capacity-20261003/README.md).
[Indices et cinq catégories qualifiées](../test/benchmarks/reports/cbs-trajectory-capture-20261003/README.md).
[Sources et critères CBS](cbs_scalability.md).
Le garde partagé de ressources utilise des décimales exactes : hausse d'une
unité au-delà de 2^53 refusée, 142 tests d'outillage exécutés (trois ignorés),
52 logs CBS rejoués. Les métriques fonctionnelles restent des textes exacts ;
les mesures de timing ne sont pas relancées pour ce lot d'outillage.
[Garde et régression](../test/benchmarks/reports/resource-integer-guard-20261003/README.md).

Studio Windows : `tools/editor/run.ps1` compile et lance à nouveau le desktop
GCC13 x86_64 strict ; capture inspectée, neuf unités natives strictes et
coordination35/Java/publication, incrémental22, CBS/Recast18 passent.
L’import d’un acteur refusé conserve maintenant le document et son rapport
courant : rouge avant/vert après, Windows6, Linux7 et launcher3/3, deux captures
inspectées. Continuations et refus globaux conservés, pas de session longue
ou de qualification multiplateforme/globale. [Import et limites](../test/benchmarks/reports/studio-actor-import-20261005/README.md).
[Build et limites](../test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Deux refus GCC historiques des fixtures CBS corrigés (copie de boucle et masquage du membre mémoire), rouge/vert conservé, trois layouts et capacité3, CTest de domaine et launcher3/captures inspectées ; seuils inchangés. [Preuve GCC actuelle](../test/benchmarks/reports/cbs-fixture-portability-20261006/README.md). Quatre contextes historiques de fixtures CBS corrigés par alias de types de callbacks :12 refus GCC13 Linux reproduits puis corrigés,Clang avant/après et revue stricte inchangée ;CBS/Studio16/16 Windows et16/16 Linux Release. Source de production inchangée,aucun scan global actuel. [Types de callbacks, quatre catégories](../test/benchmarks/reports/cbs-callback-type-portability-20261008/README.md).

## Lecture et source de vérité

1. [AGENTS.md](../AGENTS.md), [CODE_REVIEW.md](../CODE_REVIEW.md) et
   [convention.md](../convention.md) : règles permanentes et commits.
2. [tickets.md](../tickets.md) : les 11 tickets actifs ;
   [remaining.md](../remaining.md) : actions ; [debt.md](../debt.md) : diagnostics.
3. [Carte des frameworks](frameworks.md) et [architecture native](native_architecture.md) :
   contrats, propriétaires, implémentations et dépendances.
4. [Boucle de validation](../tools/test/DEVELOPMENT.md),
   [régressions contrôlées](../tools/test/NATIVE_REGRESSION.md) et
   [Studio](../tools/editor/README.md).

Documentation publique :douze contrats manquants corrigés, garde182 headers/15
stratégies passant Windows/Linux ;36 flux C++20/macros identiques Clang/GCC
Linux-Windows et feedback docs. Les21 diagnostics/16 unités statiques historiques
restent à requalifier ;ce garde documentaire n'est pas ce scan.
[Trois catégories](../test/benchmarks/reports/public-header-contracts-20261007/README.md).

Un résultat daté qualifie son commit, sa configuration et ses scénarios, pas
tout le dépôt actuel. Une case ouverte peut être une validation manquante.
Les rapports négatifs sont conservés ; `budgetExceeded`, `noPath` et
`physics=not_simulated` ont des significations distinctes.

## État à reprendre

| Chantier | Acquis | Restant déterminant |
| --- | --- | --- |
| Congestion/réservations | Coûts, observations, horaires, reprise et actions Engine/C/Java/Studio | Combinaisons physiques et progression de foules contraintes ; neuf refus locaux Ground |
| Incrémental/champs | LPA*, D* Lite, graphes fins, champs retenus et copies indépendantes | Foules, latence froide, grands volumes et mémoire hors buffers |
| Formations/CBS | Formations mobiles, affectations alternatives, routes physiques et catalogues | Deux catalogues Volume 24 au quota ; fluidité et capacités mixtes |
| GPU | Vulkan Bellman–Ford matériel, parité CPU et refus explicites | Gain total non démontré ; build/réparation CPU, autres plateformes non qualifiées |

Campagne PLAN-001 antérieure à la migration : **62 scènes Studio / 236 arrivées** ; les cas mur Volume
et les deux catalogues à 12 auparavant refusés passent. Les matrices locales
Ground restent **18/27** et isolent l'avoidance sans trafic/réservations.
Les formations 20/28 passent **8/8**, mais le retour Volume 28 dure **104,65 s
simulées**, avec des arrêts. Ces ensembles mesurent des propriétés différentes.
[Dernières preuves](../test/benchmarks/reports/cbs-occupancy-20261002/README.md).

Priorité de travail : PLAN-001 un chantier à la fois, seul ; architecture
appliquée dans chaque lot. État au 10 octobre : État courant CBS et prochaines limites : voir le point de reprise en tête et les [cinq catégories retenues](../test/benchmarks/reports/cbs-contact-following-20261010/README.md).
[Cinq catégories et limites](../test/benchmarks/reports/cbs-fractional-triangle-values-20261005/README.md).
La référence b89937cf et ses 333/183 états en introduction sont historiques,
pas les compteurs actuels. La qualification courante couvre les scopes retenus,
sans nouveau rejeu global ni qualification des horloges Windows ARM64.

Conserver les services partagés, le contrat de préparation des nœuds et les
clés immuables après admission. Régression permanente au quota d’un nœud :
verte sur la production courante, rouge sur la précédente. Ne pas reprendre
l’évaluation différée rejetée : 24 nouveaux refus physiques aux quotas 2/3 et
mémoire supérieure, aucun candidat intégré.
[Refus conservés](../test/benchmarks/reports/cbs-lazy-bound-rejected-20261004/README.md).
Les autres essais rejetés et leurs limites restent dans
[les critères CBS](cbs_scalability.md). Streaming, Surface, physique, lint,
mémoire, foule et GPU restent dans le suivi actif ; aucun ticket clos par ce lot.

## Démarrer et construire

Cycle de vie du contrôleur séparé sous son contrat existant : sept méthodes déplacées, 15 corps conservés ; garde CMake de 600 lignes rétabli sans exception. Validation/commandes restent dans le noyau ; aucun détour géométrique livré par cette extraction. [Cycle de vie et garde CMake](../test/benchmarks/reports/controller-lifecycle-build-20261018/README.md).

Prérequis : Git, Python compatible avec les scripts (Python 3.10+), CMake 3.26+,
compilateur C++20 et générateur compatible. Java : **JDK 25**, `JAVA_HOME` et
wrapper Gradle du dépôt. Les outils et builds sous `build/` sont locaux et
ignorés : un clone neuf ne les contient pas. Les builds natifs ne téléchargent
pas leurs dépendances ; consulter les prérequis graphiques de Studio. Un premier
lancement Gradle peut demander l'accès réseau pour sa distribution/dépendances.

Le checkout repris le 2 octobre ne contient pas l’ancien arbre Windows ni son
kit LLVM-MinGW ARM64. Il ne faut pas supposer ces chemins disponibles. La
validation RGN utilise Ubuntu x86_64, Clang 22, Ninja et JDK 25, sur une copie
temporaire Linux pour éviter le coût des lectures sous `/mnt/c`. Les rapports
terminés sont copiés dans le dépôt. Créer un arbre distinct par compilateur ;
**ne pas reconfigurer un arbre existant avec un autre compilateur**.
Le dépôt canonique et `origin` sont `https://github.com/Melon-Trick/RGN.git`.
[Identités et compatibilité](product_identity.md).

Pour un clone neuf, exemple headless avec les outils dans le PATH et un
compilateur déjà configuré dans le shell :

```sh
cmake --preset editor-headless -DCMAKE_BUILD_TYPE=Release -DRGN_NATIVE_BUILD_BENCHMARKS=ON
cmake --build build/Windows/editor-headless --config Release --target rgn.editor-report --parallel 4
python tools/test/development.py --scope cbs-bounds --build build/Windows/editor-headless --configuration Release --jobs 4
```

Remplacer `Windows` par `Linux` ou `Darwin` selon l'hôte. Le premier configure
choisit le compilateur/générateur de cet environnement ; conserver ce choix aux
builds suivants. Cet exemple prépare le CPU, pas Vulkan ni une certification
multiplateforme. Le backend optionnel exige des headers Vulkan au configure,
`RGN_NATIVE_ENABLE_VULKAN=ON` et un pilote matériel compatible ; voir
[configuration, sélection du pilote et limites](gpu_routing.md). Un GPU absent
ne doit jamais être remplacé silencieusement par CPU pour valider son profil.

Studio graphique, depuis la racine : `./tools/editor/run.sh` ou
`.\tools\editor\run.ps1`. Fermer le GUI Windows avant de remplacer son exécutable.
Le [lanceur headless](../tools/editor/headless.py) n'ouvre aucune fenêtre :

```sh
python tools/editor/headless.py --all
```

## Valider sans reconstruire tout le projet

Garde de frontières Studio : cache de préfixes limité à un audit, liens et
traversées `..` conservés. CTest Linux9,19s sous30s inchangées ;31 contrats
Linux,29 Windows et deux capacités de liens indisponibles. Profil et timeout
initial conservés dans [le rapport](../test/benchmarks/reports/studio-boundary-resolution-20261018/README.md). Ce passage ne qualifie pas
les autres tests Studio ni les fonctionnalités en cours.

La copie active restaurée le 4 octobre garde `/tmp/rgn-validation-20261003`,
build Clang 22 Release `build/Linux/clang-dev`, index privé promu à `21c186fd` (documents seulement) après contrôle des sources matricielles
qualifiées dans [ce rapport](../test/benchmarks/reports/cbs-byte-bounds-20261004/README.md) ; son backing
Linux persistant est `/home/riege/rgn-matrix-validation-20261004`.
Recréer les liens `/tmp` avec le producteur `persist_cbs_matrix_paths.py`
conservé dans [le rapport matriciel](../test/benchmarks/reports/cbs-matrix-profile-20261004/README.md).
Vérifier le HEAD/configuration et les hashes avant chaque campagne ; le scope
CBS11 restauré et les identités natives initiales sont conservés dans le rapport
matriciel ; les hashes du build courant et la reprise Java sont dans le nouveau lot.
Les liens du lot matriciel sont créés par `build_cbs_byte_bounds_trial.py`, archivé avec ses preuves.
Les liens du prototype de certificat ont le même backing Linux ; sources, producteurs et
refus sont conservés dans [son rapport](../test/benchmarks/reports/cbs-incumbent-probe-rejected-20261005/README.md). Ne pas intégrer son .a ni son runner.
Le profil de coût égal utilise les liens `rgn-cbs-equal-cost-profile-*-20261005`,
avec le même backing ; [producteurs/preuves](../test/benchmarks/reports/cbs-equal-cost-profile-20261005/README.md). Aucun changement de recherche livré.
Les primitives numériques utilisent `rgn-cbs-fractional-triangle-values-20261005`
et le même backing ; [sources/producteurs/preuves](../test/benchmarks/reports/cbs-fractional-triangle-values-20261005/README.md).
Ces helpers sont archivés hors main, sans caller CBS : ne pas les présenter comme
une optimisation qualifiée des catalogues Studio.
Le cache historique local ignoré `build/rgn-validation-20261003.tar.gz`
conserve la source `c738208c` et son build avec timestamps ; hash/inventaire
dans `build/rgn-validation-20261003-cache.json`. Il permet une restauration
rapide mais doit être synchronisé avec les sources actuelles avant qualification.
Les rapports historiques et sorties Gradle sont exclus du cache : les preuves
versionnées restent dans le dépôt. Les binaires de référence sont aussi retenus
localement sous `build/rgn-cbs-reference-303b88e3` et
`build/rgn-cbs-preview-reference-a91a4d0c`. Ces caches facilitent la reprise ;
ils ne qualifient aucun scénario supplémentaire.

Sur l'arbre Windows existant, depuis la racine :

```sh
python tools/test/development.py --scope cbs-bounds --build build/Windows/native-dev --jobs 4
python tools/test/development.py --scope coordination-variants --build build/Windows/native-dev --jobs 4
python tools/test/development.py --scope coordination-maps --build build/Windows/native-dev --jobs 2
python tools/test/development.py --scope cbs-scale --build build/Windows/native-dev --jobs 4
python tools/test/development.py --scope coordination --build build/Windows/native-dev --jobs 4
```

`cbs-bounds` : onze contrats rapides, sans Java. `coordination` ajoute les contrats
Engine/ABI et Java FFM, Spotless/Javadoc via Gradle `nativeTest` ; inutile de
recompiler Java avec un second runner. Les sorties/cache de projet sont isolés
par défaut sous `<build-natif>/java-development/` ; `--java-build-dir` garde
l’override, le cache de dépendances de l’hôte reste conservé.
[Régression et limites](../test/benchmarks/reports/gradle-default-isolation-20261018/README.md). `--plan` affiche la sélection sans exécuter.
Compléter selon la modification par `formation-routing`, `formation-scale`,
`incremental-scale`, `compute-gpu`, les anciens benchmarks et les mesures
alternées du framework. Les [scopes documentés](../tools/test/DEVELOPMENT.md)
précisent leurs limites ; un profil vert ne remplace pas la campagne complète.

Ne pas lancer en parallèle les campagnes temporelles et les gros builds.
Sous WSL, écrire les sorties vivantes dans `/tmp`, puis copier les rapports
terminés. Les anomalies historiques WSL restent REG-002. Il n'y a pas besoin
de droits administrateur pour la boucle locale déjà configurée.

## Reproduire les échecs ouverts

Les scènes et rapports à 24 sont versionnés dans
[`evidence.zip`](../test/benchmarks/reports/cbs-occupancy-20261002/evidence.zip),
avec hashes dans le manifeste voisin. Extraire dans un **nouveau répertoire** :

```sh
python -m zipfile -e test/benchmarks/reports/cbs-occupancy-20261002/evidence.zip build/handoff-cbs-evidence
build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/handoff-cbs-evidence/large/catalog-24-volume-False/scene.json build/handoff-cbs-forward.json 1800
build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/handoff-cbs-evidence/large/catalog-24-volume-True/scene.json build/handoff-cbs-return.json 1800
```

Importer ces mêmes `scene.json` dans Studio pour la visualisation. Examiner
`navigation`, `reservations.catalog_result` et les audits ; le code de sortie
seul ne prouve pas l'arrivée de tous les agents. Résultat retenu : statut
`budgetExceeded`, 1 000 000 contrôles dans les deux sens. Une limite augmentée
peut servir à diagnostiquer, jamais à remplacer le verdict de référence.

Matrice de foule complète, attendue en échec tant que les neuf cas persistent :

```sh
python tools/editor/tests/crowd_matrix.py build/Windows/native-dev/tools/editor/rgn.editor-report.exe build/handoff-crowd --unique-run
```

[Catalogue, transformations et oracle](../tools/editor/tests/CROWD_MATRIX.md).
`editor-crowd-diverse` ne sélectionne que les cas déjà réussis : son passage
n'est pas un 27/27. Garder le rejeu initial, puis varier ordre, échelle,
transformations, corps, dynamique et topologie pour tout correctif générique.

## Où intervenir

| Responsabilité | Point d'entrée |
| --- | --- |
| Contrôleur partagé des régions d’arrivée | [contrat](../native/internal/rgn/motion/control/arrival/controller.h), [implémentation](../native/src/motion/control/arrival/controller.cpp) |
| Frontière de recherche CBS, quotas et ordre | [kernel.h](../native/internal/rgn/motion/control/cbs/search/kernel.h) |
| Domaines de routes/délais, bornes et partitions | [relative.h](../native/internal/rgn/motion/control/cbs/domains/relative.h) |
| Pression d'occupation des alternatives | [contrat](../native/internal/rgn/engine/session/reservation_route_occupancy.h), [implémentation](../native/src/engine/session/navigation_reservation_occupancy.cpp) |
| Consommateurs Engine et Studio | [catalogue Engine](../native/src/engine/session/navigation_service_reservation_catalog.cpp), [catalogue Studio](../tools/editor/src/runner_reservation_catalog.cpp) |
| Régressions de composition | [coordination_variants.py](../tools/editor/tests/coordination_variants.py), [formation_routing.py](../tools/editor/tests/formation_routing.py) |
| Frameworks, ABI et Java | [carte](frameworks.md), [transport C](../native/src/ffi/readme.md), [SDK Java](../bindings/java/README.md), [matrice de parité](extensibility_audit.md) |

## Garde-fous de reprise

- `git status --short`, `git diff`, `git log -5` avant toute modification.
  À la préparation de cette passation, plusieurs fichiers natifs apparaissent
  modifiés sans diff textuel ; ne pas les normaliser ni les indexer en masse.
- `tools/editor/examples/port-montagne-2.json` est une scène personnelle non
  suivie, laissée intacte. Elle ne part pas dans un clone ; transmettre séparément
  si nécessaire. Les scènes de reproduction requises sont dans les preuves suivies.
- `main` uniquement, petits commits `[PLAN-001] fix: ...` ou ticket propriétaire.
  Ne pas ajouter les worktrees de référence sous `build/` aux racines VCS de l'IDE.
  Contrôle : `python tools/lint/check_ide_vcs.py`.
- Ne pas modifier `test/integrations/foxglove`. Garder Java indépendant des hôtes.
- Java : qualifications de types par package uniquement dans les imports,
  noms simples dans signatures, méthodes et Javadoc. Le garde
  `tools/lint/check_java_imports.py` est inclus dans CTest et les scopes Java.
  [Preuve](../test/benchmarks/reports/java-import-style-20261002/README.md).
- Les règles de lint sont dans le [README](../README.md#build)
  et l'[audit de duplication](../tools/lint/DUPLICATION.md). CLion est optionnel ;
  l'index MCP n'est pas un oracle sémantique. Aucun « zéro warning/duplication »
  global n'est établi : LINT-002 et ARCH-001 restent ouverts.
- Après une modification : anciens contrats, reproduction rouge/verte, variations,
  lint du périmètre et mesures appropriées. Mettre à jour les entrées existantes
  du suivi, conserver les preuves négatives ; ne plus empiler des checkpoints.

Cette passation vérifie les documents, leurs liens et la sélection des commandes.
Elle ne constitue ni un nouveau test complet sur machine vierge, ni la fermeture
des bugs listés. Le [rapport de consolidation](../test/benchmarks/reports/handoff-20261002/README.md)
délimite exactement les contrôles exécutés.
