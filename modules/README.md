# Produits RGN

Les modules correspondent aux frontières de livraison du produit. Le graphe
Gradle racine sélectionne leurs propriétaires et partage ses conventions de build.

| Produit | Emplacement | Responsabilité |
| --- | --- | --- |
| `rgn-java` | `modules/rgn-java` | API Java host-neutral, transport FFM et contrats/publication |
| `rgn-engine` | `native` pendant la migration | SDK C++, transport C, compilation/installation CMake |
| `rgn-studio` | `tools/editor` pendant la migration | Application Studio native, consommatrice du SDK |

Les fonctionnalités restent des sous-packages cohésifs dans leur propriétaire.
Les sorties générées ne sont pas des modules : elles restent dans les arbres de
build possédés décrits par le [guide Gradle](../docs/gradle_build.md).
