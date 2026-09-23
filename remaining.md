# Travail restant — BeyondTheStars

État au **22 septembre 2026**. L’unification recensée est livrée ; le lot lissage
et ses validations sont détaillés dans les [preuves](test/benchmarks/reports/smoothing-algorithms-20260922/README.md).
Il reste **93 cases non cochées** et **10 tickets actifs** : ce fichier reste la
checklist de l’objectif complet, au-delà de la seule unification.

Une case non cochée signifie non terminé ou non démontré, pas nécessairement
absent du code. Cocher uniquement avec une preuve correspondant au périmètre.
[tickets.md](tickets.md) résume les tickets, [debt.md](debt.md) leurs défauts et
[strat.md](strat.md) les choix techniques. Le SDK Java reste maintenu indépendamment.

## Point de dÃ©part acquis â€” ne pas refaire

Les cinq racines de packages, MotionPlan, l'ABI C/Java, les snapshots, le streaming,
les LOD, le scheduler, les actions et plusieurs admissions mÃ©moire existent dÃ©jÃ .
Cela ne clÃ´t pas leur intÃ©gration ni leur validation complÃ¨te. Les 83 tests du
dernier lot concernent ce lot et ses consommateurs ; ils ne prouvent pas la
fluiditÃ© dâ€™exÃ©cution, la paritÃ© Mercuna ou un plafond mÃ©moire de tout le processus.

## 1. PrioritÃ© immÃ©diate â€” rÃ©soudre les dÃ©fauts reproduits

### Confort près des bords — KIN-001

- [x] Séparer la marge latérale Ground de la tolérance verticale ; tester murs, coin intérieur, trous, pente et raccords, dans les deux sens et à trois échelles. Vérifier le vol avec son oracle natif. [Preuves](test/benchmarks/reports/edge-comfort-20260921/README.md).
- [x] Permettre au lissage comfort de quitter un endpoint exactement sur un bord par un segment droit certifié ; conserver endpoints, source, continuité de direction et refus du rayon supplémentaire. Cas natif et Java initialement rouges, puis verts ; Windows 173/173, Linux ciblé 3/3 et trois comparatifs passent. [Preuves](test/benchmarks/reports/edge-comfort-20260921/README.md).

### Algorithmes de lissage et approche des actions — KIN-001, 22 septembre 2026

- [x] Composer Hermite cubique, Catmull–Rom centripète, spline cubique naturelle et polyligne avec recherche directionnelle ou descente de gradient ; fitter/oracle/endpoints/budgets partagés. C++, ABI 1.70, Java, popup et persistance couvrent les 12 combinaisons. [Contrats](docs/smoothing_algorithms.md), [preuves](test/benchmarks/reports/smoothing-algorithms-20260922/README.md).
- [x] Corriger les subdivisions qui figent les coins, le sous-échantillonnage de la courbure et les réparations qui font de trop grands détours ; rejouer 9 pipelines courbes sur les 24 scènes et 48 variantes éditées/inversées. [Preuves](test/benchmarks/reports/smoothing-algorithms-20260922/README.md).
- [x] Réduire l'approche lente des points de saut avec la loi d'arrivée en puissance 2/3, en anticipant aussi la courbure terminale ; conserver les 22 réussites du corpus Recast externe et ses autres verdicts. Les seuils de la campagne restent inchangés. [Preuves](test/benchmarks/reports/smoothing-algorithms-20260922/README.md).
- [ ] Assurer la continuité dynamique entre déplacement, lancement et réception d'une action : le runner réinitialise encore la vitesse à la réception ; les contacts et la conservation de l'élan restent à traiter. Étendre les mesures de fluidité aux routes Recast encore incomplètes.

### Lissage Ground sur un virage en L

- [x] Extraire un test natif minimal du fixture `previewPreservesATurnAndTheExplicitDiscreteFallback` : Ground en L, links dÃ©sactivÃ©s, dÃ©part `(-3, 0, 0)`, arrivÃ©e `(0, 7, 0)` en coordonnÃ©es natives. Preuve : `ground_trajectory_tests.cpp::previewGroundTurn`, gÃ©omÃ©trie/profil identiques ; reproduction rouge `build/ground-turn-before.log`.
- [x] Expliquer pourquoi les rÃ©glages par dÃ©faut retournent `FITTING_FAILED / NO_COLLISION_FREE_CURVE` : vÃ©rifier corridor sÃ©lectionnÃ©, support, prÃ©dicats et rÃ©paration des tangentes, sans prÃ©sumer de la cause. Preuve : `build/ground-turn-probe.log` ; sommet du bord intÃ©rieur `(-1.5, 2.25, 0.1)`, segments de rayon nul admis, enveloppes positives refusÃ©es malgrÃ© les 12 rÃ©ductions de tangentes. Voir `ground-turn` dans `strat.md`.
- [x] Corriger la cause sans dÃ©sactiver les contrÃ´les de collision, augmenter arbitrairement les tolÃ©rances ou maquiller le fallback en certification. Preuve : rÃ©paration locale bornÃ©e dans `navigation_trajectory.cpp`, oracle inchangÃ© ; `ground-trajectory` passe les 16 variantes du L.
- [x] DÃ©montrer un virage continu contenu dans le corridor quand il est gÃ©omÃ©triquement rÃ©alisable ; conserver un refus/fallback explicite quand il ne l'est pas. Preuve : `certifiedSamples`, 2 001 Ã©chantillons par variante, support/cordes/progression/tangentes vÃ©rifiÃ©s ; `convexBoundaryTurn` conserve un refus explicite pour un inset impossible.
- [x] Ajouter les variantes inversÃ©es, translatÃ©es, Ã©troites, avec coins concaves/convexes et avec budget de fitting Ã©puisÃ©. Preuve : `ground-trajectory`, matrice 2 largeurs Ã— 2 translations Ã— 2 miroirs Ã— 2 sens, bord convexe et 16 Ã©puisements de budget ; `build/ground-turn-variants.log`.

Le lot `ground-turn` ferme le dÃ©faut natif reproduit. Les preuves natives et
leurs limites sont dÃ©taillÃ©es dans `strat.md` ; pas de gain CPU revendiquÃ©.
Validation historique : 74/74 tests natifs complets, 64/64 minimaux et suite Java ABI ;
deux rÃ©gressions de kernels sous Windows ARM64.
La DLL Engine passe dÃ©sormais sous Windows ARM64 avec le wrapper atomique portable
existant : [lot `windows-engine`](test/benchmarks/reports/windows-engine/README.md).
Le contrÃ´le multiplateforme global de la section 8 reste ouvert.

### Divergence streaming / monolithique

- [x] Actualiser le bilan du corpus sur la base `a69ea794` : 1 536 comparaisons Release, aucun trajet perdu ni contrÃ´le structurel/origine en Ã©chec ; 36 routes supplÃ©mentaires et 49 diffÃ©rences d'actions restent Ã  expliquer. [Rejeu et preuves du 11 septembre](test/fixtures/recast-v1.6.0/audit-20260911/README.md).

- [ ] DÃ©terminer si l'Ã©chec vient du stade coarse, des coutures/portails, de la sÃ©lection du corridor ou d'une diffÃ©rence d'intÃ©gration.
- [ ] Corriger le dÃ©faut Ã©tabli et transformer le cas en rÃ©gression ; ne pas remplacer silencieusement le streaming par un build monolithique en production.
- [ ] Comparer existence, validitÃ©, actions et longueur du trajet streamÃ©/monolithique aprÃ¨s raffinement, puis aprÃ¨s Ã©dition locale.
- [x] Corriger les rejets de portails dus aux hauteurs des polygones simplifiÃ©s sur terrain non planaire. Preuve : `ground-detail-portals`, capture des triangles dÃ©taillÃ©s, coalescence des intervalles colinÃ©aires d'une mÃªme cellule et rÃ©gression externe `ground-corpus.dungeon` ; [rÃ©sultats et protocole](test/fixtures/recast-v1.6.0/VALIDATION.md).
- [x] Versionner un corpus externe reproductible et exÃ©cuter les comparaisons dans les deux sens, aprÃ¨s raffinement et Ã©dition locale, avec/sans links. Preuve : trois scÃ¨nes Recast v1.6.0 intactes, licence et SHA-256 vÃ©rifiÃ©s par CMake ; [audit de 1 536 comparaisons](test/fixtures/recast-v1.6.0/VALIDATION.md), divergences conservÃ©es explicitement.
- [x] Fermer le refus d'extraction verticale sur `undulating` sans assouplir le contrÃ´le des marches. Preuve : reprojection dÃ©taillÃ©e de l'origine aprÃ¨s le funnel, rÃ©gressions CTest `ground-corpus.undulating-{walk,links}` dans les deux sens et aprÃ¨s Ã©dition, et interpolation indÃ©pendante du support des origines ; [rapport](test/fixtures/recast-v1.6.0/ORIGIN_VALIDATION.md).
- [x] Corriger le trou de 2 m et la marche de 1 m traversant une couture : halo de capture, relais aux endpoints attachÃ©s et conservation des actions colinÃ©aires. Preuve : `ground-streaming-actions`, 64 comparaisons (axes/sens/coordonnÃ©es nÃ©gatives/Ã©dition), chutes Ã  sens unique, links dÃ©sactivÃ©s, cache, rollback et identitÃ©/endpoints dans `MotionPlan` ; [rapport et images](test/fixtures/recast-v1.6.0/ACTION_VALIDATION.md).
- [x] Corriger le faux succÃ¨s Ã  l'Ã©tage infÃ©rieur du tÃ©moin `nav_test`, paire 8 : sÃ©lectionner les projections avant le coÃ»t du trajet. Preuve : mÃªme test liÃ© Ã  l'ancienne/nouvelle bibliothÃ¨que, translations/rÃ©solutions/sens/Ã©dition, images natives et 1 536 comparaisons sans perte ; extras 36 â†’ 6. [Rapport](test/fixtures/recast-v1.6.0/endpoint-projection-20260911/README.md). Ce pÃ©rimÃ¨tre fonctionnel ne vaut pas validation globale des performances.
- [x] Ã‰tablir le contrat des sept variantes de projection : rÃ©gression native sur 250 000 triangles, budgets, partiels et deux sens ; les assertions Ã©chouent avant le correctif et passent aprÃ¨s. Les 29 captures restent strictement identiques au correctif du 11 septembre ; [preuves](test/fixtures/recast-v1.6.0/projection-contract-20260914/README.md).
- [x] Revalider le plafond streaming sur huit paires alternÃ©es le 14 septembre : mÃ©diane 287,256 ms, maximum 289,155 ms, huit sÃ©ries sous 320 ms ; seuils et comparateur inchangÃ©s. Cette sÃ©rie ne clÃ´t pas la campagne globale ni REG-002.
- [x] RÃ©parer la configuration CMake propre aprÃ¨s le lot de projection : sÃ©parer la faÃ§ade Ground et l'algorithme de requÃªte, identique aprÃ¨s dÃ©placement, au lieu de relever la limite de 600 lignes ; 87 tests passent.
- [x] Ã‰viter les points temporaires des estimations Ground sans action : 110 551 allocations et 28 953 920 octets cumulÃ©s Ã©vitÃ©s sous Memcheck, sans erreur/fuite ; 87 tests par version, 21 benchmarks contrÃ´lÃ©s et 29 routes identiques. MÃ©diane streaming 287,475 â†’ 277,239 ms sur huit paires ; [mesures et Ã©chec global conservÃ©](test/benchmarks/reports/ground-estimates-20260914/README.md).
- [ ] Terminer la campagne globale de non-rÃ©gression sur une rÃ©fÃ©rence contenant le contrat de projection corrigÃ©, avec contrÃ´les de stabilitÃ© et tous les benchmarks/catalogues ; conserver la rÃ©fÃ©rence antÃ©rieure et ses Ã©checs comme preuve du dÃ©faut.
  Le lot d'estimations est refusÃ© sur `bounded-wall-pressure-64` (51,181 â†’ 59,626 ms) Ã  exÃ©cutables identiques. Le lot suivant, qui ajoute les contrÃ´les de catalogues, s'arrÃªte plus tÃ´t sur `ground-streaming` Ã  343,478 ms pour 320 ms, avec le mÃªme binaire streaming. Les 20 scÃ©narios des catalogues passent sÃ©parÃ©ment sous contrÃ´le, sans valider la campagne globale ; [rÃ©sultats et refus conservÃ©s](test/benchmarks/reports/catalog-controls-20260914/README.md).
- [x] Produire des preuves visuelles reproductibles des tests avec triangles source, navmesh, corridors retenus et actions explicites : [captures natives et images](test/fixtures/recast-v1.6.0/evidence/README.md). Les corridors proviennent de `Path::topology`, pas des flags de la derniÃ¨re requÃªte de debug.
- [x] IntÃ©grer lâ€™audit strict du support des points dans le test corpus (`--audit-support`) et conserver les six extras dans les deux sens : 88 tests fonctionnels, 1 536 comparaisons, 280 973 points examinÃ©s ; mutation origine seule refusÃ©e. Lâ€™audit strict reste rouge sur 1 330 points dâ€™`undulating` ; cette case valide lâ€™outillage, pas le support gÃ©nÃ©ral. [Preuves et images](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md).
- [x] Conserver les positions distinctes des arrivÃ©es dâ€™action et connecteurs dans `PathComposer`, mÃªme Ã  moins de 0,1 mm : rÃ©gression rouge/verte, lint et campagne globale acceptÃ©s ; [preuves](test/benchmarks/reports/junction-endpoints-20260914/README.md), `1cf0e89f`.
- [ ] Ã‰tablir le support des points de jonction hors des plages de corridor adjacentes et distinguer arrondis et projections. Lâ€™audit strict passe de 1 330/280 973 Ã  2 110/281 877 points refusÃ©s aprÃ¨s conservation des endpoints distincts ; les deux captures sont conservÃ©es, sans tolÃ©rance Ã©largie.
- [ ] Fermer les autres configurations de coutures avec actions et les routes supplÃ©mentaires/diffÃ©rences d'actions du corpus. Les contrÃ´les d'identitÃ© et de support ne prouvent pas la validitÃ© corporelle de toute la route ni l'exÃ©cution physique ; voir STREAM-001 dans `debt.md`.

Preuve historique : `build/plan-preview-legacy-replay.log` rapportait un Ã©chec
streaming contre 211 points monolithiques. Les reproductions natives et le corpus externe restent les entrÃ©es de validation.

## 2. MotionPlan, suivi naturel et exÃ©cution rÃ©elle

### Lot utilisateur du 15 septembre â€” port, fluiditÃ© et atelier

- [x] Corriger le plafonnement de vitesse et le point hors corridor des rapports du port ; conserver le refus Ã  512 points et exposer le budget. Les deux scÃ¨nes arrivent dans les deux sens, avant/aprÃ¨s Ã©dition, avec le contrÃ´leur seul et le runner : 16 parcours ; le nouveau contrat Ã©choue avec les bibliothÃ¨ques antÃ©rieures. [Preuves](test/benchmarks/reports/port-navigation-20260915/README.md).
- [x] Mesurer les phases de reconstruction et dÃ©porter import/build dans un job isolÃ© ; refuser un rÃ©sultat pÃ©rimÃ©, prÃ©server l'ancienne scÃ¨ne sur erreur de lecture et garder Ã©ditable un terrain dont la construction native Ã©choue. Contrats de job et comparaison graphique/sans interface retenus dans le mÃªme lot.
- [ ] RÃ©duire les deux constructions de maillage dÃ©taillÃ© du port, mesurer les trÃ¨s gros imports et permettre l'annulation ; la copie de gÃ©omÃ©trie reste synchrone.
- [x] Fournir 24 cartes distinctes, un runner sans dÃ©pendances graphiques et des rapports/captures. Comparaison GUI/headless exacte hors temps de calcul : 24/24 ; gÃ©nÃ©ration Windows/Linux identique aprÃ¨s sÃ©rialisation float32, sans changement des rÃ©sultats natifs.
- [x] Obtenir 24 arrivÃ©es sans Ã©chec et ajouter les critÃ¨res de fluiditÃ© du catalogue : 24/24 cartes et 24 variantes sur Windows/Linux ARM64 (six rÃ©gressions, deux sens, terrain initial/modifiÃ©). DurÃ©es, vitesse et Ã©pisodes au ralenti sont contrÃ´lÃ©s par une politique JSON ; [preuves](test/benchmarks/reports/map-fluidity-20260915/README.md).
- [x] Porter le droit de vol par agent dans le profil natif et les builders C++/Java ; migrer les anciennes scÃ¨nes, refuser un vol non autorisÃ© et rejouer quatre croisements sol/vol. [Preuves](test/benchmarks/reports/agent-flight-20260915/README.md).
- [x] Regrouper lecture, pas, reset, export, bilan et mesures dans la Chronologie ; vÃ©rifier les clics ImGui et les captures natives.
- [ ] Proposer dans l'Ã©diteur les transitions automatiques entre marche et vol avec dÃ©collage/atterrissage ; le programme choisit actuellement un domaine autorisÃ©.
- [ ] Terminer la preuve globale de code inutilisÃ© avec toutes les configurations : CLion absent, Cppcheck conserve des limites de parsing et des candidats d'API/dÃ©pendances. Le helper de tests sans appel et l'ancien mode global sont supprimÃ©s ; ce nettoyage ne certifie pas zÃ©ro code mort.
- [ ] Ã‰tendre la garantie de confort au-delÃ  de ce catalogue : actions, contraintes dynamiques d'avoidance et simulation physique complÃ¨te. Les budgets de durÃ©e et les contrÃ´les de contact ne constituent pas une preuve universelle de trajectoire optimale.
- [ ] Fermer la non-rÃ©gression historique de ce lot : 89 contrats fonctionnels par version passent, mais streaming dÃ©passe 320 ms et les routes strictes changent aprÃ¨s rÃ©paration des arrondis. Conserver le refus et examiner les captures/mesures, sans modifier les seuils.
- [x] Rejouer les 85 contrats natifs Windows/Linux, le corpus Recast, Java ABI/FFM, le lint Python, clang-tidy (18 unitÃ©s modifiÃ©es) et la revue complÃ¨te de duplication. Conserver les deux Ã©checs Ã©diteur historiques restants, sans relever leurs seuils.
- [x] Rejouer le contrat historique boÃ®te/capsule : il passe sur Windows/Linux dans le lot fluiditÃ©.
- [x] Corriger le refus historique du second agent de saut : filtrer les endpoints projetÃ©s avant sÃ©lection, sans marge de cellule sur les capacitÃ©s. Saut de 3,71 m exÃ©cutÃ© dans les deux sens pour une portÃ©e de 4 m, rÃ©gression native Ã  trois Ã©chelles et Windows 135/135. [Preuves](test/benchmarks/reports/jump-range-20260916/README.md). Reprise Linux encore bloquÃ©e par WSL.
- [x] VÃ©rifier les 112 entrÃ©es de la table C dans les downcalls Java et corriger la documentation Ground obsolÃ¨te d'aprÃ¨s le contrat FFM exÃ©cutÃ©.
- [x] Exposer les deux solveurs d'avoidance Ã  Java avec leurs cinq politiques, shapes, paires, obstacles, cycle de simulation et intentions ; vÃ©rifier 16 campagnes natives FFM, les croisements et la durÃ©e de vie. Ajouter le garde-fou de paritÃ© sur les 132 entrÃ©es C et les builders ; [preuves du lot en cours](test/benchmarks/reports/navigation-modes-20260915/README.md).
- [x] Corriger les refus comfort de patrouille et de vol ; 24/24 cartes et 24 variantes supplÃ©mentaires passent sous Windows et Linux avec les critÃ¨res de fluiditÃ© inchangÃ©s. Contraindre ORCA au plan de vitesse propre Ã  l'agent, borner les tangentes et sÃ©lectionner la courbe certifiÃ©e selon un objectif commun. [Preuves](test/benchmarks/reports/navigation-modes-20260915/README.md).
- [x] Ã‰viter la dÃ©rive numÃ©rique des contrÃ´les de segments et rejeter tÃ´t les candidats en collision ; corpus indÃ©pendant de 480 segments, trois Ã©chelles et deux sens, plus le cas tangent conservÃ©.
- [x] Revoir les duplications du lot : 1 090 groupes avec dÃ©cisions explicites, supplÃ©ment libclang et 12 passes PMD ; garde-fou historique validÃ©. 48 unitÃ©s modifiÃ©es passent clang-tidy, Java FFM/Javac/Javadoc/Spotless passent. Cela ne clÃ´ture pas LINT-002 ni la paritÃ© de toutes les familles C++.
- [x] Rejouer la comparaison globale du lot aprÃ¨s rÃ©cupÃ©ration WSL : 89 tests de rÃ©fÃ©rence et 95 du candidat, 21 contrats/comparatifs, 29 variantes streaming identiques et 20 scÃ©narios d'avoidance passent le 16 septembre. Trajectory : mÃ©dianes 833,7 / 850,4 ms, contrÃ´le 873,6 ms, plafond relatif 917,1 ms. Seuils inchangÃ©s ; les deux campagnes nÃ©gatives restent conservÃ©es. [Rapport final](test/benchmarks/reports/navigation-modes-20260915/regression-recovered.json). La dette d'horloge REG-002 reste ouverte.
- [ ] Terminer l'inventaire sÃ©mantique de toutes les fonctions publiques C++ et de leurs Ã©quivalents C/Java ; l'audit des downcalls ne constitue pas cette preuve de couverture complÃ¨te.

- [ ] Auditer la certification Ground sur tout le corridor sÃ©lectionnÃ©, y compris les unions de snapshots, les coutures, les Ã©tages et les dÃ©gagements supplÃ©mentaires.
- [ ] VÃ©rifier la continuitÃ© de tangente des spans ordinaires ; mesurer les ruptures, courbures et Ã -coups au lieu de juger uniquement le statut de succÃ¨s.
- [ ] VÃ©rifier que le curseur ne saute aucune action, ne reboucle pas sur un segment proche et progresse correctement sur les chemins qui se croisent.
- [x] EmpÃªcher une arrivÃ©e prÃ©maturÃ©e lorsqu'une courbe revient prÃ¨s de son dÃ©part, ainsi que le dÃ©clenchement anticipÃ© de l'action suivante. Preuve : `ground-trajectory` reproduit deux boucles terminÃ©es au premier appel avant correction (`build/motion-loop-before.log`) ; 32 variantes, 16 000 observations ordonnÃ©es, attente initiale et rÃ©installation ; `provider-link-motion::loopBeforeAction` vÃ©rifie la frontiÃ¨re d'action dans le service. Les croisements internes et la projection gÃ©nÃ©rale restent ouverts.

Validation `motion-loop` : 77/77 tests natifs hors corpus en 22,62 s, suite Java
ABI et les anciens contrÃ´les hÃ´tes. Valgrind : 279 623
allocations/libÃ©rations pour Ground et 6 827 pour les actions, aucune erreur ni
fuite (`build/motion-loop-{final-native,java-abi,valgrind,actions-valgrind}.log`).
La [planche et sa capture](test/fixtures/motion-loop/evidence/README.md) sont
gÃ©nÃ©rÃ©es par la chaÃ®ne CMake/CTest existante, dÃ©sormais quatre images par lot.
Les trois tests concernÃ©s sont rejouÃ©s aprÃ¨s les derniÃ¨res corrections d'export,
avec les cinq contrÃ´les d'Ã©chec de gÃ©nÃ©ration ; clang-tidy, format et scan de dette
sont verts (`build/motion-loop-{final-targeted,visual-failures,tidy-final-clean}.log`).

- [ ] Valider le look-ahead sur virages serrÃ©s, faible vitesse, arrÃªt, reprise et changements de segment ; il ne doit pas provoquer de raccourci hors corridor.
- [x] Corriger la sortie de support du mur sculptÃ© fourni le 14 septembre : conserver les coins nÃ©cessaires, contrÃ´ler le pas aprÃ¨s accÃ©lÃ©ration/jerk et aligner l'intÃ©gration de l'Ã©diteur sur les pieds. Le fixture utilisateur arrive dans les deux sens, avant/aprÃ¨s Ã©dition, avec le framework seul et dans l'Ã©diteur ; le gabarit et les oracles restent inchangÃ©s. [RÃ©gression, rapports et limites](test/benchmarks/reports/editor-wall-20260914/README.md). Cette case ne clÃ´t pas le confort global, les contacts dynamiques ni toutes les routes.
- [x] Distinguer approche lente, cible de visÃ©e mobile et blocage rÃ©el : progression lente prÃ¨s d'un coin, immobilitÃ©, dÃ©placement rÃ©siduel aprÃ¨s blocage et reprise franche sont testÃ©s ; le contrat historique de foule garde son exigence de blocage explicite. [Preuves du mÃªme lot](test/benchmarks/reports/editor-wall-20260914/README.md).
- [x] Conserver le dernier endpoint acceptÃ© comme rÃ©fÃ©rence de maintenance : refus rejouables, petits dÃ©placements cumulÃ©s et invalidation aprÃ¨s retarget externe. Preuve : `trajectory-shape::retargetCache` rouge avant correction ; `trajectory-retarget` passe de 8 000 observations incohÃ©rentes sur 10 000 Ã  zÃ©ro, avec rÃ©gression par le contrÃ´leur et 77/77 tests natifs hors corpus. [Rapport, comparaison historique et limites](test/benchmarks/reports/retarget-cache/README.md). Le transfert gÃ©omÃ©trique gÃ©nÃ©ral du curseur et les croisements restent Ã  auditer.
- [x] Borner la projection aprÃ¨s raccourcissement et maintenir la commande de retour tant que l'endpoint reste distant. Preuve : `trajectory-shape::shortenedTrajectory`, 48 variantes XYZ/sens/translation/longueur/mode, conversion hors plage et arrÃªt prÃ©maturÃ© reproduits avant correction puis absents aprÃ¨s ; [protocole et validation](test/benchmarks/reports/retarget-short/README.md). Le suivi physique et le transfert gÃ©nÃ©ral entre courbes dÃ©formÃ©es restent ouverts.
- [ ] VÃ©rifier les enveloppes de vitesse, accÃ©lÃ©ration, freinage et jerk avec les limites rÃ©elles de l'agent, sans arrÃªt superflu Ã  chaque waypoint.
- [ ] Fermer les lacunes d'atterrissage de KIN-001 : support physique, gabarits non sphÃ©riques, observation fraÃ®che et mutations du monde aprÃ¨s publication.
- [ ] VÃ©rifier toute la chaÃ®ne des sauts Ground jusquâ€™Ã  Engine/C/Java ; ne pas confondre les tests du helper balistique C++ avec cette chaÃ®ne.
- [ ] Tester les routes multi-providers et multi-actions dans les deux sens, les transitions sans dÃ©placement, les annulations et les nouvelles destinations pendant une action.
- [ ] DÃ©finir puis implÃ©menter le contrat corporel de Surface : rayon positif, support, plis, bords, trous et `captureMotionConstraint` retenu/rÃ©visionnÃ© (SURF-001).
- [ ] Valider le suivi Surface et Volume jusqu'Ã  Engine/C/Java sans annoncer une certification de corps Ã  partir d'un simple point-agent.


## 3. Corridors et visualisation fidÃ¨les

- [ ] VÃ©rifier dans lâ€™Ã©diteur que corridor, route source, courbe affichÃ©e et action appartiennent Ã  la mÃªme requÃªte/gÃ©nÃ©ration.
- [ ] VÃ©rifier le rafraÃ®chissement du visuel aprÃ¨s replanification, mutation, raffinement et changement de segment ; retirer les anciens snapshots au bon moment.
- [ ] VÃ©rifier la fidÃ©litÃ© gÃ©omÃ©trique des cordes d'affichage sur les virages Ã©troits : les Ã©chantillons natifs ne certifient pas automatiquement chaque corde dessinÃ©e.
- [ ] Distinguer clairement courbe certifiÃ©e, fallback discret et connexion d'action ; ne pas dessiner un arc physique sans donnÃ©es natives correspondantes.
- [ ] Couvrir les niveaux de dÃ©tail, preview sans mouvement, annulation et troncature avec absence de jonction artificielle entre spans.
- [ ] Mesurer coÃ»t de capture, allocations et coÃ»t de rendu sur les grandes routes ; utiliser un transport bulk si les appels d'Ã©chantillonnage individuels deviennent dominants.
- [ ] VÃ©rifier que le budget visuel ne dÃ©grade jamais le plan exÃ©cutÃ© et que les rapports restent exploitables sous troncature.

## 4. Engine, C et Java â€” contrats complets et responsabilitÃ©s

- [ ] Ã‰tablir la matrice C++ â†’ C â†’ Java des fonctionnalitÃ©s publiques : configuration, rÃ©gions, agents, requÃªtes, MotionPlan, actions, corridors, diagnostics et budgets.
- [ ] Fermer les Ã©carts rÃ©els de cette matrice et leurs tests de layout, ownership, fermeture, exceptions, annulation et durÃ©e de vie des snapshots.
- [ ] DÃ©cider explicitement de l'exposition du gÃ©nÃ©rateur balistique avec son oracle complet ; ne pas exposer un helper partiellement sÃ»r comme une garantie d'exÃ©cution.
- [ ] VÃ©rifier que les bindings transportent les contrats sans refaire recherche, fitting, progression, dÃ©viation ou replanification gÃ©nÃ©rique.
- [ ] Auditer les sept capacitÃ©s dÃ©jÃ  engagÃ©es de bout en bout, puis corriger uniquement les manques Ã©tablis :
  - [ ] RequÃªtes Engine asynchrones, annulation et rÃ©sultat pÃ©rimÃ©.
  - [ ] Recalcul automatique aprÃ¨s Ã©dition locale et rÃ©utilisation du prÃ©fixe/suffixe encore valide.
  - [ ] Ordonnancement build/query unifiÃ©, prioritÃ©s autour des agents et absence de famine.
  - [ ] LOD superposÃ©s : choix selon l'agent, changement de LOD et validitÃ© des caches.
  - [ ] Streaming hiÃ©rarchique longue distance et continuitÃ© lors du chargement/dÃ©chargement.
  - [ ] Obstacles temporairement immobiles : insertion, dÃ©placement, retrait et reconstruction Ground cohÃ©rente.
  - [ ] Multi-waypoints jusqu'Ã  C/Java, remplacement et annulation sans rÃ©surrection de destinations.

- [x] Conserver et reprendre les synchronisations Ground d'obstacles refusÃ©es, fusionner les notifications et rÃ©utiliser les rÃ©gions dÃ©jÃ  rÃ©ussies. Preuve : `engine_async_publication_tests.cpp` â€” mur bloquant aprÃ¨s reprise du budget, passage rÃ©tabli aprÃ¨s retrait, deux rÃ©gions avec refus partiel, tÃ¢che unique en file et repos aprÃ¨s succÃ¨s ; reproduction rouge `build/ground-maintenance-before.log`. Validation : 75/75 tests natifs hors corpus, Java ABI et Valgrind sans erreur ni fuite (`build/ground-maintenance-{native,java-abi,valgrind}.log`).

- [x] Conserver les obstacles intÃ©grÃ©s dans une synchronisation Ground, inclure leurs triangles dans la limite d'entrÃ©e et garder la source hÃ´te sÃ©parÃ©e. Preuve : `engine_async_publication_tests.cpp::groundSynchronizationPreservesObstacles`, Ã©chec avant correction (`build/ground-obstacle-sync-before.log`), puis routes dans les deux sens, source modifiÃ©e, gÃ©nÃ©ration inchangÃ©e rÃ©utilisÃ©e, refus atomique, dÃ©placement et retrait sans boÃ®te fantÃ´me. Le chargement de nouveaux streams/LOD et la maintenance des marges sont traitÃ©s ci-dessous.

Validation du lot `ground-obstacle-sync` : 75/75 tests natifs hors corpus, 31
contrÃ´les hÃ´tes historiques, Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-sync-{native,java-abi,valgrind,tidy-final}.log`).

- [x] Inclure les obstacles antÃ©rieurs au chargement initial des streams Ground et de tous les niveaux d'un lot LOD, avant publication. Preuve : `engine_async_publication_tests.cpp::groundRegistrationIncludesExistingObstacles`, deux Ã©checs avant correction (`build/ground-obstacle-registration-before.log`), refus typÃ© du second LOD sans rÃ©gion partielle, budget restituÃ©, rÃ©gion distante prÃ©servÃ©e, capture de 14 triangles par stream, blocage immÃ©diat dans les deux sens puis retrait sans boÃ®te fantÃ´me. Les builders monolithiques restent ouverts ; la sÃ©lection et la maintenance des marges sont traitÃ©es ci-dessous.

Validation du lot `ground-obstacle-registration` : 75/75 tests natifs hors corpus,
Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-registration-{native,java-abi,valgrind,tidy-final}.log`).

- [x] SÃ©lectionner et reconstruire les rÃ©gions Ground touchÃ©es uniquement par la marge d'un obstacle, y compris aprÃ¨s dÃ©placement/retrait. Preuve : `engine_async_publication_tests.cpp::paddedGroundObstacleAtBoundary`, huit cas axe/signe/ordre de chargement, 24 assertions rouges avant correction (`build/ground-obstacle-padding-before.log`), puis routes dans les deux sens, synchronisation, dÃ©placement extÃ©rieur, retour et retrait verts (`build/ground-obstacle-padding-targeted.log`). Les voisinages LOD/3D gÃ©nÃ©raux restent Ã  valider.

Validation du lot `ground-obstacle-padding` : 75/75 tests natifs hors corpus,
Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-padding-{native,java-abi,valgrind,tidy}.log`).

## 5. Architecture, configuration et suppression de dette

- [x] Revoir les cinq propriÃ©taires `world`, `navigation`, `planning`, `motion`, `engine` et identifier les ports hÃ´tes manquants, sans confondre les 140 fonctions C couvertes en Java avec toutes les interfaces C++. [Inventaire des contrats unifiés](docs/extensibility_audit.md).
- [x] Vérifier les contrats, stratégies, capacités, paramètres C++/C/Java, sérialisation et vues des familles recensées. [Bilan du périmètre et preuves](docs/extensibility_audit.md). Les refus de domaine restent explicites.
- [x] Partager l'inspection Ground/Volume/Surface, streaming, Engine et repÃ¨res mobiles, avec capacitÃ©s, captures possÃ©dÃ©es, limites, ABI C/Java, rendu et rapports communs. Contrats Windows : 134/135 (seul Ã©chec historique du saut), minimal 75/75 ; Java complet/minimal et inspection Linux ciblÃ©e. [Contrat et limites](docs/navigation_inspection.md).
- [x] Partager les corridors Ground/Surface/Volume, leur gÃ©omÃ©trie typÃ©e et leur provenance jusque C/Java et au runner ; transformer leurs sommets dans les repÃ¨res mobiles sans modifier les captures historiques. Capture volumique bornÃ©e, cinq algorithmes, trois Ã©chelles, Ã©ditions et trajets inversÃ©s ; Windows 137/137, minimal 77/77, Java complet/minimal. [Preuves](test/benchmarks/reports/corridors-20260916/README.md). Comparatif : 20/21, refus conservÃ© sur les 24 octets supplÃ©mentaires de provenance par snapshot ; aucune amÃ©lioration temporelle revendiquÃ©e.
- [x] Partager les requÃªtes synchrones Java par `QueryableNavigation` et leur marshalling par `NativeQueries`, y compris l'appel Engine qui conserve sa sÃ©mantique d'exÃ©cution. Contrats FFM complets/minimaux et constructeurs historiques conservÃ©s dans le mÃªme lot.
- [x] Publier les rÃ©gions natives Volume/Surface dans le contrat commun ; borner travail et scratch d'inspection, conserver ces limites en C/Java, scÃ¨ne, build graphique et headless. Supprimer le cache de rÃ©gions Ground remplacÃ©. Windows complet/minimal, FFM et corpus passent ; [preuves](test/benchmarks/reports/regions-20260916/README.md).
- [x] Publier la matrice des 25 groupes d'options et des algorithmes, avec support natif/adaptÃ©/refusÃ©/inconnu C++/C/Java ; partager les refus Ground/Surface et l'annotation direction/courbure/vitesse. Corriger les budgets d'expansion et traces Ground. Windows 137/137, minimal 77/77, Java et clang-tidy ; [contrat](docs/query_capabilities.md), [preuves](test/benchmarks/reports/capabilities-20260916/README.md).
- [x] GÃ©nÃ©raliser les politiques personnalisÃ©es de recherche hors de Volume/Int3 : filtre, coÃ»t et heuristique communs Ground/Surface/Volume, builders et ports C/Java (ABI 1.37). Ownership en file, erreurs, repÃ¨res, annulation/dÃ©lais et segments lissÃ©s vÃ©rifiÃ©s ; Windows 138/138, minimal 78/78 et Java. [Contrat](docs/query_policies.md), [preuves](test/benchmarks/reports/query-policy-20260916/README.md).
- [x] Exposer une stratÃ©gie hÃ´te de dÃ©placement des points de lissage : mÃªme fitter/oracle, endpoints et enveloppe conservÃ©s, erreurs et retarget transactionnels, builders C++/C/Java (ABI 1.38). Les fonctions hÃ´tes ne sont pas sÃ©rialisables en scÃ¨ne. [Contrat et limites](docs/smoothing_strategies.md), [preuves](test/benchmarks/reports/smoothing-strategy-20260917/README.md).
- [x] Exposer modÃ¨les physiques intÃ©grÃ©s et personnalisÃ©s, registres retenus et configurations complÃ¨tes C++/C/Java (ABI 1.39). Validation et adaptateur de plugin partagÃ©s, 38 valeurs par dÃ©faut gÃ©nÃ©rÃ©es ; erreurs, durÃ©e de vie et paritÃ© testÃ©es. Le runner consomme désormais ces contrats : [exécution et limites](docs/editor_dynamics.md).
- [x] Partager la conversion des 30 champs C et transmettre la politique complÃ¨te aux plugins (API plugins 1.2) ; capacitÃ©s/rÃ©visions de providers, compatibilitÃ© des anciens descripteurs et refus transactionnels vÃ©rifiÃ©s. Windows 143/143, minimal 83/83, Java et cinq unitÃ©s clang-tidy ; [contrat](docs/plugin_query_contract.md), [preuves](test/benchmarks/reports/plugin-query-20260917/README.md). Les ports de création C/Java sont livrés dans les lots suivants. Comparatif 20/21 : contrÃ´le de rÃ©fÃ©rence `multi-domain` indÃ©terminÃ©, conservÃ© sous REG-002.
- [x] CrÃ©er des providers C/Java retenus avec le mÃªme adaptateur que les plugins, les valeurs complÃ¨tes de requÃªte et les erreurs vÃ©rifiÃ©es de rÃ©vision (ABI 1.40, plugins 1.3). Windows 144/144, minimal 84/84, Java et 21/21 comparatifs ; [contrat et limites](docs/host_navigation_providers.md).
- [x] Invalider les caches des repÃ¨res sur dÃ©placement et publication locale ; propager une rÃ©vision indisponible dans les caches et les gardes de route. Les deux invalidations Ã©chouent contre `f442e073`, puis passent ; [preuves](test/benchmarks/reports/provider-host-20260917/README.md).
- [x] Exposer les planners intÃ©grÃ©s et hÃ´tes et leur registre gÃ©nÃ©rationnel en C/Java avec le mÃªme adaptateur de plugins, la mÃªme requÃªte/writer et un snapshot Volume empruntÃ©. Windows 145/145, minimal 85/85, Java sur les deux profils, huit unitÃ©s clang-tidy ; [contrat et limites](docs/host_navigation_planners.md).
- [x] Partager les services d'invocation des politiques spatiales et historiques Volume, ainsi que l'observation, entre plugins/providers/planners C/Java (ABI 1.42). DÃ©claration explicite, erreurs transactionnelles, provenance et vues empruntÃ©es testÃ©es ; Windows 146/146, minimal 86/86, Java sur les deux profils. [Contrat et limites](docs/query_services.md).
- [x] TransfÃ©rer un Path natif complet depuis les callbacks providers/planners C/Java sans perdre sa topologie, provenance, portails ou statistiques (ABI 1.43). Source fermÃ©e pendant le callback, gÃ©nÃ©rations pÃ©rimÃ©es et Ã©critures mÃ©langÃ©es testÃ©es ; Windows 147/147, minimal 87/87, Java sur les deux profils. [Contrat et limites](docs/host_path_results.md).
- [x] Exposer les poids pente/action C/Java (ABI 1.47), avec contrats directs, pipelines et asynchrones. [Preuves](test/benchmarks/reports/traversal-costs-20260917/README.md).
- [x] Exposer les observateurs (1.44), pipelines Volume (1.45) et flux scheduler/registre (1.46) C/Java. [Observation](docs/query_observers.md), [pipelines](docs/compiled_query_pipelines.md), [flux](docs/runtime_events.md). Le producteur streaming est exposé dans le lot ABI 1.49 ci-dessous.
- [x] Construire et capturer tous les champs de Path en C/Java (ABI 1.48), avec ownership, snapshots partagés et validation structurelle. [Contrat](docs/path_data.md), [preuves](test/benchmarks/reports/path-data-20260917/README.md).
- [x] Exposer les loaders Volume retenus, la résidence native, ses snapshots et ses événements en C/Java (1.49), avec reprise après erreur et refus de réentrance. [Preuves](test/benchmarks/reports/volume-streaming-20260917/README.md).
- [x] Exposer les archives binaires natives, limites, deltas, preparation et donnees completes des chunks/frontieres en C/Java (ABI 1.50). Codecs C++ partages, builders, reprise apres erreur et proprietaires retenus testes. [Preuves](test/benchmarks/reports/world-archives-20260917/README.md).
- [x] Exposer le routage grossier et le graphe de connectivite en C/Java (ABI 1.51), partager les portails avec Path et conserver generations/copies/refus sans charger les chunks. Tests dans les deux sens et apres edition. [Preuves](test/benchmarks/reports/coarse-routing-20260917/README.md).
- [x] Raccorder les modèles natifs au runner, à la popup, aux scènes, rapports, axes et chronologie, sans sérialiser de callbacks. Véhicule et 6-DoF aller/retour, registre et refus vérifiés ; contacts complets toujours KIN-001. [Preuves](test/benchmarks/reports/runner-dynamics-20260918/README.md).
- [x] Exposer le runtime Surface en C/Java avec loader retenu, budgets, transitions, reconstruction, projection et tuiles queryables ; partager invokers, géométrie et builders. Contrats C/FFM Windows validés, dont destruction/reconstruction et refus. [Contrat](docs/surface_streaming.md), [preuves](test/benchmarks/reports/surface-streaming-20260918/README.md).
- [x] Partager la vue Volume immuable entre plugins et C/Java via les providers retenus, avec scopes et générations vérifiés. [Preuves](test/benchmarks/reports/immutable-provider-20260918/README.md).
- [x] Exposer la résolution régionale C++/C/Java et le padding Volume avec builders communs, générations retenues, refus et compatibilité du préfixe historique. [Preuves](test/benchmarks/reports/regional-resolution-20260918/README.md).
- [x] Exposer les modificateurs C++/C/Java via les politiques communes, conserver snapshots, builders et filtre historique ; trois domaines, deux sens et pipeline retenu vérifiés. [Preuves](test/benchmarks/reports/modifiers-20260921/README.md).
- [x] Porter le propriétaire autonome d’occlusion, ses formes et son ledger partagé C/Java ; refus atomiques et captures retenues validés Windows/Linux. [Preuves](test/benchmarks/reports/occlusion-api-20260921/README.md).
- [x] Exposer les services directs des providers, leurs estimations et oracles retenus ; réutiliser l’oracle natif dans les connexions guidées Java. [Preuves](test/benchmarks/reports/provider-services-20260921/README.md).
- [x] Porter la réparation autonome mono-Volume, ses budgets, niveaux et diagnostics en C/Java ; corriger la libération des résultats lors des erreurs de callbacks. [Preuves](test/benchmarks/reports/replan-api-20260921/README.md).
- [x] Unifier le filtre/coût sémantique et exposer zones, captures, annotations, politiques et builders C++/C/Java ; préserver les requêtes historiques dans les deux sens. [Preuves](test/benchmarks/reports/semantic-api-20260921/README.md).
- [x] Exposer projection, navigabilité, lots et échantillonnage C++/C/Java avec sources retenues, quotas et scratch. [Preuves ABI 1.60](test/benchmarks/reports/spatial-api-20260921/README.md).
- [x] Exposer les raycasts exacts, parcours et cônes simples/multi-Volumes C++/C/Java avec builders et résultats possédés. Windows 165/165, Java Windows/Linux/minimal ; Linux ciblé 7/7. [Preuves ABI 1.61](test/benchmarks/reports/raycast-api-20260921/README.md).
- [x] Porter longueurs de routes complètes, lots, candidats accessibles et échantillons géométriques bornés, avec les mêmes politiques et builders C++/C/Java. [Preuves ABI 1.62](test/benchmarks/reports/reachability-api-20260921/README.md).
- [x] Porter la tactique, ses graphes et classements retenus, budgets et refus de génération, en C++/C/Java. [Preuves ABI 1.63](test/benchmarks/reports/tactical-api-20260921/README.md).
- [x] Porter le tracker autonome, projection bornée, changement de cible et décisions en C++/C/Java. [Preuves ABI 1.64](test/benchmarks/reports/tracker-api-20260921/README.md).
- [x] Porter le navigateur autonome, destinations, poursuite, événements et services retenus C++/C/Java. [Preuves ABI 1.65](test/benchmarks/reports/navigator-api-20260921/README.md).
- [x] Porter inspection et oracle des providers hôtes, avec callbacks et ownership C++/C/Java. [Preuves ABI 1.66](test/benchmarks/reports/host-services-20260921/README.md).
- [x] Revoir les consommateurs : persistance de QueryPathPolicy complet, refus des services de session, rapports effectifs et garde de parité. [Preuves](test/benchmarks/reports/consumer-policies-20260921/README.md).
- [x] Porter la façade autonome de post-traitement : évaluation, validation et transformation d’un chemin existant. [Preuves ABI 1.67](test/benchmarks/reports/postprocess-api-20260921/README.md).
- [ ] Confirmer la validation Linux globale après les anomalies WSL : dernier lot ciblé 5/5 et Java réussi ; le refus antérieur 137/140 reste sous REG-002. [Preuves](test/benchmarks/reports/postprocess-api-20260921/README.md).
- [x] Vérifier headers publics/privés, dépendances de liaison et sources : validateur CMake de propriété, includes et cycles, configurations négatives et kernels liés sans agrégat. [Bilan et preuves](docs/extensibility_audit.md#bilan-du-périmètre).
- [x] Consolider les contrats et codecs communs recensés : requêtes, callbacks, résultats, géométrie, registres et services retenus. Audits AST/PMD/jscpd conservés, sans revendiquer zéro duplication globale. [Bilan](docs/extensibility_audit.md#bilan-du-périmètre).
- [x] Croiser jscpd, PMD CPD et l'inventaire des corps sur 911 fichiers C/C++/Java, avec tests/support sÃ©parÃ©s, puis consolider union/padding de boÃ®tes, appartenance Ã  la grille et boucles SAT. Les seuils sont conservÃ©s ; 80 tests natifs, 21 contrats historiques, quatre images et 120 000 comparaisons SAT passent. [Audit et occurrences restantes](test/benchmarks/reports/duplication/README.md).
- [x] Partager `paintRectRegion` et le sweep Ground monotone/layer en conservant les filtres distincts : 54 cas sur les trois maillages Recast, 3 346 668 IDs de spans identiques avant/aprÃ¨s, quatre refus d'allocation sans fuite/publication. Suite Ã©largie : 83 tests natifs, 21 contrats historiques, quatre images ; CPD exact de production passe de 24 Ã  22 groupes. [Preuves](test/benchmarks/reports/ground-regions/README.md).
- [x] Partager les quatre validations positives camÃ©ra : 16 champs float/double, 112 rejets et 80 acceptations vÃ©rifiÃ©s avant/aprÃ¨s ; ordre des exceptions et amortissement non nÃ©gatif conservÃ©s. Les groupes de corps exacts Java de production passent de 4 Ã  2. [Preuves](test/benchmarks/reports/camera-validation/README.md).
- [x] Partager le comparateur des recherches classique, cinÃ©matique et hiÃ©rarchique : 1 440 permutations et 8 640 extractions vÃ©rifiÃ©es avant/aprÃ¨s, avec Ã©galitÃ©s, zÃ©ros signÃ©s et bornes flottantes. Les groupes de corps exacts C/C++ de production passent de 10 Ã  9. [Preuves](test/benchmarks/reports/search-order/README.md).
- [x] Partager neuf primitives vectorielles entre les kernels Ground builder/query : 30 008 cas, 1 770 472 composantes identiques bit Ã  bit, 54 partitions externes et 3 346 668 IDs conservÃ©s. Points dâ€™entrÃ©e, ordre des opÃ©rations et aliasing existant maintenus ; les corps exacts C/C++ de production passent de 9 Ã  4 groupes. Neuf diagnostics de compilation et 18 alertes du header query nouvellement exposÃ©es sont corrigÃ©s, avec contrats entiers vÃ©rifiÃ©s. [Preuves](test/benchmarks/reports/ground-vectors/README.md).
- [x] Traiter les quatre derniers groupes de corps exacts C/C++ de production dâ€™au moins 30 tokens : bornes et endian partagÃ©s, collecte des tuiles regroupÃ©e, surcharge const privÃ©e inutilisÃ©e supprimÃ©e. Quatre millions de vÃ©rifications de bornes, 327 680 motifs endian et contrats de tuiles/identitÃ©s passent avant/aprÃ¨s. [Preuves](test/benchmarks/reports/typed-helpers/README.md).
- [x] Partager la validitÃ© des composantes vectorielles Java et supprimer la surcharge privÃ©e de bornes entiÃ¨res remplacÃ©e par l'Ã©largissement exact vers long. Les deux repÃ¨res restent distincts ; 1 000 triplets, 30 rejets non finis et les bornes des 19 paramÃ¨tres entiers passent avant/aprÃ¨s. Aucun corps exact de production Java d'au moins 30 tokens ne reste dÃ©tectÃ©. [Preuves](test/benchmarks/reports/java-value-contracts/README.md).
- [x] Clore DUP-001 dans le pÃ©rimÃ¨tre auditÃ© : algorithmes confirmÃ©s consolidÃ©s, 965 candidats restants classÃ©s, 88 fichiers Ã  erreurs de parse couverts par libclang, contrÃ´le des dÃ©cisions et rapports pÃ©rimÃ©s ajoutÃ© Ã  la CI. 85 tests natifs, 21 benchmarks et 168 mÃ©triques historiques conservÃ©es ; SDK et intÃ©grations Java passent. [ClÃ´ture, preuves et limites](test/benchmarks/reports/duplication-closure/README.md). Le zÃ©ro global de duplication nâ€™est pas revendiquÃ©.
- [ ] Auditer les chemins de production qui reconstruiraient encore tout le monde ou un Engine par requÃªte ; garder le monolithique comme oracle de test.
- [ ] Finir l'audit des valeurs de politique : budgets, subdivisions, rÃ©parations, coutures, batches et tolÃ©rances configurables ; laisser locales les constantes mathÃ©matiques et de format.
- [ ] Remplacer le vocabulaire fermÃ© de `NavSemantic` par des identitÃ©s extensibles et des rÃ¨gles de composition dÃ©terministes, sans allocation par expansion (SEM-001).
- [ ] Migrer les consommateurs C++/C/Java et tester catÃ©gories personnalisÃ©es, combinaisons, restrictions, prioritÃ©s, coÃ»ts et limites de ressources.
- [ ] Lire et traiter le rÃ©sultat complet du linter sur le pÃ©rimÃ¨tre first-party, pas seulement les fichiers du dernier patch ; justifier toute suppression ciblÃ©e.
- [x] Corriger les huit alertes de headers LINT-001 en conservant les conversions publiques, puis inventorier le lint global Windows : 265 fichiers analysÃ©s, 212 propres, 53 en Ã©chec et 261 diagnostics uniques suivis dans LINT-002. RÃ©gressions exhaustives des masques/clÃ©s, 80 tests natifs, 21 contrats historiques, quatre images ; [rapport](test/benchmarks/reports/clang-tidy-23/README.md). Le traitement global reste ouvert.
- [x] Corriger les 28 diagnostics d'includes de LINT-002 avec les dÃ©pendances propriÃ©taires directes, sans modifier d'algorithme : nouveau balayage des 265 fichiers, 222 propres, 43 en Ã©chec et 233 diagnostics restants ; 80 tests natifs, 21 contrats historiques, quatre images validÃ©s. [Rapport](test/benchmarks/reports/clang-tidy-23/includes.md).
- [x] Traiter 44 diagnostics API C/plugins de LINT-002 sans changer les valeurs ABI : 31 flags/quatre tailles comparÃ©s en C17 et C++20, 117 exports C et quatre entrÃ©es de plugins conservÃ©s ; 80 tests natifs, 21 contrats historiques et 31 contrÃ´les hÃ´tes historiques passent. Balayage complet : 243/265 fichiers propres, 189 diagnostics restants ; [preuves et suppressions ciblÃ©es](test/benchmarks/reports/clang-tidy-23/api.md).
- [x] Traiter 95 diagnostics des tests C sans perdre d'assertion aprÃ¨s un Ã©chec : 94 expressions conservÃ©es, 16 sÃ©quences de rÃ©sultats et trois mutants fautifs dÃ©tectÃ©s par la suite ABI. Balayage complet : 249/265 fichiers propres, 94 diagnostics restants ; [preuves et non-rÃ©gression](test/benchmarks/reports/duplication/README.md).
- [x] Corriger les 61 alertes bitwise Ground/hiÃ©rarchie de LINT-002 sans suppression : indices locaux partagÃ©s, formats et masques conservÃ©s. 86 tests natifs passent sous Windows et GCC/WSL ; 21 benchmarks Windows, 168 mÃ©triques historiques et captures Recast identiques, contrats avant/aprÃ¨s sous UBSan. WSL Debug : 20/21 benchmarks, plafond streaming suivi dans PERF-001. Scan complet : 269 unitÃ©s, 251 propres, 33 diagnostics restants ; [preuves](test/benchmarks/reports/packed-masks/README.md).
- [x] Corriger les 12 alertes Morton et le mauvais dÃ©codage LUT 2D reproduit sous WSL ARM64, sans changer les tables : 2 525 824 cas par oracle indÃ©pendant, avant/aprÃ¨s Windows et UBSan WSL ; 87 tests Windows/WSL, 66 en core. Campagne complÃ¨te de confirmation et campagne core conformes : 21/17 benchmarks, 29 routes identiques et 20 scÃ©narios avoidance. Scan de 270 unitÃ©s, 21 diagnostics restants ; duplication inchangÃ©e. Le premier refus chronomÃ©trique Ã  binaires identiques reste archivÃ© dans REG-002. [Preuves et limites](test/benchmarks/reports/morton-lut/README.md).
- [ ] RÃ©concilier les sections historiques de `strat.md` et `debt.md` avec l'Ã©tat courant, corriger les liens obsolÃ¨tes et supprimer les instructions contradictoires.
- [ ] Documenter chaque stratÃ©gie dans le code propriÃ©taire : invariant, coÃ»t, borne, hypothÃ¨ses et condition de fallback.

Le nettoyage vise les implÃ©mentations redondantes ou remplacÃ©es, pas les notices
de licence requises, qui ne sont pas une dette d'architecture.

## 6. Budget mÃ©moire transversal et low-memory

L'admission existante couvre dÃ©jÃ  plusieurs registres, graphes, agents, requÃªtes
et snapshots. Il faut vÃ©rifier les trous restants, pas crÃ©er un second ledger.

- [ ] Cartographier allocations persistantes, scratch, copies et gÃ©nÃ©rations simultanÃ©es par pipeline ; distinguer payload admis et mÃ©moire totale du processus.
- [x] Admettre les records/buckets d'observations d'obstacles dans le ledger Engine existant ; refus atomique, retrait, rÃ©utilisation et destruction vÃ©rifiÃ©s en C++ et ABI C.
- [x] Admettre les tableaux et objets propriÃ©taires d'occlusions des observations, ainsi que les entrÃ©es temporaires de remplacement. Preuve : `engine_obstacle_publication_tests.cpp::ownerAdmissionSweep`, six combinaisons promotion/dÃ©placement/retrait Ã— volumes distincts/aliasÃ©s, refus atomique, relance et charge exacte ; `c_api_engine_memory_tests.c::obstacle_owner_admission` vÃ©rifie le refus de promotion avec sortie et temps d'observation prÃ©servÃ©s.
- [x] VÃ©rifier la destruction des propriÃ©taires admis sous allocation refusÃ©e, avec retrait diffÃ©rÃ© dans un volume qui survit Ã  l'Engine et snapshot ancien inchangÃ© : `admittedOwnerDeferredLifetime`.
- [x] Admettre les nÅ“uds/control blocks de retrait diffÃ©rÃ© et les nÅ“uds/buckets des ensembles de voxels, y compris leur prÃ©paration par rasterisation et leur durÃ©e de vie au-delÃ  de l'Engine. Preuves : `admittedOwnerDeferredLifetime` rouge avant correction, puis `voxelStorageAdmission` (budget nul, croissance refusÃ©e/relancÃ©e, clear/update, copie survivant au ledger).
- [ ] Admettre le scratch profond de publication/reconstruction Volume et le chevauchement de ses gÃ©nÃ©rations ; ne pas le confondre avec les ensembles de voxels des propriÃ©taires.
- [ ] Fermer l'admission des prÃ©parations/reconstructions Volume et Ground restantes, y compris le chevauchement ancien/nouveau et les propriÃ©taires diffÃ©rÃ©s.
- [ ] Auditer les caches de clearance, la sÃ©lection temporaire des volumes, le post-processing, les rÃ©sultats/batches et les copies sous mutation concurrente.
- [ ] Auditer les allocations imbriquÃ©es et les getters/retours publics encore hors couverture ; tenir compte des objets et control blocks, pas seulement des tableaux principaux.
- [ ] DÃ©finir et mesurer sÃ©parÃ©ment la mÃ©moire Java : captures, conversions, snapshots visuels, rapports et files de rÃ©sultats.
- [ ] Prouver l'Ã©viction sous pression, le maintien des entrÃ©es actives et la libÃ©ration aprÃ¨s fermeture des derniÃ¨res vues, y compris aprÃ¨s destruction de l'Engine.
- [ ] VÃ©rifier les refus de budget et leur rollback sur les chemins nouvellement couverts, sans repartir dans un audit illimitÃ© de tous les cas d'OOM au dÃ©triment du produit.
- [ ] Mesurer le pic rÃ©el sur streaming prolongÃ©, plusieurs agents, Ã©ditions rÃ©pÃ©tÃ©es et millions de triangles ; expliciter l'Ã©cart entre budget contractuel et RSS/working set.

Preuve avant correction : `build/obstacle-admission-before.log`. RÃ©gressions permanentes :
`engine_obstacle_publication_tests.cpp` et `c_api_engine_memory_tests.c`. Validation :
75/75 tests natifs hors corpus, suite Java ABI, Valgrind sans erreur ni fuite
(`build/obstacle-admission-valgrind.log`). Le budget reste distinct de la mÃ©moire totale du processus.
Le lot `obstacle-owners` passe Ã©galement les 75 tests hors corpus et Java ABI ;
Valgrind C++/C vÃ©rifie 274 486 / 123 987 allocations-libÃ©rations sans erreur ni fuite.
Preuves : `build/obstacle-owners-{native-final,java-abi,valgrind-final,c-valgrind}.log`.
Le lot `occlusion-voxels` valide 75/75 tests hors corpus et deux consommateurs
du SDK installÃ© (`build/occlusion-voxels-{native,consumer}.log`). La migration
du type C++ est documentÃ©e dans `docs/api_stability.md` ; ABI C/Java inchangÃ©e.
Suite Java ABI validÃ©e ; Valgrind : 344 885 allocations/libÃ©rations, aucune erreur
ni fuite (`build/occlusion-voxels-{java-abi,valgrind}.log`).

## 7. Algorithmes et performances mesurÃ©es

- [x] Rendre la publication des rapports de régression robuste aux lecteurs Windows transitoires : renommage atomique avec reprise bornée, refus permanents conservés ; 48 tests du framework. [Preuve](test/benchmarks/reports/report-publication-20260922/README.md). REG-002 reste ouvert pour l'horloge et l'isolation.

- [ ] VÃ©rifier l'Ã©tat rÃ©el du full build SVO Morton/radix prÃ©vu ; conserver les rÃ©parations incrÃ©mentales et comparer les rÃ©sultats sur le mÃªme corpus.
- [ ] VÃ©rifier binning spatial, buffers rÃ©utilisÃ©s, rejet par rÃ©vision/hash et travail limitÃ© aux tuiles sales, sans Ã©liminer de gÃ©omÃ©trie nÃ©cessaire.
- [ ] Auditer les prÃ©dicats topologiques sensibles aux epsilon ; introduire le repli adaptatif/exact lÃ  oÃ¹ une reproduction le justifie.
- [ ] VÃ©rifier la rÃ©paration incrÃ©mentale du chemin et la validitÃ© du suffixe retenu aprÃ¨s modification locale.
- [ ] Actualiser les benchmarks Ground, Surface, SVO/vol, multi-domain et avoidance ; chaque scÃ©nario vÃ©rifie aussi la validitÃ© et les fonctionnalitÃ©s du rÃ©sultat.
- [ ] Ajouter/maintenir scÃ¨nes de millions de triangles, longues distances, coutures, canopÃ©e, diagonales, goulets, LOD, Ã©ditions locales et foules.
- [ ] SÃ©parer capture â†’ normalisation â†’ rasterisation â†’ rÃ©gions â†’ contours â†’ polymesh â†’ detail mesh â†’ links â†’ query â†’ corridor â†’ MotionPlan â†’ publication.
- [ ] Mesurer p50/p95/p99, dÃ©bit, allocations, octets copiÃ©s, mÃ©moire persistante et pic scratch sur une machine/configuration identifiÃ©e, avec cold/warm/dirty sÃ©parÃ©s.
- [ ] VÃ©rifier zÃ©ro rebuild sur monde inchangÃ© et travail proportionnel Ã  la zone modifiÃ©e sur le chemin dirty.
- [ ] DÃ©montrer les cibles de `strat.md` sur les scÃ©narios dÃ©finis : dirty-tile < 20 ms p95, query locale < 2 ms p95, MotionPlan < 1 ms p95.
- [ ] Mesurer explicitement l'objectif 250 000 triangles / pipeline < 20 ms ; ne pas confondre cache hit, temps de requÃªte et premier build complet.
- [x] RÃ©soudre PERF-001, dÃ©passement historique `ground-streaming` sous WSL ARM64 Release : plafond inchangÃ© de 320 ms pour 32 recherches, huit paires alternÃ©es avec 8/8 mesures conformes (maximum 301,158 ms), mÃ©diane 353,536 â†’ 282,0985 ms (âˆ’20,2 %). 21/21 contrats Release passent, 29 variantes de routes identiques, Memcheck avant/aprÃ¨s sans erreur ni fuite ; [clÃ´ture et preuve visuelle](test/benchmarks/reports/perf-001/README.md).
- [x] Retirer la remise Ã  zÃ©ro des queues de buffers Ground et les estimations vers les Ã©tats fermÃ©s des recherches complÃ¨tes, sans changer les capacitÃ©s ni Ã©laguer les frontiers partiels. Preuve : 29 variantes avant/aprÃ¨s avec 2 199 278 octets de routes/corridors identiques, 80 rÃ©sultats fonctionnels `Passed` dont les trois corpus Recast, quatre images rÃ©gÃ©nÃ©rÃ©es, Memcheck Ground/multi-domain sans erreur. La validation de performance reste sur la case prÃ©cÃ©dente ; [rapport](test/benchmarks/reports/streaming-query/README.md).
- [ ] Publier octets/mÂ² Ground, octets/nÅ“ud SVO, octets/route et pic global ; inclure la durÃ©e de vie des snapshots retenus.
- [ ] Reprendre les flamegraphs sur les goulets mesurÃ©s, vÃ©rifier avant/aprÃ¨s Ã  fonctionnalitÃ©s Ã©gales et committer les gains avec `[TICKET-ID] perf(flamegraph): <amÃ©lioration> <gain mesurÃ©> et cause`, selon [convention.md](convention.md).
- [x] Valider le garde-fou automatique avant/aprÃ¨s Release : 86/86 tests sur chaque version, 21/21 contrats, 20 benchmarks en huit paires, 162 compteurs par paire et 29 routes identiques. Les deux dÃ©fauts compilÃ©s et le vÃ©ritable ancien binaire PERF-001 sont rejetÃ©s ; 11 tests du garde-fou passent sous Windows et WSL. CI raccordÃ©e, exÃ©cution hÃ©bergÃ©e restant Ã  constater. [Preuves et rejeu](test/benchmarks/reports/native-regression/README.md).
- [x] Modulariser et assembler le garde-fou : moteur indÃ©pendant de Ground, profils JSON hÃ©ritÃ©s/versionnÃ©s, 21 benchmarks natifs dont `link-publication`, 20 scÃ©narios des catalogues avoidance et 29 variantes streaming. Profil complet : 86/86 tests par version ; profil core sans Ground/avoidance : 65/65 et 17 benchmarks. Les 21 tests du framework passent sous Windows/WSL et les deux dÃ©fauts compilÃ©s sont rejetÃ©s. [Profils, mesures et preuves](test/benchmarks/reports/modular-regression/README.md).
- [x] Ajouter des contrÃ´les bornÃ©s de la rÃ©fÃ©rence et une calibration partagÃ©e avec le moteur : 21 benchmarks rÃ©els, 546 exÃ©cutions avec chauffe, tous conformes sous WSL ARM64 Release ; 31 tests du framework passent sous Windows/WSL. Les profils complet (87 tests par version, 21 benchmarks) et minimal (66 tests, 17 benchmarks) passent, ainsi que les 29 variantes streaming et les 20 scÃ©narios des catalogues ; deux dÃ©fauts compilÃ©s restent rejetÃ©s. Une mesure instable reste bloquante, aucun seuil n'est relevÃ©, les arrÃªts d'infrastructure restent archivÃ©s. [Protocole et preuves](test/benchmarks/reports/timing-controls/README.md).
- [x] Ã‰tendre les contrÃ´les partagÃ©s aux temps internes des catalogues : 20 scÃ©narios conformes sur 52 exÃ©cutions natives, 36 tests du framework Windows/WSL ; contrÃ´les instables et ralentissements toujours bloquants, aucun refus ni pic supprimÃ©. [Rapport et image](test/benchmarks/reports/catalog-controls-20260914/README.md). Ce point ne clÃ´t pas REG-002 ni la campagne globale.
- [x] Ajouter le diagnostic ciblÃ© d'un timer interne et les compteurs CPU Linux : 42 tests Windows/WSL, 26 exÃ©cutions du streaming inchangÃ© et 26 d'une sonde CPU dÃ©rivÃ©e ; dÃ©passements conservÃ©s. OpenSSL et une attente sans calcul montrent un Ã©cart d'environ 9 % entre temps Ã©coulÃ© WSL et Windows. [DonnÃ©es, sondes et image](test/benchmarks/reports/stream-diagnostic-20260914/README.md).
- [ ] Ã‰tablir une horloge de rÃ©fÃ©rence fiable pour cette machine avant d'attribuer les pics streaming Ã  l'ordonnancement, au CPU ou Ã  la virtualisation. Ne pas soustraire directement les temps CPU/Ã©coulÃ© observÃ©s ni appliquer un facteur de correction de 9 % ; la divergence ne prouve pas la cause des pics.
- [ ] Ajouter des seuils de rÃ©gression appropriÃ©s aux machines de rÃ©fÃ©rence ; un schÃ©ma de benchmark valide n'est pas une preuve de performance. REG-002 conserve un refus sur deux binaires identiques puis des contrÃ´les conformes, sans assouplissement : caractÃ©riser la stabilitÃ© des mesures, [preuve](test/benchmarks/reports/morton-lut/README.md).

- [x] Isoler les 21 benchmarks CTest des tests concurrents, vérifier le catalogue et conserver les seuils : Windows 173/173, garde rouge/vert et contrôle temporel borné. [Preuves](test/benchmarks/reports/benchmark-isolation-20260921/README.md).

## 8. Conditions de clÃ´ture de l'objectif

- [ ] Chaque report exploitable possÃ¨de un rejeu dÃ©terministe ; les dÃ©fauts corrigÃ©s ont une rÃ©gression minimisÃ©e et versionnÃ©e.
- [ ] La matrice de scÃ©narios couvre dÃ©terminisme, diagonales, descentes, escaliers, chunks, coutures, LOD, rÃ©visions, actions et destinations mobiles.
- [ ] Les tests vÃ©rifient qualitÃ© du chemin et exÃ©cution, pas seulement `SUCCESS` : sortie de corridor, boucles, demi-tours, actions, vitesse et progression.
- [ ] Rejouer les suites natives complÃ¨te/minimale, Windows/Linux, les contrÃ´les ABI/C/Java sur le commit final applicable.
- [x] DÃ©bloquer Engine avec libc++ sous Windows ARM64 et rejouer la suite complÃ¨te Release : wrapper atomique existant, conversions explicites, fixture deque portÃ©e sans retrait d'assertion. Preuve : 80/80 tests natifs dont trois corpus Recast, 21/21 contrats historiques inchangÃ©s, quatre images ; [rapport `windows-engine`](test/benchmarks/reports/windows-engine/README.md). La reprise Linux/WSL et le lint global restent ouverts.
- [ ] VÃ©rifier format, lint complet, documentation, frontiÃ¨res d'architecture et tests mÃ©moire/concurrence appropriÃ©s aux changements.
- [ ] RÃ©activer/valider les gates CI quand le quota le permet ; distinguer impossibilitÃ© d'exÃ©cuter la CI et Ã©chec rÃ©el du code.
- [ ] Supprimer les chemins remplacÃ©s, fermer les dettes prouvÃ©es rÃ©solues et conserver explicitement toute limite restante.
- [ ] Committer tous les lots validÃ©s et vÃ©rifier l'Ã©tat Git final ; ne pas inclure accidentellement logs, rapports volumineux ou outils gÃ©nÃ©rÃ©s.
- [ ] RÃ©aliser l'audit final exigence par exigence. Ne dÃ©clarer l'objectif terminÃ© que lorsque toutes ses obligations sont dÃ©montrÃ©es, sans revendication non mesurÃ©e de supÃ©rioritÃ© sur Mercuna/Nav3D.

## Outillage de lecture du code â€” 9 septembre 2026

- [x] PrÃ©parer un fork local modifiable de Codebase Memory dans `tools/`, avec version source et archive Ã©pinglÃ©es, lanceurs WSL/PowerShell et exclusions du graphe. Index rÃ©el et protocole MCP testÃ©s sur le dÃ©pÃ´t ; [installation, preuves et limites C++](tools/codebase-memory-mcp/README.md). Le branchement dans la configuration d'un client et la correction des relations heuristiques ne sont pas revendiquÃ©s.

## RÃ¨gle de suivi

- [x] Trier les outils par usages vÃ©rifiÃ©s, conserver les wrappers et tests dÃ©couverts, rendre les sept analyseurs optionnels tÃ©lÃ©chargeables Ã  la demande et corriger le chemin du simulateur de soak. [Inventaire du 11 septembre 2026](tools/README.md) ; six tests de sÃ©lection Linux/WSL passent sans rÃ©seau, y compris le verrou de versions en CRLF. La CI distante de soak reste Ã  exÃ©cuter.
- [x] ComplÃ©ter `AGENTS.md` avec les conventions de travail, validations, visualisations et entretien des outils ; retirer la copie de rÃ©fÃ©rence des mappings Git locaux de l'IDE pour Ã©viter l'historique affichÃ© en double.

Le tableau courant est [tickets.md](tickets.md). Les identifiants, types, statuts
et titres de commit suivent [convention.md](convention.md).

- [x] Centraliser les 10 tickets actifs de `debt.md` dans `tickets.md`, dÃ©finir les conventions de tickets/commits dans `convention.md` et les relier aux consignes du dÃ©pÃ´t ; retirer les tickets clos du suivi actif, avec historique dans Git et sans registre d'archives supplÃ©mentaire.

Pour fermer une case, ajouter la rÃ©fÃ©rence de preuve Ã  sa ligne. Si une tÃ¢che reste
ouverte parce que sa validation manque, Ã©crire la validation manquante plutÃ´t que
Â« presque fini Â». PrioritÃ© : dÃ©faut reproduit â†’ correctif â†’ rÃ©gression â†’ essai
produit ; ensuite optimisation mesurÃ©e. Ne pas convertir le nombre de cases ou de
commits en pourcentage artificiel d'avancement.

Pour chaque nouveau benchmark ou Ã©largissement de scÃ©nario, rejouer les anciens
tests et contrats de benchmark concernÃ©s, en conservant leurs vÃ©rifications de
validitÃ©. Comparer avant/aprÃ¨s sur la mÃªme machine et la mÃªme configuration ;
publier les gains seulement s'ils sont mesurÃ©s, sans masquer une rÃ©gression ni
assouplir une baseline pour faire passer le nouveau code.

### PrÃ©sentation des preuves visuelles â€” 8 septembre 2026

- [x] Expliquer chaque symbole dans les images, agrandir la vue 3D et conserver un facteur vertical fixe Ã—4 avec graduations en mÃ¨tres pour toutes les scÃ¨nes.
- [x] Afficher les temps natifs de construction/recherche et les mÃ©triques du rÃ©sultat correspondant ; rejouer les fixtures et le terrain Recast externe pour exporter des mesures rÃ©elles.

### Tests visuels supplÃ©mentaires â€” 9 septembre 2026

- [x] Exporter les Ã©tats rÃ©els des obstacles Engine et produire des planches avant/aprÃ¨s avec grille, navmesh, corridors retenus, boÃ®tes/marges, temps de calcul et rÃ©visions. Preuve : `ground-obstacle-visual`, 24 recherches directionnelles et quatre conservations de rÃ©vision ; [12 captures et trois planches relues](test/fixtures/engine-obstacles/evidence/README.md).

Pour les prochains lots gÃ©omÃ©triques, complÃ©ter les rÃ©gressions par des captures
visuelles lorsque le scÃ©nario s'y prÃªte, avec lÃ©gendes brÃ¨ves et mÃ©triques natives.
Validation : 76/76 tests natifs hors corpus, clang-tidy et rendu des archives gzip
verts (`build/obstacle-visual-{native,tidy-final}.log`).

### Automatisation des preuves visuelles â€” 9 septembre 2026

- [x] Raccorder assertions natives, capture et rendu des obstacles Ã  une commande CMake et Ã  CTest, avec dÃ©pendances Python optionnelles. Preuve : cible `beyond-the-stars.visual-evidence` exÃ©cutÃ©e sous WSL ARM64, 12 captures et trois PNG relus (`build/visual-automation-target.log`).
- [x] Configurer l'archivage CI des PNG/JSON uniquement pour un lot terminÃ©, prÃ©server l'environnement du calcul et empÃªcher la rÃ©utilisation d'anciennes images aprÃ¨s Ã©chec. Workflow `native.yml` raccordÃ© ; son exÃ©cution distante reste Ã  constater aprÃ¨s push. [Commande et protocole](test/fixtures/engine-obstacles/evidence/README.md).

ContrÃ´les d'Ã©chec : processus natif refusÃ©, dÃ©pendances de rendu absentes, route
incohÃ©rente sous Python optimisÃ© et configurations sans dÃ©pendances/Ground.
Les cinq contrÃ´les passent, sans sorties pÃ©rimÃ©es ni suppression de fichier tiers
(`build/visual-automation-failures.log`). Rendu gzip relancÃ© ; format de 503 fichiers,
scan de 790 sources de production et syntaxe YAML vÃ©rifiÃ©s.
Suite complÃ¨te : 80/80 tests natifs en 418,40 s, dont les trois essais du corpus
Recast externe et la gÃ©nÃ©ration CTest en 7,75 s (`build/visual-automation-native.log`).

## Ã‰diteur de bureau â€” EDIT-001 (14 septembre 2026)

- [x] Fournir une scÃ¨ne de port Ã©ditable du pont au sommet : 56 objets, trois agents, six arrivÃ©es aller/retour et captures natives. [ScÃ¨ne et preuves](test/benchmarks/reports/editor-port-20260915/README.md).

- [x] VÃ©rifier les lanceurs dans PowerShell 5.1/7 et Bash/WSLg : compilation, import/capture, chemins avec espaces et erreur de build absent. [9 contrÃ´les rÃ©els](test/benchmarks/reports/editor-launcher-hosts-20260915/README.md).

- [x] Lancer depuis `tools/editor` sans CMake global ni CLion : dÃ©couvrir les outils du dÃ©pÃ´t, rÃ©utiliser le build Ã©diteur de ce checkout et conserver les chemins de lâ€™appelant. [Lancements natifs et reproduction](test/benchmarks/reports/editor-launcher-20260915/README.md).

- [x] Rejouer sous Windows ARM64 les anciens Ã©checs boÃ®te/capsule, second agent de saut et mur : tests conservÃ©s, 135/135 aprÃ¨s correction du saut. [Ã‰checs initiaux](test/benchmarks/reports/minecraft-removal-20260915/README.md), [validation actuelle](test/benchmarks/reports/jump-range-20260916/README.md).
- [ ] Rejouer le correctif du saut et la campagne globale sous Linux aprÃ¨s rÃ©cupÃ©ration WSL ; l'arrÃªt global du 16 septembre reste bloquÃ©.

- [x] Refuser l'exÃ©cution des dÃ©parts dont les corps se chevauchent aprÃ¨s projection, y compris immobiles et paires d'agents ; recontrÃ´ler au reset. [RÃ©gression rouge/verte, Windows/Linux et corpus](test/benchmarks/reports/editor-start-20260914/README.md). Pas de placement libre automatique ni de garantie physique globale.

Preuves et commandes : [Navigation Studio](tools/editor/README.md),
[90 contrats fonctionnels et images natives](test/benchmarks/reports/editor-20260914/README.md).

- [x] Deux vues natives distinctes : navigation et Ã©dition du terrain, Ã©chelle isotrope.
- [x] GÃ©nÃ©rer, sculpter, ajouter des solides, annuler et sauvegarder le terrain.
- [x] Remplacer les demi-vues par deux onglets ; huit primitives paramÃ©triques, sÃ©lection 3D, poignÃ©es TRS, grille, duplication, suppression et annulation/rÃ©tablissement. [Contrats et captures Windows/Linux](test/benchmarks/reports/editor-objects-20260914/README.md).
- [x] Afficher et filtrer les vÃ©ritables rÃ©gions Recast ; prÃ©server les objets dans le schÃ©ma JSON 2 et relire le schÃ©ma 1.
- [x] Corriger le refus d'une traversÃ©e d'arÃªte rÃ©elle rÃ©vÃ©lÃ© par une boucle d'agent, sans epsilon ; conserver la rÃ©gression native rouge/verte et 168 mÃ©triques sur 21 benchmarks. [Preuves STREAM-001](test/benchmarks/reports/ground-shared-edge-20260914/README.md).
- [x] Importer OBJ Recast, scÃ©narios, scÃ¨nes et rapports JSON ; conserver la scÃ¨ne de rÃ©gression importÃ©e au format JSON.
- [x] Placer dÃ©part/arrivÃ©e, afficher chemins, navmesh, liens, tuiles, vertices et voxels.
- [x] Runner natif multi-acteurs, pas/reset et calques expliquÃ©s ; blocage ORCA explicite.
- [x] Mutualiser le lecteur OBJ et supprimer l'ancien helper remplacÃ© ; rÃ©utiliser le terrain du laboratoire.
- [ ] Raccorder streaming/chunks et hiÃ©rarchie dÃ©taillÃ©e, physique/actions et obstacles mobiles.
- [x] Placement d'agents dans la vue, menu contextuel, corps capsule/boÃ®te raccordÃ©s Ã  ORCA, programmes trajet/aller-retour/patrouille/boucle/cercle/immobile, pauses et cycles, sauvegarde. Six modes sur 6 000 pas chacun, rÃ©pÃ©tition sans fin, destination inaccessible et ancien croisement conservÃ©s ; [preuves et captures Windows/Linux](test/benchmarks/reports/editor-agents-20260914/README.md). L'interaction souris reste Ã  exercer manuellement ; les captures automatisÃ©es valident le rendu natif.
- [x] Regrouper l'Ã©dition en popups, placer les agents dans l'Ã©diteur terrain, glisser objets/agents et placer/replacer les points Ã  la souris ; peinture continue Ã©lever/creuser/aplanir/lisser et paramÃ¨tres de relief persistants. Retirer les anciens inspecteurs fixes et distinguer programme violet, route cyan et trace orange. [Contrats des gestes et captures des popups](test/benchmarks/reports/editor-agents-20260914/README.md).
- [ ] Reprendre les tÃ©lÃ©mÃ©tries et scÃ©narios physiques du laboratoire dans l'Ã©diteur ; retrait de Rerun traitÃ© sÃ©parÃ©ment Ã  la demande de l'utilisateur.
- [x] Retirer Rerun, son SDK et son lanceur ; conserver les douze scÃ©narios et les preuves JSON/NDJSON. Ajouter `tools/editor/run.ps1` et `run.sh` pour l'Ã©diteur existant. [16 tests et lancements Windows/Linux](test/benchmarks/reports/rerun-removal-20260914/README.md).
- [x] DÃ©marrer sur un terrain plat sans agent/objet ; rÃ©server les modifications d'agent Ã  l'Ã©diteur et y afficher sa pose de dÃ©part. Clic/glissement exercÃ©s par Ã©vÃ©nements ImGui, avec rÃ©gression rouge/verte conservÃ©e. [Preuves](test/benchmarks/reports/editor-interactions-20260914/README.md).
- [x] Raccorder Importer/Enregistrer aux dialogues du systÃ¨me et ajouter rotation Â±90Â° et pas d'angle rÃ©glable. Captures natives conservÃ©es ; validation manuelle des dialogues et macOS encore Ã  rÃ©aliser.
- [x] Remplir rÃ©gions/navmesh depuis les triangles dÃ©taillÃ©s natifs, reconstruire leur cache aprÃ¨s sculpture et annulation ; corridors translucides et dÃ©tail optionnel, trois vues lisibles, repÃ¨res de trajet. [RÃ©gressions et images](test/benchmarks/reports/editor-regions-20260914/README.md).
- [x] Rapports d'arrivÃ©e/Ã©chec, corps balayÃ©s avec Jolt sur terrain source et dÃ©placements relatifs, premier Ã©chec retenu et JSON autonome rÃ©importable. La physique dynamique reste explicitement non validÃ©e. [Preuves et limites](test/benchmarks/reports/editor-reports-20260914/README.md).
- [x] Chronologie infÃ©rieure : sÃ©lection temporelle, pas/replay, Ã©vÃ©nements, poses/routes/corridors historiques, retour au direct ; historique bornÃ© et reset sans modifier le dÃ©part Ã©ditable. [Preuves](test/benchmarks/reports/editor-reports-20260914/README.md).
- [x] Droits marche/saut/chute sÃ©parÃ©s, limites propres de pente/marche/portÃ©e, sauvegarde et maillages par configuration ; refuser la reprojection sous une rampe interdite. [Contrats initiaux](test/benchmarks/reports/editor-reports-20260914/README.md), complÃ©tÃ©s par l'exÃ©cution ci-dessous.
- [x] Popup compacte, hauteur/portÃ©e/vitesse de saut et droits sÃ©parÃ©s par agent ; exÃ©cution d'arcs et de rails d'escalade/Ã©chelle par le service natif, accÃ¨s d'objets transformÃ©s, audits de collision, traces/chronologie et rapports. [Contrats et images](test/benchmarks/reports/editor-actions-20260914/README.md).
- [ ] Raccorder rÃ©ponse aux contacts et support physique, reconnaissance des prises et dÃ©gagement des dÃ©parts de chute ; Ã©largir le filtre pour rechercher les alternatives autorisÃ©es et l'inspection des tÃ©lÃ©mÃ©tries physiques.
- [ ] ExÃ©cuter la matrice macOS et prÃ©parer des distributions autonomes pour chaque PC.
- [ ] Builds asynchrones, picking accÃ©lÃ©rÃ© et validation UX sur trÃ¨s grands imports.

## Configuration fluide â€” ARCH-002

- [x] Exposer les configurations d'agents, Ground/Surface/Volume et liens/physique par callbacks C++ et Java sans appel terminal ; valider avant publication et rÃ©utiliser les opÃ©rations existantes.
- [x] Rejouer les anciens contrats, le corpus externe dans les deux sens et sur gÃ©omÃ©trie modifiÃ©e ; documenter l'intÃ©gration physique et les durÃ©es de vie.

[Preuves ARCH-002 : contrats Windows/Linux, API Java, SDK minimal et audit](test/benchmarks/reports/setup-api-20260915/README.md).

- [x] Refuser les trajets partiels comme preuve d’accessibilité et borner l’échantillonnage géométrique sans blocage dû à la précision. Windows 167/167 ; [preuves](test/benchmarks/reports/reachability-fix-20260921/README.md). Le port ABI 1.62 est également livré dans ARCH-001.

- [x] Projection du tracker bornée avant conversion, quota de un sans division par zéro ; Windows 169/169 et benchmark historique inchangé. [Preuves ARCH-001](test/benchmarks/reports/tracker-projection-20260921/README.md).

<a id="planification-avancee"></a>
## Planification avancée — PLAN-001, demande du 21 septembre 2026

Le centrage près des bords relève de KIN-001. Il ne constitue pas un système de
carving géométrique. Les cases ci-dessous restent ouvertes jusqu'à livraison et
validation natives, C ABI, Java (configuration chaînée), éditeur/headless et rapports.

- [x] Ajouter les lots autonomes de chemins C++/C/Java : ordre des résultats, statuts individuels, annulation, quota de résultats, workers bornés et contrôle de génération. Ground concurrent corrigé ; 736 comparaisons Recast, Windows, Linux ciblé et Java complet/minimal. [Preuves et limites](test/benchmarks/reports/path-batches-20260922/README.md).
- [ ] Raccorder les lots aux requêtes groupées Engine et aux contrôles/rapports de l'éditeur ; mesurer le débit selon la taille des lots et le nombre de workers. Le quota actuel ne garantit pas la mémoire de pointe du backend.
- [ ] Achever la résidence du terrain sur tous les consommateurs : priorité, anticipation, corridors, coût de reconstruction et éviction sous budgets ; compléter les raccordements et mesures ci-dessous.
- [x] Livrer la politique publique Volume/Surface C++/C/Java : anticipation par vitesse, pins explicites, biais de conservation/coût et remplacements sous quotas, sans éviction des victimes lors d'un refus de chargement. Publication corrigée sous injections mémoire ; trois corpus externes après édition, Linux ciblé 10/10, Java complet/minimal ; [preuves et limites](test/benchmarks/reports/adaptive-residency-20260922/README.md).
- [ ] Raccorder les leases automatiques des corridors, le cache de build Ground et les contrôles/persistance éditeur à la résidence ; mesurer le débit et les allocations sous pression prolongée. Les coûts de reconstruction restent fournis par l'hôte.
- [x] Corriger l'admission Volume/Surface : priorité commune par distance des invokers demandeurs puis identifiant, quotas libérés après refus, hystérésis conservée ; 48 scénarios sur les deux domaines, Java, Linux ciblé et Windows 174/174. [Preuves et limites](test/benchmarks/reports/residency-admission-20260921/README.md). La politique adaptative est livrée dans le lot du 22 septembre ci-dessus ; ses raccordements restent ouverts.
- [ ] Ajouter un coût natif de congestion pour les routes globales, avec expiration des observations et prévention des oscillations ; conserver l'avoidance locale indépendante.
- [ ] Ajouter des réservations espace-temps avec libération, conflits de sommets/arêtes et invalidation sur mutation ; aucun passage réservé ne doit être présenté comme libre.
- [x] Livrer les services autonomes de congestion et réservations C++/C/Java, avec départ différé atomique et attente réservée. Tests de séparation continue, mutations, parité des coûts sur corpus Recast édité/inversé et preuve visuelle : [lot du 22 septembre](test/benchmarks/reports/coordination-20260922/README.md).
- [x] Raccorder une source de congestion retenue aux requêtes Engine C++/C/Java : captures sync/async/replan, composition des coûts, expiration sans politique vide, ownership et détachement ; [preuves](test/benchmarks/reports/engine-congestion-20260923/README.md).
- [ ] Raccorder les observations et horaires aux agents Engine et au runner Studio, avec contrôles, persistance, rapports et vues ; suivre la parité de ces nouveaux consommateurs sous ARCH-001. Traiter les refus du budget high-level sous congestion et les oscillations de choix de route. La parité avec la politique hôte ne garantit pas l'arrivée.
- [x] Mutualiser les états high-level de même provider et position exacte, avec conservation du lien gagnant et index compact ; régression avant/après, 163 tests candidat et 21 comparatifs. Les 16 refus Recast sous congestion restent ouverts. [Preuves](test/benchmarks/reports/coincident-states-20260922/README.md).
- [x] Livrer le service autonome LPA* inverse et ses flow fields C++/C/Java sur le graphe commun : état retenu, quotas, réparation reprenable et refus des générations périmées ; 5 760 comparaisons synthétiques et graphes Recast édités dans les deux sens. [Preuves et limites](test/benchmarks/reports/incremental-20260922/README.md).
- [ ] Raccorder LPA* aux graphes des domaines et aux consommateurs Engine/Studio ; comparer les charges et ajouter D* Lite avec racine mobile si justifié. La capture actuelle parcourt O(V + E) après mutation.
- [ ] Raccorder les flow fields aux objectifs partagés des agents Engine/Studio, aux contrôles/persistance/rapports/vues et au cheminement fin ; profiler les charges multi-agents. Les coûts/directions du service autonome sont validés contre la recherche complète.
- [x] Livrer l’affectation autonome des formations C++/C/Java : six motifs, coûts de route fournis, rayons individuels, resserrement et restauration des cibles, quotas et annulation. 210 comparaisons exhaustives, 255 dispositions et corpus Recast édité/inversé ; [preuves](test/benchmarks/reports/formation-20260922/README.md).
- [ ] Raccorder les formations à la navigation fine, avoidance et réservations pour exécuter dispersion/rassemblement ; mesurer la largeur sur le terrain et compléter les consommateurs Engine/Studio. Le placement autonome ne certifie pas les déplacements.
- [ ] Ajouter MAPF / CBS sous limites explicites de temps, mémoire et agents ; ne jamais annoncer une solution sans vérifier ses conflits espace-temps.
- [x] Livrer le CBS autonome C++/C/Java sur graphe commun : corps/vitesses par agent, attentes, détection continue, horaires et portails identifiés, quotas et annulation. 63 comparaisons en espace joint, 25 solutions Recast vérifiées et 15 refus conservés ; [preuves](test/benchmarks/reports/mapf-20260922/README.md).
- [ ] Raccorder CBS aux chemins physiques et capacités de chaque agent, à Engine/Studio et aux réservations exécutées ; compléter l'admission mémoire globale et les mesures de charge. La déduplication des contraintes résout cinq anciens refus sans augmenter les plafonds ; huit refus CBS sur plafond restent à analyser, et les deux `noPath` concernent l’horizon configuré. [Preuves](test/benchmarks/reports/cbs-dedup-20260922/README.md).
- [ ] Définir puis livrer la découpe géométrique dynamique des arêtes/polygones : topologie, rayons, générations et réversibilité ; distinguer carving, raccourcis et marge de confort.
- [ ] Ajouter un backend GPU de construction/recherche après profilage des transferts et des workloads pertinents ; contrat CPU de référence, détection de capacité et résultat non supporté explicite sur les hôtes sans backend.

Priorité demandée le 22 septembre : congestion/réservations, incrémental/flow fields,
formations/MAPF, puis GPU après profilage ; reprendre ensuite les autres points
de ce document, dont le carving et les consommateurs de la résidence. Une API ou un enum sans
implémentation vérifiée ne satisfait aucune de ces cases.

## Observation SDK sans locomotion — ARCH-001

- [x] Livrer `noLocomotion()` par agent en C++/C/Java, sans commandes ni exécuteurs,
  avec suivi des positions hôtes, boucles/destinations, annulation et recalcul sur
  déviation ou modification du terrain. Recast édité/inversé, Java et contrôles
  natifs ; [preuves et périmètre des mesures](test/benchmarks/reports/observation-20260923/README.md).
- [ ] Si ce mode est exposé dans Studio, raccorder contrôle, persistance, rapport
  et headless au même contrat ; aucune case GUI n’est livrée par le lot SDK.
