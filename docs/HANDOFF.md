# Reprendre RGN

Passation du **7 octobre 2026**. RGN compile sous Clang 22 Release ; SDK
installé C++/C/plugin et contrats de frontière validés dans le lot de migration.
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
[Build et limites](../test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Deux refus GCC historiques des fixtures CBS corrigés (copie de boucle et masquage du membre mémoire), rouge/vert conservé, trois layouts et capacité3, CTest de domaine et launcher3/captures inspectées ; seuils inchangés. [Preuve GCC actuelle](../test/benchmarks/reports/cbs-fixture-portability-20261006/README.md).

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
appliquée dans chaque lot. État au 7 octobre : Objectif canonique corrigé dans la composition CBS : admission temporelle sous contrat, preuve dyadique complète et famille exacte/conservatrice séparées, parcours unique et slots64 conservés. Six régressions rouge/verte, deux substitutions chacune6 720 cas/31 248 feuilles, 12 240 admissions rationnelles et helper847/3 388. 405 domaines temporels/11 664 préfixes, arrivée physique vérifiée, chacun1 722 préfixes matching/48 transitions/48 seuils PMR/576 refus numériques ; 1 728 traces historiques exactes. Clang22/Linux et GCC13/Windows, CBS11/Recast18/coordination35 et Java/publication passent ; strict3, admission17/preuve7/plancher3/somme6/dispatch1, fixtures nouvelles≤17 après verify27→15. Dix Studio exacts, deux12 arrivées et huit24 refusés au quota ; 19 benchmarks identiques, navigation-engine et catalogues passent les comparatifs contrôlés sans gain CPU revendiqué. Les enveloppes toutes routes restent qualifiées hors moteur : la preuve exacte + encadrement corrige le coût global sans repayer leur couverture. Streaming échec/inconclusif, autres domaines/plateformes et SRP globale restent ouverts ; aucune qualification globale. Cache CBS courant : représentation relative sans perte56→32 octets,4096 slots inchangés sur les cinq replays ; cache premier contact2048 distinct, historique147 et objectif dyadique conservés. Contrat de représentation explicite, Full/Packed dans leurs fichiers et composition centrale par capacités, hash complet et fallback facturé ; aucune identité opaque hôte tronquée. Sélection directe possédée const, stockage/enrichissement/kernel partagés, propriétaire PMR non copiable/mobile ; aucun mode public ni ABI changé. Cinq catégories :3125 frontières,25 pools,16 dispatchs et départs extrêmes ;165120 requêtes et324 mondes/125712 requêtes physiques par représentation avec stratégies directe/possédée, transformations/échelles/quanta/ordres et refus hit. Clang/GCC Linux-Windows/ASan/UBSan, NDEBUG actif ; deux unités réelles strictes, nouvelles fonctions≤15/seuil17. Fonctions historiques constrainedPairBounds22 et retainedCapacityOwnership23 restent sous ARCH-001. CBS11/Recast18/coordination35/Gradle check-nativeTest-publication passent sur sources intégrées ;21 anciens consommateurs et cinq Studio par identité SHA bibliothèque/headless. Seul champ modifié dans les cinq replays : pic PMR−98304 octets ; comparateur exact initial rouge conservé, autres champs non temporels égaux, deux12 arrivées et trois24 au quota. Studio Windows réel, CTest domaine et launcher3 passent, deux captures inspectées.19/20 benchmarks byte identiques ; moteur absolu et huit rondes contrôlées, huit catalogues2/16/64/128 aller/retour avec41 métriques et timings natif/processus passent, seuils inchangés. Deux slots compact privé refusé contre cette nouvelle référence :24 pics PMR+37008/+17704/+35504, états+45/+21/+54 au million ;12 travail−2726/−71. Harness privé initial de substitution supersédé conservé puis corrigé :247680 requêtes/Direct-OwnedOffset-TwoChoice, collision3→2 et refus ; Linux Clang/GCC/ASan passent, Windows/strict/timing privés non qualifiés. Essais canoniques/intervalles toujours privés refusés ; seulement deux partitions couvertes sous historique optimiste, aucune garantie externe transférée. Focal privé mesuré le7 octobre :contrats Open/priorités et kernel/admission/rétention partagés ;256 traces/12288 pops,384 recherches/49152 combinaisons et56745 estimations héritées, refus numériques/PMR/ownership. 4096 plafonds rationnels, rouge1626 corrigé, Clang/GCC Linux-Windows/ASan pour coût1,25 ; strict contrôleur≤11/fixture≤7, seuil17 et recherche historique22 conservés. Coût1,25 :4/5 arrivées,24 aller920890 et transformé853290 contrôles/sécurité, retour24 au quota ;12 retour+109714 contrôles/+7072 PMR. Écart1,25 améliore les12 mais les trois24 restent au quota ;1,5 égale1,25 dans tous les champs non temporels de ces cinq scènes. Anciens consommateurs bornés18/21 :trois minimums exacts refusés, aucune substitution activée ;facteur1 reprend21/21 et les contrats exacts. Premier replay supersédé pour reconstruction chevauchée conservé ;mesures retenues sur binaires figés avec snapshots/SHA. Archive focal333 entrées/11604330 octets CRC/SHA Linux-Windows ; aucun CPU contrôlé, solver externe, mode public ou parité C/Java focal qualifiés ;main natif inchangé, les huit refus24 exacts restent ouverts. Open exact intégré le7 octobre :contrats Queue/Order/Factory séparés, heap PMR possédé non copiable/mobile, CbsFrontier conserve admission/quota/rebind/rétention ;CBS physique et MAPF consomment le même port, aucune variante focale ni ABI activée. Cinq catégories :48 traces/33952 opérations, ties/pointeurs/allocations/pics identiques au heap original ;état de factory move-only détruit avant utilisation, refus/canonical quota/clear/reprise et ownership ;Clang/GCC Linux-Windows/ASan/UBSan NDEBUG et anciens56/60 cas/128 recherches/16384 combinaisons/six bornes. Fixture stricte≤8 et nouveaux headers intégrés≤17 ;trois diagnostics initiaux conservés puis corrigés. Revue ciblée de deux unités intégrées, portée headers privée explicite ;inventaire élargi propriétaires inchangés searchReservationCbs22, MAPF path29/conflicts21/run67 reste ARCH-001/PLAN-001. Sources intégrées CBS11/Recast18/coordination35/Gradle check-nativeTest-publication et Studio Windows/CTest domaine/launcher3 passent, deux captures inspectées.23 anciens consommateurs C++/C CBS-Recast-MAPF et cinq Studio transférés par identité SHA bibliothèque/headless ;tous champs non temporels exacts, deux12 arrivées et trois24 au quota. 19/20 benchmarks byte identiques ;moteur absolu/huit rondes et huit catalogues2/16/64/128 aller-retour/41 métriques natif-processus passent sous contrôles stables/seuils inchangés ;moteur33.975→35.151ms, processus524.117→521.666ms, natif425.260→426.246ms, aucun gain CPU annoncé. Archive Open311 entrées/4526740 octets CRC/SHA Linux-Windows ;1486/1488 entrées natives source-like de référence inchangées, pas de qualification globale. Études ordinales privées et matrice complète le7 octobre :noyau focal sous Open possédé courant, borne/plancher/préférences séparés dans leurs fichiers ;512 traces/24576 pops coût/ties,768/36864 serial principal,16 ties forcés,4096 plafonds rationnels par compilation,384 recherches/49152 combinaisons et refus/ownership. Clang/GCC Linux-Windows/ASan/UBSan NDEBUG, deux unités strictes par variante, max11/17/11 et seuil17 inchangé. Inversion des ties égale le coût précédent dans tous les champs non temporels des cinq scènes ;serial principal3/5, perd24 aller, retour24 quota, transformé833189/coût132,683340. Coût guidé sur huit24 historiques :5/8 arrivées privées, travail920890/544321/870307/853290 aller-simple/mixte/ordre/repère et556050 retour mixte ;trois retours standard/ordre/repère au million. Deux12 arrivent, soit7/10 contre2/10 exact ;objectifs modifiés, oracle corps balayés sûr et quotas inchangés. Cinq références exactes complémentaires fraîchement rejouées, cinq héritées par identité SHA Open ;sources et binaires figés/vérifiés. Anciens21 consommateurs par variante18/21, trois minimums exacts toujours refusés et retenus. Topologies Studio :12/12 exact et12/12 coût privé sur entrepôt/corniche/anneaux/puits, aller-retour, LPA*/D* Lite Ground et Volume ordinaire explicite ;consommateurs/configuration/finalité/sécurité vérifiés sans relaxer les graphes fins. Archive ordinal472 entrées/19219734 octets CRC/SHA Linux-Windows ; aucun CPU contrôlé, mode public ou parité focale C/Java/Studio ;production native a147327f inchangée, ses huit refus24 exacts restent ouverts. Recherche CBS bornée publique intégrée le7 octobre :familles exact/boundedArrival sous CbsSearchStrategy, implémentations séparées et table immuable centrale ;kernel/admission/partitions/budgets/certificats/rétention communs, recherche11. Factory et plafond possèdent le facteur ;PMR non copiable/mobile, plancher/préférence/plafond sous contrats distincts, helper numérique technique partagé. Schéma commun exact/facteur1, ABI1.122 append64 avec préfixes40/48 et groupe64 conservés, queues partielles/reserved refusés ;contrat prouvant les vieux defaults indépendamment de la valeur produit. Java constructeurs4/5 préservés, configuration/transport uniquement ;Studio catalogue de capacités, sélecteur/facteur/scènes/snapshots/rapports et anciens documents exact/un. Cinq catégories :384 traces/18432 pops,2304 graphes/294912 combinaisons,16414 plafonds rationnels et ancien56/60 ;Clang/GCC Linux-Windows/ASan/UBSan NDEBUG. Trois facteurs physiques1/1,25/2 sur trois largeurs256 catalogues, optimum indépendant et corps balayés. Revue stricte unités/headers modifiés≤17, C main24→15 ;MAPF29/21/67 et anciennes fixtures22/23 restent ouverts. CBS15/Recast18/coordination36/Gradle check-nativeTest-Javadoc-publication et outillage passent. 49 Studio :dix exacts/dix bornés1,25/cinq facteur1, puis12 cartes par mode sur quatre topologies/deux sens ;oracles physiques tous passants, cinq exacts/facteur1 égaux hors temps et dix bornés identiques au privé retenu. Deux12 arrivent et cinq des huit24 bornés arrivent ;trois retours refusés, tous huit24 exacts refusés. Les six essais retours aux facteurs1,5/2 restent refusés sans hausse de quotas. Windows desktop/domaine/Studio borné et launcher3, deux captures inspectées. 19/20 benchmarks byte identiques sur références complètes compatibles avec leur ABI ;moteur absolu/huit rondes contrôlées et huit catalogues2/16/64/128 aller-retour/41 métriques et timings passent sous gardes originaux ;aucun gain CPU du focal qualifié. Admission bornée vérifiant IEEE binary64/arrondi au plus proche/subnormales graduelles via le service mathématique partagé ;trois autres modes d'arrondi refusés sans mutation de l'appelant sur quatre builds. Le changement final de binaire est requalifié par49 replays et six variantes de retours fraîchement exécutés, garde source stable passant ;scopes/Java/publication, Studio Windows, strict2 et benchmarks/catalogues contrôlés rejoués. Anciens refus de garde source et du gardien de test non déplaçable conservés. Contrats publics Doxygen et stratégie enregistrée ;garde global rouge sur12 en-têtes déjà non documentés dans HEAD, suivi LINT-002. Archive publique1004 entrées/24312814 octets CRC/SHA Linux-Windows ;1481/1496 entrées natives de référence inchangées. Aucun ticket clos ni qualification globale. Guidages privés de conflits refusés le7 octobre :préférences basse/haute/milieu sous contrat de score et ordre immuable, complétion séparée facturant les lectures manquantes au port original ;moteur/domaines/planchers/budgets/publication partagés. Par préférence/build :129 dimensions,46656 triples/politique,768 graphes appariés/1536 recherches/393216 combinaisons, Clang/GCC Linux-Windows/ASan/UBSan/NDEBUG ;six frontières quota/interruption/normalisation/unsupported/port nul pour la complétion. Quatre unités réelles strictes, maximum12/seuil17.20 replays physiques facteur1,25 :deux12 arrivées par préférence, trois24 retour/ordre/repère toujours au quota ;six retours1,5/2 complets encore refusés, sécurité/caps/configuration consommée conservées. Complet :travail12 aller220537→150488 et retour273689→170438, aucun gain CPU ;bas observé+840 PMR ordre/repère, milieu+78048 standard. Métadonnées privées ajoutent8 octets/nœud y compris exact :Option88→96/relatif104→112, architecture de stockage impropre à intégrer telle quelle. Aucun guidage activé ;source64/bibliothèque/headless de production78fc4abe inchangés, preuves publiques conservées par SHA. Archive419 entrées/3664546 octets CRC/SHA Linux-Windows, image native inspectée. Transitions privées qualifiées sous port de valeurs copiées :quatre builds/NDEBUG,768 graphes appariés par build égaux en résultat/travail/admission/PMR, revue réelle13/seuil17 et cinq replays identiques hors temps au relevé complet. Retours24 :107/142/142 parents sélectionnés au million,132/164/164 enfants préparés ;conflits réduits30,3%/26,8%/26,8%, routes encore ouvertes. Buffer privé2752512 octets hors PMR, aucune activation ni CPU/mémoire totale qualifiés. Archive102 entrées CRC/SHA Linux-Windows, figure inspectée. Travail CBS livré qualifié sous ports readonly/copiés :préparations691603/645078/645469 unités, partitions162789/209309/208950 sur les trois retours au million. Absence/interruption et unités déjà admises conservées, union des scopes sans double compte ;aucune nouvelle lecture physique, taille de Node inchangée. Quatre builds/NDEBUG et768 graphes appariés par build égaux en résultat/travail/admission/PMR ;revue réelle13/seuil17, cinq replays exacts hors temps. Premier refus de cycle de vie des ports corrigé, bibliothèque/headless privés byte identiques et replays transférés par SHA ;buffer327680 octets hors PMR, aucune activation/qualification CPU. Archive160 entrées CRC/SHA et image inspectée. Priorités ordinales privées plancher/axes/choix qualifiées sous contrats, Node88/104 inchangés :quatre builds/NDEBUG,768 graphes appariés par priorité/build,384 paires exact/facteur1 identiques en résultat/travail/admission/PMR ;ordres stricts32768 triples par score, revue réelle11/seuil17. Quinze Studio facteur1,25 sûrs/caps conservés :deux12 arrivent par priorité, trois24 retours toujours au million avec PMR augmenté. Axes réduit travail12 à141909/169695 ;choix égale axes hors temps sur cinq scènes, sans équivalence générale ni gain CPU. Sources/binaires livrés inchangés, aucune priorité activée ;archive163 entrées CRC/SHA et figure inspectée. Bornes unaire/retenue privées refusées :deux12 arrivées par politique, trois24 retours toujours au million avec PMR augmenté ;Node88/104 conservés, aucune activation/CPU/optimum fini élargi qualifiés. Quatre builds/NDEBUG,129 dimensions/trois échelles, refus numériques/cycle de vie/cache inconnu-noPath/interruption ;revue réelle12/13,seuil17. Copies de composition et producteur isolé corrigés, sources/binaires finaux identiques aux dix replays par SHA ;archive232 entrées CRC/SHA, image inspectée. Prochaine action :qualifier puis intégrer la sélection du conflit aux arrivées cumulées maximales, derrière le port existant, sur tous les catalogues/anciens consommateurs/Recast/Java et timings ;un rang ordinal ne remplace pas une preuve de collision ou de coût. ARCH-001/PLAN-001 restent ouverts. Les autres chantiers restent ouverts. [Bornes affaiblies refusées, quatre catégories](../test/benchmarks/reports/cbs-bound-effort-refused-20261007/README.md), [Priorités ordinales refusées, cinq catégories](../test/benchmarks/reports/cbs-progress-preferences-20261007/README.md), [Travail par phase, cinq catégories](../test/benchmarks/reports/cbs-work-scopes-20261007/README.md), [Transitions privées, cinq catégories](../test/benchmarks/reports/cbs-search-transitions-20261007/README.md), [Guidages privés refusés, cinq catégories](../test/benchmarks/reports/cbs-paid-guidance-20261007/README.md), [Observations courantes payées, cinq catégories](../test/benchmarks/reports/cbs-paid-current-observation-20261007/README.md), [CBS borné public, cinq catégories](../test/benchmarks/reports/cbs-bounded-public-20261007/README.md), [Composition du moteur et admission, cinq catégories](../test/benchmarks/reports/cbs-search-composition-20261007/README.md), [Guidage privé, huit grands cas et quatre cartes](../test/benchmarks/reports/cbs-focal-ordinal-20261007/README.md), [File exacte possédée, cinq catégories](../test/benchmarks/reports/cbs-open-contract-20261007/README.md), [Focal privé, cinq catégories et refus exacts](../test/benchmarks/reports/cbs-focal-probes-20261007/README.md), [Clés relatives compactes, cinq catégories](../test/benchmarks/reports/cbs-relative-key-layout-20261006/README.md), [Sélection relative, cinq catégories](../test/benchmarks/reports/cbs-relative-slot-contract-20261006/README.md), [Cache canonique refusé et intervalles, cinq catégories](../test/benchmarks/reports/cbs-canonical-reuse-20261006/README.md), [Filtre refusé et diagnostic courant, cinq catégories](../test/benchmarks/reports/cbs-cover-diagnosis-20261006/README.md), [Historique PMR16 refusé, cinq catégories](../test/benchmarks/reports/cbs-inherited-history-refused-20261006/README.md), [Noyau partagé CBS, cinq catégories](../test/benchmarks/reports/cbs-shared-graph-kernel-20261006/README.md), [Publication et inclusion, quatre catégories](../test/benchmarks/reports/cbs-minimum-publication-20261006/README.md), [Pli payé observé, quatre catégories](../test/benchmarks/reports/cbs-paid-fold-observation-20261006/README.md), [Composition du minimum, cinq catégories](../test/benchmarks/reports/cbs-minimum-composition-20261006/README.md), [Résultat payé typé, cinq catégories](../test/benchmarks/reports/cbs-paid-estimate-contract-20261006/README.md), [Forêts payées, refus et cinq catégories](../test/benchmarks/reports/cbs-forest-opportunity-refused-20261006/README.md), [Opportunité cyclique, cinq catégories](../test/benchmarks/reports/cbs-triangle-free-cycle-20261006/README.md), [Éligibilité retenue, quatre catégories](../test/benchmarks/reports/cbs-retained-eligibility-20261006/README.md), [Graphes retenus certifiés, quatre catégories](../test/benchmarks/reports/cbs-retained-graph-certificate-20261006/README.md), [Raffinement retenu CBS, cinq catégories](../test/benchmarks/reports/cbs-retained-assignment-20261006/README.md), [Plancher entier partagé, quatre catégories](../test/benchmarks/reports/integral-cycle-floor-20261006/README.md), [Matcher partagé, cinq catégories](../test/benchmarks/reports/shared-assignment-20261006/README.md), [Raffinement refusé, quatre catégories](../test/benchmarks/reports/cbs-refinement-refusals-20261006/README.md), [Sélection du travail et bornes natives, cinq catégories](../test/benchmarks/reports/cbs-pair-work-20261006/README.md), [Perte gloutonne et diagnostic, quatre catégories](../test/benchmarks/reports/cbs-greedy-group-loss-20261006/README.md), [Provenance positive et refus, cinq catégories](../test/benchmarks/reports/cbs-positive-observation-20261006/README.md), [Présence du cache refusée, quatre catégories](../test/benchmarks/reports/cbs-cached-identity-refused-20261006/README.md), [Graphe partagé et rétention, cinq catégories](../test/benchmarks/reports/cbs-cycle-retention-20261006/README.md), [Présence du cache et diagnostic, quatre catégories](../test/benchmarks/reports/cbs-retained-identity-20261006/README.md), [Contrat d’étendue, quatre catégories](../test/benchmarks/reports/cbs-history-extent-contract-20261006/README.md), [Historique admis et groupes bornés, cinq catégories](../test/benchmarks/reports/cbs-admitted-clique-20261006/README.md), [Groupe après rétention, refus conservé](../test/benchmarks/reports/cbs-word-history-retention-rejected-20261006/README.md), [Rétention des clés, cinq catégories](../test/benchmarks/reports/cbs-node-retention-20261006/README.md), [Ordre portable et Studio, cinq catégories](../test/benchmarks/reports/cbs-integral-order-20261006/README.md), [Historique et refus, quatre catégories](../test/benchmarks/reports/cbs-word-history-rejected-20261005/README.md), [Métadonnées, cinq catégories](../test/benchmarks/reports/cbs-pair-metadata-20261005/README.md), [Priming, quatre catégories](../test/benchmarks/reports/cbs-mask-fixture-srp-20261005/README.md), [Slots, quatre catégories](../test/benchmarks/reports/cbs-slot-fixture-srp-20261005/README.md), [Cache compact, cinq catégories](../test/benchmarks/reports/cbs-cache-keys-20261005/README.md), [Groupes entiers, refus conservés](../test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md), [Objectif certifié, cinq catégories](../test/benchmarks/reports/cbs-certified-objective-20261005/README.md), [Toutes routes, cinq catégories](../test/benchmarks/reports/cbs-route-envelope-20261005/README.md), [Routes fixes, cinq catégories](../test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md).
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
| Frontière de recherche CBS, quotas et ordre | [reservation_cbs_search.h](../native/internal/rgn/motion/control/reservation_cbs_search.h) |
| Domaines de routes/délais, bornes et partitions | [reservation_cbs_relative_domain.h](../native/internal/rgn/motion/control/reservation_cbs_relative_domain.h) |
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
