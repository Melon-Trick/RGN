# Comparateur des files de recherche — 10 septembre 2026

Les recherches classique, cinématique et hiérarchique partagent désormais
`SearchFrontierOrder` dans le module interne planning/search. Le coût total
estimé le plus faible reste prioritaire ; à égalité, le coût déjà parcouru le
plus élevé est préféré. Les priorités identiques restent équivalentes, sans
nouveau départage par coordonnées ou cap. Chaque recherche conserve son type
de nœud, ses données et son allocateur. Aucun contrat public ni comportement
spécifique à Minecraft n'est introduit dans le noyau.

Base : `d4e02244`. [Résultats et empreintes](validation.json).

## Ordre des files avant/après

Le test `pathfinding` existant vérifie maintenant les 720 permutations
d'insertion de six priorités, pour chacune des files classique et cinématique :
**1 440 files et 8 640 extractions**. L'ordre attendu couvre une estimation
nulle, la plus petite valeur subnormale positive, deux estimations égales avec
des coûts parcourus distincts, le flottant adjacent à 1 et le maximum fini.
Deux cas supplémentaires par type vérifient les zéros signés et le départage
de coûts lorsque les estimations valent toutes deux l'infini.

Le test a passé avant extraction sur les anciens comparateurs, puis après
extraction dans la suite complète. Les recherches hiérarchiques sont exercées
par les scénarios existants de `pathfinding`, qui vérifient notamment que la
recherche grossière développe réellement des nœuds. Le test des permutations
n'accède pas au type privé de nœud hiérarchique ; ce dernier utilise le même
template de comparaison.

## Non-régression

| Contrôle | Résultat |
|---|---|
| Build strict Windows ARM64 Release | Réussi |
| Tests natifs, six tests de corpus Recast inclus | 83/83, 17,66 s |
| Benchmarks historiques séquentiels | 21/21, 9,58 s ; seuils inchangés |
| Résultats imprimés des benchmarks avant/après | 168 métriques non temporelles identiques |
| Intégrations Minecraft avec la DLL reconstruite | 17 navigation + 14 replay passent |
| Architecture Minecraft | Réussie |
| Images CTest | Quatre régénérées ; boucle de mouvement examinée |
| Clang-tidy global | 266 fichiers : 249 passent, 17 échouent sur les mêmes 94 diagnostics uniques |
| Clang-tidy sur les trois sources modifiées et le test | Aucun diagnostic |
| Format / marqueurs explicites de dette | 508 / 793 fichiers, contrôles réussis |

La comparaison avec le passage du lot caméra précédent porte sur les valeurs
imprimées : nombres de points, expansions, coûts, checksums, allocations,
tailles et autres compteurs. Les durées et ratios de vitesse sont exclus.
Les [168 valeurs comparées](benchmark-results.json) sont archivées, dont les
résultats des 200 détours et 200 retours cinématiques. Cette identité complète
les seuils historiques ; elle ne constitue pas une comparaison de tous les
états intermédiaires ni de chaque point de trajectoire. Aucun gain CPU n'est
attribué à ce passage isolé.

Les 35 tests caméra/testkit restent à jour dans Gradle, sans nouvelle exécution
pour ce changement C++ ; les deux tâches d'intégration native ont bien été
réexécutées. Les images se trouvent dans
`build/Windows/search-order-visual-review/`. Les intégrations Minecraft utilisent
des observations simulées et la suite native Linux n'a pas été rejouée.

## Duplication et limites

L'inventaire couvre **916 fichiers et 4 915 corps**. Les groupes de corps exacts
C/C++ de production d'au moins 30 tokens passent de **10 à 9**, et les deux
groupes Java restent présents. CPD exact à 100 tokens conserve 22 groupes C/C++
et zéro groupe Java de production ; jscpd historique reste à zéro avec les
mêmes seuils de 12 lignes / 100 tokens.

Les [corps exacts restants](duplication.json), candidats normalisés et 88 fichiers
signalés avec des erreurs de parse restent suivis dans `debt.md`. Aucun zéro
global de duplication n'est établi. Les coûts NaN n'ont pas d'ordre strict
garanti par ce comparateur ; cette extraction conserve la politique existante.

## Rejouer

Depuis la racine, après configuration du build natif avec Ground :

```sh
cmake --build build/Windows/native-dev --parallel 6
ctest --test-dir build/Windows/native-dev -R '^beyond-the-stars.pathfinding$' --output-on-failure
ctest --test-dir build/Windows/native-dev -E benchmark-contract --output-on-failure --parallel 4
ctest --test-dir build/Windows/native-dev -R benchmark-contract --output-on-failure --parallel 1
```

Rejouer les intégrations `:common:navigation:nativeIntegrationTest` et
`:common:replay:nativeIntegrationTest` avec la DLL reconstruite, puis
`verifyArchitecture`. Les [détecteurs de duplication](../../../../tools/lint/DUPLICATION.md)
conservent leurs versions et scopes. Les logs sont dans `build/search-order-*.log`,
les rapports bruts dans `build/search-order-audit/` et `build/search-order-tidy/`.
La capture des métriques avant changement provient du passage validé sur
`d4e02244`, conservé dans `build/search-order-benchmarks-before-detail.log`.
