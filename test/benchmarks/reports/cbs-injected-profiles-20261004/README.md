# CBS : recherches de bandes et attribution injectée

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `2671a4ad` ; production
native `105d12f8` inchangée. Le cache de bandes représente moins de0,52 %
des contrôles sur les originaux12 et moins de0,233 % sur les huit24.
Une indexation n’est pas essayée : son gain maximal sur les lectures observées
est faible, tandis que ses comparaisons/déplacements doivent rester payés.
Cette attribution n’est ni un modèle CPU ni une garantie de progrès.

## Cinq catégories

1. **Certification physique substituée** : stratégie originale appelée,
   sans scan recopié. Baseline/observée, chacune216 configurations,20 952
   demandes,198 préfixes payés, cinq identités ; fingerprint exact
   `15076468333398571159`. Échelles0,001/1/10000, trois axes/translation,
   origines0/64, quantums0,25/0,5, orientations/ordres et bandes disjointes.
   PMR libéré, résultats et traces identiques. Cinq gardes de compteurs :
   hit sans oracle, miss sûr, deux quotas de scan, invocation physique refusée.
2. **Admission observée** : original délégué avant observation,24 cas /
   120 paires d’appels exactes, quotas0/1/3, compteur préexistant, deadline,
   annulation entrante/configurée, host refusant ou levant avant/après succès.
   Aucun travail refusé attribué ; état/polls exacts. Un test de propriétaires
   séparés sur deux threads et un dépassement129 sites pour128 slots :
   overflow explicite, jamais suppression silencieuse d’une charge.
3. **Studio actuel** : dix profils de bandes et quatre profils des sites.
   Tous les champs non temporels reproduisent exactement les sorties de
   certification intégrée : routes/coûts, états, contrôles, scratch, arrivées,
   diagnostics et oracle des corps balayés. Deux12 arrivent ; huit24 restent
   refusés au million, zéro arrivée. Chaque somme des sites égale le compteur
   natif ; aucun overflow. Deux fins de certification partielles conservées
   dans les variantes ordre/repère, jamais annoncées comme complètes.
4. **Architecture/revue** : ports d’observation explicites noexcept,
   adaptateurs déléguant les stratégies originales, compteurs propriétaires
   séparés de l’I/O ; composition locale, aucun singleton/thread_local.
   Caches/budgets/PMR natifs inchangés, aucun callback diagnostic sous verrou.
   Reporters non copiables détruits après le verrou. Quatre unités strictes
   passent après réparation des includes/RAII ; complexités retenues.
   Exécutables instrumentés bit-identiques avant/après revue, contrats rejoués.
   Ces compteurs de stack sont hors PMR : pas de mémoire totale ni CPU qualifié.
5. **Isolation et anciennes preuves** : sources facturées figées et égales à
   main, bibliothèque/runner de production inchangés ;20 benchmarks identiques
   au lot105d12f8. Recast18, coordination35/Java/publication, CBS11 et timing
   navigation-engine/huit catalogues gardent leurs dates via cette identité ;
   aucune campagne large inchangée répétée.20/21 absolus/streaming en échec
   ou inconclusif conservés. Gardes imports Java/RGN/IDE/diff passent ; figure
   inspectée. Aucun code expérimental intégré ni source retirée/dossier vide créé.

| Scène | Hits / demandes | Cache maximal | Lectures payées | Part du travail |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 215/244 | 28 | 3622 | 0.5143 % |
| catalog-12-volume-True | 0/6 | 5 | 15 | 0.0091 % |
| catalog-24-volume-False | 68/107 | 39 | 1812 | 0.1812 % |
| catalog-24-volume-True | 19/70 | 51 | 1717 | 0.1717 % |
| catalog-24-volume-False-mixed | 121/142 | 21 | 1695 | 0.1695 % |
| catalog-24-volume-False-order | 64/104 | 39 | 1784 | 0.1784 % |
| catalog-24-volume-False-transform | 58/101 | 43 | 1905 | 0.1905 % |
| catalog-24-volume-True-mixed | 84/120 | 36 | 2327 | 0.2327 % |
| catalog-24-volume-True-order | 23/75 | 52 | 1929 | 0.1929 % |
| catalog-24-volume-True-transform | 26/79 | 52 | 1937 | 0.1937 % |

Les invocations physiques enregistrées ne sont pas les contrôles physiques :
une invocation peut coûter plusieurs unités, réutiliser un autre cache ou refuser.
`records` ne compte qu’après admission ; starts/completions gardent la distinction
d’une certification interrompue. Aucun gain futur n’est déduit des hits.

| Original | Comparaison + descentes | Fermeture | Propagation |
| --- | ---: | ---: | ---: |
| catalog-12-volume-False | 200945 | 43200 | 86400 |
| catalog-12-volume-True | 68922 | 864 | 1728 |
| catalog-24-volume-False | 278967 | 64512 | 129024 |
| catalog-24-volume-True | 446339 | 40320 | 80640 |

À24, géométrie+descentes=278 967/446 339, soit27,90/44,63 % ; fermeture+
propagation=193 536/120 960. Les lignes originales166/193 de delay_bands et
212 de trajectory_index sont conservées ; les descentes overlap ne disparaissent
pas de la famille géométrique. Les fichiers/lignes bruts restent dans les JSON.

![Charges mesurées sur les quatre originaux](work-charges.png)

Bleu : certificats géométriques/descentes ; violet : contraintes et admission
temporelle ; orange : cache relatif physique ; gris : bornes/sélection ; vert :
autres contrôles. Barres inférieures vertes : arrivées ; rouges : refus au quota.
Même échelle des parts, métriques mesurées au-dessus des barres.

Prochaine expérience : fermeture sous contrat qui omet les diagonales garanties
nulles par l’admission d’un parent fermé sans nouveau cycle positif. Vérifier
les matrices int64, préfixes/refus et consommateurs réels avant intégration.
PLAN-001/ARCH-001 restent ouverts, aucune qualification universelle.
Le producteur a d’abord comparé le timing brut, champ variable : comparaison
corrigée sans refaire le premier replay terminé. Les diagnostics initiaux
d’includes/RAII sont conservés ; ils ne sont pas des échecs fonctionnels natifs.

`evidence.zip` : **179 entrées**, **1791560 octets**,
SHA-256 `304ce77aaa1e64340659f1d4e8d3c723da495a3687e3deceeb8b7a72781c532f`. CRC, tailles, hashes et contenu relus.
