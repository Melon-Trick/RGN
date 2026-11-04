# Studio — reprise fonctionnelle

## Contexte et périmètre

L'utilisateur a approuvé l'organisation C++/Gradle et demandé de reprendre les
bases de l'ancien Studio. À T04, le nouveau kernel ne fournissait que son identité
de build. Cette tranche a rétabli une application graphique réelle : fenêtre,
docking, inspection du kernel et des images mesurées, réglages CLI et capture
PPM explicite. Scènes, édition de géométrie, rendu 3D, trajectoires et scénarios
de navigation n'étaient pas encore portés. T10 ajoute la
[preview Ground 3D](#ground-preview) ; son parcours appliqué reste à raccorder.
Une fenêtre ne valide aucun solveur.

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

<a id="ground-preview"></a>

## Première unité de T10 — preview Ground 3D

**Contexte.** T09 qualifie le parcours natif observé. Cette unité remplace le
panneau vide par sa première scène de développement en 3D : trois plateformes,
un obstacle, un corps au départ et les contours du Ground construit réellement.
Le corps vert reste immobile ; aucune arrivée physique n'est revendiquée ici.

**Composition.** `scene/PreviewScene` possède boîtes, triangles et mesh immuable.
Elle dépend du contrat `GroundBuilder` et d'une ressource empruntée ; `main`
sélectionne Recast et fournit la révision. Les allocations de géométrie sont
précontrôlées et leurs capacités retenues vérifiées ; le plafond couvre le payload
des vecteurs, pas les métadonnées d'allocateur/contrôle. Le builder garde ses quotas
temporaires/résidents et le travail est cumulé avec la génération de boîtes.
La scène n'est pas reconstruite par image. Paramètres et géométrie appartiennent
aux catalogues `config/settings.json` et `config/preview.json`, convertis par CMake
en C++ ; pas de lecture JSON, compilation ou téléchargement en runtime. Alternatives
écartées : lier les headers de tests, écrire un mesh pour la capture ou dupliquer
les défauts dans des constructeurs. S15/S16/S18 et S18/S33/S34.

**Caméra et rendu.** Adaptation du calcul orbital, de la cible offscreen et de
la topologie de boîte de l'ancien Studio ; licence MIT historique conservée dans
le module. Les entrées sont `reference/studio/src/presentation/camera.cpp`, son
header, `src/viewport/sokol/renderer.cpp`, `render_target.{h,cpp}` et
`src/rendering/primitives.cpp`, toutes hors build actif. Les anciens runners,
réservations et types de navigation ne sont pas reconnectés. S18/S33/S34.

La caméra est Y-up, avec cible/origine en double ; soustraction d'origine avant
conversion float. Matrices column-major OpenGL, utilisées par le helper Sokol GL
déjà épinglé, sans nouvelle bibliothèque. FOV, near/far, marge de cadrage et angles
sont configurés ; les pôles, non-finis, portée float et frustum insuffisant
refusent sans publication. Cadrage sphérique conservatif selon le plus petit
angle de vue horizontal/vertical, pas une garantie de navigation longue distance.
S59/S60/S41 ; précision S41/S42/S43. S60 décrit une autre API/convention de profondeur,
pas un remplacement du contrat exact du helper lu dans le snapshot local.

Le renderer privé substituable cache Sokol ; la fenêtre initialise puis libère
ses ressources avant arrêt graphics. Une cible RGBA8 + profondeur, sans MSAA ni
mipmaps, est réutilisée tant que sa taille reste constante. Son admission borne
les huit octets demandés par pixel et les dimensions, indépendamment des buffers
de sommets/commandes explicitement bornés. Les surcoûts driver/padding, GUI et
allocateur sont exclus. Un quota trop petit échoue explicitement, sans réduire
la résolution. Les triangles et arêtes sont soumis une fois, O(N+E) par image,
O(1) temporaire hors buffers retenus. Pas de revendication de gain mesuré.
Alternative écartée : tri CPU approximatif ou capacités millionnaires implicites.
S18/S33/S34.

**Validation Windows ciblée.** [Preuves](evidence/studio-ground-preview.zip) :
huit CTests, regroupant cinq catégories du lot et trois régressions directes du
shell (settings/aide/vendors), sans campagne kernel. Les cinq catégories couvrent
géométrie réelle et winding/volume, cadrage/projection à trois aspects, précision
locale à origine 1e12, admission/builder substitué, et limites mémoire/travail.
Le cas numérique prouve ces conversions ; il ne qualifie pas un monde distant.

Dix processus desktop réels passent dans cinq catégories : cycle borné, deux
layouts/caméras (800×500 et 1200×700), absence d'IO implicite, captures bornées et
refus honnêtes (arguments, fichiers existants, parent absent, cible/sommets/
commandes épuisés). Les deux PNG sont inspectés : corps, profondeur, contours et
inspection lisibles. Scène par défaut : 48 triangles, huit polygones Ground ;
340 292 crédits de construction, pic scratch 70 876 octets, topologie 1 424 octets.
Ces compteurs ne sont ni le RSS de Studio ni une mesure GPU globale.

Le premier build a refusé un include manquant dans l'adaptateur : `sokol_app.h`
avant `sokol_imgui.h`. Corrigé localement, headers tiers inchangés ; aucun ancien
binaire utilisé pendant l'échec. D3D11 fonctionne sur cet hôte avec le chemin
sans couche debug déjà documenté. Le build graphique Linux n'est pas requalifié
par ces essais Windows ; les prérequis WSL restent ceux décrits plus haut.

Les options `--yaw`, `--pitch`, `--field-of-view` sont en radians ;
`--target-bytes`, `--render-vertices`, `--render-commands` surchargent les quotas
de rendu. Les angles peuvent aussi être saisis dans Inspection, avec refus des
valeurs invalides ; « Cadrer » recalcule depuis les bornes réelles. Le goal reste
une donnée de la scène pour le raccord de parcours suivant.

T10 reste ouvert : commandes/appliquées observées dans Studio, édition de scène,
cycles de parcours et profil de cette composition ne sont pas encore livrés.
La FlameGraph du parcours natif T09 reste conservée ; pas de profil Studio fictif.
