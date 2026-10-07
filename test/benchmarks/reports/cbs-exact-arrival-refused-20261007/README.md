# CBS exact : rang d'arrivée seul refusé

PLAN-001 / ARCH-001,7 octobre2026. Essai privé sur le produit `a6128165` :
appliquer le rang d'arrivée cumulée maximale aussi à exact/facteur1.
Les quatre grands catalogues exacts rejoués restent au million de contrôles.
Le produit garde le premier conflit exact/facteur1 ;aucune activation.

## Quatre catégories

1. **Contrats et optimum indépendant.** Même contrat de rang/sélection et
   composition possédée, shared search/domaines/PMR/partitions.64 masques,
   interruption trois appels/six compositions ;768 graphes appariés/1536
   recherches et393216 combinaisons indépendantes par build, trois échelles,
   exact et facteurs1/1,25/2. Clang22/GCC13 Linux, GCC13 Windows, ASan/UBSan,
   NDEBUG :optimum exact et borne/feasibilité passent. Les384 cas exact/facteur1
   **ne revendiquent plus d'identité des métriques/options avec First** :
   le candidat modifie volontairement la sélection, seule l'optimalité est
   contrôlée par l'oracle indépendant. Aucun test produit relaxé.
2. **Revue réelle.** Native et fixture avec leurs headers privés stricts
   sous seuil17 inchangé. Le premier runner de revue omettait l'include des
   fixtures communes :diagnostic conservé, chemin ajouté, revue finale passe.
   Aucun source/algorithme candidat modifié par cette correction d'outillage.
3. **Six replays physiques.** Deux12 arrivent au même objectif du catalogue
   que leur référence ;les24 aller/retour/ordre/repère restent au budget.
   Oracles de corps balayés et caps originaux passent ;configuration consommée
   exacte/facteur1. Aucun quota augmenté, règle de scène, crédit de travail,
   nœud agrandi ou nouvelle géométrie. Seulement quatre des huit grands cas
   ont été rejoués :pas de campagne privée exacte de toutes les cartes/Recast/
   consommateurs/timings, puisque le screen ne résout aucun grand cas.
4. **Identités et décision.** Sources privées/compilation/bibliothèque/headless
   figés ;gardes de sources et binaires de production passent en fin de screen.
   Les gardes Studio ajoutés séparément depuis ce screen changent uniquement
   le scaffolding des tests, binaires toujours byte identiques. Aucun transfert
   de qualification CPU/mémoire totale ou progrès universel à cet essai.

![Exact petit catalogue et aller](exact-1.png)
![Exact grands retours](exact-2.png)

Bleu :arrivée ;rouge :quota. Travail natif/même échelle ;aucun verdict CPU.
Figures inspectées.

| Catalogue | Arrivées | Travail livré | Travail privé | États livrés | États privés | PMR livré | PMR privé |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 12 | 690750 | 324425 | 817 | 244 | 3035148 | 2780388 |
| catalog-12-volume-True | 12 | 163975 | 163759 | 53 | 51 | 2696156 | 2695420 |
| catalog-24-volume-False | 0 | 1000000 | 1000000 | 369 | 291 | 5209040 | 5137408 |
| catalog-24-volume-True | 0 | 1000000 | 1000000 | 191 | 230 | 5105224 | 5125888 |
| catalog-24-volume-True-order | 0 | 1000000 | 1000000 | 202 | 225 | 5117336 | 5121760 |
| catalog-24-volume-True-transform | 0 | 1000000 | 1000000 | 224 | 225 | 5130904 | 5121680 |

12 aller :690750→324425 contrôles,817→244 états ;ces gains de travail ne
résolvent pas les24 et ne constituent pas un gain CPU. Le retour24 admet
plus d'états et augmente PMR ;aucune promotion du sélecteur exact.

## Suite et recherche

Le rang de durée ne renseigne pas l'effet des contraintes sur le coût admissible
des enfants. [ICBS](https://www.ijcai.org/Proceedings/15/Papers/110.pdf) et
[f-Aware](https://ojs.aaai.org/index.php/AAAI/article/view/17453) motivent une
classification à partir de ces effets ;elle n'est pas implémentée par ce rang.
La piste suivante doit exposer cette information sous un contrat distinct,
réutiliser préparation/admission existantes et conserver le paiement/ownership
des enfants préparés, y compris refus/interruption. Aucun résultat de papier
n'est attribué à RGN. La sémantique continue exige ses propres certificats.

Sources, logs, commandes, quatre builds, six rapports/scènes et revue rouge/verte
dans evidence.zip ;binaires exclus avec SHA retenus, copies locales sous build.
CRC/SHA vérifié Windows/Linux/objets Git committés ;live/tmp copié avant arrêt WSL.
Exact large et autres obligations PLAN-001/ARCH-001 restent ouverts.
