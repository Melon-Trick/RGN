# Stratégie et décisions de développement

Consolidation du **18 octobre 2026**. Ce document porte les décisions et objectifs,
pas un journal de livraison. [tickets.md](tickets.md) est l'état courant,
[remaining.md](remaining.md) les actions, [debt.md](debt.md) les diagnostics.
[Passation et commandes](docs/HANDOFF.md).

Règle permanente : hard coding métier interdit, choix utilisateur transmis sous contrat, défauts omis issus du schéma partagé. Cinq défauts C++ du follower migrés et fabrique Java d’arrivée centralisée ; schéma/audit16, follower3, mouvement12/12 et Gradle FFM passent. [Défauts du follower sous contrat](test/benchmarks/reports/follower-config-source-20261012/README.md). Préréglages/fallbacks Studio et classification des coefficients techniques de suivi restent à migrer/vérifier dans leurs propriétaires ; aucune qualification globale.

## Ordre d'exécution actuel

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

Contrat public de guidance stationnaire livré C++/C/Java, ABI1.130 : noyau unique, 72 cas C/Java et 288 points identiques bit à bit ; quotas explicites et staging admis, sans autorité de mouvement. [Qualification et limites](test/benchmarks/reports/stationary-guidance-public-20261018/README.md). Parité C ABI/FFM et publication désormais exécutées Linux x86_64 : 72 cas/288 points identiques aux ports Windows ; 50 contrats initiaux et cinq ciblés finaux. Deux timeouts de garde conservés, audit réel et mutations isolées/fraîches sous délai inchangé. [Qualification Linux et limites](test/benchmarks/reports/stationary-guidance-linux-20261018/README.md). Préparation des plans de la transaction Studio isolée sous contrat privé injecté, configuration par valeur ; neuf contrats, GCC/Clang/sanitaires partiels et comparatif aligné sur12configurations passent. Guidance hors région et certification partagée encore à composer. [Contrat et limites](test/benchmarks/reports/arrival-plan-preparation-20261018/README.md).

Point de reprise PLAN-001 au 17 octobre : CBS livré, ABI1.125 : budget fixe et croissance temps/mémoire sous configuration utilisateur ; palier borné facteur1,25 à1s/64Mio rejoué sur huit catalogues à 24 agents,192 arrivées sûres. Décision utilisateur du14octobre : résolution des huit grands optimums exacts retirée des critères de clôture. Leurs refus au quota historique1M/4096/64Mio et lors des essais datés à1s/5s restent des limites documentées, avec les régressions conservées. Préparation séparée de la durée CBS, contrôle coopératif et physique hôte externe non qualifiée. Routage retenu : entrées et sorties compactées derrière le même contrat de données/projection pure, buffers au ledger, vues constantes, ordre/ownership/snapshots conservés, anciens stockages imbriqués retirés ; aucun réglage ou ABI ajouté. Dernier lot sortant : 3,049,893→766,987 allocations (−74.85%),562768–1688304 octets de routage retirés sur trois cartes, autres champs hors temps identiques. Chrono18.506→19.306s, contrôle19.853s : non-régression, aucun gain CPU global robuste revendiqué. Cinq catégories :45 variantes de publication/ordre/ownership/admission,GCC-Clang UBSan et522 observations identiques,191 contrats dont102 Studio/24 scènes,C++/C/Java-FFM/publication,Recast édité aller/retour,21 anciens contrats/comparatifs et192 arrivées passent dans ce périmètre. [Preuves actuelles et profils](test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md). [Contrat partagé et entrées](test/benchmarks/reports/incremental-packed-adjacency-20261014/README.md), [budget dynamique et limites](test/benchmarks/reports/cbs-adaptive-budget-20261012/README.md), [palier réaliste](test/benchmarks/reports/cbs-realistic-milestone-20261013/README.md). Périmètre de livraison CBS borné accepté et clos sur ces huit catalogues ; facteur et budgets restent choisis explicitement par l’utilisateur. Ground : cadence Studio et schémas conservés. Le kernel partagé omet les mises à jour de potentiel nulles pour la préférence libre CBS ; formations et traces historiques conservées. Sur la porte à seize, fenêtre/recherche5s explicites :25 806 504→23 881 944 unités (−7,46%),même plan/14 613 états/mémoire ; chrono de réservation1942,61→1924,99ms (gain observé modeste,non universel). 216audits :40/54 sous fenêtre historique et42/54 sous5s,aucun succès perdu,82plans identiques hors temps/travail. 77contrats dont13Studio/24scènes,Recast édité aller/retour,Java FFM/publication,21anciens contrats et comparatifs, huit catalogues bornés/192arrivées passent. Quatre profils avant et quatre après ; annulation/PMR et3072matrices sous GCC/Clang ASan/UBSan,lint strict ciblé passent. ABI1.126,défauts et quotas inchangés ; aucune qualification globale. Capsules réservées :37scènes/296arrivées par plateforme Windows/Linux,hauteurs0,8/1,2m, trois dynamiques et fenêtres10/20s explicites ;recherche1s/64Mio,observation60s. Six contrats Windows et37replays Linux,oracle limité avec contrôles négatifs et74relectures finales passent. Prévisions réactives :18/18 historiques et36/36 nouvelles variantes Windows/Linux passent,69contrats Windows dont17Studio et FFM/publication ;21contrats et21comparatifs de benchmarks, deux scènes à travail constant et quatre profils CPU qualifient ce périmètre, sans gain CPU global revendiqué. Sphères29/36 au profil historique :les sept alertes précèdent112terminaisons sûres au repos sous les mêmes réglages,Windows/Linux,en observation explicite3600pas et verdicts d’échec conservés. Les trois variantes lentes finissent à1832pas,au-delà des1800historiques. Lissages2/3/9 explicites :108/108 variantes de l’îlot Windows/Linux,1296arrivées par plateforme et108paires de trajectoires/arrivées identiques ;8/16sphères,trois dynamiques,deux poses,trois ordres. Prévisions≤110032octets/2Mio ;seuil1,25s et1800pas inchangés. [Qualification des familles](test/benchmarks/reports/ground-sphere-smoothing-20261016/README.md). [Diagnostic et limites](test/benchmarks/reports/ground-sphere-observation-20261016/README.md) ;parité publique qualifiée sur48configurations à quatre sur sol plat :192arrivées par port C++/C/Java Windows,48/48 C++ Linux. 44empreintes Linux identiques,quatre écarts de position mesurés≤1,48µm ;arrivées/pas/séparations conservés. Le rejeu C/Java de l’îlot à huit,les corps mixtes/inclinés et la physique hôte restent ouverts. [Parité bornée et limites](test/benchmarks/reports/ground-capsule-binding-parity-20261016/README.md). [Prévisions sous contrat et limites](test/benchmarks/reports/ground-intent-projection-20261016/README.md). [Qualification bornée des capsules](test/benchmarks/reports/ground-capsule-reservations-20261016/README.md). Porte/flux opposés :Catmull–Rom centripète explicite,36/36 scènes à huit Windows/Linux,288arrivées par plateforme ;à seize12/36,24échecs conservés par plateforme. Cinq gardes CTest dont12anciens cas et quatre profils CPU ;quotas et seuils inchangés. [Qualification et limites](test/benchmarks/reports/ground-topologies-20261016/README.md). Placement terminal isolé :quatre requêtes explicitement réparties dans les régions originales,2/4→4/4 et64arrivées avec l’ancien noyau ;aucun correctif natif livré. Recul expérimental retiré :67contrats/Java passants mais aucun gain de verdict sur72replays. [Diagnostic et limites](test/benchmarks/reports/ground-terminal-diagnosis-20261016/README.md). Noyau géométrique partagé hors Engine :1656propositions/compiler bit-identiques,GCC/Clang ASan/UBSan,15contrats/FFM/publication,19paires Studio identiques hors temps,21anciens contrats et comparatifs individuellement qualifiés (premier volume-query inconclusif conservé,puis contrôle isolé),profil public Engine sans perte/inconnu. [Contrats et limites](test/benchmarks/reports/ground-arrival-layout-kernel-20261016/README.md). Placement réactif explicite ABI 1.128 : périmètre à coût minimal natif sous contrats C++/C/Java, dispatch immuable et kernel d’affectation partagé, scratch O(n) admis ; grille historique conservée, choix désactivé par défaut. 50 contrats distincts Windows (49/50 puis 9/9 ciblés) et 50/50 Linux, FFM/publication ; 109/109 scènes, 1 312 arrivées et 109 audits par plateforme, plus 12/12 capsules verticales et 144 arrivées. Deux anciens refus résolus dans cette campagne, aucun succès perdu ; 103/109 traces exactes, six écarts ≤1,87 nm, mêmes arrivées/pas/refus ; 12 paires de capsules exactes. 21 contrats et 21 comparatifs individuellement qualifiés (premier contrôle inconclusif conservé), 21 binaires historiques identiques ; cinq profils sans perte signalée ni symbole inconnu, scratch de 9 784 octets à 64 participants. Onze unités strictes, fixture finale revue, 17 contrats documentaires et GCC/Clang ASan/UBSan ciblés ; défauts, budgets et baseline de 164 entrées inchangés. Reprise automatique indisponible corrigée :8variantes Ground/Volume par plateforme,48contrats Windows/48Linux,FFM/publication,strict2 et GCC/Clang ASan/UBSan ciblés ;refus visible sans mouvement,occupation conservée,réglages par défaut et budgets inchangés. [Service et limites](test/benchmarks/reports/ground-arrival-public-20261016/README.md). [Périmètre à coût minimal](test/benchmarks/reports/ground-perimeter-arrival-20261017/README.md), [Reprise et pistes écartées](test/benchmarks/reports/reservation-resume-20261017/README.md), [Placement réactif et limites](test/benchmarks/reports/ground-reactive-arrival-20261016/README.md). Arrivées proches corrigées : six flux lents, 18/18 replays Windows/Linux ; extension Linux 54/54 navigations et 216 arrivées, sans succès perdu ; 76 contrats Windows, 63 Linux, FFM/publication, 21 contrats/21 comparatifs et quatre profils. Qualification stricte des courbes 45/54 : neuf entrées de l’îlot ont deux plans courbes sur quatre, sans échec de navigation. [Preuves et limites](test/benchmarks/reports/ground-nearby-arrivals-20261017/README.md). Préparation des arrivées Studio : payload privé compacté, −2,80% à32, 14 paires de rapports identiques hors temps/stockage ;24 contrats Windows distincts (23/24 puis6/6, timeout initial conservé),19 Linux puis5 finaux, strict2 et GCC/Clang ASan/UBSan partiels. Démarrage contrôlé112,75→114,32ms, contrôle113,69ms : non-régression, aucun gain CPU ; deux profils. SDK/ABI/défauts inchangés. Le64 au quota omis2Mio reste refusé ; grille64/préparation3Mio explicites : 36/64 arrivées à60s,28 alertes conservées et verdict failed. [Preuves et limites](test/benchmarks/reports/ground-arrival-staging-20261017/README.md). Projection commune :36 événements/38 fins observées/26 non terminés sur ce profil ; mode9 explicite :38 événements/58 fins/six non terminés. Trois prototypes régressifs écartés. [Diagnostic d’accès et compteurs](test/benchmarks/reports/ground-crowd-access-20261017/README.md). Sonde native : six candidats géométriques contre les corps garés, trois contre tous les corps figés ; guidance de cette sonde non intégrée. Même état capturé avant le premier choix divergent : pas 467, quotas non épuisés ; la reprise d’une commande après changement du voisin régresse et reste exclue (mode 9 : 58→34 fins). Raffinement dyadique des détours après maintien collectif au repos exact : contrat privé distinguant direction et réentrée valide, sans mode/défaut/quota ajouté. 72 variantes et contrats GCC/Clang, 84 contrats Windows uniques, FFM/publication, 21 anciens contrats/comparatifs et deux profils qualifient ce périmètre. Quatre paires Linux64 conservent chaque réussite historique ; mode1 :36 événements inchangés, 38→40 fins tardives au repos ; mode9 :38/58 conservés. Tous les verdicts restent failed. Prévisions mode1 +35,2%, pic inchangé : aucun gain CPU revendiqué. [Qualification et limites](test/benchmarks/reports/ground-deferred-detours-20261017/README.md). Matrice historique rejouée sur deux exécutables gelés : 54 exécutions Linux, 18/27 navigations par rôle, 54 audits sûrs et 27 gardes individuels passants ; les 27 scènes sont byte-identiques aux originales, neuf refus inchangés et aucun succès perdu. [Rejeu et limites](test/benchmarks/reports/ground-historical-matrix-20261017/README.md). Occupation stationnaire des intentions sans contrôleur rétablie : récupération sur commande non nulle et garde commun avant publication. 72 variantes et deux contrôles directs, contrats GCC/Clang et sanitaires partiels, 58 contrats Windows puis quatre ciblés finaux avec FFM/publication ; 31 replays identiques hors chronométrage et sûrs. Avoidance seul remesuré, 20 autres exécutables identiques conservent leurs preuves ; refus du plafond streaming conservé. Sonde native : dérive supprimée, trois contournements privés admis, trois autres toujours non admis, verdict original failed ; guidance non intégrée. [Contrat et limites](test/benchmarks/reports/stationary-intent-publication-20261017/README.md). Capture sans rescan déjà qualifiée, temps O(1+P+I)→O(1+I), sans gain CPU global revendiqué. [Mesures datées](test/benchmarks/reports/controller-shared-snapshot-20261017/README.md). Proposition géométrique de fin de cohorte au repos livrée C++/C/Java, ABI1.129 ; registre des559exports aligné, quatre gardes de frontière passants et garde exact ajouté aux scopes bindings/rested-arrivals ([preuve](test/benchmarks/reports/rested-arrival-export-20261018/README.md)) : régions originales, précision inchangée, grant explicite, cohorte complète, scratch O(n) admis et sorties sans préfixe sur refus. 36 variantes, GCC/Clang, sanitaires ciblés, quatre unités strictes et complexité production≤9 ;27/27contrats Windows et FFM/publication passent, C11 direct Linux dans son périmètre. Trois compositions privées finissent64/64 en4/2/2489pas supplémentaires sous3600pas et3Mio explicites, sans barrières externes ni déplacement de voisin garé ;audits stricts et états/traces identiques au prototype de cohorte. Politique individuelle plus lente écartée, défauts/baseline164 conservés. Flamme finale sans perte ni symbole inconnu signalé, faits identiques ;captures refusée/perdue conservées, aucun gain CPU revendiqué. Transaction Studio au repos livrée dans son périmètre borné : permission explicite désactivée par défaut, propriétaire sous contrat, sources/stamps et publication de groupe. 50contrats Windows distincts,FFM/publication locale,GCC/Clang et sanitaires ciblés passent ;12replays initiaux et12transits par rôle sont validés. Capsules10/12 par rôle :deux configurations lentes bloquent aussi sans permission,24audits sûrs et aucune perte. Trois64 :58→64 et60→64 fins observées,rotation26 inchangée ;15replays Windows/Linux sûrs,alertes et verdicts failed conservés. Quatre benchmarks changés requalifiés,17identiques réutilisés ;plafond streaming toujours refusé. Flamme Studio courante sans perte/inconnu,faits identiques,aucun gain CPU global revendiqué. Le remplacement retient désormais son terrain indépendamment du plan source  ; Les quatre consommateurs de terrain identifiés sont découplés des plans sources ; 72 variantes et 50 contrats puis cinq contrôles finaux qualifient ce périmètre. Aucun gain CPU ni plafond RSS revendiqué. [Preuves et limites](test/benchmarks/reports/support-consumers-20261018/README.md).  [Preuves et limites](test/benchmarks/reports/studio-rested-retarget-20261018/README.md).  [Contrat, preuves et limites](test/benchmarks/reports/ground-rested-arrivals-20261018/README.md). [Construction, preuves et limites](test/benchmarks/reports/constrained-plan-construction-20261018/README.md). [Ownership antérieur](test/benchmarks/reports/memory-ledger-callbacks-20261018/README.md). Poursuivre les accès spatiaux des membres encore hors région et les deux configurations lentes de capsules, en préservant chaque réussite et refus. [Capture, garde individuel et limites](test/benchmarks/reports/ground-stopping-choice-20261017/README.md). [Candidat rejeté et garde de progression](test/benchmarks/reports/ground-interval-reserve-rejected-20261017/README.md). Les candidats spatiaux restent à admettre, budgets et stamps conservés. [Accès spatiaux et limites](test/benchmarks/reports/ground-route-access-20261017/README.md). Noyau de guidage stationnaire natif qualifié dans son périmètre privé : 216 variantes,32 contrats Windows/FFM/publication,GCC/Clang/sanitaires partiels,132392 enregistrements Recast identiques hors temps ;trois compositions privées64/64 en4/2/2489pas,ledgers finaux nuls. Reconstruction et certificat scalaire partagés,aucun nouveau réglage/ABI ;intégration produit de guidance encore ouverte. Support de remplacement Studio indépendant du plan source :45 variantes natives,64 publications répétées/128 remplacements,33 contrats Windows/FFM/publication,GCC/Clang et sanitaires partiels,strict4 ;anciens plans/courbes libérés et terrain valide. Trois continuations privées64/64 et faits JSON identiques. Les quatre consommateurs de terrain identifiés sont découplés des plans sources ; 72 variantes et 50 contrats puis cinq contrôles finaux qualifient ce périmètre. Aucun gain CPU ni plafond RSS revendiqué. [Preuves et limites](test/benchmarks/reports/support-consumers-20261018/README.md). Intégration produit de guidance encore ouverte. [Contrat et limites](test/benchmarks/reports/plan-support-ownership-20261018/README.md). [Cinq catégories et limites](test/benchmarks/reports/ground-guidance-kernel-20261018/README.md). Prochaine action : composer le contrat public C++/C/Java de guidance dans Studio, avec permission distincte, pour les membres encore hors région, reprendre les deux configurations lentes de capsules et préserver chaque succès ; poursuivre ensuite les neuf contre-exemples locaux et grandes réservations ; conserver ouvertes la parité C/Java à huit et les constantes de projection KIN-001.  Les grands refus Ground restent ouverts. [Quatre catégories et limites](test/benchmarks/reports/assignment-zero-potentials-20261016/README.md). Les optimisations futures de préparation/recherche répondent à un coût produit mesuré, sans exiger l’épuisement de toutes les pistes ni un optimum exact sur ces huit cas ; préserver corpus édités aller/retour, anciens benchmarks et consommateurs Studio. Le diagnostic CBS daté attribue68,75% du travail aux deux bornes ; [attribution](test/benchmarks/reports/cbs-work-refresh-20261012/README.md). Critère de livraison : plans bornés certifiés sur le catalogue fini, sécurité, paramètres utilisateur, mémoire et non-régression dans le périmètre qualifié. Le mode exact reste public avec ses garanties conditionnelles et refus explicites ; aucun fallback silencieux, défaut, seuil ou ABI modifié. [Périmètre accepté](docs/cbs_delivery_scope.md). Les huit exacts ne deviennent pas des arrivées certifiées et leur retrait du périmètre ne démontre aucune impossibilité de calcul. PLAN-001/ARCH-001 restent ouverts, sans qualification globale des boucles, GPU ou autres familles.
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
