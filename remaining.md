# Travail restant — RGN

État du **19 octobre 2026**. La migration RGN dispose d’une
[qualification limitée et de refus conservés](test/benchmarks/reports/rgn-identity-20261002/README.md) ;
le lot daté du 2 octobre conserve 375 contrats fonctionnels Linux et
21 contrats de benchmark séparés après correction du suivi. Mesures comparées et autres plateformes restent
ouvertes. [Preuves](test/benchmarks/reports/motion-continuous-projection-20261002/README.md),
[prise en main et rejeux](docs/HANDOFF.md). La vérification Studio du 3 octobre
ajoute 12 scènes coordonnées / 36 arrivées et huit contrats de refus de capacité,
après correction de l'admission des alternatives catalogue.
[Cartes, tests et limites](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

Priorité : **PLAN-001, un chantier à la fois**, avec les règles ARCH-001
appliquées à chaque changement. Les quatre chantiers restent partiels.
Demande du 2 octobre : migrer d'abord les identités publiques vers RGN, puis
reprendre les défauts ci-dessous ; [contrat de migration](docs/product_identity.md).
Les cases décrivent des corrections, fonctionnalités ou validations encore
nécessaires ; une validation manquante ne signifie pas une fonctionnalité absente.
[Tickets](tickets.md) donne le statut courant ; [dette](debt.md) conserve les
diagnostics et leurs preuves ; [stratégie](strat.md) fixe les décisions.

## Blocages actuels de PLAN-001

Périmètre CBS accepté le 14 octobre : les huit grands catalogues à 24 agents
sont qualifiés en mode `bounded_arrival`, facteur maximal 1,25 sur le catalogue
fini, échéance de recherche configurée 1 s et plafond de recherche 64 Mio.
Ce sous-périmètre est clos sur les preuves des 13/14 octobre ; ces valeurs sont
la configuration des fixtures validées, pas de nouveaux défauts imposés.
Le temps de préparation reste mesuré séparément ; échéance coopérative,
sans garantie temps réel. [Décision et critères](docs/cbs_delivery_scope.md).

- [x] Huit catalogues rejoués sous cette politique : 192 arrivées, collisions
  balayées, extrémités, configuration consommée et pic PMR vérifiés.
  [Preuves et limites](test/benchmarks/reports/cbs-realistic-milestone-20261013/README.md).
- [x] Gain spatial livré : voisins vers +∞ partagés, −9.42 % de médiane CBS,
  contrôle stable, sorties/ressources conservées et cinq catégories validées.
  [Preuves et limites](test/benchmarks/reports/cbs-upward-float-step-20261013/README.md).

La résolution des huit optimums exacts à 24 est retirée des critères de
clôture par décision utilisateur. Conserver leurs refus et régressions comme
limites connues ; aucune case ne les déclare résolus. L'optimisation exhaustive
du solveur et la progression universelle ne sont plus des objectifs de livraison.
Le mode exact reste disponible. PLAN-001 et ARCH-001 restent partiels pour
leurs autres obligations ; prochaine action : blocages locaux Ground ci-dessous.

- [x] Séparer le choix du conflit du moteur CBS physique et partager l'admission
  des bornes : concept statique, implémentation propre et composition commune
  aux domaines relatif/général. Complexité moteur 39 → 22 ; substitutions et
  optimum exhaustif, contrats CBS/Recast et C++/C/Java validés.
  [Preuves](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
- [x] Extraire la validation temporelle CBS : fenêtre/horizon, complexités 3/13,
  préconditions et contrats de valeur, calculs/ordre inchangés.
  [Preuves](test/benchmarks/reports/cbs-time-domain-20261003/README.md).
- [x] Séparer l'étendue et les leases d'admission de sortie CBS : refus/rollback,
  annulation et budgets sans rappel hôte ; calculs 5/5, préparation 111 → 102.
  [Preuves](test/benchmarks/reports/cbs-output-admission-20261003/README.md).
- [x] Isoler scratch de trajectoires et copie du résultat CBS : contrats de
  conversion 3/1/4, métadonnées/holds/identités/ownership et refus d'allocation
  caractérisés ; préparation 102 → 97, contrôles et publication conservés.
  [Preuves](test/benchmarks/reports/cbs-output-payload-20261003/README.md).
- [x] Extraire le certificat géométrique des extrémités CBS fixes : fenêtres de
  destination distinctes, témoins/ordre/contrôles conservés, kernel 12 ;
  préparation 97 → 86. [Preuves](test/benchmarks/reports/cbs-fixed-endpoints-20261003/README.md).
- [x] Séparer le contrôle d'occupation CBS de ses diagnostics : contrat statique,
  implémentation physique et consommateur distincts ; préparation 86 → 68,
  contrôles 8/3, ordre/marges/témoins/charges conservés.
  [Preuves](test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md).
- [x] Extraire la capture des propriétaires/capacités retenues CBS : valeur PMR
  possédée, calculs/refus/soustractions et croissance conservés ; préparation
  68 → 62, calcul 6. [Preuves](test/benchmarks/reports/cbs-retained-capacity-20261003/README.md).
- [x] Isoler la capture des indices CBS : conteneurs/bornes PMR possédés,
  points empruntés, ordre/identités/charges et libération sur neuf allocations
  refusées / quinze annulations caractérisés ; préparation 62 → 56, capture 6.
  [Cinq catégories validées](test/benchmarks/reports/cbs-trajectory-capture-20261003/README.md).
- [x] Séparer les services de paires CBS : contrats premier contact/témoin,
  géométrie empruntée, diagnostic et enrichissement positif ; préparation 56 → 46.
  Cinq catégories et quatre catalogues historiques exactement conservés.
  [Preuves et limites](test/benchmarks/reports/cbs-pair-contact-20261003/README.md).
- [x] Isoler l'admission des départs CBS sous contrats ordinaire/route imposée,
  acceptation injectée et kernel d'énumération partagé. Invariant physique de
  repos commun au mode prioritaire ; 36 864 comparaisons exhaustives, charges
  et annulation conservées ; préparation 46 → 32, service 10.
  [Preuves et limites](test/benchmarks/reports/cbs-departure-admission-20261003/README.md).
- [x] Séparer travail, objectif d’arrivée et capacité des nœuds CBS sous
  contrats statiques consommés par le contexte commun ; priorité des refus,
  compteurs retenus, coûts finis et limites exactes caractérisés. Préparation
  32 → 14 ; cinq catégories et quatre catalogues archivés exactement conservés.
  [Preuves et limites](test/benchmarks/reports/cbs-search-admission-20261003/README.md).
- [x] Extraire la composition mémoire CBS : propriétaire stable RAII,
  budgets local/partagé, pic par contrat PMR du framework ; refus, croissance,
  alignement et annulation avec leases actifs caractérisés. Préparation 14 → 11,
  composition 3 ; A11 conclu dans ce périmètre, ARCH-001 reste ouvert.
  [Cinq catégories et limites](test/benchmarks/reports/cbs-memory-composition-20261003/README.md).
- [x] Isoler le rejeu Studio Volume coûteux et vérifier `coordination-maps`
  à deux workers : 6/6, Volume 176 s, refus antérieur 5/6 conservé à 240,02 s.
  Scènes, commandes, quotas et timeout inchangés (REG-002/EDIT-001).
  [Preuves](test/benchmarks/reports/studio-volume-isolation-20261003/README.md).
- [x] Étendre l'oracle exhaustif aux catalogues à trois/quatre routes :
  512 cas, optimum exact ou `noPath`, kernel physique partagé ; CMake et
  scopes CBS raccordés, 11/11 contrats ciblés.
  [Preuves et limites](test/benchmarks/reports/cbs-wide-catalogs-20261003/README.md).
- [x] Renforcer le rejet spatial CBS avec les projections déjà stockées :
  contrat géométrique conservateur, feuilles exactes et 72 octets inchangés ;
  régression 3 → 1 visite, 150 000 paires, CBS 11/18, coordination 35 et Java,
  dix scènes Studio et timing contrôlé. Aucun gain CPU annoncé.
  [Cinq catégories et limites](test/benchmarks/reports/cbs-joint-projections-20261003/README.md).
- [x] Conserver le plancher admissible du parent avant admission CBS : helper
  de calcul distinct, aucune allocation/oracle ajouté ; régression 3 → 2 visites,
  ensembles imbriqués et optima finis, CBS 11/18, coordination 35 et Java.
  Le retour à 12 passe de 183 261 à 172 570 contrôles ; aller +14, quota et
  routes/coûts conservés, aucun 24 résolu ni gain CPU annoncé.
  [Cinq catégories et compromis](test/benchmarks/reports/cbs-inherited-bound-20261004/README.md).
- [x] Normaliser les routes sans support avant admission, uniquement sur
  certificats complets noPath déjà payés ; abstractions, collecte, normalisation
  et minimum unaire séparés, moteur commun et géométrie conservés. 1 312 500 cas
  finis, 12 normalisations, 72 variantes physiques dont 24 au quota d’un nœud.
  Slots 72 → 64 octets sans sentinelle numérique ; 256 cas de bits, 13 500 minima,
  491 520 identités et 2 457 600 lectures historiques conservés. CBS 11/18,
  coordination 35 et Java, dix scènes et 21 comparatifs contrôlés passent.
  Huit catalogues natifs : 997,45 → 382,71 ms, −61,6 % ; aucun gain CPU Studio
  annoncé. Dix gardes mémoire d’origine passent ; trois régressions de l’étape
  à slots 72 sont conservées. [Cinq catégories et limites](test/benchmarks/reports/cbs-route-support-20261004/README.md).
- [x] Séparer composition des coûts de paires, exclusion radiale et cache :
  contrats statiques, stratégies substituables, choix canonique dans la composition.
  Complexités 4/14/4 au lieu du calcul mélangé 33 ; aucun moteur dupliqué.
  64 cas de substitution/refus, CBS 11/18, coordination 35/Java/publication,
  dix scènes et 21 comparatifs contrôlés ; huit catalogues physiques mesurés,
  comptes exacts et contrôle stable, aucun gain CPU revendiqué. Pics Studio exacts.
  Le kernel départ 38 de ce lot est ensuite séparé et corrigé ci-dessous ;
  l’audit global reste ouvert.
  [Cinq catégories et limites](test/benchmarks/reports/cbs-pair-bound-contracts-20261004/README.md).
- [x] Sélectionner les adresses des minima sur masque complet sous contrat,
  politiques distinctes et kernel de hash partagé ; une lecture payée/primée,
  slots 64 octets et identités exactes inchangés. 5 120 cas partagés, quatre
  régressions rouge/vert, CBS 11/18, coordination 35/Java/publication, dix scènes,
  21 comparatifs et huit catalogues physiques contrôlés passent. Sept pics
  scratch baissent, trois égaux ; contrôles des 12 −878/+627 sans gain CPU.
  [Cinq catégories et compromis](test/benchmarks/reports/cbs-full-mask-probe-20261004/README.md).
- [x] Réduire conservativement les plages à leur fenêtre temporelle commune :
  contrat pur, deux politiques dans leurs unités, kernel exact partagé ; chaque
  descente et paire réduite payée. Cache privé 4 096 → 2 048 slots de 64 octets,
  quotas publics inchangés. 66 000 plages, 28 320 refus de descente, deux corpus
  non uniformes de 5 184 cas, 60 cas mémoire rouge/vert ; CBS 11/18, coordination
  35/Java/publication, dix scènes, 21 comparatifs et huit catalogues contrôlés
  passent. Contrôles des 12 −2,02 %/−2,99 %, dix pics en baisse, aucun gain CPU.
  Essai à 4 096 slots conservé et rejeté pour huit pics en hausse.
  [Cinq catégories et limites](test/benchmarks/reports/cbs-overlap-compact-20261004/README.md).
- [x] Séparer graine conservatrice, recherche par route et parcours du catalogue
  sous contrats statiques, composition canonique et objectif/repos partagés.
  Corriger le premier départ à arrivée égale sous horloge grossière : graine
  rapide conditionnée par la précision, sinon scan paresseux payé depuis zéro.
  18 432 substitutions/optima, 1 920 optima rouge/vert, 3 780 couvertures,
  limites numériques, refus et préfixes historiques ; CBS 11/18, coordination
  35/Java/publication, dix replays exacts, 21+8 comparatifs contrôlés passent.
  Les huit 24 restent au quota ; audit global ouvert, aucune hausse de limites.
  [Cinq catégories et correction](test/benchmarks/reports/cbs-departure-tick-safe-20261004/README.md).
- [x] Exposer les familles CBS physiques exact/boundedArrival sous contrat,
  table immuable et kernel partagé :C++/C ABI1.122/Java/Studio, schéma central,
  préfixes40/48, anciens constructeurs et documents préservés. Facteur possédé,
  PMR sous contrat, contrôle d'environnement numérique sans mutation appelante.
  Cinq catégories qualifiées :plafonds/ownership sur quatre builds, objectifs et
  sécurité exhaustifs, CBS15/Recast18/coordination36/Java/publication,49 replays
  et Studio Windows/launcher3, benchmarks exacts et huit catalogues contrôlés.
  Seuils et quotas inchangés ;aucun gain CPU du focal ni qualification globale.
  [Preuves, reproductions et limites](test/benchmarks/reports/cbs-bounded-public-20261007/README.md).
- [x] Résoudre les huit grands catalogues24 bornés1,25 sous les caps originaux,
  en choisissant les conflits par arrivées cumulées maximales :contrat de rang,
  scan payé/annulable, composition possédée/table immuable et kernels communs.
  Exact/facteur1 gardent leur ordre ;Node88/104/ABI1.122 conservés. Cinq catégories :
  optimum indépendant sur quatre builds, ablations/revue stricte11,55 replays
  sûrs/configurations consommées dont six retours1,5/2, CBS16/Recast19/
  coordination36/Java/publication et Studio Windows, benchmarks/catalogues exacts
  contrôlés. Aucun gain CPU du borné ni progrès universel qualifié.
  [Preuves et refus conservés](test/benchmarks/reports/cbs-arrival-conflicts-20261007/README.md).
  Trois gardes Studio automatiques sous scope cbs-arrivals :scènes originales,
  rouge/vert ancien binaire, corps balayés/configuration/caps et CTest3 passent.
  Binaires identiques, qualification datée transférée ;
  [quatre catégories](test/benchmarks/reports/cbs-arrival-regressions-20261007/README.md).
- [x] Regrouper les contrats CBS et rendre le transport Java indépendant de la récupération ;
  [fondation validée](test/benchmarks/reports/cbs-clean-foundation-20261009/README.md).
- [x] Ranger les headers privés par propriétaire : racine78→6, sans wrappers anciens ;
  [frontières et replays](test/benchmarks/reports/cbs-packages-20261009/README.md).
- [x] Extraire la composition des domaines et ressources du scheduler CBS :
  contrat statique, scratch libéré avant reprise, comptabilité commune ;
  [quatre catégories ciblées](test/benchmarks/reports/cbs-domain-composition-20261009/README.md).
- [x] Comparer la référence minimale aux domaines optimisés sur de petits
  catalogues physiques : 3 456 paires, oracle exhaustif, ressources/refus,
  ancien CBS et corpus Recast ;
  [quatre catégories et limites](test/benchmarks/reports/cbs-minimal-composition-20261009/README.md).
- [x] Étudier EECBS sur les sources des auteurs : guidage EES, contrats du bas
  niveau, mémoire/licence et inventaire du découpage ; aucun solver exécuté,
  aucune adoption ou performance qualifiée par cette étude.
  [Compatibilité et critères](test/benchmarks/reports/cbs-eecbs-fit-20261009/README.md).
- [x] Retirer le wrapper privé `CbsIntegralTriangleDisjointMatching` sans
  consommateur après discovery CMake/CI/scripts/imports/docs/tests ; kernels
  triangulaires réellement utilisés et régressions conservés.
  [Preuve du retrait](test/benchmarks/reports/cbs-unused-matching-20261009/README.md).
- [x] Évaluation historique du guidage EES natif, retiré ensuite sur demande :
  oracle3456 paires par mode, 24 refus, ressources communes et régression51840
  valeurs historiques identiques ; CBS/Recast25 et consommateurs41/Java passent.
  Matrice EES1,25 :7/10 arrivées, trois refus sûrs conservés ; aucune bibliothèque
  EECBS ni copie du moteur. Ce périmètre ne qualifie pas un gain CPU, le solver
  EECBS complet ni la résolution des huit grands exacts, désormais hors périmètre.
  [Contrats et limites](test/benchmarks/reports/cbs-ees-20261009/README.md).
- [x] Comparer la composition minimale sur les dix grands catalogues :1/10
  arrivée et neuf refus sûrs ; trois contrôles sur la référence finale arrivent.
  Un seul objet natif substitué sur 384, source/archive/runner principal conservés.
  Retrait global du relatif rejeté ; cela ne prouve pas chaque helper utile.
  [Ablation retenue](test/benchmarks/reports/cbs-minimal-large-ablation-20261009/README.md).
- [x] Corriger les balayages superflus de propagation sur matrice fermée : contrat emprunté, trous unaires conservés, quotas inchangés ; cinq catégories passent et borné1,25 arrive10/10. EES reste7/10.
  [Régression et limites](test/benchmarks/reports/cbs-closed-departure-20261009/README.md).
- [x] Isoler cinq probes relatif/EES aux quotas conservés :18 replays ; aucun retrait ou modèle régulé intégré. Quatre contrôles exacts et une garde de conservation échouée restent distincts.
  [Diagnostic retenu](test/benchmarks/reports/cbs-relative-ablations-20261009/README.md).
- [x] Attribuer les charges de préparation aux états EES retirés/en file et aux admissions interrompues :cinq contrôles exacts, six oracles de ledger et sanitaires ;0,97/2,16/1,66% en file sur les trois refus. Aucune économie différée garantie.
  [Trois catégories et mesures](test/benchmarks/reports/cbs-ees-bound-profile-20261009/README.md).
- [x] Attribuer les phases et expansions sans enfant du parcours actuel :cinq contrôles exacts/50 métriques, six oracles et sanitizers ;tous les retraits EES observés en FOCAL.
  [Trois catégories et limites](test/benchmarks/reports/cbs-ees-phase-profile-20261009/README.md).
- [x] Étendre le classement aux4608 variations et rejouer les anciens graphes ;rejeter le pruning aux28 hausses de travail, restaurer la production et vérifier103680 valeurs finales.
  [Trois catégories et limites](test/benchmarks/reports/cbs-dominated-selection-rejected-20261009/README.md).
- [x] Attribuer les effets des caches et partitions :huit contrôles, cinq replays exacts et28 contre-exemples reproduits ;production inchangée.
  [Quatre catégories et limites](test/benchmarks/reports/cbs-cache-effects-20261009/README.md).
- [x] Éviter la préparation géométrique des bandes sans sonde accessible :19683 états, deux corpus 3 456, CBS/Recast25, coordination41, Java et vingt grands replays ;mêmes résultats et aucune hausse de travail.
  [Quatre catégories et limites](test/benchmarks/reports/cbs-contact-band-guard-20261009/README.md).
- [x] Qualifier les admissions/reprises des deux caches de minima et les formations sur quatre terrains supplémentaires :160 admissions/12 reprises, 24 scènes arrivées et quatre refus géométriques avant CBS ;ancien corpus de douze cartes rejoué, seuils inchangés. [Quatre catégories](test/benchmarks/reports/cbs-generalization-20261009/README.md).
- [x] Corriger le délai historique Studio Volume en réutilisant le support géométrique de chaque expansion : garde 149,45 s sous 240, 36 rapports fonctionnels conservés et comparaisons contrôlées. [Preuves](test/benchmarks/reports/cbs-volume-support-20261010/README.md).
- [x] Retirer EES et ses surfaces C++/C/Java/Studio ; conserver les identités exact0/borné1, refuser2 et les documents EES, préserver les régressions utiles.
  [Périmètre du retrait](test/benchmarks/reports/cbs-ees-removal-20261009/README.md).
- [x] Isoler les contrôles des minima scalaires, sondes, réduction des routes et
  raffinement relatif sous exact/borné : six configurations, rapports conservés,
  cinq catégories ; essai de borne partielle gardé privé sans gain de travail.
  [Attribution actuelle](test/benchmarks/reports/cbs-pair-minima-20261010/README.md).
- [x] Séparer l'observation collecte/affectation et froid/partiel ; injecter le
  départage libre dans le raffinement, kernel unique et traces des formations
  conservées. [Cinq catégories et limites](test/benchmarks/reports/cbs-free-column-20261010/README.md).
- [ ] Consolider l'admission et le dimensionnement des caches et les helpers
  cohérents sous ARCH-001, avec ownership et contrats partagés. Une nouvelle
  classification géométrique des délais relatifs est une piste optionnelle si
  un coût produit borné mesuré la justifie, sans hypothèse d'intervalle monotone
  ni hausse des caps ; elle n'est plus une condition de clôture des huit cas.
- [x] Exposer un budget CBS temps/mémoire dynamique, défaut fixe conservé, parité et refus vérifiés ; [cinq catégories](test/benchmarks/reports/cbs-adaptive-budget-20261012/README.md).
- [x] Réduire les appels de clipping dans la pression partagée et qualifier le repli numérique, les anciens consommateurs et le temps contrôlé ; [boucles observées](test/benchmarks/reports/spatial-pressure-loops-20261012/README.md).
- [x] Réduire les calculs/appels de rangées en clearance, préserver les arrondis et le renouvellement du seuil ; [kernel et cinq catégories](test/benchmarks/reports/clearance-inline-row-kernel-20261013/README.md).
- [x] Réutiliser la dérivée brute pendant le sampling, préserver le repli de tangente et la courbure ; [cinq catégories](test/benchmarks/reports/trajectory-derivative-reuse-20261013/README.md).
- [x] Qualifier le périmètre livré CBS physique borné : huit catalogues à 24,
  192 arrivées, sécurité balayée, configuration et mémoire vérifiées ; 191 contrats
  dont 102 Studio, C++/C/Java et 21 anciens benchmarks dans le dernier lot.
  [Preuves](test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md).
  Les huit optimums exacts sont hors périmètre par décision utilisateur,
  leurs refus restent conservés ; modèles mixtes hors corpus et physique hôte
  restent des obligations distinctes. [Critères](docs/cbs_delivery_scope.md).
  CBS livré, ABI1.125 : budget fixe et croissance temps/mémoire sous configuration utilisateur ; palier borné facteur1,25 à1s/64Mio rejoué sur huit catalogues24,192 arrivées sûres. Décision utilisateur du14octobre : résolution des huit grands optimums exacts retirée des critères de clôture. Leurs refus au quota historique1M/4096/64Mio et lors des essais datés à1s/5s restent des limites documentées, avec les régressions conservées. Préparation séparée de la durée CBS, contrôle coopératif et physique hôte externe non qualifiée. Routage retenu : entrées et sorties compactées derrière le même contrat de données/projection pure, buffers au ledger, vues constantes, ordre/ownership/snapshots conservés, anciens stockages imbriqués retirés ; aucun réglage ou ABI ajouté. Dernier lot sortant : 3,049,893→766,987 allocations (−74.85%),562768–1688304 octets de routage retirés sur trois cartes, autres champs hors temps identiques. Chrono18.506→19.306s, contrôle19.853s : non-régression, aucun gain CPU global robuste revendiqué. Cinq catégories :45 variantes de publication/ordre/ownership/admission,GCC-Clang UBSan et522 observations identiques,191 contrats dont102 Studio/24 scènes,C++/C/Java-FFM/publication,Recast édité aller/retour,21 anciens contrats/comparatifs et192 arrivées passent dans ce périmètre. [Preuves actuelles et profils](test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md). [Contrat partagé et entrées](test/benchmarks/reports/incremental-packed-adjacency-20261014/README.md), [budget dynamique et limites](test/benchmarks/reports/cbs-adaptive-budget-20261012/README.md), [palier réaliste](test/benchmarks/reports/cbs-realistic-milestone-20261013/README.md). Périmètre de livraison CBS borné accepté et clos sur ces huit catalogues ; facteur et budgets restent choisis explicitement par l’utilisateur. Prochaine action PLAN-001 : reprendre les blocages locaux Ground de congestion/réservations, puis les autres chantiers dans l’ordre convenu. Les optimisations futures de préparation/recherche répondent à un coût produit mesuré, sans exiger l’épuisement de toutes les pistes ni un optimum exact sur ces huit cas ; préserver corpus édités aller/retour, anciens benchmarks et consommateurs Studio. Le diagnostic CBS daté attribue68,75% du travail aux deux bornes ; [attribution](test/benchmarks/reports/cbs-work-refresh-20261012/README.md). Critère de livraison : plans bornés certifiés sur le catalogue fini, sécurité, paramètres utilisateur, mémoire et non-régression dans le périmètre qualifié. Le mode exact reste public avec ses garanties conditionnelles et refus explicites ; aucun fallback silencieux, défaut, seuil ou ABI modifié. [Périmètre accepté](docs/cbs_delivery_scope.md). Les huit exacts ne deviennent pas des arrivées certifiées et leur retrait du périmètre ne démontre aucune impossibilité de calcul. PLAN-001/ARCH-001 restent ouverts, sans qualification globale des boucles, GPU ou autres familles.
  [Cinq catégories et limites](test/benchmarks/reports/cbs-lazy-support-selection-20261009/README.md). Limites :970613 contrôles sur un cas borné,coût/PMR
  parfois augmentés ;catalogue fini,pas toutes routes ni durée continue.
  Ground/capacités mixtes hors corpus,mémoire transversale,GPU et architecture
  globale restent ouverts. [Diagnostic et essais](docs/cbs_research_diagnosis.md).
- [x] Transporter le certificat radial dans la composition à routes fixes : contrat de valeur, admission partagée, substitutions et cinq catégories qualifiés ; agrégation toutes routes qualifiée séparément ; objectif canonique corrigé via preuve dyadique et encadrement, service d’enveloppes hors moteur.
  [Preuves et limites](test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md).

- [x] Agréger les enveloppes sur toutes les paires de routes admissibles : contrats de couverture/objectif, réduction des corners séparée, inconnus/refus et cinq catégories qualifiés ; service conservé hors moteur ; correction canonique qualifiée via preuve dyadique et encadrement.
  [Preuves et limites](test/benchmarks/reports/cbs-route-envelope-20261005/README.md).

- [x] Corriger les six dépassements de l’objectif canonique CBS et sélectionner explicitement l’arithmétique certifiée : preuves rationnelles, substitutions, anciens consommateurs, dix Studio et comparatifs contrôlés passent ; huit24 exacts restent refusés, hors critères de clôture.
  [Cinq catégories et limites](test/benchmarks/reports/cbs-certified-objective-20261005/README.md).

- [x] Aligner l'arrivée discrète sur le rayon final utilisateur sans sauter les préfixes
  de boucle ni les étapes intermédiaires : régression native rouge/verte, groupe à
  quatre 3/4→4/4, douze variantes sphériques permanentes et douze capsules sous
  certificat limité, 151 contrats/103 Studio, C/Java/Recast, benchmark contrôlé
  et 192 arrivées CBS bornées passent. Aucun réglage, quota ou ABI modifié.
  [Preuves et limites](test/benchmarks/reports/ground-arrival-region-20261014/README.md).
- [x] Certifier le raccord discret borné au segment actif après déplacement :
  même volume/repère, portée utilisateur, curseur conservé et aucune sonde ajoutée ;
  rouge/vert natif, trois échelles et cinq budgets, dix-huit variantes à huit
  agents protégées. Campagne sphérique17/36→29/36 ; capsules qualifiées ci-dessous,
  sans réussite antérieure perdue.152 contrats par union dont104 Studio,
  C/Java/Recast, benchmark contrôlé, deux profils et192 arrivées CBS bornées.
  Ce contrat ne garantit pas la sortie de toutes les congestions.
  [Preuves et limites](test/benchmarks/reports/ground-discrete-rejoin-20261014/README.md).
- [x] Corriger le déclencheur de reprise des corrections obliques reproduites : contrôle
  du cap sur le preview utilisateur et support du contrôleur, récupération partagée.
  18 variantes natives rouge/vert ; 155 contrats dont 107 Studio, C/Java et 24 scènes.
  Requêtes de test à buts distincts 33/54→48/54 sans perte ; garde de 18 variantes.
  [Contrat et limites](test/benchmarks/reports/ground-intent-continuation-20261015/README.md).
- [x] Livrer le placement terminal natif partagé, sans réécriture des buts dans les
  tests : mode `arrivalSubregions`, contrôle physique commun, ABI1.126 et parité
  Engine/C/Java/Studio. 1656 propositions géométriques,83 contrats dont18 Studio,
  19 simulations nouvelles,24 scènes,Recast/Java et192 arrivées CBS bornées.
  21 contrats et21 chronos contrôlés passent ; sept unités strictes,deux profils.
  [Cinq catégories et limites](test/benchmarks/reports/ground-arrival-subregions-20261015/README.md).
- [x] Exposer la cadence native de départ dans Studio, avec fenêtre en secondes,
  snapshots et migration1/2/3 sans élargissement.110Studio et baseline164,
  20replays dédiés,108audits,10unités strictes ; SDK/ABI inchangés.
  [Quatre catégories et limites](test/benchmarks/reports/studio-reservation-timing-20261015/README.md).
- [x] Profiler les refus Ground à seize et retirer le travail nul des potentiels
  dans le kernel partagé, sans nouveau stockage ni changement de départage.
  3072matrices/oracle,3840traces historiques,GCC/Clang ASan/UBSan ;
  77contrats dont13Studio,Recast/Java,21anciens contrats et comparatifs,
  192arrivées bornées.216audits,aucun succès perdu ;porte à seize sous5s :
  travail−7,46%,plan/états/mémoire identiques,chrono observé−0,91%.
  [Quatre catégories et profils](test/benchmarks/reports/assignment-zero-potentials-20261016/README.md).
- [x] Qualifier le placement réservé pour les capsules verticales égales sur Ground plat :
  37 scènes à huit, 296 arrivées par plateforme Windows/Linux, deux hauteurs,
  trois dynamiques, deux transformations et trois ordres ; fenêtres 10/20 s
  choisies dans les fixtures, recherche 1 s/64 Mio, observation jusqu’à 60 s.
  Six contrats Windows, contrôles négatifs et 74 relectures de l’oracle final ;
  aucun code natif, défaut, seuil ou ancien délai de test modifié.
  [Quatre catégories et limites](test/benchmarks/reports/ground-capsule-reservations-20261016/README.md).
- [x] Qualifier les combinaisons de capsules réservées des consommateurs publics :
  48 configurations sur sol plat à quatre, même CSV pour C++/C/Java Windows,
  192 arrivées par interface ; C++ Linux48/48,192arrivées supplémentaires.
  Empreintes Windows identiques ; quatre écarts Linux≤1,48µm mesurés, mêmes
  arrivées/pas/séparations.13contrats,FFM/publication,oracles GCC/Clang
  ASan/UBSan et deux unités strictes ; aucun algorithme ou défaut modifié.
  [Quatre catégories et limites](test/benchmarks/reports/ground-capsule-binding-parity-20261016/README.md).
- [x] Corriger le faux conservatisme des prévisions de capsules alignées :
  9/18→18/18 anciennes variantes et36/36 nouvelles, Windows et Linux ;
  formes observées, noyau continu partagé, quotas et réserve numérique conservés.
  69contrats Windows dont17Studio,37anciennes scènes réservées, C/Java
  FFM/publication, GCC/Clang ASan/UBSan ciblés ; 21 contrats/21comparatifs,
  deux scènes à travail constant et quatre profils CPU passent dans ce périmètre.
  [Cinq catégories et limites](test/benchmarks/reports/ground-intent-projection-20261016/README.md).
- [x] Distinguer attente finie et impasse sans effacer les refus :observation
  bornée explicite,sept scènes originales et112terminaisons sûres au repos,
  Windows/Linux ;36replays ordinaires conservent leurs29succès et leurs échecs,
  géométrie Windows identique. Seuils et quotas inchangés ;quatre profils CPU
  conservent les observations et compteurs.
  [Contrats,profils et limites](test/benchmarks/reports/ground-sphere-observation-20261016/README.md).
- [x] Qualifier les lissages publics2/3/9 explicitement choisis autour de l’îlot :
  108/108 variantes Windows et108/108 Linux,1296arrivées par plateforme ;
  8/16sphères,trois dynamiques,deux transformations,trois ordres. Les108paires
  de trajectoires et arrivées sont identiques ;prévisions≤110032octets/2Mio,
  seuil1,25s et1800pas conservés. Garde historique12,refus CLI et216rapports
  réencodés sans perte contrôlée ;aucun défaut ni algorithme natif modifié.
  [Cinq catégories et limites](test/benchmarks/reports/ground-sphere-smoothing-20261016/README.md).
- [x] Qualifier la porte et les flux opposés à huit sphères avec Catmull–Rom
  centripète explicitement choisi :36/36 scènes Windows et36/36 Linux,
  288arrivées par plateforme, trois dynamiques/deux poses/trois ordres ;
  régions, seuil1,25s,1800pas et quotas conservés. Cinq gardes CTest dont
  les12cas historiques, oracle et refus du producteur ; quatre profils CPU.
  À seize,12/36 seulement par plateforme :24échecs conservés, pas de clôture
  générale. [Quatre catégories et limites](test/benchmarks/reports/ground-topologies-20261016/README.md).
- [x] Isoler le placement terminal :quatre contrôles avec le reporter natif
  précédent,requêtes explicitement réparties dans les régions originales ;
  2/4→4/4,64arrivées,audits balayés conservés. Le recul expérimental ne gagne
  aucun verdict sur72replays et est retiré malgré67contrats/Java passants.
  Ce diagnostic ne livre pas encore un allocateur réactif. [Preuves et limites](test/benchmarks/reports/ground-terminal-diagnosis-20261016/README.md).
- [x] Partager et exposer le calcul de placement terminal hors Engine :contrat
  public C++/C/Java ABI1.127,vues readonly sans allocation,grille unique.
  4968propositions partagées,1656comparaisons bit-exactes/compiler,
  GCC/Clang ASan/UBSan ciblés,19contrats puis7gardes finales et FFM/publication.
  48configurations Engine Linux,19paires Studio réservées identiques hors temps,
  strict8C++/1C11 et profil sans perte/inconnu pour le service géométrique ;
  adaptateur réactif qualifié ci-dessous.
  La grille réactive historique reste disponible ; ses refus et ses essais de
  marge écartés sont conservés dans le
  [rapport antérieur](test/benchmarks/reports/ground-reactive-arrival-20261016/README.md).
- [x] Préparer une affectation de groupe native à coût minimal sur périmètre,
  exposée en C++/C/Java ABI 1.128 et sélectionnable dans Studio. Contrats statiques,
  dispatch immuable, kernel partagé et scratch O(n) admis ; défauts, quotas,
  régions et baseline de 164 entrées inchangés. 50 contrats distincts Windows
  (49/50 puis 9/9 ciblés), 50/50 Linux et FFM/publication ; 109/109 scènes et
  1 312 arrivées par plateforme, plus 12/12 capsules verticales et 144 arrivées.
  Deux refus résolus dans cette campagne, aucun succès perdu ; 103/109 traces
  exactes, six écarts ≤1,87 nm, mêmes arrivées/pas/refus ; 12 paires de capsules
  exactes. Onze unités strictes, fixture finale revue et GCC/Clang ASan/UBSan
  ciblés ; 21 contrats et 21 comparatifs individuellement qualifiés (contrôle
  inconclusif conservé), 21 binaires identiques, cinq profils sans perte signalée
  ni symbole inconnu et scratch de 9 784 octets à 64 participants. Mode désactivé
  par défaut ; progression universelle et orchestration physique hôte non certifiées.
  [Cinq catégories et limites](test/benchmarks/reports/ground-perimeter-arrival-20261017/README.md).
- [x] Refuser une reprise automatique indisponible sans la convertir en freinage
  silencieux :contrat privé de transition,8variantes Ground/Volume/ordre/échelle
  par plateforme ;48contrats Windows/48Linux, FFM/publication,strict2 et GCC/Clang
  ASan/UBSan ciblés. Occupation antérieure conservée,zéro mouvement ;freinages
  volontaires et reprises réalisables historiques conservés. Ce refus ne crée
  pas un nouvel horaire. [Cinq catégories et pistes écartées](test/benchmarks/reports/reservation-resume-20261017/README.md).
- [x] Corriger la reprise entre buts distincts proches : six anciens flux lents
  à quatre passent de 2/4 à 4/4 ; 18/18 replays Windows/Linux ; extension Linux
  54/54 navigations, 216 arrivées sur trois topologies, aucun succès perdu.
  76 contrats Windows, 63 Linux, FFM/publication, 21 contrats/21 comparatifs et
  quatre profils ; rayons, buts, défauts et quotas inchangés. Qualification des
  courbes 45/54 : neuf entrées ont deux plans courbes au lieu de quatre,
  mais arrivent toutes.
  [Cinq catégories et limites](test/benchmarks/reports/ground-nearby-arrivals-20261017/README.md).
- [x] Ranger le contrôleur commun des régions d’arrivée dans son sous-package
  propriétaire, avec header/implémentation uniques, consommateurs et CMake migrés ;
  garde7/7, deux compilateurs sur ancien SDK et11compositions Linux.
  [Périmètre et limites](test/benchmarks/reports/arrival-controller-package-20261017/README.md).
- [x] Comparer les événements et fins observées de deux cohortes identiques à
  horizon égal, sans confondre sécurité et progression. Le garde par participant
  interdit qu’un gain masque la perte d’un autre agent : deux contrôles rouges/verts,
  25 contrats Python Windows/Linux, quatre CTests Windows ; FFM/publication du
  lot natif antérieur conservés, pas de nouvelle campagne Java.
  Raffinement numérique rejeté : mode 9, 58→46 fins ; code natif antérieur
  conservé, sans nouveau défaut, marge réduite ou helper C++ inutilisé.
  [Capture, garde individuel et limites](test/benchmarks/reports/ground-stopping-choice-20261017/README.md).
- [x] Raffiner les détours après maintien collectif au repos exact, avec contrat
  distinct pour la disponibilité d’une direction et la validité de sa réentrée.
  72 variantes, GCC/Clang,84 contrats Windows uniques et FFM/publication,
  21 anciens contrats/comparatifs, quatre paires Linux64 et deux profils qualifiés.
  Mode1 :38→40 fins tardives,36 événements inchangés ; mode9 :38/58 conservés.
  Tous les verdicts restent failed, prévisions+35,2% au mode1, pic inchangé.
  Commentaires temps/espace explicites ; ni sortie universelle ni gain CPU.
  [Contrat, images et limites](test/benchmarks/reports/ground-deferred-detours-20261017/README.md).
- [x] Rejouer sans régénération les 27 scènes de la matrice historique sur deux
  SDK gelés :54 exécutions Linux,18/27 navigations par rôle,54 audits sûrs et
  27 gardes individuels passants à horizon égal ; aucune réussite perdue, neuf
  refus conservés. Pas de nouvelle qualification globale Windows/C/Java/GUI.
  [Scènes, images et limites](test/benchmarks/reports/ground-historical-matrix-20261017/README.md).
- [x] Éliminer le scan redondant du chemin immuable lors d’une capture de
  contrôleur : temps O(1+P+I)→O(1+I), stockage privé inchangé et états indépendants.
  Douze variantes par compilateur, 58 contrats Windows et FFM/publication,
  31 replays exacts hors chronométrage, 20/21 plafonds absolus et 21/21 comparatifs,
  trois tailles mesurées et profil CPU sous mêmes faits ; contrôles initiaux
  inconclusifs conservés, sanitaires ciblés partiels. Aucun gain CPU global
  ni résolution des refus de progression revendiqués. Streaming dépasse encore
  320 ms sur deux binaires identiques ; garde global refusé, REG-002 reste ouvert.
  [Coûts, commentaires et limites](test/benchmarks/reports/controller-shared-snapshot-20261017/README.md).
- [x] Respecter l’occupation stationnaire des intentions sans contrôleur à la
  détection et à la publication partagée : 72 variantes, deux contrôles directs,
  rouge/vert natif, GCC/Clang et sanitaires partiels, 58 contrats Windows puis
  quatre ciblés finaux avec FFM/publication ; 31 replays sûrs identiques hors temps.
  Un benchmark modifié remesuré, 20 preuves conservées par identité ; refus streaming
  inchangé. Sonde réelle sans dérive : trois contournements privés restent admis,
  trois autres restent non admis ; verdict original failed et guidance non intégrée.
  Aucun réglage/ABI changé, aucun gain CPU global ni progrès universel revendiqué.
  [Frontière partagée, preuves et limites](test/benchmarks/reports/stationary-intent-publication-20261017/README.md).
- [ ] Améliorer la progression réactive Ground et l’ordre d’accès au-delà
  de ce périmètre ; résoudre les neuf refus historiques conservés.
  Le diagnostic grille64/préparation3Mio à60s compte36 événements,40 fins
  observées au repos et24 non terminés après raffinement, alertes conservées. Le mode9
  explicite compte38 événements/58 fins/six non terminés. Trois prototypes
  régressifs rejetés, tous les verdicts restent en échec. Sonde native : six
  candidats géométriques contre les corps garés, trois contre tous figés ;
  guidance de cette sonde non intégrée. Le raffinement par intervalle est
  écarté : mode 9, 58→46 fins observées malgré un audit sûr. Le même état avant
  divergence est capturé : pas 467, quotas non épuisés. La reprise après changement
  du voisin régresse aussi (58→34 fins au mode 9), sans intégration. Le contrat de proposition géométrique de fin de cohorte au repos est livré
  C++/C/Java en ABI1.129 : régions originales, précision inchangée et grant
  explicite sur chaque endpoint généré ; cohorte complète, scratch O(n) admis,
  annulation/échéance et sorties sans préfixe sur refus. 36 variantes, quatre
  unités strictes, GCC/Clang/sanitaires ciblés, 27 contrats Windows et
  FFM/publication passent ; C11 direct Linux qualifié dans son périmètre.
  Trois continuations privées gardent64/64 et les traces/états du prototype de
  cohorte en4/2/2489pas supplémentaires, sous3600pas et3Mio explicites.
  Aucun fichier de barrières ni déplacement de voisin garé ; audits stricts
  passants, ledger final nul et verdicts initiaux failed conservés. La politique
  individuelle plus lente est écartée. Flamme finale à faits identiques sans
  perte ni symbole inconnu signalé ; essais refusé/perdu conservés, aucun gain
  CPU revendiqué. Défauts/baseline164 et contrôles physiques inchangés.
  La transaction Studio est livrée dans son périmètre borné : propriétaire explicite,
  permission désactivée par défaut, cohorte préparée par un placement initial validé,
  contrôles des sources/stamps et installation de groupe avant de vrais pas natifs.
  50 contrats Windows distincts, FFM/publication locale, GCC/Clang et sanitaires
  ciblés passent. Douze replays initiaux et douze transits par rôle sont validés ;
  capsules10/12 par rôle, deux configurations lentes refusées aussi sans permission,
 24 audits sûrs et aucune arrivée/fin individuelle perdue.
  Trois64 :58→64 et60→64 fins observées ;rotation26 inchangée. Quinze replays
  Windows/Linux sûrs, alertes et verdicts failed conservés ; aucun succès global
  ni physique hôte arbitraire n'est prétendu. Quatre benchmarks changés requalifiés,
 17identiques réutilisés ; plafond streaming toujours refusé. Flamme Studio
  courante sans perte/inconnu, faits identiques et aucun gain CPU global revendiqué.
  [Transaction, cinq catégories et limites](test/benchmarks/reports/studio-rested-retarget-20261018/README.md).
  Le remplacement terminal retient son terrain indépendamment ;anciens plans/courbes
  libérés après commit. Les observations d’évitement, les deux adaptateurs de formations
  et BodySupport retiennent aussi leurs oracles indépendamment, sans plafond RSS. Les quatre consommateurs de terrain identifiés sont découplés des plans sources ; 72 variantes et 50 contrats puis cinq contrôles finaux qualifient ce périmètre. Aucun gain CPU ni plafond RSS revendiqué. [Preuves et limites](test/benchmarks/reports/support-consumers-20261018/README.md).
  Contrôles publics propagés jusqu’au routeur retenu : refus sans préfixe, état
  réutilisable et trois familles CPU ;71 contrats Windows distincts,FFM/publication,
  GCC/Clang/sanitaires partiels,Recast édité aller/retour et21comparatifs qualifiés.
  Plafond streaming336,661ms>320conservé ;GPU matériel non qualifié et aucun gain
  CPU global revendiqué. [Contrats, cinq catégories et limites](test/benchmarks/reports/incremental-cooperative-20261018/README.md).
  Noyau de guidage stationnaire natif qualifié dans son périmètre privé : 216 variantes,32 contrats Windows/FFM/publication,GCC/Clang/sanitaires partiels,132392 enregistrements Recast identiques hors temps ;trois compositions privées64/64 en4/2/2489pas,ledgers finaux nuls. Reconstruction et certificat scalaire partagés,aucun nouveau réglage/ABI ;composition Studio qualifiée dans son périmètre borné ([Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md)). Support de remplacement Studio indépendant du plan source :45 variantes natives,64 publications répétées/128 remplacements,33 contrats Windows/FFM/publication,GCC/Clang et sanitaires partiels,strict4 ;anciens plans/courbes libérés et terrain valide. Trois continuations privées64/64 et faits JSON identiques. Les quatre consommateurs de terrain identifiés sont découplés des plans sources ; 72 variantes et 50 contrats puis cinq contrôles finaux qualifient ce périmètre. Aucun gain CPU ni plafond RSS revendiqué. [Preuves et limites](test/benchmarks/reports/support-consumers-20261018/README.md). Composition Studio qualifiée dans son périmètre borné ([Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md)). [Contrat et limites](test/benchmarks/reports/plan-support-ownership-20261018/README.md). [Cinq catégories et limites](test/benchmarks/reports/ground-guidance-kernel-20261018/README.md).

  - [x] Exposer le proposant stationnaire natif sous contrat public C++/C/Java,
    sans recopier la recherche. ABI1.130, 216 variantes natives et 72 cas C/Java,
    288 points identiques bit à bit ; refus, annulation, callbacks et mémoire admise.
    Qualification initiale Windows 51 contrats puis dix ciblés/FFM/publication et contrôles
    finaux d’includes/fixture ; GCC/Clang et sanitaires partiels, C Linux compilé
    seulement dans ce lot initial. Aucun mouvement ou résultat d’arrivée revendiqué par cette API.
    [Contrat public, cinq catégories et limites](test/benchmarks/reports/stationary-guidance-public-20261018/README.md).

  - [x] Qualifier cette entrée en C ABI/FFM Linux x86_64 : 50 contrats initiaux
    passants et cinq ciblés finaux, FFM/publication ; 72 cas/288 points identiques
    bit à bit sur les quatre ports C/Java Windows/Linux. Deux timeouts du garde
    conservés ; mutations isolées, audit réel et fraîcheur vérifiés sans relever
    le délai. Aucun mouvement Studio qualifié par ce lot.
    [Cinq catégories et limites](test/benchmarks/reports/stationary-guidance-linux-20261018/README.md).

  - [x] Séparer la préparation des plans de la transaction Studio existante :
    port privé injecté, configuration par valeur, staging/ledger et gardes
    conservés. Neuf contrats Windows, GCC/Clang et sanitaires partiels,
    12 configurations rejouées et comparatif aligné passent ; propriétaire
    +8octets, enregistrement préparé inchangé. Aucun guidage hors région livré.
    [Cinq catégories et limites](test/benchmarks/reports/arrival-plan-preparation-20261018/README.md).

  Le garde de frontières Studio repasse sous son délai30s inchangé sur WSL :
  CTest9,19s,31 contrats Linux et29 Windows (deux liens indisponibles).
  [Preuves ciblées et limites](test/benchmarks/reports/studio-boundary-resolution-20261018/README.md).

  - [x] Composer la guidance stationnaire dans Studio sous permission distincte,
    avec refus avant freinage, préparation admise et publication de groupe.
    84 replays Windows et 12 rôles Linux ; 48 variantes, refus et révocations
    finales, neuf contrats finaux par plateforme, GCC/Clang et sanitaires partiels.
    Fins mode1 original40→64, inversé33→44, rotation25→44 ; alertes natives
    et verdicts failed conservés. Les deux refus lents historiques restent présents.
    [Composition Studio, cinq catégories et limites](test/benchmarks/reports/studio-stationary-guidance-20261018/README.md)

  Freinage sans cible visible corrigé dans le noyau partagé : 72 variantes avec préfixe consommé et 18 anciens cas de bordure ; 61 contrats par plateforme, Java FFM/publication locale, GCC/Clang et sanitaires partiels passent. Douze grands replays conservent tous leurs faits natifs ; deux benchmarks modifiés remesurés passent, 19 identiques conservent leurs preuves datées. L'essai privé de relance reste exclu après deux régressions individuelles ; aucun réglage, budget ni ABI changé. [Freinage, cinq catégories et limites](test/benchmarks/reports/ground-occupation-recovery-20261018/README.md) [Passages finis déjà livrés](test/benchmarks/reports/stationary-narrow-passages-20261018/README.md).

  La composition de démarrage placement/réservations est livrée dans son périmètre
  fini : deux placements et quatre modes, 16 cohortes de quatre par plateforme ;
  64 arrivées Windows et 64 Linux dans leurs places, 25 856 contrôles de tubes
  par plateforme. Quatre reprises de catalogue supplémentaires par plateforme
  terminent leurs 16 acteurs, avec 6 472 checks de pas et les corps arrivés immobiles.
  Le catalogue conserve la région active et sa précision ; les
  permissions de remplacement dynamique restent refusées sous réservation.
  Contrats initiaux77 puis consommateurs finaux15 par plateforme, FFM/publication
  et trois unités strictes passent ; noyau, ABI et défauts inchangés.
  [Composition, cinq catégories et limites](test/benchmarks/reports/ground-initial-reservations-20261018/README.md).
  Détours Ground : neuf replays sûrs par plateforme Windows/Linux, 96/96 arrivées
  et 82 296 checks natifs des tubes chacune ; 79 contrats et Java/publication
  par plateforme, 21 benchmarks validés et quatre profils sans perte/inconnu. Le service natif compose des propositions finies en conservant filtre,
  coûts, source et budgets cumulés. Trois grilles à seize refusent à 1M contrôles ;
  les six cas à 64 restent refusés. [Détours et limites](test/benchmarks/reports/ground-policy-detours-20261018/README.md).
  Contacts continus intégrés : points/temps et deux rayons primitifs, 10 787 cas
  rationnels sans écart et 120 000 tangences sans perte. 105 contrats Windows et
  105 Linux, FFM/publication ; 18 scènes Ground, 96 arrivées et 82 296 checks de
  tubes par plateforme, 27 rapports identiques hors CPU ; huit catalogues CBS
  bornés et 192 arrivées par plateforme. Deux benchmarks modifiés requalifiés,
  19 identiques, quatre comparatifs réels et quatre profils passants. Préparation
  +1,4 à +4,3 % sous les gardes conservés ; aucune accélération revendiquée.
  [Cinq catégories et limites](test/benchmarks/reports/continuous-contacts-20261018/README.md).
  Lecture logique sous contrat de valeur empruntée intégrée : 105 contrats et
  FFM/publication par plateforme ; 27 rapports Ground hors CPU, huit catalogues
  bornés et audits conservés. 21 entrées de benchmarks (20 identiques, une
  requalifiée), quatre préparations contrôlées et quatre profils passent.
  [Contrat et limites](test/benchmarks/reports/logical-point-read-20261018/README.md).
  Prévisions ordinaires compactes qualifiées Engine/Studio : records20octets,
  mêmes primitives/points logiques, admission PMR et pic ancien/nouveau.
  Préparation périmétrique16 :2838080→2583488octets (−8,97%), index+8octets.
  Après105contrats initiaux puis29consommateurs,31contrats finaux et
  FFM/publication passent par plateforme. Par plateforme :18Ground/96arrivées,
  82296checks de tubes,27rapports ne changeant que sur deux compteurs audités,
  huit catalogues bornés/192arrivées sûres.21benchmarks :19identiques, deux
  remesurés ; quatre comparatifs réels et quatre profils passants. Aucun gain
  CPU global revendiqué ; modèles/actions bruts et mémoire transversale partiels.
  [Contrats, mesures et limites](test/benchmarks/reports/owned-forecast-points-20261018/README.md).
  Lecture de position partagée qualifiée sans courbure inutilisée dans la projection : 107
  contrats Windows et 107 Linux, FFM/publication, 425280 échantillons complets identiques bit
  à bit et 288000 lectures partielles vérifiées. Par plateforme, 27 rapports Ground identiques
  hors temps, tous compteurs mémoire inclus, 96 arrivées et 82296 checks de tubes ; huit
  catalogues bornés/192 arrivées conservés. Les 21 anciens contrats/comparatifs sur clients
  recompilés, quatre mesures réelles, quatre profils et sanitaires ciblés passent. [Contrat,
  mesures et limites](test/benchmarks/reports/trajectory-position-read-20261019/README.md).
  Refus de préparation des trois grilles à 64 attribués au quota logique de points : prévision
  suivante ramenée à 136/638/110 pas, pic admis inférieur à 4 Mo sous 64 Mio, aucun état CBS.
  Les 18 rapports initiaux restent identiques hors temps ; les périmètres à 64 refusent au
  placement et les grilles à 16 au quota de travail CBS. [Trace, contrats et
  limites](test/benchmarks/reports/catalogue-point-admission-20261019/README.md). Détours après refus ordinaire noPath corrigés sous le contrat existant :54 variantes
  natives,107 contrats par plateforme et FFM/publication,21 contrats/comparatifs et quatre
  profils sans perte/inconnu. Les24 capsules conservent20 navigations et24 audits sûrs par
  plateforme, sans arrivée perdue ; les27 rapports Ground sont identiques hors temps,96
  arrivées/82296 tubes et huit catalogues bornés/192 arrivées conservés. Quatre observations
  après alerte atteignent32 états terminaux, tous dans les régions courantes, avec28
  événements d’arrivée et quatre verdicts failed conservés. Le coin dédié n’est rejoué qu’en
  C++ ; sa parité spécifique C/Java reste sous ARCH-001/PLAN-001. [Contrats, diagnostics et
  limites](test/benchmarks/reports/ground-terrain-detours-20261019/README.md). Arrondi cinématique corrigé sous la même borne exacte, identité du pas publié conservée : 150 variantes, oracle rationnel GCC/Clang 116 362 cas sans écart,109 contrats par plateforme et FFM/publication passent. Les24 capsules gardent20 navigations/24 audits sûrs et les quatre échecs lents ; refus numériques et temporisés supprimés dans ces quatre cas. Ground conserve96 arrivées/82 296 checks de tubes par plateforme ;12/27 rapports changent sur la géométrie et trois mesures dynamiques, écart maximal 0,279 mm par coordonnée, autres faits/coûts/ressources identiques. Huit catalogues bornés/192 arrivées,21 contrats/comparatifs et quatre profils passent ;32 fins tardives/28 événements conservés, sans succès perdu ni gain CPU global revendiqué. [Arrondi, contrats et limites](test/benchmarks/reports/kinematic-affine-rounding-20261019/README.md). Diagnostic séparé : les quatre identités lentes exécutent l’évitement local, sans CBS ; deux catalogues explicitement coordonnés sont indépendamment prouvés sans solution dans leur fenêtre de départ de 1,67 s. Le prototype coopératif à six directions passe les24 capsules Linux/192 arrivées, sans perte historique ; capture seule20/24, directions alternées18/24 avec16arrivées perdues. Prototype antérieur, remplacé par le lot coopératif qualifié ci-dessous. [Causes, ablations et limites](test/benchmarks/reports/ground-queue-causality-20261019/README.md). Propriétaire des captures extrait :110 contrats Windows et110 Linux, FFM/publication, 16 frontières mémoire exactes conservées et 48 rapports capsules identiques hors temps ; 21 contrats/comparatifs protégés passent après reprise ciblée d’un résultat inconclusif conservé. La variante privée à deux captures tardives garde 24/24 capsules Linux/192 arrivées. Les trois anciens refus au pas601 sont conservés dans le [diagnostic des captures](test/benchmarks/reports/intent-controller-capture-20261019/README.md). Réponse réactive partielle corrigée sous un contrat pur commun, sans réglage ajouté :432 variantes,111 contrats par plateforme puis quatre finaux,FFM/publication,18/18 scènes proches et72 arrivées par plateforme ; trois anciens flux passent au pas599. Les24 capsules gardent20 navigations/24 audits sûrs, quatre refus lents au pas582 et aucun succès perdu. Ground garde27 rapports identiques hors CPU à sa référence par plateforme,96 arrivées/82296 tubes ; huit catalogues bornés/192 arrivées conservés. Les21 contrats/comparatifs et quatre profils passent, sans gain CPU global revendiqué. Les écarts multiplateformes Ground et la parité spécifique des432 variantes C/Java restent ouverts. [Contrat, cinq catégories et limites](test/benchmarks/reports/ground-reactive-response-20261019/README.md). Coopération locale intégrée après admission du groupe ordinaire complet : journal des conflits initiaux, deux captures sources tardives par paire, certification commune et remplacement atomique ; un partenaire fixe ou sans capture ne supprime plus les essais suivants. 88 scénarios transactionnels, 113 contrats Windows et 113 Linux avec FFM/publication ; par plateforme, 24/24 capsules historiques et 192 arrivées (quatre anciens refus lents résolus), 36/36 capsules maintenues et 288 arrivées, 48/48 variantes sur trois cartes et 288 arrivées sans succès individuel perdu. 32 frontières mémoire inchangées ; Ground conserve 27 rapports hors CPU, 96 arrivées et 82 296 contrôles de tubes, ainsi que huit catalogues CBS bornés/192 arrivées par plateforme. Ce périmètre fini ne prouve ni progression universelle ni gain CPU global ; la coopération relève de l’évitement local, sans recherche CBS supplémentaire. [Transaction, cinq catégories et limites](test/benchmarks/reports/ground-cooperative-transaction-20261019/README.md). Grands flux rejoués sur le lot livré d74fbc0f : 27 scènes Linux/54 exécutions sûres, 18/27 navigations par rôle et 18 succès préservés, neuf refus maintenus. Diagnostic distinct à 1800 pas sur le passage inversé : 24 arrivées/26 fins observées contre 27/27, mais quatre arrivées et cinq fins individuelles perdues ; garde de progression rouge, verdicts failed conservés. Réservations désactivées et aucun épuisement local de quota dans les neuf refus. [Contre-exemple, quatre catégories et limites](test/benchmarks/reports/ground-historical-cooperation-20261019/README.md). Ablation privée confirmée : retirer uniquement l’étape coopérative, en gardant journal et services partagés, retrouve tous les faits natifs par acteur du parent hors CPU et ses 24 arrivées/26 fins ; le groupe reste failed. [Causalité isolée et limites](test/benchmarks/reports/ground-cooperation-order-ablation-20261019/README.md). Entrée du rollout préservée sous contrat privé partagé : mode restauré avant moniteur/curseurs, O(1) sans allocation ni mémoire retenue ajoutée. 104 scénarios natifs, 32 frontières de quota identiques, 113 contrats Windows et 113 Linux avec Java/FFM/publication ; par plateforme, 108 replays/768 arrivées et Ground 27 rapports hors CPU/96 arrivées/82 296 contrôles de tubes conservés, plus huit catalogues CBS bornés/192 arrivées. Les 21 contrats/comparatifs et quatre profils sans perte/inconnu passent, sans gain CPU global revendiqué. [Cinq catégories et limites](test/benchmarks/reports/ground-rollout-input-20261019/README.md). Les critères locaux de vitesse/checkpoint restent non qualifiés comme correction générale ; restauration totale exclue après pertes individuelles. [Contre-exemples](test/benchmarks/reports/ground-cooperation-merit-20261019/README.md). Pic de préparation après admission partielle corrigé : régression rouge sur référence, cinq contrats Windows et cinq Linux, quatre variantes de stockage par plateforme ; 18 refus initiaux conservent tous leurs faits hors CPU sauf deux pics corrigés. Audit : six premières alertes avant toute arrivée, trois après 18–23 ; guidance jamais exécutée dans les 18 activations refusées. Témoin géométrique compact vérifié sur 162 variantes ; la déduplication privée des snapshots ne suffit pas au plafond inchangé. [Cinq catégories, refus et limites](test/benchmarks/reports/ground-recovery-capabilities-20261019/README.md). Observations Studio allégées après préparation : samples de corridor bruts libérés, points/topologie/diagnostics et plans complets indépendants conservés ; préparation32 −16,48 à −17,51 %, heap Massif sur deux scènes environ −4 %. Trois contre-flux64 avec placement explicitement activé admettent64 routes sous2Mio, pic1805312octets ; leurs replays1800pas restent sûrs mais failed. Par plateforme :108 replays/768arrivées, Ground96arrivées/82296tubes et huit catalogues bornés/192arrivées préservés, écarts limités aux baisses de mémoire prévues ; bindings/FFM/publication et corpus Recast édité/inversé passent. [Cinq catégories, mesures et refus](test/benchmarks/reports/ground-route-observation-20261019/README.md). Aucun gain CPU global ni passage global Studio annoncé. Prime Studio requalifiée : l’assertion confondait calcul à froid et prévision conservée ; décision/statuts et états physiques vérifiés séparément,16 paires/32 mutations et huit contrats par plateforme. [Contrat et limites](test/benchmarks/reports/studio-prime-decision-20261019/README.md). Attente Studio à échéance choisie par le propriétaire : stopping passe en62,70s Windows/38,83s Linux sous180s, neuf contrats par plateforme ; 14 anciens rapports complets identiques hors durées, profil CPU final sans perte/inconnu. [Complétion et limites](test/benchmarks/reports/studio-intent-completion-20261019/README.md). Aucun algorithme, défaut ou budget natif modifié ; pas de qualification globale Studio. Le prototype compact privé reste exclu ; le témoin à rayon0,2 ne prouve pas la faisabilité des six grands groupes réels à rayon0,3. Guidance : routage indépendant explicitement choisi sous `arrival_placement.guidance_routing`, omission/null compatible, capture fine source conservée ; schéma5 et migration de cadence4 préservés. Treize contrats ciblés puis deux renforcés passent par plateforme, desktop Windows et six contrôles GUI stricts passent ; sept contrôles stricts sur huit, complexité31>25 du codec de formations reproduite sur référence et conservée. Par plateforme :108 replays/768arrivées,27 rapports Ground/96arrivées et huit catalogues bornés/192arrivées inchangés hors durées et numéro de schéma. Six demandes héritées et six indépendantes sûres : retour23→44fins, mélange28→43, aucune réussite individuelle perdue ; tous les grands verdicts restent failed. Noyau/ABI/défauts/plafonds inchangés, aucun gain CPU global ni passage GUI interactif revendiqué. [Contrats, cinq catégories et limites](test/benchmarks/reports/studio-guidance-routing-20261019/README.md). Observation native prolongée sous les mêmes plafonds : six replays sûrs par plateforme, préfixes individuels et premières alertes conservés, rapports Windows/Linux identiques hors durées. Avec finalisation explicite, aller64fins au pas1677 et retour64au pas1840 (30,67s) ; les 20 non-terminaux à30s au retour n'étaient pas tous bloqués. Mélange à60s :46fins/18actifs stalled/15hors région. Les16acteurs au repos ont chacun une proposition spatiale native, sans certificat collectif. Profil49Hz sans perte/inconnu : prévision d'arrêt65,9% inclusifs, amélioration par paire23,4%, sans gain CPU revendiqué ; essai99Hz avec pertes exclu. [Diagnostic, cinq catégories et limites](test/benchmarks/reports/ground-guidance-dependencies-20261019/README.md). Transaction atomique généralisée sous contrat emprunté commun : 72 variantes de sous-groupes, 84 appels historiques par paire identiques bit à bit, quatre revues strictes et sanitaires ciblés passants. Par plateforme : 41 contrats consommateurs et Java/publication, 108 replays/768 arrivées, 27 rapports Ground/96 arrivées, huit catalogues bornés/192 arrivées et six grands replays/124 événements conservés hors durées. Vingt exécutables de benchmarks identiques et avoidance requalifié sous les gardes conservés ; profil49Hz sans perte/inconnu, aucun gain CPU revendiqué. Ce socle ne choisit aucun nouveau mouvement collectif et ne clôt aucun refus. [Contrat, cinq catégories et limites](test/benchmarks/reports/intent-subgroup-transaction-20261019/README.md). Diagnostic privé de coordination : partenaires libres ou seulement stalled résolvent le mélange mais régressent sur l'aller ; variantes exclues. Une phase ouverte au blocage collectif puis conservée donne64 terminaux sur aller/retour/mélange (1677/1840/1849pas), événements et premières alertes préservés, trois audits sûrs et observateur natif64au repos dans les régions d'origine. Profil49Hz sans perte/inconnu, aucune qualification CPU comparative. Montage Linux mono-monde avec état statique explicitement exclu du produit. [Ablations, cinq catégories et limites](test/benchmarks/reports/ground-subgroup-coordination-20261019/README.md). La phase possédée candidate et la recherche de dépendances sont retirées des sources après qualification étendue rouge : six grands replays sûrs par plateforme, trois finalisations64/64, mais le mélange sans finalisation passe46→58terminaux en perdant une ancienne fin individuelle ; la restriction aux partenaires stalled perd sept fins et reste exclue. 108replays/768arrivées,27rapports Ground/96arrivées et huit catalogues bornés/192arrivées sont conservés par plateforme, hors durées et huit octets de contexte audités ; contrats ciblés/41consommateurs/Java et revues strictes passent dans ce périmètre candidat, sans autoriser son intégration. Instantané natif : cible fine libre mais route restante traversant un corps garé, deux jeux voisins d'environ0,133mm ; le mérite de projection locale ne prouve pas l'accessibilité restante. [Contre-exemple, retrait et limites](test/benchmarks/reports/ground-owned-recovery-20261019/README.md). Prochaine action : prouver un détour faisable autour des occupations fixes sur l'instantané, puis qualifier une réparation de route sous contrats partagés de requête/exécution ; préserver les corps garés, régions, permissions, plafonds et réussites individuelles, sans nouvel ajustement de commandes par identité de scène. Respecter la tentative de guidance unique par propriétaire, sans relance aveugle ni renouvellement caché de budget. Préserver corps garés, réussites individuelles, ordres et plafonds. Les neuf refus locaux restent ouverts ; PLAN-001/ARCH-001 restent partiels. La parité dédiée des scénarios coopératifs publics reste à qualifier sous ARCH-001/PLAN-001.
  La suppression affine avant délai est exclue après contre-exemple natif à0,15s ;
  les séries de bits sont exclues pour leur coût de lecture. Le plat passe le
  microbenchmark ; l'intégration ordinaire est qualifiée ci-dessus. Conserver les
  quotas logiques, les observations/annulations par pas et les ancres d’arrivée.
  [Cinq catégories et limites](test/benchmarks/reports/forecast-representation-20261018/README.md).
  [Diagnostic](test/benchmarks/reports/forecast-storage-contact-20261018/README.md). Le diagnostic antérieur
  et ses refus restent conservés dans leur rapport. Les previews
  privés de 64 routes fixes restent refusés. Le réarmement local
  reste exclu après les pertes individuelles documentées dans l’[étude native](test/benchmarks/reports/ground-occupation-divergence-20261018/README.md).
  Préserver repos exact, quotas cumulatifs, réussites, cibles et précisions.
  Les quatre identités lentes des capsules restent à intégrer et qualifier ; leurs passages coopératifs privés ne les clôturent pas. Les graphes finis de coins et passages restent incomplets, et les
  coûts/directions cinématiques non représentés sont refusés avant freinage.
  Parité des orchestrations physiques hôtes, corps mixtes/inclinés et autres domaines
  restent ouverts ; construction contrainte explicite et rétention Engine distinctes.
  [Contrat de cohorte, cinq catégories et limites](test/benchmarks/reports/ground-rested-arrivals-20261018/README.md).
  Registre des559exports C aligné sur l’entrée déjà livrée, quatre gardes de
  frontière passent ; garde exact ajouté aux scopes bindings/rested-arrivals.
  [Identité ABI](test/benchmarks/reports/rested-arrival-export-20261018/README.md).
  [Correctif mémoire et limites](test/benchmarks/reports/memory-ledger-callbacks-20261018/README.md).
  [Composition native privée, quatre catégories et limites](test/benchmarks/reports/ground-guidance-composition-20261018/README.md). [Capture et limites](test/benchmarks/reports/ground-stopping-choice-20261017/README.md).
  [Accès spatiaux et limites](test/benchmarks/reports/ground-route-access-20261017/README.md). Reprendre ensuite
  les grands flux face à face à seize ; étendre le placement de groupe aux
  routes d’accès aux places occupées. Les résultats datés 29/36 et 109/109
  portent sur des campagnes/configurations distinctes, à conserver. Les
  constantes de projection restent sous ARCH-001/KIN-001. Le rétrécissement
  systématique du rayon est rejeté, aucune boule pré-projection imposée aux
  routes Ground ordinaires ; contre-exemples et production antérieure retenus
  dans le [diagnostic](test/benchmarks/reports/ground-arrival-contract-diagnosis-20261017/README.md).
  Dernière campagne historique des réservations :40/54 sous fenêtre historique,42/54 sous5s ;
  grands refus à seize conservés, pas de nouveau quota ni qualification globale.
  Parité C/Java des topologies Studio à huit, corps inclinés/mixtes,
  axes disjoints dans l’oracle Studio et physique hôte encore à qualifier.
  [Diagnostic d’accès et compteurs](test/benchmarks/reports/ground-crowd-access-20261017/README.md), [Qualification courante](test/benchmarks/reports/ground-intent-projection-20261016/README.md), [limites des campagnes antérieures](test/benchmarks/reports/ground-intent-continuation-20261015/README.md).
- [ ] Réduire les arrêts de réorganisation, notamment le retour Volume à
  28 agents (104,65 s simulées). Les huit variantes 20/28 arrivent mais ne
  prouvent pas une navigation fluide. Conserver les capacités et quotas.
  [Mesures](test/benchmarks/reports/formation-budget-20261002/README.md).

Les combinaisons physiques, charges incrémentales, formations mixtes et limites
GPU sont détaillées dans [PLAN-001](#planification-avancee), sans second journal
chronologique. Les succès historiques restent dans leurs rapports versionnés.

## 1. Priorité immédiate — résoudre les défauts reproduits

### Algorithmes de lissage et approche des actions — KIN-001

- [x] Corriger le refus à 580 pas de l’escalier inversé : prévision physique
  partagée avec les modes optimisés, quatre replays initial/édité et aller/retour
  réussis aux mêmes quotas. Java FFM et six contrats de bindings passent.
  [Preuve et limites](test/benchmarks/reports/motion-support-forecast-20261002/README.md).
- [x] Corriger le contre-exemple d’escalier tourné/translaté à vitesse maximale :
  projection continue commune, extension `editor-support-forecast-generality`
  9/9 aux mêmes scènes, quotas et tolérances. Les prototypes rejetés restent
  conservés. [Preuves](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
- [x] Résoudre l’arrivée Recast incomplète au budget de 1 800 pas : les deux
  corpus rejouent chacun 32 cas, avant/après édition et aller/retour ; vitesse
  et accélération sont nulles à l'arrivée, quotas et certificats inchangés.
  [Preuves](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
  La formation Java sur route composite passe après utilisation
  de son endpoint natif ([preuve](test/benchmarks/reports/java-formation-endpoint-20261002/README.md)).

- [ ] Assurer la continuité dynamique entre déplacement, lancement et réception d'une action : le runner réinitialise encore la vitesse à la réception ; les contacts et la conservation de l'élan restent à traiter. Étendre les mesures de fluidité aux transitions Recast et aux contraintes d'avoidance.

### Divergence streaming / monolithique

- [ ] Déterminer si l'échec vient du stade coarse, des coutures/portails, de la sélection du corridor ou d'une différence d'intégration.
- [ ] Corriger le défaut établi et transformer le cas en régression ; ne pas remplacer silencieusement le streaming par un build monolithique en production.
- [ ] Comparer existence, validité, actions et longueur du trajet streamé/monolithique après raffinement, puis après édition locale.
- [ ] Établir le support des points de jonction hors des plages de corridor adjacentes et distinguer arrondis et projections. L’audit strict passe de 1 330/280 973 à 2 110/281 877 points refusés après conservation des endpoints distincts ; les deux captures sont conservées, sans tolérance élargie.
- [ ] Fermer les autres configurations de coutures avec actions et les routes supplémentaires/différences d'actions du corpus. Les contrôles d'identité et de support ne prouvent pas la validité corporelle de toute la route ni l'exécution physique ; voir STREAM-001 dans `debt.md`.

## 2. MotionPlan, suivi naturel et exécution réelle

### Port, fluidité et atelier — EDIT-001 / KIN-001

- [ ] Réduire les deux constructions de maillage détaillé du port, mesurer les très gros imports et permettre l'annulation ; la copie de géométrie reste synchrone.
- [ ] Proposer dans l'éditeur les transitions automatiques entre marche et vol avec décollage/atterrissage ; le programme choisit actuellement un domaine autorisé.
- [ ] Terminer la preuve globale de code inutilisé avec toutes les configurations : CLion absent, Cppcheck conserve des limites de parsing et des candidats d'API/dépendances. Le helper de tests sans appel et l'ancien mode global sont supprimés ; ce nettoyage ne certifie pas zéro code mort.
- [ ] Étendre les mesures de fluidité au-delà du catalogue : actions, contraintes dynamiques d'avoidance et simulation physique complète. Les budgets de durée et les contrôles de contact ne constituent pas une preuve universelle de trajectoire optimale.
- [ ] Fermer la non-régression historique de ce lot : 89 contrats fonctionnels par version passent, mais streaming dépasse 320 ms et les routes strictes changent après réparation des arrondis. Conserver le refus et examiner les captures/mesures, sans modifier les seuils.
- [ ] Auditer la certification Ground sur tout le corridor sélectionné, y compris les unions de snapshots, les coutures, les étages et les dégagements supplémentaires.
- [ ] Vérifier la continuité de tangente des spans ordinaires ; mesurer les ruptures, courbures et à-coups au lieu de juger uniquement le statut de succès.
- [ ] Vérifier que le curseur ne saute aucune action, ne reboucle pas sur un segment proche et progresse correctement sur les chemins qui se croisent.
- [ ] Valider le look-ahead sur virages serrés, faible vitesse, arrêt, reprise et changements de segment ; il ne doit pas provoquer de raccourci hors corridor.
- [ ] Vérifier les enveloppes de vitesse, accélération, freinage et jerk avec les limites réelles de l'agent, sans arrêt superflu à chaque waypoint.
- [ ] Requalifier puis corriger les refus du corpus réservé du 24 septembre : 20 refus au premier mouvement et 35 routes avec transitions ; ce relevé historique compte 41/96 arrivées, sans refus en cours de route ([preuve](test/benchmarks/reports/motion-prediction-20260924/README.md)), puis fermer les lacunes d'atterrissage de KIN-001 : support physique, gabarits non sphériques, observation fraîche et mutations du monde après publication.
- [ ] Vérifier toute la chaîne des sauts Ground jusqu’à Engine/C/Java ; ne pas confondre les tests du helper balistique C++ avec cette chaîne.
- [ ] Tester les routes multi-providers et multi-actions dans les deux sens, les transitions sans déplacement, les annulations et les nouvelles destinations pendant une action.
- [ ] Définir puis implémenter le contrat corporel de Surface : rayon positif, support, plis, bords, trous et `captureMotionConstraint` retenu/révisionné (SURF-001).
- [ ] Valider le suivi Surface et Volume jusqu'à Engine/C/Java sans annoncer une certification de corps à partir d'un simple point-agent.

## 3. Corridors et visualisation fidèles

- [ ] Vérifier dans l’éditeur que corridor, route source, courbe affichée et action appartiennent à la même requête/génération.
- [ ] Vérifier le rafraîchissement du visuel après replanification, mutation, raffinement et changement de segment ; retirer les anciens snapshots au bon moment.
- [ ] Vérifier la fidélité géométrique des cordes d'affichage sur les virages étroits : les échantillons natifs ne certifient pas automatiquement chaque corde dessinée.
- [ ] Distinguer clairement courbe certifiée, fallback discret et connexion d'action ; ne pas dessiner un arc physique sans données natives correspondantes.
- [ ] Couvrir les niveaux de détail, preview sans mouvement, annulation et troncature avec absence de jonction artificielle entre spans.
- [ ] Mesurer coût de capture, allocations et coût de rendu sur les grandes routes ; utiliser un transport bulk si les appels d'échantillonnage individuels deviennent dominants.
- [ ] Vérifier que le budget visuel ne dégrade jamais le plan exécuté et que les rapports restent exploitables sous troncature.

## 4. Engine, C et Java — contrats complets et responsabilités

- [x] Déclarer le propriétaire du transport CBS Java et ses six packages
  consommateurs ; garder les frontières inverses, 13 tests d’audit, 7 CTest
  bindings et Java FFM/publication locale passent.
  [Trois catégories](test/benchmarks/reports/java-cbs-transport-20261009/README.md).
- [ ] Compléter l'inventaire sémantique des fonctions publiques C++ → C → Java à partir de la [matrice existante](docs/extensibility_audit.md) : configuration, régions, agents, requêtes, MotionPlan, actions, corridors, diagnostics et budgets. Les 551 entrées et 51 configurations du garde déclaratif ne prouvent pas toute la couverture comportementale.
- [ ] Fermer les écarts réels de cette matrice et leurs tests de layout, ownership, fermeture, exceptions, annulation et durée de vie des snapshots.
- [ ] Décider explicitement de l'exposition du générateur balistique avec son oracle complet ; ne pas exposer un helper partiellement sûr comme une garantie d'exécution.
- [ ] Vérifier que les bindings transportent les contrats sans refaire recherche, fitting, progression, déviation ou replanification générique.
  - [ ] Requêtes Engine asynchrones, annulation et résultat périmé.
  - [ ] Vérifier la réparation incrémentale et le recalcul automatique après édition locale, avec validité et réutilisation du préfixe/suffixe retenu ; comparer au recalcul complet.
  - [ ] Ordonnancement build/query unifié, priorités autour des agents et absence de famine.
  - [ ] LOD superposés : choix selon l'agent, changement de LOD et validité des caches.
  - [ ] Streaming hiérarchique longue distance et continuité lors du chargement/déchargement.
  - [ ] Obstacles temporairement immobiles : insertion, déplacement, retrait et reconstruction Ground cohérente.
  - [ ] Multi-waypoints jusqu'à C/Java, remplacement et annulation sans résurrection de destinations.

## 5. Architecture, configuration et suppression de dette

- [x] Migrer les identités propriétaires C++/C/plugins, CMake, Java/Maven et
  Studio vers RGN ; conserver les IDs numériques intégrés et la lecture des
  archives. SDK installé C++/C/plugin, 12 contrats de frontière, Java/publication
  locale et outillage Linux (119 exécutés, trois ignorés) validés.
  [Périmètre exact et refus](test/benchmarks/reports/rgn-identity-20261002/README.md).
- [x] Qualifier le lot RGN et suivi physique sur Linux Clang 22 Release :
  build complet, 375/375 fonctionnels, Java FFM/Javadoc/publication locale et
  campagne séparée 21/21 contrats de benchmark. GCC 13 valide seulement
  l'objet contrôleur modifié. [Preuves](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
- [ ] Qualifier la comparaison temporelle et les autres configurations : le
  framework antérieur s'arrête sur sa référence (369/373) ; son streaming
  363,485 ms > 320 reste conservé. Un passage récent ne clôt pas ce refus.
  [Comparatif arrêté et mesures](test/benchmarks/reports/numeric-default-format-20261002/README.md).
  Windows natif, macOS, Vulkan et laboratoire ne sont pas qualifiés par ce lot.
  Les captures, dépendances et Foxglove sont préservés.

- [x] Corriger le refus GCC 13 Release d’ajout des knots de bord, sans suppression
  de warning ; module mouvement compilé et sept contrats Clang/Java FFM validés
  ([preuve](test/benchmarks/reports/trajectory-gcc-portability-20261002/README.md)).
- [x] Réserver les qualifications de types Java aux imports : 33 usages
  corrigés, conventions impératives, contrôle automatique et Java FFM/Javadoc/
  publication locale validés ([preuve](test/benchmarks/reports/java-import-style-20261002/README.md)).
- [x] Corriger le retour optional du mode prioritaire sans conversion intermédiaire :
  lint strict propre, 10/35 et Java, catalogues et garde contrôlé rejoués ;
  [preuve locale](test/benchmarks/reports/prepared-optional-return-20261003/README.md).
- [x] Documenter les douze contrats publics manquants :garde182 en-têtes/15
  stratégies Windows/Linux,36 flux C++20/macros identiques Clang/GCC Linux-Windows,
  feedback docs ;commentaires uniquement, sans qualification statique globale.
  [Trois catégories](test/benchmarks/reports/public-header-contracts-20261007/README.md).
- [x] Expliciter l’initialisation de la prévision terminale : quatre diagnostics GCC
  reproduits puis corrigés sur le propriétaire original ; objet optimisé identique.
  [Preuve ciblée](test/benchmarks/reports/terminal-preview-defaults-20261018/README.md). Aucun scan global déduit.
- [ ] Requalifier les 21 diagnostics sur 16 unités du scan global du 11 septembre
  (LINT-002) sur le commit repris ; les scans ciblés propres ne sont pas un scan
  global actuel. [Diagnostic](debt.md#lint-002).
- [x] Réparer le masquage du paramètre de preview CBS dans le transport C :
  compilation GCC13 Release refusée avant, acceptée après avec les flags CMake
  stricts, sans scan global. [Preuve](test/benchmarks/reports/ffi-gcc-portability-20261009/native_api_cbs.md).
- [x] Réparer les conversions enum/uint32 des flags compute C : GCC13 Release
  strict refuse avant et accepte après ; aucune valeur de bit changée ni
  qualification GPU matérielle. [Preuve](test/benchmarks/reports/ffi-gcc-portability-20261009/native_api_compute.md).
- [x] Réparer les masquages de callbacks du mouvement piloté, de la publication
  préparée et du playback historique : trois unités GCC13 Release refusées avant,
  acceptées après, mêmes arguments et assertions. [Preuve](test/benchmarks/reports/ffi-gcc-portability-20261009/borrowed_callbacks.md).
- [x] Vérifier la présence des plans empruntés dans quatre fixtures historiques :
  accès commun, objets GCC13 optimisés rouges/verts, 36 contrats natifs coordination
  passants sans changer leurs assertions. [Preuve](test/benchmarks/reports/ffi-gcc-portability-20261009/fixture_plans.md).
- [x] Distinguer l'état initial du test API C piloté de ses paramètres de
  callbacks : GCC13 strict rouge/vert et rejeu natif coordination.
  [Preuve](test/benchmarks/reports/ffi-gcc-portability-20261009/driven_initial.md).
- [ ] Corriger la disponibilité de l'index Codebase Memory et qualifier ses
  relations C++ heuristiques (TOOL-001) ; ne pas en déduire l'absence de code mort
  ou de duplication. [Reproduction](debt.md#tool-001).

- [ ] Appliquer le [mandat permanent de revue](CODE_REVIEW.md) (ARCH-001) : corriger l'architecture des lots actifs, cartographier les contrats/dépendances du projet entier, migrer par tranches validées et automatiser les gardes. Document rédigé le 29 septembre ; conformité globale non démontrée.
  Le cycle de vie du contrôleur est séparé du calcul : sept méthodes déplacées,
  15 corps inchangés et reconfiguration CMake restaurée sous la limite600 inchangée.
  [Cycle de vie et garde CMake](test/benchmarks/reports/controller-lifecycle-build-20261018/README.md). Aucun point de progression Ground clos par cette extraction.
  - [x] Centraliser les cinq défauts du follower et la fabrique Java d’arrivée ; préserver les choix utilisateur. [Défauts du follower sous contrat](test/benchmarks/reports/follower-config-source-20261012/README.md).
  - [ ] Migrer les préréglages/fallbacks Studio et classer les coefficients techniques de suivi sous leurs contrats ; appliquer l’interdiction du hard coding métier sans élargir le baseline pour accepter de nouveaux réglages manuels.
- [ ] Terminer les frontières Studio restantes (autres responsabilités de session et consommateurs de commandes), puis vérifier chaque famille de fonctionnalités. Composition de reconstruction, admission des agents, commandes de sélection/édition découplées d’Application, contrôleurs de viewport, backend graphique propriétaire, caméra et recettes de rendu, jobs de préparation, construction de navigation, chargement/édition de scène, publication corporelle, contrôle coopératif technique et étapes d’exécution Engine sont désormais séparés et validés ; ne pas les réimplémenter. Les autres responsabilités de session et l’audit global restent ouverts. [Carte des frameworks et helpers](docs/frameworks.md).
- [ ] Poursuivre les extractions de stratégies identifiées par l'[audit transversal](docs/algorithm_strategies.md) : partitions Ground, orchestration des frames Studio et unités des modèles physiques. Conserver contrats partagés, IDs C/Java, budgets, persistance et validations comportementales ; steering, courbes, optimiseurs, dispositions de formation et dispatch de recherche sont désormais séparés.
- [x] Rejouer les anciens lots sur Linux x86_64 Clang 22 Release : build complet,
  379/379 fonctionnels (dont saut Studio), 21/21 benchmarks, 142 tests d'outillage
  exécutés / trois ignorés et Java/publication locale réussis. Les 396 anciens
  tests et leurs timeouts sont conservés ; quatre tests ajoutés, 400/400 actuels.
  Les deux catalogues à 12 arrivent ; les deux refus à 24 restent au million.
  Ce périmètre ferme la reprise globale Linux, pas les anomalies d'horloge,
  l'ancien ARM64 137/140 ou les autres configurations sous REG-002.
  [Rejeu, comparaison et limites](test/benchmarks/reports/historical-replay-20261003/README.md).
- [ ] Auditer les chemins de production qui reconstruiraient encore tout le monde ou un Engine par requête ; garder le monolithique comme oracle de test.
- [ ] Finir l'audit des valeurs de politique : budgets, subdivisions, réparations, coutures, batches et tolérances configurables ; laisser locales les constantes mathématiques et de format.
- [x] Rendre le contrôle numérique indépendant du formatage sans modifier les
  valeurs : 181 en-têtes aux tokens identiques, 168 déclarations complètes,
  16 régressions, deux contrats intégrés et outillage Linux validés
  ([preuve et limites](test/benchmarks/reports/numeric-default-format-20261002/README.md)).
- [ ] Remplacer le vocabulaire fermé de `NavSemantic` par des identités extensibles et des règles de composition déterministes, sans allocation par expansion (SEM-001).
- [ ] Migrer les consommateurs C++/C/Java et tester catégories personnalisées, combinaisons, restrictions, priorités, coûts et limites de ressources.
- [ ] Lire et traiter le résultat complet du linter sur le périmètre first-party, pas seulement les fichiers du dernier patch ; justifier toute suppression ciblée.
- [ ] Documenter chaque stratégie dans le code propriétaire : invariant, coût, borne, hypothèses et condition de fallback.

## 6. Budget mémoire transversal et low-memory

- [x] Admettre explicitement la construction contrainte native sans confondre
  son quota avec la rétention Engine :45variantes, refus source/fitting, plans
  simultanés, derniers alias et exceptions hôtes ; GCC/Clang/strict/sanitaires
  partiels,22contrats Windows et Java/publication. Trois continuations privées
  64/64 conservent leurs pas/états sous3Mio partagés pour graphes et plans.
  Captures/télémétrie, API directe C/Java et transaction de guidance restent
  hors qualification ; aucune borne RSS ni clôture de la guidance.
  [Cinq catégories et limites](test/benchmarks/reports/constrained-plan-construction-20261018/README.md).
- [x] Conserver le ledger choisi quand un callback libère/remplace le handle
  appelant dans `MotionPlan::buildRoute` et `NavigationTrajectory::build` :
  36 contrôles natifs rouge/vert, conservation des charges et libération du
  dernier alias ; GCC/Clang, sanitaires partiels, 22 contrats Windows et
  FFM/publication, quatre consommateurs Linux, 31 replays sûrs identiques.
  Quatre benchmarks modifiés passent, 17 preuves conservées par identité ;
  plafond absolu streaming toujours refusé. Quatre profils et commentaires
  O(1) d’ownership, sans gain CPU ni admission mémoire globale revendiqués.
  [Cinq catégories, essai rejeté et limites](test/benchmarks/reports/memory-ledger-callbacks-20261018/README.md).
- [x] Compacter les records privés de préparation des arrivées Studio :
  1 125 760→1 094 272 octets à32 ; quatre variantes de quotas/poses/ordres,
  refus à un octet sous le pic et14 paires de rapports conservés. Stockage
  O(n + P) inchangé, constante réduite ;2 profils, strict et sanitizers
  ciblés, consommateurs Windows/Linux et chrono contrôlé qualifient ce lot.
  Le64 au quota omis2Mio reste refusé ; pas de borne RSS, de gain CPU ni
  de clôture de l’admission transversale PUB-001.
  [Cinq catégories et refus conservés](test/benchmarks/reports/ground-arrival-staging-20261017/README.md).
- [ ] Cartographier allocations persistantes, scratch, copies et générations simultanées par pipeline ; distinguer payload admis et mémoire totale du processus.
- [ ] Admettre le scratch profond de publication/reconstruction Volume et le chevauchement de ses générations ; ne pas le confondre avec les ensembles de voxels des propriétaires.
- [ ] Fermer l'admission des préparations/reconstructions Volume et Ground restantes, y compris le chevauchement ancien/nouveau et les propriétaires différés.
- [ ] Auditer les caches de clearance, la sélection temporaire des volumes, le post-processing, les résultats/batches et les copies sous mutation concurrente.
- [ ] Auditer les allocations imbriquées et les getters/retours publics encore hors couverture ; tenir compte des objets et control blocks, pas seulement des tableaux principaux.
- [ ] Définir et mesurer séparément la mémoire Java : captures, conversions, snapshots visuels, rapports et files de résultats.
- [ ] Prouver l'éviction sous pression, le maintien des entrées actives et la libération après fermeture des dernières vues, y compris après destruction de l'Engine.
- [ ] Vérifier les refus de budget et leur rollback sur les chemins nouvellement couverts, sans repartir dans un audit illimité de tous les cas d'OOM au détriment du produit.
- [ ] Mesurer le pic réel sur streaming prolongé, plusieurs agents, éditions répétées et millions de triangles ; expliciter l'écart entre budget contractuel et RSS/working set.

## 7. Algorithmes et performances mesurées

La boucle de développement garde les sorties/cache de projet Gradle avec
chaque build natif ; l’override utilisateur et le cache de dépendances de l’hôte
sont conservés. Ce correctif d’amorçage ne qualifie pas les performances natives.
[Contrats et limites](test/benchmarks/reports/gradle-default-isolation-20261018/README.md).

- [ ] Vérifier l'état réel du full build SVO Morton/radix prévu ; conserver les réparations incrémentales et comparer les résultats sur le même corpus.
- [ ] Vérifier binning spatial, buffers réutilisés, rejet par révision/hash et travail limité aux tuiles sales, sans éliminer de géométrie nécessaire.
- [ ] Auditer les prédicats topologiques sensibles aux epsilon ; introduire le repli adaptatif/exact là où une reproduction le justifie.
- [ ] Actualiser les benchmarks Ground, Surface, SVO/vol, multi-domain et avoidance ; chaque scénario vérifie aussi la validité et les fonctionnalités du résultat.
- [ ] Ajouter/maintenir scènes de millions de triangles, longues distances, coutures, canopée, diagonales, goulets, LOD, éditions locales et foules.
- [ ] Séparer capture → normalisation → rasterisation → régions → contours → polymesh → detail mesh → links → query → corridor → MotionPlan → publication.
- [ ] Mesurer p50/p95/p99, débit, allocations, octets copiés, mémoire persistante et pic scratch sur une machine/configuration identifiée, avec cold/warm/dirty séparés.
- [ ] Vérifier zéro rebuild sur monde inchangé et travail proportionnel à la zone modifiée sur le chemin dirty.
- [ ] Démontrer les cibles de `strat.md` sur les scénarios définis : dirty-tile < 20 ms p95, query locale < 2 ms p95, MotionPlan < 1 ms p95.
- [ ] Mesurer explicitement l'objectif 250 000 triangles / pipeline < 20 ms ; ne pas confondre cache hit, temps de requête et premier build complet.
- [ ] Publier octets/m² Ground, octets/nœud SVO, octets/route et pic global ; inclure la durée de vie des snapshots retenus.
- [ ] Reprendre les flamegraphs sur les goulets mesurés, vérifier avant/après à fonctionnalités égales et committer les gains avec `[TICKET-ID] perf(flamegraph): <amélioration> <gain mesuré> et cause`, selon [convention.md](convention.md).
- [ ] Établir une horloge de référence fiable pour cette machine avant d'attribuer les pics streaming à l'ordonnancement, au CPU ou à la virtualisation. Ne pas soustraire directement les temps CPU/écoulé observés ni appliquer un facteur de correction de 9 % ; la divergence ne prouve pas la cause des pics.
- [ ] Ajouter des seuils de régression appropriés aux machines de référence ; un schéma de benchmark valide n'est pas une preuve de performance. REG-002 conserve un refus sur deux binaires identiques puis des contrôles conformes, sans assouplissement : caractériser la stabilité des mesures, [preuve](test/benchmarks/reports/morton-lut/README.md).
- [x] Préserver la précision des gardes de ressources (REG-002) : comparaison
  décimale exacte, hausse d'une unité au-delà de 2^53 refusée. Les métriques
  fonctionnelles conservent déjà leur texte exact. Régression rouge puis suite
  d'outillage 145 recensés / 142 exécutés / trois ignorés ; 52 logs CBS rejoués.
  [Preuves](test/benchmarks/reports/resource-integer-guard-20261003/README.md).

## 8. Conditions de clôture de l'objectif

- [ ] Chaque report exploitable possède un rejeu déterministe ; les défauts corrigés ont une régression minimisée et versionnée.
- [ ] La matrice de scénarios couvre déterminisme, diagonales, descentes, escaliers, chunks, coutures, LOD, révisions, actions et destinations mobiles.
- [ ] Les tests vérifient qualité du chemin et exécution, pas seulement `SUCCESS` : sortie de corridor, boucles, demi-tours, actions, vitesse et progression.
- [ ] Rejouer les suites natives complète/minimale, Windows/Linux, les contrôles ABI/C/Java sur le commit final applicable.
- [ ] Vérifier format, lint complet, documentation, frontières d'architecture et tests mémoire/concurrence appropriés aux changements.
- [ ] Réactiver/valider les gates CI quand le quota le permet ; distinguer impossibilité d'exécuter la CI et échec réel du code.
- [ ] Supprimer les chemins remplacés, fermer les dettes prouvées résolues et conserver explicitement toute limite restante.
- [ ] Committer tous les lots validés et vérifier l'état Git final ; ne pas inclure accidentellement logs, rapports volumineux ou outils générés.
- [ ] Réaliser l'audit final exigence par exigence. Ne déclarer l'objectif terminé que lorsque toutes ses obligations sont démontrées, sans revendication non mesurée de supériorité sur Mercuna/Nav3D.

## Règle de suivi

Mettre à jour les entrées existantes, sans préfixer des journaux de lots. Retirer
une action terminée uniquement avec une preuve correspondant à son périmètre.
Conserver les tests, rapports négatifs et références dans leurs propriétaires ;
Git conserve les anciens états. Ne pas convertir les cases en taux de maturité.

## Éditeur de bureau — EDIT-001

- [x] Rejouer les 102 tests Studio enregistrés et les 24 scènes du catalogue :
  JUnit exact, qualité/quotas/refus historiques conservés, cinq catégories.
  [Preuves et limites](test/benchmarks/reports/studio-full-suite-20261013/README.md). Aucun contrôle GUI interactif ni
  qualification des huit grands optimums exacts.

- [x] Séparer l'adaptateur du panneau CBS des valeurs de vue isolées ; anciens
  header/source retirés, garde inchangée, desktop strict compilé, Studio22,
  injections24 et CBS22. Aucune nouvelle capture interactive ni clôture globale.
  [Preuves](test/benchmarks/reports/studio-cbs-panel-boundary-20261009/README.md).

- [x] Distinguer refus d’acteur et erreur d’import/préparation ; huit admissions
  build/import Ground/Volume et ordre inverse, reprises historiques, Windows6,
  Linux7 et launcher réel3/3. Deux captures inspectées et refus initiaux conservés.
  [Preuves](test/benchmarks/reports/studio-actor-import-20261005/README.md).

- [x] Restaurer la compilation desktop GCC13 x86_64 Release utilisée par
  `tools/editor/run.ps1` et vérifier le vrai lancement/capture ; aucun warning
  désactivé. Coordination35/Java/publication, incrémental22 et CBS/Recast18
  passent ; neuf unités natives strictes. [Preuves](test/benchmarks/reports/studio-gcc-launch-20261005/README.md). Deux refus GCC historiques des fixtures CBS corrigés (copie de boucle et masquage du membre mémoire), rouge/vert conservé, trois layouts et capacité3, CTest de domaine et launcher3/captures inspectées ; seuils inchangés. [Preuve GCC actuelle](test/benchmarks/reports/cbs-fixture-portability-20261006/README.md). Quatre contextes historiques de fixtures CBS corrigés par alias de types de callbacks :12 refus GCC13 Linux reproduits puis corrigés,Clang avant/après et revue stricte inchangée ;CBS/Studio16/16 Windows et16/16 Linux Release. Source de production inchangée,aucun scan global actuel. [Types de callbacks, quatre catégories](test/benchmarks/reports/cbs-callback-type-portability-20261008/README.md).

- [x] Conserver le témoin natif de conflit catalogue dans l'admission Studio
  pour essayer les affectations autorisées ; régression rouge avant, quatre cas
  Ground/Volume aller/retour verts après. Douze scènes sur quatre terrains et
  catalogue 24/24 passent ; huit refus des graphes fins Volume au quota sont
  vérifiés séparément. [Preuves](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
- [ ] Qualifier les graphes fins de ces grands volumes avec un budget adapté
  explicitement, puis mesurer mémoire et coût ; le lot ordinaire Volume ne
  démontre pas leur capacité au plafond de 65 536 nœuds.
- [ ] Reproduire ou qualifier l'échec intermittent Windows de remplacement de
  `permission-roundtrip.json` ; le diagnostic a été enrichi, mais la cause
  initiale n'est pas établie. [Preuve](test/benchmarks/reports/scene-save-diagnostic-20260918/README.md).

- [ ] Raccorder streaming/chunks et hiérarchie détaillée, physique/actions et obstacles mobiles.
- [ ] Reprendre les télémétries et scénarios physiques du laboratoire dans l'éditeur ; les exports JSON/NDJSON existent et [Rerun est retiré](test/benchmarks/reports/rerun-removal-20260914/README.md).
- [ ] Raccorder réponse aux contacts et support physique, reconnaissance des prises et dégagement des départs de chute ; élargir le filtre pour rechercher les alternatives autorisées et l'inspection des télémétries physiques.
- [ ] Exécuter la matrice macOS et préparer des distributions autonomes pour chaque PC.
- [ ] Accélérer le picking et valider l'UX sur très grands imports. Import et construction sont déjà asynchrones via `SceneJob` ; coût de copie et annulation restent dans le lot port ci-dessus. [Preuves](test/benchmarks/reports/port-navigation-20260915/README.md).

<a id="planification-avancee"></a>

## Planification avancée — PLAN-001, demande du 21 septembre 2026

- [ ] Raccorder les lots aux requêtes groupées Engine et aux contrôles/rapports de l'éditeur ; mesurer le débit selon la taille des lots et le nombre de workers. Le quota actuel ne garantit pas la mémoire de pointe du backend.
- [ ] Raccorder les leases automatiques des corridors, le cache de build Ground et les contrôles/persistance éditeur à la résidence ; vérifier priorité, anticipation, coût de reconstruction et éviction sous budgets sur ces consommateurs, puis mesurer débit et allocations sous pression prolongée. Les coûts de reconstruction restent fournis par l'hôte.
- [ ] Étendre les actions réservées aux combinaisons de capacités et échecs hôtes encore non couvertes ; conserver la physique de contact selon le modèle fourni. Interruption personnalisée, reprise, approches obliques du véhicule et arbitrage avec actions sont livrés C++/C/Java et Studio ; supprimer ces anciennes absences ne clôt pas la couverture universelle. [Preuves](test/benchmarks/reports/physical-actions-20260929/README.md).
- [ ] Compléter les mesures physiques de foule et les postes mémoire hors buffers retenus. La capture étendue à 96³ passe sous 512 Mio, avant/après édition, avec stockage exact des arêtes ; [preuves](test/benchmarks/reports/fine-volume-storage-20261001/README.md). La capture 8³/32³/64³ est mesurée avant/après édition avec topologie inchangée, budgets et libération contrôlés (gain médian 19–26 %) ; [preuves](test/benchmarks/reports/fine-volume-capture-20260929/README.md). Les lots de 1 à 256 requêtes sont comparés sur les deux corpus Recast (10 784 demandes, mêmes succès/refus que la recherche ordinaire) ; les topologies sont désormais partagées, avec une copie O(V) : 0,341 Mo au lieu de 17,20 Mo sur Dungeon Volume. Le budget partagé des publications et états de solveur est raccordé C++/C/Java et Studio (ABI 1.113, [preuves](test/benchmarks/reports/retained-routing-budget-20260928/README.md)). [Mesures](test/benchmarks/reports/retained-load-20260928/README.md). La réparation entre reconstructions Studio est raccordée par copies indépendantes (ABI 1.112). Volume/Ground sont raccordés à LPA*/D* Lite, Engine et Studio ; Surface est raccordé à Engine selon son contrat de point avec captures immuables, corps/politiques et chaînes C++/C/Java (ABI 1.111). La première capture reste une énumération bornée de tous les voxels adressables ; les grands volumes fins et les postes mémoire hors buffers retenus restent ouverts (PUB-001). [Preuves](test/benchmarks/reports/fine-volume-routing-20260928/README.md).
- [ ] Étendre les mesures physiques des flow fields aux grandes foules et réduire le coût des prévisions froides. Capture/calcul/admission et suspension de frame Studio sont livrés en ABI 1.120 : huit replays sont identiques frame par frame au headless, avec 50 prévisions ultérieures différées, annulation et une seule publication du temps simulé. Les polls UI ne recalculent pas les commandes ; capture et certificat final restent sur le propriétaire. [Preuves Studio](test/benchmarks/reports/studio-intent-step-20260929/README.md). La régression temporelle avoidance est corrigée sur Windows ARM64, sous le plafond historique inchangé ; [preuves de performance](test/benchmarks/reports/avoidance-pair-borrow-20260929/README.md).
- [ ] Couvrir les capacités mixtes des formations avec tiers mobiles et réduire les ralentissements de réorganisation. Les trois refus Volume de la matrice 24/32 sont corrigés : **8/8**, mêmes scènes, budgets et corps ; la grille finale est restaurée et les cinq traces antérieures inchangées. L'ancienne capture grossière passe également son exécution complète. Les huit grands cas sont dans le garde `formation-scale`. [Preuves](test/benchmarks/reports/formation-support-20261001/README.md). Conserver les anciens contre-exemples ; cela ne prouve pas toutes les combinaisons d'actions/modèles ni les foules locales.
- [ ] Étendre CBS physique aux grands groupes et capacités mixtes au-delà du corpus validé, avec mesure de mémoire et coût. Les catalogues à 128 participants passent sous 4 Mio grâce aux matrices immuables partagées ; cela ne remplace pas leur exécution dans un même passage ([preuves](test/benchmarks/reports/cbs-shared-constraints-20261001/README.md)). Les alternatives géométriques, domaines relatifs et quotas communs sont livrés ; les huit catalogues Recast à 2/4/8/16 membres passent, y compris les anciennes limites Undulating, dans les deux sens avant/après édition. Les oracles exhaustifs portent sur les catalogues finis fournis, pas sur tous les chemins possibles. [Preuves](test/benchmarks/reports/physical-cbs-relative-domains-20260929/README.md).
- [ ] Définir puis livrer la découpe géométrique dynamique des arêtes/polygones : topologie, rayons, générations et réversibilité ; distinguer carving, raccourcis et marge de confort.
- [ ] Étendre et valider le backend GPU sur des charges justifiant les transferts et sur les plateformes visées. Le backend Vulkan de calcul de champs en lots est livré avec parité CPU, limites et refus explicites C++/C/Java/Studio ; Adreno ARM64 testé, sans gain actuel. Construction de terrain et réparation incrémentale restent CPU ; ne pas présenter ce backend comme leur accélération. [Mesures](test/benchmarks/reports/gpu-compute-20260928/README.md).

## Observation SDK sans locomotion — ARCH-001

- [ ] Si ce mode est exposé dans Studio, raccorder contrôle, persistance, rapport
  et headless au même contrat ; aucune case GUI n’est livrée par le lot SDK.
