# Diagnostics ouverts

État du **7 octobre 2026**, avec les
[résultats Studio limités](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
Ce document distingue défaut reproduit, limite contractuelle et validation
manquante. Aucun ticket n'est clos par cette migration. Les anciennes
chroniques sont dans Git ; les rapports et régressions restent versionnés.
[Actions](remaining.md) · [Tickets](tickets.md) · [Passation](docs/HANDOFF.md).

<a id="plan-001"></a>
## PLAN-001 — Coordination, routage retenu, formations et GPU

La table de modes de formation prend explicitement les adresses des stratégies
de largeur : compilation C++20 stricte GCC 13 refusée avant, acceptée après.
Cette correction de déclaration ne qualifie pas toute la navigation Linux.
[Preuve](test/benchmarks/reports/formation-gcc-portability-20261002/README.md).
Le catalogue de génération des alternatives applique la même déclaration
explicite, avec compilation Clang 22/libstdc++ 13 refusée avant puis acceptée.
[Preuve](test/benchmarks/reports/route-catalog-portability-20261002/README.md).
Le test de récupération rend explicite son compteur de préchauffage, sans
changer les pas simulés : Clang 22 refuse avant et accepte après.
[Preuve](test/benchmarks/reports/recovery-loop-portability-20261002/README.md).
Trois contrats de copie scheduler sont rendus portables : la tâche est copiée
au passage de l’API, sans supposer que la bibliothèque standard copie un
temporaire déplacé. Aucun code scheduler modifié ; trois refus avant, trois
passes après. [Preuve](test/benchmarks/reports/scheduler-copy-portability-20261002/README.md).

Les quatre chantiers sont **partiels**. Les services et consommateurs existent ;
la présence d'une API ne garantit ni progression collective universelle, ni
fluidité, ni gain de performance.

| Problème / limite | État et prochaine action | Preuve reproductible |
| --- | --- | --- |
| Orchestration physique CBS | Choix du conflit sous concept, borne commune ; moteur 39 → 22. Temps, sortie, extrémités, occupation, capacité, indices, paires, départs et admissions de recherche séparés ; préparation 125 → 11. Composition mémoire RAII stable, pic PMR dans le framework ; A11 intégré dans ce périmètre, audit global ouvert | [Composition mémoire A11](test/benchmarks/reports/cbs-memory-composition-20261003/README.md), [paires](test/benchmarks/reports/cbs-pair-contact-20261003/README.md), [contrats A10](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md) |
| Catalogues physiques Volume à 24 agents, aller/retour | Objectif canonique corrigé dans la composition CBS : admission temporelle sous contrat, preuve dyadique complète et famille exacte/conservatrice séparées, parcours unique et slots64 conservés. Six régressions rouge/verte, deux substitutions chacune6 720 cas/31 248 feuilles, 12 240 admissions rationnelles et helper847/3 388. 405 domaines temporels/11 664 préfixes, arrivée physique vérifiée, chacun1 722 préfixes matching/48 transitions/48 seuils PMR/576 refus numériques ; 1 728 traces historiques exactes. Clang22/Linux et GCC13/Windows, CBS11/Recast18/coordination35 et Java/publication passent ; strict3, admission17/preuve7/plancher3/somme6/dispatch1, fixtures nouvelles≤17 après verify27→15. Dix Studio exacts, deux12 arrivées et huit24 refusés au quota ; 19 benchmarks identiques, navigation-engine et catalogues passent les comparatifs contrôlés sans gain CPU revendiqué. Les enveloppes toutes routes restent qualifiées hors moteur : la preuve exacte + encadrement corrige le coût global sans repayer leur couverture. Streaming échec/inconclusif, autres domaines/plateformes et SRP globale restent ouverts ; aucune qualification globale. Cache CBS courant : représentation relative sans perte56→32 octets,4096 slots inchangés sur les cinq replays ; cache premier contact2048 distinct, historique147 et objectif dyadique conservés. Contrat de représentation explicite, Full/Packed dans leurs fichiers et composition centrale par capacités, hash complet et fallback facturé ; aucune identité opaque hôte tronquée. Sélection directe possédée const, stockage/enrichissement/kernel partagés, propriétaire PMR non copiable/mobile ; aucun mode public ni ABI changé. Cinq catégories :3125 frontières,25 pools,16 dispatchs et départs extrêmes ;165120 requêtes et324 mondes/125712 requêtes physiques par représentation avec stratégies directe/possédée, transformations/échelles/quanta/ordres et refus hit. Clang/GCC Linux-Windows/ASan/UBSan, NDEBUG actif ; deux unités réelles strictes, nouvelles fonctions≤15/seuil17. Fonctions historiques constrainedPairBounds22 et retainedCapacityOwnership23 restent sous ARCH-001. CBS11/Recast18/coordination35/Gradle check-nativeTest-publication passent sur sources intégrées ;21 anciens consommateurs et cinq Studio par identité SHA bibliothèque/headless. Seul champ modifié dans les cinq replays : pic PMR−98304 octets ; comparateur exact initial rouge conservé, autres champs non temporels égaux, deux12 arrivées et trois24 au quota. Studio Windows réel, CTest domaine et launcher3 passent, deux captures inspectées.19/20 benchmarks byte identiques ; moteur absolu et huit rondes contrôlées, huit catalogues2/16/64/128 aller/retour avec41 métriques et timings natif/processus passent, seuils inchangés. Deux slots compact privé refusé contre cette nouvelle référence :24 pics PMR+37008/+17704/+35504, états+45/+21/+54 au million ;12 travail−2726/−71. Harness privé initial de substitution supersédé conservé puis corrigé :247680 requêtes/Direct-OwnedOffset-TwoChoice, collision3→2 et refus ; Linux Clang/GCC/ASan passent, Windows/strict/timing privés non qualifiés. Essais canoniques/intervalles toujours privés refusés ; seulement deux partitions couvertes sous historique optimiste, aucune garantie externe transférée. Focal privé mesuré le7 octobre :contrats Open/priorités et kernel/admission/rétention partagés ;256 traces/12288 pops,384 recherches/49152 combinaisons et56745 estimations héritées, refus numériques/PMR/ownership. 4096 plafonds rationnels, rouge1626 corrigé, Clang/GCC Linux-Windows/ASan pour coût1,25 ; strict contrôleur≤11/fixture≤7, seuil17 et recherche historique22 conservés. Coût1,25 :4/5 arrivées,24 aller920890 et transformé853290 contrôles/sécurité, retour24 au quota ;12 retour+109714 contrôles/+7072 PMR. Écart1,25 améliore les12 mais les trois24 restent au quota ;1,5 égale1,25 dans tous les champs non temporels de ces cinq scènes. Anciens consommateurs bornés18/21 :trois minimums exacts refusés, aucune substitution activée ;facteur1 reprend21/21 et les contrats exacts. Premier replay supersédé pour reconstruction chevauchée conservé ;mesures retenues sur binaires figés avec snapshots/SHA. Archive focal333 entrées/11604330 octets CRC/SHA Linux-Windows ; aucun CPU contrôlé, solver externe, mode public ou parité C/Java focal qualifiés ;main natif inchangé, les huit refus24 exacts restent ouverts. Open exact intégré le7 octobre :contrats Queue/Order/Factory séparés, heap PMR possédé non copiable/mobile, CbsFrontier conserve admission/quota/rebind/rétention ;CBS physique et MAPF consomment le même port, aucune variante focale ni ABI activée. Cinq catégories :48 traces/33952 opérations, ties/pointeurs/allocations/pics identiques au heap original ;état de factory move-only détruit avant utilisation, refus/canonical quota/clear/reprise et ownership ;Clang/GCC Linux-Windows/ASan/UBSan NDEBUG et anciens56/60 cas/128 recherches/16384 combinaisons/six bornes. Fixture stricte≤8 et nouveaux headers intégrés≤17 ;trois diagnostics initiaux conservés puis corrigés. Revue ciblée de deux unités intégrées, portée headers privée explicite ;inventaire élargi propriétaires inchangés searchReservationCbs22, MAPF path29/conflicts21/run67 reste ARCH-001/PLAN-001. Sources intégrées CBS11/Recast18/coordination35/Gradle check-nativeTest-publication et Studio Windows/CTest domaine/launcher3 passent, deux captures inspectées.23 anciens consommateurs C++/C CBS-Recast-MAPF et cinq Studio transférés par identité SHA bibliothèque/headless ;tous champs non temporels exacts, deux12 arrivées et trois24 au quota. 19/20 benchmarks byte identiques ;moteur absolu/huit rondes et huit catalogues2/16/64/128 aller-retour/41 métriques natif-processus passent sous contrôles stables/seuils inchangés ;moteur33.975→35.151ms, processus524.117→521.666ms, natif425.260→426.246ms, aucun gain CPU annoncé. Archive Open311 entrées/4526740 octets CRC/SHA Linux-Windows ;1486/1488 entrées natives source-like de référence inchangées, pas de qualification globale. Études ordinales privées et matrice complète le7 octobre :noyau focal sous Open possédé courant, borne/plancher/préférences séparés dans leurs fichiers ;512 traces/24576 pops coût/ties,768/36864 serial principal,16 ties forcés,4096 plafonds rationnels par compilation,384 recherches/49152 combinaisons et refus/ownership. Clang/GCC Linux-Windows/ASan/UBSan NDEBUG, deux unités strictes par variante, max11/17/11 et seuil17 inchangé. Inversion des ties égale le coût précédent dans tous les champs non temporels des cinq scènes ;serial principal3/5, perd24 aller, retour24 quota, transformé833189/coût132,683340. Coût guidé sur huit24 historiques :5/8 arrivées privées, travail920890/544321/870307/853290 aller-simple/mixte/ordre/repère et556050 retour mixte ;trois retours standard/ordre/repère au million. Deux12 arrivent, soit7/10 contre2/10 exact ;objectifs modifiés, oracle corps balayés sûr et quotas inchangés. Cinq références exactes complémentaires fraîchement rejouées, cinq héritées par identité SHA Open ;sources et binaires figés/vérifiés. Anciens21 consommateurs par variante18/21, trois minimums exacts toujours refusés et retenus. Topologies Studio :12/12 exact et12/12 coût privé sur entrepôt/corniche/anneaux/puits, aller-retour, LPA*/D* Lite Ground et Volume ordinaire explicite ;consommateurs/configuration/finalité/sécurité vérifiés sans relaxer les graphes fins. Archive ordinal472 entrées/19219734 octets CRC/SHA Linux-Windows ; aucun CPU contrôlé, mode public ou parité focale C/Java/Studio ;production native a147327f inchangée, ses huit refus24 exacts restent ouverts. Recherche CBS bornée publique intégrée le7 octobre :familles exact/boundedArrival sous CbsSearchStrategy, implémentations séparées et table immuable centrale ;kernel/admission/partitions/budgets/certificats/rétention communs, recherche11. Factory et plafond possèdent le facteur ;PMR non copiable/mobile, plancher/préférence/plafond sous contrats distincts, helper numérique technique partagé. Schéma commun exact/facteur1, ABI1.122 append64 avec préfixes40/48 et groupe64 conservés, queues partielles/reserved refusés ;contrat prouvant les vieux defaults indépendamment de la valeur produit. Java constructeurs4/5 préservés, configuration/transport uniquement ;Studio catalogue de capacités, sélecteur/facteur/scènes/snapshots/rapports et anciens documents exact/un. Cinq catégories :384 traces/18432 pops,2304 graphes/294912 combinaisons,16414 plafonds rationnels et ancien56/60 ;Clang/GCC Linux-Windows/ASan/UBSan NDEBUG. Trois facteurs physiques1/1,25/2 sur trois largeurs256 catalogues, optimum indépendant et corps balayés. Revue stricte unités/headers modifiés≤17, C main24→15 ;MAPF29/21/67 et anciennes fixtures22/23 restent ouverts. CBS15/Recast18/coordination36/Gradle check-nativeTest-Javadoc-publication et outillage passent. 49 Studio :dix exacts/dix bornés1,25/cinq facteur1, puis12 cartes par mode sur quatre topologies/deux sens ;oracles physiques tous passants, cinq exacts/facteur1 égaux hors temps et dix bornés identiques au privé retenu. Deux12 arrivent et cinq des huit24 bornés arrivent ;trois retours refusés, tous huit24 exacts refusés. Les six essais retours aux facteurs1,5/2 restent refusés sans hausse de quotas. Windows desktop/domaine/Studio borné et launcher3, deux captures inspectées. 19/20 benchmarks byte identiques sur références complètes compatibles avec leur ABI ;moteur absolu/huit rondes contrôlées et huit catalogues2/16/64/128 aller-retour/41 métriques et timings passent sous gardes originaux ;aucun gain CPU du focal qualifié. Admission bornée vérifiant IEEE binary64/arrondi au plus proche/subnormales graduelles via le service mathématique partagé ;trois autres modes d'arrondi refusés sans mutation de l'appelant sur quatre builds. Le changement final de binaire est requalifié par49 replays et six variantes de retours fraîchement exécutés, garde source stable passant ;scopes/Java/publication, Studio Windows, strict2 et benchmarks/catalogues contrôlés rejoués. Anciens refus de garde source et du gardien de test non déplaçable conservés. Contrats publics Doxygen et stratégie enregistrée ;garde global rouge sur12 en-têtes déjà non documentés dans HEAD, suivi LINT-002. Archive publique1004 entrées/24312814 octets CRC/SHA Linux-Windows ;1481/1496 entrées natives de référence inchangées. Aucun ticket clos ni qualification globale. Guidages privés de conflits refusés le7 octobre :préférences basse/haute/milieu sous contrat de score et ordre immuable, complétion séparée facturant les lectures manquantes au port original ;moteur/domaines/planchers/budgets/publication partagés. Par préférence/build :129 dimensions,46656 triples/politique,768 graphes appariés/1536 recherches/393216 combinaisons, Clang/GCC Linux-Windows/ASan/UBSan/NDEBUG ;six frontières quota/interruption/normalisation/unsupported/port nul pour la complétion. Quatre unités réelles strictes, maximum12/seuil17.20 replays physiques facteur1,25 :deux12 arrivées par préférence, trois24 retour/ordre/repère toujours au quota ;six retours1,5/2 complets encore refusés, sécurité/caps/configuration consommée conservées. Complet :travail12 aller220537→150488 et retour273689→170438, aucun gain CPU ;bas observé+840 PMR ordre/repère, milieu+78048 standard. Métadonnées privées ajoutent8 octets/nœud y compris exact :Option88→96/relatif104→112, architecture de stockage impropre à intégrer telle quelle. Aucun guidage activé ;source64/bibliothèque/headless de production78fc4abe inchangés, preuves publiques conservées par SHA. Archive419 entrées/3664546 octets CRC/SHA Linux-Windows, image native inspectée. Transitions privées qualifiées sous port de valeurs copiées :quatre builds/NDEBUG,768 graphes appariés par build égaux en résultat/travail/admission/PMR, revue réelle13/seuil17 et cinq replays identiques hors temps au relevé complet. Retours24 :107/142/142 parents sélectionnés au million,132/164/164 enfants préparés ;conflits réduits30,3%/26,8%/26,8%, routes encore ouvertes. Buffer privé2752512 octets hors PMR, aucune activation ni CPU/mémoire totale qualifiés. Archive102 entrées CRC/SHA Linux-Windows, figure inspectée. Travail CBS livré qualifié sous ports readonly/copiés :préparations691603/645078/645469 unités, partitions162789/209309/208950 sur les trois retours au million. Absence/interruption et unités déjà admises conservées, union des scopes sans double compte ;aucune nouvelle lecture physique, taille de Node inchangée. Quatre builds/NDEBUG et768 graphes appariés par build égaux en résultat/travail/admission/PMR ;revue réelle13/seuil17, cinq replays exacts hors temps. Premier refus de cycle de vie des ports corrigé, bibliothèque/headless privés byte identiques et replays transférés par SHA ;buffer327680 octets hors PMR, aucune activation/qualification CPU. Archive160 entrées CRC/SHA et image inspectée. Priorités ordinales privées plancher/axes/choix qualifiées sous contrats, Node88/104 inchangés :quatre builds/NDEBUG,768 graphes appariés par priorité/build,384 paires exact/facteur1 identiques en résultat/travail/admission/PMR ;ordres stricts32768 triples par score, revue réelle11/seuil17. Quinze Studio facteur1,25 sûrs/caps conservés :deux12 arrivent par priorité, trois24 retours toujours au million avec PMR augmenté. Axes réduit travail12 à141909/169695 ;choix égale axes hors temps sur cinq scènes, sans équivalence générale ni gain CPU. Sources/binaires livrés inchangés, aucune priorité activée ;archive163 entrées CRC/SHA et figure inspectée. Bornes unaire/retenue privées refusées :deux12 arrivées par politique, trois24 retours toujours au million avec PMR augmenté ;Node88/104 conservés, aucune activation/CPU/optimum fini élargi qualifiés. Quatre builds/NDEBUG,129 dimensions/trois échelles, refus numériques/cycle de vie/cache inconnu-noPath/interruption ;revue réelle12/13,seuil17. Copies de composition et producteur isolé corrigés, sources/binaires finaux identiques aux dix replays par SHA ;archive232 entrées CRC/SHA, image inspectée. Prochaine action :qualifier puis intégrer la sélection du conflit aux arrivées cumulées maximales, derrière le port existant, sur tous les catalogues/anciens consommateurs/Recast/Java et timings ;un rang ordinal ne remplace pas une preuve de collision ou de coût. ARCH-001/PLAN-001 restent ouverts. Les autres chantiers restent ouverts. | [Bornes affaiblies refusées, quatre catégories](test/benchmarks/reports/cbs-bound-effort-refused-20261007/README.md), [Priorités ordinales refusées, cinq catégories](test/benchmarks/reports/cbs-progress-preferences-20261007/README.md), [Travail par phase, cinq catégories](test/benchmarks/reports/cbs-work-scopes-20261007/README.md), [Transitions privées, cinq catégories](test/benchmarks/reports/cbs-search-transitions-20261007/README.md), [Guidages privés refusés, cinq catégories](test/benchmarks/reports/cbs-paid-guidance-20261007/README.md), [Observations courantes payées, cinq catégories](test/benchmarks/reports/cbs-paid-current-observation-20261007/README.md), [CBS borné public, cinq catégories](test/benchmarks/reports/cbs-bounded-public-20261007/README.md), [Composition du moteur et admission, cinq catégories](test/benchmarks/reports/cbs-search-composition-20261007/README.md), [Guidage privé, huit grands cas et quatre cartes](test/benchmarks/reports/cbs-focal-ordinal-20261007/README.md), [File exacte possédée, cinq catégories](test/benchmarks/reports/cbs-open-contract-20261007/README.md), [Focal privé, cinq catégories et refus exacts](test/benchmarks/reports/cbs-focal-probes-20261007/README.md), [Clés relatives compactes, cinq catégories](test/benchmarks/reports/cbs-relative-key-layout-20261006/README.md), [Sélection relative, cinq catégories](test/benchmarks/reports/cbs-relative-slot-contract-20261006/README.md), [Cache canonique refusé et intervalles, cinq catégories](test/benchmarks/reports/cbs-canonical-reuse-20261006/README.md), [Filtre refusé et diagnostic courant, cinq catégories](test/benchmarks/reports/cbs-cover-diagnosis-20261006/README.md), [Historique PMR16 refusé, cinq catégories](test/benchmarks/reports/cbs-inherited-history-refused-20261006/README.md), [Noyau partagé CBS, cinq catégories](test/benchmarks/reports/cbs-shared-graph-kernel-20261006/README.md), [Publication et inclusion, quatre catégories](test/benchmarks/reports/cbs-minimum-publication-20261006/README.md), [Pli payé observé, quatre catégories](test/benchmarks/reports/cbs-paid-fold-observation-20261006/README.md), [Composition du minimum, cinq catégories](test/benchmarks/reports/cbs-minimum-composition-20261006/README.md), [Résultat payé typé, cinq catégories](test/benchmarks/reports/cbs-paid-estimate-contract-20261006/README.md), [Forêts payées, refus et cinq catégories](test/benchmarks/reports/cbs-forest-opportunity-refused-20261006/README.md), [Opportunité cyclique, cinq catégories](test/benchmarks/reports/cbs-triangle-free-cycle-20261006/README.md), [Éligibilité retenue, quatre catégories](test/benchmarks/reports/cbs-retained-eligibility-20261006/README.md), [Graphes retenus certifiés, quatre catégories](test/benchmarks/reports/cbs-retained-graph-certificate-20261006/README.md), [Raffinement retenu CBS, cinq catégories](test/benchmarks/reports/cbs-retained-assignment-20261006/README.md), [Plancher entier partagé, quatre catégories](test/benchmarks/reports/integral-cycle-floor-20261006/README.md), [Matcher partagé, cinq catégories](test/benchmarks/reports/shared-assignment-20261006/README.md), [Raffinement refusé, quatre catégories](test/benchmarks/reports/cbs-refinement-refusals-20261006/README.md), [Sélection du travail et bornes natives, cinq catégories](test/benchmarks/reports/cbs-pair-work-20261006/README.md), [Perte gloutonne et diagnostic, quatre catégories](test/benchmarks/reports/cbs-greedy-group-loss-20261006/README.md), [Provenance positive et refus, cinq catégories](test/benchmarks/reports/cbs-positive-observation-20261006/README.md), [Présence du cache refusée, quatre catégories](test/benchmarks/reports/cbs-cached-identity-refused-20261006/README.md), [Graphe partagé et rétention, cinq catégories](test/benchmarks/reports/cbs-cycle-retention-20261006/README.md), [Présence du cache et diagnostic, quatre catégories](test/benchmarks/reports/cbs-retained-identity-20261006/README.md), [Contrat d’étendue, quatre catégories](test/benchmarks/reports/cbs-history-extent-contract-20261006/README.md), [Historique admis et groupes bornés, cinq catégories](test/benchmarks/reports/cbs-admitted-clique-20261006/README.md), [Groupe après rétention, refus conservé](test/benchmarks/reports/cbs-word-history-retention-rejected-20261006/README.md), [Rétention des clés, cinq catégories](test/benchmarks/reports/cbs-node-retention-20261006/README.md), [Ordre portable et Studio, cinq catégories](test/benchmarks/reports/cbs-integral-order-20261006/README.md), [Historique et refus, quatre catégories](test/benchmarks/reports/cbs-word-history-rejected-20261005/README.md), [Métadonnées, cinq catégories](test/benchmarks/reports/cbs-pair-metadata-20261005/README.md), [Priming, quatre catégories](test/benchmarks/reports/cbs-mask-fixture-srp-20261005/README.md), [Slots, quatre catégories](test/benchmarks/reports/cbs-slot-fixture-srp-20261005/README.md), [Cache compact, cinq catégories](test/benchmarks/reports/cbs-cache-keys-20261005/README.md), [Groupes entiers, refus conservés](test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md), [Objectif certifié, cinq catégories](test/benchmarks/reports/cbs-certified-objective-20261005/README.md), [Toutes routes, cinq catégories](test/benchmarks/reports/cbs-route-envelope-20261005/README.md), [Routes fixes, cinq catégories](test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md), [Certificat radial, cinq catégories](test/benchmarks/reports/cbs-radial-escape-envelope-20261005/README.md), [défaut numérique retenu](test/benchmarks/reports/cbs-canonical-objective-probes-20261005/README.md), [égalités observées](test/benchmarks/reports/cbs-equal-cost-profile-20261005/README.md), [matrices certifiées](test/benchmarks/reports/cbs-byte-bounds-20261004/README.md), [sources/limites](docs/cbs_scalability.md) |
| Foules locales Ground | Passage 23–25/64, trou 0/64, flux opposés 0/64 dans trois ordres : 18/27, y compris transformé. Trafic et réservations sont désactivés dans ces fixtures. Coordonner la progression persistante sans sacrifier les certificats | [Rejeu complet](tools/editor/tests/CROWD_MATRIX.md), [récupération](test/benchmarks/reports/crowd-tracking-recovery-20261001/README.md) |
| Fluidité des formations | 20/28 : 8/8 arrivées ; retour Volume 28 : 104,65 s simulées et 980 494 contrôles. Réduire les arrêts et qualifier les capacités mixtes/tiers mobiles | [Formation 28](test/benchmarks/reports/formation-budget-20261002/README.md) |
| Modèles/actions combinés | Interruption, reprise et arbitrage sont livrés dans les contrats exercés ; élargir les combinaisons, échecs hôtes et observations périmées. Les contacts dépendent du modèle fourni | [Actions physiques](test/benchmarks/reports/physical-actions-20260929/README.md) |
| Routage incrémental / champs | LPA*, D* Lite et graphes fins intégrés ; capture 96³ sous 512 Mio. Restent coût des prévisions froides, foules contraintes et mémoire hors buffers. Le calcul différé Studio existe déjà | [Capture](test/benchmarks/reports/fine-volume-storage-20261001/README.md), [suspension de frame](test/benchmarks/reports/studio-intent-step-20260929/README.md) |
| GPU | Vulkan Bellman–Ford matériel livré ; CPU pour LPA*/D* Lite, construction terrain et réparation. Aucun gain global établi sur Adreno ARM64 ; autres matériels/plateformes non qualifiés | [Contrat](docs/gpu_routing.md), [replays](test/benchmarks/reports/gpu-replay-20261001/README.md) |
| Résidence, lots et carving | Leases automatiques des corridors, cache de build Ground, consommateurs Studio, débits/pics des lots restent à qualifier/raccorder ; carving géométrique dynamique non livré | [Résidence](docs/terrain_residency.md), [lots](docs/path_batches.md), [actions](remaining.md#planification-avancee) |

L'admission Studio consomme maintenant le témoin natif de conflit du catalogue
pour essayer les autres affectations configurées. Régression rouge avant,
quatre cas de cible occupée Ground/Volume aller/retour verts après ; les scènes
Ground finales passent de 6/8 à 8/8 sans changement d'entrée. Douze scènes sur
quatre terrains : 36 arrivées, audits de séparation continus conformes. Huit
grands graphes fins Volume refusés à 65 536 nœuds vérifient un arrêt explicite
avant mouvement ; les quatre scènes Volume réussies sélectionnent le mode
ordinaire explicitement. Contrats 35/35 et Java/publication, anciens consommateurs
5/5, Studio élargi 10/10 et benchmarks séparés 21/21 passent. Aucun gain ni
progression universelle annoncé. [Preuves](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

Lot antérieur : pression spatiale autour des départs/buts partagée Engine/Studio,
62 scènes / 236 arrivées. Les anciens retours Volume avec mur et les deux
catalogues à 12 passent, sans relâcher les quotas. Sur un croisement contrôlé,
coût de récupération +6,8 %, dans la garde de 10 % ; aucun gain de vitesse annoncé.
La pression guide les alternatives ; seul CBS certifie leur séparation physique.

La fusion des branchements est **rejetée** : dix contrats passent, mais aucun
cas à 24 n'est résolu et le retour à 12 consomme davantage. Les sources livrées
ont été restaurées. Ne pas réintégrer ce prototype comme un correctif acquis.
Les autres essais et contre-exemples restent dans leurs rapports, notamment
[catalogue incompatible](test/benchmarks/reports/catalog-feasibility-20261002/README.md)
et [admission simultanée rejetée](test/benchmarks/reports/crowd-coupled-proposals-20261001/README.md).

Clôture : corriger les refus ou établir leur impossibilité sous le contrat,
tester variations de géométrie/échelle/ordre/capacités et anciens consommateurs,
mesurer coût/mémoire, garder les contrats C++/C/Java/Studio alignés. Les catalogues
CBS finis ne prouvent pas l'optimalité parmi tous les chemins géométriques possibles.

<a id="stream-001"></a>
## STREAM-001 — Support des coutures et parité streaming

Dernier audit strict retenu : **2 110/281 877 points** hors plage de support
attribuée après conservation des endpoints exacts ; six routes supplémentaires
et 49 écarts d'actions restent à qualifier. Certains connecteurs appartiennent
à une plage voisine ; un autre témoin dépasse une arête de quelques dixièmes de
millimètre vers 5 000 m. Cela ne prouve pas à soi seul une collision corporelle.
Établir support des jonctions, arrondis, dégagement et exécution des actions,
puis comparer streaming/monolithique avant/après édition, dans les deux sens.
Ne pas élargir les tolérances ni substituer un build monolithique en production.

[Audit strict et images](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md),
[endpoints](test/benchmarks/reports/junction-endpoints-20260914/README.md),
[coutures avec actions](test/fixtures/recast-v1.6.0/ACTION_VALIDATION.md).
Les deux réparations Ground du 28 septembre ont leur [preuve distincte](test/benchmarks/reports/retained-load-20260928/README.md) ; elles ne requalifient pas cet audit complet.
Les refus temporels historiques relèvent aussi de REG-002.
Le fichier utilisateur historique de capture n'était pas disponible lors du
diagnostic ; les corpus Recast versionnés permettent de poursuivre indépendamment.

<a id="kin-001"></a>
## KIN-001 — Continuité dynamique et certification corporelle

Courbes/optimiseurs composables et marge latérale séparée sont livrés.
Restent conservation de l'élan aux transitions, réception/contact, gabarits non
sphériques, mutation du monde après publication et fluidité sous avoidance.
La réinitialisation de vitesse à réception est signalée dans le lot du 22 septembre :
la requalifier avec les modèles/actions actuels avant modification.
Le gradient local n'est pas CHOMP et ne garantit pas un optimum global.

Le refus Linux de l’escalier inversé à 580 pas est corrigé : les optimiseurs
de knots ne désactivent plus la prévision physique du contrôleur. Les quatre
replays initial/édité et aller/retour passent, sans modification des quotas,
limites dynamiques ni oracle retenu ; Java FFM et six contrats de bindings passent.
Les deux arrivées Recast incomplètes et l'escalier transformé à 499 pas sont
corrigés par la projection continue commune, indépendante du rayon final.
La projection grossière sélectionnée par le rayon nul déplaçait les fenêtres
de courbure/freinage. Régression rouge avant correction, cinq contrats ciblés,
extension 9/9 et chacun des deux corpus Recast de 32 cas passent, aux quotas,
tolérances et limites inchangés. Le build complet et 375/375 contrats Linux,
Java FFM/publication et 21/21 benchmarks séparés passent. GCC 13 valide l'objet
contrôleur seulement ; performances comparées et autres plateformes restent ouvertes.
Les anciennes campagnes 369/371 et 8/9, ainsi que les prototypes de plafond,
priorité terminale et prévision systématique rejetés, sont conservés.
[Projection, contrats et limites](test/benchmarks/reports/motion-continuous-projection-20261002/README.md),
[prévision et premier contre-exemple](test/benchmarks/reports/motion-support-forecast-20261002/README.md).

Le corpus lissage conserve six routes indisponibles et quatre incomplètes.
Le corpus réservé du 24 septembre conserve 41/96 arrivées, 20 refus au premier
mouvement et 35 routes avec transitions : ces résultats historiques exigent un
rejeu actuel, pas une clôture déduite des petites campagnes ultérieures.
[Lissage](test/benchmarks/reports/smoothing-algorithms-20260922/README.md),
[prévision](test/benchmarks/reports/motion-prediction-20260924/README.md).

L'oracle balistique doit couvrir l'arc entier, corps et espace inconnu ; sa
révision avant publication ne verrouille pas les mutations futures. Les rails
guidés ont leur transport C/Java ; le helper balistique et son exposition doivent
être audités séparément. Un contact frais exigé à l'arrivée ne certifie pas toute
la dynamique hôte. Vérifier suivi/courbure/jerk, boucles, replans et transitions
multi-providers selon les [actions](remaining.md).

<a id="pub-001"></a>
## PUB-001 — Admission mémoire et transactions restantes

Rollback Ground, diagnostics C/Java, publications Volume et remplacements
Volume/Surface ont des régressions ; ne pas les réécrire. Restent :

- Scratch profond de rasterisation/publication/reconstruction, coexistence
  coarse/fine et anciennes/nouvelles générations ; coût COW sous mutations répétées.
- Allocations imbriquées de profils, callbacks, résultats/événements, objets et
  control blocks non encore imputés ; allocations Java et getters publics.
- Caches de clearance, sélection temporaire de volumes, post-traitement, requêtes
  World et copies de résultats. Une charge de buffers n'est pas le RSS total.
- Piles et allocations internes des threads/pilotes ; distinguer garanties
  contractuelles et mémoire opaque mesurée.
- Verrous pendant construction/publication ou requêtes synchrones, observation
  inchangée O(régions × propriétaires), maintenance Ground asynchrone et diagnostic
  détaillé non exposé partout. Une barrière d'exception n'est pas une transaction du monde.

Auditer chaque chemin sur les sources actuelles : plusieurs sous-postes ont
déjà été admis, sans fermer le budget transversal. Refus d'allocation, rollback,
réessai et libération du dernier propriétaire sont les critères.
[Résidence transactionnelle](test/benchmarks/reports/adaptive-residency-20260922/README.md),
[graphes retenus](test/benchmarks/reports/retained-routing-budget-20260928/README.md),
[inventaire d'actions](remaining.md#6-budget-mémoire-transversal-et-low-memory).

<a id="surf-001"></a>
## SURF-001 — Contrat corporel Surface

Le contrat actuel est celui d'un point sur une feuille : rayon positif refusé,
pas de `captureMotionConstraint` corporel. Le graphe fin et les champs intégrés
ne changent pas cette limite. Définir contact/attachement, dégagement, snapshot
retenu/révisionné et suivi des normales ; tester plis concaves/convexes, bords,
trous, étages voisins et corps positifs jusqu'à Engine/C/Java.
[Portée Surface](test/benchmarks/reports/fine-surface-routing-20260928/README.md).

<a id="edit-001"></a>
## EDIT-001 — Studio et parité physique

Le lancement Windows par `tools/editor/run.ps1` est restauré sur GCC13
MinGW x86_64 Release : copies, masquages, invariants nullable explicites et
tri lexicographique du tableau de six sommets corrigés sans warning désactivé.
Build desktop/capture inspectée, coordination35/Java/publication, incrémental22
et CBS/Recast18 passent ; neuf unités natives strictes. Le refus d’import
avec un acteur non admis est corrigé sous `IScenePreparer` : erreur globale
distincte du rapport d’acteur, huit admissions build/import Ground/Volume et
ordre inverse ; rouge avant/vert après, Windows6/Linux7, launcher3/3 et deux
captures inspectées. Les continuations refusées et prévisions restent gardées.
[Préparation et limites](test/benchmarks/reports/studio-actor-import-20261005/README.md). Aucune qualification
globale GCC/SRP/CPU ; formation42, récupération49, évitement Volume36 et
build de graphe60 restent à séparer sous ARCH-001/PLAN-001.
[Build, refus conservés et limites](test/benchmarks/reports/studio-gcc-launch-20261005/README.md).

GUI et headless partagent le runner. Import/build sont asynchrones ; annuler
la publication n'interrompt pas encore tout calcul natif de construction.
Restent copie des gros documents, deux builds du detail mesh du port, picking,
streaming/chunks/hiérarchie, transitions automatiques marche/vol, contacts/prises,
départs de chute obstrués, alternatives autorisées et télémétries des obstacles mobiles.
Qualification macOS/distributions autonome et campagne Linux globale manquent.

**Défaut non élucidé :** remplacement intermittent de `permission-roundtrip.json`
sous Windows. Diagnostic enrichi et rejeu passé ; cause non établie, pas de
correction certifiée par ce seul passage.
[Sauvegarde](test/benchmarks/reports/scene-save-diagnostic-20260918/README.md).

Le catalogue 24/24 est rejoué sous Linux avec les corpus/rapports Recast, mondes
édités et deux sens. Douze nouvelles scènes coordonnées passent après correction
du consommateur de conflit ; huit refus de capacité restent visibles et testés.
GUI/headless partagent ce runner, sans qualification des interactions graphiques.
[Preuves actuelles](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
Le catalogue historique 24/24 et ses variantes ne couvrent pas toutes les foules.
Le saut hors portée est corrigé sous Windows ; Linux ciblé ultérieur ne vaut pas
qualification globale. `physics=not_simulated` doit rester explicite : les
balayages de corps et arrivées ne constituent pas un moteur physique hôte complet.
[Usage](tools/editor/README.md), [fluidité](test/benchmarks/reports/map-fluidity-20260915/README.md),
[saut](test/benchmarks/reports/jump-range-20260916/README.md),
[reprise Linux ciblée](test/benchmarks/reports/postprocess-api-20260921/README.md).

<a id="arch-001"></a>
## ARCH-001 — Revue transversale et parité

Migration RGN demandée le 2 octobre : contrats et consommateurs C++/C/Java/CMake/
Studio renommés ensemble ; garde d’identité ajouté, anciens formats réservés à
la lecture. IDs intégrés figés dans un contrat numérique commun C++/C/Java.
SDK installé C++/C/plugin, Java/Javadoc/publication locale, 12 contrats de frontière
et outillage Linux (119 exécutés, trois ignorés) validés dans le lot de migration.
La correction KIN-001 partage la projection continue indépendamment de l'arrivée,
avec la prévision physique et ses budgets conservés : 375/375 fonctionnels
Clang 22, Java FFM/publication et 21/21 benchmarks séparés passent. Cela ne
certifie pas un gain temporel ni la conformité architecturale du projet entier.
Le consommateur Java de formation utilise l'endpoint natif projeté, sans
tolérance élargie ni copie d'algorithme.
[Qualification actuelle du suivi](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
[Reproduction et rejeu complet Java](test/benchmarks/reports/java-formation-endpoint-20261002/README.md).
La revue globale reste ouverte. Les hints de groupes entiers refusés restent
hors main : injection des contrats et admission des 4 096 octets de métadonnées
hors PMR doivent être établies avant toute sélection ; propriétaire PLAN-001.
[Diagnostic et refus](test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md).
[Preuves et limites de migration](test/benchmarks/reports/rgn-identity-20261002/README.md).

La recherche CBS ne choisit plus elle-même son conflit : concept statique,
implémentation sans état et composition explicite, avec validation commune des
bornes racine/enfants. Moteur 39 → 22, 128 substitutions et optimum indépendant,
contrats CBS/Recast et parité C++/C/Java validés.
[Contrats et limites](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
La préparation compose maintenant temps (3/13), admission de sortie (5/5),
scratch/copie (3/1/4) et certificat d'extrémités fixes (12), avec des contrats
de valeur privés. Le contrôle d'occupation suit un concept statique distinct
de son implémentation physique et des diagnostics (8/3). La capture de capacité
retenue possède les identités dans une valeur PMR non copiable, calcul 6 ;
croissance/ordre/refus et indépendance des sources caractérisés. La capture des
indices possède conteneurs/bornes PMR et emprunte les points, calcul 6 : ordre,
identités, neuf refus d'allocation et quinze annulations caractérisés.
Les services de paires distinguent premier contact et témoin sous contrats
statiques : géométrie empruntée, diagnostic (1) et enrichissement positif (2).
Kernels continus et bande partagés. L'admission des départs (10) satisfait des
contrats ordinaire/route imposée ; acceptation injectée, repos physique partagé
avec la priorité, 36 864 comparaisons à un oracle indépendant. Travail/objectif/capacité des nœuds sont aussi séparés sous contrats statiques
consommés par le contexte commun, avec refus et compteurs conservés.
Composition mémoire RAII stable (3), mécanisme de pic sous contrat PMR dans le
framework ; ressources/leases restent vivants jusqu’au contrôle final.
Complexité 125 → 11. Cinq catégories
qualifiées et quatre anciens catalogues exactement conservés.
[Services et limites](test/benchmarks/reports/cbs-pair-contact-20261003/README.md).
[Départs et contrats](test/benchmarks/reports/cbs-departure-admission-20261003/README.md).
[Admissions de recherche et preuves](test/benchmarks/reports/cbs-search-admission-20261003/README.md).
Ordre des tiers/restrictions, marges et témoin précédent conservés ; contrôles
substituables et dix-huit croisements transformés caractérisés.
Rollback, contrôle final, refus des
allocations scratch et ownership sont caractérisés ; absence de certificat
d'extrémité distincte de la certification des trajectoires mobiles.
A11 est intégré dans le périmètre de préparation, avec ownership, ordre des
contrôles et budgets conservés ; l’audit global ARCH-001 reste ouvert.
[Composition mémoire et limites](test/benchmarks/reports/cbs-memory-composition-20261003/README.md).
Le rejeu historique sur b89937cf passe 400/400 Linux x86_64, outillage et Java ;
les quatre catalogues archivés conservent leurs arrivées/refus. L'objet CBS
antérieur aux captures capacité/indices produit exactement les mêmes métriques
sur ces quatre cas. Cela ne remplace pas l'audit global ; les deux refus à 24
et les écarts antérieurs avec Windows ARM64 restent suivis avec REG-002.
[Rejeu et isolation des captures](test/benchmarks/reports/historical-replay-20261003/README.md).
[Phase et caractérisation](test/benchmarks/reports/cbs-time-domain-20261003/README.md).
[Admission de sortie](test/benchmarks/reports/cbs-output-admission-20261003/README.md).
[Matérialisation](test/benchmarks/reports/cbs-output-payload-20261003/README.md).
[Extrémités fixes](test/benchmarks/reports/cbs-fixed-endpoints-20261003/README.md).
[Occupation et diagnostics](test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md).
[Capacité retenue](test/benchmarks/reports/cbs-retained-capacity-20261003/README.md).
[Capture des indices](test/benchmarks/reports/cbs-trajectory-capture-20261003/README.md).
[Sources et choix d'expériences](docs/cbs_scalability.md).

Le consommateur Studio conserve aussi le témoin natif de conflit pour la boucle
commune d'affectations, avec refus de capacité distinct et remise à zéro des
réservations initiales à chaque tentative. Contrats publics et stratégies restent
chez leurs propriétaires ; A9 documente la revue et ses limites.
[Preuves](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

Le mandat [CODE_REVIEW.md](CODE_REVIEW.md) demeure obligatoire ; il accompagne
PLAN-001 et n'en bloque pas la reprise. Kernel/transport, codecs Java et nombreuses
frontières Studio sont séparés. Contrats, helpers et propriétaires sont dans la
[carte](docs/frameworks.md), les travaux restants dans la [matrice](docs/architecture_review_findings.md)
et l'[audit de stratégies](docs/algorithm_strategies.md).

Restent responsabilités de session/frames, familles encore mélangées, budgets,
callbacks/réentrance, audit sémantique C++/C/Java/Studio et code mort. Le nombre
d'exports ou d'enums ne prouve pas la parité comportementale. Le mode SDK sans
locomotion n'a pas de contrôle Studio livré par son lot.
Dernier audit AST cité le 2 octobre : aucun **nouveau** clone substantiel,
213 fichiers à parsing limité préexistants ; ce n'est pas zéro duplication
globale. Les trois clones historiques d'import Java restent à revoir.
[Preuves ciblées](test/benchmarks/reports/cbs-occupancy-20261002/README.md).

<a id="sem-001"></a>
## SEM-001 — Identités sémantiques extensibles

`NavSemantic` est fermé ; `NavAreaMetadata::valid()` borne encore les valeurs
à `restricted` et le filtrage public utilise un masque de 32 bits. Une catégorie
unique ne compose pas directement des propriétés orthogonales.
[Contrat](native/include/rgn/planning/semantic/navigation_semantic.h),
[validation](native/src/planning/semantic/navigation_semantic.cpp).

Définir identités hôtes typées, catégories combinables, règles de priorité/coût,
inconnus/doublons/collisions et limites déterministes. Migrer C++/C/Java sans
allocation ni recherche de chaînes par expansion ; mesurer avant/après et tester
zones superposées/restrictions. Ajouter un enum ou renommer ne ferme pas ce ticket.

<a id="lint-002"></a>
## LINT-002 — Analyse statique globale à requalifier

Garde documentaire du **7 octobre 2026** : les douze contrats publics manquants
sont documentés ;182 en-têtes et15 contrats de stratégie passent le garde existant
Windows/Linux. Propriétaires de compatibilité, configuration/validation différées,
ownership/callbacks, unités/refus et identités persistées décrits ;36 paires de
prétraitement C++20/macros identiques sous Clang22/GCC Linux/GCC13 Windows, scope
docs du feedback passant. Commentaires uniquement, aucun mode/ABI/default changé.
Le rouge initial reste dans le lot CBS public ;pas de qualification globale
Clang-tidy ou d'architecture. [Trois catégories et preuves](test/benchmarks/reports/public-header-contracts-20261007/README.md).
Prochaine action :requalifier les21 diagnostics/16 unités du scan statique ancien,
puis réparer ses findings actuels ;ne pas remplacer ce scan par le vert documentaire.

Le build desktop GCC13 du launcher est restauré sans désactiver les warnings ;
neuf unités natives passent Clang-tidy strict. Les méthodes héritées complexes
restent sous ARCH-001/PLAN-001, sans nouveau scan global certifié.
[Preuves](test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Deux refus GCC historiques des fixtures CBS corrigés (copie de boucle et masquage du membre mémoire), rouge/vert conservé, trois layouts et capacité3, CTest de domaine et launcher3/captures inspectées ; seuils inchangés. [Preuve GCC actuelle](test/benchmarks/reports/cbs-fixture-portability-20261006/README.md).

Les qualifications de types Java sont déplacées dans les imports (33 usages
dans quatre fichiers, dont un corps de méthode). Règle obligatoire et garde
CTest/scopes Java ; sept contrats de frontière, Java FFM/publication locale
et 142 tests d'outillage Linux passent (trois ignorés).
[Périmètre et preuve](test/benchmarks/reports/java-import-style-20261002/README.md).

La table déclarative Vulkan garde ses 55 entrées ordonnées ; la convention
de statement X rend clang-format 22 idempotent sur cette table.
[Preuve](test/benchmarks/reports/format-macro-stability-20261002/README.md).

Deux masquages de paramètres de trafic réservé sont corrigés : compilation
C++20 GCC 13 avec `-Wshadow -Werror` refusée avant, acceptée après. Le refus
Release dans `addBoundaryRuns`/`vector::insert` est corrigé en ajoutant puis
permutant les mêmes points. GCC 13 strict compile le module mouvement ; sept
contrats Clang et toute la suite Java FFM passent, sorties identiques au relevé
antérieur. Pas de qualification globale GCC ni de gain temporel annoncé.
[Preuve](test/benchmarks/reports/trajectory-gcc-portability-20261002/README.md).
[Preuves ciblées](test/benchmarks/reports/reserved-traffic-shadow-20261002/README.md).

Le retour de `invalidPreparedReservations` conserve directement son optional :
diagnostic `bugprone-optional-value-conversion` reproduit sur la référence, puis
lint strict propre sur deux unités. 10/35 contrats natifs, Java/publication,
quatre catalogues physiques et comparatif contrôlé rejoués. Les binaires
diffèrent ; leur identité n'est pas revendiquée. La référence restaurée retrouve
les deux empreintes qualifiées antérieures. Aucun scan global actuel certifié.
[Retour, diagnostic et preuves](test/benchmarks/reports/prepared-optional-return-20261003/README.md).

Scan du **11 septembre**, pas état mesuré du code actuel : 254/270 unités passent,
21 diagnostics sur 16 unités (bitwise et mémoire de fixtures, autres diagnostics).
Les scans propres des fichiers modifiés ne le remplacent pas. Refaire le scan
first-party, traiter les constats en préservant assertions C, injections de panne,
prototypes stricts, exports et portabilité ; pas de suppressions générales.
[Inventaire initial](test/benchmarks/reports/clang-tidy-23/lint-inventory.json),
[dernière référence globale citée](test/benchmarks/reports/morton-lut/README.md).

<a id="reg-002"></a>
## REG-002 — Mesures et qualification multiplateforme

Les six contre-exemples du matching canonique sont corrigés dans le lot certifié : preuve dyadique du domaine, encadrement générique et certificat entier à deux termes. CBS11/Recast18/coordination35/Java, dix Studio exacts et comparatifs contrôlés passent. Les anciens essais refusés sur ressources12 restent dans leur rapport daté ; ce correctif ne qualifie pas streaming, ARM64 ou l’architecture globale.
[Correction actuelle et limites](test/benchmarks/reports/cbs-certified-objective-20261005/README.md).

Qualification datée du lot diagonal CBS (4 octobre) : **20/21** gardes absolus,
streaming `query_total_ms=389.519` > 320 ms. Référence/candidat streaming
bit-identiques ; huit rondes avec contrôles de référence donnent un verdict
**inconclusif**, jamais un pass. Le seul benchmark dont le binaire change
(`navigation-engine`) et les huit catalogues CBS passent leurs comparatifs
contrôlés, sans gain CPU revendiqué. Refus initial, logs, hash et seuils
conservés ; aucune qualification globale.
La largeur certifiée conserve ces résultats par identité des19 binaires
inchangés ; le seul navigation-engine modifié repasse son contrat et ses
huit rondes contrôlées, aucune mesure streaming répétée.
[Comparatif courant et preuves héritées](test/benchmarks/reports/cbs-bounded-storage-20261004/README.md).
[Preuves du lot diagonal](test/benchmarks/reports/cbs-zero-diagonal-20261004/README.md).

Le contrôle numérique compare les déclarations complètes plutôt que leur
formatage : 181 en-têtes aux tokens identiques, baseline de 168 déclarations
extraite de la copie non formatée, 16 régressions et deux contrats intégrés
conformes. Outillage Linux : 135 exécutés, trois ignorés ; Windows refusé
sur 11 tests d'infrastructure faute de Ninja local.
Le lot projection passe 375/375 contrats fonctionnels Linux et, dans une campagne
distincte, 21/21 contrats de benchmark ; Java FFM/publication passent également.
[Campagnes et périmètre](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
Le lot de contrats CBS compare huit catalogues physiques : 41 métriques exactes
conservées, huit rondes et contrôles de référence conformes au garde 10 % / 5 ms
(médiane native +4,27 %, dispersion visible). Studio final passe 6/6 isolé ; le
rejeu à deux workers conserve 5/6 et le timeout Volume à 240,02 s.
[Mesures, sorties et refus](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
Depuis, le scope à deux workers passe 6/6 avec le seul rejeu Volume `RUN_SERIAL`
(176 s) ; commandes, quotas et délai 240 s identiques. Les autres tests gardent
leurs workers parallèles. Cela qualifie cet ordonnancement, sans prouver un
temps universel ni corriger les anomalies d'horloge historiques.
[Isolation et métadonnées comparées](test/benchmarks/reports/studio-volume-isolation-20261003/README.md).
La phase temporelle CBS conserve ensuite 41 métriques exactes, avec médiane
native +2,09 % et contrôles conformes au même garde. Les 26 logs bruts de chacun
des deux comparatifs sont comparés en pleine largeur indépendamment du parseur
générique. Celui-ci conserve déjà le texte des métriques fonctionnelles : leur
égalité, dont le digest numérique, est exacte. Seul le garde numérique de
ressources les convertissait en flottants et perdait les hausses au-delà de 2^53.
[Vérification exacte et phase actuelle](test/benchmarks/reports/cbs-time-domain-20261003/README.md).
Le garde de ressources est désormais décimal exact : 18 refus manquants
reproduits avant, puis 145 tests recensés / 142 exécutés / trois ignorés
conformes et 52 logs CBS rejoués. Seul ce défaut est corrigé ; validation des
timings et limites historiques restent identiques.
[Correction, source et rejeu](test/benchmarks/reports/resource-integer-guard-20261003/README.md).
Le comparatif antérieur s'arrête sur sa référence à 369/373 (ancien contrôle
numérique, deux replays Recast, escalier retour) ; aucune mesure comparée
du candidat n'est qualifiée. Son résultat 20/21, streaming
`query_total_ms=363.485` au-dessus du plafond inchangé de 320 ms, reste conservé.
[Entrées et refus historiques](test/benchmarks/reports/numeric-default-format-20261002/README.md).

Les lanceurs de formatage excluent les sources archivées dans les rapports :
découverte Linux/Windows identique, seules six preuves retirées de la sélection.
[Contrôle](test/benchmarks/reports/format-evidence-ownership-20261002/README.md).

Isolation des 21 benchmarks et remplacement atomique des rapports corrigés ;
la cause des variations historiques n'est pas établie. Des binaires identiques
ont dépassé les gardes (`world-state`, `bounded-wall-pressure-64`, streaming
320 ms). Les passages plus récents ne transforment pas ces refus en succès.
Une divergence d'environ 9 % des horloges Windows/WSL a été observée hors moteur :
ne pas soustraire CPU/écoulé pour attribuer une attente ni appliquer une correction empirique.

Linux ARM64 a conservé 137/140 dans le lot spatial : attente `clock_nanosleep`,
compteurs scheduler, timeout headless/Python. La reprise globale du 3 octobre
qualifie b89937cf sur Linux x86_64 Clang 22 Release : 379/379 fonctionnels,
21/21 benchmarks dans le même CTest, 142 tests d'outillage exécutés / trois
ignorés et Java/publication locale. Les 396 anciens tests sont conservés,
timeouts identiques ; scheduler, headless, post-traitement et saut Studio passent.
Cette configuration est qualifiée, sans établir la cause de l'ancien refus
ARM64 ni des variations d'horloge. Les quatre catalogues Studio archivés
conservent leurs statuts, sélections et coûts ; préparation +24 octets par route
et sept contrôles de moins sur l'aller à 12 face à Windows restent à expliquer.
Une substitution isolée de l'objet CBS 859b4569 reproduit exactement toutes les
métriques actuelles : écarts antérieurs aux deux dernières captures, pas une
régression de celles-ci ni une qualification complète interplateformes.
Qualifier environnement/horloge, conserver refus et contrôles ; pas de relances
jusqu'au vert. `inconclusive` reste bloquant.
[Rejeu complet, sources et contre-exemples](test/benchmarks/reports/historical-replay-20261003/README.md),
[Horloges](test/benchmarks/reports/stream-diagnostic-20260914/README.md),
[refus Linux](test/benchmarks/reports/spatial-api-20260921/README.md),
[protocole](tools/test/NATIVE_REGRESSION.md).

<a id="tool-001"></a>
## TOOL-001 — Index Codebase Memory heuristique

Le fork local v0.10.8 omet un appel `MovementController::maintainTrajectory` vers
le tracker et associe `std::min` à `RgnAabb::min`. Un essai annonce 53 230 nœuds /
233 213 arêtes puis zéro projet ; nouvelle indexation : `Pipeline failed`.
Reproduire disponibilité et résolution ; confirmer toute relation avec sources,
`rg` et outils compilateur. L'index annoncé ne certifie ni absence d'appel ni
absence de duplication. Cet outil optionnel ne bloque pas le build.
[Installation, reproduction et limites](tools/codebase-memory-mcp/README.md).
