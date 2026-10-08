# CBS : les trois preuves de paire du groupe choisi sont absentes

PLAN-001 / ARCH-001, 8 octobre 2026, produit `e265fbd0`.

**Le groupe physique choisi n'a aucune des trois preuves de paire disponibles
au snapshot observé.** Son optimum conjoint dépasse les seules unaires connues,
mais la projection globale reste dominée. Cela ne prouve ni une dépendance
supérieure à toutes les paires, ni que ces paires sont indépendantes. Prototype privé.

## Cinq catégories de validation

1. **Calcul indépendant et anciens lots.** Deux configurations, quatre builds
   chacune : Clang22/GCC13 Linux, GCC13 Windows, ASan/UBSan, NDEBUG. Par build,
   144 graphes de preuves connues (huit graphes, six permutations, trois échelles)
   comparés à une énumération indépendante de vecteurs entiers d'incréments ;
   aucun arrondi vers une couverture binaire. Dix-sept frontières : six états
   de métadonnées et requête invalide, port absent/présent, sept interruptions
   et refus host. Anciens lots conservés : 86 016 compositions extérieures,
   21 frontières, 18 432 projections relatives et 18 432 ordinaires, route63,
   768 graphes/288 optima/393 216 identités. Sept configurations et quatre
   factories privées passent.
2. **Architecture, ressources et rouge/vert.** Capture de preuves sous contrat
   distinct, port diagnostic explicite et optionnel ; composition centrale,
   dispatch immuable. Snapshot et scope RAII séparés du calcul de borne ; moteur
   relatif, lecteur retenu et kernel entier du triangle réutilisés. Aucune
   nouvelle résolution de paire. Absence/normalisation/incompatibilité ne
   devient pas une preuve ; NoPath complet ne publie pas un NoPath global.
   Lectures canoniques des IDs : le mutant qui supprime seulement leur tri
   compile puis échoue sur « known retained pair order ». Strict des deux
   fixtures/headers ≤17 et natif propre, sans suppression nouvelle. Refus
   initiaux de complexité/fixture et course du lien temporaire retenus et réparés.
   Le lecteur emprunté conserve ses propres admissions et règles PMR ; une
   lecture peut initialiser son pool si vide. Ici le cache racine existe déjà.
   Capture copiée sur pile, aucune nouvelle publication ou restitution de quota.
3. **Dix-huit replays physiques.** Six contrôles, six compositions extérieures
   historiques, six relevés ; deux12, quatre24, aller/retour, ordre et repère.
   Contrôles et compositions précédentes identiques hors temps. Sécurité et
   caps originaux1 000 000/4 096/64MiB respectés. Deux12 arrivent sans groupe ;
   quatre24 calculent une borne complète mais restent au million et n'arrivent
   pas. Sept admissions privées sur chaque grand cas, mêmes admissions totales.
4. **Diagnostic et coût mesurés.** Trois paires absentes dans les quatre groupes ;
   cause de l'absence (non calculée, non retenue ou identité) non établie.
   Borne connue16,966667551547289, égale à la somme unaire. Optimum conjoint
   17,800000928342342 à l'aller et18,23333428427577 ailleurs : marge0,83333337679505348
   ou1,2666667327284813 sur les unaires seulement. Projection extérieure
   117,66667280346155/118,76667286083102 toujours sous la borne livrée
   117,73333947360516/119,00000620633364/119,13333954662085 (repère).
   Capture : neuf contrôles supplémentaires, six admissions explicites et
   trois lectures internes. Scope observé213 inclut aussi204 contrôles de la
   borne déléguée. Aucun temps CPU ni gain d'arrivée revendiqué.
5. **Provenance et figure.** Les41 fichiers finaux correspondent aux copies
   de build, fixture incluse. Référence Linux2c63cb3 vérifiée, headers main après
   les privés ; ledgers working/Git distincts et CRC/SHA vérifiés. Delta contre
   le lot extérieur, refus et producteurs retenus. Figure du framework inspectée,
   axes communs. Seize paquets copiés,4224 octets sur pile, zéro record perdu ;
   mémoire totale, verrous externes et qualification globale non établis.

| Cas | Composition extérieure | Avec relevé | Surcoût | Admissions totales | Arrivées |
| --- | ---: | ---: | ---: | ---: | ---: |
| 12 aller | 1 397 | 1 397 | 0 | 817 | 12 |
| 12 retour | 1 397 | 1 397 | 0 | 53 | 12 |
| 24 aller | 71 922 | 71 931 | 9 | 369 | 0 |
| 24 retour | 105 409 | 105 418 | 9 | 197 | 0 |
| 24 ordre | 104 056 | 104 065 | 9 | 207 | 0 |
| 24 repère | 103 109 | 103 118 | 9 | 227 | 0 |

![Relevé des preuves connues](known-pair-comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Barres : comptes totaux
natifs ; le tableau isole la tentative. Aucune comparaison de temps.

## Décision et suite

Ne pas activer ce relevé ni la composition. Mesurer une sélection ancrée dans
une paire positive déjà certifiée, complétée par un acteur en contact courant,
sous les mêmes budgets et contrats. Séparer preuve de dépendance et contact
physique ; aucune paire absente ne devient indépendante, aucun solve gratuit.
Comparer les preuves réellement conservées, la borne conjointe et la projection
utile avant toute intégration. Les [heuristiques WDG](https://www.ijcai.org/proceedings/2019/0063.pdf)
distinguent collisions courantes et dépendances d'alternatives ; leurs mesures
de vitesse ne sont pas transférées à RGN.

Capacité relative : masques canoniques, horizon fini, objectif d'arrivée préparée
et admission temporelle du même snapshot. Différences parentes et identités
éliminées explicitement non supportées. Les quatre autres grands cas, Recast,
Java, GUI et timings contrôlés ne sont pas rejoués. Node88/104, entrées64/56 et
ABI1.122 produit inchangés. Exact large conserve huit refus historiques ; le
borné conserve ses arrivées datées. Aucun ticket clos ni qualification globale.
[Lot extérieur](../cbs-relative-outside-groups-20261008/README.md).

Sources finales, delta, producteurs, scènes et refus dans evidence.zip ;
binaires privés sous build avec SHA. Aucun seuil ni ancien test supprimé.

Schéma du relevé :les tableaux `states` et `lower` suivent les paires locales
(0,1),(1,2),(0,2),dans le groupe `actors`.

Correction du schéma et du vérificateur :trois catégories,cas asymétrique
rouge avant/vert après,lecture des traces avec ordre explicite,CRC/SHA et
ledgers Windows/Linux/Git. Les données natives sont inchangées ;aucune
nouvelle qualification de comportement ni campagne native répétée.
