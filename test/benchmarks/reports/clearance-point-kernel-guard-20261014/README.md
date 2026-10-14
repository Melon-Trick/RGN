# Clearance et piles générales — prototype rejeté — 14 octobre 2026

**Production conservée à `8622246c` ; seuls les gardes numériques sont ajoutés.**
La suppression d’appels externes dans les projections/normes de clearance ne
suffit pas à établir un gain CPU convaincant. Le prototype et son header privé
ont été retirés après vérification des consommateurs/CMake/scripts. Ses sources,
identités SHA, sorties et captures restent des entrées de validation dans le ZIP.
Aucun réglage, mode, ABI, algorithme, allocation ou cache nouveau en production.

Cinq catégories de preuve :

1. **Numérique indépendant** : 600 020 projections/distances/normes par
   compilateur GCC13 et Clang22, UBSan, quatre modes FENV, bits/flags/errno exacts.
   Zéros signés, subnormales, valeurs normales extrêmes et débordements inclus.
   Les mesures utilisent des appels indirects opaques pour empêcher une
   élimination de la seconde évaluation à travers `feclearexcept` ; un oracle
   appelle la formule d’origine, l’autre le port public réellement lié.
2. **Sensibilité des gardes** : quatre mutations intentionnelles compilent puis
   échouent, sur les deux compilateurs : terme z retiré de la norme ou projection
   x non bornée. Logs et mutations conservés. Les oracles de fallback et de rangée
   utilisent aussi les formules indépendantes, sans suivre une façade modifiée.
3. **Préservation des cartes** : trois catalogues originaux, exact/borné,
   24/12 agents, aller mixte et retour avec permutation ; référence/candidat et
   leurs deux compteurs gardent tous les champs hors temps, routes et ressources.
   Zéro pas simulé : aucun nouveau succès d’arrivée ni optimum exact revendiqué.
4. **Consommateurs restaurés** : scope `volume-clearance` **10/10** Windows
   GCC13 Release via `tools/test/development.py`, reçu
   `20261014-075656-243738d1`. Le checksum Git des quatre fichiers
   de production restaurés est vérifié. La suite Studio 102/102 et les 21 anciens
   benchmarks restent leurs preuves datées du 13 octobre ; ils ne sont pas
   présentés comme une nouvelle campagne globale dans ce lot sans changement de
   production.
5. **CPU complet et contrôlé** : huit triplets sans instrumentation, chauffe,
   CPU0, caps historiques 1M/4096/64 Mio ; vrais profils distincts `cpu-clock:u`
   199 Hz, DWARF32 K, sources et sorties vérifiées. Aucun autre travail lourd
   exécuté simultanément. Captures du 13 octobre ; validation restaurée du 14.

| Catalogue original | Projections externes | Distances externes |
|---|---:|---:|
| catalog-24-volume-False-mixed-exact | 4,813,398 → 2,664 | 27,357,131 → 22,546,397 |
| catalog-24-volume-True-order-bounded_arrival | 4,462,997 → 2,108 | 25,686,960 → 21,226,071 |
| catalog-12-volume-False-bounded_arrival | 1,231,528 → 716 | 8,957,047 → 7,726,235 |

Compteurs isolés, sans mesure CPU. Sur le mixte, 4 810 734 appels de chaque
primitive disparaissent ; calculs, feuilles occupées et consultations restent
conservés. L’essai initial limité au fallback de rangée ne supprimait pas ces
appels sur les trois cas ; la capture et le désassemblage ont conduit à la borne
propagée utilisée par `clearanceAt`, puis à ce second essai isolé.

Mesure de **`build_ms`**, construction/préparation native complète, 0 pas :
référence médiane **18763.477 ms**, prototype
**17953.619 ms**, second contrôle de la même référence
**18138.962 ms**. La non-régression passe la politique historique, mais le gain
brut de 4.32 % devient
1.02 % face au contrôle ; dispersion et
petit effet empêchent d’en faire une optimisation qualifiée. La confirmation a
été interrompue extérieurement après six triplets complets : conservée, exclue
de toute qualification et sans relance choisie pour obtenir un résultat vert.
Le `recovery_ms` émis par le rapport n’est pas un chrono CBS isolé.

## Lecture des piles générales

Cette capture contient un rebuild monde/routes/catalogue exact, sans exécution
physique ni 256 previews répétés. Les parts **inclusives se recouvrent** et ne
s’additionnent pas. Référence : routage incrémental 16,53 %, fallback clearance
14,46 %, sampling de segment 14,15 %, pression 7,59 %, scheduler CBS 0,20 %.
Le tas `State::fix` apparaît à **5,18 % en temps propre**. Cela justifie une
hypothèse distincte sur les réparations à clé complète inchangée ; aucun gain
n’est encore attribué à cette hypothèse. Filtre Volume, projection segment/boîte,
codage spatial, lookup et normalisation restent visibles dans les tables brutes.

Profondeur des piles inconnue : référence parents/feuilles 0/0 % ; prototype
parents 0,0279 %, feuilles 0 %. Les profils attribuent le coût, ils ne remplacent
pas les mesures contrôlées. Les hauteurs indiquent la profondeur d’appel ; la
largeur la fraction de CPU de chaque capture, avec noms abrégés uniquement pour
l’affichage et somme des poids conservée. Les couleurs identifient les symboles.

![Appels externes, même échelle par primitive](calls.png)
![Préparation native contrôlée ; candidat désigne le prototype rejeté](timing.png)
![Piles de référence](reference-flamegraph.png)
![Piles du prototype rejeté](candidate-flamegraph.png)

Les [SVG référence](reference-flamegraph.svg) et
[prototype](candidate-flamegraph.svg) permettent la recherche de symboles.
[Résumé](summary.json), [preuve complète](evidence.zip),
[perf référence](perf-reference.zip), [perf prototype](perf-candidate.zip) et
[manifeste CRC/SHA](manifest.json) conservent la lignée, les entrées originales,
les sources exactes du prototype, les producteurs et tous les échecs/interventions.
Chaque archive perf reste sous 50 Mio et a été relue entièrement.

**Suite :** mesurer séparément les réparations de priorité du noyau partagé
LPA*/D* ; ne retirer un `fix` que si la clé recalculée complète et l’identité de
nœud préservent l’ordre, puis rejouer mutations, budgets, copies, Recast,
anciens benchmarks et Studio avant intégration. Huit grands exacts restent
refusés au quota original ; `remaining` et ARCH-001 restent ouverts.
