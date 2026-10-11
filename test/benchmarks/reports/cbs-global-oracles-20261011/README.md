# CBS : oracles finis à contraintes globales

**11 octobre 2026 · PLAN-001 / ARCH-001 · code livré `454c3d2b`.**
Référence diagnostique Windows GCC13 Release, CPU, ABI1.124. Aucun algorithme
de production changé, aucune bibliothèque d'optimisation intégrée au moteur.

Les **huit catalogues exacts à24 agents** ont désormais un optimum de référence
et24 arrivées vérifiées chacun. Le solveur livré refuse toujours ces huit cas
au million de contrôles. La référence emploie OR-Tools9.15.6755 dans un dossier
privé de validation ; ses branches, mémoire et traitements restent **hors des
quotas natifs**. Ses résultats ne qualifient donc pas un remplacement natif.

| Catalogue exact | Aller, somme des arrivées (s) | Retour (s) |
| --- | ---: | ---: |
| Standard |123,48333977349102|126,36667325720191|
| Profils mixtes |134,75000702776015|136,00000709295273|
| Ordre |123,48333977349102|126,41667325980961|
| Repère |123,48333977349102|126,41667325980961|

Ces optima portent sur les routes capturées et les départs entiers admis.
Ils ne prouvent pas l'optimalité parmi tous les chemins du monde. Les variantes
ont leurs propres catalogues ; les écarts ne sont pas déclarés invariants sous
permutation ou changement de repère d'un catalogue fixé.

## Cinq catégories de preuves

1. **Isolation et contrats.** Une composition privée substitue un seul objet
   de production parmi384, les383 autres identiques par SHA. Elle emprunte les
   services natifs de départ, contact, certificat relatif, objectif et PMR,
   sans recopier la géométrie. Le runner et l'archive livrés restent identiques.
   Les recettes, sources, identité du paquet externe et hashes sont conservés.
   Cette composition de référence ne constitue pas une qualification générale
   des callbacks, diagnostics ou budgets de `CbsDomainComposition`.
2. **Modèle et oracle indépendant.** Les instructions réelles du contrôleur
   construisent512 modèles finis, comparés à l'énumération des routes/départs,
   puis5048 cellules épinglées : faisabilité et optimum entier identiques.
   Capacités de repos, exclusions relatives conditionnelles et exclusions
   unaires sont couvertes. Le premier contrôle de fixture tronquait une valeur
   flottante `1,9999999999999996` en1 ; ce refus reste conservé. Le contrôle
   corrigé recalcule le coût avec les valeurs entières, comme le contrôleur
   des replays ; aucune modification du solveur externe.
3. **Certification et optimalité.** Les coûts binary64 natifs sont représentés
   en fractions dyadiques exactes ; leur loi linéaire est admise par le
   certificat temporel natif et vérifiée aux extrémités de chaque route.
   Chaque clause interdit uniquement une composante relative certifiée par
   le CCD natif, ou une option refusée par l'oracle hôte. Le modèle est donc
   une relaxation du catalogue physique. Un optimum de cette relaxation,
   revalidé physiquement sans conflit, est un optimum du catalogue fini.
   Les options finales satisfont toutes les clauses conservées et leur coût
   rationnel égale l'objectif canonique natif. Ce raisonnement ne s'étend pas
   à des callbacks de coût arbitraires hors du certificat.
4. **Consommateurs et variations.** Onze replays Studio natifs complets,
   **240 arrivées**,1800 pas et oracle indépendant des corps balayés : huit
   exacts24, deux bornés12 et un borné24 retour. Les deux12 ont l'optimum
   57,51666966639459s. Le borné24 est accepté en statut `FEASIBLE` et sa borne
   1,25 est aussi prouvée indépendamment depuis le minimum unaire rationnel ;
   ce run n'est pas étiqueté optimal. Configuration consommée et scènes
   originales vérifiées ; aucune capture GUI ou physique Minecraft annoncée.
5. **Refus et ressources.** Le premier contrôleur retour24 trouvait un
   candidat clair mais perdait la preuve au solve suivant (`UNKNOWN`). Sa
   campagne incomplète reste conservée, sans rapport final ni verdict d'arrivée.
   Les indices complets routes/délais/directions permettent au second
   contrôleur de conserver le candidat et d'achever la preuve. Les deux
   standards exacts consomment427755/461430 contrôles **natifs** ; l'aller
   accumule aussi3478505 branches **externes**, comptées séparément.
   Le pic PMR natif ne mesure pas la mémoire totale. Aucun gain CPU, RSS ou
   respect global du budget1M/4096/64MiB n'est déduit de ces références.

![Contrôles géométriques natifs, hors ressources de l'optimiseur](comparaison.png)

Bleu :24 arrivées vérifiées ; rouge : refus livré. Échelle commune de travail
natif ; le coût de l'optimiseur externe est exclu de ces barres.

## Suite native

La preuve de faisabilité existe pour les huit cas : la difficulté restante
est l'exploration et la preuve de la borne globale sous les ressources RGN.
Un noyau natif de contraintes apprises est étudié séparément, avec contrats,
PMR et comptage de son propre travail. Il doit être validé par ces oracles,
les anciennes régressions et les consommateurs avant toute activation.

[Lazy CBS](https://ojs.aaai.org/index.php/ICAPS/article/view/3471) motive la
conservation des raisons de conflit ; [SMT-CBS continu](https://ojs.aaai.org/index.php/SOCS/article/view/18490)
la génération paresseuse des contraintes géométriques. Leurs formulations
ne sont pas automatiquement celles de RGN. La documentation
[CP-SAT](https://developers.google.com/optimization/cp/cp_solver) distingue
explicitement `OPTIMAL`, `FEASIBLE` et `UNKNOWN`.

## Reproduction

`measurements.json` conserve fractions, compteurs natifs, compteurs externes,
sources et hashes des onze rapports. `evidence.zip` contient scènes, rapports,
protocoles, commandes, certificats, objets et metadata de dépendances ;
`producers.zip` les producteurs/overlays. `manifest.json` vérifie chaque entrée
par SHA256, ainsi que les CRC des archives. Les bibliothèques complètes et le
runner restent sous `build/cbs-global-reference-20261011`. Le paquet externe
reste une dépendance de cette validation, distincte des sources possédées.

Décompresser dans ce dossier sur le code454c3d2b ; installer les versions et
hashes retenus dans `dependency-install.json` dans son sous-dossier `deps`,
puis reproduire le build privé avec `build.py`, les modèles avec
`model_regression.py` et les campagnes avec `solve-v1.py`/`solve.py`.
Les limites externes600s par cas et les caps natifs originaux sont explicites
dans les producteurs. L'image utilise `tools/visualization` et a été inspectée.
