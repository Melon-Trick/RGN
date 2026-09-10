# Validité des valeurs Java — 10 septembre 2026

Les deux groupes de corps exacts Java de production restants d'au moins
30 tokens sont consolidés, à seuils inchangés. Base : `3c989752`.

`WorldVector` et `NavigationVector` partagent `VectorComponentValidation`
dans le module contracts. Ce prédicat ne dépend pas du repère et ne convertit
aucune composante. Les deux records, leurs méthodes publiques et les conversions
d'axes restent distincts. Le helper ne crée ni tableau ni vecteur intermédiaire.

La surcharge privée `requireRange(int, ...)` est supprimée : les arguments
entiers utilisent le contrôle long existant par élargissement exact. Les champs
restent int ou long et les messages restent identiques. Les règles float
conservent leur surcharge et leur contrôle de finitude.

## Contrats avant/après

Les six tests JUnit des coordonnées et paramètres passent avant la modification
de production, puis après. Ils utilisent les constructeurs publics ; la réflexion
du test permet de varier chaque champ des records avec les autres valeurs par défaut.

| Vérification | Résultat |
|---|---:|
| Triplets finis, dont subnormaux, extrêmes et deux zéros signés | 1 000 |
| Rejets par axe dans les deux types : infinis et trois motifs NaN | 30 |
| Paramètres entiers, limites inclusives et valeurs adjacentes | 19 |
| Valeurs entières acceptées et conservées | 76 |
| Rejets entiers, dont extrêmes int/long ; messages exacts | 76 |
| Rejets float conservés | 4 |
| Ordre des exceptions des champs | 2 |

Les conversions vectorielles sont vérifiées dans les deux sens, avec les bits
des composantes et la distinction des zéros signés. Le test historique de
l'orientation des triangles continue de passer. `javap -public` conserve
exactement les signatures des trois types existants modifiés ; seul le nouveau
type de validation est ajouté.

## Régressions et mesures

Les [résultats et empreintes](validation.json) archivent les tests, les audits
et les durées. Les 78 tests des modules Java communs et les 31 intégrations
natives navigation/replay passent, ainsi que Spotless, la compilation stricte
Java et `verifyArchitecture`. Gradle conserve les résultats valides des tâches
inchangées ; certains modules communs n'ont pas de tests autonomes.

La suite native existante passe 84 tests, dont six tests de corpus Recast.
Les 21 benchmarks historiques sont rejoués en série ; leurs seuils restent
inchangés et leurs [168 métriques non temporelles](benchmark-results.json)
sont identiques au lot précédent. Le code C++ et la DLL native sont inchangés.
Aucun gain de performance n'est déduit de ces mesures isolées.

Les quatre images sont régénérées après les analyses lourdes dans
`build/Windows/java-value-contracts-visual-review/` ; la vue obstacle 3D est
examinée. Ces images présentent les sorties natives. Les intégrations Minecraft
utilisent des observations simulées et ne valident pas une session physique.

## Duplication et limites

Tree-sitter inventorie 920 fichiers et 4 937 corps. Aucun groupe de corps exacts
de production C/C++ ou Java d'au moins 30 tokens n'est détecté. Les wrappers
courts restent inventoriés : 73 groupes C/C++ et 20 Java. Les deux constructeurs
vectoriels partagent maintenant un appel court au même contrôle.

CPD conserve 22 groupes de blocs partiels C/C++ exacts de production à
100 tokens et zéro groupe Java. jscpd historique reste à zéro, à configuration
inchangée. Les douze passes CPD et les compteurs détaillés sont archivés.

Ces résultats ne prouvent pas zéro duplication globale : les candidats normalisés,
blocs partiels, cas courts et 88 fichiers signalés avec erreurs de parse restent
ouverts. Le lint C++ global n'est pas rejoué pour cette modification Java ; les
94 diagnostics précédents restent suivis. La suite native Linux n'est pas rejouée.

## Rejouer

Depuis `platforms/minecraft`, avec le JDK 25 configuré :

```powershell
$modules = 'contracts','runtime','commands','world','movement','camera','navigation','diagnostics','replay','presentation','testkit'
$checks = $modules | ForEach-Object { ":common:${_}:test"; ":common:${_}:spotlessCheck" }
./gradlew @checks :common:navigation:nativeIntegrationTest :common:replay:nativeIntegrationTest verifyArchitecture -PnativeLibrary=C:/Users/vriegert/v/BeyondTheStars/build/Windows/native-dev/native/libbeyond_the_stars_c.dll --no-daemon
```

Depuis la racine, avec le build natif existant :

```sh
ctest --test-dir build/Windows/native-dev -E benchmark-contract --output-on-failure --parallel 4
ctest --test-dir build/Windows/native-dev -R benchmark-contract --output-on-failure --parallel 1
```

Rejouer les [trois détecteurs](../../../../tools/lint/DUPLICATION.md) après
formatage. Les logs et rapports bruts sont dans `build/java-value-contracts-*`.
