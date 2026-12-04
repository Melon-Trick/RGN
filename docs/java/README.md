# Guide utilisateur RGN Java

RGN Java expose le moteur C++ via JNI. Les façades fluent, les records et les interfaces de callback constituent l'API Java. Le JAR contient les classes et peut embarquer plusieurs images natives.

| Responsabilité | Guide |
| --- | --- |
| Installer, charger JNI, obtenir un premier plan | [Démarrage et exemple exécutable](demarrage/README.md) |
| Donner sa géométrie et ses actions au moteur | [Monde, corps et mouvements](monde/README.md) |
| Composer un profil et planifier | [DSL, algorithmes et sessions](navigation/README.md) |
| Lisser, suivre et transmettre les commandes | [Contrôle et exécution](controle/README.md), [modes](controle/modes.md) et [126 intentions de steering](controle/recettes.md) |
| Charger un monde régional et coordonner des agents | [Coordination et grandes cartes](coordination/README.md) |
| Construire un comportement de haut niveau | [Missions, actions et Robot](missions/README.md) |
| Retrouver un type et résoudre un incident | [Référence des packages](reference/README.md) |

## Où commencer

Pour un seul agent au sol, utilisez `GroundProfile.profile()` puis `GroundNavigation.agent(…)`. Pour partager des réglages, un catalogue, de la géométrie ou des stratégies, utilisez `NavigationProfile.profile(…)` et `NavigationContext`. Une requête produit un plan ou une session. Le moteur hôte applique les commandes et rapporte les états réellement observés.

Le [guide C++](../cpp/README.md) décrit le contrat natif sous-jacent.
