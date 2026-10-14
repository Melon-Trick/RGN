# Ground : congestion, réservations et coût des prévisions

Diagnostic du 14 octobre 2026, PLAN-001. Aucun changement de production,
de quota, de watchdog ou d'ABI. Les neuf blocages restent ouverts.

## Résultat et périmètre

| Catégorie | Observation retenue | Verdict limité |
| --- | --- | --- |
| Matrice locale Linux | 27 exécutions, neuf scènes et trois ordres ; 18 arrivées complètes, neuf blocages ; audit continu des corps passant dans les 27 | Matrice refusée, anciens succès conservés |
| Garde historique Windows | `development.py --scope editor-crowd-diverse`, 8/8 CTest : six scènes × trois ordres, quatre ordres du cercle historique et oracle | Garde ciblé passant ; ne remplace pas la matrice complète |
| Politiques explicites | Neuf pilotes : congestion, réservations prioritaires, combinaison, sur trois géométries originales | Aucun pilote ne résout son groupe ; six refus d'admission avant tout mouvement |
| Isolation et décisions | Quatre acteurs du trou testés seuls, avec et sans réservation : 8/8 arrivés ; observateur sur deux groupes, tous champs natifs hors durées identiques | Routes individuelles faisables dans ce périmètre ; interaction collective encore bloquée |
| Profils CPU et prototypes | Deux profils complets jusqu'au blocage, aucune pile inconnue ; quatre propositions privées évaluées et écartées | Attribution exploitable ; aucun gain de performance ni correctif livré |

Les matrices utilisent les scènes originales de `crowd_scenarios.py`, les ordres
initial, inverse et mélange 19, 1 800 pas et le timeout de 120 s inchangés.
Elles désactivent trafic et réservations. Le contrôleur, les dynamiques,
les régions d'arrivée et les budgets sont conservés. Les nouvelles politiques
sont des pilotes supplémentaires, pas une réparation de ces fixtures.
La physique hôte reste `not_simulated` ; les audits de balayage ne la remplacent pas.
La transformation du 2 octobre reste une preuve historique, non rejouée ici.

| Cas original | Initial | Inverse | Mélange 19 |
| --- | ---: | ---: | ---: |
| Passage, 64 acteurs | 20/64 | 21/64 | 21/64 |
| Trou, 64 acteurs | 0/64 | 0/64 | 0/64 |
| Flux opposés, 64 acteurs | 0/64 | 0/64 | 0/64 |

Le runner s'arrête au premier échec : zéro arrivée ne signifie pas zéro mouvement.
Les anciens 23–25/64 ne sont pas la mesure actuelle.

## Cause circonscrite

Sur le trou initial, 263 frames admettent une prévision certifiée, sans refus
de budget ni de prévision finale. Le cumul atteint 1 304 377 pas de prévision
et 3 811 482 tests de paires, environ 4 960 et 14 492 par frame ; les plafonds
par admission sont 8 192 et 100 000. Le pic retenu est 435 792 octets pour
2 097 152 autorisés. Les cumuls et moyennes ne sont pas des maximums par frame ;
l'absence de refus vient des compteurs d'issues, pas de cette moyenne.

L'observateur conserve exactement les décisions : sur le trou, 4 027 propositions
ordinaires rencontrent un autre corps et 35 sont refusées par le support ;
sur les flux opposés, 4 144 et 38. Le groupe conserve alors une solution d'arrêt
sûre, qui peut néanmoins échouer au contrat de progression. Aucune preuve
de vivacité ne découle de ce certificat d'arrêt.

Les acteurs 1, 17, 60 et 63 du trou arrivent seuls, respectivement en
741, 685, 596 et 832 pas, avec et sans réservation ; routes identiques à celles
du groupe. Cela isole une difficulté d'interaction, sans établir que toute
géométrie ou tout suivi individuel est correct.

Le pilote congestion active réellement `traffic_routing` sur les acteurs :
318 vérifications/7 remplacements dans le passage, 64/2 autour du trou,
192/0 dans les flux opposés. Résultats : 19/64, 0/64 et 0/64 arrivées.
Les pilotes prioritaires et combinés activent admission, départ différé et
catalogue avec leurs paramètres existants : six refus, zéro pas exécuté.
La sécurité de leur état initial n'est pas une validation d'exécution réservée.
Un routage individuel moins congestionné n'ordonne donc pas à lui seul les départs.

## Profils réellement exécutés

`perf cpu-clock:u`, 199 Hz, DWARF 65 528 octets, runner Release GCC 13.3.
Les rapports profilés sont identiques aux références pour tous les champs natifs
hors durées ; parents et feuilles inconnus : 0 %. Les SVG sont interactifs,
les PNG ont été inspectés. Largeur = période CPU échantillonnée ; hauteur = pile,
couleur = identité visuelle, sans mesure de gravité. Ne pas sommer les coûts inclusifs.

| Coût propre échantillonné | Trou | Flux opposés |
| --- | ---: | ---: |
| Couverture du support Ground `covers` | 14,70 % | 4,25 % |
| Validité des contraintes de vitesse | 13,78 % | 15,61 % |
| Projection par paires alternées | 5,25 % | 11,36 % |

[Flamme du trou](island64/flamegraph.svg) ·
[flamme des flux opposés](counterflow64/flamegraph.svg).
[Traces de la matrice initiale](matrix.png) et [vol en 3D](matrix-flight.png),
générés par `tools/visualization/render_crowd_matrix.py` depuis les rapports natifs,
avec axes XY cohérents et légende commune, ont également été inspectés.
Les profils couvrent construction et simulation jusqu'au premier échec,
pas seulement la préparation ; ce ne sont pas des comparatifs temporels contrôlés.
La couverture Ground alloue et parcourt les triangles à chaque requête : piste
de coût à mesurer séparément, sans retirer les vérifications de support.

## Prototypes écartés et architecture

| Proposition privée | Passage | Trou | Flux opposés | Garde complémentaire |
| --- | ---: | ---: | ---: | --- |
| Cible de suivi recherchée derrière le curseur | 26/64 | 0/64 | 0/64 | Non qualifié sur tous les anciens succès |
| Première commande issue du réactif | 19/64 | 0/64 | 0/64 | Cercle 64 régresse à 0/64 : rejet |
| Recul et propositions après refus terrain, garde corrigée | 19/64 | 0/64 | 0/64 | Cercle 64 et deux buts 128 passent |
| Proposition ordinaire collective transactionnelle | 21/64 | 0/64 | 0/64 | Cercle 64 et deux buts 128 passent |

Le dernier prototype certifie réellement des groupes : 121 admissions conjointes
dans le passage, 85 dans le trou, 345 dans les flux opposés. Il ne résout pas
les blocages finaux et consomme du travail avant les améliorations individuelles :
ni contrat définitif de priorité budgétaire ni qualification synchrone/différée.
Les patchs conservés sous `rejected/` sont des expériences, pas du code à intégrer.

Le premier pilote utilisait un champ acteur `traffic` ignoré, corrigé en
`traffic_routing` avant les neuf mesures retenues. Le premier essai de recul
gardait une limite de six propositions : ses résultats ne prouvent pas que le
recul a été exercé. Les deux essais incomplets restent dans les archives,
sans résultat passant revendiqué ni identité binaire ancienne reconstruite.

Prochaine action : établir une petite régression de dépendance entre acteurs,
puis évaluer une coordination persistante des participants effectivement bloqués
sous les contrats existants. Séparer sélection du groupe, propositions,
certification terrain/corps, budget et publication atomique ; préserver les
acteurs stationnaires imposés et la propriété des snapshots différés.
Ne pas recopier un solveur dans Studio ni déplacer la progression dans le transport.
PLAN-001 et ARCH-001 restent ouverts ; aucune conformité globale démontrée.

Cette piste rejoint les travaux combinant avoidance locale et MAPF sur les
sous-groupes bloqués ([Dergachev et Yakovlev, 2021](https://arxiv.org/abs/2107.00246)).
La garantie de PIBT dépend d'hypothèses de cycles sur un graphe discret
([Okumura et al., version 2022](https://arxiv.org/abs/1901.11282)) : elle ne se
transpose pas automatiquement à nos corps continus avec accélération et jerk.
Ce sont des directions de conception, pas des garanties acquises par RGN.

## Traçabilité

Référence de travail `0a945d0a727791e6ccc10d0135e9da8d00e316a1` ; sources natives
identiques au lot sortant `ab5808a20e866568e2126edb893b5ecc5df95c41`.
[Identité du runner](reference-identity.json), résumés JSON voisins et archives
listées dans [le manifeste](manifest.json). Les archives retiennent entrées,
rapports complets, échecs, commandes, sources privées, traces perf et garde Windows.
Chaque membre est vérifié après compression, SHA-256 et CRC inclus.
[Vérification finale](verification.json) : 469 liens locaux, 382 membres d'archive,
sources inchangées et paramètres des pilotes comparés aux scènes originales.
[Identité des huit routes isolées](isolation-facts.json) ;
[JUnit Windows](windows-tests.xml) et [garde documentaire](docs-regression.json).
Aucun test de comportement ou de performance n'est retiré ni assoupli.
