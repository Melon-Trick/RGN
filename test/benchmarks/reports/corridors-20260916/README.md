# ARCH-001 — Corridors communs et repères mobiles

16 septembre 2026, Windows ARM64, LLVM-MinGW Release ; référence `3090eb1f`.

Ground, Surface et Volume publient le même contrat de cellules, sommets et faces,
avec géométrie typée, provenance de source et de repère. La capture volumique
réutilise le raycaster du trajet calculé ; sa limite est configurable en C++, C,
Java et dans l'éditeur. Les repères mobiles transforment désormais aussi les
corridors, avec conservation des captures historiques et recalage transactionnel.

Java partage `QueryableNavigation` et le marshalling de requête. L'ABI 1.34 conserve
138 entrées ; les anciens préfixes C et constructeurs Java restent couverts.
L'async imbriquant la requête par valeur passe explicitement en version 2, avec
lecture compatible du layout version 1, y compris ses extensions.

## Résultats retenus

| Contrôle | Résultat |
| --- | --- |
| Suite native complète | **137/137**, dont corpus Recast externe, éditions, trajets inversés, contrats et catalogue éditeur |
| Configuration minimale | **77/77** |
| Capture Volume | Cinq algorithmes × trois échelles × monde original/modifié × deux directions ; limites et annulation |
| Java FFM | Complet et minimal ; sources communes, sync/async, pages, durée de vie et compatibilité ABI |
| Anciennes implémentations | Deux reproductions rouges : corridor Volume absent et sommets non transformés dans les repères |
| Qualité du lot | 19 unités clang-tidy propres ; contrôle final supplémentaire du test multi-algorithmes ; Spotless et Javadoc passent |
| Comparatif conservateur | **20/21** ; seuils et workloads inchangés |

Le seul refus comparatif est `trajectory.ground_corridor_bytes` : **9 832 →
9 856 octets**. Le snapshot possède trois identités 64 bits supplémentaires
(génération source, repère, génération du repère), soit **24 octets fixes** ;
l'enum utilise le padding existant. Le comptage inclut ce coût. Le rapport rouge
est conservé et les seuils ne sont pas modifiés. La comparaison temporelle de
`trajectory` s'arrête sur ce refus de ressource : elle n'est pas validée. Les
20 autres comparatifs passent leurs paires alternées et contrôles de référence.
Aucun gain temporel n'est revendiqué.

L'inventaire des méthodes couvre 905 fichiers et 5 023 méthodes : aucun groupe
exact substantiel de production. jscpd 4.0.5 trouve zéro clone sur ses 680 fichiers
avec la configuration existante. PMD 7.27.0 conserve des candidats ; aucun groupe
exact de production ne touche les fichiers modifiés. La comparaison des corps
avec `3090eb1f` ajoute un seul groupe normalisé substantiel : les trois adaptateurs
Java `findPath` délèguent au marshalling commun, mais appellent des entrées natives
distinctes avec leurs handles respectifs. Ces adaptations restent nécessaires.
Les 100 fichiers à erreurs de parse Tree-sitter et les candidats globaux restent
à revoir ; ceci ne prouve pas zéro duplication sémantique ni zéro code mort.

CLion n'est pas installé à l'emplacement détecté ; son lancement échoue avant
analyse (log retenu). WSL n'a pas été relancé pour ce lot : **pas de validation
Linux/macOS annoncée**. Les régions natives Volume/Surface, l'admission globale
du scratch et la matrice exhaustive des capacités restent dans ARCH-001.

## Images issues du runner

![Corridors Ground et Flight](catalog.png)

Les quatre images proviennent des exports natifs du même runner que l'éditeur,
pas de captures de son interface. Le corridor représente le trajet actuellement
retenu ; la trace orange peut couvrir plusieurs étapes déjà exécutées. La durée
sous le titre est simulée ; construction et recherche sont mesurées en ms.
Les sources JSON compressées, le résumé des 24 cartes et leurs empreintes sont
dans `evidence.zip`. Les axes gardent des proportions cohérentes.

## Rejeu et fichiers

`evidence.zip` conserve les logs complets/minimaux/Java, JUnit, le comparatif
refusé, les preuves rouges, les audits et les données des images. Son manifeste
contient les empreintes SHA-256. Les binaires de référence restent localement
sous `build/Windows/corridor-reference-3090eb1f` ; leur manifeste est archivé,
les exécutables ne sont pas ajoutés à Git.

```powershell
ctest --test-dir build/Windows/native-dev --output-on-failure
ctest --test-dir build/Windows/native-minimal --output-on-failure
./bindings/java/run_tests.ps1 -SkipNativeBuild -OutputRoot build/corridor-java-replay
python test/benchmarks/reports/corridors-20260916/red_probe.py --candidate build/Windows/native-dev --reference build/Windows/corridor-reference-3090eb1f --output build/corridor-red-replay
python test/benchmarks/reports/jump-range-20260916/compare.py build/Windows/corridor-reference-3090eb1f build/Windows/native-dev "$env:TEMP/bts-corridor-benchmarks-replay"
python tools/visualization/render_editor_campaign.py --help
```

La suite complète finale précède uniquement l'extension du test Volume à cinq
algorithmes ; cette extension est ensuite compilée dans les deux configurations,
rejouée séparément en complet et incluse dans les 77 tests minimaux. La production
native et les exécutables de benchmark n'ont pas changé entre ces validations.
Le premier contrôle numérique refusé après formatage de macros est conservé :
les trois macros ont été restaurées, sans modification de baseline, puis la
suite finale passe.
