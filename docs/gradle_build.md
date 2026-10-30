# Graphe de build RGN

Gradle orchestre trois produits : `:rgn-engine` (C++ et transport C), `:rgn-java`
(API et bindings FFM) et `:rgn-studio` (application native). Les fonctionnalités
restent des sous-packages cohésifs, pas des modules Gradle supplémentaires.
Les dossiers physiques restent `native`, `bindings/java` et `tools/editor` pendant
la première étape ; les déplacer exige encore la qualification de leurs consommateurs.
Le schéma partagé reste sous `config`. Aucun runtime Spring n'est ajouté ; le
formatage Java existant reste inchangé dans ce lot.

## Propriétaires

Le wrapper racine est l'unique distribution Gradle. Les deux wrappers historiques
sous `bindings/java` redirigent vers lui en conservant les arguments et le dossier
appelant. Les commandes CI existantes avec `-p bindings/java` restent valides ;
depuis ce dossier, les tâches sans préfixe sélectionnent aussi ce module.
La publication Java garde ses coordonnées,
son niveau Java25 et ses tâches `contractTest`, `nativeTest`, `verifyPublication`.
Construire Java ne construit pas Studio ni le moteur ; `nativeTest` garde la
bibliothèque et la sonde ABI explicitement choisies par le caller.

CMake reste l'autorité des dépendances, outils, objets et installations natifs ;
le SDK C++ reste utilisable sans Gradle/JVM. Le bridge Gradle réutilise les helpers
de cache/outils et le runner de développement existants, sans recopier leur politique.
Il exige un arbre de ce checkout déjà configuré, conserve les chemins d'outils
du cache et refuse un outil absent. Il n'émet aucune commande de configuration/
nettoyage et ne retente pas un échec. CMake peut régénérer son propre graphe pendant
un build incrémental si ses entrées le demandent. Une migration d'outillage demeure
une opération distincte.

Un bail Gradle sérialise les tâches natives dans une invocation, même sous
`--parallel`. Ne pas lancer simultanément un autre CMake/Gradle sur le même arbre.
Le contrôle porte sur ce graphe, pas sur un verrou entre processus indépendants.

## Commandes ciblées

Depuis la racine, Windows utilise `gradlew.bat`, Linux/macOS `./gradlew`.
Exemples Windows sur l'arbre existant, sans reconstruction d'une copie SDK :

```powershell
.\gradlew.bat projects
.\gradlew.bat :rgn-java:contractTest
.\gradlew.bat :rgn-engine:assemble "-Prgn.native.buildDir=build/Windows/editor" "-Prgn.native.jobs=2"
.\gradlew.bat :rgn-studio:assemble "-Prgn.native.buildDir=build/Windows/editor" "-Prgn.native.jobs=2"
.\gradlew.bat :rgn-engine:check "-Prgn.native.buildDir=build/Windows/editor" "-Prgn.native.jobs=2" "-Prgn-engine.testScopes=vector-norm"
.\gradlew.bat :rgn-studio:check "-Prgn.native.buildDir=build/Windows/editor" "-Prgn.native.jobs=2" "-Prgn-studio.testScopes=studio-box-geometry"
```

`rgn.native.buildDir` et `rgn.native.jobs` sont obligatoires pour les tâches natives.
`rgn.native.configuration` est nécessaire pour un générateur multi-configuration ;
sinon le type du cache est conservé. `rgn.python` choisit l'interpréteur (par défaut
`python` sous Windows, `python3` ailleurs). Engine assemble seulement `rgn_native`
et `rgn_c` ; Studio assemble seulement `rgn.editor`, qui doit exister dans l'arbre.
Un arbre headless ne construit pas l'application graphique.

Chaque check natif exige les scopes explicites du module, séparés par virgules,
dans le [catalogue existant](../tools/test/DEVELOPMENT.md). Le bridge refuse
`auto`, `full`, les scopes vides et les sélections Java/Python pour éviter une
récursion Gradle ou une campagne implicite. La pertinence des scopes reste à
choisir selon le changement ; un passage ciblé ne qualifie pas tout le produit.
Les rapports explicites restent dans `build/gradle/<module>/verification`.
`<module>.reportDir` permet une destination utilisateur ; sous WSL, choisir un
scratch Linux `/tmp`, puis copier seulement les rapports terminés. Un override
extérieur n'est pas supprimé par `clean` et reste sous la rétention de son propriétaire.
`build`/`check` racine composent les trois modules : ils nécessitent les deux
sélections natives et ne sont pas la boucle de feedback ordinaire.

## Stockage et suite de migration

`clean` racine compose uniquement les sorties Gradle des modules et son propre
`build/gradle/root`. Les sorties natives Gradle sont sous `build/gradle/rgn-engine`
et `build/gradle/rgn-studio` ; Java conserve `bindings/java/build` ou son override
explicite. Aucun `clean` ne supprime les arbres CMake, SDK ou worktrees de référence
contenus dans le parent `build/`. Les caches de dépendances de l'hôte restent partagés.

La suite est de déplacer les trois sources vers `modules/` après inventaire des
références CMake, scripts, CI, documentation et tests, puis qualification des
installations/publications et lancements Studio. Le présent graphe ne prouve pas
ces déplacements et ne ferme pas ARCH-001 ou les autres dettes de composition.
