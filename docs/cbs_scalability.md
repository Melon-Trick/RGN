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

[Diagnostic courant et comparaison des références publiées](cbs_research_diagnosis.md) :
charges physiques, coût des bornes et regroupement certifié des conflits ;
aucune comparaison de vitesse avec un solver externe dans ce lot.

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
    État courant : Objectif canonique corrigé dans la composition CBS : admission temporelle sous contrat, preuve dyadique complète et famille exacte/conservatrice séparées, parcours unique et slots64 conservés. Six régressions rouge/verte, deux substitutions chacune6 720 cas/31 248 feuilles, 12 240 admissions rationnelles et helper847/3 388. 405 domaines temporels/11 664 préfixes, arrivée physique vérifiée, chacun1 722 préfixes matching/48 transitions/48 seuils PMR/576 refus numériques ; 1 728 traces historiques exactes. Clang22/Linux et GCC13/Windows, CBS11/Recast18/coordination35 et Java/publication passent ; strict3, admission17/preuve7/plancher3/somme6/dispatch1, fixtures nouvelles≤17 après verify27→15. Dix Studio exacts, deux12 arrivées et huit24 refusés au quota ; 19 benchmarks identiques, navigation-engine et catalogues passent les comparatifs contrôlés sans gain CPU revendiqué. Les enveloppes toutes routes restent qualifiées hors moteur : la preuve exacte + encadrement corrige le coût global sans repayer leur couverture. Streaming échec/inconclusif, autres domaines/plateformes et SRP globale restent ouverts ; aucune qualification globale. Cache CBS courant : représentation relative sans perte56→32 octets,4096 slots inchangés sur les cinq replays ; cache premier contact2048 distinct, historique147 et objectif dyadique conservés. Contrat de représentation explicite, Full/Packed dans leurs fichiers et composition centrale par capacités, hash complet et fallback facturé ; aucune identité opaque hôte tronquée. Sélection directe possédée const, stockage/enrichissement/kernel partagés, propriétaire PMR non copiable/mobile ; aucun mode public ni ABI changé. Cinq catégories :3125 frontières,25 pools,16 dispatchs et départs extrêmes ;165120 requêtes et324 mondes/125712 requêtes physiques par représentation avec stratégies directe/possédée, transformations/échelles/quanta/ordres et refus hit. Clang/GCC Linux-Windows/ASan/UBSan, NDEBUG actif ; deux unités réelles strictes, nouvelles fonctions≤15/seuil17. Fonctions historiques constrainedPairBounds22 et retainedCapacityOwnership23 restent sous ARCH-001. CBS11/Recast18/coordination35/Gradle check-nativeTest-publication passent sur sources intégrées ;21 anciens consommateurs et cinq Studio par identité SHA bibliothèque/headless. Seul champ modifié dans les cinq replays : pic PMR−98304 octets ; comparateur exact initial rouge conservé, autres champs non temporels égaux, deux12 arrivées et trois24 au quota. Studio Windows réel, CTest domaine et launcher3 passent, deux captures inspectées.19/20 benchmarks byte identiques ; moteur absolu et huit rondes contrôlées, huit catalogues2/16/64/128 aller/retour avec41 métriques et timings natif/processus passent, seuils inchangés. Deux slots compact privé refusé contre cette nouvelle référence :24 pics PMR+37008/+17704/+35504, états+45/+21/+54 au million ;12 travail−2726/−71. Harness privé initial de substitution supersédé conservé puis corrigé :247680 requêtes/Direct-OwnedOffset-TwoChoice, collision3→2 et refus ; Linux Clang/GCC/ASan passent, Windows/strict/timing privés non qualifiés. Essais canoniques/intervalles toujours privés refusés ; seulement deux partitions couvertes sous historique optimiste, aucune garantie externe transférée. Focal privé mesuré le7 octobre :contrats Open/priorités et kernel/admission/rétention partagés ;256 traces/12288 pops,384 recherches/49152 combinaisons et56745 estimations héritées, refus numériques/PMR/ownership. 4096 plafonds rationnels, rouge1626 corrigé, Clang/GCC Linux-Windows/ASan pour coût1,25 ; strict contrôleur≤11/fixture≤7, seuil17 et recherche historique22 conservés. Coût1,25 :4/5 arrivées,24 aller920890 et transformé853290 contrôles/sécurité, retour24 au quota ;12 retour+109714 contrôles/+7072 PMR. Écart1,25 améliore les12 mais les trois24 restent au quota ;1,5 égale1,25 dans tous les champs non temporels de ces cinq scènes. Anciens consommateurs bornés18/21 :trois minimums exacts refusés, aucune substitution activée ;facteur1 reprend21/21 et les contrats exacts. Premier replay supersédé pour reconstruction chevauchée conservé ;mesures retenues sur binaires figés avec snapshots/SHA. Archive focal333 entrées/11604330 octets CRC/SHA Linux-Windows ; aucun CPU contrôlé, solver externe, mode public ou parité C/Java focal qualifiés ;main natif inchangé, les huit refus24 exacts restent ouverts. Open exact intégré le7 octobre :contrats Queue/Order/Factory séparés, heap PMR possédé non copiable/mobile, CbsFrontier conserve admission/quota/rebind/rétention ;CBS physique et MAPF consomment le même port, aucune variante focale ni ABI activée. Cinq catégories :48 traces/33952 opérations, ties/pointeurs/allocations/pics identiques au heap original ;état de factory move-only détruit avant utilisation, refus/canonical quota/clear/reprise et ownership ;Clang/GCC Linux-Windows/ASan/UBSan NDEBUG et anciens56/60 cas/128 recherches/16384 combinaisons/six bornes. Fixture stricte≤8 et nouveaux headers intégrés≤17 ;trois diagnostics initiaux conservés puis corrigés. Revue ciblée de deux unités intégrées, portée headers privée explicite ;inventaire élargi propriétaires inchangés searchReservationCbs22, MAPF path29/conflicts21/run67 reste ARCH-001/PLAN-001. Sources intégrées CBS11/Recast18/coordination35/Gradle check-nativeTest-publication et Studio Windows/CTest domaine/launcher3 passent, deux captures inspectées.23 anciens consommateurs C++/C CBS-Recast-MAPF et cinq Studio transférés par identité SHA bibliothèque/headless ;tous champs non temporels exacts, deux12 arrivées et trois24 au quota. 19/20 benchmarks byte identiques ;moteur absolu/huit rondes et huit catalogues2/16/64/128 aller-retour/41 métriques natif-processus passent sous contrôles stables/seuils inchangés ;moteur33.975→35.151ms, processus524.117→521.666ms, natif425.260→426.246ms, aucun gain CPU annoncé. Archive Open311 entrées/4526740 octets CRC/SHA Linux-Windows ;1486/1488 entrées natives source-like de référence inchangées, pas de qualification globale. Études ordinales privées et matrice complète le7 octobre :noyau focal sous Open possédé courant, borne/plancher/préférences séparés dans leurs fichiers ;512 traces/24576 pops coût/ties,768/36864 serial principal,16 ties forcés,4096 plafonds rationnels par compilation,384 recherches/49152 combinaisons et refus/ownership. Clang/GCC Linux-Windows/ASan/UBSan NDEBUG, deux unités strictes par variante, max11/17/11 et seuil17 inchangé. Inversion des ties égale le coût précédent dans tous les champs non temporels des cinq scènes ;serial principal3/5, perd24 aller, retour24 quota, transformé833189/coût132,683340. Coût guidé sur huit24 historiques :5/8 arrivées privées, travail920890/544321/870307/853290 aller-simple/mixte/ordre/repère et556050 retour mixte ;trois retours standard/ordre/repère au million. Deux12 arrivent, soit7/10 contre2/10 exact ;objectifs modifiés, oracle corps balayés sûr et quotas inchangés. Cinq références exactes complémentaires fraîchement rejouées, cinq héritées par identité SHA Open ;sources et binaires figés/vérifiés. Anciens21 consommateurs par variante18/21, trois minimums exacts toujours refusés et retenus. Topologies Studio :12/12 exact et12/12 coût privé sur entrepôt/corniche/anneaux/puits, aller-retour, LPA*/D* Lite Ground et Volume ordinaire explicite ;consommateurs/configuration/finalité/sécurité vérifiés sans relaxer les graphes fins. Archive ordinal472 entrées/19219734 octets CRC/SHA Linux-Windows ; aucun CPU contrôlé, mode public ou parité focale C/Java/Studio ;production native a147327f inchangée, ses huit refus24 exacts restent ouverts. Recherche CBS bornée publique intégrée le7 octobre :familles exact/boundedArrival sous CbsSearchStrategy, implémentations séparées et table immuable centrale ;kernel/admission/partitions/budgets/certificats/rétention communs, recherche11. Factory et plafond possèdent le facteur ;PMR non copiable/mobile, plancher/préférence/plafond sous contrats distincts, helper numérique technique partagé. Schéma commun exact/facteur1, ABI1.122 append64 avec préfixes40/48 et groupe64 conservés, queues partielles/reserved refusés ;contrat prouvant les vieux defaults indépendamment de la valeur produit. Java constructeurs4/5 préservés, configuration/transport uniquement ;Studio catalogue de capacités, sélecteur/facteur/scènes/snapshots/rapports et anciens documents exact/un. Cinq catégories :384 traces/18432 pops,2304 graphes/294912 combinaisons,16414 plafonds rationnels et ancien56/60 ;Clang/GCC Linux-Windows/ASan/UBSan NDEBUG. Trois facteurs physiques1/1,25/2 sur trois largeurs256 catalogues, optimum indépendant et corps balayés. Revue stricte unités/headers modifiés≤17, C main24→15 ;MAPF29/21/67 et anciennes fixtures22/23 restent ouverts. CBS15/Recast18/coordination36/Gradle check-nativeTest-Javadoc-publication et outillage passent. 49 Studio :dix exacts/dix bornés1,25/cinq facteur1, puis12 cartes par mode sur quatre topologies/deux sens ;oracles physiques tous passants, cinq exacts/facteur1 égaux hors temps et dix bornés identiques au privé retenu. Deux12 arrivent et cinq des huit24 bornés arrivent ;trois retours refusés, tous huit24 exacts refusés. Les six essais retours aux facteurs1,5/2 restent refusés sans hausse de quotas. Windows desktop/domaine/Studio borné et launcher3, deux captures inspectées. 19/20 benchmarks byte identiques sur références complètes compatibles avec leur ABI ;moteur absolu/huit rondes contrôlées et huit catalogues2/16/64/128 aller-retour/41 métriques et timings passent sous gardes originaux ;aucun gain CPU du focal qualifié. Admission bornée vérifiant IEEE binary64/arrondi au plus proche/subnormales graduelles via le service mathématique partagé ;trois autres modes d'arrondi refusés sans mutation de l'appelant sur quatre builds. Le changement final de binaire est requalifié par49 replays et six variantes de retours fraîchement exécutés, garde source stable passant ;scopes/Java/publication, Studio Windows, strict2 et benchmarks/catalogues contrôlés rejoués. Anciens refus de garde source et du gardien de test non déplaçable conservés. Contrats publics Doxygen et stratégie enregistrée ;garde global rouge sur12 en-têtes déjà non documentés dans HEAD, suivi LINT-002. Archive publique1004 entrées/24312814 octets CRC/SHA Linux-Windows ;1481/1496 entrées natives de référence inchangées. Aucun ticket clos ni qualification globale. Guidages privés de conflits refusés le7 octobre :préférences basse/haute/milieu sous contrat de score et ordre immuable, complétion séparée facturant les lectures manquantes au port original ;moteur/domaines/planchers/budgets/publication partagés. Par préférence/build :129 dimensions,46656 triples/politique,768 graphes appariés/1536 recherches/393216 combinaisons, Clang/GCC Linux-Windows/ASan/UBSan/NDEBUG ;six frontières quota/interruption/normalisation/unsupported/port nul pour la complétion. Quatre unités réelles strictes, maximum12/seuil17.20 replays physiques facteur1,25 :deux12 arrivées par préférence, trois24 retour/ordre/repère toujours au quota ;six retours1,5/2 complets encore refusés, sécurité/caps/configuration consommée conservées. Complet :travail12 aller220537→150488 et retour273689→170438, aucun gain CPU ;bas observé+840 PMR ordre/repère, milieu+78048 standard. Métadonnées privées ajoutent8 octets/nœud y compris exact :Option88→96/relatif104→112, architecture de stockage impropre à intégrer telle quelle. Aucun guidage activé ;source64/bibliothèque/headless de production78fc4abe inchangés, preuves publiques conservées par SHA. Archive419 entrées/3664546 octets CRC/SHA Linux-Windows, image native inspectée. Transitions privées qualifiées sous port de valeurs copiées :quatre builds/NDEBUG,768 graphes appariés par build égaux en résultat/travail/admission/PMR, revue réelle13/seuil17 et cinq replays identiques hors temps au relevé complet. Retours24 :107/142/142 parents sélectionnés au million,132/164/164 enfants préparés ;conflits réduits30,3%/26,8%/26,8%, routes encore ouvertes. Buffer privé2752512 octets hors PMR, aucune activation ni CPU/mémoire totale qualifiés. Archive102 entrées CRC/SHA Linux-Windows, figure inspectée. Travail CBS livré qualifié sous ports readonly/copiés :préparations691603/645078/645469 unités, partitions162789/209309/208950 sur les trois retours au million. Absence/interruption et unités déjà admises conservées, union des scopes sans double compte ;aucune nouvelle lecture physique, taille de Node inchangée. Quatre builds/NDEBUG et768 graphes appariés par build égaux en résultat/travail/admission/PMR ;revue réelle13/seuil17, cinq replays exacts hors temps. Premier refus de cycle de vie des ports corrigé, bibliothèque/headless privés byte identiques et replays transférés par SHA ;buffer327680 octets hors PMR, aucune activation/qualification CPU. Archive160 entrées CRC/SHA et image inspectée. Priorités ordinales privées plancher/axes/choix qualifiées sous contrats, Node88/104 inchangés :quatre builds/NDEBUG,768 graphes appariés par priorité/build,384 paires exact/facteur1 identiques en résultat/travail/admission/PMR ;ordres stricts32768 triples par score, revue réelle11/seuil17. Quinze Studio facteur1,25 sûrs/caps conservés :deux12 arrivent par priorité, trois24 retours toujours au million avec PMR augmenté. Axes réduit travail12 à141909/169695 ;choix égale axes hors temps sur cinq scènes, sans équivalence générale ni gain CPU. Sources/binaires livrés inchangés, aucune priorité activée ;archive163 entrées CRC/SHA et figure inspectée. Bornes unaire/retenue privées refusées :deux12 arrivées par politique, trois24 retours toujours au million avec PMR augmenté ;Node88/104 conservés, aucune activation/CPU/optimum fini élargi qualifiés. Quatre builds/NDEBUG,129 dimensions/trois échelles, refus numériques/cycle de vie/cache inconnu-noPath/interruption ;revue réelle12/13,seuil17. Copies de composition et producteur isolé corrigés, sources/binaires finaux identiques aux dix replays par SHA ;archive232 entrées CRC/SHA, image inspectée. Prochaine action :qualifier puis intégrer la sélection du conflit aux arrivées cumulées maximales, derrière le port existant, sur tous les catalogues/anciens consommateurs/Recast/Java et timings ;un rang ordinal ne remplace pas une preuve de collision ou de coût. ARCH-001/PLAN-001 restent ouverts. Les autres chantiers restent ouverts. [Bornes affaiblies refusées, quatre catégories](../test/benchmarks/reports/cbs-bound-effort-refused-20261007/README.md), [Priorités ordinales refusées, cinq catégories](../test/benchmarks/reports/cbs-progress-preferences-20261007/README.md), [Travail par phase, cinq catégories](../test/benchmarks/reports/cbs-work-scopes-20261007/README.md), [Transitions privées, cinq catégories](../test/benchmarks/reports/cbs-search-transitions-20261007/README.md), [Guidages privés refusés, cinq catégories](../test/benchmarks/reports/cbs-paid-guidance-20261007/README.md), [Observations courantes payées, cinq catégories](../test/benchmarks/reports/cbs-paid-current-observation-20261007/README.md), [CBS borné public, cinq catégories](../test/benchmarks/reports/cbs-bounded-public-20261007/README.md), [Composition du moteur et admission, cinq catégories](../test/benchmarks/reports/cbs-search-composition-20261007/README.md), [Guidage privé, huit grands cas et quatre cartes](../test/benchmarks/reports/cbs-focal-ordinal-20261007/README.md), [File exacte possédée, cinq catégories](../test/benchmarks/reports/cbs-open-contract-20261007/README.md), [Focal privé, cinq catégories et refus exacts](../test/benchmarks/reports/cbs-focal-probes-20261007/README.md), [Clés relatives compactes, cinq catégories](../test/benchmarks/reports/cbs-relative-key-layout-20261006/README.md), [Sélection relative, cinq catégories](../test/benchmarks/reports/cbs-relative-slot-contract-20261006/README.md), [Cache canonique refusé et intervalles, cinq catégories](../test/benchmarks/reports/cbs-canonical-reuse-20261006/README.md), [Filtre refusé et diagnostic courant, cinq catégories](../test/benchmarks/reports/cbs-cover-diagnosis-20261006/README.md), [Historique PMR16 refusé, cinq catégories](../test/benchmarks/reports/cbs-inherited-history-refused-20261006/README.md), [Noyau partagé CBS, cinq catégories](../test/benchmarks/reports/cbs-shared-graph-kernel-20261006/README.md), [Publication et inclusion, quatre catégories](../test/benchmarks/reports/cbs-minimum-publication-20261006/README.md), [Pli payé observé, quatre catégories](../test/benchmarks/reports/cbs-paid-fold-observation-20261006/README.md), [Composition du minimum, cinq catégories](../test/benchmarks/reports/cbs-minimum-composition-20261006/README.md), [Résultat payé typé, cinq catégories](../test/benchmarks/reports/cbs-paid-estimate-contract-20261006/README.md), [Forêts payées, refus et cinq catégories](../test/benchmarks/reports/cbs-forest-opportunity-refused-20261006/README.md), [Opportunité cyclique, cinq catégories](../test/benchmarks/reports/cbs-triangle-free-cycle-20261006/README.md), [Éligibilité retenue, quatre catégories](../test/benchmarks/reports/cbs-retained-eligibility-20261006/README.md), [Graphes retenus certifiés, quatre catégories](../test/benchmarks/reports/cbs-retained-graph-certificate-20261006/README.md), [Raffinement retenu CBS, cinq catégories](../test/benchmarks/reports/cbs-retained-assignment-20261006/README.md), [Plancher entier partagé, quatre catégories](../test/benchmarks/reports/integral-cycle-floor-20261006/README.md), [Matcher partagé, cinq catégories](../test/benchmarks/reports/shared-assignment-20261006/README.md), [Raffinement refusé, quatre catégories](../test/benchmarks/reports/cbs-refinement-refusals-20261006/README.md), [Sélection du travail et bornes natives, cinq catégories](../test/benchmarks/reports/cbs-pair-work-20261006/README.md), [Perte gloutonne et diagnostic, quatre catégories](../test/benchmarks/reports/cbs-greedy-group-loss-20261006/README.md), [Provenance positive et refus, cinq catégories](../test/benchmarks/reports/cbs-positive-observation-20261006/README.md), [Présence du cache refusée, quatre catégories](../test/benchmarks/reports/cbs-cached-identity-refused-20261006/README.md), [Graphe partagé et rétention, cinq catégories](../test/benchmarks/reports/cbs-cycle-retention-20261006/README.md), [Présence du cache et diagnostic, quatre catégories](../test/benchmarks/reports/cbs-retained-identity-20261006/README.md), [Contrat d’étendue, quatre catégories](../test/benchmarks/reports/cbs-history-extent-contract-20261006/README.md), [Historique admis et groupes bornés, cinq catégories](../test/benchmarks/reports/cbs-admitted-clique-20261006/README.md), [Groupe après rétention, refus conservé](../test/benchmarks/reports/cbs-word-history-retention-rejected-20261006/README.md), [Rétention des clés, cinq catégories](../test/benchmarks/reports/cbs-node-retention-20261006/README.md), [Ordre portable et Studio, cinq catégories](../test/benchmarks/reports/cbs-integral-order-20261006/README.md), [Historique et refus, quatre catégories](../test/benchmarks/reports/cbs-word-history-rejected-20261005/README.md), [Métadonnées, cinq catégories](../test/benchmarks/reports/cbs-pair-metadata-20261005/README.md), [Priming, quatre catégories](../test/benchmarks/reports/cbs-mask-fixture-srp-20261005/README.md), [Slots, quatre catégories](../test/benchmarks/reports/cbs-slot-fixture-srp-20261005/README.md), [Cache compact, cinq catégories](../test/benchmarks/reports/cbs-cache-keys-20261005/README.md), [Groupes entiers, refus conservés](../test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md), [Objectif certifié, cinq catégories](../test/benchmarks/reports/cbs-certified-objective-20261005/README.md), [Toutes routes, cinq catégories](../test/benchmarks/reports/cbs-route-envelope-20261005/README.md), [Routes fixes, cinq catégories](../test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md), [Certificat radial, cinq catégories](../test/benchmarks/reports/cbs-radial-escape-envelope-20261005/README.md), [défaut numérique retenu](../test/benchmarks/reports/cbs-canonical-objective-probes-20261005/README.md).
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
