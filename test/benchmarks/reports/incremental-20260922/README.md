# LPA* et flow fields — 22 septembre 2026

Implémentation : `487fe871`, base `5a13a878`. Les hashes de chaque fichier du lot,
les commandes et sorties sont dans [evidence.zip](evidence.zip). Le commit de base
inclut le document utilisateur `docs/edgn/steering.txt`, laissé intact.

## Résultat vérifié

Le service autonome C++/C/Java réutilise LPA* inverse sur le graphe de connectivité.
Les routes individuelles et les champs partagent les mêmes valeurs retenues.
Capture cohérente, quotas avant copie, budget d'expansion reprenable, invalidation,
fermeture du graphe hôte et coût nul cyclique sont couverts.

| Contrôle | Résultat |
| --- | --- |
| Windows ARM64 Release, suite fonctionnelle | 163/163, un passage complet, 306,02 s écoulées |
| Benchmarks historiques, passage séparé en série | 21/21, 10,22 s écoulées ; seuils inchangés |
| Mutations synthétiques déterministes | 5 760 comparaisons de statut/coût avec la recherche complète ; trois échelles, deux objectifs, coûts modifiés et arêtes supprimées |
| Graphes Recast | `dungeon` et `undulating`, quatre générations par sens ; comparaisons détaillées ci-dessous |
| Java et ABI | Suites complète et minimale passées, y compris les nouveaux contrats ; ABI 1.72, 424 fonctions, 33 familles de configuration |
| clang-tidy | 7/7 unités C++ modifiées sans diagnostic après correction des includes et membres spéciaux |
| Configuration, exports, IDE | Génération vérifiée ; ajout du seul initializer neutre à la baseline numérique, 69 entrées ; mappings IDE limités au dépôt principal |
| Linux | Non validé : commandes Ubuntu et arrêt ciblé bloqués ; les six clients de cette campagne ont été fermés après identification et sauvegarde de leurs commandes |

Les benchmarks établissent le respect des contrats historiques sur cette machine.
Ils ne mesurent pas un gain global de LPA*, ne prouvent pas l'isolation de tous les
processus système et ne ferment pas REG-002. Le profilage des charges incrémentales
et des grands groupes reste à réaliser avant décision GPU.

## Corpus : parité et inaccessibilité

Les triangles OBJ deviennent des nœuds, avec portails sur les arêtes exactement
partagées. Cela exerce des graphes réels, éventuellement déconnectés, sans prétendre
construire un navmesh marchable ou certifier les corps. Le solveur complet existant
sert de référence ; ses limites et sa tolérance historique ne sont pas modifiées.

| Graphe | Nœuds | Portails après éditions | Comparaisons échantillonnées | Arrivées | Inaccessibles conformes à la référence |
| --- | ---: | ---: | ---: | ---: | ---: |
| dungeon | 10 133 | 30 174 | 520 | 88 | 432 |
| undulating | 5 202 | 15 258 | 520 | 480 | 40 |

Huit comparaisons supplémentaires par corpus contrôlent les extrémités de la
composante choisie dans les deux sens. Les tests historiques Ground, avec leur
propre corps, liens et modifications de terrain, restent inclus dans les 163 tests.
Les refus sous congestion consignés dans le lot précédent ne sont pas corrigés
par l'ajout de ce service.

Le statut, le coût et la validité des routes sont comparés ; le coût cumulé double
du nouveau solveur et le coût float historique admettent une différence relative
de 1e-5 dans ce nouveau test. Il ne relâche aucun seuil existant. Une reconstruction
de flow field doit atteindre le but sans cycle ; aucun champ partiel n'est publié.

## Preuves visuelles

Les images proviennent des CSV du binaire natif et ont été inspectées. Les coûts,
directions et successions de régions sont lus tels quels ; le script Python ne
recherche aucun chemin. Les proportions des axes sont conservées. Le tracé orange
est une succession grossière de régions, pas une trajectoire lissée exécutable.

![Flow field undulating](flow-undulating.png)

![Flow field dungeon](flow-dungeon.png)

## Reproduction et limites

```powershell
cmake --build build/Windows/native-dev
ctest --test-dir build/Windows/native-dev -LE benchmark -j 2 --output-on-failure
ctest --test-dir build/Windows/native-dev -L benchmark -j 1 --output-on-failure
ctest --test-dir build/Windows/native-dev -R '^beyond-the-stars.incremental\.' -V
python tools/visualization/render_flow_field.py build/Windows/native-dev/incremental-undulating.csv flow.png
```

La génération de configuration, le build complet/minimal, Java et clang-tidy ont
leurs logs dans l'archive. Les échecs initiaux restent conservés : avertissement du
test Java de fermeture explicite, clés répétées dans le programme de diagnostic
ABI, includes manquants ; les replays finaux vérifient leurs corrections.

Audit de duplication : aucun groupe exact substantiel dans les nouveaux modules ;
deux groupes normalisés correspondent aux defaults/constructeurs de configurations.
Tree-sitter ne lit pas entièrement un argument par défaut C++ et certaines macros
d'appel ABI ; ce scan n'est pas une preuve d'absence globale de duplication.

Restent D* Lite à racine mobile, adaptateurs des graphes fins, intégration aux
agents Engine/Studio, contrôles, persistance, rapports et affichage interactif.
La préparation d'une génération scanne O(V + E) et peut retenir l'ancien état en
même temps que le nouveau ; les quotas de cardinalité ne sont pas un budget
mémoire global. Voir [le contrat public](../../../../docs/incremental_routes.md)
et PLAN-001/ARCH-001 dans le suivi actif.
