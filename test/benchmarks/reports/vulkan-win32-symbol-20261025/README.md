# Chargement typé du symbole Vulkan Win32

Sous LINT-002/ARCH-001/PLAN-001, le 25 octobre 2026, base `89068a29` : la
compilation Windows Vulkan activée est restaurée. `GetProcAddress` fournit un
pointeur de fonction générique ; le port conserve sa représentation avec
`std::bit_cast` vers la signature Khronos, sous invariant de taille explicite.
Le contrat est le même que celui du port plugins existant ; la primitive
standard est partagée sans ajouter de chargeur ou de dépendance vers Engine.

La [signature de l'export doit correspondre au prototype](https://learn.microsoft.com/en-us/cpp/build/getprocaddress?view=msvc-170),
et [`bit_cast` impose tailles égales et types trivialement copiables](https://eel.is/c%2B%2Bdraft/bit#cast).
La justification du diagnostic d'analyse `bugprone-bitwise-pointer-cast` reste
locale à cette conversion Win32, comme dans le port plugins. Aucun warning de
compilation n'est désactivé. Les autres casts Vulkan et le port POSIX restent
inchangés. Le propriétaire de bibliothèque conserve sa durée de vie et son ordre
de libération ; aucun appel ne passe par la signature générique.

## Quatre catégories de validation

| Catégorie | Résultat et portée |
| --- | --- |
| Régression compilateur/type | Refus GCC Windows activé conservé, puis six états compilables : drapeau absent/zéro/un sous Windows/Linux, warnings fatals. Trois états Clang stricts Linux passent. Les cinq variantes non affectées gardent objets et prétraitements identiques. |
| Consommateurs natifs existants | Sur AMD Radeon matériel, le contrat compute passe, ainsi que sa référence CPU : 11 030 cas arithmétiques par backend, budgets, refus, arrondi et topologies éditées. Les deux cartes Recast passent en Ground/Volume, originales/éditées et dans les deux directions : 512 requêtes par backend, 488 succès et 24 refus préservés ; quatre exports de champs identiques octet par octet. |
| Boucle de développement | Nouveau scope `compute-core` : trois contrats CPU communs, sans Studio ni sélection GPU implicite. Composé avec `bindings`, il passe 12 contrats et FFM/publication par OS ; les 17 tests du runner passent. La mise en forme finale du catalogue est minimale et son contenu parsé est identique à celui exercé. |
| Frontières conservées | Les deux SDK configurés restent sans Vulkan, leurs archives natives complètes et 427 membres par OS sont identiques. Les 193 headers publics, trois fichiers de configuration et le shader gardent leurs empreintes. Aucun ABI, mode, défaut, seuil, algorithme ou fixture n'est modifié. |

Le mode désactivé Windows conserve aussi son contrat `--unavailable`. Le correctif
ne crée aucun candidat, certificat, droit d'admission ou événement ; la conversion
est une adaptation de représentation dans l'implémentation de `IBatchBackend`.
Les emprunts de spans, le ledger et l'autorité d'exécution restent inchangés.

## Composition du rejeu GPU et limites

Les objets des consommateurs C++ existants sont liés avec l'objet Vulkan activé
devant l'archive SDK courante. Seules les deux unités complémentaires Vulkan
dépendent du drapeau dans les sources natives. Les cartes de liens conservées
montrent l'objet activé et excluent `vulkan_unavailable.cpp.obj`. Les options
d'édition de liens viennent du build Ninja configuré. Aucun SDK complet n'est
copié ou recomposé sur disque ; les exécutables sont des consommateurs temporaires.

Ce périmètre est une composition native de composants. Il ne qualifie pas une
installation CMake complète Vulkan-ON, l'exécution GPU via C/Java, Studio GPU,
les autres matériels ou un gain de performance. Les timings et ledgers CPU/GPU
restent dans les CSV avec leurs valeurs propres ; aucun seuil n'est relâché.
Les 24 refus physiques restent des refus. Les neuf grands refus Ground et les
43 autres constats du relevé statique de départ restent ouverts, ainsi que les
portées Windows/Studio/Java non analysées globalement.

La régression de compilation appartient au [lot précédent](../vulkan-include-boundary-20261025/README.md),
dont le refus est conservé ici. Les preuves réutilisent les mêmes headers Khronos
épinglés et les mêmes arbres SDK. `remaining` : **120 validés / 102 ouverts**,
aucun ticket global ni case supplémentaire clos.

```text
python tools/test/development.py --scope compute-core --scope bindings --publication --build build/Windows/editor
python test/benchmarks/reports/vulkan-win32-symbol-20261025/verify.py
python test/benchmarks/reports/vulkan-win32-symbol-20261025/verify.py --check-source --check-build
```

Le premier appel vérifie les SDK configurés ; le rejeu matériel et sa composition
sont conservés avec leurs commandes, logs, cartes de liens et CSV dans le ZIP.
Les vérifications avec source/build sont datées et peuvent refuser après d'autres
changements. Les prétraitements sont hashés en mémoire ; les preuves sont publiées
par le propriétaire `tools/editor/campaign/evidence.py`.

Le scratch mesuré avant retrait atteint 33,53 Mo, au-dessus de l'estimation
initiale de 20 Mo : les cartes de liens statiques et le staging sont plus gros
que prévu. Après relecture des preuves, les doublons, cartes/CSV bruts et deux
exécutables reconstructibles sont retirés : [31 842 313 octets Windows](retirement-windows.json).
Le scratch revient à 1,68 Mo, hors archive versionnée de 1,38 Mo ; aucune copie
de SDK n'a été créée. Les deux scratchs WSL terminés sont comparés intégralement
à leurs miroirs puis retirés : [627 072 octets Linux](retirement-linux.json),
sans déduire une contraction du VHD. Les diagnostics et refus restent dans le ZIP.

[Qualification](qualification.json) · [Preuves](evidence.zip).
