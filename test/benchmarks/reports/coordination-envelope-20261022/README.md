# Enveloppe rejetée et raffinement Ground retenu manquant

Diagnostic du 22 octobre 2026, SDK du parent `2fe5eb56`. Aucune modification du
solveur, du défaut numérique, des scènes historiques ou de leurs plafonds.
**108/212 actions cochées, 104 ouvertes, 11 tickets actifs, neuf grands Ground
ouverts**. Les scripts privés servent à reproduire les résultats ; ils ne sont
pas une nouvelle implémentation livrée.

## Décision

Ne pas intégrer l'élargissement des formes d'avoidance comme correction de
progression. Il rend les tubes initiaux compatibles mais perd des réussites dans
les trois ordres complets. Le premier correctif à préparer concerne le
**raffinement des propositions de points de passage dans le routage Ground
retenu** : le chemin direct sait les consommer ; la matérialisation retenue
refuse son segment direct avant ce raffinement. Cette différence élimine les
192 alternatives spatiales demandées dans chacun des trois catalogues réels,
avant la prévision physique et l'admission d'un nœud CBS.

Réutiliser `query_waypoint_route` et les contrats de matérialisation, avec
budgets cumulés, callbacks et générations revalidés. Conserver le mode de graphe
choisi : aucun basculement implicite vers le provider ou un autre backend.
L'écart reproduit ne démontre ni une solution collective générale, ni que le
catalogue amélioré passera ensuite ses autres plafonds. Aucun nouvel algorithme
CBS ou nouveau réglage de marge ne découle de ce diagnostic.

## Cinq catégories d'observation

1. **Témoins et résultats complets.** Trois scènes inchangées, chacune jouée
   avec les enveloppes corporelles puis avec une sphère d'avoidance explicitement
   choisie de rayon `bodyEnclosingRadius + 0,05 m` pour les mobiles. Les formes
   fixes/garées gardent leur rayon corporel. Corps physiques, profils, routes et
   budgets restent inchangés. Les captures de récupération des témoins sont
   identiques hors CPU aux captures natives du lot précédent. Les six exécutions
   vont à 3 600 pas, soit le même temps simulé de 60,000003129 s.
2. **Admission initiale et ownership.** Avec enveloppe, les frontières d'arrêt
   exact arrivent aux frames 1147/1003/1024 ; les écarts minimaux entre tubes
   demandés sont positifs (environ 13/16/16 µm dans l'arithmétique de contrôle).
   Le certificat natif passe ses 2 080 paires initiales et atteint l'ordre
   accordé : quatre/un/un candidats, 1478/zéro/zéro pas de prévision. Les trois
   préparations refusent ensuite au quota d'un ordre, sans publication et sans
   mutation des observations. Cette arithmétique ne remplace pas le certificat
   natif et ne prouve pas la sûreté universelle du dispositif.
3. **Compositions existantes au démarrage.** Les préflights incompatibles sont
   conservés : exécuteur réservé exclusif avec guidage/intentions coopératives,
   puis grant de modes individuel laissé actif après retrait de sa permission.
   La configuration expérimentale suivante désactive explicitement ces voies
   incompatibles, active réservations/CBS borné facteur 1,25 et accorde 2 Mio au
   workspace d'exécution. Les plafonds de prévision/recherche/table sources sont
   conservés. Sans catalogue, les trois groupes restent en freinage/maintien,
   zéro terminal à 3 600 pas. Avec catalogue, puis avec permission explicite de
   départ différé, les trois groupes refusent `noPath` à zéro pas : 256 requêtes,
   64 routes préparées, zéro nœud CBS admis. Cela ne constitue pas une réussite.
   Le choix explicite du provider à la place du graphe retenu atteint ensuite
   un refus de prévision : ce choix n'est pas intégré comme fallback.
4. **Localisation des alternatives perdues.** Deux sondes privées instrumentent
   uniquement l'adaptateur Studio, par compteurs aux branches existantes. Les
   objets d'algorithmes natifs restent ceux du SDK complet. Chaque ordre relève
   64 candidats admis et **192 refus de `planLeg`** ; zéro doublon, zéro refus de
   région ou de prévision d'alternative. La seconde sonde identifie pour les 192
   cas `PathStatus::noPath`, `route_unavailable`, **ground endpoint cost refused**.
   Les compteurs ne constituent pas un patch livré, une mesure CPU ou une
   qualification mémoire ; leurs appels et résultats bruts sont conservés.
5. **Reproduction minimale et preuve visuelle.** Le même contrat natif
   `ReservationSpatialExclusion` s'applique à un sol plat, hors identité de scène
   et hors CBS. Sur trois échelles, deux sens et route/champ : **12 succès du
   provider direct contre 12 refus du routage retenu**, avec la même politique
   de points de passage et une requête Dijkstra compatible. Le premier client
   ne compilait pas (conteneur de fixture), les essais initiaux utilisaient une
   configuration de recherche non prise en charge : ils restent dans l'archive
   et ne sont pas comptés dans cette reproduction qualifiée. Les trois images
   finales sont générées par l'outil commun et inspectées ; le titre affiche
   maintenant le nombre de participants perdant une réussite, pour éviter le
   débordement d'une longue liste d'identifiants. Les listes complètes restent
   dans les rapports JSON.

## Régression de l'essai d'enveloppe

Les terminaux observés et les événements d'arrivée sont deux faits distincts.
Un participant dans l'état terminal n'a pas nécessairement émis un nouvel
événement d'arrivée pendant la fenêtre. Le garde compare chaque participant ;
un gain ailleurs ne compense pas une perte.

| Ordre | Terminaux témoin → enveloppe | Événements témoin → enveloppe | Garde de progression |
| --- | ---: | ---: | --- |
| forward | 61 → 13 | 26 → 9 | refusé |
| reverse | 23 → 9 | 15 → 8 | refusé |
| shuffle-19 | 25 → 9 | 21 → 8 | refusé |

![Comparaison directe](forward-progress.png)

![Ordre inversé](reverse-progress.png)

![Ordre mélangé](shuffle-19-progress.png)

Rouge : participant perdant au moins une réussite ; gris : autres trajectoires
natives ; rond : terminal observé ; croix : non terminal. Axes identiques dans
chaque comparaison. Captures C++/Studio Windows GCC 13 Release, pas une nouvelle
qualification de la parité C/Java ni une preuve de faisabilité collective.

L'essai est une composition privée : sa factory Studio délègue au même
`LocalAvoidanceSystem` et applique le port public `setShape` seulement aux
nouvelles inscriptions. Il ne remplace aucun objet natif. Les différences de
politique sont explicitement enregistrées hors du JSON de scène, qui reste
inchangé ; ne pas présenter ces deux politiques comme une même configuration
d'exécution. Le papier [ORCA](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf)
définit la sélection réciproque de vitesses ; cette seule propriété ne remplace
pas nos contrôles d'accélération, de suivi et de progression.

## Artefacts et rejeu

`manifest.json` et `verify.py` contrôlent `evidence.zip` et les sources du
périmètre documentaire/rendu. Le SDK complet reste une entrée locale par hash,
sans bibliothèque ou exécutable dans l'archive. Entrées sous `evidence/` :

| Observation | Artefact |
| --- | --- |
| Six replays complets | `actual-windows-8rhhscq6/qualification.json`, `comparison.json` |
| Trois captures initiales avec enveloppe | `actual-windows-9rs8xub9/qualification.json` |
| Démarrage exclusif, catalogue facultatif | `actual-windows-0rs4ejwt/qualification.json` |
| Départs différés explicitement autorisés | `actual-windows-p5l1gdwz/qualification.json` |
| Compteurs puis raisons dans Studio | `actual-windows-xi7irjhi/qualification.json`, `actual-windows-zxrmh9m1/qualification.json` et `catalog-stages.json` par ordre |
| Provider explicitement sélectionné | `actual-windows-w8ff41_j/qualification.json` |
| Reproduction minimale compatible | `waypoint-parity-lxz5j5ji/qualification.json`, `observations.json`, `waypoint_parity.cpp` |
| Synthèse, contrôles et archives SDK | `conclusion.json` |

Les préflights intermédiaires gardent leurs rapports et hashes de binaires ;
les sources de ces toutes premières versions du client de démarrage ne sont
pas gelées séparément. Les clients finaux et générateurs sont conservés.
Les statuts `passed` des pilotes signifient **observation terminée**, pas
réussite de navigation : le garde de progression est explicitement rouge.

```powershell
python test/benchmarks/reports/coordination-envelope-20261022/verify.py --current
```

Après extraction dans un répertoire de campagne sous `build/`, les scripts
`run_complete.py`, `run_waiting.py`, `run_reasons.py`, `run_provider.py` et
`run_parity.py` conservent leurs recettes de compilation/lien et observations.
Ils requièrent les arbres locaux configurés et les sources de scènes indiquées
dans leurs commandes. Aucun benchmark de performance ni nouveau flamegraph :
aucun code d'algorithme de production n'a changé dans ce lot.
