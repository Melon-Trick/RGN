# Démarrage C++

## Installer le SDK

Utilisez CMake 3.23 ou plus récent et un compilateur C++20. Les exemples ci-dessous utilisent Ninja. Gardez une chaîne, une architecture et une configuration compatibles pour le noyau et son consommateur.

```sh
cmake -S modules/rgn-kernel -B build/sdk-native -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/sdk-native --target rgn_kernel --parallel
cmake --install build/sdk-native --prefix build/sdk-install
```

Dans votre projet, liez la cible exportée. Vous pouvez aussi définir `RGNKernel_DIR` au répertoire qui contient précisément `RGNKernelConfig.cmake`. Le paquet exporte sa bibliothèque et les répertoires d'en-têtes, dont `rgn/version.h` généré. [CMake, paquets et cibles importées](https://cmake.org/cmake/help/latest/guide/using-dependencies/index.html).

```cmake
find_package(RGNKernel CONFIG REQUIRED)
target_link_libraries(mon_application PRIVATE RGN::Kernel)
```

Le dépôt fournit également `:rgn-kernel:buildProduct` et `:rgn-kernel:installNative` avec `-Prgn.installPrefix=<dossier>`. Gradle orchestre les produits de ce dépôt, tandis que le consommateur ci-dessus utilise le paquet CMake. En développement, ciblez `rgn_kernel` pour éviter de construire tous les bancs.

## Exécuter un premier plan

L'[exemple Volume](exemples/volume.cpp) construit un volume vide borné, prépare un modèle cubique de l'hôte, le sélectionne dans un catalogue et ouvre un plan par `NavigationBuilder`. Il affiche la quantité de phases, le coût et la durée. L'hôte de démonstration accepte le mouvement d'un corps ponctuel dans un monde vide. Pour un monde réel, branchez la validation du corps et des contacts décrite dans le [chapitre monde](../monde/README.md).

```sh
cmake -S docs/cpp/demarrage/exemples -B build/doc-cpp -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$PWD/build/sdk-install"
cmake --build build/doc-cpp
./build/doc-cpp/rgn-volume-example
```

Sous PowerShell, exécutez `.\build\doc-cpp\rgn-volume-example.exe`. Pour un build MinGW, gardez le répertoire `bin` du compilateur utilisé dans le `PATH` pendant l'exécution, sauf si l'application distribue déjà les runtimes nécessaires.

## Lire le programme dans l'ordre

1. `SparseVolumeBuilder` possède la géométrie discrète résultante. Les bornes de construction et les budgets sont explicites.
2. `MovementBuilder` produit une description de mouvement générique. Le catalogue lui donne une clé choisie par l'hôte.
3. `NavigationConfigurationBuilder` assemble les réglages communs et la sélection explicite du profil. `NavigationBuilder` relie la source, le corps, la recherche et la configuration.
4. `advance` travaille par tranches avec le même `WorkBudget`. Le rapport `ready` permet d'inspecter le plan et ses phases.
5. Pour déplacer un agent, poursuivez avec [l'autorité de mouvement](../controle/README.md#exécution-observée).

Pour une application avec plusieurs profils ou requêtes, passez au [DSL composé](../navigation/README.md). Pour vérifier un SDK installé avec une couverture plus large, le [consommateur CMake du dépôt](../../../modules/rgn-kernel/tests/package) exerce les interfaces publiques.
