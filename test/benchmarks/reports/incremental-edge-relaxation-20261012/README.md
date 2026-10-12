# Relaxation incrémentale des arêtes — 12 octobre 2026

Référence livrée `a7ae4b16`. Le noyau partagé LPA* inverse/D* Lite traite
désormais l'arête du successeur changé au lieu de rescanner systématiquement
toutes les sorties du prédécesseur. Il reprend le scan complet quand le
successeur sélectionné se dégrade. La file est toujours rafraîchie, même sans
changement de rhs, pour préserver clés paresseuses, départages et travail borné.

## Cinq catégories vérifiées

1. **Attribution CPU conservée** : annotations des deux captures du code livré
   `32ba137e`, dont l'unité incrémentale était identique à `a7ae4b16`.
   8 046/1 602 échantillons locaux dans la partie chaude du solveur ; les lignes
   156, 158 et 154 de `State::update` représentent 38,19/38,01 % des périodes
   locales affichées. Les accès vectoriels et comparaisons sont aussi visibles.
   Ces parts ne sont pas des mesures du nouveau code ou des fractions globales
   actuelles. `addr2line` signale un enregistrement incomplet ; annotation
   partielle conservée, sans qualification parfaite des sources. Le premier
   essai a sélectionné le mauvais nom démanglé et n'avait pas de samples :
   sorties/commande conservées ; extraction corrigée avec symbole brut.
2. **Régression de travail et sémantique** : copie observée du vrai noyau,
   compteur de consultations uniquement dans le binaire de test, aucun compteur
   ajouté à la production. Graphe dense 128/16 256 arêtes : référence
   **2 064 512 consultations**, échec attendu du garde `4*arêtes` ; candidat
   **32 385**, succès. 82 944 requêtes et 2 592 appels de champ par build,
   deux modes, budgets 3/100 000, trois échelles, 12 graphes par combinaison,
   six éditions/retargets, zéros, grands coûts et arêtes parallèles : même
   empreinte des routes, champs, statuts, compteurs et charges mémoire.
   MinGW/GCC Release et Clang 22 ASan/UBSan concordent. Le noyau/fixture sont
   instrumentés sous Clang ; la bibliothèque GCC Linux liée reste non instrumentée.
   La première fixture contenait des self-loops interdits par le contrat public :
   refus avant/après conservé, fixture corrigée sans toucher à l'admission native.
3. **Régression permanente et anciens consommateurs** : un successeur devient
   moins coûteux mais prend plus d'étapes ; l'addition à une grande arête arrondit
   les coûts à égalité, son score complet se dégrade. Le test exige le nouveau
   meilleur successeur, puis le refus lorsque toutes les sorties disparaissent.
   Les deux modes passent. Incrémental 22/22, mouvement/Recast/Studio 12/12,
   CBS/Recast 24/24 et Gradle FFM passent ; mondes édités et deux directions
   sont conservés. Le premier scope CBS était 23/24 : le garde de packages ne
   pouvait créer ses dossiers temporaires sandbox. Rejeu 24/24 avec dossier
   local court, garde inchangée, refus archivé ; pas de scan global qualifié.
4. **Temps et ressources contrôlés** : trois topologies, deux modes, huit champs
   froids par processus, une chauffe et huit triplets alternés selon la politique
   existante (10 % ou 5 ms), contrôles stables. Mémoire retenue, allocations
   scalaires, octets alloués, expansions et checksum des champs sont identiques.
   La sonde d'allocation ne mesure pas le RSS ni les autres allocateurs.
   Grille 3D 1 728 nœuds/37 576 arêtes : environ −50 % ; dense 128/16 256 : −79 %.
   Chaîne 4 096/4 095 : pas de gain significatif annoncé, gardes passantes.
   La première compilation du benchmark utilisait une API inexistante de la
   sonde : source/log/refus conservés, adaptation à son contrat existant corrigée.
5. **Quatre grands catalogues originaux** : exact standard/mixte/transformé,
   retour borné avec ordre inversé. Tous les champs hors durée restent identiques,
   ressources et refus compris. Mixte exact en trois triplets contrôlés :
   **35.914 → 30.166 s (−16.0 %)**, contrôle stable,
   verdict `passed`. Les quatre couples et les triplets ont zéro pas
   simulé ; ils ne qualifient pas de nouvelles arrivées. Trois triplets du grand
   cas ne remplacent pas huit triplets de tous les benchmarks historiques.

| Fixture / mode | Avant (ms) | Après (ms) | Garde interne |
| --- | ---: | ---: | --- |
| dense-lpa | 20.665 | 4.400 | passed |
| dense-dstar | 20.802 | 4.434 | passed |
| grid-lpa | 35.142 | 17.410 | passed |
| grid-dstar | 37.115 | 18.203 | passed |
| chain-lpa | 5.423 | 5.391 | passed |
| chain-dstar | 5.175 | 5.159 | passed |

Temps internes pour huit constructions/champs froids ; la construction initiale
du graphe est exclue du timer interne et incluse dans le temps processus.
Les deux gardes, interne et processus, passent pour chacune des six variantes.

## Contrats et architecture

Les politiques `SearchPolicy` restent dans leurs unités ; le noyau g/rhs reste
partagé. Aucun nouveau fichier d'algorithme, état, mode, ABI ou réglage ajouté.
Le helper de mutation possède une précondition : tous les prédécesseurs d'un
successeur changé sont visités avant la prochaine observation/limite extérieure.
`GraphStorage` documente l'ordre ascendant des indices publiés dans chaque liste
sortante, déjà garanti par son producteur ; l'indice le plus petit préserve le
premier score égal du scan complet. Un successeur non fini n'est jamais choisi
dans une égalité de scores absents. Objectif coût/étapes, arrondis, clés et
publication restent sous leurs contrats existants ; les ledgers gardent leur ownership.

Le [D* Lite optimisé des auteurs, figure4](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)
sépare mises à jour locales et recalcul des successeurs. Cette idée est adaptée
au score composé et au départage de RGN ; les preuves du modèle des auteurs
ne sont pas transférées automatiquement à nos nombres flottants/catalogues.
Le scan complet demeure nécessaire à la préparation/édition et aux invalidations
du meilleur successeur. La relaxation locale remplace uniquement le scan répété
inconditionnel de la réparation ; aucune duplication du moteur par mode.

Les huit grands CBS exacts restent ouverts aux caps initiaux : 1M travail,
4 096 états, 64 Mio. Le borné garde ses dix grands catalogues/216 arrivées datées.
Le quota CBS n'est pas le compteur de consultations d'arêtes mesuré ici.
Ces économies de préparation ne changent pas le nombre de contrôles CBS.
Noyau CBS privé exclu ; pas de comparaison chiffrée Mercuna, gain universel,
qualification GPU/macOS/ARM64 ou conformité architecturale globale.

Prochaine action : poursuivre le refus de recherche CBS exacte au quota original,
en ciblant le travail des couplages/domaines et les certificats déjà payés.
Les lectures directes d'échéance et la mémoire transversale restent suivies
séparément sous ARCH-001/PLAN-001.

![Grille 3D](grid-lpa.png)

![Graphe dense](dense-lpa.png)

![Préparation du catalogue mixte](mixed-edges.png)

Figures issues des timers natifs via `tools/visualization`, inspectées : orange
avant, bleu après, violet même référence de contrôle ; axes communs par figure,
limite de médiane en pointillé. Les JSON de vue ne remplacent pas les résultats.

Archive SHA-256 : producteurs, snapshots des sources, fixtures, sorties, JUnit,
refus et annotations CPU. Captures perf complètes et environnement de profil
restent dans le [lot précédent](../execution-unlimited-clock-20261012/README.md).
Binaires/libraries avant/après locaux préservés sous `build/`. Rejeu : extraire
les producteurs dans `build/incremental-edge-relaxation-20261012`, préserver
la référence Release avec `prepare_trial.py` avant application du diff, exécuter
les scopes développement incremental/motion-tracking/cbs-scale, puis
`run_trial.py`, `linux_controls.py`, `measure.py`, `native_replays.py` et
`control_mixed.py` sans concurrence de builds. Les probes utilisent des copies
observées du source : ne jamais les intégrer en production.
