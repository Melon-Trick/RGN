# Champs de routage compute — PLAN-001

Le backend optionnel Vulkan construit l’index CSR des portails d’une publication
immuable puis calcule un champ complet Bellman-Ford. Les coûts, nombres de pas et
départages par portail sont identiques à la référence CPU. La construction du
terrain, les captures fines, la projection, la matérialisation et la certification
physique restent les contrats natifs des providers. Le backend ne construit pas
un navmesh ou un volume de collision sur GPU.

`batchBellmanFord` est une stratégie de champ complet. LPA* et D* Lite conservent
leur implémentation CPU. Vulkan avec l’un de ces deux modes est explicitement
non supporté ; aucun remplacement CPU silencieux n’est exécuté. Un changement
de graphe ou d’objectif repart des coûts infinis. Un champ achevé reste réutilisé
sans transfert ; les copies conservent leurs propres états.

La capacité se demande pour un couple précis, avec le même contrôle matériel
que la création. Exemple C++ :

```cpp
const auto capabilities = navigationComputeCapabilities(
    NavigationComputeBackend::vulkan, IncrementalAlgorithm::batchBellmanFord);
if (capabilities.support != NavigationComputeSupport::supported)
    throw NavigationComputeNotSupported(capabilities.message);
auto settings = NavigationIncrementalSettings{}
    .strategy(IncrementalAlgorithm::batchBellmanFord)
    .compute(NavigationComputeBackend::vulkan)
    .expansions(10000000)
    .memory(sharedBudget);
NavigationProviderRoutes routes(provider, settings, true);
```

Le quota de la requête est partagé : si `QueryOptions.search.maximumExpandedNodes`
est inférieur au quota des settings, sa limite s’applique aussi. Une valeur de
démonstration n’est pas un plafond conseillé pour toutes les applications.

En C, `bts_navigation_compute_capabilities(backend, algorithm, &output)` renvoie
le statut du transport ; `output.status` indique SUCCESS ou NOT_SUPPORTED pour
le couple. `BtsIncrementalSettings.compute_backend` choisit ensuite le backend.
Les préfixes ABI historiques 32/40/48/56 octets continuent de sélectionner CPU,
et le préfixe 56 conserve son ledger. Une création incompatible renvoie
`BTS_NAVIGATION_NOT_SUPPORTED` sans publier de handle.

Java expose `sdk.computeCapabilities(ComputeBackend.VULKAN,
IncrementalAlgorithm.BATCH_BELLMAN_FORD)` et la chaîne
`provider.flowField(c -> c.algorithm(IncrementalAlgorithm.BATCH_BELLMAN_FORD)
.computeBackend(ComputeBackend.VULKAN).maximumExpansions(10000000)
.memoryBudget(sharedBudget))`. Les constructeurs historiques gardent CPU.

L’Adreno X1-45 de la machine offre `shaderInt64`, mais pas `shaderFloat64`.
Le shader reproduit l’addition de valeurs IEEE754 binary64 non négatives avec
des entiers 64 bits : normalisation, bits de garde/sticky, arrondi au plus proche
avec égalités au pair, subnormaux et infinis. Les calculs ne sont jamais ramenés
en float32. Les poids géométriques et explicites sont calculés par le contrat
CPU commun avant transfert ; aucun algorithme n’est copié dans Java.

Chaque tour examine tous les nœuds et consomme autant d’expansions. Le plafond
doit donc admettre au moins un tour pour progresser. Un refus de quota ne publie
aucun champ partiel et conserve les coûts pour le prochain appel. Les résultats
restent rattachés à leur génération. Les buffers GPU sont réservés au ledger
partagé selon `VkMemoryRequirements::size`, avant `vkAllocateMemory` ; les états
CPU et scratch de référence utilisent les allocateurs communs. Les allocations
internes opaques du pilote/pipeline ne sont pas une mesure du RSS.

## Construction et dépendances

L’option CMake `BEYONDTHESTARS_NATIVE_ENABLE_VULKAN` vaut OFF par défaut. ON
requiert des headers Vulkan disponibles au configure ; le loader est chargé
dynamiquement à l’exécution. Aucune dépendance n’est téléchargée par un build ou
par le SDK. Les consommateurs de l’artefact compilé n’ont besoin ni des headers
ni de glslang. OFF, loader absent, GPU matériel absent, shaderInt64 absent et
combinaison de modes inconnue donnent un résultat non supporté explicite.

La source GLSL, le header SPIR-V généré et les empreintes sont conservés. Le script
`tools/gpu/generate_compute_shader.py --check` vérifie source/header sans SDK ;
`--glslang <outil-16.6.0>` régénère le kernel. Khronos glslang est un outil externe
(voir sa licence upstream), pas une bibliothèque redistribuée. Les headers
Khronos Vulkan sont Apache-2.0 ou MIT selon les fichiers ; leur version et archive
sont enregistrées, mais leurs sources ne sont pas copiées dans le produit.

La sélection des dispositifs n’accepte que les types intégrés ou discrets, pas
un périphérique Vulkan CPU. Windows charge `vulkan-1.dll`, Linux `libvulkan.so.1`,
macOS `libvulkan.1.dylib`. Une absence de GPU compatible sur une plateforme reste
un refus, jamais une prétendue exécution GPU. Seules les plateformes réellement
exécutées dans le rapport de validation constituent une preuve de portabilité.
Les extensions `VK_KHR_portability_enumeration` et `VK_KHR_portability_subset`
sont activées lorsqu’elles sont annoncées, afin de permettre l’admission des
dispositifs de portabilité compatibles. Cela ne prouve pas une exécution macOS.

Sur cette machine, la couche D3D du système échoue : les replays sélectionnent
le manifeste Qualcomm dans l’environnement du processus. Utiliser le chemin
Windows avec **antislashs** : le loader installé ne résout pas correctement le
chemin relatif de la DLL avec le manifeste écrit en slashs. Aucune variable
d’environnement ou configuration système n’est modifiée par la bibliothèque.

## Mesures

Les mesures définitives doivent distinguer capture/provider, préparation des
arêtes, upload, construction CSR, recherche, readback et temps total, en séparant
premier appel et réutilisation. Les timestamps GPU excluent le temps d’attente et
de soumission hôte ; ils ne sont pas un gain applicatif. Une mesure fonctionnelle
initiale a montré un noyau rapide mais un coût total dominé par les nombreuses
soumissions, ce qui a motivé leur regroupement. Aucun gain n’est revendiqué sans
comparaison isolée contre la référence CPU et le solveur LPA existant.
Le [profilage retenu](../test/benchmarks/reports/gpu-compute-20260928/README.md)
ne montre aucun gain sur les champs Recast de cette Adreno ; CPU reste le défaut.

Références techniques primaires :
[features Vulkan](https://docs.vulkan.org/spec/latest/chapters/features.html),
[timestamps](https://docs.vulkan.org/spec/latest/chapters/queries.html),
[compute buffers](https://docs.vulkan.org/tutorial/latest/11_Compute_Shader.html),
[portability enumeration](https://docs.vulkan.org/refpages/latest/refpages/source/VK_KHR_portability_enumeration.html),
[portability subset](https://docs.vulkan.org/refpages/latest/refpages/source/VK_KHR_portability_subset.html),
[Khronos glslang 16.6.0](https://github.com/KhronosGroup/glslang/releases/tag/16.6.0).
