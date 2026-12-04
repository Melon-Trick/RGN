# Guide utilisateur RGN C++

Le noyau natif fournit les builders, les propriétaires de planification et d'exécution, ainsi que les stratégies extensibles. Les guides utilisent les headers de `include/rgn/` et la cible CMake `RGN::Kernel`.

| Responsabilité | Guide |
| --- | --- |
| Installer et obtenir un premier plan | [Démarrage et exemple exécutable](demarrage/README.md) |
| Décrire le monde, le corps et les mouvements | [Géométrie et modèles physiques](monde/README.md) |
| Configurer et chercher | [DSL, profils, algorithmes et réparation](navigation/README.md) |
| Lisser, guider et déplacer | [Contrôle et exécution](controle/README.md), [modes](controle/modes.md) et [126 intentions de steering](controle/recettes.md) |
| Gérer plusieurs corps ou des zones chargées à la demande | [Coordination et grandes cartes](coordination/README.md) |
| Orchestrer des tâches | [Missions, actions et Robot](missions/README.md) |
| Trouver une API ou diagnostiquer un refus | [Référence](reference/README.md) |

## Le trajet d'une demande

1. Donnez au monde hôte un repère, une unité de temps, un identifiant de corps et une révision.
2. Préparez une source Ground, Volume, mixte ou déclarée. Sélectionnez les mouvements dans le profil.
3. Configurez la recherche via `NavigationProfileBuilder` et ouvrez un plan avec `NavigationBuilder` ou un `NavigationContext` partagé.
4. Avancez par tranches, puis inspectez les phases du résultat. Appliquez une chaîne de lissage si le profil la demande.
5. Admettez le déplacement et alimentez son autorité avec les observations et les reçus de l'hôte.
6. Réparez, arrêtez ou replanifiez en fonction de l'état confirmé.

Le [guide Java](../java/README.md) décrit le même modèle via JNI.
