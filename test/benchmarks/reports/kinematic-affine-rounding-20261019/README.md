# Arrondi affine cinématique — 19 octobre 2026

Lot KIN-001, consommateurs PLAN-001 et parité ARCH-001. Référence livrée
`b06dfc036293a8991418e3759b7e94284635cab2`. Aucun réglage par défaut, quota, ABI,
seuil de stagnation ou précision d’arrivée modifié. Le lot corrige un refus
numérique ; il ne clôt pas la progression des quatre capsules lentes.

## Cause et contrat

Les neuf refus tracés dans les contrôles lents/transformés proviennent du
contrôleur. Dans les identités lentes, les enveloppes de dynamique passent,
puis le garde de position refuse son propre pas avant le support ; le rollout
remonte `noPath`. Les appels
instrumentés gardent ordre, nombre et résultats des callbacks ; les rapports
complets sont comparés hors temps. Certains autres refus de support restent
légitimes ; ce diagnostic n’efface pas les frontières de terrain.

Pour `product = float(v*dt)` puis `next = float(origin+product)`, la règle reste :

```text
abs(next-origin-v*dt) <= abs(product-v*dt) + demi-espacement(next)
```

Le double arrondi de l’idéal élargi peut majorer artificiellement l’erreur.
Contre-exemple capturé : `origin=-0x1.0563b8p4F`, `v=0x1.da023ep0F`,
`dt=0x1.111112p-6F`, `next=-0x1.04e55p4F`. Le calcul précédent compare
`9.540516678896438e-07 > 9.540516663353316e-07`, alors que les deux rationnels
exacts sont égaux à `4296666729/4503599627370496`. Ajouter un epsilon masquerait
le problème ; aucun epsilon n’est ajouté.

La voie rapide est conservée. Sur son refus, un contrat pur dans
`framework/math` certifie exactement **la même inégalité**, depuis les primitives.
Le service cinématique exige toujours le résultat de l’intégrateur partagé ;
un endpoint adjacent fabriqué est refusé. Le helper ne prouve pas cette identité
à la place du consommateur. Contrôleur, prévisions et vitesse réciproque utilisent
le même service. Le moteur dyadique borné existant n’est pas modifié.

Le commentaire d’implémentation justifie le degré deux, les 558 bits et le mot
de réserve : W=19, temps et scratch O(W), aucune rétention, allocation ni callback
sur les entrées du contrat, mode flottant conservé. C’est un correctif de calcul,
sans amélioration asymptotique ni gain CPU global revendiqué.

## Cinq catégories de validation

1. **Calcul indépendant.** La fixture native échoue sur le premier exemple avec
   l’ancien header, GCC13 et Clang22, puis ses 150 variantes passent : cinq
   captures distinctes, trois axes, deux signes et cinq échelles. Le contrat pur
   accepte la frontière fermée et refuse une borne réduite d’un ULP binaire64,
   dans les quatre modes d’arrondi, sans les modifier. Un oracle Python Fraction
   sur 116 362 entrées compare le noyau entièrement reconstruit sous GCC/Clang :
   zéro écart, 2 213 faux refus réparés et 30 084 endpoints fabriqués refusés.
   Ces quatre modes qualifient le calcul pur ; ils ne qualifient pas tout le
   contrôleur sous des modes flottants arbitraires.
2. **Consommateurs.** 109 contrats Windows et 109 Linux, Java FFM et publication
   locale passent. Les scopes conservent les anciens contrats, le corpus Recast,
   les mondes édités et les deux sens, ainsi que les modes exacts/bornés. Les deux
   nouveaux exécutables isolent framework seul et framework/fondation. Les six
   contrôles initiaux par plateforme, la revue stricte des trois unités, les
   deux tests ASan/UBSan et Memcheck passent ; zéro erreur et zéro bloc restant
   pour chacun des deux tests Memcheck. Ce n’est pas un sanitizer de tout Studio.
3. **Replays historiques.** Par plateforme, 24 scènes byte-identiques donnent
   20 navigations et 24 audits sûrs, sans arrivée historique perdue. Les quatre
   identités lentes restent `failed`, maintenant au pas 554. Leurs refus de
   prévision 183/122 et refus temporisés 180/120 deviennent zéro ; les compteurs
   ne s’additionnent pas. Les 18 Ground conservent 96 arrivées et 82 296 checks
   natifs des tubes ; 12/27 rapports changent sur points/traces, distance et une
   mesure de vitesse/jerk. Écart maximal par coordonnée : 0,000278472900390625 m ;
   distance cumulée : 0,00006118173041613773 m. Les valeurs dynamiques modifiées
   restent sous les plafonds utilisateur ; tous les autres faits, coûts et
   compteurs de ressources sont identiques bit à bit. Les refus 16/64 restent
   conservés. Huit catalogues CBS bornés gardent 192 arrivées par plateforme aux
   limites originales 1 s/64 Mio/facteur 1,25.
4. **Performance.** Les clients protégés des deux rôles sont recompilés contre
   leurs headers respectifs, aux options configurées ; aucun workload ou baseline
   changé. 19/21 liens sont identiques, mais les
   **21 contrats et comparaisons sont tous exécutés**, avec contrôles de référence.
   Tous passent. Médianes des liens modifiés, en ms :

| Benchmark | Référence | Correctif | Plafond conservé |
| --- | ---: | ---: | ---: |
| navigation-engine | 37.421835 | 37.229337 | 42.421835 |
| avoidance | 67.684825 | 67.222149 | 74.453308 |

   Quatre profils `cpu-clock:u` 499 Hz, DWARF 64 Kio, sans perte ni inconnu,
   conservent tous les faits natifs hors temps. Les inclusifs se recouvrent :

| Scène | Pas exécutés / plafond | Helper affine inclusif |
| --- | ---: | ---: |
| slower-0.8-identity-candidate | 554 / 1800 | 0.000 % |
| slower-1.2-identity-candidate | 554 / 1800 | 0.000 % |
| slower-0.8-quarter-turn-candidate | 1170 / 1800 | 0.000 % |
| faster-1.2-identity-candidate | 767 / 1800 | 0.000 % |

Une valeur échantillonnée à zéro ne démontre pas un coût nul.

Flammes inspectées : [identité0,8](slower-0.8-identity-candidate.png),
[identité1,2](slower-1.2-identity-candidate.png),
[rotation0,8](slower-0.8-quarter-turn-candidate.png),
[rapide1,2](faster-1.2-identity-candidate.png).

5. **Architecture et livraison.** Contrat mathématique sans dépendance de
   navigation, service de position unique, mêmes trois consommateurs ; aucune
   copie Java ni mode additionnel. Les constantes sont des invariants IEEE,
   jamais des réglages métier. Les 150 milieux sont rejoués directement en C++ ;
   leur campagne dédiée via C/Java reste non exécutée sous ARCH-001, même si
   les bindings historiques passent. La figure des refus et les quatre flammes
   ont été inspectées. Les anciens résultats et essais partiels sont conservés.

![Compteurs natifs et verdicts conservés](rounding-guard.png)

## Limites et prochaine action

Les quatre observations Windows après alerte conservent les préfixes natifs
des nouveaux runs sans prolongation,
32 états terminaux et 28 événements d’arrivée, sans perte individuelle, tous
dans les régions attribuées et utilisateur. Fin aux pas 1532/1638/1537/1631,
avec plafond original 1800 et les quatre verdicts `failed` conservés. Elles ne
réparent pas les contrôles de progression et ne deviennent pas quatre succès.

Prochaine action : attribuer la stagnation au choix/réemploi des intentions et
évaluer le raffinement en mouvement sous certificat complet, sans agrandir les
réglages. Les huit grands optimums CBS exacts restent hors clôture selon le
périmètre accepté ; ils ne sont pas déclarés résolus. PLAN-001/ARCH-001 et le
remaining restent partiels, 108 cases cochées et 104 ouvertes.

## Preuves et reproduction

`evidence.tar.xz` contient rapports natifs, entrées, scripts, politiques,
référence rouge, oracles, diagnostics et logs ; le manifeste vérifie chaque
membre par taille et SHA-256 après relecture. Les copies exécutables/objets et
`perf.data` bruts sont exclus, leurs identités sont conservées. Les runtimes
gelés de référence sont préservés ; aucune reprise partielle n’est livrée.
Le premier lancement Windows sans DLL MinGW, les refus de compilation et le
prototype n’ayant pas raccordé le consommateur réciproque restent dans les
preuves négatives. Les résultats finaux viennent du noyau entièrement reconstruit.

Depuis la racine, extraire l’archive dans `build/controller-brake-diagnosis-20261019`
pour consulter les commandes exactes des rapports `*-integration`,
`runtime-identity.json`, les oracles, replays, `benchmark_gate.py` et
`profile_views.py`. Les chemins `/home/riege`/`/tmp` désignent les captures de cette
machine ; sur une autre machine, reconstruire les deux révisions avec les mêmes
options et adapter ces chemins, sans remplacer les sorties historiques.
L’entrée maintenue pour les consommateurs est `tools/test/development.py
--scope motion-tracking --publication` ; ce scope ciblé ne remplace pas la
campagne historique décrite ici.
