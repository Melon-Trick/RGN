# CBS borné : choisir les conflits aux arrivées les plus longues

PLAN-001 / ARCH-001, **7 octobre 2026**, référence `889999a6`.
Le mode borné 1,25 arrive désormais sur les huit catalogues à24 agents, contre
cinq avant ce correctif. Les deux12 et les24 scènes sur quatre topologies
restent passants. Les huit grands refus du mode exact restent ouverts.

## Contrat et architecture

La sélection historique prenait le premier conflit certifié dans l'ordre des
participants. Le diagnostic retenu est une interaction entre cette partition
précoce et des arrivées de durées différentes, dans les catalogues mesurés.
La sélection intégrée parcourt les paires par le port physique original payé et
annulable, puis choisit le conflit dont les deux arrivées canoniques cumulées
sont maximales. Les égalités gardent l'ordre des participants. Une absence exige
le parcours complet ; le rang ordinal ne certifie ni collision, ni cardinalité,
ni borne admissible. Les partitions exhaustives et leurs preuves restent communes.

`CbsConflictRank` porte le rang pur ; `largest_arrival.h` son implémentation ;
`ranked.h` satisfait le port `ReservationCbsConflictSelector` existant.
`configured.h` possède l'identité de sélection et utilise une table immuable
typée : exact et facteur1 gardent le premier conflit, boundedArrival/facteur>1
choisit le rang maximal. Options et contexte empruntés synchroniquement,
aucun callback ni settings retenu, aucune allocation/géométrie/nœud ajoutés.
Le domaine relatif à oracle booléen et le domaine général partagent ce port.
Search/admission/objectifs/PMR/budgets/rétention restent communs ;Node88/104
inchangés. C'est une composition interne de la famille publique existante :
aucun mode, ABI, réglage consommateur ou algorithme Java ajoutés ;ABI1.122.

## Cinq catégories de qualification

1. **Contrat et optimum indépendant.** Par build :64 masques, six paires
   facturées par scan, interruption après trois appels, six compositions dont
   ownership après mutation des settings ;768 graphes appariés/1536 recherches,
   393216 combinaisons indépendantes, échelles0,125/1/8, facteurs1/1,25/2.
   Faisabilité/borne/PMR libérée ;384 paires exact/facteur1 égales en résultat,
   coût/options/travail/admission/allocations/pic. Clang22/GCC13 Linux, GCC13
   Windows, ASan/UBSan et NDEBUG. Fixture selector-only autonome compilée.
2. **Choix et revue.** Trois ranks privés maximal/minimal/écart, contrats sur
   quatre builds chacun,15 scènes sûres :seul maximal résout les trois retours24
   de ce screen. Puis22 replays privés (10 catalogues+12 cartes) tous arrivés.
   Le brouillon initial supposait un timestamp du port relatif ;refus de
   compilation conservé, puis corrigé sur les coûts réellement disponibles.
   Strict privé initial rouge pour include inutilisé ;corrigé à l'intégration.
   Deux unités réelles finales/headers concernés stricts, max11/seuil17 ;aucune
   qualification SRP globale. Correction de fixture autonome/LF recompile les
   quatre contrats ;bibliothèque/headless byte identiques, scopes transférés
   par SHA avant la revue finale et les55 replays sur le binaire final.
3. **Replays physiques intégrés.**55 runs :dix exacts/dix bornés1,25/cinq
   facteur1,24 scènes authored-topologies, puis six facteurs1,5/2 sur les
   trois anciens retours refusés. Corps balayés sûrs, configuration réellement
   consommée, caps conservés :1000000 contrôles/4096 nœuds/64MiB sur les grands
   catalogues. Transformations/ordre/dynamique mixte, deux sens, entrepôt/corniche/
   anneaux/puits ;LPA*/D* Lite Ground, Volume ordinaire. Exact/facteur1 égaux
   hors temps à la référence ;dix bornés égaux hors temps au privé retenu.
4. **Anciens consommateurs et Studio.** Development cbs-bounds16,
   cbs-scale19 (corpus Recast édité/deux sens), coordination36 ;Gradle check,
   nativeTest, Javadoc/publication passent. Windows :construction desktop et
   report, trois CTest domaine/rank/borné ;launcher trois cas via run.ps1,
   construction puis scène importée/SkipBuild et refus de build absent.
   Deux captures natives inspectées, import et affichage fonctionnels.
5. **Non-régression contrôlée.** Référence complète compatible ABI figée avant
   intégration ;19/20 benchmarks byte identiques, navigation-engine requalifié
   sous plafond absolu original et huit rondes alternées avec contrôles de
   référence. Huit catalogues historiques2/16/64/128, deux sens/41 métriques,
   durée native et processus contrôlées, seuils10%/5ms inchangés.
   Ces timings gardent le mode exact historique :aucun gain CPU du borné mesuré.

## Mesures natives et limites

Bleu :arrivée vérifiée ;rouge :refus au quota. Même échelle et facteur1,25,
comptes de travail natifs ;ces figures ne sont pas des temps CPU.

![Aller et retour](large-matrix-1.png)
![Ordres et transformations](large-matrix-2.png)

| Catalogue | Arrivées avant | Arrivées intégré | Travail | États admis | Pic PMR octets |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 12 | 12 | 219119 | 67 | 2705012 |
| catalog-12-volume-True | 12 | 12 | 230001 | 69 | 2702984 |
| catalog-24-volume-False | 24 | 24 | 970613 | 226 | 5100928 |
| catalog-24-volume-True | 0 | 24 | 844255 | 147 | 5077264 |
| catalog-24-volume-False-mixed | 24 | 24 | 376563 | 88 | 5588656 |
| catalog-24-volume-False-order | 24 | 24 | 684726 | 106 | 5053984 |
| catalog-24-volume-False-transform | 24 | 24 | 700896 | 113 | 4977408 |
| catalog-24-volume-True-mixed | 24 | 24 | 588137 | 115 | 5602384 |
| catalog-24-volume-True-order | 0 | 24 | 941430 | 199 | 5107336 |
| catalog-24-volume-True-transform | 0 | 24 | 942003 | 199 | 5106184 |

| Ancien retour refusé | Facteur | Arrivées | Travail |
| --- | ---: | ---: | ---: |
| catalog-24-volume-True | 1.5 | 24 | 844255 |
| catalog-24-volume-True | 2.0 | 24 | 844255 |
| catalog-24-volume-True-order | 1.5 | 24 | 941430 |
| catalog-24-volume-True-order | 2.0 | 24 | 941430 |
| catalog-24-volume-True-transform | 1.5 | 24 | 942003 |
| catalog-24-volume-True-transform | 2.0 | 24 | 942003 |

Un scan complet paie plus de paires que le premier conflit. Les coûts/PMR
peuvent augmenter dans certains cas déjà arrivés ;les routes modifiées sont
revalidées physiquement.970613 contrôles pour l'aller24 standard laisse peu de
marge au plafond, sans hausse de quota. Ce correctif ne garantit pas progrès
universel, toutes routes, coût continu observé, tous modèles hétérogènes ni tous
mondes. La borne vise le catalogue fini préparé et ses hypothèses certifiées.
Exact large, audit global, mémoire transversale, GPU et autres tickets restent
ouverts. Aucun ticket fermé, aucun seuil relaxé ou exception de fixture produit.

Recherche primaire :[f-Aware](https://ojs.aaai.org/index.php/AAAI/article/view/17453),
[ICBS](https://www.ijcai.org/Proceedings/15/Papers/110.pdf),
[CCBS clique/bypass](https://ojs.aaai.org/index.php/SOCS/article/download/31553/33713/35610).
Le rang d'arrivée intégré n'implémente pas leur cardinalité, f-awareness ou
bypass ;les résultats publiés ne sont pas transférés à RGN.

## Reproduction et preuves

Scopes déclarés dans tools/test/development.json ;régression native
`rgn.cbs-conflict-rank`, fixtures conservées. Archive des sources finales/privées,
sources de référence, commandes/builds/logs/SHA, scans/scènes/rapports natifs,
gardes de référence et refus initiaux. Binaires exclus de l'archive avec identités
conservées ;références complètes sous build. Live Linux/tmp copié avant arrêt WSL.
Manifest CRC/SHA validé Windows/Linux et sur les objets Git après commit.

Timings contrôlés détaillés dans summary.json et l'archive, aucune extrapolation
aux autres configurations.
