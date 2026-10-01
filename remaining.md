# Travail restant â€” BeyondTheStars

PLAN-001, 1er octobre â€” capture fine : le refus Ã  96Â³ sous 512 Mio est corrigÃ©
sans relever le budget. Les arÃªtes sont Ã©valuÃ©es une fois puis stockÃ©es exactement ;
884 736 cellules / 5 253 120 arÃªtes passent, avant/aprÃ¨s Ã©dition. Les connectivitÃ©s
6/18/26 conservent filtres, coÃ»ts et quotas. Contrats incrÃ©mentaux et Java, corpus
Recast et six comparaisons temporelles historiques passent.
[Preuves](test/benchmarks/reports/fine-volume-storage-20261001/README.md).
Suite : formations/CBS Ã  plus grande Ã©chelle, puis validation GPU. Les neuf
Ã©checs locaux de foule restent diffÃ©rÃ©s et conservÃ©s.

PrioritÃ© du 1er octobre : terminer les quatre intÃ©grations successivement ;
la rÃ©solution locale des neuf Ã©checs de foule est diffÃ©rÃ©e Ã  la demande utilisateur.
RÃ©servations : rÃ©conciliation rÃ©pÃ©tÃ©e Ã  64/128 agents (320 arrivÃ©es), arbitrage
Ã  2/64 agents aller-retour (132 arrivÃ©es), 60 demandes sous pression alternÃ©e
retenues pendant le cooldown. Horaires pÃ©rimÃ©s refusÃ©s sans remplacement,
corps balayÃ©s vÃ©rifiÃ©s indÃ©pendamment ; 32 contrats et Java, six tests Studio,
clang-tidy passent. [Preuves](test/benchmarks/reports/reserved-load-20261001/README.md).
Suite : volumes fins Ã©tendus/incrÃ©mental, formations/CBS puis validation GPU.
Les combinaisons de modÃ¨les/actions encore non couvertes restent explicites.

PLAN-001, 1er octobre : **18/27 foules** passent dÃ©sormais (15/27 avant).
Lâ€™ellipse atteint 128/128 dans les trois ordres ; les cinq autres scÃ¨nes dÃ©jÃ 
rÃ©ussies restent vertes. Les dÃ©tours locaux sont bornÃ©s, soumis au freinage complet,
aux corps balayÃ©s et au terrain ; tous les agents proposent dâ€™abord leur mouvement
normal avant les alternatives, pour Ã©viter leur privation de budget. Aucun seuil
ni dÃ©lai augmentÃ©. Le catalogue Studio reste Ã  **24/24** ; contrats natifs/Java,
replays synchrones/asynchrones et clang-tidy passent.
Restent **trois dispositions bloquÃ©es** dans les trois ordres : passage (23â€“25/64),
contournement du vide (0/64) et flux opposÃ©s (0/64). Cette campagne locale
reste diffÃ©rÃ©e ; conserver les 27 cas pour la reprise. Aucun lot clos.
[Preuves, contrÃ´les nÃ©gatifs et images](test/benchmarks/reports/crowd-maneuvers-20261001/README.md).
[Comparaison aux publications](docs/crowd_navigation_research.md) : sÃ©parer sÃ©curitÃ©
locale et progression collective ; conserver une manÅ“uvre et une prioritÃ©, avec
positions de dÃ©gagement atteignables et rÃ©servations rÃ©ellement exÃ©cutÃ©es.
Les cas 18/27 isolent lâ€™Ã©vitement ; trafic et rÃ©servations y sont dÃ©sactivÃ©s.

Le suivi conserve maintenant son Ã©tat aprÃ¨s une commande refusÃ©e et essaie un
freinage certifiÃ© sans dÃ©clarer dâ€™arrivÃ©e. Les 18 variantes ciblÃ©es passent ; le
vide reste ensuite bloquÃ© collectivement. Matrice toujours **18/27**, catalogue
**24/24**, deux ports et scÃ¨ne mixte rÃ©ussis. Douze essais ORCA/trafic/rÃ©servations
prioritaires nâ€™ont pas rÃ©solu les trois dispositions. Suite : dÃ©pendances prÃ©dites,
prioritÃ©s et dÃ©gagements atteignables persistants, avec les mÃªmes certificats.
[Preuves de rÃ©cupÃ©ration et comparaison](test/benchmarks/reports/crowd-tracking-recovery-20261001/README.md).
[Contre-test de commandes couplÃ©es](test/benchmarks/reports/crowd-coupled-proposals-20261001/README.md) :
la sÃ©lection gloutonne restreint 18/36 demandes pourtant certifiables ensemble.
Lâ€™essai dâ€™admission simultanÃ©e est rejetÃ© : passage 23 â†’ 20 arrivÃ©es, aucun des
neuf Ã©checs rÃ©solu. Sources livrÃ©es restaurÃ©es, catalogue 24/24 revÃ©rifiÃ©.


**PrioritÃ© : PLAN-001, un lot Ã  la fois, sur main et sans sous-agents.**

La rÃ©fÃ©rence diagnostique du 1er octobre conserve **15/27** et les quatre
Ã©checs initiaux, dont lâ€™ellipse dÃ©sormais corrigÃ©e. Les relevÃ©s avant/aprÃ¨s
restent consultables ; aucun Ã©chec de rÃ©fÃ©rence effacÃ©.
[RÃ©fÃ©rence](test/benchmarks/reports/crowd-matrix-20261001/README.md).

1er octobre : le blocage **118/128 est corrigÃ©** en arrÃªt collectif. Les quatre
permutations conservÃ©es atteignent 128/128 en **4,45 Ã  4,62 s**, contre 15,07 s
pour l'ancien ordre initial. Les premiers arrivants encore mobiles proposent un
dÃ©gagement Ã  l'intÃ©rieur de leur rÃ©gion commune, sans dÃ©placer les corps dÃ©jÃ 
immobiles, franchir un prÃ©fixe de boucle ni remplacer un freinage explicite.
Chaque pas reste certifiÃ© ; tous les balayages, vitesses, accÃ©lÃ©rations et jerks
sont vÃ©rifiÃ©s. Le dÃ©lai de blocage et les budgets sont inchangÃ©s.
[Preuves et portÃ©e](test/benchmarks/reports/crowd-arrival-20261001/README.md).

**Les quatre lots restent ouverts.** Prochaine action du premier lot : Ã©tendre
les combinaisons actions/modÃ¨les et les observations rÃ©centes aux foules et
aux passages contraints. Les quatre permutations ne prouvent pas la rÃ©solution
de toute destination occupÃ©e. Puis :
1. Congestion/rÃ©servations : observations rÃ©centes, grandes foules et combinaisons
   actions/modÃ¨les non encore couvertes.
2. LPA*/D* Lite/flow fields : progression des foules, destinations occupÃ©es,
   grands volumes fins et mesures.
3. Formations/CBS : groupes plus grands, capacitÃ©s mixtes et rÃ©organisation.
4. GPU : Vulkan de champs en lots livrÃ© ; gain non dÃ©montrÃ© sur Adreno ARM64,
   autres plateformes/charges Ã  valider. Build et rÃ©paration incrÃ©mentale restent CPU.
ARCH-001 reste ouvert ; les contrats et stratÃ©gies sÃ©parÃ©s sâ€™appliquent Ã  chaque lot.

ARCH-001, 1er octobre : politiques LPA* inverse, D* Lite et Bellmanâ€“Ford en
lots sÃ©parÃ©es derriÃ¨re `SearchPolicy` et un catalogue typÃ© ; rÃ©paration,
quotas et publication restent partagÃ©s. RÃ¨gle permanente dans AGENTS/CODE_REVIEW.
21 contrats, corpus externes, Java et cinq unitÃ©s clang-tidy passent.
[Preuves](test/benchmarks/reports/incremental-strategies-20261001/README.md).
L'audit transversal reste ouvert ; aucun lot PLAN-001 clos par cette extraction.

Studio : certification/publication du mouvement dâ€™acteur isolÃ©es du Runner,
avec contrats natifs et module sans scÃ¨ne/Jolt. Cinq contrÃ´les ciblÃ©s, six replays
et 144 rapports Ã©quivalents hors temps passent ; autres responsabilitÃ©s ouvertes.
[Preuves](test/benchmarks/reports/studio-motion-publication-20260930/README.md).
Le Runner dÃ©pend aussi du port `IAvoidanceRuntime` : ORCA reste dans son adaptateur,
960 pas natifs Ã©quivalents, 144 rapports conformes et onze unitÃ©s tidy validÃ©s.
[Preuves](test/benchmarks/reports/studio-avoidance-runtime-20260930/README.md).

ExÃ©cution Engine : Ã©tapes dâ€™action, suivi et dÃ©parts sÃ©parÃ©s autour dâ€™un contexte
empruntÃ© commun ; complexitÃ© de `updateImpl` 113 â†’ 13. Les autres responsabilitÃ©s
de session et de Studio restent en revue. [Preuves](test/benchmarks/reports/session-movement-phases-20260930/README.md).

Studio : vues et contrats dâ€™acteurs sÃ©parÃ©s des orchestrateurs ; timeline liÃ©e
sans Runner/Jolt, gardes transitifs et 14 contrÃ´les passent.
[Preuves](test/benchmarks/reports/studio-actors-20260930/README.md).

ScÃ¨ne : Ã©dition et codecs compilÃ©s sans simulation/Jolt ; chargeur et huit Ã©tapes
de dÃ©codage sÃ©parÃ©s, avec contrÃ´le de complexitÃ©. Les autres responsabilitÃ©s Studio
restent ouvertes ; [preuves](test/benchmarks/reports/studio-scene-codec-20260930/README.md).
Les corps et objets partagent maintenant une gÃ©omÃ©trie compilÃ©e indÃ©pendamment,
avec contrats autonomes ; [preuves](test/benchmarks/reports/studio-geometry-20260930/README.md).
Les trois pinceaux sont aussi sÃ©parÃ©s en stratÃ©gies avec dÃ©formation partagÃ©e ;
[preuves](test/benchmarks/reports/studio-brush-strategies-20260930/README.md).
Document/Ã©dition/historique et programmes dâ€™acteurs ont leurs souspackages ;
tous les consommateurs Studio compilent. [Preuves](test/benchmarks/reports/studio-packages-20260930/README.md).

PrioritÃ© du **30 septembre** : terminer la [refonte transversale ARCH-001](docs/architecture_refactor.md)
seul et par tranches validÃ©es, avant de reprendre les quatre lots PLAN-001 un par
un. Les codecs mÃ©tier Java sont sÃ©parÃ©s du framework mÃ©moire et les adaptateurs
`internal` ont leurs propriÃ©taires contrÃ´lÃ©s. Les appels FFM sont sÃ©parÃ©s en
46 familles avec contexte commun. Le kernel technique mÃ©moire/dispatch/concurrence/
registres/identitÃ©s/ordonnancement est isolÃ© et testÃ© sans Engine ; restent le
contrÃ´le d'exÃ©cution mÃ©tier, les fonctionnalitÃ©s, Engine et Studio selon leurs
dÃ©pendances. Les limites fonctionnelles ci-dessous restent ouvertes.
Le mÃ©canisme coopÃ©ratif dâ€™annulation/Ã©chÃ©ance appartient dÃ©sormais au kernel ;
[preuves](test/benchmarks/reports/kernel-execution-20260930/README.md).

Reprise **29 septembre** : [tickets.md](tickets.md) dÃ©crit les checkpoints du lot
courant et [la revue d'architecture](docs/architecture_review_findings.md) les
extractions et corrections transversales. Les patrouilles, vols et foules passent
maintenant les replays ciblÃ©s. Les dÃ©formations Ã©troites Ã  8/16 membres sont
intÃ©grÃ©es. L'ABI 1.120 expose les pas physiques diffÃ©rÃ©s en C++/C/Java et Studio
suspend maintenant sa frame pendant les prÃ©visions froides. Restent le coÃ»t
de ces prÃ©visions et la couverture des grandes foules
avant clÃ´ture PLAN-001.
Les huit grands catalogues CBS et le checkpoint final 51/51 passent ;
[portÃ©es et refus conservÃ©s](test/benchmarks/reports/integrated-planning-20260929/README.md).

Ã‰tat au **29 septembre 2026**. Lâ€™unification recensÃ©e est livrÃ©e ; le lot lissage
et ses validations sont dÃ©taillÃ©s dans les [preuves](test/benchmarks/reports/smoothing-algorithms-20260922/README.md).
Ce fichier ne conserve que les actions ouvertes ; les critÃ¨res rÃ©currents de
validation ne constituent pas des fonctionnalitÃ©s absentes. Les **11 tickets actifs**
sont suivis dans `tickets.md`.

Une case non cochÃ©e signifie non terminÃ© ou non dÃ©montrÃ©, pas nÃ©cessairement
absent du code. Cocher uniquement avec une preuve correspondant au pÃ©rimÃ¨tre.
[tickets.md](tickets.md) rÃ©sume les tickets, [debt.md](debt.md) leurs dÃ©fauts et
[strat.md](strat.md) les choix techniques. Le SDK Java reste maintenu indÃ©pendamment.

## Point de dÃ©part acquis â€” ne pas refaire

Les cinq racines de packages, MotionPlan, l'ABI C/Java, les snapshots, le streaming,
les LOD, le scheduler, les actions et plusieurs admissions mÃ©moire existent dÃ©jÃ .
Cela ne clÃ´t pas leur intÃ©gration ni leur validation complÃ¨te. Le lot de reprise
temporelle passe 203/203 contrats Windows, 131/131 minimal et Java. PrÃ©vision,
exÃ©cution, recalage, freinage et dÃ©parts diffÃ©rÃ©s cinÃ©matiques sont raccordÃ©s Ã 
Engine/Studio ; replan gÃ©omÃ©trique atomique Engine livrÃ© en ABI 1.84 et reprise Studio depuis les observations.
ModÃ¨les et actions rÃ©servÃ©s Engine/Studio sont raccordÃ©s ; leurs limites actuelles
figurent dans PLAN-001 et [le lot physique](test/benchmarks/reports/physical-actions-20260929/README.md).
Les refus temporels antÃ©rieurs restent sous REG-002 ; ce lot ne les efface pas.
[PÃ©rimÃ¨tre et preuves](test/benchmarks/reports/temporal-recovery-20260924/README.md).

## 1. PrioritÃ© immÃ©diate â€” rÃ©soudre les dÃ©fauts reproduits

### Algorithmes de lissage et approche des actions â€” KIN-001, 22 septembre 2026

- [ ] Assurer la continuitÃ© dynamique entre dÃ©placement, lancement et rÃ©ception d'une action : le runner rÃ©initialise encore la vitesse Ã  la rÃ©ception ; les contacts et la conservation de l'Ã©lan restent Ã  traiter. Ã‰tendre les mesures de fluiditÃ© aux routes Recast encore incomplÃ¨tes.

### Divergence streaming / monolithique

- [ ] DÃ©terminer si l'Ã©chec vient du stade coarse, des coutures/portails, de la sÃ©lection du corridor ou d'une diffÃ©rence d'intÃ©gration.
- [ ] Corriger le dÃ©faut Ã©tabli et transformer le cas en rÃ©gression ; ne pas remplacer silencieusement le streaming par un build monolithique en production.
- [ ] Comparer existence, validitÃ©, actions et longueur du trajet streamÃ©/monolithique aprÃ¨s raffinement, puis aprÃ¨s Ã©dition locale.
- [ ] Ã‰tablir le support des points de jonction hors des plages de corridor adjacentes et distinguer arrondis et projections. Lâ€™audit strict passe de 1 330/280 973 Ã  2 110/281 877 points refusÃ©s aprÃ¨s conservation des endpoints distincts ; les deux captures sont conservÃ©es, sans tolÃ©rance Ã©largie.
- [ ] Fermer les autres configurations de coutures avec actions et les routes supplÃ©mentaires/diffÃ©rences d'actions du corpus. Les contrÃ´les d'identitÃ© et de support ne prouvent pas la validitÃ© corporelle de toute la route ni l'exÃ©cution physique ; voir STREAM-001 dans `debt.md`.

La campagne sur rÃ©fÃ©rence avec projection corrigÃ©e a passÃ© le 14 septembre
([preuves](test/benchmarks/reports/junction-endpoints-20260914/README.md)). Les
refus de support strict et les campagnes temporelles ultÃ©rieures restent ouverts ;
ce rÃ©sultat historique ne les remplace pas.

## 2. MotionPlan, suivi naturel et exÃ©cution rÃ©elle

### Lot utilisateur du 15 septembre â€” port, fluiditÃ© et atelier

- [ ] RÃ©duire les deux constructions de maillage dÃ©taillÃ© du port, mesurer les trÃ¨s gros imports et permettre l'annulation ; la copie de gÃ©omÃ©trie reste synchrone.
- [ ] Proposer dans l'Ã©diteur les transitions automatiques entre marche et vol avec dÃ©collage/atterrissage ; le programme choisit actuellement un domaine autorisÃ©.
- [ ] Terminer la preuve globale de code inutilisÃ© avec toutes les configurations : CLion absent, Cppcheck conserve des limites de parsing et des candidats d'API/dÃ©pendances. Le helper de tests sans appel et l'ancien mode global sont supprimÃ©s ; ce nettoyage ne certifie pas zÃ©ro code mort.
- [ ] Ã‰tendre les mesures de fluiditÃ© au-delÃ  du catalogue : actions, contraintes dynamiques d'avoidance et simulation physique complÃ¨te. Les budgets de durÃ©e et les contrÃ´les de contact ne constituent pas une preuve universelle de trajectoire optimale.
- [ ] Fermer la non-rÃ©gression historique de ce lot : 89 contrats fonctionnels par version passent, mais streaming dÃ©passe 320 ms et les routes strictes changent aprÃ¨s rÃ©paration des arrondis. Conserver le refus et examiner les captures/mesures, sans modifier les seuils.

- [ ] Auditer la certification Ground sur tout le corridor sÃ©lectionnÃ©, y compris les unions de snapshots, les coutures, les Ã©tages et les dÃ©gagements supplÃ©mentaires.
- [ ] VÃ©rifier la continuitÃ© de tangente des spans ordinaires ; mesurer les ruptures, courbures et Ã -coups au lieu de juger uniquement le statut de succÃ¨s.
- [ ] VÃ©rifier que le curseur ne saute aucune action, ne reboucle pas sur un segment proche et progresse correctement sur les chemins qui se croisent.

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
- [ ] VÃ©rifier les enveloppes de vitesse, accÃ©lÃ©ration, freinage et jerk avec les limites rÃ©elles de l'agent, sans arrÃªt superflu Ã  chaque waypoint.
- [ ] Corriger les 20 refus au premier mouvement et exÃ©cuter les 35 routes avec transitions du corpus rÃ©servÃ© ; le suivi continu arrive dÃ©sormais sur 41/96 cas, sans refus en cours de route ([preuve](test/benchmarks/reports/motion-prediction-20260924/README.md)), puis fermer les lacunes d'atterrissage de KIN-001 : support physique, gabarits non sphÃ©riques, observation fraÃ®che et mutations du monde aprÃ¨s publication.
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

- [ ] ComplÃ©ter l'inventaire sÃ©mantique des fonctions publiques C++ â†’ C â†’ Java Ã  partir de la [matrice existante](docs/extensibility_audit.md) : configuration, rÃ©gions, agents, requÃªtes, MotionPlan, actions, corridors, diagnostics et budgets. Les 551 entrÃ©es et 51 configurations du garde dÃ©claratif ne prouvent pas toute la couverture comportementale.
- [ ] Fermer les Ã©carts rÃ©els de cette matrice et leurs tests de layout, ownership, fermeture, exceptions, annulation et durÃ©e de vie des snapshots.
- [ ] DÃ©cider explicitement de l'exposition du gÃ©nÃ©rateur balistique avec son oracle complet ; ne pas exposer un helper partiellement sÃ»r comme une garantie d'exÃ©cution.
- [ ] VÃ©rifier que les bindings transportent les contrats sans refaire recherche, fitting, progression, dÃ©viation ou replanification gÃ©nÃ©rique.

Auditer les capacitÃ©s dÃ©jÃ  engagÃ©es de bout en bout, puis corriger uniquement les manques Ã©tablis :

  - [ ] RequÃªtes Engine asynchrones, annulation et rÃ©sultat pÃ©rimÃ©.
  - [ ] VÃ©rifier la rÃ©paration incrÃ©mentale et le recalcul automatique aprÃ¨s Ã©dition locale, avec validitÃ© et rÃ©utilisation du prÃ©fixe/suffixe retenu ; comparer au recalcul complet.
  - [ ] Ordonnancement build/query unifiÃ©, prioritÃ©s autour des agents et absence de famine.
  - [ ] LOD superposÃ©s : choix selon l'agent, changement de LOD et validitÃ© des caches.
  - [ ] Streaming hiÃ©rarchique longue distance et continuitÃ© lors du chargement/dÃ©chargement.
  - [ ] Obstacles temporairement immobiles : insertion, dÃ©placement, retrait et reconstruction Ground cohÃ©rente.
  - [ ] Multi-waypoints jusqu'Ã  C/Java, remplacement et annulation sans rÃ©surrection de destinations.

Validation du lot `ground-obstacle-sync` : 75/75 tests natifs hors corpus, 31
contrÃ´les hÃ´tes historiques, Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-sync-{native,java-abi,valgrind,tidy-final}.log`).

Validation du lot `ground-obstacle-registration` : 75/75 tests natifs hors corpus,
Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-registration-{native,java-abi,valgrind,tidy-final}.log`).

Validation du lot `ground-obstacle-padding` : 75/75 tests natifs hors corpus,
Java ABI, Valgrind sans erreur ni fuite et clang-tidy
verts (`build/ground-obstacle-padding-{native,java-abi,valgrind,tidy}.log`).

## 5. Architecture, configuration et suppression de dette

- [ ] Appliquer le [mandat permanent de revue](CODE_REVIEW.md) (ARCH-001) : corriger l'architecture des lots actifs, cartographier les contrats/dÃ©pendances du projet entier, migrer par tranches validÃ©es et automatiser les gardes. Document rÃ©digÃ© le 29 septembre ; conformitÃ© globale non dÃ©montrÃ©e.
- [ ] Terminer les frontiÃ¨res Studio restantes (autres responsabilitÃ©s de session et consommateurs de commandes), puis vÃ©rifier chaque famille de fonctionnalitÃ©s. Composition de reconstruction, admission des agents, commandes de sÃ©lection/Ã©dition dÃ©couplÃ©es dâ€™Application, contrÃ´leurs de viewport, backend graphique propriÃ©taire, camÃ©ra et recettes de rendu, jobs de prÃ©paration, construction de navigation, chargement/Ã©dition de scÃ¨ne, publication corporelle, contrÃ´le coopÃ©ratif technique et Ã©tapes dâ€™exÃ©cution Engine sont dÃ©sormais sÃ©parÃ©s et validÃ©s ; ne pas les rÃ©implÃ©menter. Les autres responsabilitÃ©s de session et lâ€™audit global restent ouverts. [Carte des frameworks et helpers](docs/frameworks.md).
- [ ] Poursuivre les extractions de stratÃ©gies identifiÃ©es par l'[audit transversal](docs/algorithm_strategies.md) : partitions Ground, orchestration des frames Studio et unitÃ©s des modÃ¨les physiques. Conserver contrats partagÃ©s, IDs C/Java, budgets, persistance et validations comportementales ; steering, courbes, optimiseurs, dispositions de formation et dispatch de recherche sont dÃ©sormais sÃ©parÃ©s.
- [ ] Confirmer la validation Linux globale aprÃ¨s les anomalies WSL, y compris le correctif du saut de l'Ã©diteur : dernier lot ciblÃ© 5/5 et Java rÃ©ussi ; le refus antÃ©rieur 137/140 reste sous REG-002. Ubuntu a depuis redÃ©marrÃ© pour ces tests ciblÃ©s ; ils ne remplacent pas la campagne complÃ¨te. [Preuves](test/benchmarks/reports/postprocess-api-20260921/README.md).
- [ ] Auditer les chemins de production qui reconstruiraient encore tout le monde ou un Engine par requÃªte ; garder le monolithique comme oracle de test.
- [ ] Finir l'audit des valeurs de politique : budgets, subdivisions, rÃ©parations, coutures, batches et tolÃ©rances configurables ; laisser locales les constantes mathÃ©matiques et de format.
- [ ] Remplacer le vocabulaire fermÃ© de `NavSemantic` par des identitÃ©s extensibles et des rÃ¨gles de composition dÃ©terministes, sans allocation par expansion (SEM-001).
- [ ] Migrer les consommateurs C++/C/Java et tester catÃ©gories personnalisÃ©es, combinaisons, restrictions, prioritÃ©s, coÃ»ts et limites de ressources.
- [ ] Lire et traiter le rÃ©sultat complet du linter sur le pÃ©rimÃ¨tre first-party, pas seulement les fichiers du dernier patch ; justifier toute suppression ciblÃ©e.
- [ ] RÃ©concilier les sections historiques de `strat.md` et `debt.md` avec l'Ã©tat courant, corriger les liens obsolÃ¨tes et supprimer les instructions contradictoires.
- [ ] Documenter chaque stratÃ©gie dans le code propriÃ©taire : invariant, coÃ»t, borne, hypothÃ¨ses et condition de fallback.

Le nettoyage vise les implÃ©mentations redondantes ou remplacÃ©es, pas les notices
de licence requises, qui ne sont pas une dette d'architecture.

## 6. Budget mÃ©moire transversal et low-memory

L'admission existante couvre dÃ©jÃ  plusieurs registres, graphes, agents, requÃªtes
et snapshots. Il faut vÃ©rifier les trous restants, pas crÃ©er un second ledger.

- [ ] Cartographier allocations persistantes, scratch, copies et gÃ©nÃ©rations simultanÃ©es par pipeline ; distinguer payload admis et mÃ©moire totale du processus.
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

- [ ] VÃ©rifier l'Ã©tat rÃ©el du full build SVO Morton/radix prÃ©vu ; conserver les rÃ©parations incrÃ©mentales et comparer les rÃ©sultats sur le mÃªme corpus.
- [ ] VÃ©rifier binning spatial, buffers rÃ©utilisÃ©s, rejet par rÃ©vision/hash et travail limitÃ© aux tuiles sales, sans Ã©liminer de gÃ©omÃ©trie nÃ©cessaire.
- [ ] Auditer les prÃ©dicats topologiques sensibles aux epsilon ; introduire le repli adaptatif/exact lÃ  oÃ¹ une reproduction le justifie.
- [ ] Actualiser les benchmarks Ground, Surface, SVO/vol, multi-domain et avoidance ; chaque scÃ©nario vÃ©rifie aussi la validitÃ© et les fonctionnalitÃ©s du rÃ©sultat.
- [ ] Ajouter/maintenir scÃ¨nes de millions de triangles, longues distances, coutures, canopÃ©e, diagonales, goulets, LOD, Ã©ditions locales et foules.
- [ ] SÃ©parer capture â†’ normalisation â†’ rasterisation â†’ rÃ©gions â†’ contours â†’ polymesh â†’ detail mesh â†’ links â†’ query â†’ corridor â†’ MotionPlan â†’ publication.
- [ ] Mesurer p50/p95/p99, dÃ©bit, allocations, octets copiÃ©s, mÃ©moire persistante et pic scratch sur une machine/configuration identifiÃ©e, avec cold/warm/dirty sÃ©parÃ©s.
- [ ] VÃ©rifier zÃ©ro rebuild sur monde inchangÃ© et travail proportionnel Ã  la zone modifiÃ©e sur le chemin dirty.
- [ ] DÃ©montrer les cibles de `strat.md` sur les scÃ©narios dÃ©finis : dirty-tile < 20 ms p95, query locale < 2 ms p95, MotionPlan < 1 ms p95.
- [ ] Mesurer explicitement l'objectif 250 000 triangles / pipeline < 20 ms ; ne pas confondre cache hit, temps de requÃªte et premier build complet.
- [ ] Publier octets/mÂ² Ground, octets/nÅ“ud SVO, octets/route et pic global ; inclure la durÃ©e de vie des snapshots retenus.
- [ ] Reprendre les flamegraphs sur les goulets mesurÃ©s, vÃ©rifier avant/aprÃ¨s Ã  fonctionnalitÃ©s Ã©gales et committer les gains avec `[TICKET-ID] perf(flamegraph): <amÃ©lioration> <gain mesurÃ©> et cause`, selon [convention.md](convention.md).
- [ ] Ã‰tablir une horloge de rÃ©fÃ©rence fiable pour cette machine avant d'attribuer les pics streaming Ã  l'ordonnancement, au CPU ou Ã  la virtualisation. Ne pas soustraire directement les temps CPU/Ã©coulÃ© observÃ©s ni appliquer un facteur de correction de 9 % ; la divergence ne prouve pas la cause des pics.
- [ ] Ajouter des seuils de rÃ©gression appropriÃ©s aux machines de rÃ©fÃ©rence ; un schÃ©ma de benchmark valide n'est pas une preuve de performance. REG-002 conserve un refus sur deux binaires identiques puis des contrÃ´les conformes, sans assouplissement : caractÃ©riser la stabilitÃ© des mesures, [preuve](test/benchmarks/reports/morton-lut/README.md).

## 8. Conditions de clÃ´ture de l'objectif

- [ ] Chaque report exploitable possÃ¨de un rejeu dÃ©terministe ; les dÃ©fauts corrigÃ©s ont une rÃ©gression minimisÃ©e et versionnÃ©e.
- [ ] La matrice de scÃ©narios couvre dÃ©terminisme, diagonales, descentes, escaliers, chunks, coutures, LOD, rÃ©visions, actions et destinations mobiles.
- [ ] Les tests vÃ©rifient qualitÃ© du chemin et exÃ©cution, pas seulement `SUCCESS` : sortie de corridor, boucles, demi-tours, actions, vitesse et progression.
- [ ] Rejouer les suites natives complÃ¨te/minimale, Windows/Linux, les contrÃ´les ABI/C/Java sur le commit final applicable.
- [ ] VÃ©rifier format, lint complet, documentation, frontiÃ¨res d'architecture et tests mÃ©moire/concurrence appropriÃ©s aux changements.
- [ ] RÃ©activer/valider les gates CI quand le quota le permet ; distinguer impossibilitÃ© d'exÃ©cuter la CI et Ã©chec rÃ©el du code.
- [ ] Supprimer les chemins remplacÃ©s, fermer les dettes prouvÃ©es rÃ©solues et conserver explicitement toute limite restante.
- [ ] Committer tous les lots validÃ©s et vÃ©rifier l'Ã©tat Git final ; ne pas inclure accidentellement logs, rapports volumineux ou outils gÃ©nÃ©rÃ©s.
- [ ] RÃ©aliser l'audit final exigence par exigence. Ne dÃ©clarer l'objectif terminÃ© que lorsque toutes ses obligations sont dÃ©montrÃ©es, sans revendication non mesurÃ©e de supÃ©rioritÃ© sur Mercuna/Nav3D.

## RÃ¨gle de suivi

Le tableau courant est [tickets.md](tickets.md). Les identifiants, types, statuts
et titres de commit suivent [convention.md](convention.md).

Pour fermer une case, conserver la preuve dans le rapport du lot, puis retirer
la case terminÃ©e de ce fichier. Git conserve son historique. Si une tÃ¢che reste
ouverte parce que sa validation manque, Ã©crire la validation manquante plutÃ´t que
Â« presque fini Â». PrioritÃ© : dÃ©faut reproduit â†’ correctif â†’ rÃ©gression â†’ essai
produit ; ensuite optimisation mesurÃ©e. Ne pas convertir le nombre de cases ou de
commits en pourcentage artificiel d'avancement.

Pour chaque nouveau benchmark ou Ã©largissement de scÃ©nario, rejouer les anciens
tests et contrats de benchmark concernÃ©s, en conservant leurs vÃ©rifications de
validitÃ©. Comparer avant/aprÃ¨s sur la mÃªme machine et la mÃªme configuration ;
publier les gains seulement s'ils sont mesurÃ©s, sans masquer une rÃ©gression ni
assouplir une baseline pour faire passer le nouveau code.

## Ã‰diteur de bureau â€” EDIT-001

Preuves et commandes : [Navigation Studio](tools/editor/README.md),
[90 contrats fonctionnels et images natives](test/benchmarks/reports/editor-20260914/README.md).

- [ ] Raccorder streaming/chunks et hiÃ©rarchie dÃ©taillÃ©e, physique/actions et obstacles mobiles.
- [ ] Reprendre les tÃ©lÃ©mÃ©tries et scÃ©narios physiques du laboratoire dans l'Ã©diteur ; les exports JSON/NDJSON existent et [Rerun est retirÃ©](test/benchmarks/reports/rerun-removal-20260914/README.md).
- [ ] Raccorder rÃ©ponse aux contacts et support physique, reconnaissance des prises et dÃ©gagement des dÃ©parts de chute ; Ã©largir le filtre pour rechercher les alternatives autorisÃ©es et l'inspection des tÃ©lÃ©mÃ©tries physiques.
- [ ] ExÃ©cuter la matrice macOS et prÃ©parer des distributions autonomes pour chaque PC.
- [ ] AccÃ©lÃ©rer le picking et valider l'UX sur trÃ¨s grands imports. Import et construction sont dÃ©jÃ  asynchrones via `SceneJob` ; coÃ»t de copie et annulation restent dans le lot port ci-dessus. [Preuves](test/benchmarks/reports/port-navigation-20260915/README.md).

<a id="planification-avancee"></a>
## Planification avancÃ©e â€” PLAN-001, demande du 21 septembre 2026

Les quatre permutations de la foule Ã  destination commune passent dÃ©sormais Ã 
128/128, avec certification de tous les corps balayÃ©s et sans seuil assoupli.
Conserver ces rÃ©gressions en traitant les passages contraints et les autres
occupations de destination ; cette portÃ©e ne ferme pas PLAN-001.

Le centrage prÃ¨s des bords relÃ¨ve de KIN-001. Il ne constitue pas un systÃ¨me de
carving gÃ©omÃ©trique. Les cases ci-dessous restent ouvertes jusqu'Ã  livraison et
validation natives, C ABI, Java (configuration chaÃ®nÃ©e), Ã©diteur/headless et rapports.

- [ ] Raccorder les lots aux requÃªtes groupÃ©es Engine et aux contrÃ´les/rapports de l'Ã©diteur ; mesurer le dÃ©bit selon la taille des lots et le nombre de workers. Le quota actuel ne garantit pas la mÃ©moire de pointe du backend.
- [ ] Raccorder les leases automatiques des corridors, le cache de build Ground et les contrÃ´les/persistance Ã©diteur Ã  la rÃ©sidence ; vÃ©rifier prioritÃ©, anticipation, coÃ»t de reconstruction et Ã©viction sous budgets sur ces consommateurs, puis mesurer dÃ©bit et allocations sous pression prolongÃ©e. Les coÃ»ts de reconstruction restent fournis par l'hÃ´te.
- [ ] Ã‰tendre les actions rÃ©servÃ©es aux combinaisons de capacitÃ©s et Ã©checs hÃ´tes encore non couvertes ; conserver la physique de contact selon le modÃ¨le fourni. Interruption personnalisÃ©e, reprise, approches obliques du vÃ©hicule et arbitrage avec actions sont livrÃ©s C++/C/Java et Studio ; supprimer ces anciennes absences ne clÃ´t pas la couverture universelle. [Preuves](test/benchmarks/reports/physical-actions-20260929/README.md).
- [ ] ComplÃ©ter les mesures physiques de foule et les volumes dÃ©passant la capture fine 64Â³ validÃ©e. La capture 8Â³/32Â³/64Â³ est mesurÃ©e avant/aprÃ¨s Ã©dition avec topologie inchangÃ©e, budgets et libÃ©ration contrÃ´lÃ©s (gain mÃ©dian 19â€“26 %) ; [preuves](test/benchmarks/reports/fine-volume-capture-20260929/README.md). Les lots de 1 Ã  256 requÃªtes sont comparÃ©s sur les deux corpus Recast (10 784 demandes, mÃªmes succÃ¨s/refus que la recherche ordinaire) ; les topologies sont dÃ©sormais partagÃ©es, avec une copie O(V) : 0,341 Mo au lieu de 17,20 Mo sur Dungeon Volume. Le budget partagÃ© des publications et Ã©tats de solveur est raccordÃ© C++/C/Java et Studio (ABI 1.113, [preuves](test/benchmarks/reports/retained-routing-budget-20260928/README.md)). [Mesures](test/benchmarks/reports/retained-load-20260928/README.md). La rÃ©paration entre reconstructions Studio est raccordÃ©e par copies indÃ©pendantes (ABI 1.112). Volume/Ground sont raccordÃ©s Ã  LPA*/D* Lite, Engine et Studio ; Surface est raccordÃ© Ã  Engine selon son contrat de point avec captures immuables, corps/politiques et chaÃ®nes C++/C/Java (ABI 1.111). La premiÃ¨re capture reste une Ã©numÃ©ration bornÃ©e de tous les voxels adressables ; les grands volumes fins et les postes mÃ©moire hors buffers retenus restent ouverts (PUB-001). [Preuves](test/benchmarks/reports/fine-volume-routing-20260928/README.md).
- [ ] Ã‰tendre les mesures physiques des flow fields aux grandes foules et rÃ©duire le coÃ»t des prÃ©visions froides. Capture/calcul/admission et suspension de frame Studio sont livrÃ©s en ABI 1.120 : huit replays sont identiques frame par frame au headless, avec 50 prÃ©visions ultÃ©rieures diffÃ©rÃ©es, annulation et une seule publication du temps simulÃ©. Les polls UI ne recalculent pas les commandes ; capture et certificat final restent sur le propriÃ©taire. [Preuves Studio](test/benchmarks/reports/studio-intent-step-20260929/README.md). La rÃ©gression temporelle avoidance est corrigÃ©e sur Windows ARM64, sous le plafond historique inchangÃ© ; [preuves de performance](test/benchmarks/reports/avoidance-pair-borrow-20260929/README.md).
- [ ] Ã‰tendre les dÃ©formations aux groupes dÃ©passant 16 membres, aux combinaisons avec tiers mobiles et aux capacitÃ©s physiques mixtes ; mesurer et rÃ©duire les ralentissements de rÃ©organisation. Les huit passages Ã©troits Ground/Volume aller-retour, identitÃ©s et corps inchangÃ©s, avec restauration physique de la grille, passent dans Studio ; stratÃ©gies, certification et calage temporel sont sÃ©parÃ©s. [Preuves](test/benchmarks/reports/moving-deformation-20260929/README.md). Les passages compatibles et tiers rÃ©servÃ©s historiques passent aussi, sans prouver toutes leurs combinaisons.
- [ ] Ã‰tendre CBS physique aux grands groupes et capacitÃ©s mixtes au-delÃ  du corpus validÃ©, avec mesure de mÃ©moire et coÃ»t. Les alternatives gÃ©omÃ©triques, domaines relatifs et quotas communs sont livrÃ©s ; les huit catalogues Recast Ã  2/4/8/16 membres passent, y compris les anciennes limites Undulating, dans les deux sens avant/aprÃ¨s Ã©dition. Les oracles exhaustifs portent sur les catalogues finis fournis, pas sur tous les chemins possibles. [Preuves](test/benchmarks/reports/physical-cbs-relative-domains-20260929/README.md).
- [ ] DÃ©finir puis livrer la dÃ©coupe gÃ©omÃ©trique dynamique des arÃªtes/polygones : topologie, rayons, gÃ©nÃ©rations et rÃ©versibilitÃ© ; distinguer carving, raccourcis et marge de confort.
- [ ] Ã‰tendre et valider le backend GPU sur des charges justifiant les transferts et sur les plateformes visÃ©es. Le backend Vulkan de calcul de champs en lots est livrÃ© avec paritÃ© CPU, limites et refus explicites C++/C/Java/Studio ; Adreno ARM64 testÃ©, sans gain actuel. Construction de terrain et rÃ©paration incrÃ©mentale restent CPU ; ne pas prÃ©senter ce backend comme leur accÃ©lÃ©ration. [Mesures](test/benchmarks/reports/gpu-compute-20260928/README.md).

PrioritÃ© demandÃ©e le 22 septembre : congestion/rÃ©servations, incrÃ©mental/flow fields,
formations/MAPF, puis GPU aprÃ¨s profilage ; reprendre ensuite les autres points
de ce document, dont le carving et les consommateurs de la rÃ©sidence. Une API ou un enum sans
implÃ©mentation vÃ©rifiÃ©e ne satisfait aucune de ces cases.

## Observation SDK sans locomotion â€” ARCH-001

- [ ] Si ce mode est exposÃ© dans Studio, raccorder contrÃ´le, persistance, rapport
  et headless au mÃªme contrat ; aucune case GUI nâ€™est livrÃ©e par le lot SDK.
