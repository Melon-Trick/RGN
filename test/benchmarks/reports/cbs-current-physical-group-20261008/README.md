# CBS : groupe physique trouvé, solve fini refusé au budget

PLAN-001 / ARCH-001, 8 octobre 2026, produit `94cf7926`.

**La sélection par collisions trouve un groupe sur les quatre grands cas,
mais le solveur fini consomme tout le budget avant de calculer sa borne.**
Les quatre tentatives restent privées. Ce résultat établit le coût excessif de
cet oracle dans ce scope ; il ne prouve ni NoPath ni l’inutilité des groupes.

## Cinq catégories de validation

1. **Contrats et anciens lots.** Deux politiques sur quatre builds chacune :
   Clang 22/GCC 13 Linux, GCC 13 Windows et ASan/UBSan, NDEBUG. Par build :
   18 432 projections avec optimum énuméré indépendamment, 11 refus,
   sept interruptions, substitutions bool/optional et route 63 ; anciens
   768 graphes, 288 optima de raffinement et 393 216 identités conservés.
   Sélection physique : 64 graphes et sept frontières, contact optional au
   temps zéro, absence de métadonnées, identité explicitement non supportée
   et interruptions. Douze cas de diagnostic vérifient l’ownership et les
   ressources parentes. Aucune allocation ou admission dans la sélection.
2. **Architecture et revue stricte.** Contrat de sélection indépendant du
   contrat du solve payé ; lecteur de coût emprunté uniquement par la politique
   de certificats. Une unité par politique, table immuable de dispatch et
   parcours de triangles partagé ; mapping, moteur fini, RAII et rapport
   réutilisés. Fixture des deux configurations/nouveaux headers : strict et
   complexité ≤17 ; unité native stricte propre. Le cast hors catalogue refusé
   par l’analyse est remplacé par une capacité explicitement non supportée,
   sans suppression. Aucun algorithme copié, branche de scène ou quota accru.
3. **Dix-huit replays physiques.** Six contrôles, six sélections de certificats,
   six sélections physiques : deux catalogues12 et quatre24, aller/retour,
   ordre et repère. Tous les contrôles reproduisent les champs historiques
   hors temps. La politique de certificats reproduit exactement les métriques
   non temporelles de son essai précédent. Les sondes conservent l’oracle de
   sécurité et les caps 1 000 000 contrôles/4 096 nœuds/64 MiB. Les deux12
   arrivent ; les quatre24 restent refusés. Sécurité et arrêt au budget ne
   constituent pas une réussite d’arrivée.
4. **Coût et refus conservés.** Deux scans physiques complets sans triangle,
   quatre groupes sélectionnés puis interrompus au quota. Aucune borne
   conjointe calculée. `status=0` reste le résultat par défaut d’un calcul
   absent/interrompu : aucune capacité refusée ou infeasibilité certifiée
   n’en découle. Tous les contrôles et admissions sont payés par les services
   parents ; aucun compteur remis à zéro ou crédit. Sur les12, le scan coûte
   1 397 contrôles et le surcoût final est 328/689 ; les services de collision
   empruntés permettent la réutilisation ultérieure des probes. Les admissions
   et le pic PMR y restent identiques. Sur les24, les admissions 31–37 sont
   entièrement consommées par le solve privé avant admission de la racine
   principale. Le pic PMR plus faible ne signifie pas un gain de performance.
5. **Provenance et visualisation.** Sources finales comparées aux copies du
   build ; headers main après les headers privés, référence Linux vérifiée.
   Ledgers des octets compilés et des objets Git séparés ; CRC/SHA sur
   Windows/Linux et objets committés. Figure issue des comptes natifs avec
   `tools/visualization`, inspectée, échelle commune. Aucun gain CPU ni
   qualification globale. Rapport à 16 copies scalaires sur pile, sans perte
   dans ce scope ; mémoire totale et verrous externes non qualifiés.

| Cas physique | Groupe choisi | Travail dans la tentative | Admissions privées | Admissions du contrôle | Arrivées |
| --- | --- | ---: | ---: | ---: | ---: |
| 12 aller | aucun | 1 397 | 0 | 817 | 12 |
| 12 retour | aucun | 1 397 | 0 | 53 | 12 |
| 24 aller | indices 1/2/4 | 810 908 | 31 | 369 | 0 |
| 24 retour | indices 1/2/4 | 803 711 | 35 | 191 | 0 |
| 24 ordre | indices 1/2/4 | 804 116 | 37 | 202 | 0 |
| 24 repère | indices 1/2/4 | 803 072 | 37 | 224 | 0 |

Les indices sont seulement les observations du rapport, jamais un choix codé
dans la stratégie. La tentative comprend sélection et solve ; son compteur
ne distingue pas encore leurs sous-phases sur les cas interrompus.

![Comparaison des sondes privées](physical-group-comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Les barres montrent le travail
total, pas le temps CPU ; les admissions privées figurent dans le tableau.

## Décision et suite

Ne pas intégrer cette composition. Le domaine ordinaire explore des queues de
routes/départs ; une petite projection peut déjà consommer le budget principal.
Examiner une composition avec le moteur relatif partagé, sous sa propre preuve
de translation temporelle et le même snapshot. Ne pas déduire cette capacité de
la seule preuve d’objectif. Qualifier les masques, remappages, doublons, refus
et interruptions contre un oracle indépendant avant une nouvelle mesure.
Recomposer ensuite avec des bornes payées sur des groupes extérieurs disjoints
si une borne conjointe complète est obtenue. Ne pas ajouter des gains qui
comptent deux fois les mêmes agents.

Les [heuristiques WDG](https://www.ijcai.org/proceedings/2019/0063.pdf)
distinguent les conflits des trajectoires actuelles et les dépendances entre
leurs alternatives ; leur calcul ajoute aussi du travail. Le
[MA-CBS original](https://ojs.aaai.org/index.php/SOCS/article/view/18244)
confie les groupes à un solveur conjoint. Ces sources motivent les contrats,
sans transférer leurs gains ni identifier ce prototype à MA-CBS.

Capacité actuelle : routeMasks, différences temporelles parentes non supportées.
Les quatre autres grands cas, Recast, Java, GUI et timings contrôlés ne sont pas
rejoués dans ce lot privé. Node88/104, entrées64/56 et ABI1.122 du produit
inchangés. Exact large conserve huit refus historiques ; le mode borné conserve
ses arrivées datées. Aucun ticket fermé, remaining reste ouvert.
[Essai précédent](../cbs-root-group-selection-refused-20261008/README.md).

Sources, producteurs, logs, scènes et refus dans evidence.zip ; binaires privés
conservés sous build avec SHA. Aucun seuil ni garde historique retiré.
