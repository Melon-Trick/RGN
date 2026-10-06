# Travail restant — RGN

État du **6 octobre 2026**. La migration RGN dispose d’une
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
- [ ] Résoudre les deux catalogues CBS Volume à 24 agents refusés à
  1 000 000 contrôles ; état courant 371/198 admissions, huit refus avec variantes
  ordre/transformation/corps, sans preuve d’impossibilité. Les deux 12 arrivent
  avec les mêmes routes/coûts et moins de mémoire. Diagnostic isolé exact sur
  dix scènes : 36 cas / 72 ledgers, 12/12 appels sur les originaux 24 permettent
  un retrait à partir du scalaire déjà lu, perdu par le raccourci. Ces compteurs
  ne prédisent aucune économie. Transmission essayée puis rejetée : 80 contrats,
  cinq anciens consommateurs, dix replays fonctionnels, trois pics mémoire en
  hausse (+2 800/+5 416/+13 088 octets), aucun 24 résolu. Aucun candidat intégré.
  Bandes mesurées sur dix replays exacts, 36 cas / 72 ledgers : 1 462/2 792
  requêtes radiales couvertes sur les originaux 24, sorties sûres 22/17, zéro
  contradiction ; aucun gain prédit. Consultation payée rejetée : 263 160
  affectations, contrat historique et cinq consommateurs passent ; dix replays
  fonctionnels conformes, mais contrôles des 12 en hausse et trois pics mémoire
  augmentés de 40/1 464/5 416 octets. Aucun candidat intégré ni seuil modifié.
  Coûts/cache séparés et validés sans changement de comportement. Diagnostic sur
  dix scènes avec un observateur de cache réel, 32 cas / 64 ledgers : 70/44
  misses après minima complets déjà publiés sur les originaux 24, aucun gain
  prédit. Adresse sur masque complet intégrée et validée dans le lot ci-dessus.
  Attribution avant ce lot, HEAD 8efaeb19 : comparaisons d’index 301 394/473 973,
  30,14 %/47,40 % ; dix replays exacts, 24 cas d’admission réelle/isolation,
  sans gain CPU revendiqué. Subdivision temporelle rejetée : deux 12 +1,67 %/
  +3,07 % de contrôles, aucun 24 résolu ; 5 184 cas exacts par deux politiques,
  cinq anciens consommateurs et dix replays, aucun seuil modifié. Corpus non
  uniforme commun conservé (5 184 cas), CBS 11/11 et lint strict. Réduction à
  fenêtre commune intégrée avec cache privé compact dans le lot ci-dessus.
  Charges exactes courantes : comparaison/descentes 278 967/446 339,
  27,90 %/44,63 %, dix replays exacts et 50 ledgers d’admission/isolation.
  Premier tick séparé et précision corrigée dans le lot ci-dessus. Deux témoins
  rejetés : entrée +19,85 %/+81,21 % de contrôles sur les 12 ; centré −318/−205
  mais +5 368 octets sur le retour transformé. Deux fois 5 184 contrats,
  817 344 racines exactes, cinq consommateurs et dix scènes, aucun 24 résolu.
  Main : 5 184 témoins et 144 préfixes budget/annulation, CBS 11/11, lint strict.
  Provenance positive mesurée sur dix replays exacts : 142 494/149 806 charges,
  29 629/14 650 bits nouveaux, 6 369/10 259 lus au moins une fois,
  22 426/3 311 évincés sans lecture sur les originaux 24. 72 traces cache/
  admission/PMR exactes, attribution vivante/isolation, 146 ledgers ; aucun gain
  prédit. Admission par observation essayée sous contrat puis rejetée : deux 12
  +6 035/+5 021 contrôles, quatre pics en hausse, aucun 24 résolu ; deux fois
  76 368 requêtes physiques, cinq consommateurs/dix scènes fonctionnelles.
  Main conserve 75 336 requêtes sans anticipation, CBS 11/11 et lint strict.
  Premier lot de porteur certifié : int16 si cap ≤ 32 767, sinon int64, un choix dans
  la composition et noyaux/indexation int64 partagés, même ordre/refus/ownership.
  2 688 insertions nouvelles/252 cas larges/2 016 préfixes/56 admissions PMR ;
  anciens tests conservés. Deux domaines substitués, cinq consommateurs, CBS11,
  Recast18, coordination35/Java/publication et lint strict3 passent.
  Dix Studio exacts avec dix pics réduits : 24 originaux 5 465 800/5 303 632
  octets, toujours refusés au million avec 371/198 états. Huit catalogues et
  navigation-engine contrôlés passent ; pas de gain CPU. 20/21 absolus par
  identité des 19 binaires inchangés, streaming en échec/inconclusif conservé.
  Matching/certification/mutations séparés sous contrats, stratégie et composition
  isolées ; domaine dépendant d’une politique injectée. 1 728 traces anciennes
  exactes, deux substitutions144/1440 et24 PMR/libérations ; CBS11/Recast18/
  coordination35/Java/lint3, cinq consommateurs et dix Studio strictement exacts.
  Traversée cohésive22 hors du domaine, adaptateur sans complexité positive
  signalée. Huit catalogues/navigation-engine contrôlés conformes, aucun gain CPU.
  Deux bornes globales sur contraintes fermées rejetées : chacune13 692 cas
  exhaustifs/4 440 renforcements, cinq consommateurs et dix Studio fonctionnels.
  Calcul simplifié12 −195/+621 contrôles ; huit24 toujours refusés, zéro arrivée.
  Main garde les régressions de propagation sur trois porteurs (3 ×3 423 cas,
  3 ×35 951 préfixes) et du double comptage3+3>5 ; CBS11 et lint3 passent.
  Production bit-identique, campagnes élargies/Java/benchmarks inchangées
  rattachées par identité ; aucun nouveau gain CPU ou mode public.
  Admission avant clone intégrée sous contrat pur/vue immuable :144 rouge/vert,
  deux politiques2520/20160 ; anciennes charges et parents immuables conservés.
  CBS11/Recast18/coordination35/Java, cinq consommateurs et dix Studio passent.
  Quatre pics baissent496/496/1856/1856 octets, six égaux ; contrôles/états exacts.
  Huit catalogues/navigation-engine contrôlés passent, aucun gain CPU ;20/21
  absolus par identité, streaming toujours en échec/inconclusif. Huit24 refusés.
  Certification des bandes sous contrat séparé, politique propriétaire et
  composition centrale ; cache/PMR/publication chez l’orchestrateur.
  Ancien/natif/substitution :216 configurations,20 952 demandes/41 904
  vérifications de référence/198 préfixes chacun, traces exactes. Régression
  physique[-2,2]/[14,18], départ8 sûr : hull invalide rejeté.
  CBS11/Recast18/coordination35/Java, cinq anciens consommateurs et dix Studio
  passent ; travail/états/scratch exacts. Huit catalogues/navigation-engine
  contrôlés passent ;20/21 absolus conservés, streaming en échec/inconclusif.
  Blocs négatifs conservateurs essayés : deux politiques1 460 blocs/49 922
  départs,24 310 exclusions sûres/432 préfixes chacun contre deux oracles.
  Consommation après deux clear sans PMR ajouté rejetée : aller12 perd sa
  solution au million, retour+575 contrôles ; pas de nouveau run24/CPU.
  Main garde324/125 712 demandes de cache sparse et trois gardes budget/inconnu ;
  CBS11 et lint2 passent, production bit-identique. Les anciennes campagnes
  Recast18/coordination35/Java/Studio10/benchmarks20/21 restent datées, rattachées
  par identité.
  Mesures injectées hors main : dix profils de bandes et quatre attributions complètes, tous les champs non temporels exacts. Cache maximal 52 bandes, lectures ≤0,233 % du quota sur les huit24 : indexation écartée à ce stade. Géométrie+descentes24 aller/retour : 278 967/446 339 contrôles ; fermeture+propagation : 193 536/120 960. Contrats observés : deux politiques physiques chacune216/20 952/198 préfixes avec trace exacte,24 admissions/120 paires d’appels, isolation des propriétaires et overflow explicite. Ports injectés/noexcept, I/O après verrou, aucun singleton ; lint strict4 passe, exécutables instrumentés identiques après revue. Production native/runner et20 benchmarks inchangés : preuves Recast18/coordination35/Java/CBS11/timings conservées par identité, aucun nouveau run global/CPU. Le certificat négatif précédent reste rejeté ; main garde sa régression sparse. Streaming en échec/inconclusif et huit24 refusés restent ouverts.
  Fermeture sans diagonales essayée hors main sous contrat : deux politiques chacune2 520 cas/26 940 préfixes, matrice Floyd indépendante exacte, parent/PMR conservés ;12 gagne3 600/72 contrôles. À24 un état de plus par sens et scratch+1 912/+1 904 octets : essai rejeté, garde mémoire inchangé. Aucun nouveau code expérimental intégré ni timing/broad relancé ; référence historique105d12f8. Mesures injectées conservées : lectures de bandes ≤0,233 % du quota24, géométrie/descentes278 967/446 339. Huit24 refusés et streaming en échec/inconclusif restent ouverts.
  Objectif canonique corrigé dans la composition CBS : admission temporelle sous contrat, preuve dyadique complète et famille exacte/conservatrice séparées, parcours unique et slots64 conservés. Six régressions rouge/verte, deux substitutions chacune6 720 cas/31 248 feuilles, 12 240 admissions rationnelles et helper847/3 388. 405 domaines temporels/11 664 préfixes, arrivée physique vérifiée, chacun1 722 préfixes matching/48 transitions/48 seuils PMR/576 refus numériques ; 1 728 traces historiques exactes. Clang22/Linux et GCC13/Windows, CBS11/Recast18/coordination35 et Java/publication passent ; strict3, admission17/preuve7/plancher3/somme6/dispatch1, fixtures nouvelles≤17 après verify27→15. Dix Studio exacts, deux12 arrivées et huit24 refusés au quota ; 19 benchmarks identiques, navigation-engine et catalogues passent les comparatifs contrôlés sans gain CPU revendiqué. Les enveloppes toutes routes restent qualifiées hors moteur : la preuve exacte + encadrement corrige le coût global sans repayer leur couverture. Streaming échec/inconclusif, autres domaines/plateformes et SRP globale restent ouverts ; aucune qualification globale.
  Cache CBS sous contrats stateless/noexcept et PMR query-local : indices compacts32 avec fallback64, entrées56/64 octets et2 048 slots ; gain précédent16 384 octets par scène conservé sans compenser les groupes refusés. Mots uint32 indépendants maintenant admis dans la même étendue, vues typées mutables/readonly, aucune allocation supplémentaire ; zéro avant admission, certificats préservés après collisions/évictions et aucun hint sélectionné. Deux dispositions génériques,2 048 cas de certificats non nuls,18 refus quota/cancel/OOM et2 publications invalides passent Clang/GCC ; kernel1/CBS11/Recast18/coordination35 et Java/publication. Traces historiques exactes6 883 840 et69 336 opérations ; fixtures slots/priming déjà séparées, verify11/payload11/oracle13, couvertures conservées. Dix Studio gardent tous les champs non temporels, scratch compris ; deux12 arrivent, huit24 restent refusés au million. Strict5, nouvelles fonctions≤8, projection1/lecture4/preview11 ;19 benchmarks identiques, navigation-engine et huit catalogues passent les comparatifs contrôlés, sans gain CPU annoncé. Historique privé injecté sous contrat de source borrowed/factory stateless dans960 mots existants :153 620 contrôles, capacités/refus/identités complètes et canaries Clang/GCC ; aucun pool supplémentaire. Deux substitutions4 536 valeurs/1 347 192 objectifs indépendants,1 974 préfixes/144 transitions/48 PMR chacun ; math/travail/appels exacts Windows, vector<bool>4 contre8 octets pour3 240 petits cas, pas de parité mémoire globale. Strict3, contrat retained renforcé et optional réparé, binaires identiques ; quatre catégories de preuves et refus conservés. Essai de groupe hors main :12aller668 487/3 163 572/855, retour exact163 975/2 795 156/53 ;24aller reste au million,371→372 états et+576 scratch, arrêt avant retour/variantes/scopes/timings. Diagnostic privé des deux côtés reproduit les champs natifs et attribue+576 à+24/+48/+128/+384−8 au pic, cache inchangé ; registres du diagnostic hors quota/process, aucune qualification de mémoire totale ou timing. Ordre intégral partagé qualifié et compilation Studio GCC13 réparée : refus reproduit sur main inchangé, kernel standard/comparateur scalaire pour flags, masques et matrices ;960 048 paires/six types Clang/GCC, strict2/fixture≤8, kernel1/CBS11/Recast18 édité deux sens/coordination35 et Java/publication passent. Dix Studio exacts jusque dans le scratch, lanceur Windows réel3/3 et capture import inspectée ;19 benchmarks identiques, navigation-engine/huit catalogues sous contrôles passent, aucun gain CPU promis ni suppression de warning. Cinq catégories bornées, aucun mode/ABI public ni groupe/rétention ajouté. Rétention des états développés qualifiée contre e572d791 : clé canonique complète possédée séparée du nœud de travail, contrat statique consommé et politiques whole/canonical distinctes, transition de frontière partagée sans réadmission. Ownership/rollback/alias/terminal et six dispositions relatifs passent Clang/GCC et ASan/UBSan ciblés ;128 traces et six buts substituables identiques,16 384 affectations indépendantes. Strict4 réel, transfert4/rebind2/fixture≤7, moteur22 inchangé ; kernel1/CBS11/Recast18 édité deux sens/coordination35 et Java/publication passent. Dix Studio gardent tous les champs non temporels sauf scratch réduit de696 à13 128 octets ;deux12 arrivent, huit24 restent refusés au million. Unité native Studio GCC13 Release et lanceur réel3/3/capture inspectée passent ;19 benchmarks identiques, navigation-engine/huit catalogues passent les comparatifs contrôlés sans gain CPU promis. Chevauchement de contrôle PMR payé, refus/alias forts/move throwing gardent le nœud, comparateurs purs/nonthrowing et aucun alias faible/raw sont des préconditions internes ; aucun mode/ABI public ou groupe ajouté. Cinq catégories bornées, mémoire totale/autres distributions/plateformes et architecture globale non qualifiées. Historique de groupe rejoué contre5d645b64 avec ordre portable/rétention actuels : stockage153 620 et deux substitutions4 536/1 347 192, préfixes1 974/transitions144/PMR48 exacts Clang/GCC ; strict3 final et snapshot de test reserve réparé sans changement natif. Deux12 passent :aller668 487/3 151 308/855, retour exact163 975/2 794 460/53. Premier24 toujours refusé au million,371→372 états, scratch5 317 472→5 318 024 :+552 refusés, arrêt avant retour/variantes/scopes/timings. Sources et quatre catégories retenues pour cet essai refusé. Composition courante qualifiée contre04f82ea7 : historique dans toute la capacité déjà admise, contrat d’étendue stateless et moteur unique ;147 identités complètes dans2 048 mots, ancien préfixe fixe sous politique distincte. Bornes triangle/clique uniforme dans leurs unités, preuve entière complète, cinq probes supplémentaires payées et validation partagée des deux membres supplémentaires ; aucun pool, mode public/ABI ou algorithme Java ajouté. Cinq catégories :48 uniformes/4 096 graphes pondérés,24 576 adaptateurs et matching/six exposants/six gains stricts,491 584 contrôles d’historique/16 capacités/deux propriétaires,40 refus membership/40 transitions ; Clang/GCC et ASan/UBSan ciblés passent. Kernel1/CBS11/Recast18 édité deux sens/coordination35, Java/publication, cinq unités prototypes/trois intégrées/deux finales strictes passent ; fixtures nouvelles≤17, moteur22 inchangé, régressions conservées. Dix Studio passent les gardes et le build intégré :aller12−9 092 contrôles/−6 528 octets, aller24−488, ordre aller24−14 728, repère aller24−6 648/retour24−144 ; autres scratch stables, états/conflits bruts retenus. Deux12 arrivent ; huit24 toujours refusés au million. Lancement Windows réel3/3/capture inspectée ;19 benchmarks identiques, navigation-engine et huit catalogues passent contrôles de ressources/process/natif sans gain CPU/global revendiqué. Essai fixe à quatre encore refusé+552 ; diagnostic12aller :62 triangles/aucun quatrième avec fixe,33/aucun quatrième avec admis, gains natifs non attribués au nouveau kernel. Contrat d’étendue complété :minimumRecords size_t constant/positif désormais exigé, taille annoncée représentable et résultats sous minimum refusés avant accès. Quatre refus structurels rouge/vert, overflow115 reproduit puis refusé, trois résultats invalides/canaries2 050,491 584 contrôles historiques Clang/GCC et ASan/UBSan ciblés passent. Kernel1/CBS11 et deux unités strictes passent ; binaires bibliothèque/Studio headless identiques àfa1241f4, pas de campagne globale ni de rejeu inchangé annoncé. Prochaine action : examiner la disponibilité des identités de paire du cache déjà certifié avant de renforcer la borne pondérée du sous-graphe borné ; préserver probes payées, ownership, quotas et gardes, aucun solveur global non borné. Les dix anciens groupes et les essais fixes refusés576/552 restent exclus ; la composition à capacité admise conserve ces refus et ne compense aucune hausse. Conserver quotas, couvertures et clés figées ; aucune exception de fixture ou conformité globale.
  [Contrat d’étendue, quatre catégories](test/benchmarks/reports/cbs-history-extent-contract-20261006/README.md), [Historique admis et groupes bornés, cinq catégories](test/benchmarks/reports/cbs-admitted-clique-20261006/README.md), [Groupe après rétention, refus conservé](test/benchmarks/reports/cbs-word-history-retention-rejected-20261006/README.md), [Rétention des clés, cinq catégories](test/benchmarks/reports/cbs-node-retention-20261006/README.md), [Ordre portable et Studio, cinq catégories](test/benchmarks/reports/cbs-integral-order-20261006/README.md), [Historique et refus, quatre catégories](test/benchmarks/reports/cbs-word-history-rejected-20261005/README.md), [Métadonnées, cinq catégories](test/benchmarks/reports/cbs-pair-metadata-20261005/README.md), [Priming, quatre catégories](test/benchmarks/reports/cbs-mask-fixture-srp-20261005/README.md), [Slots, quatre catégories](test/benchmarks/reports/cbs-slot-fixture-srp-20261005/README.md), [Cache compact, cinq catégories](test/benchmarks/reports/cbs-cache-keys-20261005/README.md), [Groupes entiers, refus conservés](test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md), [Objectif certifié, cinq catégories](test/benchmarks/reports/cbs-certified-objective-20261005/README.md), [Toutes routes, cinq catégories](test/benchmarks/reports/cbs-route-envelope-20261005/README.md), [Routes fixes, cinq catégories](test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md), [Certificat radial, cinq catégories](test/benchmarks/reports/cbs-radial-escape-envelope-20261005/README.md), [défaut numérique retenu](test/benchmarks/reports/cbs-canonical-objective-probes-20261005/README.md).
  [Parcours partagé, cinq catégories](test/benchmarks/reports/cbs-disjoint-group-traversal-20261005/README.md).
  [Primitives de borne, cinq catégories et hypothèses](test/benchmarks/reports/cbs-fractional-triangle-values-20261005/README.md).
  [Profil des égalités et cinq catégories](test/benchmarks/reports/cbs-equal-cost-profile-20261005/README.md).
  [Certificat essayé, cinq catégories et rejet](test/benchmarks/reports/cbs-incumbent-probe-rejected-20261005/README.md).
  [Matrices sur octet et cinq catégories](test/benchmarks/reports/cbs-byte-bounds-20261004/README.md).
  [Propagation rejetée et cinq catégories](test/benchmarks/reports/cbs-closed-propagation-rejected-20261004/README.md).
  [Profil matriciel et cinq catégories](test/benchmarks/reports/cbs-matrix-profile-20261004/README.md).
  [Masques certifiés et cinq catégories](test/benchmarks/reports/cbs-route-mask-storage-20261004/README.md).
  [Fermeture rejetée et cinq catégories](test/benchmarks/reports/cbs-off-diagonal-closure-rejected-20261004/README.md).
  [Mesures injectées et cinq catégories](test/benchmarks/reports/cbs-injected-profiles-20261004/README.md).
  Garder froid actuel 242
  (historique 251), fallback complet, annulation
  et absence de publication partielle. [Diagnostic et trois catégories](test/benchmarks/reports/cbs-support-shortcuts-20261004/README.md).
  [Blocs négatifs rejetés et cinq catégories](test/benchmarks/reports/cbs-negative-block-rejected-20261004/README.md).
  [Certification des bandes et cinq catégories](test/benchmarks/reports/cbs-band-certification-20261004/README.md).
  [Admission avant clone et cinq catégories](test/benchmarks/reports/cbs-constraint-admission-20261004/README.md).
  [Bornes globales rejetées et cinq catégories](test/benchmarks/reports/cbs-closed-pair-rejected-20261004/README.md).
  [Matching séparé et cinq catégories](test/benchmarks/reports/cbs-matching-contract-20261004/README.md).
  [Porteurs certifiés et cinq catégories](test/benchmarks/reports/cbs-bounded-storage-20261004/README.md).
  [Matrices et cinq catégories](test/benchmarks/reports/cbs-zero-diagonal-20261004/README.md).
  [Admission rejetée et quatre catégories](test/benchmarks/reports/cbs-observed-enrichment-rejected-20261004/README.md).
  [Provenance positive et trois catégories](test/benchmarks/reports/cbs-positive-reuse-profile-20261004/README.md).
  [Deux témoins rejetés et quatre catégories](test/benchmarks/reports/cbs-witness-rejected-20261004/README.md).
  [Subdivision rejetée et quatre catégories](test/benchmarks/reports/cbs-temporal-split-rejected-20261004/README.md).
  [Charges actuelles et cinq catégories](test/benchmarks/reports/cbs-post-overlap-work-profile-20261004/README.md).
  [Charges datées 8efaeb19 et cinq catégories](test/benchmarks/reports/cbs-current-work-profile-20261004/README.md).
  [Slots mesurés et trois catégories](test/benchmarks/reports/cbs-pair-slot-profile-20261004/README.md).
  [Refus payé et quatre catégories](test/benchmarks/reports/cbs-band-reuse-rejected-20261004/README.md).
  [Mesures et trois catégories](test/benchmarks/reports/cbs-band-reuse-profile-20261004/README.md).
  [Quatre catégories et refus](test/benchmarks/reports/cbs-cached-support-rejected-20261004/README.md).
  [Critères et sources](docs/cbs_scalability.md).
  Les essais différés, d’impact, parcours/complétions, partitions, caches,
  relaxation fractionnaire et égalités ont été rejetés ; leurs anciens résultats
  ne sont pas des passes du code courant. [Refus différés](test/benchmarks/reports/cbs-lazy-bound-rejected-20261004/README.md),
  [parcours/complétions](test/benchmarks/reports/cbs-completion-experiments-20261003/README.md),
  [partitions/caches](test/benchmarks/reports/cbs-cache-experiments-20261003/README.md),
  [oracles larges](test/benchmarks/reports/cbs-wide-catalogs-20261003/README.md),
  [relaxation](test/benchmarks/reports/cbs-fractional-bound-20261003/README.md),
  [égalités](test/benchmarks/reports/cbs-priority-experiments-20261004/README.md).
- [x] Transporter le certificat radial dans la composition à routes fixes : contrat de valeur, admission partagée, substitutions et cinq catégories qualifiés ; agrégation toutes routes qualifiée séparément ; objectif canonique corrigé via preuve dyadique et encadrement, service d’enveloppes hors moteur.
  [Preuves et limites](test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md).

- [x] Agréger les enveloppes sur toutes les paires de routes admissibles : contrats de couverture/objectif, réduction des corners séparée, inconnus/refus et cinq catégories qualifiés ; service conservé hors moteur ; correction canonique qualifiée via preuve dyadique et encadrement.
  [Preuves et limites](test/benchmarks/reports/cbs-route-envelope-20261005/README.md).

- [x] Corriger les six dépassements de l’objectif canonique CBS et sélectionner explicitement l’arithmétique certifiée : preuves rationnelles, substitutions, anciens consommateurs, dix Studio et comparatifs contrôlés passent ; huit24 restent ouverts.
  [Cinq catégories et limites](test/benchmarks/reports/cbs-certified-objective-20261005/README.md).

- [ ] Résoudre les neuf blocages locaux Ground : passage (23–25/64 arrivées),
  contournement du vide (0/64) et flux opposés (0/64), chacun dans trois ordres.
  Les matrices originale et transformée restent à 18/27. Elles isolent
  l'avoidance, trafic/réservations désactivés ; ne pas les confondre avec les
  campagnes coordonnées. [Rejeu](tools/editor/tests/CROWD_MATRIX.md).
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
- [ ] Requalifier les 21 diagnostics sur 16 unités du scan global du 11 septembre
  (LINT-002) sur le commit repris ; les scans ciblés propres ne sont pas un scan
  global actuel. [Diagnostic](debt.md#lint-002).
- [ ] Corriger la disponibilité de l'index Codebase Memory et qualifier ses
  relations C++ heuristiques (TOOL-001) ; ne pas en déduire l'absence de code mort
  ou de duplication. [Reproduction](debt.md#tool-001).

- [ ] Appliquer le [mandat permanent de revue](CODE_REVIEW.md) (ARCH-001) : corriger l'architecture des lots actifs, cartographier les contrats/dépendances du projet entier, migrer par tranches validées et automatiser les gardes. Document rédigé le 29 septembre ; conformité globale non démontrée.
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

- [x] Distinguer refus d’acteur et erreur d’import/préparation ; huit admissions
  build/import Ground/Volume et ordre inverse, reprises historiques, Windows6,
  Linux7 et launcher réel3/3. Deux captures inspectées et refus initiaux conservés.
  [Preuves](test/benchmarks/reports/studio-actor-import-20261005/README.md).

- [x] Restaurer la compilation desktop GCC13 x86_64 Release utilisée par
  `tools/editor/run.ps1` et vérifier le vrai lancement/capture ; aucun warning
  désactivé. Coordination35/Java/publication, incrémental22 et CBS/Recast18
  passent ; neuf unités natives strictes. [Preuves](test/benchmarks/reports/studio-gcc-launch-20261005/README.md).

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
