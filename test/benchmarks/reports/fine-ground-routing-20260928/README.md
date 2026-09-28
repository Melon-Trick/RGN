# PLAN-001 — routage fin Ground, 28 septembre 2026

LPA*, D* Lite et champs partagés utilisent maintenant les polygones et liens
dirigés Ground, avec le funnel, les actions et les corridors du moteur ordinaire.
Les captures conservent leur maillage après reconstruction ; les identités
géométriques permettent la réparation après renumérotation. C++, ABI C 1.111 et
Java réutilisent le service commun, sans nouvelle configuration dupliquée.
[Contrat et limites](../../../../docs/incremental_routes.md).

## Validation

| Contrôle | Résultat |
| --- | --- |
| Windows complet | 236/236, Python, Java et publication ; 9 min 47 s, dont 49 s de build |
| Corpus Recast | 384 demandes, deux sens, deux publications, LPA*/D* Lite avec/sans champ complet ; Dungeon 120/192 succès, Undulating 144/192 ; aucune route ordinaire réussie perdue |
| Fixtures liens/trou | 128/128 succès ; 64 occurrences d'actions ; identités/endpoints et réparation contrôlés |
| Référence de coût | Champ comparé à Dijkstra frais sur le même graphe dirigé ; coûts hôte nuls et même polygone contrôlés |
| Studio | 40 replays physiques Ground/Volume, persistance, rapports, partage de contexte entre agents des deux domaines et refus de quota |
| Profil minimal | 2/2 ; contrats Provider/Domain sans Ground |
| Mémoire | Capture refusée à un octet, acceptée avec budget suffisant, allocations libérées après `clear` |
| Analyse statique | Sept unités C++ modifiées propres ; inclusion du test exporteur corrigée puis contrôlée séparément |
| Duplication | Trois clones historiques d'import Java ; aucun nouveau clone détecté ; seuil zéro toujours refusé |
| Comparatifs historiques | Ground navigation/streaming/scenarios, navigation-engine, registry-pipeline : cinq passages, huit alternances par benchmark contre `209a4af3`, seuils inchangés |

Les 120/144 succès du corpus ne signifient pas que toutes les demandes sont
accessibles : les refus ordinaires de projection/connectivité restent présents.
Les points et actions sont contrôlés sur le corpus ; la certification continue
du corps complet n'en découle pas. Les 40 scènes Studio exécutent séparément le
runner physique. La campagne complète précède l'ajout de l'export optionnel et
du partage Ground à deux acteurs ; les quatre tests concernés ont ensuite été
recompilés et rejoués. Les cinq comparatifs ne remplacent pas une campagne globale
des 21 benchmarks et ne ferment pas REG-002.

## Défaut de hauteur reproduit

Une réparation XY de quelques ULP conservait la hauteur calculée avant ce
déplacement. Sur un triangle mince d'Undulating, le point 136 se retrouvait
environ 33 mm au-dessus du support. Le chemin ordinaire présentait également
un point non supporté. Le correctif recalcule Z sur le triangle retenu et reprend
cette hauteur pour les échantillons suivants. Ni le rayon de réparation ni la
tolérance du test n'ont augmenté. Échec natif et captures avant/après conservés.

![Support et erreur de hauteur](surface-height.png)

Le graphique mesure les coordonnées sérialisées : son résidu après correction
est inférieur à 0,1 mm ; le test natif vérifie les valeurs float originales avec
la même tolérance de 1 mm. Les deux captures ont exactement les mêmes endpoints.

![Trajets et corridors Ground du runner](catalog.png)

Images générées depuis les sorties natives par `tools/visualization`, inspectées.
Le graphe fin minimise son objectif fixe centre–portail–centre ; aucune identité
de coût avec la recherche ordinaire à point d'entrée variable n'est revendiquée.

## Suite

Surface, conservation des champs entre reconstructions Studio, vue des directions,
mesures de foule, ledger complet, limites d'actions réservées, formations/CBS
physiques et GPU restent ouverts. Le changement du polygone objectif peut
invalider tous les coûts retenus. Aucun ticket clos par ce lot.

`evidence.tar.xz` conserve sources, scènes, captures, logs, rapports, scripts et
échecs intermédiaires ; `manifest.json` en fournit les empreintes.
