# Graphe de build RGN

Gradle orchestre trois produits : `:rgn-engine` (C++ et transport C), `:rgn-java`
(API et bindings FFM) et `:rgn-studio` (application native). Les fonctionnalités
restent des sous-packages cohésifs, pas des modules Gradle supplémentaires.
Les trois produits sont situés dans `modules/rgn-java`, `modules/rgn-engine`
et `modules/rgn-studio`.
Le schéma partagé reste sous `config`. Aucun runtime Spring n'est ajouté ; le
formatage Java existant reste inchangé dans ce lot.

## Propriétaires

Le wrapper racine est l'unique entrée Gradle. Les wrappers de l'ancien dossier
Java sont retirés avec leur propriétaire. Depuis la racine, utiliser les tâches
qualifiées `:rgn-java:...` ; `-p modules/rgn-java` sélectionne aussi ce module.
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

L'entrée CMake reste la racine du dépôt (`cmake -S . -B <arbre>`), qui compose
le module Engine. Son sous-arbre **binaire** reste `<arbre>/native` ; les noms de
bibliothèques, cibles, exports et probes ABI restent les mêmes. Ce dossier de
sortie n'est pas un second propriétaire de sources.

Studio garde de même `<arbre>/tools/editor` comme namespace binaire. Ses lanceurs
sont désormais `modules/rgn-studio/run.ps1` et `modules/rgn-studio/run.sh` ; ils
conservent leurs choix de build et la signification des chemins du caller.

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
et `build/gradle/rgn-studio` ; Java utilise `build/gradle/rgn-java` ou le choix
`rgn.java.buildDir`. Un override explicite de layout, notamment celui du runner
de développement par hôte, reste prioritaire sur cette convention.
Aucun `clean` ne supprime les arbres CMake, SDK ou worktrees de référence
contenus dans le parent `build/`. Les caches de dépendances de l'hôte restent partagés.

Les runners Java autonomes restent des outils optionnels, utilisés aussi en CI.
Leurs sorties par défaut sont sous `build/<OS>/java-manual`, avec le choix
`-OutputRoot` Windows conservé. Ne pas les relancer après un check Gradle pour
compiler une deuxième fois : réutiliser `nativeTest` comme indiqué par le guide
de développement.

Les trois propriétaires sont physiquement regroupés sous `modules/`, sans
ancien build feuille ni wrapper concurrent. Cette organisation ne ferme pas
ARCH-001 ou les autres dettes de composition. La rétention du garde headless et
les propriétaires physiques encore partiels restent des lots distincts, avant
la reprise fonctionnelle de PLAN-001.

La [qualification du déplacement Java](../test/benchmarks/reports/java-module-layout-20261030/README.md) conserve les classes,
bibliothèques et recettes natives ; les cinq lecteurs de CSV et le smoke FFM
sont explicitement bornés. Les anciennes publications de vérification étaient
accumulées ; le [propriétaire de vérification](../test/benchmarks/reports/java-publication-retention-20261030/README.md)
borne maintenant ses sorties à un résultat validé et un candidat.
`-Prgn.java.verificationDir=<conteneur exclusif>` choisit ce conteneur ; défaut
`<build Java>/verification-publication`, résultat Maven sous `repository/`.
Une nouvelle publication explicite remplace le candidat précédent, même échoué ;
archiver d’abord son diagnostic si nécessaire. Le verrou couvre toute la publication
et la validation des cinq artefacts courants précède le remplacement par renommage.
Les dépôts ordinaires, MavenLocal et l’ancien `<build Java>/repository` gardent
leurs propriétaires ; ce writer ne les nettoie pas. Le contrat exige un système de
fichiers local avec verrou/renommage atomique et aucune mutation extérieure dans
son conteneur. Une erreur tardive indique si le nouveau résultat est déjà publié ;
la prochaine tentative explicite termine la récupération, sans retry implicite.
