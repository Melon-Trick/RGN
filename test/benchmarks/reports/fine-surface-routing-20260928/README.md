# PLAN-001 — routage fin Surface, 28 septembre 2026

Surface rejoint le service commun ProviderRoutes/DomainRoutes : LPA*, D* Lite,
champs partagés, captures immuables et identités géométriques. Les coûts et la
matérialisation sont extraits du chemin ordinaire, avec conservation du dépliage
intrinsèque, des plis, des corridors et des politiques hôte. Engine C++/C/Java
utilise les mêmes chaînes existantes ; ABI 1.111 inchangée.
[Contrat](../../../../docs/incremental_routes.md).

## Validation

| Contrôle | Résultat |
| --- | --- |
| Windows complet | 238/239 en 8 min 06 s ; seul refus : nouveau test de renumérotation avec objectif ambigu sur une frontière |
| Correction de la fixture | Endpoints intérieurs, longueur intrinsèque attendue inchangée ; 3/3 tests finaux, coûts réutilisés après permutation des triangles |
| Corpus Recast | 256 demandes, deux sens et deux générations ; Dungeon 64/128 succès, Undulating 128/128 ; refus ordinaires conservés, aucune accessibilité perdue |
| Solveurs | Deux algorithmes avec/sans champ complet ; comparaison au Dijkstra frais du même graphe, support des segments et plis contrôlés |
| Contrats | Coûts hôte nuls et même triangle, budgets/refus/libération, ancienne capture après mutation, refus d'arête falsifiée et rayon positif |
| Java/publication | Suite complète, Engine Surface et corridors via FFM, quatre variantes, réutilisation à chaud ; passe après la campagne native |
| Python | 62 tests des outils puis test de rendu 64 bits : passent |
| Minimal | 4/4 tests Surface, dont les deux corpus ; Ground désactivé |
| Qualité | Sept unités clang-tidy propres ; trois anciens clones d'import Java, aucun nouveau clone ; seuil zéro toujours refusé |
| Performance | Surface-navigation, multi-domain, navigation-engine : trois passages, huit alternances contre `209a4af3`, seuils inchangés |

Le test de renumérotation ajoutait une obligation d'identité stable tout en
plaçant ses endpoints sur des frontières. Une projection pouvait choisir le
triangle adjacent après réordonnancement : le changement d'objectif invalide
légitimement le champ. La fixture utilise maintenant des points intérieurs,
sans modifier les attentes de réutilisation ni la longueur attendue. L'échec
initial est conservé. Les validations finales ciblées ne sont pas présentées
comme une seconde campagne globale réussie.

Les quatre paires initiales Dungeon étaient déconnectées même avec la recherche
ordinaire ; elles restent dans le corpus. Quatre longues paires accessibles
choisies par la référence ordinaire les complètent. Aucun échec du solveur retenu
n'est filtré. Les contrôles sont géométriques pour un point, sans certificat de
corps mobile ni replay physique Studio Surface.

## Champs natifs

![Champ Surface Dungeon](dungeon.png)

![Champ Surface Undulating](undulating.png)

CSV produits par le natif, images rendues par `render_flow_field.py` et inspectées.
L'orange relie les cellules du graphe ; le chemin fin conserve séparément les
plis par le funnel intrinsèque. Les directions ne sont pas des commandes physiques.

Le lecteur CSV conserve les IDs en entiers 64 bits. Une contre-épreuve avec deux
IDs voisins au-delà de 2^53 perdait un nœud avant correction, puis conserve les
deux. Régression dans `tools/visualization/test_flow_field.py` ; avec les dépendances
visuelles : `python -m unittest discover -s tools/visualization -p test_flow_field.py`.

## Limites

Le rayon positif Surface reste explicitement non supporté (SURF-001). Le contrôle
corporel et la locomotion Surface Studio, la conservation entre reconstructions
Studio, la vue GUI des champs, les charges de foule et le ledger complet restent
ouverts, ainsi que les autres intégrations PLAN-001. Les trois comparatifs ne
remplacent pas une campagne temporelle globale et ne ferment pas REG-002.

Sources, CSV, rapports, scripts, logs et refus sont dans `evidence.tar.xz` ; les
empreintes sont dans `manifest.json`. Aucun ticket clos.
