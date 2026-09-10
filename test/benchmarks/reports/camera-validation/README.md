# Validations caméra partagées — 10 septembre 2026

Les quatre helpers de validation positive des intentions, contraintes et profils
caméra utilisent désormais `CameraParameterValidation` dans le module contracts.
Le contrat reste une valeur finie strictement positive, avec le même message
et le même ordre d'exceptions. La conversion float vers double est exacte ; les
champs des records conservent leur type. L'amortissement garde sa validation
non négative distincte. Aucun code C++ ni seuil de benchmark n'est modifié.

Base : `5c91476e`. [Résultats et empreintes](validation.json).

## Contrats avant/après

Le nouveau test des constructeurs publics a passé sur les quatre anciennes
implémentations avant leur extraction, puis sur l'implémentation partagée.

| Contrôle | Cas |
|---|---:|
| Champs positifs float/double | 16 |
| Rejets : négatifs, deux zéros signés, infinis, NaN | 112 |
| Valeurs conservées : subnormale minimale, normale minimale, 0,5, 1, maximum fini | 80 |
| Domaine non négatif de l'amortissement | 8 |
| Ordre des exceptions des constructeurs | 5 |

Ces cas sont regroupés dans trois tests JUnit. Les tests existants des sept
stratégies de rotation, des courbes d'interpolation et du contrôleur caméra
passent également : 13 tests caméra au total, avant et après.

## Non-régression

| Contrôle | Résultat |
|---|---|
| Tests des 11 modules Java communs | 74 passent, aucun échec ni ignoré ; certains modules n'ont pas de tests autonomes |
| Intégrations natives Minecraft | 17 navigation + 14 replay passent |
| Compilation Java stricte / Spotless / architecture | Réussis |
| Suite native existante, dont six tests de corpus Recast | 83/83, 10,22 s |
| Contrats historiques, exécution séquentielle | 21/21, 8,87 s ; seuils inchangés |
| Images CTest | Quatre régénérées ; vue obstacle 3D examinée |
| DLL native | SHA-256 identique avant/après |
| Marqueurs explicites de dette | Aucun dans les 792 sources parcourues |

Les 32 requêtes streaming sur 250 000 triangles et 128 tuiles prennent
211,068 ms, avec 1 140 points et checksum 38 496. Le passage à chaud reconstruit
zéro tuile ; l'édition en reconstruit une. Ces résultats préservent les contrats
historiques. Aucun gain de performance n'est attribué à cette extraction Java.

Les images locales sont dans `build/Windows/camera-validation-visual-review/`.
Elles vérifient les sorties natives ; elles ne démontrent pas le suivi caméra
dans une session physique Minecraft. Les intégrations utilisent des observations
simulées. La suite native Linux et le lint C++ global n'ont pas été rejoués pour
ce changement Java ; les limites précédentes restent dans `debt.md`.

## Duplication

| Détecteur | Résultat |
|---|---|
| Tree-sitter, corps exacts Java de production d'au moins 30 tokens | 4 → 2 groupes |
| Tree-sitter, corps exacts C/C++ de production d'au moins 30 tokens | 10 groupes, inchangé |
| CPD 7.27.0, production exacte, 100 tokens | C/C++ : 22 groupes ; Java : zéro, inchangés |
| jscpd 4.0.5 historique, 12 lignes / 100 tokens | Zéro groupe, configuration inchangée |
| Inventaire Tree-sitter | 915 fichiers, 4 916 corps, 88 fichiers signalés avec erreurs de parse |

Les [corps exacts de production restants](duplication.json) incluent les deux
constructeurs `WorldVector` / `NavigationVector`, qui représentent des repères
distincts, et les surcharges `requireRange(int, ...)` / `requireRange(long, ...)`.
Leur contrat doit être examiné avant consolidation. Les candidats normalisés,
les macros et les erreurs de parse empêchent toujours de conclure à zéro
duplication globale. Les versions, scopes et douze passes CPD sont archivés
dans `validation.json` ; les rapports bruts restent dans
`build/camera-validation-audit/`.

## Rejouer

Depuis `platforms/minecraft`, avec le JDK 25 configuré :

```powershell
$modules = 'contracts','runtime','commands','world','movement','camera','navigation','diagnostics','replay','presentation','testkit'
$checks = $modules | ForEach-Object { ":common:${_}:test"; ":common:${_}:spotlessCheck" }
./gradlew @checks :common:navigation:nativeIntegrationTest :common:replay:nativeIntegrationTest verifyArchitecture -PnativeLibrary=C:/Users/vriegert/v/BeyondTheStars/build/Windows/native-dev/native/libbeyond_the_stars_c.dll --no-daemon
```

Depuis la racine, sur le build natif existant configuré avec Ground :

```sh
ctest --test-dir build/Windows/native-dev -E benchmark-contract --output-on-failure --parallel 4
ctest --test-dir build/Windows/native-dev -R benchmark-contract --output-on-failure --parallel 1
```

Rejouer les trois [détecteurs de duplication](../../../../tools/lint/DUPLICATION.md)
après formatage. Les logs du lot sont `build/camera-validation-*.log` ; le log et
les XML caméra avant extraction sont conservés dans
`build/camera-validation-before.log` et `build/camera-validation-baseline/`.
