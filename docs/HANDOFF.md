# Reprendre RGN

Passation du **18 octobre 2026**. Le lot de migration a validé Clang 22 Release,
le SDK installé C++/C/plugin et ses contrats de frontière ; qualification datée.
Transport CBS Java : propriétaire et six packages consommateurs déclarés,
13 gardes et bindings7/7, FFM/publication locale passent.
[Périmètre Java](../test/benchmarks/reports/java-cbs-transport-20261009/README.md).
Arrivées proches corrigées : six flux lents, 18/18 replays Windows/Linux ; extension Linux 54/54 navigations et 216 arrivées, sans succès perdu ; 76 contrats Windows, 63 Linux, FFM/publication, 21 contrats/21 comparatifs et quatre profils. Qualification stricte des courbes 45/54 : neuf entrées de l’îlot ont deux plans courbes sur quatre, sans échec de navigation. ABI 1.128, défauts et baseline164 inchangés. [Qualification ciblée](../test/benchmarks/reports/ground-nearby-arrivals-20261017/README.md). Ce lot ne constitue pas un passage global des 125 tests Studio ; le desktop est compilé, sans session GUI interactive. L’essai trop large a été rejeté après 137 passages et un échec sur 138 contrats exécutés ; les 16 contrats non exécutés sont repris dans le périmètre final.
CBS livré, ABI1.125 : budget fixe et croissance temps/mémoire sous configuration utilisateur ; palier borné facteur1,25 à1s/64Mio rejoué sur huit catalogues à 24 agents,192 arrivées sûres. Décision utilisateur du14octobre : résolution des huit grands optimums exacts retirée des critères de clôture. Leurs refus au quota historique1M/4096/64Mio et lors des essais datés à1s/5s restent des limites documentées, avec les régressions conservées. Préparation séparée de la durée CBS, contrôle coopératif et physique hôte externe non qualifiée. Routage retenu : entrées et sorties compactées derrière le même contrat de données/projection pure, buffers au ledger, vues constantes, ordre/ownership/snapshots conservés, anciens stockages imbriqués retirés ; aucun réglage ou ABI ajouté. Dernier lot sortant : 3,049,893→766,987 allocations (−74.85%),562768–1688304 octets de routage retirés sur trois cartes, autres champs hors temps identiques. Chrono18.506→19.306s, contrôle19.853s : non-régression, aucun gain CPU global robuste revendiqué. Cinq catégories :45 variantes de publication/ordre/ownership/admission,GCC-Clang UBSan et522 observations identiques,191 contrats dont102 Studio/24 scènes,C++/C/Java-FFM/publication,Recast édité aller/retour,21 anciens contrats/comparatifs et192 arrivées passent dans ce périmètre. [Preuves actuelles et profils](../test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md). [Contrat partagé et entrées](../test/benchmarks/reports/incremental-packed-adjacency-20261014/README.md), [budget dynamique et limites](../test/benchmarks/reports/cbs-adaptive-budget-20261012/README.md), [palier réaliste](../test/benchmarks/reports/cbs-realistic-milestone-20261013/README.md). Périmètre de livraison CBS borné accepté et clos sur ces huit catalogues ; facteur et budgets restent choisis explicitement par l’utilisateur. Ground : cadence Studio et schémas conservés. Le kernel partagé omet les mises à jour de potentiel nulles pour la préférence libre CBS ; formations et traces historiques conservées. Sur la porte à seize, fenêtre/recherche5s explicites :25 806 504→23 881 944 unités (−7,46%),même plan/14 613 états/mémoire ; chrono de réservation1942,61→1924,99ms (gain observé modeste,non universel). 216audits :40/54 sous fenêtre historique et42/54 sous5s,aucun succès perdu,82plans identiques hors temps/travail. 77contrats dont13Studio/24scènes,Recast édité aller/retour,Java FFM/publication,21anciens contrats et comparatifs, huit catalogues bornés/192arrivées passent. Quatre profils avant et quatre après ; annulation/PMR et3072matrices sous GCC/Clang ASan/UBSan,lint strict ciblé passent. ABI1.126,défauts et quotas inchangés ; aucune qualification globale. Capsules réservées :37scènes/296arrivées par plateforme Windows/Linux,hauteurs0,8/1,2m, trois dynamiques et fenêtres10/20s explicites ;recherche1s/64Mio,observation60s. Six contrats Windows et37replays Linux,oracle limité avec contrôles négatifs et74relectures finales passent. Prévisions réactives :18/18 historiques et36/36 nouvelles variantes Windows/Linux passent,69contrats Windows dont17Studio et FFM/publication ;21contrats et21comparatifs de benchmarks, deux scènes à travail constant et quatre profils CPU qualifient ce périmètre, sans gain CPU global revendiqué. Sphères29/36 au profil historique :les sept alertes précèdent112terminaisons sûres au repos sous les mêmes réglages,Windows/Linux,en observation explicite3600pas et verdicts d’échec conservés. Les trois variantes lentes finissent à1832pas,au-delà des1800historiques. Lissages2/3/9 explicites :108/108 variantes de l’îlot Windows/Linux,1296arrivées par plateforme et108paires de trajectoires/arrivées identiques ;8/16sphères,trois dynamiques,deux poses,trois ordres. Prévisions≤110032octets/2Mio ;seuil1,25s et1800pas inchangés. [Qualification des familles](../test/benchmarks/reports/ground-sphere-smoothing-20261016/README.md). [Diagnostic et limites](../test/benchmarks/reports/ground-sphere-observation-20261016/README.md) ;parité publique qualifiée sur48configurations à quatre sur sol plat :192arrivées par port C++/C/Java Windows,48/48 C++ Linux. 44empreintes Linux identiques,quatre écarts de position mesurés≤1,48µm ;arrivées/pas/séparations conservés. Le rejeu C/Java de l’îlot à huit,les corps mixtes/inclinés et la physique hôte restent ouverts. [Parité bornée et limites](../test/benchmarks/reports/ground-capsule-binding-parity-20261016/README.md). [Prévisions sous contrat et limites](../test/benchmarks/reports/ground-intent-projection-20261016/README.md). [Qualification bornée des capsules](../test/benchmarks/reports/ground-capsule-reservations-20261016/README.md). Porte/flux opposés :Catmull–Rom centripète explicite,36/36 scènes à huit Windows/Linux,288arrivées par plateforme ;à seize12/36,24échecs conservés par plateforme. Cinq gardes CTest dont12anciens cas et quatre profils CPU ;quotas et seuils inchangés. [Qualification et limites](../test/benchmarks/reports/ground-topologies-20261016/README.md). Placement terminal isolé :quatre requêtes explicitement réparties dans les régions originales,2/4→4/4 et64arrivées avec l’ancien noyau ;aucun correctif natif livré. Recul expérimental retiré :67contrats/Java passants mais aucun gain de verdict sur72replays. [Diagnostic et limites](../test/benchmarks/reports/ground-terminal-diagnosis-20261016/README.md). Noyau géométrique partagé hors Engine :1656propositions/compiler bit-identiques,GCC/Clang ASan/UBSan,15contrats/FFM/publication,19paires Studio identiques hors temps,21anciens contrats et comparatifs individuellement qualifiés (premier volume-query inconclusif conservé,puis contrôle isolé),profil public Engine sans perte/inconnu. [Contrats et limites](../test/benchmarks/reports/ground-arrival-layout-kernel-20261016/README.md). Placement réactif explicite ABI 1.128 : périmètre à coût minimal natif sous contrats C++/C/Java, dispatch immuable et kernel d’affectation partagé, scratch O(n) admis ; grille historique conservée, choix désactivé par défaut. 50 contrats distincts Windows (49/50 puis 9/9 ciblés) et 50/50 Linux, FFM/publication ; 109/109 scènes, 1 312 arrivées et 109 audits par plateforme, plus 12/12 capsules verticales et 144 arrivées. Deux anciens refus résolus dans cette campagne, aucun succès perdu ; 103/109 traces exactes, six écarts ≤1,87 nm, mêmes arrivées/pas/refus ; 12 paires de capsules exactes. 21 contrats et 21 comparatifs individuellement qualifiés (premier contrôle inconclusif conservé), 21 binaires historiques identiques ; cinq profils sans perte signalée ni symbole inconnu, scratch de 9 784 octets à 64 participants. Onze unités strictes, fixture finale revue, 17 contrats documentaires et GCC/Clang ASan/UBSan ciblés ; défauts, budgets et baseline de 164 entrées inchangés. Reprise automatique indisponible corrigée :8variantes Ground/Volume par plateforme,48contrats Windows/48Linux,FFM/publication,strict2 et GCC/Clang ASan/UBSan ciblés ;refus visible sans mouvement,occupation conservée,réglages par défaut et budgets inchangés. [Service et limites](../test/benchmarks/reports/ground-arrival-public-20261016/README.md). [Périmètre à coût minimal](../test/benchmarks/reports/ground-perimeter-arrival-20261017/README.md), [Reprise et pistes écartées](../test/benchmarks/reports/reservation-resume-20261017/README.md), [Placement réactif et limites](../test/benchmarks/reports/ground-reactive-arrival-20261016/README.md). Arrivées proches corrigées : six flux lents, 18/18 replays Windows/Linux ; extension Linux 54/54 navigations et 216 arrivées, sans succès perdu ; 76 contrats Windows, 63 Linux, FFM/publication, 21 contrats/21 comparatifs et quatre profils. Qualification stricte des courbes 45/54 : neuf entrées de l’îlot ont deux plans courbes sur quatre, sans échec de navigation. [Preuves et limites](../test/benchmarks/reports/ground-nearby-arrivals-20261017/README.md). Préparation des arrivées Studio : payload privé compacté, −2,80% à32, 14 paires de rapports identiques hors temps/stockage ;24 contrats Windows distincts (23/24 puis6/6, timeout initial conservé),19 Linux puis5 finaux, strict2 et GCC/Clang ASan/UBSan partiels. Démarrage contrôlé112,75→114,32ms, contrôle113,69ms : non-régression, aucun gain CPU ; deux profils. SDK/ABI/défauts inchangés. Le64 au quota omis2Mio reste refusé ; grille64/préparation3Mio explicites : 36/64 arrivées à60s,28 alertes conservées et verdict failed. [Preuves et limites](../test/benchmarks/reports/ground-arrival-staging-20261017/README.md). Projection commune :36 événements/38 fins observées/26 non terminés sur ce profil ; mode9 explicite :38 événements/58 fins/six non terminés. Trois prototypes régressifs écartés. [Diagnostic d’accès et compteurs](../test/benchmarks/reports/ground-crowd-access-20261017/README.md). Sonde native : six candidats géométriques contre les corps garés, trois contre tous les corps figés ; guidance de cette sonde non intégrée. Même état capturé avant le premier choix divergent : pas 467, quotas non épuisés ; la reprise d’une commande après changement du voisin régresse et reste exclue (mode 9 : 58→34 fins). Raffinement dyadique des détours après maintien collectif au repos exact : contrat privé distinguant direction et réentrée valide, sans mode/défaut/quota ajouté. 72 variantes et contrats GCC/Clang, 84 contrats Windows uniques, FFM/publication, 21 anciens contrats/comparatifs et deux profils qualifient ce périmètre. Quatre paires Linux64 conservent chaque réussite historique ; mode1 :36 événements inchangés, 38→40 fins tardives au repos ; mode9 :38/58 conservés. Tous les verdicts restent failed. Prévisions mode1 +35,2%, pic inchangé : aucun gain CPU revendiqué. [Qualification et limites](../test/benchmarks/reports/ground-deferred-detours-20261017/README.md). Matrice historique rejouée sur deux exécutables gelés : 54 exécutions Linux, 18/27 navigations par rôle, 54 audits sûrs et 27 gardes individuels passants ; les 27 scènes sont byte-identiques aux originales, neuf refus inchangés et aucun succès perdu. [Rejeu et limites](test/benchmarks/reports/ground-historical-matrix-20261017/README.md). Occupation stationnaire des intentions sans contrôleur rétablie : récupération sur commande non nulle et garde commun avant publication. 72 variantes et deux contrôles directs, contrats GCC/Clang et sanitaires partiels, 58 contrats Windows puis quatre ciblés finaux avec FFM/publication ; 31 replays identiques hors chronométrage et sûrs. Avoidance seul remesuré, 20 autres exécutables identiques conservent leurs preuves ; refus du plafond streaming conservé. Sonde native : dérive supprimée, trois contournements privés admis, trois autres toujours non admis, verdict original failed ; guidance non intégrée. [Contrat et limites](../test/benchmarks/reports/stationary-intent-publication-20261017/README.md). Capture sans rescan déjà qualifiée, temps O(1+P+I)→O(1+I), sans gain CPU global revendiqué. [Mesures datées](../test/benchmarks/reports/controller-shared-snapshot-20261017/README.md). Proposition géométrique de fin de cohorte au repos livrée C++/C/Java, ABI1.129 ; registre des559exports aligné, quatre gardes de frontière passants et garde exact ajouté aux scopes bindings/rested-arrivals ([preuve](../test/benchmarks/reports/rested-arrival-export-20261018/README.md)) : régions originales, précision inchangée, grant explicite, cohorte complète, scratch O(n) admis et sorties sans préfixe sur refus. 36 variantes, GCC/Clang, sanitaires ciblés, quatre unités strictes et complexité production≤9 ;27/27contrats Windows et FFM/publication passent, C11 direct Linux dans son périmètre. Trois compositions privées finissent64/64 en4/2/2489pas supplémentaires sous3600pas et3Mio explicites, sans barrières externes ni déplacement de voisin garé ;audits stricts et états/traces identiques au prototype de cohorte. Politique individuelle plus lente écartée, défauts/baseline164 conservés. Flamme finale sans perte ni symbole inconnu signalé, faits identiques ;captures refusée/perdue conservées, aucun gain CPU revendiqué. Transaction Studio au repos livrée dans son périmètre borné : permission explicite désactivée par défaut, propriétaire sous contrat, sources/stamps et publication de groupe. 50contrats Windows distincts,FFM/publication locale,GCC/Clang et sanitaires ciblés passent ;12replays initiaux et12transits par rôle sont validés. Capsules10/12 par rôle :deux configurations lentes bloquent aussi sans permission,24audits sûrs et aucune perte. Trois64 :58→64 et60→64 fins observées,rotation26 inchangée ;15replays Windows/Linux sûrs,alertes et verdicts failed conservés. Quatre benchmarks changés requalifiés,17identiques réutilisés ;plafond streaming toujours refusé. Flamme Studio courante sans perte/inconnu,faits identiques,aucun gain CPU global revendiqué. Le remplacement retient désormais son terrain indépendamment du plan source ;Quatre consommateurs de terrain découplés des plans :observations/formations Studio,formations Engine et BodySupport. Deux régressions rouges/vertes,72 signatures géométriques inchangées et rétentions72→0 ;50 contrats Windows/FFM/publication puis5finaux sur includes seuls,GCC/Clang/sanitaires partiels. Corps de fonctions inchangés lors de la réparation des includes ;comparatif privé aligné14,597→15,404s,contrôle15,112s sous seuil inchangé,aucun gain CPU. Les21binaires historiques restent identiques. Aucun réglage,ABI ni plafond RSS ajouté. [Contrats et limites](../test/benchmarks/reports/support-consumers-20261018/README.md).  [Preuves et limites](../test/benchmarks/reports/studio-rested-retarget-20261018/README.md).  [Contrat, preuves et limites](../test/benchmarks/reports/ground-rested-arrivals-20261018/README.md). [Construction, preuves et limites](../test/benchmarks/reports/constrained-plan-construction-20261018/README.md). [Ownership antérieur](../test/benchmarks/reports/memory-ledger-callbacks-20261018/README.md). Poursuivre les accès spatiaux des membres encore hors région et les deux configurations lentes de capsules, en préservant chaque réussite et refus. [Capture, garde individuel et limites](../test/benchmarks/reports/ground-stopping-choice-20261017/README.md). [Candidat rejeté et garde de progression](../test/benchmarks/reports/ground-interval-reserve-rejected-20261017/README.md). Les candidats spatiaux restent à admettre, budgets et stamps conservés. [Accès spatiaux et limites](../test/benchmarks/reports/ground-route-access-20261017/README.md). Noyau de guidage stationnaire natif qualifié dans son périmètre privé : 216 variantes,32 contrats Windows/FFM/publication,GCC/Clang/sanitaires partiels,132392 enregistrements Recast identiques hors temps ;trois compositions privées64/64 en4/2/2489pas,ledgers finaux nuls. Reconstruction et certificat scalaire partagés,aucun nouveau réglage/ABI ;intégration produit de guidance encore ouverte. Support de remplacement Studio indépendant du plan source :45 variantes natives,64 publications répétées/128 remplacements,33 contrats Windows/FFM/publication,GCC/Clang et sanitaires partiels,strict4 ;anciens plans/courbes libérés et terrain valide. Trois continuations privées64/64 et faits JSON identiques. Quatre consommateurs de terrain découplés des plans :observations/formations Studio,formations Engine et BodySupport. Deux régressions rouges/vertes,72 signatures géométriques inchangées et rétentions72→0 ;50 contrats Windows/FFM/publication puis5finaux sur includes seuls,GCC/Clang/sanitaires partiels. Corps de fonctions inchangés lors de la réparation des includes ;comparatif privé aligné14,597→15,404s,contrôle15,112s sous seuil inchangé,aucun gain CPU. Les21binaires historiques restent identiques. Aucun réglage,ABI ni plafond RSS ajouté. [Contrats et limites](../test/benchmarks/reports/support-consumers-20261018/README.md). Intégration produit de guidance encore ouverte. [Contrat et limites](../test/benchmarks/reports/plan-support-ownership-20261018/README.md). [Cinq catégories et limites](../test/benchmarks/reports/ground-guidance-kernel-20261018/README.md). Prochaine action : composer le contrat public C++/C/Java de guidance dans Studio, avec permission distincte, pour les membres encore hors région, reprendre les deux configurations lentes de capsules et préserver chaque succès ; poursuivre ensuite les neuf contre-exemples locaux et grandes réservations ; conserver ouvertes la parité C/Java à huit et les constantes de projection KIN-001.  Les grands refus Ground restent ouverts. [Quatre catégories et limites](../test/benchmarks/reports/assignment-zero-potentials-20261016/README.md). Les optimisations futures de préparation/recherche répondent à un coût produit mesuré, sans exiger l’épuisement de toutes les pistes ni un optimum exact sur ces huit cas ; préserver corpus édités aller/retour, anciens benchmarks et consommateurs Studio. Le diagnostic CBS daté attribue68,75% du travail aux deux bornes ; [attribution](../test/benchmarks/reports/cbs-work-refresh-20261012/README.md). Critère de livraison : plans bornés certifiés sur le catalogue fini, sécurité, paramètres utilisateur, mémoire et non-régression dans le périmètre qualifié. Le mode exact reste public avec ses garanties conditionnelles et refus explicites ; aucun fallback silencieux, défaut, seuil ou ABI modifié. [Périmètre accepté](cbs_delivery_scope.md). Les huit exacts ne deviennent pas des arrivées certifiées et leur retrait du périmètre ne démontre aucune impossibilité de calcul. PLAN-001/ARCH-001 restent ouverts, sans qualification globale des boucles, GPU ou autres familles.
Contrat public de guidance stationnaire livré C++/C/Java, ABI1.130 : noyau unique, 72 cas C/Java et 288 points identiques bit à bit ; quotas explicites et staging admis, sans autorité de mouvement. [Qualification et limites](../test/benchmarks/reports/stationary-guidance-public-20261018/README.md). Parité C ABI/FFM et publication désormais exécutées Linux x86_64 : 72 cas/288 points identiques aux ports Windows ; 50 contrats initiaux et cinq ciblés finaux. Deux timeouts de garde conservés, audit réel et mutations isolées/fraîches sous délai inchangé. [Qualification Linux et limites](../test/benchmarks/reports/stationary-guidance-linux-20261018/README.md). Préparation des plans de la transaction Studio isolée sous contrat privé injecté, configuration par valeur ; neuf contrats, GCC/Clang/sanitaires partiels et comparatif aligné sur12configurations passent. Guidance hors région et certification partagée encore à composer. [Contrat et limites](../test/benchmarks/reports/arrival-plan-preparation-20261018/README.md).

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
recompiler Java avec un second runner. `--plan` affiche la sélection sans exécuter.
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
