# Module Java sous modules/ — ARCH-001

Relocalisation qualifiée le 30 octobre 2026 depuis `75287bdb`, après le commit
séparé du [garde d'identités de revue](../review-source-identity-20261030/README.md).
`modules/rgn-java` possède les sources, scripts, catalogue et profils Java.
Le seul wrapper Gradle reste à la racine ; anciens wrappers et dossiers sources
vides retirés. Les sorties Gradle utilisent `build/gradle/rgn-java` par convention,
avec `rgn.java.buildDir` et l'override explicite du runner par hôte conservés.
Les runners autonomes restent utilisés en CI ; leurs sorties quittent aussi les sources.

## Cinq catégories et périmètre

| Catégorie | Preuve conservée |
| --- | --- |
| Sources/ownership | 723 fichiers relocalisés, dont710 sources Java et quatre CSV identiques en LF. Les cinq changements hors Java concernent les chemins des README, le build et les sorties des runners. Aucun algorithme, package public ou ABI modifié. Ancien dossier bindings absent. |
| Consommateurs/outils | Générateur, transports, parité, inventaire, scopes, CI, inspections et documentation suivent le nouveau propriétaire.85 tests Python Windows ;85 sélectionnés Linux dont83 exécutés/deux skips PowerShell attendus. Seulement les huit fichiers concernés ; pas de suite Python globale. Les1083 IDs/décisions de revue restent identiques, occurrences affichées au chemin actuel. |
| Produits Java | Graphe, sortie par défaut, override/clean, contrats, Javadoc, Spotless, architecture et publication passent sur les deux OS. Les1159 classes, JAR binaire et Javadoc sont strictement identiques par OS. Dans le sources JAR, les entrées sont les mêmes et seul `fr/vriege/rgn/internal/calls/README.md` change son lien vers le nouveau dossier. |
| Lecteurs natifs/interop | Cinq seuls CTests par OS sous `java-module-fixtures` : arrivée, cohortes, Engine/C réservés et publication Studio. Les deux bibliothèques SDK par OS, six paramètres d'outillage/configuration et toutes leurs recettes Ninja restent identiques. Smoke FFM exécuté par le `nativeTest` Gradle existant, main `JavaBindingSmokeTest`, sans second javac autonome. |
| Cycle de vie | Clean sur un output de test configuré retire cet output et conserve les sources. Les caches CMake/Java actuels et références actives restent conservés. Ancien build Java805,9Mo déplacé atomiquement sous un propriétaire de retrait, jamais copié ; publications/diagnostics et inventaires contrôlés avant suppression. Bilan dans `storage.json`. |

La figure [outcomes.png](outcomes.png) est dérivée des cinq JUnit par OS via
`tools/visualization/render_metric_table.py` et inspectée. PASS désigne seulement
le contrat CTest ciblé ; aucune qualification générale de navigation.

## Revue et limites

Gradle compose les produits, le module Java possède API/FFM, CMake conserve sa
compilation, ses outils et le SDK autonome. Les consommateurs dépendent du
propriétaire courant ; aucun ancien build feuille ni chemin de secours concurrent.
L'inventaire reste indépendant des parsers optionnels, importés seulement dans
`analyze` ; la même logique de parsing est conservée. Rôles production/test et
admission d'une seule racine physique ont leurs régressions. Les identités de revue
conservent fragments et multiensemble d'occurrences authentifiés : aucune nouvelle
approbation globale, seuil abaissé ou décision réécrite.

Le code de navigation, les contrats Intent/Candidate/Certificate/Admission/
ExecutionAuthority, les valeurs du schéma et les budgets restent inchangés.
La preuve de classes/bibliothèques identiques complète les seuls parcours rejoués ;
elle ne remplace pas une qualification universelle ni un nouveau replay Recast/CBS.
Pas de campagne Studio graphique ou de compilation des runners autonomes après Gradle.
Les mappings CI/IDE sont adaptés ; aucune exécution distante/IDE n'est revendiquée.
Engine et Studio restent dans leurs dossiers, à migrer dans leurs propres commits.
Le formatage Palantir est conservé ; aucun runtime Spring n'est ajouté.

L'ancien dépôt Maven de vérification représentait768,4Mo, avec snapshots accumulés.
Sa rétention automatique reste ouverte sous ARCH-001/PUB-001 pour un correctif
distinct. Avant retrait,273 JARs/91 entrées aux noms candidats sont examinés en
brut/LF/CRLF contre les sept empreintes historiques manquantes : aucun correspondant.
Ce contrôle de candidats ne constitue pas une nouvelle recherche exhaustive ni une
résolution REG-002. Les diagnostics anciens et entrées compact-arrival sont conservés.

Les sources, commandes, résultats, JUnit, recettes, hash des classes/JARs, comparaison
des sources et contrôles de rétention sont dans `evidence.tar.xz`. Tous les scratchs
WSL de ce lot sont copiés avec comparaison SHA256 puis retirés. Le vérificateur
contrôle la preuve retenue et, avec `--check-source`, les inputs qualifiés actuels :

```powershell
python -B test/benchmarks/reports/java-module-layout-20261030/verify.py --check-source
```

Remaining128/222,11 tickets actifs ; aucune case ou dette globale close par le déplacement.
