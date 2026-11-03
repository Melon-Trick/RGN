# Studio — première reprise fonctionnelle (T04)

## Contexte et périmètre

L'utilisateur a approuvé l'organisation C++/Gradle et demandé de reprendre les
bases de l'ancien Studio. Le nouveau kernel ne fournit encore que son identité
de build. Cette tranche rétablit une application graphique réelle : fenêtre,
docking, inspection du kernel et des images mesurées, réglages CLI et capture
PPM explicite. Scènes, édition de géométrie, rendu 3D, trajectoires et scénarios
de navigation ne sont **pas encore portés**. Une fenêtre ne valide aucun solveur.

## Décisions réalisées

- Gradle compose Studio et kernel par un artifact natif avec producteur déclaré ;
  CMake consomme `RGN::Kernel`. Aucun second SDK ni ancien Engine. Alternatives :
  copie du SDK ou chemin deviné, rejetées car elles créent un autre état à
  maintenir. Fondements : S15/S16/S18, précision inter-projets S35.
- Le propriétaire synchrone de fenêtre emprunte une `IStudioView` et ses réglages
  jusqu'au retour. Il possède init/frame/event/cleanup sur le thread graphique.
  La vue retourne une commande typée ; elle ne possède aucune autorité de
  navigation. Pas de singleton ni bus global. Fondements : S18/S33/S34.
- Sokol et ImGui sont déplacés sans modification de leurs sources, avec leurs
  manifestes et licences : une seule copie active de chaque snapshot. Backend,
  capture et docking adaptés conservent la licence MIT historique. Les sources
  restantes sous `reference/studio` sont du matériau hors build. Aucun ancien
  runner reconnecté, aucun téléchargement de sources au build/runtime.
- Les défauts de fenêtre/police/layout/capture appartiennent à
  `modules/rgn-studio/config/settings.json`, générés en C++. La CLI les surcharge,
  puis valide un candidat complet avant ouverture. Aucun ancien schéma implicite.
  Les invariants de format RGBA/PPM ne sont pas des réglages de navigation.
- Pas d'ini ImGui, log GUI ou cache de navigation implicite. La capture exige
  une destination choisie et un nombre d'images fini. Son quota borne séparément
  le buffer CPU RGBA et le fichier ; driver, staging GPU et métadonnées
  d'allocateur sont exclus. Refus d'une destination existante, d'un quota trop
  petit ou d'une écriture impossible, avec code non nul. Aucun effacement ni
  création implicite de dossier parent. Fondements : S18/S33/S34 et contrainte
  de stockage utilisateur. Pas de promesse de transaction filesystem concurrente.

Les identifiants renvoient au [catalogue de sources](research/refoundation_sources.md).
Ces décisions portent sur le shell et sa composition, pas sur le choix d'un
algorithme ou la future API publique du kernel.

## Lancer et vérifier

Depuis la racine, sous Windows :

```powershell
.\modules\rgn-studio\run.ps1
.\modules\rgn-studio\run.ps1 -StudioArguments '--frames','5'
.\gradlew.bat :rgn-studio:check --console=plain
```

Le lanceur construit avant de lancer ; un échec ne réutilise pas silencieusement
un ancien exécutable. Les choix d'outils restent ceux du [build partagé](build.md).
Le binaire accepte `--help` sans créer de fenêtre ; les options disponibles y
figurent. `--capture <nouveau-fichier.ppm>` nécessite `--frames <nombre positif>`.

Sous Linux, `modules/rgn-studio/run.sh` utilise le même graphe, avec les headers
X11/Xi/Xcursor/OpenGL système. Le port Metal n'est pas annoncé. La compilation
Linux de cette tranche n'a **pas été vérifiée localement** : ces headers sont
absents de WSL. Le workflow prépare ces prérequis, sans résultat CI revendiqué.

Régression graphique volontaire (desktop/GPU nécessaires, nouveau dossier requis) :

```text
python modules/rgn-studio/tests/desktop_smoke.py --executable build/gradle/products/rgn-studio/native/Windows/rgn.studio.exe --output build/gradle/validation/studio-desktop-owned
```

Ce test est exclu des contrats CTest sans affichage. Il impose un timeout par
processus et produit seulement dans le dossier demandé. Archiver les images
utiles puis retirer les sorties temporaires.

## Validation retenue et défauts trouvés

[Preuves compressées](evidence/studio-shell.zip), Windows / MinGW GCC 13.1 / D3D11 :

1. Trois CTests passent : cinq catégories de parsing/réglages, aide sans GPU,
   identité des 19 fichiers des deux dépendances épinglées.
2. Sept processus passent dans cinq catégories : cycle borné, deux layouts
   (800×500 et 1200×700), absence d'IO implicite, quota de capture, refus honnêtes
   (arguments, destination existante et parent absent).
3. Les deux captures finales sont inspectées : panneaux dockés, texte lisible.
   Les temps affichés concernent ces images, pas un benchmark du moteur ou une
   mesure CPU/mémoire globale. Le lanceur ferme après exactement trois images.
4. Rebuild incrémental sans recompilation du kernel. Cinq contrôles structurels
   protègent les matériaux conservés et le steering utilisateur, sans campagne
   navigation ni revalidation du profilage inchangé.

L'essai initial a révélé un chargement Windows bloqué avant `main` : DLL du
compilateur introuvables (`0xc0000135`). CMake place désormais les trois runtimes
du compilateur exact à côté du binaire ; aucune copie de SDK. Les contrats CTest
ont un timeout configurable `RGN_STUDIO_TEST_TIMEOUT` (secondes).
Un second défaut venait de l'arrêt asynchrone : une nouvelle callback tentait
la capture une deuxième fois. L'état de fermeture interdit désormais dessin et
capture supplémentaires ; les essais vérifient le nombre exact d'images et
l'unique fichier produit. Le texte d'inspection revient à la ligne aux deux tailles.

Sur cette machine, Sokol signale l'absence de la couche debug D3D11 puis utilise
son chemin sans couche debug. Le rendu réel passe ; ce constat ne qualifie pas
tous les drivers. Les archives excluent DLL, objets et PPM bruts. Les références
Git, FlameGraph, les fixtures et Foxglove restent préservés.
