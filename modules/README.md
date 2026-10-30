# Produits RGN

Les modules correspondent aux frontières de livraison du produit. Le graphe
Gradle racine sélectionne leurs propriétaires et partage ses conventions de build.

| Produit | Emplacement | Responsabilité |
| --- | --- | --- |
| `rgn-java` | `modules/rgn-java` | API Java host-neutral, transport FFM et contrats/publication |
| `rgn-engine` | `modules/rgn-engine` | SDK C++, transport C, compilation/installation CMake |
| `rgn-studio` | `modules/rgn-studio` | Application Studio native, consommatrice du SDK |

Les fonctionnalités restent des sous-packages cohésifs dans leur propriétaire.
Les sorties générées ne sont pas des modules : elles restent dans les arbres de
build possédés décrits par le [guide Gradle](../docs/gradle_build.md).

CMake est lancé depuis la racine du dépôt. Le nom de son sous-arbre binaire
`native/` est conservé : déplacer les sources ne déplace pas les caches ni les
artefacts utilisés par les hôtes et outils de validation.
Studio conserve de même `<build>/tools/editor` pour ses exécutables et contrats.
