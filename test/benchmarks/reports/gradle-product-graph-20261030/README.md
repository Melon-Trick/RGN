# Graphe de produits Gradle — ARCH-001

Façade qualifiée le 30 octobre 2026 sur Windows et Ubuntu/WSL, à partir de
`e0db00a2b1b94457f7c486ca999bb0b9edf69b5a`. Un wrapper et un graphe Gradle
composent `rgn-engine`, `rgn-java`, `rgn-studio`, mappés sur les dossiers actuels.
Les anciens wrappers Java transmettent les arguments et le dossier appelant ;
leurs settings/distribution indépendants sont retirés, licence déplacée avec eux.
Les coordonnées Java, identités C++/C/JPMS et paramètres de navigation restent inchangés.

## Contrat et revue d'architecture

Propriétaire de composition : settings/build racine. Les deux modules natifs
déclarent seulement leurs cibles ; le script partagé possède les propriétés et
tâches. `NativeBuildLease` borne à un writer ces tâches dans une invocation.
`tools/build/gradle_native.py` admet le cache/la sélection et délègue aux helpers
existants de `development.py`/`regression.cmake`, sans recopier leur politique.
CMake reste propriétaire des dépendances, outils, objets, régénération éventuelle
du graphe et SDK autonome. Aucune commande de configure/clean CMake, tentative de
secours ou copie SDK n'est ajoutée. Un autre processus externe doit rester sérialisé.

SRP et inversion : orchestration de produits, admission de commandes, compilation
et navigation ont leurs propriétaires distincts. Les tâches Java n'imposent pas
de build C++/Studio ; les checks natifs refusent Java/Python pour empêcher une
récursion ou une campagne implicite. Substitution : les chemins du cache sont
conservés, les outils absents/arbres étrangers/configurations manquantes sont
refusés avant lancement ; l'échec d'un build est retourné sans retry. Les réglages
de ressources sont explicites. Les cinq contrats de navigation et l'autorité
physique ne changent pas ; aucun moteur parallèle, algorithme ou ABI n'est ajouté.

## Cinq catégories de preuves

| Catégorie | Résultat et portée |
| --- | --- |
| Graphe et wrapper | Trois projets sous un seul root sur les deux OS. Distribution 9.7.1, JAR et propriétés déplacés sans changement ; licence/scripts identiques en LF aux blobs de référence. Toutes les commandes Gradle utilisent `--offline`. |
| Admission et incrémental | Huit tests du seul module `test_gradle_native.py` par OS : outils/caches, origine, cibles, configuration, scopes, chemins Windows et refus sans retry. Windows : Engine et GUI Studio construits, puis deux appels Ninja sans travail ; Linux : Engine sans travail, Studio graphique non qualifié dans l'arbre headless. Deux seuls CTests par OS passent via les scopes `vector-norm` et `studio-box-geometry`, sans Java/Python ajouté à ces sélections. |
| Concurrence | Windows, témoin exclusif : un des deux processus directs est refusé ; les deux tâches Gradle sous `--parallel --max-workers=4` réussissent avec intervalles disjoints. Le témoin remplace Python pour tester l'ordonnancement, sans compiler. Les tâches réelles partagent aussi le même bail. |
| Java et consommateurs | 22 tests du seul `test_development.py` par OS, dont l'initialiseur limité à `:rgn-java`. Les wrappers historiques avec `-p bindings/java`, l'initialiseur réel du runner, `check` et `verifyPublication` passent sur les deux OS. Contrats, Javadoc, Spotless et architecture exécutés ; cinq types d'artefacts Maven présents, GAV/JPMS inspectés. Aucune tâche native du root n'est lancée par ce parcours. |
| Clean et rétention | Clean réel sur les deux OS : trois dossiers de sorties Gradle et une sortie Java de test retirés. Sept empreintes Windows/six Linux de caches, graphes, binaires et artefacts de référence restent identiques avant/après build incrémental et clean. Le marqueur étranger Windows et les rapports explicitement placés hors clean sous Linux restent présents. Scratch Linux copié avec comparaison SHA256 puis retiré. |

Les 30 tests Python par OS utilisent `development.py --scope tools` avec les
deux seuls `--python-test` explicites. Les CTests ne qualifient que le câblage des
deux sélections indiquées ; aucun replay de comportement Ground/CBS/Recast/FFM
n'est revendiqué. Les données, commandes, sorties, JUnit, manifestes, sources et
scripts privés de validation sont dans `evidence.tar.xz`.

Les diagnostics rouges restent conservés : premier essai Python Windows refusé
par son Temp sandbox, chemin Studio avec antislashs refusé avant normalisation,
et wrapper transmettant deux `-p` avant correction. Le premier est corrigé par
un Temp possédé ; les deux autres ont leur contrôle final réel et leurs contrats.
Les erreurs de préparation du harness sont distinctes des résultats du produit.

## Limites et suite

Aucune amélioration de temps de build n'est revendiquée. WSL attend notamment
dans `VerifyGlobs.cmake` sur le montage Windows ; Java termine en 4m42 dans ce
lot. Les checks de plusieurs modules font encore des passes incrémentales
distinctes. Ne pas contourner la fraîcheur ou supprimer les caches pour cela.

Les dossiers ne sont pas encore déplacés vers `modules/`. Inventorier ensuite
CMake, CI, scripts, imports, documentation, installations et lancements avant
ce déplacement. Les mappings Qodana/inspecteur et déclencheurs CI sont adaptés ;
le script PowerShell est parsé, aucune exécution IDE/Qodana/CI n'est revendiquée.
Le formatage Palantir reste conservé ; aucune dépendance Spring n'est ajoutée.
ARCH-001/PLAN-001 restent ouverts ; compteur **128/222**, aucune case close.

```powershell
python -B test/benchmarks/reports/gradle-product-graph-20261030/verify.py --check-source
```

Les [commandes du graphe](../../../../docs/gradle_build.md) décrivent les
propriétés publiques, scopes, sorties et frontières du clean. `storage.json`
consigne le bilan de rétention local ; aucune mesure du VHD ou du SDK installé
n'est déduite du volume des fichiers de développement.
