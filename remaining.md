# Travail restant — BeyondTheStars

État au **23 septembre 2026**. L’unification recensée est livrée ; le lot lissage
et ses validations sont détaillés dans les [preuves](test/benchmarks/reports/smoothing-algorithms-20260922/README.md).
Il reste **103 cases non cochées** et **11 tickets actifs** : ce fichier reste la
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

### Algorithmes de lissage et approche des actions — KIN-001, 22 septembre 2026

- [ ] Assurer la continuité dynamique entre déplacement, lancement et réception d'une action : le runner réinitialise encore la vitesse à la réception ; les contacts et la conservation de l'élan restent à traiter. Étendre les mesures de fluidité aux routes Recast encore incomplètes.

### Lissage Ground sur un virage en L

Le lot `ground-turn` ferme le dÃ©faut natif reproduit. Les preuves natives et
leurs limites sont dÃ©taillÃ©es dans `strat.md` ; pas de gain CPU revendiquÃ©.
Validation historique : 74/74 tests natifs complets, 64/64 minimaux et suite Java ABI ;
deux rÃ©gressions de kernels sous Windows ARM64.
La DLL Engine passe dÃ©sormais sous Windows ARM64 avec le wrapper atomique portable
existant : [lot `windows-engine`](test/benchmarks/reports/windows-engine/README.md).
Le contrÃ´le multiplateforme global de la section 8 reste ouvert.

### Divergence streaming / monolithique

- [ ] DÃ©terminer si l'Ã©chec vient du stade coarse, des coutures/portails, de la sÃ©lection du corridor ou d'une diffÃ©rence d'intÃ©gration.
- [ ] Corriger le dÃ©faut Ã©tabli et transformer le cas en rÃ©gression ; ne pas remplacer silencieusement le streaming par un build monolithique en production.
- [ ] Comparer existence, validitÃ©, actions et longueur du trajet streamÃ©/monolithique aprÃ¨s raffinement, puis aprÃ¨s Ã©dition locale.
- [ ] Terminer la campagne globale de non-rÃ©gression sur une rÃ©fÃ©rence contenant le contrat de projection corrigÃ©, avec contrÃ´les de stabilitÃ© et tous les benchmarks/catalogues ; conserver la rÃ©fÃ©rence antÃ©rieure et ses Ã©checs comme preuve du dÃ©faut.
  Le lot d'estimations est refusÃ© sur `bounded-wall-pressure-64` (51,181 â†’ 59,626 ms) Ã  exÃ©cutables identiques. Le lot suivant, qui ajoute les contrÃ´les de catalogues, s'arrÃªte plus tÃ´t sur `ground-streaming` Ã  343,478 ms pour 320 ms, avec le mÃªme binaire streaming. Les 20 scÃ©narios des catalogues passent sÃ©parÃ©ment sous contrÃ´le, sans valider la campagne globale ; [rÃ©sultats et refus conservÃ©s](test/benchmarks/reports/catalog-controls-20260914/README.md).
- [ ] Ã‰tablir le support des points de jonction hors des plages de corridor adjacentes et distinguer arrondis et projections. Lâ€™audit strict passe de 1 330/280 973 Ã  2 110/281 877 points refusÃ©s aprÃ¨s conservation des endpoints distincts ; les deux captures sont conservÃ©es, sans tolÃ©rance Ã©largie.
- [ ] Fermer les autres configurations de coutures avec actions et les routes supplÃ©mentaires/diffÃ©rences d'actions du corpus. Les contrÃ´les d'identitÃ© et de support ne prouvent pas la validitÃ© corporelle de toute la route ni l'exÃ©cution physique ; voir STREAM-001 dans `debt.md`.

Preuve historique : `build/plan-preview-legacy-replay.log` rapportait un Ã©chec
streaming contre 211 points monolithiques. Les reproductions natives et le corpus externe restent les entrÃ©es de validation.

## 2. MotionPlan, suivi naturel et exÃ©cution rÃ©elle

### Lot utilisateur du 15 septembre â€” port, fluiditÃ© et atelier

- [ ] RÃ©duire les deux constructions de maillage dÃ©taillÃ© du port, mesurer les trÃ¨s gros imports et permettre l'annulation ; la copie de gÃ©omÃ©trie reste synchrone.
- [ ] Proposer dans l'Ã©diteur les transitions automatiques entre marche et vol avec dÃ©collage/atterrissage ; le programme choisit actuellement un domaine autorisÃ©.
- [ ] Terminer la preuve globale de code inutilisÃ© avec toutes les configurations : CLion absent, Cppcheck conserve des limites de parsing et des candidats d'API/dÃ©pendances. Le helper de tests sans appel et l'ancien mode global sont supprimÃ©s ; ce nettoyage ne certifie pas zÃ©ro code mort.
- [ ] Ã‰tendre la garantie de confort au-delÃ  de ce catalogue : actions, contraintes dynamiques d'avoidance et simulation physique complÃ¨te. Les budgets de durÃ©e et les contrÃ´les de contact ne constituent pas une preuve universelle de trajectoire optimale.
- [ ] Fermer la non-rÃ©gression historique de ce lot : 89 contrats fonctionnels par version passent, mais streaming dÃ©passe 320 ms et les routes strictes changent aprÃ¨s rÃ©paration des arrondis. Conserver le refus et examiner les captures/mesures, sans modifier les seuils.
- [ ] Terminer l'inventaire sÃ©mantique de toutes les fonctions publiques C++ et de leurs Ã©quivalents C/Java ; l'audit des downcalls ne constitue pas cette preuve de couverture complÃ¨te.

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

- [ ] Confirmer la validation Linux globale après les anomalies WSL : dernier lot ciblé 5/5 et Java réussi ; le refus antérieur 137/140 reste sous REG-002. [Preuves](test/benchmarks/reports/postprocess-api-20260921/README.md).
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
- [ ] VÃ©rifier la rÃ©paration incrÃ©mentale du chemin et la validitÃ© du suffixe retenu aprÃ¨s modification locale.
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
la case terminée de ce fichier. Git conserve son historique. Si une tÃ¢che reste
ouverte parce que sa validation manque, Ã©crire la validation manquante plutÃ´t que
Â« presque fini Â». PrioritÃ© : dÃ©faut reproduit â†’ correctif â†’ rÃ©gression â†’ essai
produit ; ensuite optimisation mesurÃ©e. Ne pas convertir le nombre de cases ou de
commits en pourcentage artificiel d'avancement.

Pour chaque nouveau benchmark ou Ã©largissement de scÃ©nario, rejouer les anciens
tests et contrats de benchmark concernÃ©s, en conservant leurs vÃ©rifications de
validitÃ©. Comparer avant/aprÃ¨s sur la mÃªme machine et la mÃªme configuration ;
publier les gains seulement s'ils sont mesurÃ©s, sans masquer une rÃ©gression ni
assouplir une baseline pour faire passer le nouveau code.

### Tests visuels supplÃ©mentaires â€” 9 septembre 2026

Pour les prochains lots gÃ©omÃ©triques, complÃ©ter les rÃ©gressions par des captures
visuelles lorsque le scÃ©nario s'y prÃªte, avec lÃ©gendes brÃ¨ves et mÃ©triques natives.
Validation : 76/76 tests natifs hors corpus, clang-tidy et rendu des archives gzip
verts (`build/obstacle-visual-{native,tidy-final}.log`).

### Automatisation des preuves visuelles â€” 9 septembre 2026

ContrÃ´les d'Ã©chec : processus natif refusÃ©, dÃ©pendances de rendu absentes, route
incohÃ©rente sous Python optimisÃ© et configurations sans dÃ©pendances/Ground.
Les cinq contrÃ´les passent, sans sorties pÃ©rimÃ©es ni suppression de fichier tiers
(`build/visual-automation-failures.log`). Rendu gzip relancÃ© ; format de 503 fichiers,
scan de 790 sources de production et syntaxe YAML vÃ©rifiÃ©s.
Suite complÃ¨te : 80/80 tests natifs en 418,40 s, dont les trois essais du corpus
Recast externe et la gÃ©nÃ©ration CTest en 7,75 s (`build/visual-automation-native.log`).

## Ã‰diteur de bureau â€” EDIT-001 (14 septembre 2026)

- [ ] Rejouer le correctif du saut et la campagne globale sous Linux aprÃ¨s rÃ©cupÃ©ration WSL ; l'arrÃªt global du 16 septembre reste bloquÃ©.

Preuves et commandes : [Navigation Studio](tools/editor/README.md),
[90 contrats fonctionnels et images natives](test/benchmarks/reports/editor-20260914/README.md).

- [ ] Raccorder streaming/chunks et hiÃ©rarchie dÃ©taillÃ©e, physique/actions et obstacles mobiles.
- [ ] Reprendre les tÃ©lÃ©mÃ©tries et scÃ©narios physiques du laboratoire dans l'Ã©diteur ; retrait de Rerun traitÃ© sÃ©parÃ©ment Ã  la demande de l'utilisateur.
- [ ] Raccorder rÃ©ponse aux contacts et support physique, reconnaissance des prises et dÃ©gagement des dÃ©parts de chute ; Ã©largir le filtre pour rechercher les alternatives autorisÃ©es et l'inspection des tÃ©lÃ©mÃ©tries physiques.
- [ ] ExÃ©cuter la matrice macOS et prÃ©parer des distributions autonomes pour chaque PC.
- [ ] Builds asynchrones, picking accÃ©lÃ©rÃ© et validation UX sur trÃ¨s grands imports.

## Configuration fluide â€” ARCH-002

[Preuves ARCH-002 : contrats Windows/Linux, API Java, SDK minimal et audit](test/benchmarks/reports/setup-api-20260915/README.md).

<a id="planification-avancee"></a>
## Planification avancée — PLAN-001, demande du 21 septembre 2026

Le centrage près des bords relève de KIN-001. Il ne constitue pas un système de
carving géométrique. Les cases ci-dessous restent ouvertes jusqu'à livraison et
validation natives, C ABI, Java (configuration chaînée), éditeur/headless et rapports.

- [ ] Raccorder les lots aux requêtes groupées Engine et aux contrôles/rapports de l'éditeur ; mesurer le débit selon la taille des lots et le nombre de workers. Le quota actuel ne garantit pas la mémoire de pointe du backend.
- [ ] Achever la résidence du terrain sur tous les consommateurs : priorité, anticipation, corridors, coût de reconstruction et éviction sous budgets ; compléter les raccordements et mesures ci-dessous.
- [ ] Raccorder les leases automatiques des corridors, le cache de build Ground et les contrôles/persistance éditeur à la résidence ; mesurer le débit et les allocations sous pression prolongée. Les coûts de reconstruction restent fournis par l'hôte.
- [ ] Compléter l’arbitrage des changements de route sous congestion et prévenir les oscillations ; les coûts natifs, l’expiration, EWMA/deadband et la collecte atomique Engine/Studio sont disponibles. L’avoidance locale reste indépendante.
- [ ] Générer et suivre des horaires physiquement réalisables, avec freinage, attentes et reprise coordonnée après déviation/mutation ; Engine contrôle désormais chaque commande ordinaire dans son tube réservé en C++/C/Java, sans modifier sa dynamique. Les actions et `noLocomotion` sont explicitement refusés par ce contrôle ; le recalage et l’arrêt physique restent ouverts. Aucun passage réservé ne doit être présenté comme libre.
- [ ] Raccorder le contrôle et le suivi des réservations au runner Studio, avec contrôles, persistance, rapports et vues ; la collecte de trafic dispose déjà de ces consommateurs ; suivre leur parité sous ARCH-001. Compléter l’arbitrage et l’hystérésis contre les oscillations de choix de route. Les succès de requêtes ne certifient pas l’exécution physique des horaires.
- [ ] Raccorder LPA* aux graphes des domaines et aux consommateurs Engine/Studio ; comparer les charges multi-agents. LPA* et D* Lite à racine mobile sont disponibles dans la configuration chaînée C++/C/Java. La capture actuelle parcourt O(V + E) après mutation.
- [ ] Raccorder les flow fields aux objectifs partagés des agents Engine/Studio, aux contrôles/persistance/rapports/vues et au cheminement fin ; profiler les charges multi-agents. Les coûts/directions du service autonome sont validés contre la recherche complète.
- [ ] Raccorder les formations à la navigation fine, avoidance et réservations pour exécuter dispersion/rassemblement ; mesurer la largeur sur le terrain et compléter les consommateurs Engine/Studio. Le placement autonome ne certifie pas les déplacements.
- [ ] Raccorder CBS aux chemins physiques et capacités de chaque agent, à Engine/Studio et aux réservations exécutées ; compléter l'admission mémoire globale et les mesures de charge. La fusion exacte des jobs à deux agents résout le dernier plafond : 38/40 horaires aux limites inchangées ; les deux `noPath` concernent l’horizon configuré après édition. La fusion de sous-groupes dans des jobs plus grands reste à développer et profiler. [Preuves](test/benchmarks/reports/mapf-pair-merge-20260923/README.md).
- [ ] Définir puis livrer la découpe géométrique dynamique des arêtes/polygones : topologie, rayons, générations et réversibilité ; distinguer carving, raccourcis et marge de confort.
- [ ] Ajouter un backend GPU de construction/recherche après profilage des transferts et des workloads pertinents ; contrat CPU de référence, détection de capacité et résultat non supporté explicite sur les hôtes sans backend.

Priorité demandée le 22 septembre : congestion/réservations, incrémental/flow fields,
formations/MAPF, puis GPU après profilage ; reprendre ensuite les autres points
de ce document, dont le carving et les consommateurs de la résidence. Une API ou un enum sans
implémentation vérifiée ne satisfait aucune de ces cases.

## Observation SDK sans locomotion — ARCH-001

- [ ] Si ce mode est exposé dans Studio, raccorder contrôle, persistance, rapport
  et headless au même contrat ; aucune case GUI n’est livrée par le lot SDK.
