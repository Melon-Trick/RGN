# CBS : matrices signées sur un octet

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `8cac224d` (production native
`266ccd31`). Les matrices utilisaient int16 même pour le cap Studio de 100 ticks.
La composition choisit désormais int8 si toute la plage admise tient jusqu’à 127,
int16 jusqu’à 32 767, puis le porteur int64. Calculs int64, indexation, ordre des
états, fermeture, propagation et contrôles restent partagés et inchangés.
Pour 24 agents, contenu d’une matrice **1 104 → 552 octets (−50 %)** ; cette
mesure ne représente pas une division par deux du scratch ou de l’application.
Les essais de fermeture et de propagation rejetés restent exclus de main.

## Cinq catégories

1. **Contrats numériques et disposition** : 255 valeurs signées et 65 025 ordres,
   diagonales zéro/lecture immuable sans mutation. 27 choix aux seuils 126/127/128,
   32 766/32 767/32 768 et jusqu’à INT64_MAX/4 ; 378 cas numériques/3 024 préfixes
   budget/annulation, 5 376 insertions comparées à la matrice dense indépendante.
   Tests historiques dense/int64 conservés, mêmes matrices partielles et charges.
2. **Ressources et refus** : 112 admissions PMR, tailles 1/2/3/8/12/24/64 ; byte 128
   et int16 32 768 refusés avant allocation/troncature. Six plafonds réels :
   ancien format 0/6 (bad_alloc), nouveau 6/6 ; tous les leases libérés.
3. **Anciens lots et frontières** : cinq consommateurs CBS recompilés contre
   les headers candidats. Deux substitutions d’admission sur byte, chacune 504
   cas/4 032 préfixes ; ancienne fermeture influente 3 423 cas/178 608 horaires/
   35 951 préfixes, contradictions sans clone 48 cas, matching ordinaire/forwarded
   et normalisation avec matrices/masques byte combinés. Main : CBS 11/11,
   Recast 18/18 (mondes édités et deux sens), coordination 35/35 et Gradle
   nativeTest/Javadoc/publication locale passent. Java compilé une fois par Gradle.
   Première tentative Java non démarrée : droit d’exécution du wrapper perdu
   lors de la restauration Linux. Droit local rétabli et seul graphe Gradle
   repris ; refus initial conservé, 35 tests natifs non répétés.
4. **Studio et performance** : dix scènes 12/24, aller/retour, corps/ordre/repère.
   Tous les champs hors timing/scratch exacts, dix pics plus bas, mêmes états et
   quotas. Huit catalogues natifs, 8 rounds intercalés : référence
   490.790 ms, candidat 504.489 ms,
   contrôle 507.866 ms,
   garde 10 %/5 ms inchangé PASS. **Aucun gain CPU revendiqué.**
   Seul benchmark navigation-engine change : contrat absolu et comparatif
   contrôlé passent ; 19 autres binaires exacts héritent leurs preuves datées.
   **20/21** reste le bilan absolu avec streaming en échec/inconclusif conservé,
   sans retry ou seuil relaxé ; ce bilan n’est pas une campagne globale nouvelle.
5. **Architecture et conventions** : dispositions int8/int16 dans leurs fichiers,
   `ReservationBoundedDifferenceBoundsWord` partagé sous contrats existants de
   layout/vue readonly/mutable, composition typée centrale ; le domaine possède
   ses snapshots PMR, aucune largeur conditionnelle dans les algorithmes.
   Pas de nouveau mode public, conversion ABI ou copie Java. Fixtures réparées :
   préfixes et admission PMR partagés, numérique 29 → 17, mémoire 25 → 1 ; noyaux
   et orchestrateurs antérieurs gardés (split 13, propagation 19).
   Trois includes explicites corrigés dans le nouveau consommateur ; lint strict
   main 3/trial 3 passe, inventaire cognitif séparé conservé (aucun seuil supprimé).
   Imports Java, identité RGN, racines IDE et diff passent ; carte des frameworks
   actualisée, figure inspectée. Aucun fichier retiré/package devenu vide.

| Scène | Scratch référence (octets) | Scratch actuel | Delta |
| --- | ---: | ---: | ---: |
| catalog-12-volume-False | 3243208 | 3203476 | -39732 |
| catalog-12-volume-True | 2812464 | 2811540 | -924 |
| catalog-24-volume-False | 5401392 | 5339568 | -61824 |
| catalog-24-volume-True | 5268288 | 5230200 | -38088 |
| catalog-24-volume-False-mixed | 6039360 | 5960976 | -78384 |
| catalog-24-volume-False-order | 5391584 | 5331968 | -59616 |
| catalog-24-volume-False-transform | 5308704 | 5250192 | -58512 |
| catalog-24-volume-True-mixed | 5964560 | 5896664 | -67896 |
| catalog-24-volume-True-order | 5287784 | 5245832 | -41952 |
| catalog-24-volume-True-transform | 5301248 | 5257640 | -43608 |

![Pic scratch natif mesuré, même axe pour les dix scènes](resources.png)

Vert : pic plus bas, axe commun en octets ; Linux x86_64, Clang 22 Release,
CPU, mêmes configurations enregistrées. Deux scènes 12 arrivent ; les huit 24
restent au million de contrôles, zéro arrivée, physique `not_simulated`.
L’audit global ARCH-001, progrès/limites physiques PLAN-001, mémoire totale,
streaming REG-002 et autres plateformes restent ouverts. Les campagnes finies
ne démontrent pas un progrès universel ni la conformité architecturale globale.

## Preuves retenues

[Résumé](summary.json), [mesures Studio](measurements.json), [gardes](guards.json),
[stdout matrices](difference-bounds-full.log), [stdout domaine](domain-contracts-full.log),
[manifest SHA-256](manifest.json), [archive](evidence.zip).
Archive : 292 entrées, 1372188 octets,
SHA-256 `bde59b117be20ba358658aec1db9a3c6509f2096cf56743db26e94062634462d`. Sources finales/originales, producteurs, commandes,
logs, scènes et comparatifs y sont retenus. Aucun binaire n’est publié ; hashes
et références locaux sont gardés. Production intégrée bit-identique au candidat
isolé qualifié. Référence et seuils inchangés ; aucune intégration des essais rejetés.
