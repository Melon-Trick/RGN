# Streaming Surface partagé — 18 septembre 2026

Lot sur `main`, après `bced05e7`, Windows ARM64 Release. ABI 1.52 :
15 nouvelles entrées, 257 fonctions dans la table, 11 familles de configuration
contrôlées. [Contrat et exemple](../../../../docs/surface_streaming.md).

| Contrôle | Résultat |
| --- | --- |
| CTest complet | 155/156 au premier passage ; seul refus : manifeste d'exports non encore complété |
| Rejeu ciblé après ajout des 15 exports déclarés | 4/4 : exports, signatures, parité Java, Surface ; 156 contrats distincts validés |
| CTest minimal final | 95/95 |
| Java FFM complet et minimal | Succès, compilation `-Xlint:all -Werror` |
| Spotless / Javadoc | Succès |
| Clang-tidy | Huit unités modifiées/testées : succès après correction des includes |
| Générateur / inventaire des valeurs / IDE | Succès ; une seule racine Git IDE |

Le rejeu complet inclut Recast, mondes édités, parcours inversés, 24 cartes et
variantes, les benchmarks de contrat et le nouveau runner dynamique. Les
algorithmes natifs de Surface et de streaming ne sont pas réimplémentés ou
modifiés. Aucune nouvelle amélioration temporelle n'est revendiquée ; le refus
comparatif 20/21 du [lot précédent](../runner-dynamics-20260918/README.md)
et l'indisponibilité WSL restent ouverts.

Les nouveaux contrats vérifient politique/builder complets, projection, chemins
dans les deux sens, reconstruction transactionnelle, conservation de l'ancienne
génération, hystérésis, éviction, retrait et fermeture. Ils vérifient aussi les
callbacks retenus, double achèvement refusé, absence de réentrée, destruction C
pendant l'appel, cause d'exception Java puis reprise, budget avant invocation du
loader et budget de triangles avant copie. Le rayon positif reste refusé.

L'échec sur les bornes planes a révélé un vrai écart Java/C++ :
[correctif séparé et preuve](../planar-bounds-20260918/README.md).
Les essais de développement avaient aussi des erreurs de signature de builder
et d'attente du type d'exception ; ce ne sont pas des défauts du moteur.

## Duplication

AST : 1 096 fichiers, 6 227 méthodes, zéro groupe substantiel de méthodes
exactement dupliquées en production ou outillage. Les 123 erreurs de parsing
limitent l'exhaustivité. Les quatre nouveaux groupes Java normalisés restants
sont des adaptateurs : ajout/mise à jour d'invoker (durée de vie et transport
factorisés), adoption de Volume/provider (via `NativeHandles`) et lecture de
statistiques dont les champs ont des sens différents.

PMD CPD conserve les 13 groupes C++ exacts de production antérieurs (tables
numériques et parcours d'arêtes en deux passes), aucun Java ni outillage exact.
jscpd refuse toujours les deux blocs d'imports Java déjà signalés. Les seuils
ne changent pas et ces résultats ne sont pas présentés comme un scan global
entièrement vert. LINT-002 conserve les diagnostics extérieurs à ce lot.

[Archive des journaux, JUnit, audits et manifeste SHA-256](evidence.zip).
Rejeu : construire les profils `native-dev` et `native-minimal`, lancer CTest,
puis `bindings/java/run_tests.ps1 -SkipNativeBuild` avec la DLL et l'outil
`java-abi-layout` du profil. Le contrat ciblé est
`beyond-the-stars.surface-streaming-api`.

ARCH-001 reste ouvert : runtime de résolution, modificateurs et propriétaire
autonome d'occlusion restent à raccorder/auditer. SURF-001 et KIN-001 portent
respectivement le support corporel Surface et les contacts physiques.
