# CBS physique : sources et critères de choix

Décision de travail du **3 octobre 2026**, ARCH-001 / PLAN-001. Cette note
propose des expériences après A11, intégré dans le périmètre de préparation,
sans certifier de nouvel algorithme.

[CCBS original](https://arxiv.org/abs/1901.05506) raisonne sur des actions et
intervalles continus. Les [améliorations CCBS](https://arxiv.org/abs/2101.09723)
adaptent sélection de conflits, partitions disjointes et bornes admissibles.
Leur sélection privilégie l'impact de coût inévitable. Des paires disjointes
évitent le double compte du surcoût d'un agent ; une relaxation linéaire traite
les paires se recouvrant, avec un coût de calcul supérieur. Leurs résultats
publiés ne qualifient pas RGN.

RGN conserve des prévisions physiques finies, des départs quantifiés, des
fenêtres bornées, des catalogues fournis, corps/dynamique/tiers/holds. Le coût
est la somme des arrivées au repos, pas l'horizon de collision. Les hypothèses
de vitesse constante ou d'attente à tout sommet ne remplacent pas ces contrats.
Une attente au milieu d'une trajectoire demanderait prévision et certification
physiques ; ce n'est pas un simple changement de sélection.

## Expériences ordonnées

1. A11 est intégré : calculs purs, ressources, services empruntés et publication
   séparés ; [preuves de composition](../test/benchmarks/reports/cbs-memory-composition-20261003/README.md).
   Les [C++ Core Guidelines I.1/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
   appuient contrats explicites et leases RAII, sans hiérarchie artificielle.
2. Mesure historique au HEAD 6413051a, retenue sur dix scènes, avec quatre originaux exacts et six variantes
   comparées au runner non instrumenté : somme exacte de toutes les charges,
   comparaison d’indices 28,37 % à l’aller et 47,15 % au retour des deux 24.
   Bandes, cache et bornes contribuent aussi ; aucune mesure de vitesse issue de
   l’instrumentation. [Profils](../test/benchmarks/reports/cbs-work-profile-20261003/README.md).
   Réutiliser les compteurs et le framework de régression ; moins d'états peut
   cacher davantage de travail.
3. Sélections par impact évaluées et rejetées : maximum/degré fait échouer
   l’aller à 12 ; premier impact positif ajoute du travail sans résoudre les 24.
   [Trois essais isolés](../test/benchmarks/reports/cbs-impact-experiments-20261003/README.md).
   Toute nouvelle sélection reste derrière `ReservationCbsConflictSelector`.
   Toute paire reste certifiée ; l'absence exige toutes les paires certifiées.
   Sondes sous quotas communs. Une estimation sur une seule route ne constitue
   pas une borne pour les autres routes encore permises par le catalogue.
4. Matching ordonné par impact évalué et rejeté : moins d’états mais plus de
   travail sur les deux 12 ; deux 24 toujours refusés. Paires disjointes pour
   additionner les surcoûts ; garder la borne
   précédente comme plancher, car un autre matching glouton peut la diminuer.
   Relaxation ou matching exact seulement après mesure du coût.
5. Comparer le balayage temporel exact des segments au parcours des indices,
   sous contrat de premier contact, avec cache et quadratic continus partagés.
   Garder waits/holds, identités, annulation et charges ; ne pas substituer
   un témoin tardif dans un cache promettant le premier contact.
   Ces deux parcours et trois complétions sont ensuite rejetés : surcoût,
   absence d’effet ou nouveau refus à 12, aucun 24 résolu.
   [Vingt replays et contrats indépendants](../test/benchmarks/reports/cbs-completion-experiments-20261003/README.md).
6. Partition par classe de conflit et caches associatifs évalués puis rejetés :
   douze replays, contrats finis, plus de travail sur les 12, aucun 24 résolu.
   Quatre diagnostics de cache reproduisent exactement les métriques natives :
   936 clés relatives mais 5 884 évictions sur le 24 aller. Examiner les collisions
   de hash observées avant de modifier le rangement direct ; chaque sondage
   supplémentaire compte dans le quota.
   [Mesures, contrats et contre-exemples](../test/benchmarks/reports/cbs-cache-experiments-20261003/README.md).
   Une classification à un départ ne prouve pas l’incompatibilité d’une route
   pour les départs futurs ; conserver toutes les alternatives dans les branches.
   Partitions équilibrées ensuite rejetées ; aucun hash complet commun aux
   clés observées. Un oracle retenu à trois/quatre routes couvre 512 catalogues
   finis, distincts des grands replays Studio.
   [Contrats et hashes natifs](../test/benchmarks/reports/cbs-wide-catalogs-20261003/README.md).
7. Comparer une relaxation fractionnaire des coûts de paires. Une combinaison
   pondérée de contraintes de paires ne peut charger un agent au-delà d’une
   unité ; conserver le plancher historique, la certification physique et
   des additions conservatrices. Solver et adaptation physique séparés,
   scratch PMR et chaque sonde sous les quotas communs ; optimum fini indépendant
   et refus à chaque admission avant les replays originaux.
   Essai rejeté : optimum fini conforme, mais nouveau refus à 12 et aucun 24
   résolu. [Algèbre, physique et ressources](../test/benchmarks/reports/cbs-fractional-bound-20261003/README.md).
8. Comparer le rejet conjoint des projections spatiales déjà stockées : normes
   conservatives de transformation, arrondis externes, feuilles exactes et
   stockage inchangé. Une baisse de visites ne suffit pas ; replay varié,
   contrats historiques et timing contrôlé avant toute intégration.

9. Rafraîchir les contacts : les quatre diagnostics ne voient aucun départ commun
   positif ; aucune réutilisation de temps par translation n’est introduite.
   L’ordre temporel des phases permet un arrêt après contact d’attente certifié,
   avant les mouvements ultérieurs ; stratégie séparée et oracle exact partagé.
   196 608 paires conservent les bits du premier contact ; le retour à 12 passe
   de 169 163 à 168 400 contrôles, routes/coûts/mémoire conservés. Les huit 24
   restent refusés. [Cinq catégories](../test/benchmarks/reports/cbs-chronological-contact-20261004/README.md).
10. Le diagnostic courant reproduit exactement les quatre originaux :
   155 450/43 342 charges de bornes sur des nœuds jamais retirés pour les 12,
   167 347/227 937 pour les 24. Six contrats indépendants couvrent l’attribution,
   réemplois d’adresses, domaines et refus ; sources/binaires courants inchangés.
   Aucune économie prédite ni qualification temporelle.
   [Mesures et trois catégories](../test/benchmarks/reports/cbs-lazy-bound-profile-20261004/README.md).
   Évaluation différée rejetée : six nouveaux refus abstraits, 24/48 physiques,
   mémoire supérieure sur les quatre originaux ; 11/11 CBS et régression
   permanente verte/rouge. Aucun candidat intégré.
   [Cinq catégories et refus](../test/benchmarks/reports/cbs-lazy-bound-rejected-20261004/README.md). La
   [publication IJCAI 2019, §6](https://www.ijcai.org/proceedings/2019/0063.pdf)
   décrit une première insertion avec borne peu coûteuse, puis raffinement et
   réinsertion lors du retrait. Application proposée à RGN : maximum du coût
   courant et du plancher parent avant la file ; borne de domaine avant toute
   expansion ou résultat. Les identités canoniques ne changent jamais ; aucune
   priorité ne mute dans la file. Compter réinsertions, mémoire retenue, états
   refusés et annulation sous les quotas existants. Les hypothèses du MAPF sur
   grille ne remplacent pas les catalogues, corps et holds de RGN. L’essai est rejeté dans les limites mesurées ci-dessus ; aucun résultat
   intégré ne certifie cette proposition.
11. Supports de routes intégrés : collecter uniquement les certificats complets
    noPath scalaires déjà payés à départ nul ; normaliser avant admission puis
    recommencer la borne sur les masques réduits. Contrat, collecteur, normalisation
    et sélection unaire séparés ; inconnus conservés, clés retenues figées.
    La [cohérence d’arcs, §4.3](https://artint.info/3e/html/ArtInt3e.Ch4.S3.html)
    inspire cette adaptation ; une valeur sans support dans un autre domaine
    peut être supprimée, mais cette cohérence ne certifie pas une solution globale.
    L’adaptation RGN repose sur les certificats physiques, fenêtres et budgets
    existants, pas sur une hypothèse de grille. 1 312 500 cas finis, 72 variantes
    physiques dont 24 au quota d’un nœud ; quotas froid et historiques conservés.
    L’étape à slots 72 octets a été rejetée sur trois pics Studio ; compactage
    générique à 64 sans sentinelle ni lecture supplémentaire, tous bits conservés.
    Les dix gardes mémoire initiaux passent. Huit catalogues natifs existants :
    médiane 997,45 → 382,71 ms, −61,6 %, huit tours avec contrôle stable.
    CBS 11/18, coordination 35/Java, dix scènes et 21 comparatifs contrôlés passent.
    Les 24 restent refusés au million (358/189 admissions), sans impossibilité
    certifiée ; aucun gain de vitesse Studio annoncé.
    [Cinq catégories, essais et limites](../test/benchmarks/reports/cbs-route-support-20261004/README.md).
    Diagnostic isolé : dix replays exactement conservés et 36 cas / 72 ledgers.
    Dans chacun des originaux 24, douze appels disposent déjà d’un scalaire
    complet noPath suffisant à un retrait, perdu sur raccourci agrégé. Ce sont
    des appels, pas des routes uniques ni une économie prédite. Transmission
    essayée sous contrat puis rejetée : 80 cas valides, cinq consommateurs et dix
    scènes fonctionnellement conformes, trois pics mémoire supérieurs ; aucun
    24 résolu. Aucun candidat intégré ni seuil relâché.
    [Quatre catégories et refus](../test/benchmarks/reports/cbs-cached-support-rejected-20261004/README.md).
    Réemploi potentiel mesuré sans modifier la production : dix scènes exactes,
    36 cas / 72 ledgers et intégrité des sources/binaires. Sur les originaux 24,
    1 462/2 792 requêtes radiales tombent dans une bande déjà certifiée, sorties
    sûres 22/17, zéro contradiction. Aucun gain CPU/mémoire/quota prédit.
    [Mesures et trois catégories](../test/benchmarks/reports/cbs-band-reuse-profile-20261004/README.md).
    Consultation payée essayée puis rejetée : 263 160 affectations indépendantes,
    contrat historique complet et cinq consommateurs passent ; dix replays
    fonctionnels conformes, mais les contrôles des 12 augmentent et trois pics
    mémoire montent (+40/+1 464/+5 416 octets). Aucun 24 résolu ni candidat intégré.
    Le coût partagé suppose une même unité positive par tick ; l'essai ne prouve
    pas une borne générale pour des objectifs pondérés. Seuils inchangés.
    [Refus et quatre catégories](../test/benchmarks/reports/cbs-band-reuse-rejected-20261004/README.md).
    Extraction intégrée sous contrats : composition à routes fixes, kernel radial
    et mémorisation substituable dans leurs unités, choix canonique explicite.
    Complexités 4/14/4, calcul mélangé 33 retiré ; mêmes coûts/quanta, priorités,
    contrôles et refus. 64 substitutions, CBS 11/18, coordination 35/Java,
    dix scènes exactes, 21 comparatifs et huit catalogues physiques contrôlés.
    Aucun gain CPU revendiqué ; kernel départ 38 et audit global ouverts.
    [Cinq catégories courantes](../test/benchmarks/reports/cbs-pair-bound-contracts-20261004/README.md).
    Diagnostic courant : dix replays exacts, 32 cas sur cache réel / 64 ledgers.
    Originaux 24 : 70/44 misses après minima complets déjà publiés ; adresses
    partagées par certains masques au même premier scalaire, sans attribution
    de chaque perte à cette cause ni économie prédite.
    [Mesures et trois catégories](../test/benchmarks/reports/cbs-pair-slot-profile-20261004/README.md).
    Adresse sur masque complet intégrée sous contrat : 5 120 cas partagés,
    quatre régressions rouge/vert, CBS 11/18 et coordination 35/Java/publication,
    dix replays, 21 comparatifs et huit catalogues physiques contrôlés passent.
    Sept pics scratch baissent, trois égaux ; contrôles des 12 −878/+627,
    aucun gain CPU revendiqué. Les huit 24 restent au million, originaux
    354/187 admissions. Slots 64 octets et une lecture payée/primée inchangés.
    [Cinq catégories et compromis](../test/benchmarks/reports/cbs-full-mask-probe-20261004/README.md).
    Attribution au HEAD 8efaeb19, avant ce lot, sur dix replays : comparaisons d’index
    301 394/473 973, 30,14 %/47,40 % sur les originaux 24 ; 24 cas d’admission
    réelle et isolation des threads, aucun gain CPU revendiqué.
    [Cinq catégories et données](../test/benchmarks/reports/cbs-current-work-profile-20261004/README.md).
    Subdivision temporelle sous contrat essayée puis rejetée : 5 184 cas exacts
    pour deux politiques, cinq consommateurs et dix replays ; contrôles des 12
    +12 016/+5 186 (+1,67 %/+3,07 %), aucun 24 résolu, sept pics plus bas mais
    moins d’états explorés. Corpus non uniforme commun conservé (5 184 cas),
    CBS 11/11 et lint strict. Aucun candidat ni seuil intégré/modifié.
    [Quatre catégories et refus](../test/benchmarks/reports/cbs-temporal-split-rejected-20261004/README.md).
    Réduction à fenêtre commune intégrée : contrats de plages/ports, policies
    distinctes, composition et kernel exact partagé ; chaque descente et paire
    réduite payée. Cache privé 4 096 → 2 048 slots de 64 octets, public inchangé.
    66 000 plages, deux corpus de 5 184 cas, 60 cas mémoire rouge/vert ; CBS
    11/18, coordination 35/Java/publication, dix scènes, 21 comparatifs et huit
    catalogues physiques contrôlés passent. Contrôles 12 −2,02 %/−2,99 %,
    dix pics scratch en baisse ; huit 24 au million, originaux 371/198 admissions,
    aucun gain CPU revendiqué. Essai 4 096 slots rejeté pour huit pics en hausse.
    [Cinq catégories et limites](../test/benchmarks/reports/cbs-overlap-compact-20261004/README.md).
    Charges exactes après réduction sur dix replays : comparaison plus toutes
    les descentes temporelles 278 967/446 339, 27,90 %/44,63 % sur les originaux
    24 ; 24 admissions réelles, isolation des threads, 50 ledgers. Aucun verdict
    CPU ; les anciennes parts décrivent 8efaeb19.
    [Cinq catégories et charges](../test/benchmarks/reports/cbs-post-overlap-work-profile-20261004/README.md).
    Premier tick et recherche par route séparés sous contrats/composition.
    Horloges grossières : graine rapide seulement si le quantum dépasse
    une marge numérique, sinon scan complet payé depuis zéro, optimum fini
    conservé ; 1 920 optima rouge/vert, 3 780 couvertures, 18 432 substitutions.
    CBS 11/18, coordination 35/Java/publication, dix scènes exactes et 21+8
    comparatifs contrôlés passent ; aucune résolution des huit 24.
    [Cinq catégories et correction](../test/benchmarks/reports/cbs-departure-tick-safe-20261004/README.md).
    Deux témoins rejetés : entrée +19,85 %/+81,21 % de contrôles sur les 12 ;
    centré −318/−205 mais +5 368 octets retour transformé, aucun 24 résolu.
    Deux fois 5 184 contrats/817 344 racines exactes, cinq consommateurs/dix
    scènes ; main conserve 5 184 témoins et 144 préfixes, CBS 11/11/lint strict.
    [Quatre catégories et refus](../test/benchmarks/reports/cbs-witness-rejected-20261004/README.md).
    Provenance positive mesurée : originaux 24, 142 494/149 806 charges,
    29 629/14 650 nouveaux bits, 6 369/10 259 utilisés au moins une fois,
    22 426/3 311 évincés sans lecture ; dix métriques de replay exactes.
    72 traces identiques (cache/admission/PMR), attribution vivante/isolation,
    146 ledgers, aucun gain prédit. [Trois catégories](../test/benchmarks/reports/cbs-positive-reuse-profile-20261004/README.md).
    Admission par observation rejetée : deux 12 +6 035/+5 021 contrôles,
    quatre pics en hausse, aucun 24 résolu ; deux fois 76 368 requêtes physiques,
    cinq consommateurs/dix replays ; main conserve 75 336 requêtes sans
    anticipation, CBS 11/11/lint strict. [Quatre catégories](../test/benchmarks/reports/cbs-observed-enrichment-rejected-20261004/README.md).
    Diagonale implicite intégrée sous contrats de vue/disposition, dense et
    compact dans leurs fichiers, composition centrale ; kernel int64 et charges
    communs. 2 688 insertions/126 cas larges/1 008 préfixes/56 admissions PMR,
    CBS 11, Recast 18, coordination 35/Java et cinq consommateurs recompilés.
    Dix Studio exacts, dix pics réduits ; 24 originaux 5 840 056/5 535 472
    octets, toujours 371/198 états au million. Huit catalogues et seul benchmark
    modifié navigation-engine passent le comparatif contrôlé ; 20/21 absolus,
    streaming bit-identique inconclusif conservé sous REG-002, aucun gain CPU.
    [Cinq catégories et limites](../test/benchmarks/reports/cbs-zero-diagonal-20261004/README.md).
    Porteur certifié intégré : int16 sur plage complète cap ≤ 32 767, sinon
    int64, domaine paramétré et sélection unique dans la composition ; noyaux
    et indexation int64 partagés. 2 688 insertions nouvelles, 252 cas,
    2 016 préfixes/56 admissions PMR, deux substitutions directes du domaine.
    CBS11/Recast18/coordination35/Java/lint3, cinq consommateurs et dix Studio
    exacts, dix pics réduits : 24 originaux 5 465 800/5 303 632 octets.
    Huit catalogues et navigation-engine contrôlés passent ; 20/21 absolus
    par identité des 19 binaires inchangés, streaming refusé/inconclusif
    conservé sous REG-002, aucun gain CPU ni résolution24.
    [Cinq catégories et limites](../test/benchmarks/reports/cbs-bounded-storage-20261004/README.md).
    Matching séparé sous contrats oracle/politique/résultats : stratégie premier
    positif disjoint et composition centrale, domaine injecté ; certification
    physique/normalisation chez le port, PMR/charges/ownership conservés.
    1 728 traces exactes anciennes, deux substitutions144/1440 et24 PMR ;
    CBS11/Recast18/coordination35/Java/lint3, cinq consommateurs, dix Studio
    strictement exacts et huit catalogues/navigation-engine contrôlés passent.
    Traversée cohésive22 dans sa stratégie, adaptateur du domaine sans
    complexité positive signalée ; huit24 toujours refusés, aucun gain CPU.
    [Cinq catégories et limites](../test/benchmarks/reports/cbs-matching-contract-20261004/README.md).
    Deux relaxations globales de paire essayées sous contrat hors main,
    maximum seulement : oracle exhaustif13 692 chacune, cinq consommateurs
    et dix Studio chacune passent fonctionnellement sans hausse scratch.
    Premier calcul12 +14 975/+1 079, dérivée entière simplifiée −195/+621 ;
    huit24 encore refusés au million. Essais rejetés, pas de politique intégrée.
    Propagation partagée sur trois porteurs qualifiée par3 ×3 423 cas/35 951
    préfixes et double comptage3+3>5 conservé ; CBS11 et lint3 passent.
    Bibliothèque/runner inchangés, aucune nouvelle mesure CPU globale.
    [Cinq catégories, preuve d’admissibilité et limites](../test/benchmarks/reports/cbs-closed-pair-rejected-20261004/README.md).
    Admission des contraintes avant clone intégrée sous contrat pur, vues
    immuables et composition centrale ; fermeture/propagation partagées.
    144 rouge/vert, deux politiques2520/20160, cinq anciens consommateurs,
    CBS11/Recast18/coordination35/Java et dix Studio passent. Quatre pics
    baissent496/496/1856/1856 octets, six égaux ; contrôles/états exacts.
    Huit catalogues/navigation-engine contrôlés passent, pas de gain CPU ;
    20/21 absolus par identité, streaming inchangé en échec/inconclusif.
    Les huit24 restent au million, zéro arrivée.
    [Cinq catégories et capacités](../test/benchmarks/reports/cbs-constraint-admission-20261004/README.md).
    Certification des bandes séparée : contrat explicite, politique
    relative_bands/exact_contiguous et composition cbs/band_certification ;
    cache/PMR/publication chez l’orchestrateur. Trois parcours216/20952/41904/198
    exacts, régression physique des deux composantes séparées par un départ sûr.
    CBS11/Recast18/coordination35/Java et cinq anciens consommateurs passent ;
    dix Studio et huit catalogues/navigation-engine contrôlés conservent leurs
    gardes. Travail/états/scratch Studio exacts, aucun gain CPU ;20/21 absolus,
    streaming en échec/inconclusif et huit24 encore refusés.
    [Cinq catégories et capacités](../test/benchmarks/reports/cbs-band-certification-20261004/README.md).
    Certificat négatif de blocs sous contrats essayé hors main : deux politiques
    1 460 blocs/49 922 départs contre deux oracles,24 310 exclusions/432 préfixes
    chacune. Consommation après deux clear sans PMR ajouté rejetée sur12 : aller
    perd sa solution au million, retour+575 contrôles. Pas de campagne24/CPU.
    Cache sparse retenu324/125 712, trois gardes budget/inconnu et libération ;
    CBS11/lint2 passent, production identique et anciennes preuves rattachées
    par identité, pas de nouvelle qualification globale.
    [Cinq catégories et capacités](../test/benchmarks/reports/cbs-negative-block-rejected-20261004/README.md).
    Mesures actuelles sous ports d’observation injectés : dix profils de bandes
    et quatre attributions complètes, tous les champs non temporels exacts.
    Lectures de bandes ≤0,233 % du quota sur les huit cas à24 ; indexation
    écartée à ce stade. Géométrie/descentes24 :278 967/446 339 contrôles ;
    fermeture/propagation :193 536/120 960. Admission originale déléguée,
    compteurs sans allocation et I/O après verrou, aucun singleton ; contrats,
    overflow explicite, ownership et lint4 passent. Production inchangée,
    aucun gain CPU/mémoire totale ni qualification globale.
    [Cinq catégories et mesures](../test/benchmarks/reports/cbs-injected-profiles-20261004/README.md).
    Fermeture sans diagonales essayée sous contrat : deux politiques chacune
    2 520 cas/26 940 préfixes, matrices Floyd/PMR exacts. Travail12−3 600/−72 ;
    un état supplémentaire24 par sens augmente le scratch1 912/1 904 octets.
    Essai rejeté, gardes inchangés, pas de campagne CPU/broad après refus.
    [Cinq catégories et limites](../test/benchmarks/reports/cbs-off-diagonal-closure-rejected-20261004/README.md).
    Masques de routes certifiés intégrés : octet jusqu’à huit routes, fallback
    uint64 complet ; cardinalité capturée sans nouvelle boucle/charge/allocation.
    Kernel de mutation partagé, ordre/calculs uint64 conservés, refus explicite
    d’une disposition privée trop étroite.323 cas/156 préfixes,64 identités,
    65 536 ordres et cinq plafonds mémoire rouge/vert. CBS11/Recast18/
    coordination35/Java, cinq anciens consommateurs, lint3/2 et dix Studio
    passent ; travail/états exacts, dix pics−4 480 à−93 968 octets.
    Huit catalogues/navigation-engine contrôlés passent, aucun gain CPU ;
    20/21 absolus et huit24 refusés restent ouverts.
    [Cinq catégories et capacités](../test/benchmarks/reports/cbs-route-mask-storage-20261004/README.md).
    Profil matriciel isolé sur266ccd31 : deux substitutions chacune2 520 cas/27 240 préfixes, oracle Floyd et matrices partielles exacts ; propagation540 cas/7 560 préfixes,35 grilles incompatibles refusées au quota. Cinq anciens consommateurs et CBS11 reconstruits passent ; dix Studio reproduisent exactement routes/états/travail/scratch et diagnostics. 1 303 relèvements physiques exacts, aucun saut ni admission redondante observés sur ces scènes. Port emprunté noexcept, compteurs locaux sans allocation, helpers diagnostiques séparés ; split13/fermeture8/propagation19, lint strict3 passe et figure inspectée. Bibliothèque/runner de production bit-identiques ; Recast18/coordination35/Java et timings restent les preuves datées du lot des masques, pas une nouvelle qualification globale. Les masques192→24 octets et leurs gains scratch sont conservés ; fermeture sans diagonales reste rejetée, huit24 refusés et streaming en échec/inconclusif ouverts. Stockage Linux persistant après disparition de /tmp, résultats finaux archivés ; aucun code expérimental intégré ni gain CPU/mémoire totale annoncé.
    État courant : Objectif canonique corrigé dans la composition CBS : admission temporelle sous contrat, preuve dyadique complète et famille exacte/conservatrice séparées, parcours unique et slots64 conservés. Six régressions rouge/verte, deux substitutions chacune6 720 cas/31 248 feuilles, 12 240 admissions rationnelles et helper847/3 388. 405 domaines temporels/11 664 préfixes, arrivée physique vérifiée, chacun1 722 préfixes matching/48 transitions/48 seuils PMR/576 refus numériques ; 1 728 traces historiques exactes. Clang22/Linux et GCC13/Windows, CBS11/Recast18/coordination35 et Java/publication passent ; strict3, admission17/preuve7/plancher3/somme6/dispatch1, fixtures nouvelles≤17 après verify27→15. Dix Studio exacts, deux12 arrivées et huit24 refusés au quota ; 19 benchmarks identiques, navigation-engine et catalogues passent les comparatifs contrôlés sans gain CPU revendiqué. Les enveloppes toutes routes restent qualifiées hors moteur : la preuve exacte + encadrement corrige le coût global sans repayer leur couverture. Streaming échec/inconclusif, autres domaines/plateformes et SRP globale restent ouverts ; aucune qualification globale. Prochaine action : Cache CBS sous contrats stateless/noexcept et PMR query-local : indices compacts32 avec fallback64, entrées56/64 octets et2 048 slots ; gain précédent16 384 octets par scène conservé sans compenser les groupes refusés. Mots uint32 indépendants maintenant admis dans la même étendue, vues typées mutables/readonly, aucune allocation supplémentaire ; zéro avant admission, certificats préservés après collisions/évictions et aucun hint sélectionné. Deux dispositions génériques,2 048 cas de certificats non nuls,18 refus quota/cancel/OOM et2 publications invalides passent Clang/GCC ; kernel1/CBS11/Recast18/coordination35 et Java/publication. Traces historiques exactes6 883 840 et69 336 opérations ; fixtures slots/priming déjà séparées, verify11/payload11/oracle13, couvertures conservées. Dix Studio gardent tous les champs non temporels, scratch compris ; deux12 arrivent, huit24 restent refusés au million. Strict5, nouvelles fonctions≤8, projection1/lecture4/preview11 ;19 benchmarks identiques, navigation-engine et huit catalogues passent les comparatifs contrôlés, sans gain CPU annoncé. Historique privé injecté sous contrat de source borrowed/factory stateless dans960 mots existants :153 620 contrôles, capacités/refus/identités complètes et canaries Clang/GCC ; aucun pool supplémentaire. Deux substitutions4 536 valeurs/1 347 192 objectifs indépendants,1 974 préfixes/144 transitions/48 PMR chacun ; math/travail/appels exacts Windows, vector<bool>4 contre8 octets pour3 240 petits cas, pas de parité mémoire globale. Strict3, contrat retained renforcé et optional réparé, binaires identiques ; quatre catégories de preuves et refus conservés. Essai de groupe hors main :12aller668 487/3 163 572/855, retour exact163 975/2 795 156/53 ;24aller reste au million,371→372 états et+576 scratch, arrêt avant retour/variantes/scopes/timings. Diagnostic privé des deux côtés reproduit les champs natifs et attribue+576 à+24/+48/+128/+384−8 au pic, cache inchangé ; registres du diagnostic hors quota/process, aucune qualification de mémoire totale ou timing. Ordre intégral partagé qualifié et compilation Studio GCC13 réparée : refus reproduit sur main inchangé, kernel standard/comparateur scalaire pour flags, masques et matrices ;960 048 paires/six types Clang/GCC, strict2/fixture≤8, kernel1/CBS11/Recast18 édité deux sens/coordination35 et Java/publication passent. Dix Studio exacts jusque dans le scratch, lanceur Windows réel3/3 et capture import inspectée ;19 benchmarks identiques, navigation-engine/huit catalogues sous contrôles passent, aucun gain CPU promis ni suppression de warning. Cinq catégories bornées, aucun mode/ABI public ni groupe/rétention ajouté. Rétention des états développés qualifiée contre e572d791 : clé canonique complète possédée séparée du nœud de travail, contrat statique consommé et politiques whole/canonical distinctes, transition de frontière partagée sans réadmission. Ownership/rollback/alias/terminal et six dispositions relatifs passent Clang/GCC et ASan/UBSan ciblés ;128 traces et six buts substituables identiques,16 384 affectations indépendantes. Strict4 réel, transfert4/rebind2/fixture≤7, moteur22 inchangé ; kernel1/CBS11/Recast18 édité deux sens/coordination35 et Java/publication passent. Dix Studio gardent tous les champs non temporels sauf scratch réduit de696 à13 128 octets ;deux12 arrivent, huit24 restent refusés au million. Unité native Studio GCC13 Release et lanceur réel3/3/capture inspectée passent ;19 benchmarks identiques, navigation-engine/huit catalogues passent les comparatifs contrôlés sans gain CPU promis. Chevauchement de contrôle PMR payé, refus/alias forts/move throwing gardent le nœud, comparateurs purs/nonthrowing et aucun alias faible/raw sont des préconditions internes ; aucun mode/ABI public ou groupe ajouté. Cinq catégories bornées, mémoire totale/autres distributions/plateformes et architecture globale non qualifiées. Historique de groupe rejoué contre5d645b64 avec ordre portable/rétention actuels : stockage153 620 et deux substitutions4 536/1 347 192, préfixes1 974/transitions144/PMR48 exacts Clang/GCC ; strict3 final et snapshot de test reserve réparé sans changement natif. Deux12 passent :aller668 487/3 151 308/855, retour exact163 975/2 794 460/53. Premier24 toujours refusé au million,371→372 états, scratch5 317 472→5 318 024 :+552 refusés, arrêt avant retour/variantes/scopes/timings. Sources et quatre catégories retenues pour cet essai refusé. Composition courante qualifiée contre04f82ea7 : historique dans toute la capacité déjà admise, contrat d’étendue stateless et moteur unique ;147 identités complètes dans2 048 mots, ancien préfixe fixe sous politique distincte. Bornes triangle/clique uniforme dans leurs unités, preuve entière complète, cinq probes supplémentaires payées et validation partagée des deux membres supplémentaires ; aucun pool, mode public/ABI ou algorithme Java ajouté. Cinq catégories :48 uniformes/4 096 graphes pondérés,24 576 adaptateurs et matching/six exposants/six gains stricts,491 584 contrôles d’historique/16 capacités/deux propriétaires,40 refus membership/40 transitions ; Clang/GCC et ASan/UBSan ciblés passent. Kernel1/CBS11/Recast18 édité deux sens/coordination35, Java/publication, cinq unités prototypes/trois intégrées/deux finales strictes passent ; fixtures nouvelles≤17, moteur22 inchangé, régressions conservées. Dix Studio passent les gardes et le build intégré :aller12−9 092 contrôles/−6 528 octets, aller24−488, ordre aller24−14 728, repère aller24−6 648/retour24−144 ; autres scratch stables, états/conflits bruts retenus. Deux12 arrivent ; huit24 toujours refusés au million. Lancement Windows réel3/3/capture inspectée ;19 benchmarks identiques, navigation-engine et huit catalogues passent contrôles de ressources/process/natif sans gain CPU/global revendiqué. Essai fixe à quatre encore refusé+552 ; diagnostic12aller :62 triangles/aucun quatrième avec fixe,33/aucun quatrième avec admis, gains natifs non attribués au nouveau kernel. Contrat d’étendue complété :minimumRecords size_t constant/positif désormais exigé, taille annoncée représentable et résultats sous minimum refusés avant accès. Quatre refus structurels rouge/vert, overflow115 reproduit puis refusé, trois résultats invalides/canaries2 050,491 584 contrôles historiques Clang/GCC et ASan/UBSan ciblés passent. Kernel1/CBS11 et deux unités strictes passent ; binaires bibliothèque/Studio headless identiques àfa1241f4, pas de campagne globale ni de rejeu inchangé annoncé. Prochaine action : examiner la disponibilité des identités de paire du cache déjà certifié avant de renforcer la borne pondérée du sous-graphe borné ; préserver probes payées, ownership, quotas et gardes, aucun solveur global non borné. Les dix anciens groupes et les essais fixes refusés576/552 restent exclus ; la composition à capacité admise conserve ces refus et ne compense aucune hausse. Conserver quotas, couvertures et clés figées ; aucune exception de fixture ou conformité globale. [Contrat d’étendue, quatre catégories](../test/benchmarks/reports/cbs-history-extent-contract-20261006/README.md), [Historique admis et groupes bornés, cinq catégories](../test/benchmarks/reports/cbs-admitted-clique-20261006/README.md), [Groupe après rétention, refus conservé](../test/benchmarks/reports/cbs-word-history-retention-rejected-20261006/README.md), [Rétention des clés, cinq catégories](../test/benchmarks/reports/cbs-node-retention-20261006/README.md), [Ordre portable et Studio, cinq catégories](../test/benchmarks/reports/cbs-integral-order-20261006/README.md), [Historique et refus, quatre catégories](../test/benchmarks/reports/cbs-word-history-rejected-20261005/README.md), [Métadonnées, cinq catégories](../test/benchmarks/reports/cbs-pair-metadata-20261005/README.md), [Priming, quatre catégories](../test/benchmarks/reports/cbs-mask-fixture-srp-20261005/README.md), [Slots, quatre catégories](../test/benchmarks/reports/cbs-slot-fixture-srp-20261005/README.md), [Cache compact, cinq catégories](../test/benchmarks/reports/cbs-cache-keys-20261005/README.md), [Groupes entiers, refus conservés](../test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md), [Objectif certifié, cinq catégories](../test/benchmarks/reports/cbs-certified-objective-20261005/README.md), [Toutes routes, cinq catégories](../test/benchmarks/reports/cbs-route-envelope-20261005/README.md), [Routes fixes, cinq catégories](../test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md), [Certificat radial, cinq catégories](../test/benchmarks/reports/cbs-radial-escape-envelope-20261005/README.md), [défaut numérique retenu](../test/benchmarks/reports/cbs-canonical-objective-probes-20261005/README.md).
    [Profil matriciel et cinq catégories](../test/benchmarks/reports/cbs-matrix-profile-20261004/README.md).
    Garder les limites physiques et seuils ; froid historique 251 puis 242
    dans le lot réduction/compaction, sans changement de quotas.
    [Mesures et trois catégories](../test/benchmarks/reports/cbs-support-shortcuts-20261004/README.md).

Chaque stratégie sélectionnable a sa propre unité, contrat explicite et
composition centrale. Moteur, budgets, objectif et géométrie restent partagés.
Les callbacks sont empruntés durant l'appel. Une extension publique exige
configuration/identités C++/C/Java/Studio et refus explicites de capacités.

## Critères d'intégration

Conserver les originaux 12/24, varier ordre, transformations, rayons, dynamique,
catalogues, topologie et sens, rejouer Recast édité et Studio. Comparer à
l'optimum exhaustif de catalogues finis indépendants. Les bornes restent
admissibles sous les contraintes du nœud ; aucune somme de paires partageant
un agent sans relaxation démontrée. Vérifier refus, annulation, absence de
publication partielle et libération des budgets. Gardes exacts de ressources
et temps contrôlés inchangés ; conserver les refus historiques. Aucune hausse
de quotas ou branche de fixture ; un timing inconclusif ne permet pas l'intégration.
