# Démarrage Java

## Dépendance Gradle

Utilisez un JDK 25 et l'architecture JVM visée par l'image native. RGN se résout au dépôt Maven de MelonTrick ou dans votre dépôt local si vous l'avez publié depuis le projet.

```kotlin
plugins { application }

java {
    toolchain.languageVersion.set(JavaLanguageVersion.of(25))
}

repositories {
    maven { url = uri("https://dev.vriege.fr/maven/") }
}

dependencies {
    implementation("dev.vriege.rgn:rgn-java-bindings:1.0.0")
}

application {
    mainClass.set("GroundPlan")
    applicationDefaultJvmArgs = listOf("--enable-native-access=ALL-UNNAMED")
}
```

Si vous consommez une publication locale, utilisez `mavenLocal()` en premier dans `repositories` et vérifiez la provenance de l'artefact résolu. L'application choisit l'image au démarrage d'après l'OS et l'architecture de la JVM. Le jeu d'images dépend de la publication. `RgnRuntime.bundledAvailable()` répond pour la JVM courante. Une archive peut contenir les chemins `META-INF/rgn/native/<cible>/…`. Le build autorise Windows, Linux et macOS en x64 et ARM64. La tâche de publication MelonTrick exige au minimum Windows x64, Windows ARM64 et Linux x64.

Pour un lancement sans plugin Application, passez `--enable-native-access=ALL-UNNAMED` lorsque le JAR est sur le classpath. Avec un lancement modulaire, attribuez l'accès natif au module qui effectue le chargement. Utilisez `-Xcheck:jni` en développement pour les diagnostics JNI. [Commande Java du JDK 25](https://docs.oracle.com/en/java/javase/25/docs/specs/man/java.html).

## Charger la bibliothèque

```java
import java.nio.file.Path;
import rgn.navigation.ground.GroundPlanner;
import rgn.runtime.RgnRuntime;

var image = RgnRuntime.loadBundled(Path.of("build", "rgn-native"));
var planner = GroundPlanner.load(image);
```

Placez ce code dans votre démarrage applicatif. Le répertoire est sous le contrôle de l'application, persistant et accessible en écriture. Redémarrez la JVM pour prendre en compte un JAR ou une image de remplacement. Arrêtez les JVM qui partagent la DLL avant de la remplacer sous Windows. Si vous gérez les bibliothèques hors JAR, fournissez le chemin de l'image JNI correspondante directement à une fabrique `load(Path)`. L'image doit correspondre à la version des classes. Une DLL ou un `.so` du paquet C indépendant ne fournit pas JNI.

## Ouvrir un premier plan avec le DSL

[L'exemple complet GroundPlan.java](exemples/GroundPlan.java) prépare deux triangles de sol, une déclaration de déplacement, un profil et un hôte. Il ouvre un plan avec la chaîne `agent → usingProfile → in → from → goal → open`. Avec le Gradle ci-dessus, copiez le fichier sous `src/main/java/GroundPlan.java` et lancez `gradle run`.

Depuis ce dépôt, vous pouvez aussi exécuter directement le fichier source avec le JAR publié dans Maven Local.

```sh
java --enable-native-access=ALL-UNNAMED -cp "$HOME/.m2/repository/dev/vriege/rgn/rgn-java-bindings/1.0.0/rgn-java-bindings-1.0.0.jar" docs/java/demarrage/exemples/GroundPlan.java
```

Sous PowerShell, remplacez `$HOME` par `$env:USERPROFILE` dans le classpath. Le résultat attendu est un plan Ground prêt, avec une phase entre les deux états. Le callback de cet exemple valide un couloir plat synthétique. Branchez la géométrie et la physique de votre application avant toute exécution réelle.

| Étape suivante | Guide |
| --- | --- |
| Ajouter des corps ou des actions propres au jeu | [Monde et mouvements](../monde/README.md) |
| Partager le monde et la configuration entre tentatives | [Contextes et profils](../navigation/README.md) |
| Faire avancer le corps à partir des états réels | [Exécution observée](../controle/README.md#exécution-observée) |
| Déboguer le chargement ou un refus | [Référence Java](../reference/README.md) |

## Publier votre build local

Depuis les mêmes sources, produisez sur chaque cible souhaitée `:rgn-java-bindings:packageBinding`. Réunissez les dossiers `build/gradle/products/rgn-java-bindings/package/<cible>`, puis passez la liste complète à l'assemblage.

```sh
./gradlew :rgn-java-bindings:testBundledBinding :rgn-java-bindings:publishToMavenLocal -Prgn.bindingPlatforms=windows-x64,linux-x64
```

Sélectionnez les cibles effectivement préparées. Pour PowerShell, utilisez `.\gradlew.bat` et entourez l'argument `-Prgn.bindingPlatforms=…` de guillemets. L'assemblage contrôle les marqueurs de réalisation, les binaires, les licences et la concordance des sources. La publication remplace le JAR sous les mêmes coordonnées de développement.
