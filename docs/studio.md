# Studio — reprise fonctionnelle

## Studio dans les outils de développement

Les sources, licences, fixtures et lanceurs résident dans `tools/studio`.
Le sous-projet `:rgn-studio` reste accessible explicitement à Gradle.
Les tâches racine construisent et vérifient le noyau. Les bancs du
noyau qui partagent les fixtures de simulation incluent leurs sources
sans construire le desktop. Les lanceurs Studio ciblent `rgn.studio`.
Gradle réutilise l'arbre local lorsque CMake désigne encore précisément
l'ancien dossier source. Il efface cette seule entrée de cache pendant
la reconfiguration pour conserver les réglages et fichiers réutilisables.
[Gradle, sous-projets](https://docs.gradle.org/current/userguide/multi_project_builds.html) ·
[CMake, sélection des tests](https://cmake.org/cmake/help/latest/module/CTest.html) ·
[CMake, option `-U`](https://cmake.org/cmake/help/latest/manual/cmake.1.html).

Sous Windows x64, le build Gradle relie le desktop depuis le cache migré.
Cinq contrats ciblés couvrent les réglages, les parcours, les corridors,
le trajet partiel Volume et les fichiers tiers. Les six catégories
desktop passent sur onze processus, avec des captures non vides.
Les trois contrats de réparation du noyau passent avec les fixtures
déplacées. Le graphe Gradle de `:check --dry-run` se limite à la
vérification des sources et au noyau.

## Contexte et périmètre

Convention D52 : les interfaces internes sont désormais `StudioView`,
`JourneyControl` et `ViewportRenderer`, sans préfixe I. Les anciennes preuves
restent attachées à leurs révisions ; leur contrat fonctionnel n'est pas changé
par ce renommage. [Audit et limites](developpement.md#nommage-c).

L'utilisateur a approuvé l'organisation C++/Gradle et demandé de reprendre les
bases de l'ancien Studio. À T04, le nouveau kernel ne fournissait que son identité
de build. Cette tranche a rétabli une application graphique réelle : fenêtre,
docking, inspection du kernel et des images mesurées, réglages CLI et capture
PPM explicite. Scènes, édition de géométrie, rendu 3D, trajectoires et scénarios
de navigation n'étaient pas encore portés. T10 ajoute la
[preview Ground 3D](#ground-preview) ; son parcours appliqué reste à raccorder.
Une fenêtre ne valide aucun solveur.

## Retrait de l'ancien éditeur

`tools/studio` est l'unique module Studio. Garder l'archive hors build
préservait les entrées de portage, mais laissait deux arborescences de sources
à distinguer. La révision `f91aedddd` conserve l'ancien code. Les 31 scènes
et fixtures réutilisables et les trois fichiers de provenance ont été déplacés
à l'identique. Les nouveaux tests Studio consomment les contrats du noyau.
Les scènes historiques gardent leur propre schéma.
[Historique Git](https://git-scm.com/docs/git-show) ·
[Composition CMake](https://cmake.org/cmake/help/latest/command/add_subdirectory.html) ·
[Notices et provenance SPDX](https://spdx.github.io/spdx-spec/v2.3.1/file-information/) ·
[Fixtures](../test/fixtures/README.md) · [Licences](../third_party.md).

## Décisions réalisées

- Gradle compose Studio et kernel par un artifact natif avec producteur déclaré ;
  CMake consomme `RGN::Kernel`. Aucun second SDK ni ancien Engine. Alternatives :
  copie du SDK ou chemin deviné, rejetées car elles créent un autre état à
  maintenir. Fondements : S15/S16/S18, précision inter-projets S35.
- Le propriétaire synchrone de fenêtre emprunte une `StudioView` et ses réglages
  jusqu'au retour. Il possède init/frame/event/cleanup sur le thread graphique.
  La vue retourne une commande typée ; elle ne possède aucune autorité de
  navigation. Pas de singleton ni bus global. Fondements : S18/S33/S34.
- Sokol et ImGui sont déplacés sans modification de leurs sources, avec leurs
  manifestes et licences : une seule copie active de chaque snapshot. Backend,
  capture et docking adaptés conservent la licence MIT historique.
- Les défauts de fenêtre/police/layout/capture appartiennent à
  `tools/studio/config/settings.json`, générés en C++. La CLI les surcharge,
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
.\tools\studio\run.ps1
.\tools\studio\run.ps1 -StudioArguments '--frames','5'
.\gradlew.bat :rgn-studio:check --console=plain
```

Le lanceur construit avant de lancer ; un échec ne réutilise pas silencieusement
un ancien exécutable. Les choix d'outils restent ceux du [build partagé](build.md).
Le binaire accepte `--help` sans créer de fenêtre ; les options disponibles y
figurent. `--capture <nouveau-fichier.ppm>` nécessite `--frames <nombre positif>`.

### Scénarios prêts à lancer

Depuis la racine du dépôt, ces scènes restent interactives. Les boutons
**Planifier**, **Executer** et **Pas** permettent de comparer le trajet,
les mouvements appliqués et leurs observations dans l'inspecteur.

```powershell
$studio = '.\tools\studio\run.ps1'
& $studio -StudioArguments '--domain','ground'
& $studio -StudioArguments '--domain','volume'
& $studio -StudioArguments '--domain','mixed'
& $studio -StudioArguments '--domain','ground','--coordination','on'
& $studio -StudioArguments '--domain','volume','--coordination','simultaneous'
& $studio -StudioArguments '--domain','volume','--neighbor','detour'
& $studio -StudioArguments '--domain','ground','--local-steering','retarget'
```

Les trois premiers parcours couvrent marche, saut et dash au sol, détour
en vol et trajet sol–vol–sol. Les scènes `--neighbor` se lancent en Volume
avec `passage`, `conflict`, `detour`, `transition-detour` ou `signal-loss`.
Les scènes `--local-steering` se lancent en Ground ou Volume avec
`retarget`, `signal-loss` ou `revoked`.

Les scénarios `--scenario` automatisent les commandes et attendent une limite
de `--frames`. Par exemple, ce rejeu montre le freinage d'un groupe Ground.

```powershell
& $studio -StudioArguments '--domain','ground','--scenario','regional-passage-joint-brake','--simulation-delta','0.125','--frames','288'
```

| Ce que tu veux observer | Scénarios et paramètres |
| --- | --- |
| Trajet, retour ou interruption | `forward`, `roundtrip`, `interrupt` |
| Édition pendant le trajet et nouvelle admission | `edit` avec `--domain volume --coordination on` |
| Reprise depuis une pose observée en vol | `resume` avec `--domain mixed` |
| Reprise après déviation | `recovery` avec `--recovery-impulse 0.25` |
| Reprise régionale et disponibilité du détail | `regional-recovery`, `regional-availability` avec `--domain volume --recovery-impulse 0.25` |
| Passage régional, reçu inconnu ou révocation | `regional-passage`, `regional-passage-unknown`, `regional-passage-revoked` en Ground ou Volume |
| Freinage et fermeture du passage | `regional-passage-brake`, `regional-passage-closure` en Ground ou Volume |
| Passage de groupe, freinage groupé et reprise | `regional-passage-joint`, `regional-passage-joint-brake`, `regional-passage-availability`, `regional-passage-streaming` en Ground ou Volume |

Sous Linux, `tools/studio/run.sh` utilise le même graphe, avec les headers
X11/Xi/Xcursor/OpenGL système. La [qualification Linux](#desktop-linux-t23b)
exerce ce backend sous Xvfb. Le port Metal reste hors du périmètre.

Régression graphique volontaire (desktop/GPU nécessaires, nouveau dossier requis) :

```text
python tools/studio/tests/desktop_smoke.py --executable build/gradle/products/rgn-studio/native/Windows/rgn.studio.exe --output build/gradle/validation/studio-desktop-owned
```

Ce test est exclu des contrats CTest sans affichage. Il impose un timeout par
processus et produit seulement dans le dossier demandé. Archiver les images
utiles puis retirer les sorties temporaires.

<a id="desktop-frame-profile"></a>

## Mesure des frames du desktop

Ajouter `--frame-profile N` à une exécution bornée par `--frames` pour
mesurer ses `N` dernières frames. Fixer un nombre total plus élevé réserve
des frames d'échauffement. Par exemple, le desktop suivant mesure 96
frames après 32 frames d'échauffement.

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','volume','--width','800','--height','500','--frames','128','--frame-profile','96'
```

Le relevé imprime la médiane et le p95 de quatre durées en millisecondes.

| Mesure | Périmètre |
| --- | --- |
| `cadence` | Intervalle brut entre frames, fourni par Sokol |
| `update` | Temps écoulé autour de l'avancement du modèle |
| `render` | Temps écoulé autour de la composition de la vue et de l'encodage du rendu côté CPU |
| `submit` | Temps écoulé autour de `sg_commit` |

La cadence dépend du backend et de la présentation. Les trois autres
mesures entourent des appels côté CPU avec une horloge monotone. Elles
excluent la capture finale. Un chrono autour du processus entier inclurait
l'ouverture de la fenêtre. Le temps d'exécution GPU nécessite une mesure
propre au backend. [C++, horloge monotone](https://eel.is/c++draft/time.clock.steady) ·
[Sokol, cadence brute](../tools/studio/vendor/sokol/sokol_app.h) ·
[Microsoft, requêtes de temps GPU D3D11](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/ne-d3d11-d3d11_query).

Chaque échantillon prend quatre doubles. Pour `N` échantillons le desktop
réserve le stockage une fois, écrit en O(1) par frame mesurée et trie les
quatre colonnes à la fin en O(N log N). Le résumé passe par stdout.

Référence Windows x64 Release, backend D3D11, fenêtre masquée, taille
demandée de 800 × 500. Un lancement d'échauffement et cinq relevés par
scène utilisent chacun 96 frames après 32 frames initiales. Le tableau
donne la médiane des cinq statistiques par colonne, pour la vue au repos.

| Scène | Cadence médiane / p95 (ms) | Mise à jour (ms) | Rendu CPU (ms) | Soumission (ms) |
| --- | ---: | ---: | ---: | ---: |
| Ground | 6,9419 / 7,1302 | 0,0006 / 0,0013 | 0,1296 / 0,1871 | 0,0004 / 0,0008 |
| Volume | 6,9391 / 7,2021 | 0,0009 / 0,0014 | 0,1432 / 0,2173 | 0,0005 / 0,0009 |
| Mixte | 6,9428 / 7,1963 | 0,0006 / 0,0013 | 0,1368 / 0,2176 | 0,0004 / 0,0008 |

Avec `--scenario forward --simulation-delta .05 --frames 600 --frame-profile 576`,
les trois trajets arrivent et libèrent le corps. Le p95 de la mise à jour
est de 0,0197 ms en Ground, 0,0616 ms en Volume et 0,0189 ms en mixte.
Le relevé couvre aussi les frames suivant l'arrivée. Les trois exécutions
ont respectivement consommé 273 282, 115 365 et 33 302 crédits de navigation.

Le contrat d'options et les six catégories desktop passent sous Windows
Release et Linux Debug avec Xvfb. Les onze processus par plateforme
vérifient le nombre d'échantillons, le mode par défaut, les captures
avec et sans relevé et les refus de limites. Les deux captures par
plateforme contiennent des pixels de couleurs distinctes. Sous Xvfb,
un relevé de 32 frames par domaine après 16 frames initiales donne des
médianes de rendu CPU de 2,18 à 2,21 ms. Ce résultat décrit le backend
et la compilation du banc Linux.

<a id="desktop-linux-t23b"></a>

## Qualification desktop Linux — T23b

Le binaire desktop X11/GL a été construit avec GCC 13.3 sous Ubuntu
24.04.3 x86-64 dans WSL2. Xvfb 21.1.12 fournit l'affichage isolé,
Mesa 25.2.8 le rendu logiciel. La validation réutilise l'arbre
CMake Linux. Le lanceur usuel reprend le package Gradle du
kernel, dont l'archive statique est identique à celle du
premier essai avec le SDK local.
[X.Org, Xvfb](https://xorg.freedesktop.org/releases/X11R6.8.2/doc/Xvfb.1.html) ·
[Mesa, rendu logiciel et cache](https://docs.mesa3d.org/envvars.html) ·
[Microsoft, WSLg](https://github.com/microsoft/wslg)

Depuis la racine Linux, avec X11, Xi, Xcursor, OpenGL, Xvfb
et `xauth` installés, utiliser un dossier de validation neuf.
Le lanceur usuel reste `tools/studio/run.sh`.

```bash
export LIBGL_ALWAYS_SOFTWARE=true MESA_SHADER_CACHE_DISABLE=true
xvfb-run -a -s '-screen 0 1280x960x24 -nolisten tcp' \
  bash tools/studio/run.sh --domain ground --frames 5
exe=build/gradle/products/rgn-studio/native/Linux/rgn.studio
out=build/gradle/validation/studio-linux-t23b-gradle
xvfb-run -a -s '-screen 0 1280x960x24 -nolisten tcp' \
  python3 tools/studio/tests/desktop_smoke.py --executable "$exe" --output "$out/smoke"
```

Sous le même affichage, lancer `journey_desktop.py` avec le même
`--executable`, un `--output` neuf par domaine et une fenêtre de
900 × 650. Sélectionner `forward`, `interruption`, `edited` en
Ground, `forward` en Volume, puis `resumed` en mixte.

Le lanceur termine ses quatre tâches Gradle et affiche exactement
cinq images. Xvfb utilise le repli DPI de Sokol à 96. L'aide et
les cinq catégories de fenêtre passent sur ce binaire, avec dix
processus. SHA-256 du binaire Gradle testé
`2191199aa398976194cb271c167256fefb5e5fe024568f9832b86a03991c6efe`.
Les deux mises en page capturées sont à 800 × 500 et
1200 × 700. Les contrôles incluent l'absence d'écriture implicite,
les limites de capture et de rendu et la préservation d'une
destination existante. Les cinq parcours graphiques donnent les
résultats suivants, avec l'autorité libérée et la vitesse nulle.

| Parcours | Résultat | Temps simulé (s) | Travail navigation / hôte |
|---|---|---:|---:|
| Ground direct | Arrivée | 6,50 | 273 275 / 1 259 |
| Ground interrompu | Arrêt sur support | 3,50 | 272 683 / 657 |
| Ground édité | Publication puis arrivée | 6,50 | 155 091 / 358 |
| Volume direct | Arrivée après détour | 32,75 | 115 361 / 5 931 |
| Mixte, reprise en vol | Arrivée après reprise | 8,143 | 2 702 / 11 920 |

Les sept captures du binaire Gradle ont été inspectées. Le panneau,
la géométrie, les corps et les guides attendus sont visibles. Les
sorties temporaires des deux séries ont été retirées. Les valeurs
de la table décrivent la simulation et ses crédits. La
qualification porte sur X11/GL avec Mesa logiciel dans WSL2.
Les interactions manuelles, le backend Wayland natif, les
pilotes GPU et leurs performances gardent un périmètre distinct.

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
le module. Les entrées historiques sont consultables à la révision `f91aedddd`,
sous `reference/studio` : `src/presentation/camera.cpp`, son header,
`src/viewport/sokol/renderer.cpp`, `render_target.{h,cpp}` et
`src/rendering/primitives.cpp`. S18/S33/S34.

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

Le raccord des commandes et observations est réalisé par l'unité suivante.

<a id="ground-journey"></a>

## Parcours Ground appliqué — deuxième unité de T10

**Composition.** `navigation/GroundJourney` compose les contrats publics du kernel
et l'[hôte de développement partagé](kernel.md#shared-development-host). Les trois
modèles étaient configurés puis enregistrés dans MovementRegistry au port T10.
Le [port T13](#movement-profiles) remplace ce chemin par le catalogue et le profil
résolu de SceneJourney. La source Ground,
A*, la préparation et `MovementExecution` restent ceux du kernel ; aucune copie
du solveur dans Studio. Départ et destination sont des ancrages exacts, sans
téléportation vers une cellule. Chaque jonction est revalidée depuis l'observation.
Les valeurs et quotas sont générés depuis `config/journey.json`, avec un catalogue
CMake propriétaire. Alternative : lier une fixture ou écrire les liens de ce décor.
S02/S03/S40 ; paramètres et ownership S18/S45/S03.

La vue possède seulement `JourneyControl` : lecture des faits et soumission d'un
intent dans une case bornée, refusée lorsqu'elle est occupée. La composition traite
l'intent avant l'image suivante ; la fenêtre appelle un callback standard sans
connaître la navigation. Les commandes de début/intervalle/interruption passent
par le même protocole et l'hôte à forces/contacts. Le renderer dessine le corps
observé ; les segments colorés sont la prédiction préparée avant application,
jamais des positions copiées dans le corps. S18/S33/S34 et S01/S03/S55.

**Cycle.** Planifier construit un essai, avec deux grants explicites nav/physique.
Exécuter avance sous le pas et la vitesse de lecture configurés. Pause gèle le
monde de développement avec vitesse/contrôle conservés ; Pas avance un intervalle.
Interrompre attend freinage ou atterrissage réel avant libération. Retour planifie
depuis la position actuelle vers le départ configuré, sans réinitialiser le corps.
Un nouveau plan est refusé si le contrôle est encore détenu. Les compteurs de
travail portent sur l'essai courant ; le temps physique continue entre aller/retour.
Aucun grant renouvelé dans `frame`/`advance`, aucun rejeu/replan implicite.

Le nombre maximal de pas par image borne le travail de la boucle ; le retard
non traité reste visible. Seul le temps réellement intégré est débité, y compris
les derniers intervalles courts. Les appels hôtes restent coopératifs, pas
préemptibles selon un timeout GPU. La recherche terminée libère son workspace,
y compris après `noPath` ; source et résultats diagnostiques restent bornés par
leurs quotas. Les sorties de chemin/prédiction ont des limites de payload retenu
distinctes ; métadonnées et chevauchement d'anciennes/nouvelles allocations lors
d'une croissance de vecteur sont exclus de ces plafonds retenus.
Sources : S18/S45/S03, contrôle observé S01/S03/S55, physique S51/S57/S58.

**Qualification ciblée.** [Preuves](evidence/studio-observed-journey.zip) :

1. Parcours : aller/retour, translation et ordre de plateformes inversé ; les
   trois mouvements sont choisis par la recherche. Planification et prédiction
   préservent l'observation exacte du corps. Arrivée et libération sont observées.
2. Commandes : case d'intent bornée, pas, pause avec contrôle conservé, nouveau
   plan refusé pendant le mouvement, interruption physique sans arrêt instantané.
3. Horloge : travail par image borné, retard conservé, pause et pas physique
   de 0,07 s avec images de 0,023 s, sans retard négatif ni perte des fins de mouvements.
4. Profils/admission : portée du dash insuffisante rend `noPath` dans le modèle
   fini, sans effets ; réglages invalides refusés. Un allocateur de contrôle
   vérifie que l'espace de recherche terminé est libéré et que seule la source
   partagée reste vivante, comme lorsque la recherche est désactivée.
5. Ressources : crédits nuls, plafond d'ancrages ou de prédiction insuffisant,
   puis épuisement de navigation après effets : l'arrêt physique aboutit encore,
   sans remboursement et avec cause `workLimit` conservée.

Treize CTests Windows passent : ces cinq catégories et huit régressions Studio.
Douze contrats Linux passent en mode développement sans GPU, avec cinq catégories
ASan/UBSan du modèle Studio. Dans cette cible instrumentée, la bibliothèque kernel
importée reste non instrumentée ; ses quinze catégories instrumentées séparément
sont dans l'unité native précédente. Aucun résultat graphique Linux n'est déduit
de ces passages sans fenêtre. L'option CMake `RGN_STUDIO_BUILD_DESKTOP=OFF` utilise
le même graphe/sources dans l'arbre canonique Linux ; Gradle force `ON` pour les
lanceurs produit afin qu'un ancien cache headless ne contourne pas un échec desktop.
S15/S16/S18 ; pas de SDK ni de programme de benchmark dupliqué.

**Fenêtre réelle.** Quatre scénarios D3D11 du même binaire final, avec images
inspectées : arrivée à `(16,0,0)` après environ 6,5 s ; retour à `(1,0,0)` à 13 s ;
état aérien à 2,8 s, contrôle tenu ; interruption terminée après atterrissage à
3,5 s, position `(5.875,0,1.75)`, vitesse nulle et contrôle libre. Ce sont des temps
physiques simulés, pas des durées CPU. Dix processus de régression desktop passent
aussi, couvrant cycle, deux layouts, IO explicite, plafonds et refus. L'inspecteur
compact retourne les positions à la ligne et défile pour les autres compteurs.
Le premier ciblage de capture prenait une jonction avant le saut ; le script a
été corrigé sans changer solveur, physique ou budgets. Un helper de test nommé
`clock` a aussi été renommé pour éviter l'ambiguïté avec la fonction C.

Les scripts de scénario sont optés et finis, avec delta de test fourni explicitement
si voulu ; ils utilisent les mêmes intents et observations que l'application.
Ils ne modifient pas la position, ne renouvellent pas un grant en cas d'échec,
et ne déclarent pas une arrivée depuis le nombre d'images. Exemple depuis Windows :

```powershell
.\tools\studio\run.ps1 -StudioArguments '--scenario','forward','--simulation-delta','0.05','--frames','240'
```

Les modes sont `forward`, `roundtrip`, `interrupt` ; `--frames` reste obligatoire
en scénario. Sans scénario, les boutons commandent l'hôte et l'horloge réelle
alimente le pas de simulation. Capture et quotas suivent toujours les règles du
shell. Aucun fichier de navigation, rebuild ou rapport implicite en runtime.

**Mesures.** La FlameGraph et trois runs non instrumentés couvrent la même
composition CPU Studio : construction, génération, recherche, prédiction et
application physique de quatre trajets translatés/aller-retour/réordonnés. Le GPU,
la fenêtre et leurs allocations sont exclus. Les valeurs exactes, commande perf,
SHA des entrées/binaires, piles repliées et SVG/PNG sont archivés ; ce profil
Debug ne constitue ni un gain avant/après ni une performance Release.
Sur cet hôte Linux/GCC 13.3, la médiane est **0,709 s pour les quatre trajets**.
Le profil `cpu-clock:u` à 199 Hz, DWARF 4 KiB, contient 137 samples et un poids
de périodes de 688 442 125 ns ; des bas de piles restent inconnus. La validation
des propositions domine ces échantillons ; cela ne prouve pas que toutes les
boucles coûteuses sont identifiées ou que la fenêtre respecte un budget GPU.

GDB 15.1, lecture des compteurs au premier intervalle : source de 108 états et
trois options, 9 344 octets résidents et pic de construction 13 952 ; pic de
recherche enregistré 15 672 octets, puis requête détruite ; chemin 224 octets et
prédiction 5 376 octets de payload retenu. Les contrôles source/recherche font
respectivement 208/384 octets, hors ces blocs. Ces mesures ne sont pas le RSS,
ne comptent pas tous les modèles/allocateurs et n'incluent pas les ressources GPU.
Le débogueur n'est pas utilisé pour les mesures de temps.

T10 reste ouvert pour les éditions de scène admises atomiquement, les changements
de révision pendant un parcours et leurs reprises explicites. Cette tranche
qualifie l'hôte coplanaire/boîtes et les trois modèles natifs ; elle ne certifie
pas une physique Minecraft, toutes les géométries, la naturalité, steering/smoothing,
multi-agent, Volume/vol ou longue distance. Ces exigences ne sont pas supprimées.

<a id="scene-edits"></a>

## Édition admise — propriétaire de scène de T10

**Contexte et choix.** Modifier un décor ne permet pas de détruire un corps
engagé ni de le recréer au départ. `GroundJourney` possède désormais la publication
de la scène à adresse stable, avec le builder injecté, un brouillon en attente
ou un candidat au maximum. La façade reçoit une demande ; seule la composition
construit Ground, monde de validation et modèles configurés. Un refus de cette
préparation préserve le parcours en cours. Les mécanismes restent privés au
Studio de développement, sans nouvelle API du SDK ou implémentation de recherche.
Alternative rejetée : reconstruire l'actionneur pour chaque édition.
Ownership/garantie d'exception S18, validité S03, annulation avec résultat S55
([sources](research/refoundation_sources.md)), trois travaux indépendants.

Un candidat préparé pendant un mouvement demande l'arrêt dans **l'ancien monde**,
avec les anciens paramètres et crédits physiques. Il attend l'observation du
contrôle libre et d'une vitesse nulle ; un grant insuffisant garde l'autorité
tenue et interdit la publication. Le futur grant demandé ne finance pas cet arrêt.
L'admission vérifie le support et l'enveloppe entière du corps réellement arrêté
contre les nouveaux obstacles. Elle refuse une forme de corps différente, des
plans de plateforme non coplanaires, un changement du plan de contact ou un état
qui demanderait un snap. Elle n'invente pas une transition entre deux mondes.

Après admission, les anciens emprunteurs sont retirés avant déplacement sans
exception de scène/monde/modèles. L'actionneur reste le même : position, vitesse,
identité du corps et horloge préservées ; révision du monde et version observée
augmentées. Les supports étant des indices locaux à la révision, leur identité
est recalculée au même point. Chemin/prédiction sont invalidés et une nouvelle
planification doit être explicitement demandée. Les identités ne bouclent pas à
l'épuisement. La cohérence de publication repose sur un seul thread propriétaire,
pas sur un protocole atomique entre threads ou un rollback des effets physiques.

**Ressources.** Le brouillon est contrôlé avant copie, puis les capacités retenues
de géométrie et les quotas Ground s'appliquent normalement. Le pic comprend
l'ancien monde et un candidat, chacun borné, plus le brouillon ; il n'est pas le
quota d'une seule scène. Admission et contact sont linéaires dans les boîtes et
plateformes, sans allocation ni recherche ; construction Ground et destruction
ont des coûts distincts, commentés au code. Les modèles, contrôles d'allocateur,
GPU et brouillons de l'interface ne sont pas un RSS borné par la mémoire Ground.
Éditer ne renouvelle aucun budget de navigation/physique et n'écrit aucun fichier.

**Qualification du modèle.** [Preuves ciblées](evidence/studio-edit-model.zip) :

1. Admission : géométrie vide, collision ajoutée sur le corps, plateformes à
   niveaux différents, forme et paramètres invalides ; observation/scène et
   parcours préparé conservés, puis ancienne route réellement exécutée.
2. Publication : une seule case, révision/observation cohérentes, supports
   réordonnés, pas de replan automatique ; arrivée à une destination éditée et
   refus de suppression de la surface sous le corps arrivé.
3. Cycle : édition invalide pendant le saut sans interruption ; candidat valide
   après arrêt/atterrissage sur l'ancien monde ; admission ou collision refusée
   à la position finale, puis nouveau trajet depuis cette position physique.
4. Profil et géométrie : dash trop court produit un `noPath` fini sans effets ;
   édition conjointe de portée et plateforme rétablit une arrivée observée.
5. Ressources : quotas du brouillon, travail/scratch/résidence, allocation refusée,
   révisions épuisées, absence d'accumulation PMR après éditions répétées ; crédits
   d'arrêt épuisés après effets gardent le contrôle et l'ancien monde publiés.

Dix catégories parcours/édition passent sur Windows et Linux sans GPU ; les
cinq catégories d'édition passent sous ASan/UBSan du modèle Studio, kernel importé
non instrumenté. Après ajout des deux dernières variations de faute, seules les
catégories cycle/ressources changées sont reconstruites et rejouées sur les deux
OS et sous sanitizers. Aucun changement d'algorithme ni gain de performance annoncé.
Le profil CPU de la composition précédente reste conservé ; les captures réelles
de l'éditeur et du parcours édité constituent l'unité graphique suivante.

Ce modèle ne termine pas T10 à lui seul : l'éditeur visible et sa qualification
desktop restent à livrer. Les limites de physique et du produit exposées ci-dessus
restent applicables, notamment Volume/vol et Minecraft non qualifiés.

### Inspecteur et clôture de T10

**Éditeur livré.** L'inspecteur possède un brouillon local : départ/destination,
bounds des plateformes/obstacles et portées des trois modèles. « Appliquer édition »
soumet la demande au propriétaire ; « Recharger brouillon » reprend les valeurs
publiées. Le renderer ne construit ni n'applique le mouvement. Bornes non finies
ou inversées refusées visiblement, valeurs publiées conservées ; les autres
admissions suivent le protocole décrit ci-dessus. Les champs restent désactivés
pendant une demande et dans les scénarios optés. Révision, attente et refus sont
inspectables. Les libellés sont au-dessus des champs pour rester lisibles en
colonne étroite ; les panneaux défilent. S18/S33/S34 ; validité S03/S55/S18.
Ce brouillon de développement ne définit pas la fusion générale commun/profil/
requête du produit : cet arbitrage reste au backlog.

**Qualification graphique ciblée.** [Preuves](evidence/studio-edited-desktop.zip) :
aller, retour, état aérien et interruption continuent de fonctionner ; le scénario
`edit` demande une modification pendant le saut, retire l'obstacle, réordonne les
supports et prend pour destination le centre du dernier support. Après admission,
il demande explicitement un nouveau plan. La recherche et l'actionnement ne
contiennent aucune branche dédiée à ce scénario ni position rejouée.

- Pendant l'arrêt : ancien obstacle et monde en révision 1, temps 2,8 s,
  position `(4.65604938271605, 2.8, 1.75)`, contrôle tenu ; aucune replanification.
- Après publication et nouvelle demande : révision 2, arrivée physique à
  `(15, 0, 0)` à 6,5 s, vitesse nulle et contrôle libre. Le temps n'a pas été remis
  à zéro ; les compteurs nav/physique portent sur le dernier essai explicite.
- Captures 1200×850 et 800×500 inspectées ; labels/boutons initialement tronqués
  corrigés, puis temps/retard mis à la ligne dans la vue compacte. Les commandes
  du brouillon sont dans le panneau défilant. Les SHA distinguent la campagne
  large et la dernière correction de deux appels de texte, vérifiée seulement
  sur les deux variantes compactes affectées, sans répéter les parcours inchangés.

Windows/D3D11 seulement pour ces fenêtres. Réglages/aide ciblés Windows et réglages
Linux passent après ajout du scénario. Le contrôle de bureau n'a pas obtenu
l'ouverture de l'application (`Computer Use app approval timed out`) : aucun
clic manuel de bouton n'est déclaré validé. Les scénarios exécutent réellement
le même contrat de demande que les boutons, et les captures viennent du renderer
du Studio. Le modèle CPU, ses refus et ses cinq catégories ASan/UBSan sont
qualifiés séparément dans l'unité précédente. Les deux appels de texte changés
ensuite n'affectent pas le modèle. Le profil et les mesures CPU/mémoire du même
parcours conservés plus haut restent les preuves de T10 ; aucune accélération
ni performance de l'éditeur n'est revendiquée.

Rejeu ciblé, sortie neuve explicitement choisie :

```powershell
python tools/studio/tests/journey_desktop.py --executable build/gradle/products/rgn-studio/native/Windows/rgn.studio.exe --output build/gradle/validation/mon-essai --case edited --case editing --width 800 --height 500
```

`--case` est répétable ; sans filtre, six variantes sont jouées. Le scénario
`edit` exige aussi `--frames` ; sans scénario le Studio reste interactif.
Pas de rapport, rebuild de fichier ou capture implicite. Les archives excluent
PPM bruts, binaires et SDK ; les captures brutes possédées du lot sont supprimées
après conservation des PNG/logs.

**T10 terminé dans son périmètre Ground.** Ses cinq catégories sont couvertes :
scène/rendu, parcours observés et variante éditée, cycle/interruption physique,
admission/révisions/configuration de démonstration, ressources/régressions/profil.
Les preuves natives des écarts physiques utilisent le même hôte partagé ; les
scénarios graphiques n'injectent pas de déviation artificielle. Le modèle reste
coplanaire/boîtes/marche-saut-dash ; Volume/vol, physique Minecraft, naturalité,
steering/smoothing, multi-agent, longue distance et bindings restent ouverts.

<a id="free-control-native"></a>
## T12 — Interruption aérienne et maintien natifs

**Contexte et frontière.** U03/U04/U17–U22 demandent des descriptions hôtes et
une composition commune. Le parcours natif Volume utilise déjà provider sparse,
recherche réelle, préparation et autorité communes ; cette unité qualifie son
interruption sans support et sa stabilité. Le code physique appartient au
consommateur Studio de développement, pas au kernel. Aucun modèle nommé de vol,
nouveau contrôleur, ABI ou réglage de production n'est ajouté au kernel.

**Capacités explicites.** Le même ForceHost déclare un actionnement sur support
ou dans l'espace libre. Masse, force maximale, freinage et tolérance de l'événement
vitesse nulle sont fournis par l'appelant ; le catalogue de configuration Studio
déclare aussi le mode et cette tolérance. La configuration Ground conserve le mode
support. Un mode inconnu ou une force incapable d'équilibrer la gravité est refusé.
Le nouveau contrat local ForceWorld valide le mouvement réellement intégré,
indépendamment d'un candidat demandé ou devenu périmé. BoxBodyWorld et GroundWorld
réutilisent leur vérificateur de géométrie, sans deuxième algorithme de collision.
Alternatives écartées : FlightHost dupliqué, candidat artificiel de maintien ou
capacité déduite du nom d'un mouvement. Sources indépendantes S18/S03/S57 du
[catalogue](research/refoundation_sources.md).

**Forces et arrêt fini.** Depuis la vitesse réelle de direction d, choisir une
décélération positive b au plus égale au réglage public et satisfaisant
`|m*(-b*d-g)| <= F`. Si nécessaire, résoudre la borne quadratique normalisée,
avec racine rationalisée près de la limite de maintien ; vérifier ensuite la
force calculée sans augmenter sa limite. Intégrer les forces depuis l'état réel.
La courbe entière de freinage puis chaque pas publié passent la validation du
corps, des obstacles, de la couverture et des révisions. À l'événement fini,
seul le résidu numérique de vitesse déjà borné par la tolérance publique devient
zéro ; la position reste l'intégrale physique, jamais la destination recopiée.
Le contrôle de maintien sélectionne immédiatement `-m*g` à la libération.

Un unique profil de freinage est retenu tant que les versions du monde et du corps
restent identiques ; chaque pas reste contrôlé. Une perturbation ou édition
recalcule depuis l'état observé, sans relancer la recherche ni renouveler le grant.
O(1) calcul et mémoire retenue pour les vecteurs/époques/profil de contrôle, hors
callbacks, allocations et validation géométrique dépendant du monde. Les limites
et coûts exclus sont commentés au site de l'implémentation. Alternatives : vitesse
annulée instantanément, gravité supprimée ou dépassement de force. S57/S58/S71
fondent la dynamique et l'actionnement ; ils ne prouvent pas notre implémentation.

**Autorité et maintien.** Même commande d'interruption et reçu inconnu jusqu'à
l'arrêt réellement observé ; un refus physique garde l'autorité. Les ticks de
maintien sont des appels explicites de simulation hôte, avec le même budget
physique cumulatif. Le temps avance et le corps complet est revalidé à chaque
appel, même immobile. Aucun candidat ni modèle terminé n'est requis pour cela.
Une force infaisable, collision, couverture partielle, révision modifiée pendant
un callback ou ressource épuisée produit un refus explicite avant publication
du pas. Ce refus n'est ni une collision résolue ni un arrêt physique garanti.
Sources S55/S03/S18 ; les effets physiques ne sont pas transactionnels.

**Qualification ciblée.** [Preuves conservées](evidence/free-control.zip).
Cinq nouvelles catégories natives `rgn.studio-force-*` :

1. Arrêt : plusieurs directions 3D, déplacement/durée analytiques indépendants,
   validation entière et par pas, maintien sélectionné dès libération.
2. Maintien : gravités verticales/obliques/nulles, quarante ticks réels après arrêt,
   modèle détruit, et maintien après arrivée ; temps croissant, pose stable.
3. Capacités : force marginale en freinage vertical/transverse, maintien impossible,
   paramètres invalides et mode support refusant une destination sans support.
4. Validité : obstacle dans le freinage, couverture partielle, modification pendant
   validation, impulsion et changement de gravité, obstacle ajouté au corps au repos.
5. Ressources/protocole : budget physique épuisé, allocation refusée, callback
   ignorant son épuisement, budget navigation épuisé sans renouvellement et doublons.

Le parcours natif Volume autour d'un obstacle est aussi joué jusqu'à arrivée,
puis interrompu à 0,25 / 4,25 / 10,25 s. L'essai intermédiaire change la révision
du monde : l'autorité constate l'invalidation et demande l'arrêt physique.
Chaque interruption termine immobile loin du but demandé, suivie de huit ticks
de maintien sous le même grant physique. La variante normale inclut désormais
ces huit ticks : 109 459 crédits navigation, 802 physique, 184 pas. Ground reste
à 39 850 / 373 / 36 ; les coûts de construction inclus diffèrent entre domaines,
ce ne sont pas des performances comparables entre Ground et Volume.

Passages initiaux : 26 CTests kernel directs et 15 Studio par OS Windows/Linux ;
25 catégories kernel et 15 catégories du modèle Studio sous ASan/UBSan Linux.
Le kernel importé par Studio est non instrumenté, testé séparément. Les corrections
ultérieures ne rejouent que forces et parcours natifs touchés, sous les mêmes OS
et sanitizers. L'échec initial de capacités venait du but de fixture demandant
une accélération au-delà de sa force : but corrigé vers la translation uniforme
réellement visée, aucune limite de force ou validation relâchée. La fenêtre Windows
est recompilée ; aucun essai graphique de vol n'est revendiqué ici.

**Profil de référence.** Linux GCC 13.3 Debug, 16 384 simulations indépendantes
arrêt + 40 ticks de maintien, sans obstacle dans ce workload CPU : trois mesures
natives 1,860404 / 1,869330 / 1,860188 s, médiane 1,860404 s hors lancement WSL.
Compteurs identiques : 2 621 440 crédits physiques, 786 432 pas. Le FlameGraph
inspecté attribue 58,63 % de poids inclusif à ForceMotion::bounds, 60,27 % à
idleTick ; les parts imbriquées ne s'additionnent pas. 365 samples, poids
1 834 170 625 ns, brut 1 602 388 octets. Perf 6.8.12 à 199 Hz, DWARF 4096,
brut plafonné à 8 Mio et fichiers à 16 Mio, FlameGraph épinglé et empreintes des
sources/binaires conservés. Bruts temporaires supprimés après conversion ; archive
compacte sans SDK, binaire ni capture brute. Pas de gain global déduit de ce profil.

Sur la fixture de ressources sans obstacle : 1 744 octets pour ForceHost,
scratch mesuré nul, 13 pas dont huit de maintien coûtant 24 crédits. La validation
d'obstacles utilise son stockage temporaire borné ; le zéro de cette fixture ne
promet pas zéro allocation pour toute scène.

**Limites et suite.** Masse constante, gravité uniforme, force isotrope, corps boîte
sans rotation : ni cône de poussée, ni limite de jerk, ni réponse universelle aux
collisions. Un freinage infaisable reste refusé. Cette tranche ne qualifie pas
Minecraft, la naturalité, le multi-agent, les stratégies restantes ou toutes les
dimensions. T12 continue par la scène Volume éditable et visible de Studio,
avec le builder et l'hôte partagés ; pas de nouveau moteur par démonstration.

### Optimisation de la trajectoire stationnaire exacte

Le profil précédent mène à une identité simple : si vitesse, accélération et
jerk sont exactement nuls, le polynôme est constant. ForceMotion renvoie alors
directement son état et sa borne ponctuelle, après vérification des temps finis
et de l'intervalle valide. Aucun seuil de vitesse ni approximation : une vitesse
de `1e-12` conserve la voie générale. Les requêtes ajoutent toujours l'étendue du
corps et contrôlent monde, couverture, révisions et budget à chaque tick.
O(1) temps et mémoire, sans allocation ; coût des requêtes géométriques/callbacks
exclu, comme commenté dans le code. Alternatives écartées : geler le corps sans
tick ou conserver un cache géométrique périmable. S18/S52/S57 sont les trois
références indépendantes pour interfaces, bornes numériques et dynamique ;
l'égalité du polynôme constant reste une identité mathématique.

[Comparaison conservée](evidence/free-control-stationary.zip), baseline dans
l'[archive précédente](evidence/free-control.zip). Même compilateur/configuration,
kernel importé, 16 384 simulations et compteurs exacts : 2 621 440 crédits,
786 432 pas. Trois mesures natives après : 1,055180 / 1,039870 / 1,062188 s,
médiane 1,055180 s contre 1,860404 s avant, soit **43,28 % de temps en moins**
sur ce workload Debug sans obstacles uniquement. Cela ne mesure pas le gain
du produit, du renderer ou d'une scène chargée.

FlameGraph après inspecté : 217 samples, poids 1 090 452 125 ns ; bounds 29,95 %
et idleTick 31,80 % inclusifs. Les parts ne s'additionnent pas et l'absence de
sample n'est pas un coût nul. Brut 959 452 octets sous les mêmes limites et supprimé
après conversion ; pilotes, empreintes, piles pliées, SVG/PNG et logs conservés.
Les sources avant sont archivées, les sources après correspondent aux empreintes
du profil. Régression ciblée : cinq forces et parcours natif navigation sur
Windows/Linux, puis les mêmes catégories sous ASan/UBSan Linux. Les tests ajoutent
borne exacte à grande coordonnée, temps invalides et petite vitesse non nulle ;
les tests de collisions/éditions/budgets restent passants. Aucun autre composant
inchangé n'est relancé pour cette seule optimisation.

<a id="shared-composition"></a>
## T12 — Studio consomme la composition commune

**Contexte.** Avant d'ajouter la scène Volume, retirer le pipeline Ground parallèle
restant dans Studio. U18–U22 demandent les mêmes services derrière les builders.
GroundJourney appelle désormais NavigationBuilder avec la configuration résolue,
les modèles hôtes et les quotas publics. Source, adaptateur, recherche, chemin et
préparation de la séquence sont possédés par ce service kernel existant.

L'affichage échantillonne les candidats préparés de cette séquence, puis la
transfère une seule fois à MovementExecution. Ce diagnostic ne fournit pas les
positions physiques. Studio ne contient plus sa copie de source/recherche/chemin,
sa préparation par action ou son exécuteur recréé à chaque action. Une même autorité
reste tenue aux jonctions intermédiaires ; interruption, édition et nouvelle
demande conservent leurs protocoles et budgets. Après achèvement ou interruption
observée, la composition retire aussi les candidats devenus inutiles. Sources,
contrôles de durée de vie et allocations du planner sont retirés par leur propriétaire.

La stratégie, la longueur admise de sa clé et les quotas phases/scratch/résidence
de séquence sont explicites dans JourneySettings et son catalogue de configuration
de développement. Le format compilé exige une clé token sûre ; l'API C++ consomme
une chaîne et le registre existant. Une stratégie absente est refusée, sans repli.
La résolution ne prétend pas fournir les autres familles encore au backlog.
Alternatives écartées : recopier ce pipeline dans un VolumeJourney, conserver
une autorité par action ou garder le chemin après préparation sans consommateur.
S18/S03/S55, trois sources indépendantes relues (ownership, validation hôte,
progression/annulation). Aucun nouveau contrat ou algorithme kernel dans ce lot.

**Qualification.** [Preuves](evidence/studio-common-composition.zip).
Dix CTests Studio directs passent sur Windows/Linux, puis leurs dix catégories
ASan/UBSan Linux : parcours/contrôles/horloge/profils/ressources et les cinq
catégories d'édition existantes. Kernel importé non instrumenté dans ce modèle ;
ses algorithmes sont inchangés et leur campagne n'est pas relancée.

- Quatre parcours aller/retour, origine translatée et plateformes réordonnées :
  les trois déclarations hôtes sont réellement choisies et le grant reste identique
  sur toutes les phases, sans fenêtre de libération intermédiaire.
- Annulation avant application, résultat vide pour endpoints exactement égaux,
  pause/horloge fractionnaire et arrêt physique conservent l'observation réelle.
- Stratégie inconnue et clé trop longue refusées ; recherche terminale et source
  libèrent leur mémoire. Quotas chemin/phases/scratch/résidence nuls refusent le
  résultat entier avant effets, sans allocations PMR retenues ni hausse de budget.
- Éditions invalides, arrêt avant publication, replanification explicite, monde/
  profil cohérents et budget physique épuisé conservent leurs garanties directes.

La première compilation directe Windows, hors Gradle, échoue sans diagnostic
du compilateur : répertoire runtime MinGW absent du PATH. Le même arbre compile
et passe après fourniture de ce répertoire ; aucun nouveau SDK ou arbre de repli.
Les logs initiaux et confirmés sont conservés. Le renderer consommateur compile.
Trois scénarios D3D11 réels, captures 800×500 inspectées : arrivée `(16,0,0)` à
6,5 s, interruption `(5.875, 0, 1.75)` à 3,5 s, puis édition/révision 2 et nouvelle
arrivée `(15,0,0)` à 6,5 s. Les scénarios soumettent le même contrat que l'interface ;
ils ne simulent pas de clic manuel. PNG/logs/empreintes conservés, bruts PPM retirés.

**Profil du raccord.** Quatre parcours CPU sans GPU, Linux GCC 13.3 Debug :
trois durées natives 0,741816 / 0,732912 / 0,721474 s, médiane 0,732912 s hors WSL.
Par variante d'ordre : aller 255 795 crédits navigation / 981 hôte ; retour
249 436 / 892 ; 96 segments d'affichage par parcours. Les deux ordres produisent
les mêmes compteurs, l'aller prend 6,5 s physiques et le retour atteint 13 s.
Pas de comparaison de vitesse avec un autre workload ou l'ancien pipeline.
143 samples, poids 718 592 875 ns ; prepareMovement 95,80 % et boundCubic 68,53 %
inclusifs, donc non additionnables. L'absence de sample d'une petite fonction
ne prouve pas un coût nul. Perf 6.8.12, 199 Hz/DWARF4096, FlameGraph épinglé ;
brut 638 016 octets sous plafond 8 Mio, fichiers plafonnés à 16 Mio, temporaire
supprimé après conversion. Le texte de périmètre hérité du pilote a été corrigé
après capture, avec annotation dans le JSON ; argv, empreintes et mesures inchangés.

La tranche retire la duplication Ground ; T12 continue avec provider/scène Volume,
inspecteur et renderer génériques et mêmes services. Elle ne clôt pas la scène
Volume visible, les autres stratégies, les dimensions ou le produit multi-agent.

<a id="volume-studio"></a>
## T12 terminée — Volume dans le Studio commun

**Résultat et architecture.** U17–U22 sont matérialisées pour les deux parcours
initiaux : Ground et espace libre 3D partagent scène, contrôles, configuration
résolue, NavigationBuilder, préparation de séquence et autorité. PreviewScene reçoit
les contrats GroundBuilder/VolumeBuilder par SceneBuilders ; la composition de
l'application choisit RecastGroundBuilder/SparseVolumeBuilder. Un provider substitué
qui refuse sa construction ne déclenche aucun repli. SceneJourney remplace
GroundJourney et SceneWorld remplace GroundWorld, sans alias conservé. Le registre
sert à construire le profil choisi ; son ancienne copie retenue sans consommateur
est supprimée, les références possédées aux modèles restent suffisantes.

Les données de `config/volume.json` décrivent le solide, les bornes connues,
le corps, le mouvement hôte, ses variantes/durée, la résolution et les quotas.
Elles utilisent les mêmes primitives déclaratives que Ground et les réglages
communs de `journey.json`. Aucun comportement de vol nommé n'est ajouté au kernel.
La géométrie Volume classe les boîtes fermées en coordonnées locales : O(B) pour
B obstacles, O(1) stockage temporaire, hors callbacks et stockage de l'appelant.
Les triangles du renderer ne servent pas d'oracle implicite de solides.
Alternatives écartées : deux pipelines, Ground fictif pour le vol ou validation
des centres seulement. S18/S03/S36 sont trois fondements indépendants ; les tests
RGN, pas ces références, qualifient ce raccord. L'édition/rendu reprennent S33/S34
et l'ownership S18, sans bus d'événements ni autorité dans la vue.

**Repères et physique.** Le contrat existant des états Volume est LOCAL. Recherche
et hôte physique de ce parcours emploient ce même repère ; la vue traduit les
observations et prédictions vers le monde du renderer, une seule fois. Ground
conserve son contrat d'état monde. Une origine Volume n'est pas modifiée par une
édition : ce rebasage hôte n'est pas implémenté. Changer de domaine exige une autre
scène au lancement. Les variantes de vitesse sont explicites ; l'état hôte opaque
du simulateur reste zéro, sans prétendre interpréter un état arbitraire.

Le contrôle libre ne crée aucun support. La validation ajoute l'étendue complète
du corps et les arrondis extérieurs à la trajectoire avant de vérifier le domaine
connu et les obstacles ; elle refuse une couverture non prouvée au lieu de clipper
le corps au monde. Le même contrôle s'applique à l'arrêt et au maintien. La force
doit pouvoir équilibrer la gravité avant admission du profil. Après arrivée/arrêt,
la simulation explicitement lancée continue ses ticks de maintien sous le grant
physique initial ; Pause gèle ce monde de développement et Pas avance un tick.
Une édition attend l'arrêt observé dans l'ancien monde, admet le corps réel dans
le candidat, puis déplace sans allocation les données publiées. Elle ne renouvelle
pas le budget physique de l'arrêt et ne relance pas la navigation implicitement.
S57/S58/S71 fondent le modèle physique limité déjà décrit, pas une physique de jeu.

**Qualification native ciblée.** [Preuves](evidence/studio-volume.zip).
Cinq nouvelles catégories :

1. Scène/provider : solide fermé, provider réel sous révision, repère local à
   grande origine, refus d'un provider substitué et corps sortant du domaine
   malgré un centre intérieur.
2. Parcours : aller/retour, origine nulle/10³/10⁹ et gravité oblique
   `(2.25,-9.81,3.125)`, détour physique autour du solide, une seule autorité,
   corps observé hors obstacles et maintien après arrivée.
3. Interruption : départs à 0,25 / 4,25 / 10,25 s, freinage fini sans support,
   arrêt hors destination, maintien, pause et reprise de l'horloge réelle.
4. Éditions : arrêt dans l'ancien monde, publication cohérente, nouvelle demande
   explicite, refus des collisions, du domaine trop petit, du changement d'origine
   ou de domaine sans reset du corps.
5. Ressources : quotas source/chemin/préparation/affichage, allocation refusée,
   budgets physique/navigation épuisés, futur budget d'édition incapable de renouveler
   l'ancien grant ; maintien épuisé refusé sans avancer l'horloge ou fabriquer un arrêt.

21 CTests Studio passent sur Windows et Linux (ces cinq + parcours/éditions,
preview et réglages). Les 25 catégories natives des consommateurs de SceneWorld
passent aussi sur chaque OS. Linux : 20 catégories instrumentées du modèle Studio
et 25 kernel sous ASan/UBSan, kernel importé par Studio instrumenté séparément.
Les derniers ajouts de ressources et de gravité rejouent uniquement ces catégories.
Pas de campagne des algorithmes/providers inchangés. Les objets instrumentés Studio
sont compilés une fois pour ses trois pilotes : O(S+T) unités objets pour S sources
du modèle et T pilotes, hors coûts de compilation/link et binaires finaux.
18 171 480 octets d'anciens objets non référencés dans le manifeste Ninja sont retirés,
après vérification des chemins, types et absence de liens, sans nouveau SDK.

Les premiers échecs sont conservés : positions monde envoyées au contrat local
Volume, puis temporaire de fixture emprunté au-delà de sa portée détecté par ASan.
La conversion de repère et la durée de vie de la fixture sont corrigées ; aucune
tolérance/limite de corps n'est relâchée. Une invocation de validation utilisait
un nom inexistant de catégorie phases : seule la commande est corrigée et les dix
catégories phases/séquence restantes sont jouées, sans modification des algorithmes.

**Fenêtre réelle et sortie terminale.** Cinq scénarios Volume Windows/D3D11 :
aller, retour, observation en vol, interruption, édition suivie d'une nouvelle
demande. Captures 1200×850 inspectées ; trois régressions Ground 800×500 et les
cinq catégories du shell (dix processus) passent aussi. Le corps vert est observé,
la courbe orange prédite, le cadre bleu montre les limites connues, pas les cellules
libres certifiées pour ce corps. L'inspecteur expose contrôles, compteurs, provider,
révision et brouillon d'édition. Ces scénarios exercent les contrats des boutons,
pas des clics manuels ; desktop Linux n'est pas qualifié ici.

Un essai Ground avait une capture correcte mais un stdout vide ; il est refusé
par le pilote et conservé comme tel. Deux reproductions indépendantes passent,
sans cause exacte isolée. Le port supposait une sortie après sapp_run, pourtant
non garantie par le contrat Sokol. Les résumés sont désormais émis une seule fois
dans le cleanup possédé, avant destruction graphique, avec flush vérifié et refus
en cas d'erreur. Les 18 processus ci-dessus passent sur cette version ; aucun
retry caché ni succès déduit du seul code de sortie. S33/S18/S55 pour cycle,
durées de vie et observations finales. La vitesse observée est aussi dans le
catalogue de sortie du scénario et vérifiée nulle aux arrivées/interruptions.

Au dernier frame Volume : arrivée `(14,4,4)`, retour `(2,4,4)`, interruption près
de `(2,4.00444,4.00444)` et, après édition/révision 2, arrivée `(14,4,4)`.
Les horloges 32,8 / 55,6 / 5,76034 / 17,71034 s incluent le maintien après libération,
pas seulement le temps pour atteindre le but. Les PNG, logs, compteurs et empreintes
sont conservés ; bruts PPM et profils temporaires possédés retirés après vérification.

**Profil réel borné.** Linux GCC 13.3 Debug, 64 constructions/parcours indépendants
avec huit ticks de maintien vérifiés individuellement : trois temps natifs
2,127633 / 2,109547 / 2,092594 s, médiane 2,109547 s hors lancement WSL.
Compteurs exacts : 7 234 624 crédits
navigation (construction de scène séparée), 147 584 physiques, 28 672 ticks physiques.
Pic PMR observé 19 184 octets incluant le provider ; vecteurs ordinaires, descriptions,
modèles, contrôle fixe et métadonnées d'allocateur sont exclus. Sur le parcours
canonique : 113 041 / 2 306 crédits et 22,4 s physiques, dont huit ticks de maintien ;
288 feuilles Volume dont 190 libres, 792 octets de topologie et 384 de scratch build.

FlameGraph final inspecté : 416 samples, poids 2 090 452 000 ns, prepareMovement
41,59 %, boundCubic 31,97 %, checkDomain 10,82 %, validateGeometry 13,94 % inclusifs.
Les parts s'imbriquent ; pas d'addition ni coût nul déduit d'une absence de sample.
Perf 6.8.12 à 199 Hz, DWARF4096, FlameGraph épinglé. Brut 1 824 132 octets sous
8 Mio et fichiers sous 16 Mio, temporaire supprimé après conversion. Source/binaire,
pilote, sorties identiques et SVG/PNG conservés. Aucun gain global ou comparaison
avec les autres workloads revendiqué ; les origines éloignées ne prouvent pas une
route de très longue distance.

**Lancer Volume.** Depuis la racine :

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','volume'
```

Sous Linux avec prérequis desktop : `tools/studio/run.sh --domain volume`.
Le pilote graphique opté accepte `--domain volume` et un filtre `--case` ; le
CLI natif `rgn.studio-volume profile <nombre-positif>` n'écrit aucun fichier.

**Clôture de T12.** Le lot déclaratif, les phases, l'autorité et les builders
sont documentés dans [le kernel](kernel.md#declarative-movement),
[les phases](kernel.md#movement-phases), [l'autorité](kernel.md#sequence-authority)
et [la composition](kernel.md#navigation-composition) ; leur consommation Studio
et le vol éditable sont qualifiés ici. Les limites restent : boîtes sans rotation,
gravité uniforme, force isotrope, graphe discret conservatif avec variantes
déclarées, pas de réponse universelle aux collisions. Catalogue commun de mouvements,
autres recherches, smoothing/steering/ORCA, multi-agent, toutes dimensions/transitions,
streaming longue distance, Minecraft et bindings restent au backlog.

<a id="movement-profiles"></a>

## Profils résolus dans Studio — fin de T13

**Contexte et composition.** Les profils/requêtes natifs sont
[qualifiés séparément](kernel.md#movement-profile-resolution). SceneJourney
conserve désormais une NavigationConfiguration résolue par scène/version :
catalogue de déclarations hôtes disponible, sélection explicite des trois
mouvements Ground ou du mouvement Volume, puis NavigationBuilder commun.
Les quatre noms et leur correspondance de couleurs restent propres à cette
démonstration ; le kernel accepte des clés extensibles. Ajouter le vol au
catalogue n'active pas ce mouvement dans le profil Ground. Les modèles et la
table sont réutilisés pour l'aller/retour ; plus de tableau parallèle de modèles,
de choix bruts ni de résolution de configuration à chaque plan.

JourneySettings expose le travail de préparation du profil, les limites du
catalogue et de la résolution. Les défauts de développement viennent uniquement
de config/journey.json, via son catalogue de format journey.cmake ; aucun parser
de fichiers dans le runtime. La fenêtre lit la configuration effective par
JourneyControl : clés, versions et octets locaux de table dans « Profil effectif ».
Les modèles partagés et la géométrie ont leurs propres propriétaires, exclus
de ce compteur local. Ce panneau n'obtient aucune autorité physique.

**Mises à jour et choix.** Construire un nouvel instantané sous son grant
explicite, garder l'ancien pendant calcul/exécution, publier seulement après
l'arrêt observé et les gardes existantes. Un refus de profil/ressources conserve
la scène et le profil publiés ; une allocation amont refusée reste identifiée
comme allocation. Aucune édition ne renouvelle le grant physique engagé. Les
politiques de requête de cette démonstration interdisent les surcharges ; les
politiques configurables du kernel sont testées dans leur propriétaire natif.
Fondements approuvés R1–R4 : S69/S70/S18 pour résolution/ownership,
S03/S11/S68 pour permission physique, S18/S55/S03 pour versions/interruption,
S18/S72/S73 pour partage borné. Alternatives et limites dans
[les contrats](navigation.md) et
[le catalogue sourcé](research/refoundation_sources.md).

Le style de chaque phase est résolu avant ses S échantillons : pour A phases
et M mouvements sélectionnés, O(A×M) au lieu de O(A×S×M), O(1) temporaire.
Le commentaire d'implémentation exclut échantillonnage physique et allocateurs ;
aucun gain CPU global revendiqué. Les réglages par valeur sont déplacés dans
leur propriétaire au lieu d'une seconde copie des variantes/clé de stratégie.

**Qualification ciblée.** Seize CTests par OS : cinq parcours, cinq éditions,
cinq Volume et réglages. Quinze catégories du modèle Studio passent sous
ASan/UBSan Linux ; kernel importé non instrumenté dans ces exécutables,
qualifié séparément dans T13. Tests ajoutés : table stable aller/retour,
sélection/provenance, version précédente conservée après édition et refus
des quotas de profil/travail ou de l'allocation amont. Les tests de refus du
planner comparent à la résidence du profil ; la destruction finale libère
tous ses octets. Les premiers tests supposaient zéro octet pendant la vie du
profil : assertion corrigée, sans masquer une fuite ou relâcher la physique.

MovementRegistry, source/header, installation et usages des tests sont retirés
ensemble après inventaire builds/CI/scripts/tests. Onze tests natifs par OS
(cinq mouvements, cinq profils, package) et les deux consommateurs C++ installés
passent. Les seuls headers installés obsolètes sont supprimés dans les deux SDK
existants, sans copie supplémentaire. SearchRegistry reste en place pour les
algorithmes. Le pilote de qualification avait initialement mal nommé les
exécutables consommateurs ; seuls les appels corrigés comptent comme passage.

**Fenêtres et profil.** Six scénarios Windows/D3D11 : aller, interruption,
édition puis arrivée, pour Ground et Volume. Captures inspectées : corps observé,
état/revision/commande cohérents, destinations et vitesse finale vérifiées par
le pilote. Ce sont des scénarios réels, pas des clics manuels ni une qualification
desktop Linux. Preuves, logs et empreintes :
[archive bornée de 1 165 539 octets](evidence/studio-profiles.zip).

FlameGraph Linux/GCC 13.3 Debug inspecté, 64 parcours Volume indépendants avec
huit ticks réels de maintien par arrivée. Trois temps natifs hors WSL :
2,481120 / 2,366715 / 2,501721 s, médiane 2,481120 s. Compteurs identiques entre
essais et capture : 7 234 624 crédits navigation, 147 584 physiques,
28 672 ticks. Le travail de préparation du profil est séparé de ces compteurs.
Pic PMR 20 056 octets comprenant désormais table résolue et modèles déclaratifs
sélectionnés ; vecteurs ordinaires, chaîne de stratégie et métadonnées d'allocateur
restent exclus. Les métriques de T12 excluaient ces modèles : aucune comparaison
de mémoire totale ou promesse de vitesse n'est déduite de ces deux mesures.

Capture : perf 6.8.12, cpu-clock:u 199 Hz, DWARF4096, 495 samples,
poids 2 487 436 875 ns. Parts inclusives : prepareMovement 41,82 %,
boundCubic 27,88 %, checkDomain 10,30 %, validateGeometry 14,75 %,
préparation SceneJourney::profile 0,61 %. Elles s'imbriquent, ne s'additionnent
pas ; l'absence de sample ne prouve pas un coût nul. Brut temporaire 2 167 324
octets sous plafond 8 Mio, fichiers plafonnés à 16 Mio ; supprimé après conversion.
SVG/PNG/piles pondérées et pilote conservés, pas de binaire ou SDK dans l'archive.

**Périmètre clos.** T13 termine catalogue commun, sélection/surcharges typées,
requêtes autorisées, instantanés, partage borné et consommation Studio. Les autres
recherches, smoothing/steering/ORCA, multi-agent, dimensions/transitions restantes,
longue distance, Minecraft et bindings gardent leurs propres entrées au backlog.


<a id="domain-coverage-refinement"></a>
## Couverture physique du domaine — T16b

Le nouveau parcours de smoothing a révélé un refus conservateur en vol à
3,75 secondes : l'enveloppe d'intervalle du polynôme intégré dépassait le monde
connu, alors que le corps restait à l'intérieur. SceneWorld affine désormais
les intervalles inconclusifs sous son maximumSubdivision, les crédits et le
scratch existants. Chaque intervalle est accepté par inclusion de la boîte du
CORPS entière avec arrondis extérieurs, jamais par des points seuls. Le domaine
n'est ni agrandi, ni désactivé. Profondeur/temps non représentable, crédit ou
mémoire épuisés et corps réellement hors domaine continuent de refuser.

Une première enveloppe concluante reste O(1) et sans allocation PMR. Si un
raffinement de profondeur D est nécessaire : O(2^D) requêtes de bornes au pire,
O(D) scratch de parcours en profondeur ; coûts des callbacks/allocateurs séparés.
Les sources indépendantes S03/OMPL, S52/Boost.Interval et S85/Kunz sont confrontées
à ces limites dans le [catalogue](research/refoundation_sources.md) et objectif.md.
Il ne s'agit pas d'une reprise de leur implémentation ni d'une preuve de toute
physique hôte.

Les cinq catégories Studio Volume passent sur Windows/Linux et sous ASan/UBSan
pour le modèle Studio (kernel instrumenté qualifié séparément). La régression
ajoutée couvre le cubic tardif avec profondeur zéro puis affinée, crédit zéro,
corps sortant réellement du domaine et inclusion immédiate sous refus PMR. Les
parcours, interruptions, éditions et ressources existants restent vérifiés ;
ce lot ne qualifie pas un nouveau desktop ou le smoothing dans son interface.


<a id="studio-body-boxes"></a>

## Balayage de plusieurs boîtes — T18b/D75

`BodyBoxes` décrit des boîtes à orientation fixe, relatives au même
point de référence. Une boîte est stockée en ligne. La liste d'un
corps composé est immuable et partagée. Le plafond passé à la
construction s'applique aux octets retenus des boîtes allouées.
L'enveloppe fusionnée suffit pour l'inclusion dans le domaine
rectangulaire connu. La collision traite séparément chaque partie
pour conserver le passage libre entre elles. Le modèle reprend la
distinction corps et formes de
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/RigidBodyCollision.html)
et [Box2D](https://box2d.org/documentation/md_simulation.html), avec
la couverture d'un segment décrite par
[LaValle](https://lavalle.pl/planning/ch5.pdf).

Les trajectoires proposées et les trajectoires intégrées par les
forces passent dans le même vérificateur. Sur chaque intervalle,
une borne extérieure disjointe suffit à prouver la séparation.
Quand elle recoupe un obstacle, la borne intérieure au temps médian
peut témoigner du contact. Sans preuve, la subdivision continue
sous plafond de profondeur, scratch et crédits. Une tangence que
les arrondis ne permettent pas de trancher refuse la couverture.
Voir les sources S52, S114 et S126 du
[catalogue](research/refoundation_sources.md).

Pour P parties, B obstacles et une profondeur D, le pire cas
est **O(2^D × P × (B+1))** en travail et **O(D)** en scratch,
hors coût des bornes du modèle et de l'allocateur. Chaque intervalle,
partie et paire effectivement examinés débitent le budget. Une borne
concluante au premier intervalle ne demande aucun scratch. Le test de
refus d'allocation force une subdivision et vérifie que la simulation
conserve son état et son autorité.

Le corpus compare une trajectoire préparée à une trajectoire de
force indépendante. Une boîte décalée bloque les deux, et placer
l'obstacle entre les boîtes les laisse passer. Le contrôle refuse
un budget qui s'épuise avant la seconde forme et une marge incertaine.
La [composition des scènes](#studio-compound-journeys) complète ensuite
ce validateur avec les parcours natifs, la publication et le rendu.

Les 11 tests Studio et les 14 régressions des consommateurs directs
passent sur Windows et Linux. Quatre cas Studio passent aussi sous
ASan/UBSan. Le formatage et le nommage des huit unités modifiées
passent. Voir la [portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="studio-yaw-box-sweep"></a>

### Balayage continu de boîtes en lacet — première unité T61

Le modèle et l'intégrateur hôtes peuvent fournir à la validation une
borne de lacet sur le même intervalle que la position de référence.
Le monde de boîtes réutilise son index et sa subdivision. Deux cartes
de Cayley bornées couvrent le lacet autour de l'axe vertical.
Une carte fixe représente un demi-tour autour de son cap de référence.
Le cosinus et le sinus sont encadrés par des opérations dirigées et
deux évaluations d'extrémités. Le contact au sol conserve la même
hauteur de référence.

Une projection extérieure séparée établit le dégagement. Pour
établir un contact, le test à un instant utilise une boîte exacte aux
poses cardinales ou une boîte inscrite centrée sur la partie orientée.
Si le témoin reste indécidable à la profondeur demandée, le monde
renvoie un refus de couverture. Les poses seules laisseraient les
intervalles entre elles à prouver. Une preuve de distance convexe
pourrait résoudre des configurations que l'enveloppe refuse.
[Shuster](https://malcolmdshuster.com/Pub_1993h_J_Repsurv_scan.pdf) ·
[Gottschalk et al.](https://techreports.cs.unc.edu/papers/96-013.pdf) ·
[Redon et al.](https://diglib.eg.org/items/13aac165-e652-4c78-a0a6-0b42305f0753)

Pour P parties, B obstacles et profondeur D, le parcours coûte au
pire O(2^D × P × (B + 1)) et O(D) espace temporaire, hors callbacks
et index. La borne angulaire est calculée une fois par intervalle,
avec O(1) travail et espace. Sur la scène de référence, le premier
intervalle coûte 6 crédits en translation et 6 avec lacet, avec
0 octet de scratch dans les deux cas. Les deux boîtes partagent
96 octets de données de forme. Le cas résolu par subdivision
libère son tampon à la fin du contrôle.

Les bancs Ground et Volume exercent la préparation via un modèle
hôte et la validation d'une trace physique fournie. Ils établissent
le contact d'une boîte déportée entre deux poses libres, le
dégagement d'un autre arc, la subdivision, un témoin à une pose
non cardinale et les refus de couverture ou de crédit. Le
[raccord ForceHost](#studio-yaw-execution) applique cette borne
aux commandes et aux reçus physiques.

Les 113 tests de forces Studio et les six régressions natives ciblées
passent sur Windows et Linux. Quatre cas Studio passent sous
ASan/UBSan. Les quatre fichiers C++ modifiés passent les contrôles
de format et de nommage. [Périmètre des tests](../tools/test/DEVELOPMENT.md)

<a id="studio-yaw-execution"></a>

### Translation et lacet sous une autorité physique — T61

Un profil hôte associe une révision de modèle à une carte de lacet et
à des limites de vitesse et d'accélération. Une cubique dans le paramètre
de Cayley relie deux angles avec des vitesses angulaires nulles aux
extrémités. ForceHost valide le corps et le domaine le long de sa
trajectoire intégrée avant de publier l'engagement, puis à chaque pas.
La pose intégrée et le reçu partagent le même instant. En cas
d'interruption, l'autorité poursuit la phase admise jusqu'au repos
terminal sous validation du monde courant. Si la révision devient
caduque, cette preuve cesse d'autoriser un pas physique.

Le banc compare chaque pose à une cubique calculée indépendamment sur
support et en volume. Il vérifie l'arrivée, le rejeu des reçus, le
maintien aérien et l'interruption. Il exerce aussi les refus par limite
angulaire et par emprise du corps. Un gain injecté dans l'actuateur
dévie la trajectoire réelle vers un obstacle que la trajectoire prévue
évite. Le balayage réel refuse alors l'engagement avant tout déplacement.

La loi et son encadrement demandent O(1) travail par évaluation et
O(1) mémoire par autorité. La phase prend 40 octets sur le banc x64.
Face à la translation de référence, les crédits de navigation restent
à 45 sur support et 42 en volume. Les crédits hôtes passent de 43 à 46
sur support et de 35 à 36 en volume. Le pic alloué reste à 1 088 octets
sur support et à zéro en volume. Le banc impose au plus quatre crédits
hôtes supplémentaires, le même plafond d'allocation temporaire et
64 octets au plus pour le stockage de la phase optionnelle. Ces chiffres
couvrent les deux scènes claires. Le coût du balayage dépend du nombre
de parties, des obstacles et de la subdivision.

Ce lot utilise des phases déclarées sur une carte fixe, sous une autorité
directe, sans impulsion et avec repos terminal prouvé. Une rotation
instantanée laisserait le balayage à prouver. Un contrôle par couple
demanderait un modèle d'inertie et sa propre preuve d'arrêt. Le passage
entre cartes, l'orientation sur trois axes, les groupes et les commandes
joueur restent à qualifier.
[Lynch et Park](https://modernrobotics.northwestern.edu/nu-gm-book-resource/9-1-and-9-2-point-to-point-trajectories-part-2-of-2/) ·
[Shuster](https://malcolmdshuster.com/Pub_1993h_J_Repsurv_scan.pdf) ·
[Redon et al.](https://diglib.eg.org/items/13aac165-e652-4c78-a0a6-0b42305f0753)

Les 116 tests de forces Studio et six régressions natives passent sur
Windows et Linux. Les cinq cas de lacet et deux régressions passent
sous ASan/UBSan. Le format et le nommage sont vérifiés, avec les six
fichiers C++ du lot analysés.
[Périmètre des tests](../tools/test/DEVELOPMENT.md)

<a id="studio-yaw-planned-journeys"></a>

### Recherche et jonction de poses orientées — T62

Le banc utilise la même scène de boîtes pour préparer et exécuter
un détour sur support et en volume. Le sampler Ground et les
variantes de Volume proposent deux poses à la même position
intermédiaire. Un obstacle touche la boîte déportée sur le trajet
à cap fixe. Le builder commun retient un trajet à deux phases
dont la pose de jonction pivote le corps et libère le passage.
Cette pose complète est conservée dans les deux candidats, puis
observée et confirmée à la transition par la même autorité.

Le banc retire la variante viable et vérifie l'absence de trajet.
Il exerce les quotas de travail et de mémoire du provider et
une révision devenue caduque avant l'engagement. En Volume,
l'obstacle est en dehors de la zone autorisée au centre, mais
reste dans le monde physique couvert par le corps. La preuve
d'espace libre du provider ne suffit donc pas à choisir un cap.
Cette approche couvre un graphe fini de poses offertes sur une
carte de lacet et ne prétend pas couvrir les poses continues.
[Pivtoraiko, Knepper et Kelly](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf) ·
[Likhachev et Ferguson](https://www.cs.cmu.edu/afs/cs/Web/People/maxim/files/planlongdynfeasmotions_ijrr09.pdf) ·
[LaValle](https://lavalle.pl/planning/ch14.pdf)

Sur Windows et Linux x64, Ground utilise 879 crédits de navigation, 425
crédits hôtes et un pic de 464 octets alloués par la source.
Volume utilise respectivement 655, 354 et 112. Le pic de la source
exclut le solveur, la géométrie et les autres propriétaires. Le
banc compose les services du Studio CPU.

Le parcours habituel `SceneJourney` accepte un profil orienté
fourni en C++. Il sélectionne dans le catalogue le modèle
externe, sa durée, sa portée, la carte et les poses hôtes.
Ground offre les variantes déclarées aux points déjà échantillonnés
et Volume réutilise les variantes de son profil. A* et l'exécution
gardent les mêmes interfaces. Les commandes aller et retour
partent de la pose observée et reprennent les poses d'ancrage
déclarées. L'inspecteur conserve la clé réelle du modèle et le
viewport fait tourner chaque boîte autour de la référence observée.

Une édition attend le repos sous l'ancien monde. La publication
conserve la carte et le jeton angulaire, contrôle l'emprise complète
au repos et refuse un obstacle qui ne touche que la partie tournée.
Le banc vérifie une publication compatible, les refus de collision
et de changement de carte, puis le trajet retour depuis la pose
préservée. L'offre de V variantes coûte O(V) temps et O(1) espace
temporaire par support échantillonné, sous les quotas du sampler.
La copie de la table au montage est O(V) et le rendu applique
O(1) opérations par sommet sans dupliquer la forme.

Le profil qualifié cible un seul propriétaire direct, une carte de
lacet et des extrémités au repos. Les impulsions externes, le suivi
orienté combiné aux stratégies locales, les transitions entre
domaines et les groupes restent hors de ce contrat Studio.
La déclaration du profil se fait par l'API C++ du Studio.
Le bureau compile sur Windows et Linux. Les 35 contrôles ciblés
passent sur les deux OS et cinq catégories passent sous ASan/UBSan.
Le banc vérifie le cap transmis au viewport. Le contrôle du rendu
est couvert au niveau de la pose et de la compilation du bureau.
[Périmètre des tests](../tools/test/DEVELOPMENT.md)

<a id="studio-compound-journeys"></a>

## Corps composés dans les parcours natifs — T18b/D76

`PreviewDefinition` porte une seule forme locale et immuable.
Le catalogue de scène accepte `bodyHalf` pour une boîte centrée
ou `bodyParts` pour une liste de paires min/max. Le volume
fourni utilise deux boîtes. Les octets retenus des formes sont
imputés au quota de géométrie. Le moteur de navigation reçoit
la même identité de corps et délègue toujours le contrôle à l'hôte.
Le rendu soumet douze triangles par partie à la position réellement
observée, avec un contrôle préalable de la capacité de sommets.
Une copie de forme composée partage le stockage en O(1). Valider P
parties ou les dessiner coûte O(P), hors contrôles de trajectoire,
triangles du décor et coûts du pilote.

Ground garde son contact ponctuel sur surfaces coplanaires. Une
boîte au niveau le plus bas doit couvrir la verticale du point de
référence, dont la hauteur au-dessus du support découle de ce bas.
Le navmesh garde ses paramètres de génération. Volume prépare et
intègre la trajectoire dans son repère local, puis transforme la
position observée pour le rendu. Voir
[PhysX PxShape](https://nvidia-omniverse.github.io/PhysX/physx/5.4.0/_api_build/class_px_shape.html),
[Box2D](https://box2d.org/documentation/md_simulation.html) et
[Baraff](https://www.cs.cmu.edu/~baraff/sigcourse/notesd1.pdf)
pour le repère d'une forme et la séparation entre forme et corps.

Une édition conserve l'identité du corps, la pose et l'heure. La
publication attend l'arrêt et réutilise le contrôle de trajectoire
à durée nulle dans la scène candidate. Les crédits de cette admission
sont ceux de l'action d'édition, plafonnés par le profil candidat.
Ils ne renouvellent pas le budget d'arrêt du monde précédent.
Collision, pose indécidable, quota épuisé ou changement de plan de
contact Ground refusent l'édition et laissent la scène publiée intacte.

Un intervalle indécidable ne termine plus le balayage tant qu'il
reste des intervalles et des crédits. Un témoin trouvé plus tard
suffit à refuser pour collision. Sans témoin, un seul intervalle
indécidable suffit à refuser la couverture. FastTwoSum préserve
les sommes exactes, puis arrondit la borne requise selon le signe
du résidu. La translation d'une boîte coûte toujours O(1) temps
et scratch. Le contact de faces exactement représentable est prouvé.
La marge sous l'ULP du corpus et un contact de coin que les bornes de
trajectoire ne permettent pas d'isoler restent indécidables.
Voir [Ogita, Rump et Oishi](https://doi.org/10.1137/030601818),
[Shewchuk](https://people.eecs.berkeley.edu/~jrs/papers/robustr.pdf)
et [Kahan](https://people.eecs.berkeley.edu/~wkahan/Mindless.pdf)
pour la transformation exacte et le contrôle de l'inclusion.

L'ajout d'une boîte au-dessus du corps fait passer le coût Ground
de 0,5 à 1 et le coût Volume de 2 à 4. Les deux itinéraires
replanifiés ont deux phases et arrivent par intégration physique.
Les observations conservent l'identité et le repère à la publication.
Le cas Ground de parcours réserve une marge au détour. Le corpus
physique qualifie séparément le contact exact, le témoin après un
intervalle indécidable et le cas sous l'ULP. Les refus d'édition
incluent un obstacle touchant uniquement la forme ajoutée et un
quota nul.

Les 25 tests Studio et cinq régressions du noyau passent sur
Windows et Linux. Cinq cas Studio passent sous ASan/UBSan.
Formatage et nommage des dix unités modifiées vérifiés. La
[portée des tests](../tools/test/DEVELOPMENT.md) donne les suites.
La fenêtre Windows Volume montre deux formes distinctes et l'arrivée
à (14, 4, 4), avec autorité libérée et vitesse nulle. La capture
1024 × 720 en PPM fait 2 211 856 octets, SHA256
`19621747cafb87b9e504c61521ad10e7f81a6e57da9825dc183a60fc786d72c5`.
Elle reste dans l'arbre local de validation. La commande de capture
du scénario `forward` utilise 700 images, `--simulation-delta 0.05`,
`--yaw 0.2`, `--pitch 0.58` et `--capture-bytes 4194304`.

<a id="studio-smoothing"></a>
## Smoothing physique dans les parcours Studio — T16c.2

**Contexte.** U04–U07/U09/U16–U22 demandent un kernel unifié, des mouvements hôtes
et un Studio qui consomme les services réels. Les shortcuts et leur publication
par les propriétaires sont [qualifiés séparément](kernel.md#owner-smoothing).
SceneJourney consomme maintenant `plan.prepared/smooth/execution` : plus
d'extraction/reconstruction manuelle d'un contrôleur dans found(). Le candidat
inspecté est celui transféré à l'unique MovementExecution existante ; corps,
commandes, reçus, interruption, éditions et physique gardent leurs propriétaires.
Aucun algorithme de recherche ou protocole d'exécution n'est réimplémenté.

**Décisions et alternatives.** Les choix D15–D17 sont réalisés dans ce périmètre :

| Frontière | Décision, alternative écartée et fondements indépendants |
| --- | --- |
| Transfert | L'autorité est non déplaçable. Le plan peut construire dans un optional VIDE appartenant au consommateur ; il refuse toute cible occupée, même terminale. Pas de contrôleur/wrapper heap ni autorité active rendue déplaçable. S18/R.1/R.3/R.5 pour vies et emplacement, S55 pour autorité, S03 pour préparation physique. Le retour par valeur reste disponible pour initialisation locale par élision. |
| Profil et format | JourneySettings possède activation, SmoothingSettings et clés autorisées. journey.json est la source des valeurs communes ; volume.json remplace la sélection. Clés inconnues/hors profil/doublons et dépassements refusés avant copie d'édition, paramètres invalides refusés même stage désactivé. S18/valeurs, S03/validité spécifique au corps, S40/actions/états/coûts ; S16/string(JSON) complète la génération sans IO/parseur runtime. Écarter nouveau format/JSON runtime et défauts dupliqués par domaine. |
| Publication | Appel synchrone, registre local et références aux modèles sélectionnés, grant navigation cumulatif existant. Erreur visible, aucun repli sur l'ancien candidat. S18/ownership, S03/MotionValidator, S55/Actions. Écarter second moteur, nouveau grant implicite ou mutation d'un programme engagé. |
| Inspection/édition | SearchReport canonique, snapshot révision/coût/phases de proposition et résultat complet de smoothing séparés de l'observation. Un seul snapshot par stage, remis à zéro au nouveau plan/à l'édition publiée. L'activation et les plafonds de tentatives/span se modifient dans le brouillon existant ; application par le flux d'édition après arrêt. S03/validité, S55/statuts et S18/contrats, complétés par S01/steering-locomotion ; aucun menu factice. |

Les références sont dans le [catalogue primaire](research/refoundation_sources.md).
Les travaux motivent ces contrats, pas une preuve de toute la navigation. CMake
ne compte qu'une source et Nav2/ROS ne sont pas comptés comme groupes indépendants.
Les choix restent dans le produit délégué, sans nouveau passage d'approbation.

Par défaut, le profil Ground autorise seulement sa déclaration de marche, Volume
seulement celle de vol. Jump/dash restent des déclarations hôtes ; aucune branche
ou clé métier nouvelle dans le kernel. L'hôte de démonstration n'impose pas de
waypoint sémantique intermédiaire : jonctions obligatoires explicitement vides,
liées à la révision d'entrée exacte de chaque tentative. Modèles non autorisés,
impulsions/contacts et limites physiques restent les barrières du compilateur.
Ne pas persister d'anciens indices après nouvelle recherche/édition.

Les plafonds du JSON de développement sont publics : 64 tentatives, span de 128 phases,
quatre modèles, 128 jonctions possibles, scratch 4 MiB et sortie 1 MiB. Ils ne sont
ni une promesse de temps réel ni des valeurs de production imposées. Autorisation
vide conserve/revalide le chemin complet sans essai ; activation fausse ne lance
aucun stage. Un budget zéro refuse explicitement, sans renouvellement automatique.

Pour K clés et M déclarations hôtes, la validation est O(K×M+K²), résolution
O(K×M), table temporaire O(M) de références, sans copie de modèles/géométrie ni
recherche par échantillon. Le petit M fermé appartient à cette démo, pas au
kernel extensible. Contrôle/configurations/strings et coûts des callbacks,
registre et allocateur restent séparés des quotas de scratch/sortie. La
préparation physique possède ses propres scans/grants, commentés dans le kernel.
L'inspecteur copie des snapshots de taille constante ; aucune histoire par agent.

**Qualification ciblée.** Vingt CTests Studio par OS : cinq nouveaux smoothing,
cinq parcours, cinq éditions et cinq Volume. Sept CTests kernel par OS couvrent
les owners et le package ; le test composition du transfert est recompilé/rejoué
après ajout de l'assertion PMR, pas compté comme un huitième comportement.
Deux consommateurs SDK installés et le help Windows passent. Linux : quinze cas
instrumentés du modèle Studio (kernel importé normal), plus deux cas du kernel
instrumenté pour le transfert/son exécution. Pas de campagne des solveurs.

| Catégorie | Preuve directe |
| --- | --- |
| Parcours | Sol mixte conservant marche/saut/dash, sol ouvert avec stops réellement retirés, vol ouvert, vol avec obstacle et origine éloignée. Providers natifs, recherche, smoothing, preview du résultat exact, forces indépendantes et arrivée observée sans release intermédiaire. |
| Permissions/refus | Clés inconnues/hors profil/dupliquées, limites, paramètres invalides même désactivés, autorisation vide, stage désactivé et stratégie absente. Refus visible après recherche trouvée, sans effets/repli. |
| Autorité | Mouvement réellement engagé, pause conservant le contrôle, demande d'interruption puis freinage/atterrissage observé avant release. Le transfert refuse un optional prêt ou terminal déjà présent et reste unique/sans crédits ni allocation PMR. Reçus inconnus couverts par la régression owner kernel. |
| Éditions/provenance | Brouillon invalide refusé sans perdre le candidat ; publication valide retire les snapshots, conserve corps/horloge puis exige une nouvelle planification. Zéro tentative et désactivation modifient réellement le prochain stage ; nouvelles permissions/configuration liées à son résultat. |
| Ressources/isolation | Scratch/sortie nuls et allocation PMR refusée spécifiquement au smoothing, sans route exécutée ni fuite ; profils intercalés sur topologie partagée, grants cumulés et payloads retirés. Les suites existantes conservent leurs refus/arrêts après épuisement. |

**Desktop.** Six scénarios Windows/D3D11 bornés à 400 images : arrivée,
interruption et édition pour Ground et Volume. Captures 1200×850 et observations
terminales indépendantes de l'image ; contrôle libéré dans les six cas. Le
catalogue stdout opté précise désormais coûts/revision/phases et disposition du
stage. L'inspecteur montre recherche, proposition et corps observé séparément.
Sur le parcours Volume avec obstacle, 12 états de recherche, coût 22 et 11 phases
initiales donnent trois phases, même coût 22, avec 11 essais et trois shortcuts.
Le corps arrive ; après édition retirant l'obstacle, un seul mouvement est exécuté.
Au sol mixte, le stage publie six phases au même coût 14,5, refuse son unique essai
et conserve les transitions hôtes : ce n'est pas un gain de coût ou un succès
inventé. Le sol ouvert dédié qualifie séparément une fusion effective de marche.

Captures rendues inspectées ; aucun clic manuel automatisé du nouveau formulaire
n'est revendiqué. Les changements de données passent par les contrôles CPU
d'édition et la liaison GUI réelle compilée. Sokol signale le debug layer D3D11
indisponible et utilise son fallback NON-debug préexistant, journalisé : aucun
code vendor modifié, rendu D3D11 et captures produits. Le desktop Linux n'est pas
qualifié. Les limites de l'hôte restent explicites : supports sol horizontaux
coplanaires, boîtes sans rotation ; aucune physique Minecraft ou coordination.

**Profilage et stockage.** [Archive reproductible](evidence/studio-smoothing.zip),
implémentation `e7c0383b6`, manifeste des sources/commandes/SDK/captures :
644 127 octets, SHA-256
`ef8dc82d62410037cec50a96d4da348fb3f371db3201e06b04603714106edd4c`.
Les six captures/composite ont été inspectées ; l'archive conserve le composite
et les deux vues avant complètes, ainsi que les empreintes des six sources.
Les 19 650 566 octets de PPM/PNG dérivés possédés ont ensuite été retirés avec
vérification des chemins/empreintes ; le répertoire de captures vide est supprimé.
Le relevé de ce retrait est inclus dans l'archive finale. Aucune image utilisateur,
licence, fixture, arborescence de build ou SDK supplémentaire n'est effacée/créée.

Debug GCC 13.3/Linux, trois exécutions natives de 64 parcours Volume indépendants,
construction scène/provider/profil/recherche/préparation/smoothing/preview,
forces observées puis huit ticks explicites de maintien à l'arrivée :
2,844365 / 2,725060 / 2,679126 s, médiane 2,725060 s. Chaque run produit
`navigation=7245376 physics=145152 physical_ticks=28800 peak_pmr=25112`.
Les crédits de construction du profil sont séparés de ces compteurs, inclus
au temps mural ; PMR ne couvre pas strings/vecteurs standards, contrôles fixes,
registre ou métadonnées d'allocateur. Ce n'est pas du RSS individuel ni une
latence de tick/Release ou une comparaison de vitesse au lot précédent.

Capture cpu-clock de poids 2 577 889 125 ns ; parts inclusives détectées :
MovementSearchSpace 55,36 %, prepareMovement 34,70 %, SceneWorld::checkDomain 8,38 %,
ForceHost 7,60 %. found et SmoothingRegistry::prepare sont chacun détectés autour
de 0,19 %, sans preuve de coût exact ni de coût nul d'une fonction non capturée.
Piles inconnues/tronquées conservées ; ces ensembles se recouvrent et ne forment
pas une répartition additive. Aucun cache/moteur d'optimisation supplémentaire
n'est introduit d'après ce seul profil. L'audit confirme recherche statique/
incrémentale, BinaryCost, compilateur de séquence, path_preparation et protocole
MovementExecution LF-identiques au lot owners précédent ; seul son point de
transfert vers un emplacement est ajouté au plan.

Brut perf 2 245 516 octets sous 8 MiB, retiré avec son répertoire /tmp possédé et
absence indépendamment vérifiée. Conversion/capture/profilage optés, fichiers
≤16MiB (capture limitée séparément à 4 MiB), entrées archivées ≤8MiB et archive
≤1MiB. Limites de capture après les builds explicites, arbres et SDK réutilisés,
aucune écriture persistante/profilage/reconstruction runtime implicite.

T16 reste active pour le steering de suivi compatible avec le mouvement, puis
son audit. Les 126 intentions, autres familles, multi-agent/ORCA, toutes dimensions,
longue distance et bindings restent au backlog global.

<a id="studio-smoothing-selection"></a>

## Sélection des passes de smoothing — T26d

Le format de scène accepte une `strategy` unique ou une `chain` ordonnée.
Les anciens profils à stratégie unique conservent leurs droits. La liste,
le plafond de passes et les paramètres du gradient se résolvent dans le
même profil C++ que la recherche et le suivi. L'autorisation hôte
`allowReshape` et les clés de mouvements autorisées restent distinctes de
la sélection. La génération contrôle les types du format, puis le noyau
valide les paramètres et les quotas du profil.
[RFC 8259, tableaux JSON](https://www.rfc-editor.org/rfc/rfc8259) ·
[CMake, string(JSON)](https://cmake.org/cmake/help/v3.25/command/string.html#json) ·
[MoveIt 2, passes ordonnées](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html)

Dans le brouillon de scène, **Configuration du lissage** permet de choisir
une passe ou d'en ajouter, déplacer ou retirer dans une chaîne. Les
**Permissions du lissage** règlent l'autorisation et les modèles séparément.
Le circuit d'édition valide le brouillon, puis une planification explicite
utilise le nouveau profil. L'inspecteur sépare les clés actives, le nombre
de passes terminées, les remodelages acceptés et les refus de remodelage.

Les 14 essais ciblés Studio passent sous Windows et Linux. Les trois
nouveaux cas C++ passent aussi sous ASan/UBSan. Le format vérifie la
compatibilité, l'ordre et les refus de sélections ambiguës. En Volume, les
deux stratégies remodelantes utilisées seules publient chacune un
remodelage. Dans gradient puis Catmull–Rom, les deux passes se terminent,
avec un remodelage accepté et un refus, puis le corps atteint sa cible.
Les essais couvrent aussi l'absence de publication sur refus de permission
et l'inversion de la chaîne après une édition validée.

L'essai desktop Volume sous Xvfb publie l'édition de scène, puis observe
l'arrivée à (14, 4, 4), vitesse nulle et contrôle libéré. Sa capture confirme
la présence des passes et compteurs dans l'inspecteur avec le profil
`rgn.greedy-shortcut` fourni. Les chaînes remodelantes sont qualifiées
par les essais du modèle Studio. Le formatage et le nommage des unités
C++ modifiées ont été vérifiés.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="studio-following-model"></a>
## Modèle Studio du suivi — T16d.4, D35–D37

**Contexte.** Consommer le suivi natif déjà qualifié, après le dernier smoothing,
avec les mêmes profils, monde et MovementExecution. Aucun algorithme ou
contrôleur Studio supplémentaire. S01/Reynolds, S03/OMPL et S55/ROS Actions
fondent préférence/validité/autorité ; S69/S70/S79 fondent la configuration
structurée, sa présence explicite et sa publication. Sources et limites dans
le catalogue primaire, aucune nouvelle dépendance ou reprise de code externe.

JourneyFollowingSettings possède activation explicite, unique SteeringSettings,
PathFollowingSettings, poids, cap de policy et clés des modèles hôtes permis.
Le résolveur commun possède les poids et leur provenance sous les nouveaux caps
de résolution. Les réglages de démonstration viennent de journey.json ; Volume
remplace uniquement les clés des modèles. Défaut désactivé : activer dans le
brouillon, publier, puis demander un nouveau plan. Stop/seek/arrive sont les vrais
services du registre fourni. Les valeurs .5/1 de vitesse/accélération, look-ahead
1 et poids 1,.5,.25,0 définissent une petite échelle de démo, pas un optimum.
Le zéro est un candidat explicite, jamais un fallback injecté après refus.

SceneJourney transfère le dernier guide par Plan.follow dans son emplacement
vide, sans renouveler le grant original. Le registre builtin immuable est
préparé au setup seulement si nécessaire, puis partagé ; ses trois entrées sont
du stockage hôte borné, hors quotas PMR de la tentative. Une édition prépare son
registre avant publication et attend le protocole d'arrêt existant. Modèles
résolus par identité, aucune permission ajoutée implicitement. Événements et
destination finale restent protégés ; aucune fence ordinale supplémentaire
n'est choisie avant que le guide final existe.

Les snapshots conservés distinguent proposition/guide, admission de la policy,
dernière préparation et dernière commande. Le descripteur de commande possède
seulement ID, numéro, type, phase et vitesses initiale/terminale, sans modèle ou
programme retenu. Son index tient compte des transitions. Le rapport de policy
peut décrire une tentative refusée plus récente que la dernière commande : ils
ne sont pas un même certificat d'application. Nouveau plan/édition publiée les
efface ; arrêt/arrivée les conserve pour inspection. O(1) copies de diagnostics,
aucune nouvelle évaluation de policy ou simulation pour le rendu.

**Portée de génération et physique.** Studio expose maintenant l'enveloppe
MovementGeneration.maximumDistance que le kernel possédait déjà :
generationDistance optionnel par déclaration, null = portée physique héritée,
zéro = zéro, cap explicite fini entre zéro et cette portée. Les trois valeurs
Ground suivent l'ordre marche/saut/dash ; Volume a la sienne. Le formulaire
sépare leur édition de celle des limites physiques ; la validation du brouillon
refuse un cap hors capacité. La génération ne modifie pas le modèle physique.

Le cas à portée exacte a révélé une observation 6.4999999999999991 et un prochain
déplacement 2.0000000000000009 pour une limite de 2. Le modèle refuse correctement
et l'autorité freine réellement avant libération. Ce cas est conservé en test de
refus, jamais compté comme arrivée. Le parcours continu positif choisit une
enveloppe de génération de 1.5 sous la capacité physique inchangée de 2, sans
smoothing susceptible de supprimer ces jalons. Les parcours mixtes et Volume
testent séparément le transfert après vrai smoothing. Aucun epsilon, snap,
tolérance élargie, tentative cachée ou augmentation de budget.
S77/Goldberg, S03/OMPL et S93/LaValle sont trois travaux pour arrondis, validité
et incertitude explicites ; ils ne garantissent pas une marge universelle.
La génération seule ne certifie pas les marges après transformation ni l'arrivée
pour toute erreur admissible. Les refus restent des résultats du contrat.

**Qualification CPU et liaison desktop.** [Preuve bornée](evidence/studio-following-model.zip)
de 10 596 octets, kernel `7ad3ef423`, douze logs et pilote exact : 26 CTests par
OS, cinq catégories Studio ASan/UBSan Linux, desktop Windows reconstruit et help
passé. Le modèle Studio est instrumenté ; le kernel installé a sa qualification
native séparée. Les cinq catégories couvrent parcours, permissions, autorité,
éditions/provenance et ressources/isolation. Les vingt régressions de parcours
Ground/Volume/édition/smoothing et le parseur existant passent. Source de suivi,
paramètres et clés sont consommés réellement ; aucune propriété factice.

Sept parcours physiques positifs : sol mixte avec/sans smoothing, marche continue,
vol bloqué avec/sans smoothing et vol ouvert avec/sans smoothing. Les sorties de
travail/PMR sont identiques entre OS. La marche continue modifie douze phases ;
le détour Volume dix, puis deux après smoothing. Le vol ouvert peut être réduit
à une seule phase finale, donc sans vitesse de jonction modifiable. Les corps
observés restent dans leur domaine/hors obstacles et arrivent sous tolérances
publiques, avec libération réelle. Pics de la ressource PMR de SceneJourney de
3 008 à 65 800 octets, y compris les profils et allocations passant par elle,
hors géométrie construite séparément, allocations non-PMR du Studio et RSS.
Aucune affirmation de gain de performance. Zéro de génération et dépassement
de capacité sont testés sans héritage implicite ni effets physiques.

Le formulaire est raccordé et compilé, et nomme les lignes « guide de référence ».
**Les scénarios graphiques avec suivi activé, les clics et le profilage de ce
nouveau pipeline restent à qualifier.** Aucun résultat graphique ancien ne les
remplace. T16d.4 reste active pour ces vérifications et FlameGraph ; ni ORCA,
naturalité générale, coordination, toutes dimensions ou produit complet qualifiés.

### Activation reproductible du suivi — T16/D38

`tools/studio/run.ps1 -StudioArguments '--following','on','--scenario',
'forward','--simulation-delta','.1','--frames','400'` active le suivi avant
construction du modèle. `off` le désactive explicitement ; absence hérite du
JSON compilé. Répétition = dernière valeur, comme les autres options. Valeur
inconnue/manquante refuse avant création de la fenêtre. Aucun deuxième défaut,
contrôleur ou chemin de navigation. Le launcher Gradle transmet déjà ces arguments.

S69/[Spring](https://docs.spring.io/spring-boot/reference/features/external-config.html),
S70/[ROS Parameter API](https://design.ros2.org/articles/ros_parameters.html) et
S79/[Protobuf Presence](https://protobuf.dev/programming-guides/field_presence/),
relus le 5 novembre, étayent ordre des couches, propriétaire et présence explicite.
Alternatives écartées : activer silencieusement selon le scénario, imposer un
nouveau défaut ou piloter directement le corps depuis le runner.

Le catalogue stdout possède les nouveaux formats : surcharge initiale distincte
de l'activation effective, admission et ses révisions, dernière préparation,
dernière commande. Indices zéro-based et statuts numériques des enums natifs.
Les vitesses montrées sont celles de l'endpoint préparé, jamais une observation
ou une courbe de freinage d'interruption. Lecture seule des snapshots existants.
Sans surcharge et suivi désactivé, aucun nouvel enregistrement de suivi ; les
trois rapports historiques restent inchangés. Un échec affiche sa raison hôte
et les derniers diagnostics d'exécution, qui peuvent précéder cet échec.

[Preuve ciblée](evidence/studio-following-cli.zip), 7 513 octets, SHA-256
`fb350028ba09b6634028a09199cb50ed9579ba730ddcb5965a6146c4ad5f7f2a` :
base `4be163e1e`, sources/configurations identifiées, pilote et huit logs.
Parseur Windows/Linux (cinq catégories), desktop Windows reconstruit/help ;
sol avec suivi arrivé en 6,5 s simulées, propriétaire libéré, travail navigation
256 193 et physique 981. Contrôles absence/off : même arrivée, navigation
256 074 et physique 981, aucune admission/policy. Ces nombres ne sont pas des
temps CPU ni une affirmation de gain.

Le scénario vol de 400 frames **échoue** après son arrivée, pendant le maintien :
temps 22,000000000000199, vitesse résiduelle de l'ordre de 10^-15 ; freinage
positif trop court pour avancer l'horloge double. Refus `stopping physical step`
conservé, pas compté comme succès. La qualification graphique complète, les
clics et le profil restent ouverts ; corriger cet hôte dans un lot séparé avec
preuve rouge/verte, sans snap de destination ou sécurité relâchée.

<a id="studio-following-braking-and-return"></a>

### Freinage et temps représentable — T16/D40

Le refus précédent est corrigé dans le seul hôte physique de développement,
sans changement du kernel. Une durée speed/acceleration positive peut être
absorbée par l'addition à l'horloge. Dans ce cas, l'hôte choisit l'intervalle
nextafter(clock,+inf)-clock et réduit l'accélération à speed/durée. La force
réelle est recalculée et intégrée depuis la vitesse observée ; validation de
la trajectoire entière puis du pas, capacité, epochs et crédits sont conservés.
L'horloge n'est jamais avancée seule. La projection résiduelle de l'événement
analytique existant reste conditionnée à settlingSpeedTolerance ; aucune
projection avant intégration, aucun changement de position vers la destination.

S77/Goldberg étaye l'absorption et les ulp ; S94/WG14 nextafter étaye le voisin
représentable ; S71/MIT Newton et LaValle ch.13 étayent force et intégration.
Trois groupes indépendants au minimum, pas une preuve du correctif RGN.
Alternatives écartées : seuil de vitesse avec arrêt instantané, correction du
timestamp sans intégrale, refonte globale de l'horloge sans besoin démontré.
Coût O(1) en dimension fixe, aucune allocation ou nouvelle valeur comportementale.
Si l'intervalle n'est pas fini/positif, dépasse le pas demandé, ou si force/
intégrale/volume balayé ne sont pas prouvables, refus explicite conservé.
Les calculs restent en double ; cela ne garantit pas tous les temps/capacités.

[Preuve](evidence/studio-representable-braking.zip), 204 073 octets, SHA-256
`fb4dbc336b0196ab8a4c78c4c9b030535b5f2df82ed038e0c952d02e3e37497d` :
base `1680533fa`, sources identifiées, preuve rouge maintenance avant correction,
quinze CTests directs par OS (force/following/Volume), puis les deux tests
renforcés recompilés/rejoués Windows. Dix catégories ASan/UBSan Linux pour
force/following ; kernel installé non instrumenté par cette cible Studio.
Horloges 22, 10^6 et 2^40 : intervalle réel, force bornée, validation complète
et par pas, pas de commande de navigation ; 2^52 refuse un quantum supérieur
au pas sans effets. Les sept parcours positifs testent aussi le maintien après
vol suivi, sans nouvelle commande/recherche. Les anciens cas de capacités,
collision, epochs et ressources gardent leurs refus.

Huit scénarios Windows/D3D11 avec `--following on` passent : forward, roundtrip,
interrupt et edit, pour Ground et Volume. Arrivées/retours sous les tolérances
publiques, vitesse nulle et propriétaire libéré ; interruptions arrêtées loin
du but. Les éditions publient la révision 2, configuration 1:2, puis une nouvelle
demande explicite. Le vol forward maintient réellement jusqu'à 35,55 s simulées,
le retour jusqu'à 71,05 s. Ces durées dépendent du nombre de frames/pas demandé,
pas d'une mesure CPU. Le guide final est fixe ; une interruption peut conserver
une dernière préparation ajustable (`target_changed=yes`), ce qui est correct.

Les deux captures PNG conservées ont été inspectées : géométrie/détour visibles,
corps vert observé, guide de référence explicitement nommé, admission,
préparation, commande et observation séparées dans l'inspecteur. Les paramètres
du formulaire sont repliés : ces captures ne prouvent pas leurs clics. Le backend
D3D11 annonce l'indisponibilité de sa couche debug et utilise le mode normal,
comme dans les captures précédentes ; aucun fallback de navigation.
6 120 032 octets de PPM dérivés ont été supprimés après vérification des chemins,
empreintes et égalité de tous les pixels avec les PNG conservés ; trace dans
l'archive. Pas de copie SDK ou nouvel arbre de build. Clics du formulaire et
profil CPU/FlameGraph du pipeline suivi restent à qualifier avant l'audit T16.

### Formulaire du suivi — T16/D41

L'inspection manuelle à la largeur par défaut (1280x800, panneau 0,27) montrait
Preference et les identités des modèles coupées. Le combo reprend le motif
label au-dessus, largeur disponible entière, identifiant interne stable.
Chaque permission affiche l'identité de modèle sur sa propre ligne. Pas de
nouvelle configuration, agrandissement forcé du panneau ou changement d'algorithme.
S95/W3C WAI, S96/Microsoft ComboBox et S97/FAQ ImGui fondent lisibilité,
association et identité ; ces trois travaux ne prouvent pas l'accessibilité
générale du canvas. Alternative écartée : réduire la police pour masquer le défaut.

[Preuve bornée](evidence/studio-following-ui.zip), 343 464 octets, SHA-256
`ddc565ac1d4c189c42da1c3dd31c82f8fb01c7f1338022dc5f885615cccc5e5e` :
source et binaire identifiés, build/help Windows et quatre captures natives JPEG.
Cinq catégories de gestes : activation/sélection Arrive, saisie numérique d'un
poids invalide et refus sans publication, permissions explicites, publication
du brouillon sans mouvement, puis demandes/exécution/arrivée observée.
Le premier poids mis à zéro refuse et conserve révision 1/corps/horloge.
Après reconstruction, Arrive sans aucune permission de modification du suivi
publie révision 2 puis arrive réellement à (16,0,0), temps 6,5, contrôle libre.
Réautoriser seulement rgn.walk publie révision 3 sans déplacer le corps ; Retour
puis Exécuter arrive à (1,0,0), temps 13, contrôle libre. Les deux vitesses
finales affichées sont nulles. Labels et identités sont maintenant lisibles.

Saisie testée par touches numériques natives ; l'injection Unicode type_text
de l'outil n'a pas modifié ce champ natif, et n'est pas une preuve de collage
ou d'entrée Unicode générale. Aucun clic manuel Volume ou contrôle de toutes
les résolutions n'est annoncé. Les huit scénarios graphiques précédents restent
leur preuve distincte. Le profil CPU/FlameGraph reste à terminer dans T16d.4.

### Profil du pipeline suivi et fin de T16d.4

Le pilote natif `rgn.studio-following profile <ground|volume> <nombre-positif>`
réutilise SceneJourney : scène/provider, catalogue/profil, recherche commune,
préparation des phases, smoothing, guide de référence, admission du suivi,
préparation physique depuis les observations, effets hôtes et arrivée réelle.
Volume ajoute huit ticks de maintien. Suivi explicitement activé, autres valeurs
des JSON compilés. Aucun oracle de clearance propre aux tests dans la charge
mesurée, aucune IO du pilote. Syntaxe, domaine inconnu, zéro, négatif et overflow
refusent. Le compteur de phases compte les préparations distinctes, changed les
cibles réellement modifiées ; ces faits ne sont pas des certificats futurs.

S14/FlameGraph, S98/manuel Linux perf et S99/Google Benchmark sont les trois
fondements indépendants pour piles, collecte bornée, répétitions et compteurs.
Alternatives écartées : chronométrer les seuls validateurs de tests, mélanger
GPU et recherche, comparer au vieux corpus sans suivi, augmenter le disque
jusqu'à obtenir une flamme. Pas de bibliothèque ajoutée ni téléchargement.

Qualification ciblée : cinq following par OS, desktop/help Windows, un profil
par domaine et six refus d'arguments par OS ; cinq catégories Studio ASan/UBSan
Linux et un profil instrumenté par domaine. Kernel installé non instrumenté par
ce target Studio, sans nouvelle campagne des solveurs inchangés.

[Preuve bornée](evidence/studio-following-profile.zip), 685 223 octets, SHA-256
`558ed9c6052aa5f4bfa478e842d0d66b40ec9610415de642172cab69e219fb6f` :
pilotes exacts, logs, configurations/empreintes, mesures, piles, SVG/PNG inspectés.
Linux/GCC 13.3 Debug, perf 6.8.12, FlameGraph épinglé, **64 parcours par domaine**.
Trois temps de processus natifs, hors démarrage WSL :

| Domaine | Temps écoulés (s) | Médiane (s) | Navigation | Physique | Ticks | Phases / modifiées | Pic PMR (octets) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Ground | 12,253420 / 12,764303 / 12,687935 | 12,687935 | 16 396 352 | 62 784 | 8 320 | 384 / 64 | 70 876 |
| Volume | 2,475055 / 2,567431 / 2,503736 | 2,503736 | 7 264 896 | 145 344 | 28 800 | 192 / 128 | 25 280 |

Compteurs identiques entre les trois répétitions, la capture, et leurs multiples
des essais unitaires Windows/Linux. Le pic couvre la ressource PMR comptée de
la scène ET du parcours (profils compris), pas les allocations ordinaires,
métadonnées d'allocateur ou RSS. Le travail de construction de scène est dans le
temps, mais hors des deux compteurs navigation/physique. Les temps CPU enfant
sont conservés distinctement ; aucun débit temps réel dur ou résultat Release.

Capture complète cpu-clock:u **99 Hz, DWARF4096** : 1 280 samples Ground,
poids 12 929 292 800 ns, brut 5 577 632 octets ; 239 samples Volume, poids
2 414 141 390 ns, brut 1 055 288 octets. Les poids inclusifs conservés montrent
prepareMovement sur 88,20 % / 36,82 % et boundCubic sur 65,55 % / 27,20 % pour
Ground/Volume. Ce sont des présences dans les piles échantillonnées, imbriquées,
jamais des parts exclusives à additionner. **97,58 % / 97,91 % du poids contient
un cadre inconnu dans la pile externe**, aucun en feuille : le déroulage est
souvent incomplet. Ne pas attribuer un coût global précis par service depuis
cette capture, ni conclure qu'une fonction sans sample est gratuite. Une future
optimisation d'owner devra améliorer cette attribution et mesurer une charge
comparable. Ici aucune modification d'algorithme ni promesse de gain.

La capture sol initiale à 199 Hz a atteint le plafond perf de 8 Mio, SIGTERM,
sortie incomplète : échec conservé, exclu des preuves positives. Reconfiguration
explicite à 99 Hz, même charge/binaire/sources/kernel vérifiés, sans hausse du
plafond ; les trois timings complets ont été réutilisés. --max-size est un arrêt
approximatif par enregistrement ; RLIMIT_FSIZE 16 Mio borne chaque fichier.
Bruts perf/script temporaires retirés à la sortie, sorties conservées sous 32 Mio,
pas de nouvelle copie SDK/build. Cette qualification clôt **T16d.4 dans ces deux
parcours de développement**, pas toutes les familles de steering, le multi-agent,
toutes dimensions, Minecraft ou la navigation longue distance.
<a id="player-directional-input"></a>

<a id="studio-deviation-recovery"></a>

## Reprise locale après déviation dans Studio — T28e

Dans les parcours Ground et Volume, « Reprendre après déviation »
arme une relance par intention. Le nombre de phases de raccord du
suivi reste une option indépendante. Une impulsion à une jonction
peut déclencher un raccord de la primitive native, sous la même
autorité. Un raccord refusé ou une déviation en cours de phase peut
déclencher le freinage. Tant que le reçu d'interruption est inconnu,
Studio continue de régler la commande en cours.

La relance part de l'état arrêté complet, confirmé dans la même
révision physique. Le builder statique existant compose le nouveau
plan vers la même destination sous les crédits de navigation et de
physique restants. Les données du premier plan sont retirées avant
le nouveau chargement. Le seul état supplémentaire est de taille
O(1). Une nouvelle autorité est engagée après validation du départ.
Une annulation explicite règle l'intention. Une destination choisie
ensuite ouvre un autre épisode. Un refus de couverture après l'arrêt
reste visible comme tel dans l'inspecteur et l'arrivée est confirmée
par l'exécution physique.

En développement, `--scenario recovery --recovery-impulse 0.25`
injecte une impulsion latérale explicite au premier déplacement
observé en cours de phase. La valeur est fournie au lancement.
L'inspecteur indique l'état de la reprise, le nombre de raccords
appliqués et le temps de l'arrêt confirmé. Le scénario borne ses
frames et la capture reste opt-in sous le quota existant.
[Detour, correction locale](https://recastnav.com/classdtPathCorridor.html) ·
[Fraichard et Asama, issue physique](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, réconciliation](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

| Domaine | Perturbation | Crédits navigation | Crédits hôte | Pic PMR du parcours (o) |
| --- | --- | ---: | ---: | ---: |
| Ground | Fin de phase | 356 354 | 1 378 | 67 616 |
| Ground | En cours de phase | 710 547 | 1 397 | 67 616 |
| Volume | Fin de phase | 849 | 332 | 3 512 |
| Volume | En cours de phase | 1 213 | 352 | 3 512 |

Les 20 tests ciblés passent sous Windows et Linux avec les mêmes
compteurs. Les quatre catégories de reprise et de refus passent
sous ASan et UBSan. Le pic PMR exclut la scène construite en amont,
les données hors PMR et le rendu. Les refus couvrent la commande
d'arrêt encore inconnue, l'annulation suivie d'une autre destination
et la perte de couverture du planning après un arrêt physique.
Le nommage des 13 fichiers C++ modifiés et le formatage passent.

Sous Linux Xvfb, le scénario opté arrive en Ground et en Volume
après une impulsion latérale de 0,25 unité de vitesse. Ground
confirme l'arrêt à 0,133 s et arrive en `(16, 0, 0)`. Volume confirme
l'arrêt à 0,113 s et atteint `(14, 4, 4)`. Les deux corps sont libérés.
La capture Volume à 150 frames montre le corps en déplacement,
« Reprise engagée » et le temps de l'arrêt confirmé. Le parcours
Volume arrive dans la fenêtre de validation de 650 frames.
Le [relais régional](#studio-regional-force-handoff) utilise le même
hôte physique dans son banc de développement.

<a id="studio-regional-force-handoff"></a>

### Relais régional dans l'hôte de forces — T28e

Un hôte opt-in possède un permis et l'observation liée au freinage
dans son état de contrôle. La vue de couverture empruntée vérifie les révisions
de fenêtres et les requêtes du monde valident le corps. L'hôte
facture la preuve de freinage à son budget physique existant.

Avant l'avance qui ferme la fenêtre, l'intégrateur évalue son état
terminal. Les tolérances de fermeture sont explicites et le
freinage part de l'état intégré avec son appui et sa vitesse. Les
deux révisions sont contrôlées de nouveau avant la publication.
Le transfert exige l'égalité de l'observation avec l'état du permis.
Un écart à la fermeture requiert donc une nouvelle preuve pour
transférer. Un écart en cours de phase suspend l'intégration nominale
pour conserver l'effet de la perturbation.

La révocation retire l'autorisation de transfert et laisse le
freinage disponible. Si la pose ou la révision physique a changé,
l'hôte revalide un freinage depuis le nouvel état avant de l'appliquer.
L'arrêt est confirmé après décélération et vérification du repos.
Le cache de reçus existant règle les doublons sans réexécution.
Le contrôle de métadonnées coûte O(1) par commande et ne crée
aucune allocation. Les coûts des callbacks, du monde et du modèle
sont séparés. La première composition couvre l'appui continu et
le vol libre sans impulsion terminale. Le couplage avec un permis
coordonné, une retombée ou les entrées joueur reste ouvert.
[Fraichard et Asama, branche de freinage](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[Birrell et Nelson, reçus et réexécution](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf) ·
[Goldberg, arrondis](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html)

Le banc régional de développement emploie `ForceHost` avec les
fenêtres, la recherche et le raffinement du noyau. Il ferme le
port direct après une perturbation, observe le freinage et voit
le corps passer par une autre ancre avant d'arriver à la même
destination. Le nouveau passage se trouve à deux unités latérales
du passage direct. Ce banc consomme 773 crédits de navigation et
169 crédits physiques. Les deux fenêtres de test occupent ensemble
480 octets résidents, et le contrôle opt-in 384 octets sur les deux
OS. Ces mesures excluent le RSS, le rendu et le monde de test.
Les 24 tests ciblés passent sous Windows et Linux, ainsi que les
cinq bancs régionaux sous ASan et UBSan. Formatage et nommage des
trois fichiers C++ modifiés vérifiés.
Ces mesures décrivent le banc de forces initial. Le scénario de
fenêtre reprend son protocole et le même hôte.

<a id="studio-regional-recovery-desktop"></a>

### Détour régional dans la fenêtre — T28e

Le parcours Volume de développement passe par `JourneyControl` et
`NavigationBuilder::refineRegional`. À la frontière, l'impulsion
demandée au lancement perturbe le corps et la scène ferme le port
direct. Le même `ForceHost` règle l'arrêt. Le plan suivant part de
la pose effectivement arrêtée et vise la destination initiale par
un autre port, à deux unités latérales. Le scénario charge au plus
deux fenêtres à la fois et partage les budgets cumulés de navigation
et d'actuation. Un plafond joint insuffisant refuse le départ avant
toute commande. Une annulation pendant le freinage retire l'intention
et laisse le reçu physique se régler.

La vue affiche le passage fermé en gris, le guide de remplacement
en orange, l'arrêt confirmé en violet et le corps observé en vert.
Les captures Windows et Linux montrent l'arrivée en `(6, 4, 4)`
au temps physique 8,0625 s, après un arrêt confirmé à 2,0625 s.
Les deux exécutions libèrent le corps et les fenêtres. Elles
consomment 882 crédits de navigation et 657 crédits hôte. Le pic
des fenêtres est de 480 octets, hors monde, rendu et autres
allocations. La scène est fixe, avec un agent en vol. Les
[bancs de portée Ground et Volume](kernel.md#regional-route-scale)
mesurent séparément les trajets à plus grande échelle.

Les 15 tests ciblés passent sous Windows et Linux, dont les refus
de réglage du lanceur, le transfert, sa révocation, le refus de
freinage, l'écart physique, le détour, l'annulation et le plafond
de mémoire. Les cinq bancs de forces passent aussi sous ASan et
UBSan. Le formatage et le nommage des 13 fichiers C++ touchés
passent. Le template généré est compilé sur les deux systèmes.
[Commandes de reproduction](../tools/test/DEVELOPMENT.md).
[Detour, correction du corridor](https://recastnav.com/classdtPathCorridor.html) ·
[OMPL, validité du mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[Birrell et Nelson, règlement des effets](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

<a id="studio-regional-availability"></a>

### Attente du détail régional puis reprise — T47

`regional-availability` reprend le scénario Volume de détour.
À la fermeture du port direct, le détail de repli manque.
Le pilote expose `missingData`, demande le freinage à l'autorité
engagée et règle son reçu. L'inspecteur distingue le freinage,
l'attente, le recalcul et la reprise. Pendant l'attente, le
corps est libre et arrêté. Studio rend les fenêtres et
suspend l'horloge du déplacement sans accumuler de retard.
Le préfixe visible est borné et la séquence périmée est rendue.

Le fournisseur accepte une publication qui désigne la révision
indisponible exacte. La publication change uniquement la
disponibilité du détail. Le pilote traite le signal après le
reçu d'arrêt, rafraîchit sa vue avec `refreshTopology`, puis
valide le nouveau départ depuis l'observation courante. Le
signal précoce, sa répétition, les révisions périmées et
l'annulation avant le recalcul sont exercés dans le banc.
Un budget épuisé donne `workLimit` avant le chargement.
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

La démonstration desktop publie après 24 images d'attente,
depuis son pilote de scénario. Cette attente ajoute zéro
crédit de navigation et d'hôte, avec zéro octet de fenêtre
résidente. L'arrêt est confirmé à 2,0625 s et l'arrivée
à la destination initiale `(6, 4, 4)`. Le parcours complet
consomme 882 crédits de navigation et 656 crédits hôte,
avec un pic de fenêtres de 480 octets. Les valeurs excluent
le monde, le rendu et la mémoire du pilote.

Les 74 tests ciblés passent sous Windows et Linux. Les quatre
cas T47 passent sous ASan et UBSan. Le desktop D3D11 et Xvfb
confirme l'arrivée pour le scénario immédiat et celui avec attente.
Le formatage et le nommage des treize fichiers C++ modifiés passent.

Le desktop exerce un agent Volume sous physique de Studio.
Le chargement depuis un monde dynamique externe et la
reprise pendant un parcours coordonné à fenêtres glissantes
restent des validations distinctes.

<a id="studio-regional-streaming"></a>

### Streaming régional sur le parcours coordonné

`regional-passage-streaming` utilise la même scène, les mêmes mouvements
et le même signal de disponibilité que `regional-passage-availability`.
Après l'arrêt confirmé, le signal ouvre une demande prioritaire pour le
détail attendu. Un worker persistant construit la géométrie via le même
constructeur Studio et le même index de la scène immuable. Le thread
propriétaire avance le stream natif à chaque frame après ce signal. Après la
publication, la fenêtre emprunte le bail et reprend la préparation depuis
les observations du groupe arrêté. Le temps simulé reste stable pendant
le chargement. L'inspecteur affiche les soumissions, les publications et
les octets du cache. Le résumé du scénario inclut les acquisitions et le travail.

L'exécuteur transfère un travail à la fois dans O(1) contrôle et O(1)
opérations, sans attendre son mutex sur la frame. Le worker dort entre
les requêtes et se termine à la fermeture hors frame. Le scénario
conserve les snapshots de la scène jusqu'à la fin du worker. Sa mémoire
de cache, les crédits du constructeur et de la frame viennent de
`tools/studio/config/regional_passage.json`. La pile et le runtime du
thread appartiennent à l'hôte Studio. Le cas exerce une construction
demandée et la reprise sous un bail. Les contrats natifs exercent les
[révisions concurrentes](navigation.md#regional-streaming-revisions) et la
[prélecture de corridors](navigation.md#regional-frame-streaming).
En comparaison, une file simulée par Studio masquerait l'attente réelle et
une construction pendant la frame fausserait la mesure du propriétaire.
[ISO C++, mutex et transfert synchronisé](https://eel.is/c++draft/thread.mutex.requirements.mutex) ·
[Epic, séparation des tuiles](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh) ·
[LCM, limites par frame](https://lcmnav3d.github.io/settings.html) ·
[Recast, mise à jour incrémentale des tuiles](https://recastnav.com/classdtTileCache.html).

Windows x64 Release, deux passages avec deux corps. Chaque paire confirme
les mêmes arrivées et le même travail physique. L'annulation après soumission
écarte le résultat et récupère sa réserve. Une frame sans crédit ne soumet
rien et conserve le dernier état physique observé.

| Domaine | Arrivée simulée | Détail synchrone (crédits) | Détail propriétaire / worker (crédits) | Pic / retenu cache du worker (octets) |
| --- | ---: | ---: | ---: | ---: |
| Ground | 8 s | 319 371 | 160 586 / 159 026 | 66 360 / 1 784 |
| Volume | 16 s | 881 | 610 / 277 | 66 264 / 896 |

Les 160 octets de contrôle du stream s'ajoutent au cache. Un relevé du banc
observe 2 passages propriétaire, un passage maximal à 14,3 µs au sol et à
10,2 µs en vol, puis une disponibilité en 22,76 et 13,84 ms depuis le signal.
Ces durées incluent la cadence de collecte du banc. Le passage maximal
mesure l'ordonnanceur. La préparation physique de la nouvelle fenêtre est
facturée à la navigation. Les [21 comparaisons natives](navigation.md#regional-frame-streaming)
isolent la latence propriétaire, l'attente et le travail de construction.
Les quatre nouveaux contrats et douze régressions directes passent. Le
desktop Windows termine les quatre combinaisons de domaine et de mode
au pas de 0,125 s dans une limite de 260 frames.
Le formatage et le contrôle de nommage couvrent les sources C++ modifiées.
[Commandes de validation](../tools/test/DEVELOPMENT.md).

<a id="studio-coordinated-regional-force"></a>

## Transfert régional coordonné sous forces — T31a

Le mode explicite `coordinatedRest` associe le contrôle régional
au registre de permis dans `ForceHost`. Le départ et l'arrivée
du transfert Volume sont au repos, sans appui ni impulsion.
Le pas qui ferme la fenêtre vérifie le repos réellement intégré
et réserve le repli sous l'autorité sortante. Le mode direct
garde ses propres conditions d'admission.

L'hôte vérifie la trajectoire issue des forces contre le monde.
Le registre compare ensuite cette trace exacte au maintien
effectivement engagé du pair, à l'aide d'un snapshot complet
des deux corps. Après la preuve continue, il revérifie les
révisions et l'engagement avant de publier les deux permis
dans le même reçu. Les obligations temporelles du registre
s'appliquent aux pas suivants. Chaque pas vérifie aussi la pose
et la vitesse du pair contre son maintien admis. Le registre
emprunte un pointeur de preuve, avec O(1) stockage supplémentaire
et sans copie de population. Le coût de la séparation et de ses subdivisions
est imputé au budget et au plafond de scratch fournis.

Le banc conduit un corps sur deux fenêtres et l'autre sous
un programme de maintien réel. Le transfert aboutit ou, si le
passage est occupé, si l'offre est retirée ou si la couverture
expire, conserve le repli jusqu'à l'arrêt confirmé. Un résultat
inconnu garde les fenêtres et le maintien jusqu'à la lecture
du reçu mis en cache. Le banc injecte aussi un changement de
vitesse du pair à horloge égale et vérifie le refus du pas.
Les deux propriétaires sont libérés au
terme du banc. Le cas nominal consomme 557 crédits de navigation
et 346 crédits hôte, dont 45 pour la soumission du transfert.
Les deux fenêtres occupent 480 octets PMR, hors monde, contrôles
fixes et données de preuve. Le [passage à deux transferts](#studio-regional-passage)
qualifie le contrôleur et son inspection.

Les 15 tests ciblés passent sur Windows et Linux, dont les
quatre régressions du registre. Les trois nouvelles catégories
passent sous ASan et UBSan. Le formatage et le nommage des
quatre fichiers C++ modifiés sont vérifiés.
[Commandes ciblées](../tools/test/DEVELOPMENT.md).
[Hönig et al., exécution observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Fraichard et Asama, repli](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, règlement des effets](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

<a id="studio-regional-passage"></a>

## Deux traversées régionales sous forces dans Studio — T31b

Le scénario Volume prépare deux fenêtres par corps sous un plafond
commun. Le calendrier du noyau vérifie l'approche et la traversée
contre le maintien du pair sur chacun des deux intervalles. La
destination de l'un des corps obstrue le passage de l'autre dans
l'ordre inverse. Le seul ordre viable est orange puis vert sur
la scène configurée. Permuter les deux corps inverse le choix
dans le même contrôleur CPU.

Le pair exécute un maintien sous forces pendant le créneau.
L'offre régionale est publiée au début du trajet de son
propriétaire, après libération du maintien précédent. Le transfert
vérifie la trajectoire réelle comme en T31a et exige les deux
permis. Le créneau suivant attend les reçus de la traversée et du
maintien. Un reçu inconnu garde les quatre fenêtres et les deux
autorités pendant la réconciliation, avec horloge physique fixe.
Le retrait avant effet règle l'arrêt au repos des deux corps.
Un plafond commun insuffisant rend les fenêtres préparées avant
tout effet.

| Scénario desktop | Arrivée orange (s) | Arrivée vert (s) | Crédits navigation | Crédits hôte | Pic des fenêtres (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Nominal | 8 | 16 | 2 578 | 2 372 | 960 |
| Reçu inconnu puis confirmé | 8 | 16 | 2 578 | 2 373 | 960 |
| Retrait avant effet | — | — | 1 386 | 596 | 960 |

Le scénario est fixe et automatique. L'inspecteur présente les
deux poses, l'ordre, les transferts, le maintien protégé, les reçus
inconnus, les arrivées et la résidence. Le pic des fenêtres est
mesuré hors scène, contrôles fixes, calendrier, guides et scratch
de preuve. Le travail hôte comprend les pas et leur admission.
Dans T31, les deux pas étaient appliqués successivement. T32 remplace
cette séquence par la [publication commune](#studio-regional-pair-step).
La qualification T31 couvre le retrait avant transfert et le reçu
inconnu dans ce scénario à deux corps.

Les 17 tests ciblés passent sur Windows et Linux. Les quatre
nouvelles catégories passent sous ASan et UBSan. Le formatage
et le nommage des 16 fichiers C++ touchés sont vérifiés.
Les trois scénarios desktop arrivent à leur issue attendue sur
Windows D3D11 et Linux Xvfb. Une capture à 33 frames confirme le
maintien protégé, le reçu inconnu et les 960 octets toujours
résidents. [Commandes ciblées](../tools/test/DEVELOPMENT.md).
[Silver, recherche coopérative sous horizon](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., exécution observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

<a id="studio-regional-pair-step"></a>

## Pas régional commun du voyageur et du maintien — T32

Le groupe de forces prépare les deux avancées depuis la même
horloge physique. Les durées locales de phase restent propres à
chaque commande. L'offre régionale, le freinage et le témoin de
frontière appartiennent à l'état de l'hôte, copié dans le scratch
de transaction. La couverture, le monde et les preuves du registre
sont empruntés en lecture. La copie du maintien produit
l'observation que vérifie le permis du voyageur. Elle peut inclure
la fin du maintien au même instant que la fin du passage.

Le groupe vérifie les deux corps et recontrôle l'actualité de
leurs commandes avant de publier les deux états, leurs reçus et
la libération du permis. La publication est sérialisée dans
l'hôte Studio. Le transfert à la frontière règle les deux
permis du voyageur au même instant physique, pendant que le pair
reste engagé. Les deux lectures des reçus d'avance sont réservées
dans le grant de travail avant publication. Un reçu inconnu
retient la commande jusqu'à sa réconciliation. La répétition
d'une avance appliquée est refusée par l'observation périmée.

La copie de deux états et leur publication coûtent O(1) temps
et mémoire pour cette paire fixe, en plus des contrôles du
monde et des permis. L'arène de transaction est réutilisée,
sans allocation de secours. Le banc direct utilise 5 648 octets
pour les deux copies, avec 12 crédits pour un pas protégé
nominal et 11 pour la fermeture de la première fenêtre. La scène
Studio réserve le plafond de transaction configuré de 128 Kio.
Les deux ordres du banc conservent 2 578
crédits navigation et 960 octets au pic des fenêtres. Les crédits
hôte passent de 2 372 à 3 140 pour 128 pas physiques communs,
soit six crédits supplémentaires par pas pour les vérifications
et les deux lectures. Les octets de copie et des fenêtres sont
des compteurs distincts. Ils excluent le rendu et le RSS.

Les 31 tests ciblés passent sous Windows et Linux. Trois nouvelles
catégories couvrent le refus à la frontière avec un crédit manquant,
les refus de couverture, collision et quota à la fin du maintien,
et la réconciliation après une avance dont le reçu est inconnu.
Six catégories passent sous ASan et UBSan, avec régressions
du passage et de l'interruption du groupe. Les trois scénarios
desktop atteignent leur issue attendue sur D3D11 et Xvfb. Les
arrivées nominales restent à 8 et 16 secondes. Le retrait à la
frontière ne publie aucune arrivée. Le formatage est conforme.
Les cinq unités de traduction inspectées couvrent les sept
fichiers C++ modifiés sans diagnostic de nommage. Les 277
autres fichiers non analysés sont hors de ce contrôle ciblé.
[Commandes ciblées](../tools/test/DEVELOPMENT.md).

La publication groupée évite de restaurer un corps après un
effet déjà observable et conserve une seule intégration par
commande. Un refus tardif laisse les deux corps et leurs reçus
au dernier pas confirmé. Dans la scène, le conducteur expose
l'échec avec les autorités encore détenues. La sélection et le
règlement d'un repli physique commun en milieu de traversée
restent ouverts. Le mode est borné à deux corps en espace libre,
avec un maintien au repos et des callbacks sérialisés en lecture.
[Herlihy et Wing, point de publication](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Birrell et Nelson, distinction entre effet et reçu](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf) ·
[Hönig et al., dépendances d'exécution](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

<a id="studio-regional-pair-decline"></a>

### Règlement des commandes refusées — T33a

Lorsque la préparation commune échoue, le conducteur règle
ensemble les deux avances avec leurs observations courantes et
leurs séquences. Le groupe vérifie les deux propriétaires avant
de consommer les séquences. Les poses, les horloges et les versions
physiques restent identiques. Les permis et les baux restent actifs.
Les refus sont conservés dans les caches ordinaires de reçus.
Une répétition rend le résultat original et une réconciliation
règle un reçu inconnu. Après le refus confirmé, les deux autorités
peuvent proposer leur interruption suivante.

Les deux crédits réservés avant les propositions paient soit
la remise des deux reçus appliqués, soit le règlement des deux
refus. Il coûte O(1) travail et scratch pour la paire et n'alloue
pas de mémoire. Cette réservation couvre le règlement si le
grant nominal s'épuise pendant la préparation. La séquence
du noyau et celle de l'hôte restent cohérentes, contrairement
à une simulation du refus côté conducteur seul.

Le test refuse un pas après une avance confirmée en mouvement.
Il vérifie le plafond, le rejet d'un remplacement de reçu
appliqué, la répétition du refus, la réconciliation et les deux
interruptions ordonnées. Les 13 tests ciblés passent sur Windows
et Linux. Le nouveau cas passe sous ASan et UBSan. Formatage
conforme et trois fichiers C++ modifiés analysés sans diagnostic
de nommage. Les 293 autres fichiers non analysés sont hors
périmètre de ce contrôle ciblé. Le freinage en cours de
traversée reste à raccorder. [Commandes ciblées](../tools/test/DEVELOPMENT.md).
[Birrell et Nelson, identification de l'effet](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf) ·
[Herlihy et Wing, publication groupée](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Hönig et al., progression liée à l'état observé](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

<a id="studio-regional-pair-stop"></a>

### Freinage physique du voyageur et maintien du pair — T33b

Après le refus ordonné, le groupe prépare le frein du voyageur
et le maintien du pair sur un intervalle physique commun. Les
deux commandes peuvent avoir des temps locaux différents.
Le groupe réutilise le calcul analytique du frein et le chemin
de publication du groupe. La géométrie valide le balayage et
le repos de chacun. Le vérificateur continu contrôle les deux
traces avec la population complète à l'instant de l'arrêt et
les marges de suivi du permis en cours. L'intervalle doit tenir
dans la durée hôte autorisée et avant l'échéance du permis.

Le repli exige un pair au repos dans le même repère et refuse
une dépendance active extérieure à la paire. Avec une population
périmée ou un balayage bloqué, il conserve les deux observations,
reçus et protections. Le freinage valide applique une décélération
finie et confirme le repos des deux corps au même temps. Quand
le reçu du voyageur est inconnu, le bail régional reste engagé
et le registre conserve le permis. Les reçus réconciliés
confirment le repos et le voyageur rend son bail. Le
[raccord T33c](#studio-regional-pair-fallback) règle ensuite
le permis dans le conducteur Studio.

La préparation garde deux copies hôtes et deux vues analytiques,
en O(1) temps et scratch hors vérification du monde et de la
séparation. Le pas d'arrêt consomme 37 crédits hors préparation
de la population et tient dans une arène plafonnée à 8 Kio.
Les 14 tests ciblés passent sur Windows et Linux. Trois catégories
passent sous ASan et UBSan. Le formatage est conforme et le
contrôle de nommage couvre les trois fichiers C++ modifiés
sans diagnostic. Les 293 fichiers non analysés sont hors
du périmètre ciblé. [Commandes ciblées](../tools/test/DEVELOPMENT.md).
[Fraichard et Asama, possibilité physique d'arrêt](https://www.tandfonline.com/doi/abs/10.1163/1568553042674662) ·
[Fox, Burgard et Thrun, admissibilité dynamique](https://rse-lab.cs.washington.edu/abstracts/colli-ieee.abstract.html) ·
[Hönig et al., dépendances d'exécution](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

<a id="studio-regional-pair-fallback"></a>

### Repli régional après refus dans Studio — T33c

Le conducteur réserve 256 crédits sur son plafond physique
avant l'admission, dont cinq pour les reçus et le registre.
Le repli réemploie l'arène de transaction configurée de
128 Kio et vérifie une population fraîche sous ses propres
limites. La publication du freinage enregistre deux séquences
dans le slot actif. Elles protègent les deux corps après
l'effet physique et avant la confirmation des deux reçus.
Le registre recoupe les caches hôtes et les observations
arrêtées confirmées par les autorités avant de libérer le
permis. Il examine P slots en O(P) temps et O(1) scratch
pour cette paire. Le choix conserve une seule exécution
physique, y compris quand le premier résultat est inconnu.

`--scenario regional-passage-brake` épuise le nominal après
le premier pas mobile du passage protégé et retarde un reçu
d'arrêt. Le refus nominal survient à 4,125 s. Les deux corps
confirment leur arrêt à 5,125 s sans arrivée. Le repli coûte
88 crédits avec la préparation du snapshot et le règlement.
Un plafond de cinq crédits dans le banc exerce le refus du
repli et laisse les deux hôtes à 4,125 s avec leur permis et
les fenêtres encore engagés.

Les 27 tests Studio et les quatre contrats de permis passent
sous Windows et Linux. Les trois cas ciblés passent sous ASan
et UBSan côté Studio. La fenêtre s'exécute sous D3D11 et Xvfb.
À 41 images sous Xvfb, l'inspecteur montre le reçu inconnu,
720 octets encore résidents et le maintien protégé. À 48 images,
il montre l'arrêt appliqué et la résidence revenue à zéro, avec
le même temps de 5,125 s. Le formatage est conforme et les huit
unités de traduction contrôlées couvrent les 16 fichiers C++
modifiés sans diagnostic de nommage. Les 278 fichiers non
analysés sont hors périmètre. [Commandes ciblées](../tools/test/DEVELOPMENT.md).

Le cas qualifié est un passage en espace libre avec un pair
au repos et une révision commune. Le coût de l'arène est
un plafond de transaction. La population et les fenêtres
ont leurs propres limites. La perte du résultat et le refus
sont visibles dans l'inspecteur. Le raccord au-delà d'une
paire et la reprise d'un itinéraire restent au backlog.
[Birrell et Nelson, identification des résultats](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf) ·
[Herlihy et Wing, publication commune](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Hönig et al., progression liée aux observations](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

<a id="studio-regional-course"></a>

### Itinéraires de passages coordonnés successifs — T34a

Le conducteur conserve un itinéraire abstrait par corps, choisi
par le registre statique, et résout chaque lien avec
`resolveRegionalStep`. La recherche garde sa requête entre les
tranches d'expansions, sous le même grant cumulatif, jusqu'au
résultat terminal. La topologie et la configuration empruntées
vivent dans le propriétaire du parcours. Le planning ne fait
avancer aucun corps pendant ces tranches.

Le passage courant prépare quatre fenêtres au plus. Les
sources d'ancres sont chargées à la demande et les deux
transferts reprennent le calendrier et l'hôte de forces
existants. Après les reçus des deux arrivées intermédiaires,
les exécutions et candidats sont retirés avant le passage
suivant. Les fenêtres ont des identités distinctes dans la
route, et les versions des permis et propriétaires progressent.
Les plafonds de mémoire et les budgets du trajet sont conservés.
Le calendrier suivant part de l'heure réellement observée.

Le corpus entrecroise deux voies et translate le motif à chaque
passage. Les réglages vérifient les raccords canoniques entre
motifs. Le graphe déclaré fait un calcul O(1) par lookup, sans
charger de géométrie. Les deux résumés copiés occupent O(R)
octets pour R passages, sous les plafonds du profil. Les fenêtres,
les quatre candidats et les vues de rendu courantes restent O(1).
Le scratch de transaction est une arène réutilisée sous plafond.

| Passages | Pic des fenêtres (o) | Résumés des deux routes (o) | Plafond de transaction (o) | Crédits navigation | Crédits hôte |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 960 | 320 | 131 072 | 5 040 | 6 330 |
| 8, avec un reçu retardé | 960 | 1 088 | 131 072 | 20 130 | 25 279 |

Le reçu inconnu du deuxième passage conserve le préfixe
confirmé et les nouvelles fenêtres jusqu'à réconciliation.
Le plafond de 600 octets du banc refuse le départ à deux
corps pour les deux longueurs et rend les fenêtres préparées.
Un repli depuis le deuxième passage confirme un arrêt physique
en conservant le préfixe, sans annoncer la destination finale.

La scène partage un Volume Studio déjà résident. Ces compteurs
mesurent les sources d'ancres et la préparation du passage,
hors scène, RSS, records temporaires de recherche et allocateur.
Le plafond de transaction ne mesure pas son pic utilisé.
Le chargement partagé de T29 est raccordé dans le
[lot T34b](#studio-regional-native-course) ci-dessous. Les
mesures d'ancres restent ici comme référence historique.

Les 27 tests Studio et les trois régressions de résidence
native passent sur Windows et Linux. Les quatre catégories
ciblées passent sous ASan et UBSan. Le scénario d'un seul
passage arrive toujours à 8 et 16 secondes dans les fenêtres
D3D11 et Xvfb. Le formatage est conforme. Les trois unités
de traduction auditées couvrent les cinq fichiers C++ modifiés
sans diagnostic de nommage. Les 288 autres fichiers non
analysés sont hors périmètre. [Commandes ciblées](../tools/test/DEVELOPMENT.md).

[Silver, calcul sous horizon](https://ocs.aaai.org/Papers/AIIDE/2005/AIIDE05-020.pdf) ·
[Li et al., fenêtre glissante](https://arxiv.org/abs/2005.07371) ·
[Hönig et al., progression observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

<a id="studio-regional-native-course"></a>

### Détail Volume natif partagé dans les passages successifs — T34b

Le conducteur conserve le même itinéraire abstrait, le calendrier et les
autorités de mouvement. Les segments locaux sont désormais résolus dans les
sources Volume natives ; les liens entre régions gardent leurs ports déclarés.
Chaque région construit un octree depuis les solides fermés de la scène.
Les deux corps partagent ce volume immuable et ont chacun leur source de
mouvement, leurs ancres et leurs permissions. Deux références faibles indexent
les régions courante et suivante en O(1). Les fenêtres gardent les références
fortes et un emplacement emprunté refuse son remplacement. Les entrées expirées
sont retirées au règlement, sans cache fort qui prolongerait la résidence.

Le quota PMR du détail et ceux des fenêtres s'adossent au même quota régional.
Le pic combiné est relevé pendant les allocations, il ne correspond pas à la
somme de pics pris à des instants différents. Le détail compte les octets PMR
des volumes et des baux correspondants. Le total comprend aussi les sources
et la construction temporaire sous ces ressources. Le RSS, les contrôles
hors PMR, le rendu, l'oracle physique hôte et les records du solveur ne sont
pas inclus. Les résumés sont mesurés à part, ainsi que le plafond de l'arène
de transaction (131 072 octets dans ce banc). Les octrees de navigation sont
construits à la demande par le banc de développement ; l'hôte Studio garde
sa scène complète pour le rendu et la validation physique.

Le corpus conserve une géométrie locale identique aux frontières des tuiles,
y compris à la dernière. Les compteurs de détail isolent la construction
native ; ils sont déjà compris dans les crédits de navigation.

| Passages | Pic fenêtres (o) | Pic détail (o) | Pic régional (o) | Résumés (o) | Constructions / réutilisations | Crédits détail | Crédits navigation | Crédits hôte |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 768 | 840 | 1 264 | 320 | 4 / 8 | 2 148 | 7 800 | 7 358 |
| 8 | 768 | 840 | 1 264 | 1 088 | 16 / 32 | 18 672 | 42 114 | 41 907 |

Le transfert à reçu inconnu du deuxième passage conserve les mêmes octets et
le préfixe confirmé. Un arrêt réglé rend toutes les régions et fenêtres. Un
repli refusé conserve la protection et le détail associé au dernier état.
Le banc exerce aussi les plafonds de détail, de fenêtres et du total avant
effet, ainsi que le refus de remplacer un slot emprunté. Les tests contrôlent
le partage du même objet natif, la restitution au dernier emprunteur et la
réutilisation du slot pour une autre région.

Cette tranche mesure deux corps et des traversées Volume déterministes. Elle
ne généralise pas le conducteur Studio à Ground ni à une population arbitraire.
La classification d'une cellule parcourt encore les B boîtes hôtes en O(B) ;
la résidence reste bornée sur ce corpus, mais les crédits ne croissent pas
seulement avec le nombre de tuiles. Une copie du volume par corps ou un cache
fort persistant auraient rendu ce partage ou cette restitution impossibles à
mesurer. La séparation des requêtes et des données et le partage temporaire
s'appuient sur [Detour](https://recastnav.com/classdtNavMeshQuery.html),
[OpenVDB](https://www.openvdb.org/documentation/doxygen/overview.html) et
[le contrat C++ des références faibles](https://eel.is/c++draft/util.smartptr.weak).

T34 est qualifiée dans ce périmètre : 34 tests Studio et 8 contrôles noyau
passent par OS (Windows et Linux), dont les régressions Ground/Volume de T29.
Le consommateur du SDK installé passe sur les deux OS. Six cas Studio sont
rejoués avec ASan et UBSan sur le modèle hôte sous Linux. Les deux exécutions
desktop Xvfb observent les arrivées à 8 et 16 s ou l'arrêt à 5,125 s et la
restitution des baux. Formatage épinglé et nommage des 46 fichiers C++ modifiés
vérifiés via 36 unités de traduction Linux ; aucun fichier modifié hors
couverture, les autres unités ne font pas partie de l'audit. Voir les
[commandes ciblées](../tools/test/DEVELOPMENT.md).

<a id="studio-regional-box-index"></a>

### Filtrage partagé des solides du parcours régional — T35

Le parcours Volume construit une hiérarchie AABB statique sur les solides
immuables de la scène. Le classificateur de cellules et les deux mondes
physiques empruntent ce même index. La construction précède la sélection
des routes et consomme le grant de navigation. Un refus de construction
ne publie aucun index partiel et précède tout chargement ou effet physique.
Le quota PMR de l'index est configuré séparément des fenêtres régionales.
L'index reste associé au parcours jusqu'à sa destruction.

La construction par médianes prend en moyenne O(B log B) opérations pour
B boîtes et réserve O(B) octets PMR pour les nœuds et les indices. Elle
utilise O(log B) niveaux de récursion. Un groupe de quatre boîtes au plus
reste en parcours direct sans allocation. L'index emprunte les boîtes
originales. Le parcours linéarisé coûte O(V+K) pour V nœuds visités et K
boîtes testées, avec O(1) scratch. Le pire cas reste O(B), notamment pour
des enveloppes qui se recouvrent. Chaque visite débite le grant courant.
La suppression d'un sous-arbre repose sur la disjonction de deux boîtes
fermées. Les décisions d'inclusion, de couverture et de collision gardent
leurs prédicats exacts.

Le filtrage par tuile couvre les cellules du volume. Un balayage peut
aussi atteindre des solides au-delà de la tuile. L'index immuable donne
aux deux consommateurs accès aux mêmes solides pour toute la durée du parcours.
[PBRT, partition et hiérarchie linéarisée](https://pbr-book.org/4ed/Primitives_and_Intersection_Acceleration/Bounding_Volume_Hierarchies) ·
[CGAL, index AABB statique](https://doc.cgal.org/latest/AABB_tree/index.html) ·
[Box2D, filtrage de balayage](https://box2d.org/documentation/group__tree.html)

Les deux longueurs sont rejouées avec les mêmes arrivées et le même motif
local. Les 32 boîtes ajoutées sont hors des tuiles et des balayages. Le
coût de l'index est compris dans la colonne navigation. Les octets de
l'index représentent son pic PMR, égal à sa résidence dans ce corpus.

| Passages | Boîtes ajoutées | Crédits détail avant → après | Navigation avant → après | Hôte avant → après | Index (octets) | Construction (crédits) |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 0 | 2 148 → 2 148 | 7 800 → 7 800 | 7 358 → 7 358 | 0 | 0 |
| 2 | 32 | 15 588 → 4 894 | 22 392 → 11 317 | 24 475 → 8 600 | 2 512 | 572 |
| 8 | 0 | 18 672 → 9 615 | 42 114 → 31 972 | 41 906 → 25 266 | 576 | 67 |
| 8 | 32 | 72 432 → 17 078 | 100 482 → 40 876 | 109 039 → 32 811 | 2 560 | 750 |

Le pic régional reste de 1 264 octets PMR, auxquels s'ajoute l'index.
Le compteur exclut la scène, l'allocateur, la pile et le RSS. Ce lot
concerne un parcours Volume Studio avec une scène hôte résidente. Une
source de solides chargée depuis un monde dynamique relève de l'hôte.

Les 41 tests ciblés passent par OS sur Windows et Linux, avec les mêmes
compteurs. Six cas passent sous ASan et UBSan côté modèle Studio Linux.
Le scénario desktop Xvfb observe les arrivées à 8 et 16 secondes. Les
tests couvrent les contacts de frontière, les solides imbriqués, les
balayages, le refus de construction avant effet, le reçu inconnu et le
repli. Le formatage épinglé et le nommage des 11 fichiers C++ modifiés
passent, via six unités Linux. Les autres unités sont hors périmètre.
[Commandes ciblées](../tools/test/DEVELOPMENT.md).

Les profils avant et après utilisent 24 invocations de `course-residence`
sous WSL Debug, avec `cpu-clock:u` à 199 Hz, DWARF 4 096 octets et
`--max-size=8M -B -N`. Les SVG locaux `baseline.svg` et `indexed.svg`,
dans `build/gradle/validation/regional-detail-t35`, occupent 190 662 et
153 938 octets. Le poids inclusif des piles `ForceHost` passe de 34,3 %
à 28,7 %, celui de `PassageMap::load` de 2,4 % à 1,5 %. Les démarrages,
les deux longueurs et les piles tronquées limitent la comparaison à un
diagnostic des postes CPU. Les gains chiffrés du tableau portent sur les
crédits de travail et les deux densités de géométrie.

## Pilotage directionnel relatif à la caméra — T27a

Pour U23, `PlanarPlayerInput` prend la direction monde et la vue
effective d'un corps. La vue doit correspondre à l'identité du
corps, à la révision de la source et à la version de son observation.
La verticale déclarée définit le plan. Le seuil planaire est une
fraction sans unité de la longueur du vecteur. Les directions
normalisées sont classées par produit scalaire, en mode cardinal ou
avec diagonales. Dans la tolérance de départage, l'ordre est avant,
droite, arrière, gauche, puis les quatre diagonales dans cet ordre
de rotation. Les touches sont quatre identifiants distincts définis
par l'hôte. Une sélection ne vaut que pour un intervalle.
[Microsoft, Move-look](https://learn.microsoft.com/en-us/windows/uwp/gaming/tutorial--adding-move-look-controls-to-your-directx-game) ·
[Godot, vecteur d'actions](https://docs.godotengine.org/en/stable/classes/class_input.html#class-input-method-get-vector) ·
[Fabric, associations de touches](https://docs.fabricmc.net/develop/key-mappings)

Le raccord opt-in de `ForceHost` décode les touches en un axe de
déplacement, puis intègre depuis le corps courant. La phase préparée
fournit l'accélération longitudinale signée et le freinage. La
tolérance d'axe est un sinus d'angle maximal. Au-delà de cette
tolérance ou si la vue manque, l'intervalle est refusé avant effet.
Le monde valide le balayage du corps réellement produit. Le reçu
peut révéler un écart avec le guide, auquel l'autorité existante
répond par le chemin d'interruption. Un filtre de touches sans
influence sur le corps, une correction finale de pose et une
seconde autorité auraient masqué les écarts observables.
[OMPL, validation du mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[MoveIt, suivi de l'exécution](https://moveit.picknik.ai/main/api/html/classtrajectory__execution__manager_1_1TrajectoryExecutionManager.html) ·
[Paper, entrées reçues](https://jd.papermc.io/paper/26.1.2/org/bukkit/event/player/PlayerInputEvent.html)

Le cas d'arrivée parcourt 2 unités de scène en 16 intervalles de
0,125 s. Z, Q, Z+D et S se succèdent selon le cap, avec une vitesse
finale nulle à la tolérance du banc, une autorité libérée et des
reçus rejouables sans effet supplémentaire. Les autres catégories
couvrent les directions et remappages, les observations invalides,
le freinage après refus, et l'écart physique produit par une touche
quantifiée. Un obstacle placé en dehors du guide bloque ce dernier
balayage avant tout mouvement.

Les cinq nouvelles catégories et sept régressions directes passent
sous Windows et Linux. Les cinq catégories passent aussi sous
ASan/UBSan Linux. Le formatage et le nommage ciblés sont conformes.

Ce modèle d'entraînement couvre les phases longitudinales sur
support horizontal continu. Les liens avec impulsion, les phases
aériennes et la coordination exigent leur propre réalisation.
Le banc est un test du modèle Studio. La politique de regard et le
pilotage d'un client Minecraft restent ouverts.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="anticipatory-player-gaze"></a>

## Regard anticipé sur les passages exigeants — T27b

Le profil hôte choisit les passages selon la longueur entre les
extrémités et la sémantique de contact de chaque phase préparée.
Les repères proviennent de ses extrémités sur support, après le
lissage. Le plan porte sa révision de monde et le propriétaire
doit correspondre à l'exécution affichée. Un changement de guide,
une interruption ou une arrivée retire le repère actif.
Les transitions de caméra dépendent ainsi du temps vers le passage
et du contact attendu. Une direction calée en permanence sur le
déplacement supprimerait le regard libre.
[Matthis et al., adaptation au terrain](https://pmc.ncbi.nlm.nih.gov/articles/PMC5937949/) ·
[Patla et Vickers, appuis imposés](https://pubmed.ncbi.nlm.nih.gov/12478404/) ·
[Diaz et al., approche d'un obstacle](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0192044)

Le bloc `gaze` de `config/journey.json` règle la distance minimale
du passage, l'horizon d'approche et l'avance de la réception en
secondes. Il fixe la hauteur d'œil en unités de scène, les vitesses
de rotation en radians par seconde, l'élévation maximale en radians
et le nombre maximal de passages. Le catalogue examine le guide
borné à sa préparation, puis le repère se sélectionne sans
allocation par recherche binaire. Un dépassement affiche
« Repères du regard indisponibles » et laisse la caméra au regard
libre. Le trajet physique garde ses propres quotas et reçus.

La case **Vue joueur** et `--player-view on` utilisent la position
observée avec la hauteur d'œil configurée. Le panneau **Caméra**
règle la direction libre. Hors passage exigeant, les angles
reviennent vers cette direction selon les mêmes limites de
rotation. En vue subjective, le rendu omet la hitbox du corps
piloté pour dégager le champ visuel.

Les quatre cas dédiés et huit régressions passent sur Windows et
Linux. Les quatre cas passent sous ASan/UBSan Linux. Le parcours
Ground saute et se réceptionne avec un seul propriétaire. Le
parcours mixte aborde le départ et la réception sur ses jonctions
sol–vol. Les essais couvrent aussi le passage de la coupure
angulaire, les observations de fin, l'interruption et le quota.
Les captures Linux sous Xvfb montrent le regard libre à 0,800 s,
puis la réception à 2,300 s avec 1,200 s avant le contact prévu.
Le formatage et le nommage des unités et en-têtes touchés passent.
Le banc exerce la caméra de Studio avec la locomotion existante.
La réalisation d'un saut par les touches du client Minecraft reste
à qualifier. Les limites angulaires peuvent retarder l'orientation
si le temps disponible est court. Le regard est une consigne
de présentation et ne constitue pas une preuve d'admission.
[Portée des essais](../tools/test/DEVELOPMENT.md)

<a id="mixed-force-host"></a>

## Hôte physique de Studio pour contacts mixtes — T18g/D82

L'hôte `ForceHost` peut exécuter une séquence autorisée qui quitte un
support, traverse l'espace libre et se pose sur un autre support. Il garde
un seul corps, le même intégrateur et la même autorité. `SceneWorld`
vérifie les supports déclarés contre les contacts réels. Le plan de
référence horizontal borne le corps pendant toute la trajectoire, avec
une tolérance de couverture explicite. Les obstacles restent vérifiés avec
la forme entière, pour les candidats et pour les traces intégrées.

En cas d'interruption, l'hôte freine sous gravité en vol libre, puis
compense la gravité au repos. Une réception déjà engagée continue tant que
le corps est en l'air. L'arrêt sur support vérifie la couverture du
freinage, puis relâche l'autorité au repos. Une révision périmée, un budget
épuisé ou un balayage refusé maintiennent le dernier état publié. Le reçu
d'arrêt reste en attente tant que l'arrêt physique n'est pas observé.
La gravité du régime mixte est verticale et descendante. Le contrôle mixte
de groupe reste une capacité séparée.

Un intégrateur par régime dupliquerait les vérifications et la transition
de l'état observé. Des parcours indépendants sépareraient la propriété du
corps au changement de représentation. L'hôte utilise les contacts de la
phase et l'état observé pour choisir la continuation, le freinage ou le
maintien. [LaValle, transitions hybrides](https://lavalle.pl/planning/ch7.pdf),
[MuJoCo, contacts et forces](https://mujoco.readthedocs.io/en/stable/computation/index.html),
[Box2D, observations après le pas physique](https://box2d.org/documentation/md_simulation.html),
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html).

Les deux tests de contact aux extrémités coûtent **O(P)** crédits pour P
plateformes. La couverture du plan réutilise la subdivision bornée de
l'enveloppe. Pour une profondeur D, elle effectue au plus **O(2^D)**
requêtes de bornes et conserve **O(D)** intervalles temporaires. Le régime
utilise **O(1)** état supplémentaire dans l'actuateur. Les balayages du
corps, modèles et callbacks gardent leurs propres coûts et quotas.

Le corpus commande cinq phases déclarées et observe le corps huit secondes
simulées. Il vérifie l'arrêt au sol, le freinage et le maintien en vol, la
fin de réception, ainsi que les refus de collision, de contact, de
gravité, de révision et de budget. Le raccord aux providers dans `PreviewScene`
et `SceneJourney`, ainsi que la qualification de la fenêtre mixte, restent
dans T18g. Voir la [portée des tests](../tools/test/DEVELOPMENT.md).

Les trois catégories mixtes et onze régressions directes passent sur
Windows et Linux. Les trois cas mixtes, les parcours au sol et
l'interruption en vol passent sous ASan/UBSan Linux. Le format et le
nommage ont été vérifiés sur l'hôte et le corpus concernés.

<a id="studio-mixed-journey"></a>

## Trajet Ground–Volume dans la fenêtre Studio — T18g/D83

`config/mixed.json` définit deux plateformes, un obstacle, un volume connu
et deux ports. Chaque port fournit une pose sur support, une pose en vol
et une vitesse de départ. La scène construit les deux providers avec le
même crédit et les mêmes boîtes locales. Le Volume conserve ses limites
propres et peut couvrir une partie du monde physique. Le sampler Ground
écarte les sommets d'obstacle au-delà de la précision du raster des supports.

La requête possède ses sources et ses deux liens jusqu'à la fin de la
recherche. Elle consomme les modèles résolus du profil, puis transmet
au builder avancé les réglages de navigation. Le planificateur conserve
le même contrôle de mouvement pour les arcs du sol, du vol et des
transferts. Les modèles nécessaires aux commandes vivent dans la séquence
préparée et restent utilisables après la retraite des sources. Les vues
séparées par scène risqueraient de diverger à l'édition. Les liens par
proximité perdraient les contacts et vitesses déclarés. La composition suit
les états de mode et les liens explicites, avec une validation physique
distincte de la topologie. [LaValle, modes](https://lavalle.pl/planning/ch7.pdf),
[Detour, liens hôtes](https://recastnav.com/structdtOffMeshConnection.html),
[OMPL, validation des mouvements](https://ompl.kavrakilab.org/stateValidation.html).

La composition retient **O(1)** métadonnées et deux liens en plus des
ressources des deux sources. La génération et la recherche consomment un
budget cumulatif. Les limites du raster, du Volume et de la recherche
continuent d'encadrer leurs propres données. L'édition construit les deux
providers candidats, puis attend la fin physique de la commande en cours
avant de publier leur révision commune. Elle ne redémarre pas le trajet.
Un arrêt qui maintient le corps en l'air garde la scène physique d'origine.

Sous Windows, le binaire `rgn.studio.exe --domain mixed` lance la scène
dans la fenêtre habituelle. Le lanceur PowerShell fournit la même entrée.

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','mixed'
```

Les quatre scénarios graphiques vérifiés
couvrent l'arrivée en 8 s simulées, l'aller-retour en 16 s, l'interruption
avec maintien en vol et l'édition demandée pendant la réception. Le
trajet aller utilise cinq phases, 39 070 crédits de navigation et 12 044
crédits physiques dans cette configuration. Après publication de la
révision 2, l'action de replanification rejoint la destination sur support.
Les captures de validation montrent le trajet, le corps observé et l'état
de l'autorité dans l'inspecteur.

Les trois cas mixtes et douze régressions directes passent sur Windows
et Linux. Les trois cas et deux régressions passent sous ASan/UBSan Linux.
Le contrôle automatisé de nommage couvre les quatre unités du modèle et
leurs headers. `main.cpp`, `view.cpp`, `viewport.cpp` et `scenario.h` sont
hors de cette base Linux. Leur compilation et les captures Windows
couvrent le chemin graphique. Voir la [portée des tests](../tools/test/DEVELOPMENT.md).

La première scène D83 planifie depuis un support. La [reprise aérienne](#studio-mixed-resume)
étend ce parcours. Le [lissage des tronçons](#studio-mixed-smoothing) permet
de modifier le guide individuel entre les ports.

<a id="studio-mixed-smoothing"></a>

### Chaîne de lissage d'un trajet mixte — T81

Dans l'édition d'un trajet individuel sol–vol–sol, la configuration du
lissage sélectionne les passes dans l'ordre et leurs modèles autorisés.
Les phases du modèle réservé aux transferts restent intactes. Leurs
jonctions fixes sont liées à la révision du guide et remappées entre les
passes par le registre natif. Les modèles continuent de vérifier le corps,
les contacts et le coût. Le découpage en plans indépendants introduirait
des ruptures d'état et d'autorité. [Pivtoraiko et al., continuité des primitives](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[Ratliff et al., lissage sous contraintes](https://personalrobotics.cs.washington.edu/publications/ratliff2009chomp.pdf) ·
[LaValle, validation des mouvements](https://lavalle.pl/planning/ch5.pdf)

Studio repère les transferts en O(P+M) pour P phases et M modèles
résolus, en plus de la résolution des K permissions en O(K×M).
Le tableau des jonctions est borné par les deux ports et le balayage
des phases est débité du budget de navigation. Le noyau conserve
ses quotas de validation et de stockage. Si le lissage est refusé
et le guide initial reste valide, le guide attend **Lire** ou
**Avancer** avant son admission, sous le crédit restant. Une
publication de scène le retire. Le pilote de scénarios ne
l'admet pas automatiquement.

Sur le banc avec détour aérien, gradient projeté puis Catmull–Rom
effectuent deux remodelages sur quatorze phases. Les échantillons
des transferts et du sol restent identiques au guide canonique.
La commande conserve une seule autorité jusqu'à l'arrivée sur
support, avec la même durée que le guide initial. Un résidu de
vitesse normale issu de l'intégration révélait un refus de
réception au plan exact. L'actuateur règle cette vitesse seulement
sur l'appui observé, avec les limites existantes de vitesse et
d'impulsion. Les positions et vitesses tangentielles restent
mesurées. [Baraff, contact et non-pénétration](https://www.cs.cmu.edu/~baraff/sigcourse/notesd2.pdf) ·
[Catto, contraintes de contact](https://box2d.org/files/ErinCatto_IterativeDynamicsSlides_GDC2005.pdf) ·
[MuJoCo, modèle de contact](https://mujoco.readthedocs.io/en/stable/computation/#contact)

Le [lissage avant calendrier coordonné](#studio-coordinated-mixed-smoothing)
utilise la même préparation.
Le [suivi des tronçons mixtes](#studio-mixed-following) utilise le guide
issu du lissage quand il est admis. Les 28 tests ciblés de T81
passent sous Windows et Linux x64, et les trois nouvelles catégories
passent sous ASan et UBSan Linux. Le contrôle clang-tidy des quatre
unités concernées couvre aussi les headers modifiés, sans diagnostic.
[Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="studio-mixed-following"></a>

### Suivi physique entre les ports d'un trajet mixte — T82

Le profil peut autoriser les modèles du sol ou du vol pour le suivi
actif d'un guide individuel. La préparation repère les jonctions de
transfert dans le guide admis, après lissage éventuel. L'anticipation
s'arrête au plus tard au prochain raccord fixe. Une vitesse proposée doit permettre
de préparer les deux phases adjacentes sous leurs contraintes
physiques et de coût. Les transferts conservent leurs états imposés et
leurs reçus restent dans le même protocole d'exécution.
[Reynolds, suivi et locomotion](https://www.red3d.com/cwr/steer/gdc99/) ·
[Pivtoraiko et al., continuité des raccords](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, validation de segments](https://lavalle.pl/planning/ch5.pdf)

Le même balayage repère les ports pour chaque consommateur. Il coûte
O(M+P) pour M modèles et P phases, débite P crédits et utilise un tableau
fixe. Le suivi construit sa politique sur la révision finale. La source
mixte reçoit une copie de la configuration résolue qui omet la sélection
de mouvements déjà consommée. Le tableau immuable de poids et la provenance
de navigation sont partagés. Une nouvelle résolution dupliquerait les poids
et leurs limites de stockage. La projection conserve les contrôles de la
source avancée et copie uniquement les valeurs possédées de navigation.
[Parnas, responsabilités des modules](https://prl.khoury.northeastern.edu/img/p-tr-1971.pdf) ·
[C++, propriété partagée](https://eel.is/c++draft/util.smartptr.shared) ·
[Pivtoraiko et al., transitions de la source](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf)

Le profil refuse une permission sur les transferts. Une publication de
scène retire le guide et la politique avant toute nouvelle admission.
Sur le détour à 14 phases, la préférence modifie neuf vitesses de
jonction en vol, avec ou sans lissage. Les deux parcours atteignent
l'appui final après 26 secondes simulées sous une seule autorité.
Un plafond de coût incompatible avec le premier arc de vol donne
un arrêt observé en l'air après le décollage, sous la même autorité
jusqu'à sa libération. Un quota de politique nul refuse avant commande.
Le suivi sous calendrier coordonné relève d'une qualification distincte.
La [reprise mixte T83](#studio-mixed-automatic-recovery) compose le
raccord local et le freinage avec ce suivi. Les 28 tests Studio passent
sur Windows et Linux x64, dont quatre nouveaux cas rejoués sous ASan
et UBSan Linux. Les dix tests natifs ciblés passent sur les deux
plateformes après alignement du sol du banc de composition avec le
bas du corps. Le contrôle du nommage couvre les unités modifiées
et l'API projetée. [Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="studio-mixed-automatic-recovery"></a>

### Reprise après déviation sur un trajet mixte — T83

Le profil fixe le nombre de phases de raccord et peut autoriser un
nouveau plan après arrêt. Au raccord, la politique native utilise
l'état observé, les modèles autorisés et les jonctions fixes du guide.
Le raccord conserve l'identité d'exécution et ne saute pas un port.
Un écart qui dépasse ce raccord entraîne un freinage. La recherche
jointe ne repart que depuis le reçu d'arrêt confirmé par l'observation
dans la scène. L'annulation et les limites des crédits s'appliquent à
cette même intention, qui autorise au plus une relance automatique.
Une demande explicite depuis le vol conserve
le crédit de maintien pendant le calcul et ouvre son nouveau crédit à
l'admission. La relance automatique conserve les deux crédits cumulés.
[Brock et Khatib, réparation locale](https://ai.stanford.edu/manips/publications/pdfs/Brock_1999_ISER.pdf) ·
[Fox, Burgard et Thrun, arrêt réalisable](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance) ·
[Koenig et Likhachev, replanification depuis l'état courant](https://publications.ri.cmu.edu/d-lite)

Pendant une réception, l'actuateur compare l'observation à la
descente effectivement intégrée. Une interruption nominale peut
achever cette descente. Si le corps a dévié, le freinage vérifie son
propre balayage depuis la pose et la vitesse observées. Une évaluation
du polynôme coûte O(1) en temps et en mémoire, hors validation du
balayage et coût du freinage. Poursuivre l'ancienne intégration
après une impulsion effacerait l'écart. Un freinage systématique
écarterait une réception dont la trajectoire reste valide.
[LaValle, validation d'un segment complet](https://lavalle.pl/planning/ch5.pdf)

Le banc couvre cinq catégories. Un raccord en vol préserve le port et
l'autorité. Une impulsion en milieu de vol entraîne un arrêt et une
relance, avec les deux compteurs de travail monotones. Une réception
perturbée freine avant de préparer un nouvel appui. L'annulation pendant
le freinage libère l'autorité sans nouveau plan. L'indisponibilité de
géométrie ou l'épuisement du crédit de navigation au départ observé
préserve la pose et le maintien sous le crédit physique restant.

Le scénario graphique individuel confirme l'arrêt à 3,274 s et l'arrivée
sur appui à 8,274 s simulées sous Windows et Linux x64. Les 36 régressions
ciblées passent sur les deux plateformes. Les cinq catégories de reprise passent sous
ASan et UBSan Linux. Clang-tidy couvre les unités et les en-têtes
modifiés sans diagnostic. [Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="studio-mixed-group-transactions"></a>

### Jonctions physiques du groupe mixte — T80

L'assembleur Studio du trajet mixte joint les sources Ground et
Volume et les ports déclarés. Le plan possède ce graphe et ses
enfants. Un bloc de contrôle sous le même allocateur suffit, en
plus des budgets propres aux sources et à la recherche. Le pilote
individuel et le banc de groupe utilisent le même assemblage.

`ForceGroup` accepte les transitions locales nominales d'un groupe
dont les membres partagent l'horloge et la durée de la phase. Il
vérifie les traces physiques préparées sur les copies des hôtes
avec les observations de la jonction. Chaque corps garde son
autorité jusqu'à la fin commune. Le premier banc de transaction
a vérifié un port sans appui, un croisement dangereux et l'absence
d'effet partiel si la population ou le quota d'une jonction manque.
Le calendrier de `CoordinatedJourney` utilise un créneau de la durée
totale du trajet. Le calendrier contrôle chaque phase avec ses
durées et modèles préparés. Le pilote admet les phases réelles
à leur jonction sous les mêmes autorités. Un reçu différé bloque
la suite du créneau. Les compagnons restent à leur pose avec le
modèle de maintien qui correspond à leur contact. Un arrêt demandé
se règle à la frontière finale certifiée du trajet.
[Phillips et Likhachev, transitions et maintiens sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Pivtoraiko, Knepper et Kelly, continuité des primitives](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, vérification de trajectoire](https://lavalle.pl/planning/ch5.pdf)

Le desktop accepte `--domain mixed --coordination on`. Le profil
de démonstration maintient le second corps sur son appui. Le
créneau mixte qualifié dans T80 couvre un trajet mobile et des maintiens,
avec arrivée ou arrêt à sa frontière finale. Les fenêtres
glissantes, l'édition coordonnée et le freinage anticipé en vol
restent des capacités à qualifier séparément.

T80 est qualifiée dans ce périmètre. Les 18 tests ciblés passent
sur Windows et Linux x64. Les cinq cas mixtes passent aussi sous
ASan et UBSan sur Linux. L'aller-retour graphique de 360 images
confirme les deux reçus finaux et les deux poses sans propriétaire
à 16 secondes simulées. Windows utilise D3D11 sans sa couche de
débogage. Linux utilise Xvfb et Mesa. Le banc vérifie aussi le
maintien en vol, le reçu différé et l'arrêt à la frontière finale.

<a id="studio-coordinated-mixed-smoothing"></a>

### Lissage du guide avant calendrier mixte — T84

Le lissage du trajet individuel et celui du groupe partagent la
préparation des permissions, les jonctions fixes et le registre
natif. Le groupe transforme le guide du corps mobile avant de
transférer la séquence au calendrier. Les maintiens des compagnons
sont préparés sur les phases finales, et la séparation est vérifiée
sur ces balayages et durées. Le lissage conserve les états complets
et les durées des ports. Appliquer les passes après le calendrier
pourrait invalider sa preuve malgré des extrémités inchangées.
[Ratliff et al., lissage sous contraintes](https://www.cs.cmu.edu/~mzucker/icra09-chomp.pdf) ·
[Hönig et al., calendrier sous contraintes cinématiques](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf) ·
[Čáp et al., coordination de trajectoires](https://arxiv.org/abs/1409.2399)

Le repérage des ports prend O(M+P) pour M modèles et P phases, avec
un tableau de taille fixe. Il dépense P crédits de préparation.
Le registre garde ses quotas d'entrée et de sortie. Le calendrier
emprunte la séquence finale et les maintiens déjà nécessaires.
Le rapport de lissage est de taille constante. Une chaîne peut
redistribuer la durée d'un tronçon sans changer sa durée totale.
Chaque phase reste soumise à l'horizon de population configuré.
Un refus de quota, d'horizon ou de séparation précède toute
commande. Le groupe expose ce résultat dans son inspecteur.

Le test de détour utilise gradient projeté puis Catmull–Rom, avec
deux remodelages, deux ports préservés et un seul propriétaire par
corps. Le reçu différé bloque la suite du créneau, puis les reçus
finaux confirment la destination et le maintien à la même horloge.
Le desktop active le profil compilé via `--domain mixed --coordination on
--smoothing on`. L'aller-retour du profil par défaut admet une passe
et confirme les deux reçus à 16 s simulées sur Windows et Linux x64.
Les 46 tests ciblés passent sur ces deux plateformes. Les quatre cas
de lissage coordonné passent sous ASan et UBSan Linux. Ce banc
qualifie un corps mobile et ses compagnons en maintien. Le
[calendrier à deux itinéraires](#studio-mixed-itineraries) réutilise
la préparation de chaque guide.
[Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="studio-mixed-itineraries"></a>

### Deux itinéraires mixtes coordonnés — T85

Chaque corps mobile soumet son guide préparé à partir de ses propres
observations et de son but. Le calendrier de la scène fermée choisit
l'ordre d'itinéraires entiers. Un créneau logique fait avancer un
corps. Sa durée physique est celle du guide choisi. Les autres
corps maintiennent leur état au départ ou après leur arrivée,
sur les mêmes intervalles de phase. Une pose d'attente qui bloque
un port peut donc forcer un autre ordre. Un report sans mouvement
du groupe ne changerait aucune pose bloquante dans cette scène.
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., calendrier cinématique](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf) ·
[Čáp et al., coordination de trajectoires](https://arxiv.org/abs/1409.2399)

Le temps de départ est décodé en O(G) pour G corps depuis l'ensemble
des guides terminés. Un créneau garde au plus un jeu de maintiens de
O(G×P) phases pour P phases du trajet actif. Les descripteurs temporaires
coûtent O(P), et les quotas de préparation s'appliquent à chaque séquence.
Les guides mobiles restent partagés avec le calendrier jusqu'à leur
transfert à l'autorité. Une durée physique globale fixe aurait imposé
des phases supplémentaires aux trajets courts.

L'ouverture vérifie le départ observé et son horloge. Un maintien
dont la pose observée diffère de la prévision est préparé et vérifié
avant publication. Chaque corps garde la même autorité pendant
toutes les phases de son créneau. La suite du calendrier attend la
libération et les reçus des corps. Le banc à deux itinéraires couvre
les durées différentes, l'ordre imposé par un port occupé avec reçu
différé, le blocage réciproque, la limite de créneaux et le quota de
la première transaction. Les 51 CTests ciblés passent sur Windows
et Linux x64. Les cinq nouvelles catégories et deux régressions
mixtes passent sous ASan et UBSan Linux. Le scénario graphique
d'aller-retour avec lissage passe sur les deux plateformes avec
le profil existant à un seul corps mobile. Le
[départ simultané T86](#studio-joint-mixed-itineraries) prolonge cette
qualification. [Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="studio-joint-mixed-itineraries"></a>

### Départ mixte simultané — T86

Les ports sont résolus par corps et les valeurs communes servent de
défaut. La paire effective est utilisée pour le sens de traversée, les
ancres Ground/Volume et la validation des appuis. Le lissage conserve
les jonctions de transfert préparées pour ce guide. L'édition coordonnée
publie à l'arrêt sur des appuis valides, avec le même plan de contact.
La nouvelle recherche réutilise les ports déclarés par corps et les
valide sur la nouvelle révision.
[Detour, liens déclarés par l'hôte](https://recastnav.com/structdtOffMeshConnection.html) ·
[OMPL, validation des états et mouvements](https://ompl.kavrakilab.org/stateValidation.html) ·
[LaValle, espace des configurations](https://www.lavalle.pl/planning/)

Le calendrier commun propose un départ simultané qui termine tous les
guides mobiles. Leur grille est comparée exactement en O(G×P) pour
G corps et P phases, avec O(1) de mémoire supplémentaire. Les preuves
balayent chaque phase sur le même temps physique et réutilisent O(G)
données temporaires. Elles incluent les corps en maintien, sous leurs
quotas existants. Un croisement ou des grilles incompatibles laissent
le calendrier chercher un ordre individuel. Le coût des balayages et
des requêtes de voisinage reste facturé séparément.

Les deux autorités sont conservées jusqu'à la réception de leurs
reçus. Un reçu inconnu bloque les commandes et les jonctions suivantes.
La transaction initiale peut refuser avant tout effet si son espace
temporaire est insuffisant. Le banc couvre le passage parallèle avec
reçu différé, le croisement en vol, le repli sur durées différentes,
le quota de publication et l'édition des ports communs. Ce périmètre
utilise des phases alignées et une scène fermée. La
[coordination T87](#studio-staggered-mixed-calendar) traite les
bornes distinctes.
[Hönig et al., calendrier cinématique](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf) ·
[Andreychuk et al., conflits en temps continu](https://www.ijcai.org/proceedings/2019/0006.pdf) ·
[Čáp et al., limites de l'ordre prioritaire](https://arxiv.org/abs/1409.2399)

59 CTests ciblés passent sur chacun des deux OS Windows et Linux x64.
Les cinq catégories T86 et deux régressions passent sous ASan et UBSan
Linux. Le contrôle graphique direct rejoue l'aller-retour avec lissage
du profil historique à un corps mobile, sur les deux OS.
[Commandes de validation](../tools/test/DEVELOPMENT.md)

<a id="studio-staggered-phase-transaction"></a>

### Transaction physique aux jonctions décalées — première unité T87

La transaction Studio accepte des phases de durées différentes. Au
départ et à chaque jonction, elle prépare les transitions sur les
copies des corps. Un corps qui continue présente son dernier ordre
appliqué. Son reçu, son observation et son temps local doivent encore
correspondre. La transaction vérifie les traces physiques de tous les
corps jusqu'à la première borne suivante, puis publie les transitions
ensemble. Le corps qui continue garde sa phase et son reçu.

Entre deux jonctions, chaque ordre avance dans son propre intervalle
local. Leur durée physique commune doit être exacte et le temps
observé reste partagé. Un échec laisse les états et reçus précédents
disponibles. La transaction réutilise les copies temporaires du groupe.
La sélection de la borne et les vues de trajectoire coûtent O(G) en
temps et mémoire pour G corps, hors validation géométrique, voisinage
et balayage, qui consomment leurs propres crédits.
[Hönig et al., calendrier cinématique](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf) ·
[Andreychuk et al., actions de durée indépendante](https://www.ijcai.org/proceedings/2019/0006.pdf) ·
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf)

Les quatre catégories du banc exercent la transition pendant le vol
d'un pair, le croisement intérieur, le refus sous quota avec rejeu
et le refus d'un lot aux durées incompatibles. Les 65 CTests ciblés
passent sur Windows et Linux x64. Les quatre catégories et deux
régressions T85/T86 passent sous ASan et UBSan Linux.
[Commandes de validation](../tools/test/DEVELOPMENT.md)

<a id="studio-staggered-mixed-calendar"></a>

### Calendrier mixte aux jonctions décalées — T87

Le calendrier considère un départ commun qui termine les guides mobiles.
Le plus long fixe la durée du créneau. Un guide court reçoit un maintien
préparé sur son état terminal par le modèle hôte autorisé. Les autres
guides conservent leurs phases. Les séquences étendues remplacent leur
préfixe à l'admission. Le coût de la preuve est borné par les crédits du
calendrier. Pour G corps et B bornes distinctes, le balayage de la grille
visite O(G×B) entrées avec O(G) données temporaires. La préparation des
maintiens et les contrôles de géométrie, de voisinage et de séparation
sont facturés séparément. Le calendrier garde un seul jeu de maintiens
ou de séquences étendues.

Le plan vérifie des fenêtres de trajectoire dont les offsets restent dans
leurs phases déclarées. La conversion des bornes intermédiaires englobe
l'arrondi des temps locaux. À l'exécution, le prochain pas reste sous
la borne la plus proche. Il est représentable dans l'horloge monde et
dans chaque phase locale. Les phases qui se terminent demandent une
transition sous l'autorité existante. Un reçu différé à cette jonction
empêche le pas suivant. Les guides aux grilles identiques gardent leur
chemin d'exécution commun.

Les catégories couvrent une arrivée anticipée avec maintien, le pas
décimal, un maintien qui force l'autre ordre, un refus de transaction
et un croisement à la jonction physique. Les trajectoires restent celles
des guides préparés. Le calendrier essaie aussi les ordres séquentiels
admissibles. Ce périmètre est celui des scènes Studio fermées et d'un
départ commun. Les décalages libres de départ relèvent d'un calendrier
plus général.
[Hönig et al., calendrier cinématique](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf) ·
[Andreychuk et al., actions de durée indépendante](https://www.ijcai.org/proceedings/2019/0006.pdf) ·
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf)

Les 74 CTests ciblés passent sur Windows et Linux x64. Les cinq
catégories de qualification et deux régressions T85/T86 passent sous
ASan et UBSan Linux. [Commandes de validation](../tools/test/DEVELOPMENT.md)

<a id="studio-mixed-resume"></a>

## Reprise depuis l'observation en vol — T18h/D84

Après un arrêt, une demande explicite peut reprendre le trajet mixte vers
un support. Le plan conserve le corps, la pose, la vitesse, le repère et
la révision observés. Le temps physique reste au dernier reçu pendant la
recherche. Dans le Volume, la pose devient son ancre exacte si la conversion
de repère permet de retrouver le point monde. Sous le Volume ou hors de
ses autres bornes, l'hôte vérifie d'abord le corps dans la scène connue.
Il propose jusqu'à deux raccords vers les ports aériens du profil. Le
modèle déclaré et le contrôle continu du corps déterminent leurs coûts et
leur faisabilité. Les mouvements peuvent rejoindre la sortie directement.

Un élargissement du Volume aurait changé la résolution et les quotas de
la scène. Une projection vers une feuille aurait remplacé l'état physique
de départ. La reprise conserve le Volume existant. Elle ajoute au plus
un état de requête sans arc natif et deux liens déclarés, en **O(1)**
stockage hors sources et scratch des callbacks. Le contrôle de pose et la
génération utilisent le crédit du plan, puis le solveur et le préparateur
consomment ce même crédit. [LaValle, état de phase et contraintes](https://lavalle.pl/planning/ch14.pdf),
[OMPL, propagation de l'état](https://ompl.kavrakilab.org/classompl_1_1control_1_1StatePropagator.html),
[Detour, liens explicites](https://recastnav.com/structdtOffMeshConnection.html).

Une géométrie bloquée, un provider sans données ou un crédit épuisé sont
distingués. Le maintien reste sur l'ancien crédit physique après un refus.
Une recherche entièrement préparée ouvre le crédit de la nouvelle demande.
Le premier reçu confirme une nouvelle autorité après la libération de
l'ancienne. Une édition pendant la réception reprise attend le support
observé pour publier, comme dans D83.

Les quatre catégories de reprise et douze régressions passent sur Windows
et Linux. Les quatre cas et le trajet mixte de référence passent sous
ASan/UBSan Linux. Le nommage automatisé couvre `journey.cpp`, `settings.cpp`
et `journey_tests.cpp` avec leurs headers. Les unités graphiques modifiées
`main.cpp` et `scenario.h` sont hors de cette base Linux et ont été compilées
sous Windows. Voir la [portée des tests](../tools/test/DEVELOPMENT.md).

Le scénario graphique arrête le corps à `(36, 16,02625, 64)` environ,
sous le Volume de recherche. Le trajet repris contient quatre phases,
arrive à `(46, 16, 64)` à 8,143 s simulées et libère le corps au repos.
La reprise utilise 2 684 crédits de navigation dans ce scénario. Le
résultat est observé dans la fenêtre avec l'option `--scenario resume`.

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','mixed','--scenario','resume','--frames','400','--simulation-delta','0.05'
```

<a id="coordinated-volume-model"></a>

## Modèle Volume coordonné — T21a/D104

Le modèle Studio prépare deux routes avec le même Volume et le même
profil. Chaque hôte emprunte les obstacles immuables de la scène en
**O(1)** espace. Une nouvelle révision invalide la tentative avant
toute consultation de cet emprunt. Les deux préparations consomment
un crédit de navigation commun, et la copie du calendrier ainsi que
les commandes groupées ont leurs propres plafonds.

Le calendrier choisit une avance et un maintien à chaque créneau.
La séparation couvre l'intervalle complet, puis le groupe contrôle
les trajectoires physiques avant la publication. Les reçus des deux
corps sont vérifiés avant de compter le créneau comme terminé. Un
arrêt ferme le créneau à une frontière commune. Les routes préparées
et les positions observées restent consultables séparément. Les
hypothèses de conflit, d'occupation et d'exécution suivent
[Stern et al.](https://arxiv.org/abs/1906.08291),
[Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf)
et [LaValle, chapitre 7](https://lavalle.pl/planning/ch7.pdf).

Quatre catégories CPU et six régressions directes passent sur Windows
et Linux. Les quatre catégories passent sous ASan/UBSan Linux.
Elles couvrent deux sens de croisement, un échange bloqué et des corps
déjà superposés, l'arrêt en vol, les quotas et une édition qui remplace
les obstacles avant le départ. Voir la
[portée des tests](../tools/test/DEVELOPMENT.md).

Ce lot couvre deux agents Volume au repos entre les créneaux, avec
la même durée de phase.

<a id="coordinated-volume-planning"></a>

### Progression des recherches — D105

La préparation conserve successivement la requête du premier corps,
celle du second, puis celle du calendrier. Un appel construit une
requête ou avance celle qui est active. Le plafond d'expansions par
appel et le crédit cumulatif viennent du profil Studio. Une seule
frontière est résidente. L'ordonnancement ajoute **O(1)** en mémoire
et en travail par appel, hors recherche, callbacks, copie et
assemblage du résultat. Le plafond d'expansions laisse ces derniers
soumis à leurs propres quotas et ne fixe aucune durée de frame.

Cette décomposition s'appuie sur les requêtes par tranches de
[Detour](https://recastnav.com/classdtNavMeshQuery.html), la boucle de
messages [Win32](https://learn.microsoft.com/en-us/windows/win32/winmsg/using-messages-and-message-queues)
et les tâches courtes de [Qt](https://doc.qt.io/qt-6/qtimer.html).
Une boucle synchrone retarderait la lecture des entrées. Un worker
impliquerait un snapshot possédé et un protocole d'annulation
concurrent pour la scène. Le modèle reste sur le fil de son appelant.

Le cas `planning` observe une expansion au plus par pas, les deux
corps immobiles, l'annulation d'une route et d'un calendrier, puis
l'invalidation d'une route ouverte par une nouvelle révision.
Les cinq catégories coordonnées et six régressions passent sur
Windows et Linux. Les cinq catégories passent sous ASan/UBSan Linux.
Le format et le nommage des deux unités C++ modifiées passent.

<a id="coordinated-volume-edits"></a>

### Reprise et publication de scène — D106

Les deux hôtes physiques vivent avec la scène. Un plan explicite
après libération reprend leurs états observés et cale le premier
créneau sur leur horloge. Les identités d'exécution ne sont pas
réutilisées au plan suivant. Le rapport expose les reçus effectivement
lus et le membre qui avance dans le créneau en cours.

L'édition vérifie chaque corps dans la scène candidate, puis compare
les parties des deux corps à orientation fixe. Les bornes arrondies
vers l'extérieur permettent de prouver une séparation. Une collision
confirmée ou une couverture indécidable refuse toute publication.
Pour P parties par corps, le contrôle mutuel est en **O(P²)** travail
sous quota et **O(1)** espace temporaire, hors construction de scène et
validation du décor. Les requêtes sont retirées avant le remplacement
des données empruntées. Une publication conserve les poses, les
identités et l'horloge et avance les deux versions d'observation.
Voir [Box2D](https://box2d.org/documentation/md_simulation.html),
[MoveIt](https://moveit.picknik.ai/main/doc/examples/planning_scene/planning_scene_tutorial.html)
et [PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html).

Les cinq catégories coordonnées et six régressions passent sur
Windows et Linux, avec les cinq catégories sous ASan/UBSan Linux.
La couverture inclut un aller-retour, le refus d'un nouveau plan en
vol, l'édition refusée pour le second corps ou manque de crédit,
puis l'édition sûre et la reprise avec de nouvelles identités de
commande. Le format et le nommage des unités modifiées passent.

<a id="coordinated-volume-desktop"></a>

### Parcours coordonné dans la fenêtre Windows — T21a/D107

`--domain volume --coordination on` ouvre la scène coordonnée dans
le même espace de travail que les parcours solo. Les corps vert et
orange représentent les positions observées. Les lignes montrent
les segments entre extrémités des phases préparées. L'inspecteur
affiche le membre qui avance, le nombre de créneaux confirmés et
les derniers reçus réellement lus par les propriétaires.

La fenêtre accepte une commande en attente. Les deux contrôles
partagent l'horloge à pas bornés. Une édition coordonnée déclenche
l'arrêt du groupe, attend les deux libérations, puis construit et
admet la scène candidate. L'utilisateur doit demander la reprise.
Les segments des deux routes partagent le plafond du guide. Pour
P phases préparées, leur construction coûte **O(P)** en travail et
en mémoire, puis le rendu emprunte deux vues en **O(1)** avant de
dessiner. Le plafonnement des sommets compte les deux corps et
leurs guides. Le mode scénarisé demande ses actions via le même
contrôle et signale un état terminal manquant.

Le raccord suit la boucle de frame et le modèle d'état détenu par
l'application. L'horloge charge le temps réellement observé et
garde la limite de pas par frame.
[Sokol](https://raw.githubusercontent.com/floooh/sokol/master/sokol_app.h) ·
[Dear ImGui](https://github.com/ocornut/imgui/blob/master/docs/FAQ.md) ·
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html)

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','volume','--coordination','on'
.\tools\studio\run.ps1 -StudioArguments '--domain','volume','--coordination','on','--scenario','edit','--frames','440','--simulation-delta','0.05'
```

Les 13 tests ciblés Windows et Linux couvrent le croisement et
l'aller-retour, le refus de calendrier, l'arrêt et l'édition, les
quotas et révisions, ainsi que le pilotage de la recherche et des
commandes. Les six cas coordonnés passent sous ASan/UBSan Linux.
Sous Windows/D3D11, l'aller-retour ramène les deux corps à leur
départ à 24 s simulées. L'édition en vol publie la révision 2 et
les deux corps arrivent à 6 s simulées. L'interruption confirme un
créneau à 2 s avec les deux autorités libérées. La capture d'un
créneau actif montre les deux corps, les guides et les reçus.
La régression graphique Volume solo arrive avec l'autorité libérée.
Le formateur et le nommage des dix unités modifiées passent. Sokol
utilise le périphérique D3D11 standard sur ce poste après le refus
de la couche de débogage.

La scène utilise deux hôtes de test Volume, des durées communes,
des avances sérialisées et un profil partagé. Les points de
l'agent orange viennent du catalogue de scène. La géométrie, le
profil compatible et les objectifs du corps vert sont éditables
dans l'inspecteur. Les agents externes, d'autres modèles de
physique et le bureau Linux demandent leur propre qualification.

<a id="coordinated-ground-desktop"></a>

### Parcours coordonné Ground — T37

Les deux routes viennent du provider Ground et empruntent le conducteur
coordonné existant. La scène Studio sélectionne explicitement un mouvement
à appui continu dans son catalogue. Sa durée résolue fixe le créneau des
déplacements et des maintiens. Le choix d'une durée commune permet de
qualifier les jonctions au repos avec le calendrier existant. Des phases
de durées différentes demanderaient une représentation de leurs recouvrements.
La position est convertie dans le repère du maillage et l'oracle résout
l'appui de chaque corps. Les routes, leurs maintiens et la publication
restent soumis aux contrôles physiques et de séparation.
[Detour Crowd](https://recastnav.com/group__crowd.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Li et al.](https://arxiv.org/abs/2005.07371)

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','ground','--coordination','on'
```

La scène translatée fait croiser deux routes avec maintien du pair.
Le scénario d'interruption poursuit seulement le créneau admis jusqu'au
repos. Les deux autorités restent détenues pendant le reçu inconnu.
Une destination hors appui et une destination commune sont refusées
avant effet. Une édition qui retire l'appui du deuxième corps est refusée
et une édition compatible conserve les poses observées et l'horloge.

| Scénario | Créneaux réglés | Temps simulé (s) | Crédits de planification | Crédits physiques | Pic PMR (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Croisement | 10 | 10 | 129 336 | 3 968 | 137 232 |
| Interruption | 1 | 1 | 129 336 | 284 | 137 232 |

Le pic compte les demandes PMR du conducteur et exclut la scène construite
en amont, les allocations hors PMR et le rendu. Les crédits de planification
incluent la génération et la vérification des routes et du calendrier.

Les 14 tests Studio et les deux contrats de calendrier passent sur
Windows et Linux. Les cinq cas ciblés passent sous ASan/UBSan. Le
nommage couvre les 11 fichiers C++ modifiés et le formateur épinglé
est conforme. Les scénarios desktop `forward`, `interrupt` et `edit`
se terminent sur Windows/D3D11 et Linux/Xvfb avec les deux autorités
libérées. L'édition publie la révision 2 et le nouvel itinéraire mène
aux mêmes arrivées en `(23, 2, -7)` et `(20, 2, -4)` au temps 10.

Ce lot couvre deux corps sur des appuis horizontaux coplanaires. La reprise
coordonnée après un écart observé a sa qualification séparée. Les phases
hétérogènes et les autres hôtes restent au backlog.

<a id="coordinated-deviation-recovery"></a>

### Reprise coordonnée après déviation — T38

Une nouvelle observation invalide la preuve nominale du créneau. Le
conducteur demande alors un freinage des deux corps. La transaction
authentifie l'interruption contre le dernier reçu, prépare et sépare les
freinages depuis les états actuels, puis vérifie leurs versions avant
publication. Chaque propriétaire reste engagé jusqu'au reçu d'arrêt.
Le freinage doit pouvoir tenir dans le créneau courant. Quand la
couverture, la séparation ou la durée ne peut être prouvée, le refus
précède l'effet et l'autorité est conservée.

L'option « Reprendre le groupe après déviation » conserve les deux buts.
Elle retire le calendrier et les routes précédentes, puis reconstruit
depuis les deux arrêts confirmés sous les grants restants. L'annulation
pendant les reçus règle les arrêts et abandonne la reprise. Un raccord
local direct demanderait une nouvelle preuve conjointe du mouvement.
[Detour](https://recastnav.com/classdtPathCorridor.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Koenig et Likhachev](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)

| Domaine | Arrêt (s) | Arrivée (s) | Crédits de planification | Crédits physiques | Pic PMR (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ground | 2 | 11 | 255 456 | 4 800 | 137 232 |
| Volume | 4 | 6 | 1 175 | 2 435 | 133 520 |

Le banc injecte une impulsion de 0,25 unité de vitesse après un créneau
réglé et un pas physique du suivant. Les crédits cumulent les deux plans
et les transactions physiques réellement exécutées. Le pic PMR concerne
le conducteur et exclut la scène, les allocations hors PMR et le rendu.
Les deux routes de remplacement partent des observations d'arrêt.
Les cas de refus vérifient l'absence d'effet quand le freinage sort
de la couverture, ainsi que l'épuisement du budget de planification
après un arrêt effectivement appliqué.

Le desktop peut injecter la même impulsion avec `--coordination on
--scenario recovery --recovery-impulse 0.25 --frames 520 --simulation-delta
0.05`. Les deux scènes arrivent sous Windows/D3D11 et Linux/Xvfb,
avec un arrêt intermédiaire à 1 s pour Ground et 2 s pour Volume,
puis une arrivée à 11 s et 14 s respectivement. Les 22 tests Studio
et huit contrats ForceGroup passent par OS. Les cinq cas de reprise
passent sous ASan/UBSan, les 12 fichiers C++ modifiés sont couverts
par le contrôle de nommage et le formateur épinglé est conforme.

Le pas physique coordonné de 0,125 s est configuré par Studio.
Le pas de rendu est indépendant. Les intervalles du freinage doivent
être représentables dans les deux repères de temps. Le pas physique
de 0,05 s a exercé le refus numérique en Volume. La qualification
reste limitée aux créneaux homogènes sur support horizontal ou en
espace libre et à la reprise après un arrêt confirmé. La prise en
charge des pas physiques décimaux pour un arrêt groupé est qualifiée
séparément dans T39.
[Goldberg](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html) ·
[Shewchuk](https://www.cs.cmu.edu/~quake/robust.html) ·
[Ogita, Rump et Oishi](https://epubs.siam.org/doi/10.1137/030601818)

<a id="coordinated-braking-clock"></a>

### Horloge du freinage coordonné — T39

Le parcours Volume de T38 à 0,05 s reproduisait un refus numérique
avant le premier pas de freinage. Quand tous les corps s'arrêtent,
l'hôte groupé arrondit le prochain instant vers le bas depuis
l'horloge observée. La différence exacte fixe l'intervalle physique
commun. Le suffixe à vérifier est borné par le temps restant au
créneau. Les bornes de trajectoire couvrent l'arrondi du suffixe.
Chaque pas effectivement appliqué conserve un intervalle exact dans
le repère du freinage. Une différence inexacte ou un pas arrondi à
zéro est refusé. La preuve de séparation et les reçus passent
par la même transaction que les pas binaires.

Le calcul d'horloge coûte O(1) en temps et en mémoire par
transaction, sans allocation supplémentaire. Le coût des preuves,
des callbacks et de la publication dépend toujours des corps.
Le cas où un pair poursuit son mouvement nominal garde le contrôle
exact de son polynôme. Son raccord à un pas décimal doit encore être
qualifié. La grille de ticks entière impliquerait une conversion des
durées de tous les modèles. Une comparaison par tolérance seule
laisserait une partie de l'intervalle sans borne de preuve.
[Goldberg](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html) ·
[Ogita, Rump et Oishi](https://epubs.siam.org/doi/10.1137/030601818) ·
[Shewchuk](https://www.cs.cmu.edu/~quake/robust.html)

Le parcours Volume à 0,05 s repart après l'arrêt affiché à 4 s et
arrive à 6 s aux deux buts d'origine. Il consomme 1 175 crédits de
planification et 5 465 crédits physiques. Son pic PMR de 133 520
octets compte le même périmètre que T38. Le banc natif règle deux
intervalles près de la fin du créneau à partir d'une horloge
translatée de 2²⁰ s. À 2⁵² s, le pas trop petit est refusé avant
effet. Ground conserve le refus physique du freinage hors appui
avec les deux pas testés.

Les 16 tests Studio et les 15 contrats natifs de freinage passent
sur Windows et Linux. Les cinq cas ciblés passent sous ASan/UBSan.
Le formateur épinglé et le nommage des trois fichiers C++ modifiés
sont conformes.

<a id="studio-simultaneous-coordination"></a>

### Créneaux simultanés dans Studio — T40

`--coordination simultaneous` active la
[proposition conjointe](kernel.md#coordination-simultaneous-slots)
dans le conducteur Ground ou Volume. Chaque mouvement et maintien
passe par la vérification physique et la même publication atomique.
Le banc vérifie que les deux corps ont réellement une vitesse
non nulle au même instant et que leurs reçus terminaux sont appliqués.
Sur le retour conjoint, l'interruption attend les deux reçus et
libère les deux corps à l'arrêt.

| Routes Volume | Mode | Créneaux | Temps simulé (s) | Crédits de planification | Crédits physiques | Pic PMR (o) |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Séparées | Sériel | 2 | 4 | 608 | 2 582 | 133 520 |
| Séparées | Simultané | 1 | 2 | 597 | 1 317 | 133 488 |
| Croisement | Sériel | 2 | 4 | 608 | 2 596 | 133 520 |
| Croisement | Simultané | 2 | 4 | 1 017 | 2 596 | 133 520 |

Les mesures utilisent les mêmes routes, le même corps et un plafond
de deux créneaux par paire. Le pic PMR exclut la scène et le rendu.
La limite ramenée à un créneau accepte les routes séparées et refuse
le croisement sans effet. L'échange impossible reste refusé avec
le mode simultané. Le coût additionnel sur le croisement inclut
l'évaluation de la proposition conjointe. Les sous-groupes arbitraires
et les créneaux de durées différentes restent ouverts. Les
[fenêtres successives](#studio-rolling-coordination) ont leur banc T41.

Dans les scènes fournies, le desktop confirme les deux arrivées en
7 créneaux Ground au lieu de 10 et en 3 créneaux Volume au lieu de 6.
L'avance et la reprise après impulsion passent sur Windows/D3D11
et Linux/Xvfb avec les deux autorités libérées.
Les 24 tests Studio et 11 contrats natifs passent sur chaque OS.
Les cinq cas ciblés passent sous ASan/UBSan. Le nommage couvre
les 16 fichiers C++ modifiés et le formateur épinglé est conforme.

<a id="studio-regional-ground-course"></a>

### Parcours régional Ground sous forces — T42

Le même conducteur régional prépare et règle les passages de deux
corps en appui sur un sol coplanaire. Il construit le raster Ground
par région à partir des solides intersectés, avec un repère local.
Les deux corps partagent le détail immuable et construisent chacun
leur source avec des ancres dont l'appui est interrogé auprès de l'hôte.
Le mode régional
de l'aperçu réserve la géométrie complète au rendu et à la physique.
Il charge uniquement le détail de navigation emprunté par les fenêtres.

<a id="studio-regional-versioned-refinement"></a>

Le conducteur passe les deux itinéraires et leurs étapes au
raffinement régional du noyau. Une vue par agent lie chaque étape
au graphe et au monde utilisés par la recherche. Les fenêtres ont
leur propre ressource PMR et leur résidence est comptée pendant la
préparation. Avant d'engager les deux propriétaires d'un créneau,
le conducteur revalide les deux vues. Le même chemin de préparation
pourra recevoir les départs arrêtés du lot T43. Les sept tests du
noyau et les seize régressions Studio passent sur Windows et Linux.
Les trois cas ciblés passent sous ASan/UBSan. Le pic régional du
banc Ground reste à 53 760 octets sur deux et huit passages.
Le scénario desktop avec reçu retardé confirme les deux arrivées
sur Windows et Linux. L'audit de nommage couvre les six fichiers
C++ modifiés sans diagnostic.

Une requête locale peut rester en cours après une tranche
d'expansions. Le conducteur garde une requête active et son bail,
sous le budget cumulé, pendant que les deux corps restent au repos.
Au transfert, le modèle doit prouver l'appui continu et l'absence
d'impulsion. L'hôte vérifie la trajectoire réellement appliquée
et l'admission vérifie sa séparation avec le pair immobile.
Les baux restent valides pendant un reçu inconnu et sont rendus
après confirmation de l'arrivée ou de l'arrêt.
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[OMPL](https://ompl.kavrakilab.org/stateValidation.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

| Passages | Pic fenêtres (o) | Pic détail (o) | Pic régional (o) | Résumés (o) |
| ---: | ---: | ---: | ---: | ---: |
| 2 | 31 296 | 43 328 | 53 760 | 320 |
| 8 | 31 296 | 43 328 | 53 760 | 1 088 |

Les compteurs PMR incluent la fenêtre en cours de préparation. Le
pic du détail inclut le scratch de raster. Le pic régional est
mesuré sur les allocations simultanées. L'index, les résumés, les
enregistrements du solveur, le rendu et la scène complète se
mesurent séparément. Le corpus de huit passages construit seize
détails et en réutilise trente-deux fois. Les tests exercent aussi
le reçu retardé, le freinage groupé et le refus sous quota de détail.
Les phases durent deux secondes dans cette scène. Le maintien du
pair pendant deux phases reste ainsi dans la durée maximale de
cinq secondes déclarée par le modèle hôte.
Les contrôles continus et le gabarit Ground ont été conservés après
le refus d'un premier tracé trop serré. Les jonctions du parcours
qualifié sont au repos. Les contacts mixtes et la reprise après
modification du monde restent ouverts.

Les 55 tests ciblés passent sur Windows et Linux. Les cinq contrôles
ASan/UBSan passent. Le formateur épinglé et l'audit de nommage des
17 fichiers C++ modifiés passent. Les lancements Studio Windows/D3D11 et Linux/Xvfb
confirment les arrivées à 12 et 16 s, avec un reçu retardé dans la
variante dédiée. La variante de freinage confirme l'arrêt des deux
corps à 11,125 s après trois transferts, avec restitution des baux.
Sur le corpus Volume, le propriétaire commun ajoute 56 octets au pic
du détail et 112 octets au pic régional, indépendamment de la longueur
dans les deux parcours mesurés.

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','ground','--scenario','regional-passage-unknown','--simulation-delta','0.125','--frames','180'
```

<a id="studio-regional-closure"></a>

### Reprise coordonnée après fermeture d'un passage — T43

Studio ferme le port actif une fois le corps engagé dans la
traversée. La topologie retire le port immédiatement. Le monde
physique garde sa couverture et les deux propriétaires utilisent
le freinage conjoint. Tant qu'un reçu est inconnu, les fenêtres
et la protection du pair restent engagées. Le conducteur ouvre la
recherche suivante après règlement des deux reçus.

Le départ du corps déplacé est ancré à l'état réellement observé
à l'arrêt. Le port alternatif a son action et son ancre physique
déclarées par la scène. Le même détail natif sert aux nouvelles
ancres sous leur propre révision. Le raffinement lie l'admission
du corps déplacé à son reçu d'arrêt. Le calendrier le fait partir
en premier pour préserver cette preuve de version. Le pair a été
observé à l'arrêt et son maintien est validé avant que le nouveau
créneau commence. Les deux destinations et le préfixe des passages
déjà terminés sont conservés.

Le conducteur stocke deux observations et une révision d'ancre
par corps, en espace constant. Les résumés précédents sont rendus
avant de chercher les suffixes sous les crédits restants. Le banc
recherche depuis la nouvelle ancre parce qu'elle modifie le sens
d'un état. Une réparation incrémentale demanderait une
correspondance stable. Le banc exerce une fermeture par parcours
dans un monde physique statique. La fermeture sans issue de
freinage et les révisions de géométrie pendant la conduite relèvent
d'un autre périmètre.
[D* Lite](https://publications.ri.cmu.edu/d-lite) ·
[Detour](https://recastnav.com/classdtPathCorridor.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

Les variantes sans port alternatif et avec changement de révision
après préparation refusent avant nouvelle commande. Les compteurs
séparent les crédits de recherche, de physique nominale et de
freinage, ainsi que les fenêtres, le détail et les résumés.

| Domaine et passages | Pic fenêtres (o) | Pic détail (o) | Pic régional (o) | Résumés finaux (o) | Navigation | Physique nominale | Freinage et reçus |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground, 2 | 31 296 | 43 328 | 53 760 | 192 | 1 068 594 | 3 285 | 68 |
| Ground, 8 | 31 296 | 43 328 | 53 760 | 960 | 3 207 932 | 11 787 | 68 |
| Volume, 1 | 768 | 896 | 1 376 | 192 | 5 573 | 3 974 | 88 |

Les pics du détail et des fenêtres peuvent survenir à des moments
différents. Les résumés finaux comptent la capacité des deux suffixes.
Les 39 tests ciblés passent sur Windows et Linux, dont les trois
contrats de départ arrêté T28d. Les quatre catégories de fermeture
passent sous ASan/UBSan. Les lancements Studio des deux domaines
confirment les deux buts et le reçu d'arrêt retardé sur chaque système.
Le formateur épinglé et l'audit des douze fichiers C++ modifiés passent.

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','ground','--scenario','regional-passage-closure','--simulation-delta','0.125','--frames','288'
```

<a id="studio-regional-collision-publication"></a>

### Publication du détail régional après une édition physique — T79

Le cache distingue l'index attaché à la scène initiale de l'index
physique révisé. Il accepte une révision plus récente de la même
scène après restitution du dernier emprunt sur ses deux créneaux.
La publication coûte O(1) en temps et métadonnées, sans construction
de détail ni allocation. Le producteur conserve l'index et ses
obstacles immuables. Leur préparation est facturée séparément.

Les anciens tickets de région deviennent périmés. Un détail encore
différé reste différé, avec un nouveau ticket. Les reconstructions
Ground et Volume consultent le même index, sous les quotas existants.
Le fournisseur d'appuis Ground ignore les sommets des obstacles
qui s'écartent du plan d'appui au-delà de la tolérance de raster.
[Botea, Müller et Schaeffer, raffinement hiérarchique](https://webdocs.cs.ualberta.ca/~mmueller/ps/2004/hpastar.pdf) ·
[WG21, sémantique de la dernière référence forte](https://eel.is/c++draft/util.smartptr.weak.obs) ·
[Birrell et Nelson, identité et résultat d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf)

Le banc à deux emprunts refuse l'édition quand le second client
retient encore la tuile. Après sa restitution, le nouvel obstacle
modifie le raster Ground et retire la certification de volume libre
au point occupé. Le banc vérifie aussi la restitution de l'allocation
et le refus des tickets différés d'une ancienne révision.

Les révisions d'ancrage spécifiques à un corps et celles du cache
utilisent des plages distinctes. Chaque ancrage préparé reste lié
au ticket du détail qui lui a servi de base. Le fournisseur refuse
une ancienne demande avant tout emprunt ou reconstruction. Le banc
Ground et Volume vérifie ce refus avec le même numéro de séquence
pour l'ancrage et pour le détail révisé.

Les 13 cas régionaux ciblés et les cinq régressions des parcours et
éditions passent sur Windows et Linux x64. `native-details` passe
aussi sous ASan et UBSan sur Linux.

Le pilote régional de développement accepte une édition des solides
pendant une traversée conjointe à deux, sans acteur externe. La
requête cible la révision courante et arrive assez tôt pour que le
freinage existant tienne dans les phases des deux corps. Le repère,
les appuis et les formes restent fixes. Les anciens reçus restent
dans les exécutions interrompues et les nouvelles observations
gardent les poses et l'heure de l'arrêt. La publication refuse
l'ensemble si une seule pose heurte la géométrie candidate. Les
boîtes et l'index candidats partagent le quota d'index existant
avec l'index actif jusqu'au changement de révision. L'édition
est exercée par le banc sans rendu interactif.

Après publication, le pilote repart des observations fraîches et
prépare les deux raccords vers les ancrages déclarés avant les
fenêtres suivantes. Il utilise les raccords validés dans les séquences
du noyau pour vérifier le créneau commun. Le raccord et l'approche
partagent la même fenêtre et la même autorité. Le transfert à la
fenêtre suivante conserve sa preuve et son permis propres. Si le
raccord est bloqué, le pilote rend les fenêtres préparées et les deux
corps restent sur leur pose d'arrêt dans la scène éditée. Le banc
qualifie la paire interne, sans reprise en série ou acteur externe.
[Phillips et Likhachev, maintien et déplacement sous intervalle sûr](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Pivtoraiko, Knepper et Kelly, raccord de primitives aux états](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, validation des trajectoires](https://lavalle.pl/planning/ch5.pdf)

T79 est qualifiée dans ce périmètre. L'édition intervient au premier
passage Ground et au second passage Volume. Les deux corps atteignent
leurs destinations d'origine, sous la même horloge et sous le quota
initial. Les cas négatifs couvrent la révision périmée, le reçu
retardé, l'épuisement du quota d'index, la collision à la pose
d'arrêt et le raccord bloqué après publication. Sur Windows et
Linux x64, 29 tests Studio et 4 tests natifs ciblés passent. Les
cinq cas Studio d'édition et `restart-stationary` passent sous
ASan et UBSan sur Linux.

<a id="studio-regional-joint-transaction"></a>

### Transaction physique d'une jonction régionale commune — T44

`ForceGroup` prépare les commandes des deux propriétaires sur
des copies privées, au départ et à la jonction suivante. Il vérifie
les états aux extrémités, les appuis et la séparation continue
sur les trajectoires produites par l'hôte. Avant publication,
il revalide les observations, les modèles et les baux régionaux.
Une commande individuelle soumise directement à un hôte lié au
groupe est refusée sans effet.

La préparation conserve O(G) états et vues de trajectoire pour
G corps, avec le scratch et le travail de séparation déjà bornés.
L'avance nominale utilise la même horloge de phase. Les reçus
restent individuels. Un reçu retardé conserve le bail sortant de
son propriétaire et empêche sa commande suivante. Le rejeu de
la même transaction ne produit aucun effet supplémentaire.
[Silver](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

Le banc relie deux fenêtres du noyau par corps, avec appui
continu au sol et déplacement libre en volume. Les refus de
scratch, de bail révoqué, de jonction déviée et de séparation
laissent les deux états et reçus précédents en place. Le
calendrier régional de Studio choisit le créneau commun lorsque
les deux phases préparées sont séparables. Le banc croisé garde
l'ordre individuel vérifié. Un quota garde son statut de refus.
Les successeurs restent dans le budget des fenêtres pendant ce
choix et sont transférés aux propriétaires existants.

À la frontière au repos, les deux hôtes passent sous l'autorité
du groupe pour le créneau commun. Le conducteur garde au plus
deux reçus en attente. Dans le banc, le retard d'un reçu suspend
l'avance et maintient les deux fenêtres sortantes. Les arrivées
réglées rendent l'autorité du groupe et les fenêtres. Une
préparation refusée avant le départ rend les offres et les baux.
L'interruption conjointe d'un créneau régional en mouvement reste
un lot distinct.

| Domaine et passages | Pic fenêtres (o) | Pic détail (o) | Pic régional (o) | Résumés (o) | Crédits navigation | Crédits physiques |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground, 2 | 31 296 | 43 328 | 53 760 | 320 | 708 312 | 1 598 |
| Ground, 8 | 31 296 | 43 328 | 53 760 | 1 088 | 2 833 138 | 6 122 |
| Volume, 2 | 768 | 812 | 1 328 | 320 | 4 792 | 3 272 |
| Volume, 8 | 768 | 812 | 1 328 | 1 088 | 15 265 | 13 076 |

Le pic régional mesure les allocations simultanées, avec le
scratch du détail. Les résumés et le scratch de transaction sont
comptés séparément. Les voies croisées au sol terminent deux
passages sérialisés avec le même pic régional de 53 760 octets.
Le test de quota alloue de quoi copier les deux hôtes, puis
exerce le refus du scratch des preuves avant tout effet.

Les 66 tests ciblés passent sur Windows et Linux, avec les
régressions du transfert sérialisé et de la reprise T43. Les
quatre catégories de parcours passent sous ASan/UBSan. Studio
confirme les deux arrivées à 8 s en Ground et 16 s en Volume,
avec un reçu retardé dans chaque domaine et sur chaque système.
Le formateur épinglé et l'audit des douze fichiers C++ passent.

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','ground','--scenario','regional-passage-joint','--simulation-delta','0.125','--frames','180'
```

<a id="studio-regional-joint-brake"></a>

### Freinage et reprise en créneau régional commun — T45

Le scénario ferme les deux ports du deuxième passage pendant
que les deux corps avancent. Les baux actifs gardent leur
couverture physique. Le groupe prépare le freinage de chaque
corps sur des copies privées, puis vérifie la séparation
continue des trajectoires jusqu'au même instant d'arrêt.
Avant de publier, il revérifie les observations et les baux
actifs. Les vérifications de bail ajoutent deux lectures par
corps, soit O(G) pour G corps et O(1) de mémoire supplémentaire,
hors coût du fournisseur de couverture et des preuves physiques.

Le premier reçu est volontairement retardé. Le conducteur
garde les deux baux et la protection commune jusqu'au règlement.
Les deux départs suivants utilisent les états arrêtés complets
et leurs versions. Le calendrier demande alors un créneau commun,
car un maintien intermédiaire modifierait la version d'un arrêt.
Les ports alternatifs sont déclarés dans la scène. Le préfixe
réglé et les destinations restent les mêmes. Le détour réutilise
les crédits de navigation et de physique de l'épisode.
[Fraichard et Asama](https://www.tandfonline.com/doi/abs/10.1163/1568553042674662) ·
[OMPL](https://ompl.kavrakilab.org/stateValidation.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

| Domaine | Arrêt (s) | Arrivée (s) | Pic régional (o) | Crédits navigation | Crédits physiques nominaux | Crédits de repli |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 7,125 | 11,125 | 53 760 | 1 061 626 | 2 107 | 71 |
| Volume | 13,125 | 21,125 | 1 328 | 6 572 | 4 193 | 95 |

Le pic régional inclut la résidence simultanée du détail et
des fenêtres sous leur plafond commun. Les résumés et le
scratch de transaction sont comptés séparément. Les refus de
quota ou de bail actif périmé laissent les deux corps et les
protections en place. Le rejeu des reçus n'ajoute aucun effet.
Le scénario couvre un retrait topologique sous une couverture
physique conservée. Une perte de cette couverture est qualifiée
comme un refus de freinage conjoint avant effet.

Les 70 tests ciblés passent sur Windows et Linux, dont les
régressions de freinage local, de reprise sérialisée et de
transfert simultané. Les quatre catégories T45 passent sous
ASan et UBSan. Le desktop Windows/D3D11 et Linux/Xvfb confirme
les deux arrêts et les deux arrivées dans chaque domaine.
Le formatage et le nommage des neuf fichiers C++ modifiés passent.

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','ground','--scenario','regional-passage-joint-brake','--simulation-delta','0.125','--frames','288'
```

<a id="studio-rolling-regional-detail"></a>

### Attente de détail natif entre deux passages — T48

Les deux corps règlent le passage précédent et libèrent
leurs autorités. Le fournisseur partagé signale que la région
exclusive du passage suivant manque. Le conducteur conserve
les deux observations et le préfixe confirmé. Il rend les
fenêtres, le détail natif et les deux anciens chemins abstraits.
L'attente garde O(1) état pour la paire, sans sondage du
fournisseur ni accumulation de temps de simulation.

Une publication correspond à la révision manquante exacte et
versionne le détail. Le fournisseur refuse les lectures de
l'ancienne révision. Les deux vues de topologie sont rafraîchies
avant la recherche, sous les crédits existants. Les deux
observations d'arrêt sont revérifiées avant l'admission.
L'annulation peut gagner après publication tant que la reprise
n'a pas été dispatchée. Une publication seule ne fait bouger
aucun corps. Un grant épuisé donne `workLimit`.
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

| Domaine et passages | Crédits navigation à l'arrêt | Crédits navigation totaux | Crédits physiques totaux | Pic régional (o) |
| --- | ---: | ---: | ---: | ---: |
| Ground, 2 | 354 189 | 708 352 | 1 598 | 53 760 |
| Ground, 8 | 354 357 | 2 833 346 | 6 122 | 53 760 |
| Volume, 2 | 2 454 | 4 832 | 3 272 | 1 328 |
| Volume, 8 | 2 622 | 15 473 | 13 076 | 1 328 |

Pendant l'attente, le travail de navigation et de physique
reste inchangé. La résidence des chemins, fenêtres et du
détail vaut zéro. Le pic régional inclut les fenêtres, le
détail et son scratch. L'index de scène et le scratch de
transaction sont comptés séparément. La frontière utilisée
est une jonction réglée de l'hôte Studio. Les pertes de
couverture pendant le mouvement relèvent des replis
physiques, exercés séparément par T43 et T45.

Les 78 tests ciblés passent sous Windows et Linux. Les quatre
cas T48 et le test du fournisseur natif passent sous ASan et
UBSan. Les deux scénarios desktop publient après 24 images
d'attente et confirment les arrivées à 8 s au sol et 16 s en
vol. Un arrêt du banc Ground à 52 images confirme un passage,
deux transferts et zéro octet de fenêtre ou de détail résident.
Le formatage et le nommage des quatorze fichiers C++ modifiés
passent.

<a id="studio-rolling-detail-handoff"></a>

### Réutilisation du détail à la jonction — T49

Le détail du successeur est déjà résident sous le bail du
dernier propriétaire. Avant le reçu terminal, le conducteur
prend une référence locale sur cette région. La carte exige
la révision exacte. Le passage suivant prend ensuite son
propre bail sur le même détail, sous les mêmes quotas.
Ce pont coûte O(1) temps et mémoire supplémentaire, sans
copie de géométrie ni allocation. Le coût de la première
construction et celui des sources de mouvement par agent
restent facturés.

La référence transitoire vit jusqu'à la première préparation
du passage suivant. Une préparation refusée rend aussi
l'entrée faible expirée. La fin du trajet ou la présence
d'une région attendue saute ce prêt. L'attente T48 garde
zéro octet de fenêtre ou de détail. Le calendrier, les
reçus et la validation physique suivent les contrats existants.
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[Gregg](https://www.brendangregg.com/flamegraphs.html) ·
[Google Benchmark](https://google.github.io/benchmark/user_guide.html#benchmark_repetitions)

| Domaine et passages, avec attente T48 | Constructions avant → après | Crédits détail avant → après | Crédits navigation avant → après | Pic régional (o) |
| --- | ---: | ---: | ---: | ---: |
| Ground, 2 | 4 → 4 | 671 180 → 671 180 | 708 352 → 708 352 | 53 760 |
| Ground, 8 | 16 → 10 | 2 684 720 → 1 677 950 | 2 833 346 → 1 826 576 | 53 760 |
| Volume, 2 | 4 → 4 | 1 158 → 1 158 | 4 832 → 4 832 | 1 328 |
| Volume, 8 | 16 → 10 | 907 → 895 | 15 473 → 15 461 | 1 328 |

Sans attente, les 2 et 8 passages construisent 3 et 9
régions dans les deux domaines. Le parcours à 2 passages
avec attente restitue le détail à sa seule jonction et doit
donc le reconstruire. Les crédits physiques et les arrivées
sont identiques aux références correspondantes. Les compteurs
de crédits mesurent le travail déclaré, avec un coût par tuile
qui dépend du corpus et du fournisseur.

Le profil CPU Ground sous WSL Debug utilise douze exécutions
du banc à 2 et 8 passages, `cpu-clock:u` à 199 Hz et des
piles DWARF de 4 Kio. Les 351 échantillons avant et 401
après placent la part inclusive de `PassageMap::load` à
12,54 % puis 8,23 %, et celle de `RecastGroundBuilder::build`
à 12,25 % puis 7,73 %. Les parts se recouvrent et la profondeur
bornée peut omettre des ancêtres. Elles localisent le travail
sans mesurer seules la vitesse du parcours.

Le chronométrage séparé alterne les deux exécutables 16 fois
sur le CPU 8 sous WSL Debug, après deux échauffements chacun.
La référence est relinkée avec les deux unités du pilote et
le banc du commit T48, sous les mêmes options de compilation.
Chaque exécution traite les deux longueurs du même domaine.

| Domaine | Temps mur médian avant → après (ms) | CPU médian avant → après (ms) | Variation médiane CPU appariée |
| --- | ---: | ---: | ---: |
| Ground | 180,13 → 175,87 | 161,65 → 157,70 | −1,47 % |
| Volume | 56,75 → 57,92 | 38,30 → 39,48 | +3,07 % |

Ground améliore 12 des 16 paires CPU, Volume 5 sur 16.
Le gain reproductible du lot porte sur les reconstructions
et les crédits, avec le même pic régional. Ces chronométrages
Debug ne démontrent pas un gain de débit en Volume ni en Release.

Les deux SVG de 339 517 et 409 135 octets se trouvent dans
`build/gradle/validation/native-regional-rolling` sous les noms
`t49-rolling-before.svg` et `t49-rolling-after.svg`. Chaque
capture brute est limitée à 16 Mio et les fichiers intermédiaires
sont temporaires.

Les 79 tests ciblés passent sur Windows et Linux. Les cinq cas
de restitution, quota et jonction passent sous ASan et UBSan.
Les scénarios desktop T48 retrouvent les mêmes destinations
et horloges. Le formatage et le nommage des quatre fichiers
C++ modifiés passent.

<a id="studio-rolling-coordination"></a>

### Coordination par fenêtres successives — T41

`--coordination-window 2` fixe ici un horizon de deux créneaux.
Le conducteur emprunte les routes déjà préparées et limite les
compteurs visibles aux phases accessibles dans la fenêtre.
Il incrémente le progrès seulement après le règlement du créneau.
À la jonction, il vérifie les deux reçus et leurs observations
avant d'ouvrir un calendrier d'identité nouvelle, sous les mêmes
crédits de planification et de physique. Les routes et leurs buts
restent résidents, ainsi que le guide s'il a pu être construit.
L'annulation de l'intention,
une nouvelle révision ou un quota épuisé empêchent toute nouvelle
commande. La scène fermée garde les corps au repos pendant la recherche.

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','ground','--coordination','simultaneous','--coordination-window','2'
```

| Domaine | Fenêtres | Créneaux | Crédits de planification | Crédits physiques | Pic PMR de fenêtre (o) | Routes résidentes (o) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 4 | 7 | 127 452 | 2 901 | 133 192 | 2 960 |
| Volume | 2 | 3 | 6 701 | 2 319 | 132 528 | 1 776 |

Le pic compte la recherche du calendrier, sa copie et le tampon
de transaction. La préparation des routes, les allocations hors PMR
et le rendu sont distincts. Les fenêtres ne copient pas les phases.
Pour G corps et un horizon H, les compteurs visibles sont bornés
par H par corps. Le graphe n'est pas matérialisé et les plafonds de
recherche restent applicables. Les fenêtres n'allègent pas la
résidence des routes déjà préparées. La couverture des longs trajets
régionaux et la progression dans un environnement dynamique restent ouvertes.

Les 25 tests Studio et les 12 contrats natifs passent sur Windows
et Linux. Les cinq cas ciblés passent sous ASan/UBSan. Le nommage
couvre les 14 fichiers C++ modifiés et le formateur épinglé est
conforme. Les deux scénarios graphiques arrivent dans les mêmes
fenêtres sur les deux OS, y compris avec une impulsion suivie d'un
arrêt puis d'une reprise sous l'intention initiale.

<a id="studio-three-agent-coordination"></a>

### Coordination physique de trois agents — T50

Le pilote de Studio accepte une troisième paire départ/but
et initialise seulement les hôtes actifs. Les routes, le
calendrier et la transaction physique traitent la même tranche
de membres. Les quotas du calendrier, du voisinage et de la
séparation restent explicites. Les enregistrements temporaires
utilisent une capacité fixe et le travail de préparation est
O(G) pour G membres, hors recherches, géométrie et preuves de
séparation. L'édition vérifie aussi toutes les paires présentes.

Le banc Ground utilise trois voies supportées distinctes. Le
banc Volume exerce trois trajectoires simultanées puis un
croisement qui demande deux créneaux. Le même croisement est
refusé sous un horizon d'un créneau. Un scratch insuffisant
refuse également la transaction avant effet, avec un statut
de quota distinct. Les trois corps gardent une horloge commune.

Dans le croisement, l'hôte diffère le reçu terminal du
troisième agent après un créneau déjà confirmé. Les deux autres
reçus sont réglés. Le pilote conserve le préfixe, suspend
les effets suivants et règle le créneau à la livraison du
reçu conservé. Le règlement consomme son crédit de validation
et les observations restent identiques. Le banc vérifie le
retour des allocations suivies à la destruction du pilote.
[Silver](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

| Parcours | Créneaux | Crédits navigation | Crédits physiques | Pic fenêtre PMR (o) | Pic PMR suivi (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ground, voies séparées | 4 | 115 431 | 3 076 | 131 232 | 150 404 |
| Volume, voies séparées | 1 | 1 125 | 1 010 | 131 136 | 143 676 |
| Volume, croisement | 2 | 3 771 | 1 924 | 131 168 | 143 708 |

Le pic fenêtre inclut le scratch de transaction, le chemin
et les allocations de la recherche de calendrier. Le pic
suivi exclut le rendu, le RSS et les allocations hors PMR.
La qualification à trois agents utilise le pilote CPU de
Studio. La présentation desktop garde ses deux corps.

Les 84 tests ciblés passent sous Windows et Linux, avec les
mêmes compteurs à trois agents. Les cinq cas T50 passent
sous ASan et UBSan. Le desktop Ground et Volume à deux
agents confirme les arrivées sous D3D11 et Xvfb. Le formatage
et le nommage des cinq fichiers C++ modifiés passent.

<a id="studio-bounded-subgroups"></a>

### Sous-groupe simultané sous quota — T51

Le calendrier reçoit une liste explicite de sous-groupes
triés et distincts. Chaque entrée sélectionne au moins deux
membres parmi au plus 64 quand cette option est utilisée.
Les actions historiques gardent leur identifiant. Les actions
suivantes indexent la liste, empruntée et immuable sous la
révision du calendrier. Un membre qui a déjà terminé ne
peut entrer dans un sous-groupe. Lorsque le masque représente
exactement tous les membres restants, l'action conjointe
existante suffit.

Pour G membres et S propositions, l'expansion utilise
O(G) scratch et au plus O(G + S × G) travail de décodage,
hors preuve physique et recherche. Le grant facture la liste
à la construction, puis le parcours et le décodage des
propositions. Aucun ensemble de sous-groupes n'est généré
automatiquement. Le décodage du créneau retenu réutilise la
preuve arithmétique et la révision des actions existantes.
Un refus laisse la progression du consommateur intacte.

Studio possède la configuration, prépare aussi le maintien
des membres hors masque et publie via la transaction physique
de groupe. Dans le banc Volume, les agents 1 et 3 avancent
au premier créneau pendant que le 2 attend. Au second, les
agents 2 et 3 avancent et le 1 maintient sa position. Le reçu
du membre 3 est différé pendant le premier créneau. Les trois
observations restent stables jusqu'à livraison.
[Standley](https://trevorstandley.com/papers/Standley_AAAI10.pdf) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

| Politique, même trajet Volume | Créneaux | Crédits navigation | Crédits physiques | Pic fenêtre PMR (o) | Pic PMR suivi (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| T50, tout le groupe ou un membre | 3 | 3 828 | 5 986 | 131 200 | 144 036 |
| T51, une proposition de sous-groupe | 2 | 2 913 | 4 004 | 131 168 | 144 004 |

Les coûts physiques incluent l'admission, les avances et
les reçus. Les pics excluent le RSS et le rendu. Le lot
qualifie un choix explicite de sous-groupe en Volume.
Les mesures sont identiques sous Windows et Linux. Les 11
contrats du calendrier et les 85 tests Studio ciblés passent
sur les deux systèmes. Les deux contrats de sous-groupes et
le banc Volume passent sous ASan/UBSan Linux. Le formatage et
le nommage des sept fichiers C++ modifiés sont vérifiés.
Le corpus exerce l'admission et les reçus, la comparaison de
coûts, les conflits et les quotas, puis le rejeu et la révision.
Les scénarios précédents vérifient le chemin par défaut.

<a id="studio-automatic-subgroups"></a>

### Propositions automatiques de sous-groupes sous quota — T52

Le calendrier peut produire les propositions à partir de la
progression courante, sous un plafond par état. Il énumère
les sous-masques optionnels en ordre binaire décroissant.
Sous horizon serré, les membres ayant le plus de phases à
parcourir sont obligatoires. Les membres déjà terminés ne
figurent jamais dans la proposition. Le mode automatique et
la liste déclarée sont deux configurations exclusives.

L'identifiant contient le rang de la proposition à l'état de
départ, sous la révision du calendrier. Le rejeu redécode ce
rang et vérifie l'état de destination avant de renseigner le
consommateur. Pour G membres et P propositions examinées, la
génération coûte O(G+P) visites et O(1) état. Le décodage des
deltas coûte O(G) par proposition. Le rejeu d'un rang R coûte
O(G+R) sous le même budget de travail. Ces bornes excluent les
preuves physiques et la recherche. Chaque preuve traite
ensemble les avances et les maintiens avec le pipeline T51.

La limite d'un ensemble incomplet peut masquer un calendrier
valide. Si la recherche s'épuise et que la limite est inférieure
au nombre de sous-groupes possibles au départ, le résultat est
`unsupported`. Ce test est conservateur. Le monde conserve la
priorité pour ses refus de couverture et ses révisions. Avec
assez de propositions pour couvrir tous les sous-ensembles
admissibles de la fenêtre, le calendrier peut établir `noPath`.

Une liste fixe par fenêtre ignore l'évolution des membres
actifs. Une sélection par cardinalité favorise l'avance
simultanée. Une sélection par conflits demanderait un témoin
réutilisable du refus, que la preuve de créneau actuelle
n'expose pas. Le sous-masque progressif borne le travail sans
allouer de catalogue. La vérification complète reste nécessaire.
[Standley](https://trevorstandley.com/papers/Standley_AAAI10.pdf) ·
[Okumura](https://arxiv.org/abs/2211.13432) ·
[Wagner et Choset](https://people.ucsc.edu/~dmilutin/IROS/Book/Wagner_Choset.pdf) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

| Politique, même trajet Volume | Créneaux | Crédits navigation | Crédits physiques | Pic fenêtre PMR (o) | Pic PMR suivi (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Individuelle, horizon de quatre | 4 | 3 412 | 7 968 | 131 232 | 144 068 |
| Standard, tous ou un seul | 3 | 3 828 | 5 986 | 131 200 | 144 036 |
| Déclarée | 2 | 2 913 | 4 004 | 131 168 | 144 004 |
| Automatique, plafond de trois propositions | 2 | 4 182 | 4 008 | 131 168 | 144 004 |

L'ordre automatique peut faire attendre l'autre agent du
croisement. Le déplacement est observé jusqu'aux mêmes buts.
Le reçu du troisième agent reste différable et les trois
observations sont conservées jusqu'au règlement. Le surcoût
de recherche par rapport à la liste déclarée inclut les
preuves des choix supplémentaires. La mémoire suit les mêmes
frontières de mesure que T51. Les trois politiques simultanées
gardent l'horizon de trois du banc T51. L'ordre individuel
dispose de quatre créneaux pour exercer ses quatre phases.

Les mesures sont identiques sous Windows et Linux. Les 12
contrats du calendrier et les 85 tests Studio ciblés passent
sur les deux systèmes. Le contrat automatique et le banc des
quatre politiques passent sous ASan/UBSan Linux. Les cas
couvrent l'arrivée et les reçus, la comparaison de coûts,
l'épuisement complet ou tronqué, les refus de couverture et
le rejeu sous quota et révision. Formatage et nommage des
sept fichiers C++ modifiés vérifiés. La qualification physique
reste celle du pilote Volume à trois membres.

<a id="studio-slot-input-reuse"></a>

### Préparation partagée dans un état du calendrier — T53

Le pilote garde un seul ensemble d'entrées de créneau pendant
un appel synchrone à la recherche. La clé comprend l'indice,
l'intervalle et toute la progression. Le corps, le modèle,
le monde et la révision restent fixes pendant cet appel du
propriétaire Studio. Le calendrier vérifie la révision
autour des callbacks. Un autre état ou le retour au pilote
libère l'instantané avant de rendre l'allocateur de recherche.

La préparation paresseuse réutilise les phases réussies
d'avance et de maintien par membre et le même instantané
d'observations. Les refus restent des résultats de l'appel
qui les a produits. Chaque combinaison garde ses traces et
sa preuve de séparation. L'exécution reconstruit ses preuves
sur les observations courantes et règle toujours les reçus.
La préparation anticipée paierait des choix inutilisés.
Une table multi-états étendrait la résidence et l'invalidation.
[Standley](https://trevorstandley.com/papers/Standley_AAAI10.pdf) ·
[Bohlin et Kavraki](https://kavrakilab.rice.edu/publications/bohlin-kavraki2000path-planning-using.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

Pour G membres et P propositions consécutives dans un état,
le partage ajoute O(P × G) travail de clé et de consultation.
Il retient O(G) entrées en ligne, bornées par la capacité
Studio, et un instantané alloué sous le quota d'octets de
recherche existant. Au plus 2G choix réussis sont préparés
par état visité, hors refus. Les coûts du modèle, de
l'instantané et des preuves de séparation restent distincts.
Le mode partagé est le défaut du pilote et se désactive par
`reuseSlotInputs` pour comparer exactement les mêmes choix.

| Volume, politique | Partage | Préparation | Instantané | Séparation | Navigation totale | Physique | Créneaux |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Automatique, trois membres | Désactivé | 1 008 | 432 | 2 088 | 4 182 | 4 008 | 2 |
| Automatique, trois membres | Activé | 308 | 72 | 2 088 | 3 194 | 4 008 | 2 |
| Simultané, paire séparée | Désactivé | 112 | 48 | 140 | 597 | 1 317 | 1 |
| Simultané, paire séparée | Activé | 56 | 12 | 140 | 513 | 1 317 | 1 |
| Simultané, paire en conflit | Désactivé | 196 | 84 | 415 | 1 017 | 2 596 | 2 |
| Simultané, paire en conflit | Activé | 140 | 48 | 415 | 939 | 2 596 | 2 |

Les trois premières colonnes de travail sont des parties du
grant navigation. Les crédits physiques couvrent l'admission,
l'avance et les reçus. Le pic PMR global du banc à trois
reste à 144 004 octets, celui de la fenêtre à 131 168 octets
et celui du calendrier à 4 116 octets. Ces compteurs
excluent la pile, le RSS et le rendu.

Les compteurs concordent sous Windows et Linux. Dans le
banc à trois, le grant exact du mode partagé admet le plan.
Le même grant échoue sans partage avant tout effet physique.
Une révision publiée entre deux tranches arrête le calendrier
en cours sans préparation supplémentaire. Les 85 régressions
Studio ciblées passent sur les deux systèmes. Les cinq cas
ASan/UBSan couvrent les sous-groupes, la paire séparée, la
paire en conflit, les ressources et la recherche par tranches.
Clang-format et clang-tidy couvrent les trois fichiers C++
modifiés.

Sous WSL, GCC 13.3 Debug, cinq passages intercalés de 96
répétitions donnent une médiane de CPU utilisateur de
811,69 ms sans partage et 777,13 ms avec partage (−4,3 %).
Les plages se recouvrent (783,80–841,59 et 716,12–796,97 ms).
Ces temps incluent la scène, la recherche et l'exécution.
Ils ne qualifient pas une performance Release.

Deux captures optées de 160 répétitions utilisent
`perf record` avec `cpu-clock:u`, 199 Hz, piles DWARF de
4 096 octets et limite de 4 Mio par capture. La présence
inclusive de `prepareMovement` passe de 8,3 % à 2,7 % du
poids échantillonné. Celle de `verifyGroup` est de 14,2 %
sans partage et 14,1 % avec partage. Ces poids couvrent
le parcours entier et peuvent se recouvrir. Les mesures
et les FlameGraphs locaux occupent 2,6 Mo dans
`build/gradle/products/rgn-studio/native/Linux/t53-slot-inputs`.

<a id="studio-single-pass-neighborhood"></a>

### Voisinage natif à un passage — T54

Le vérificateur commun peut rendre les crédits des enveloppes
initiales, du voisinage et des balayages. Les balayages
incluent les sous-intervalles et leurs appels de bornage.
Les contrôles et le scratch du vérificateur restent un coût
distinct. Les phases préparées portent déjà leurs extrémités.

Pour une population native dont la permutation tient dans
64 bits, le BVH note les décalages correspondants pendant
son parcours. Les feuilles ont des plages de décalages
croissantes. L'émission du bit de poids faible restitue donc
le même ordre. Le quota de sortie et tous les crédits
d'émission sont contrôlés avant la première écriture.
Le chemin au-delà de cette largeur conserve ses deux passages.
La preuve ne retient aucun masque d'une requête à l'autre.
[Wald, Boulos et Shirley](https://graphics.stanford.edu/~boulos/papers/togbvh.pdf) ·
[Projet de norme C++](https://isocpp.org/files/papers/N4971.pdf) ·
[Bohlin et Kavraki](https://kavrakilab.rice.edu/publications/bohlin-kavraki2000path-planning-using.html)

Un cache par choix retiendrait des listes et lierait leur
validité à la révision, la couverture et la capacité. Une
table de paires aurait en plus un coût quadratique. Le mot
temporaire élimine la seconde traversée sans rétention ni
allocation. Pour V nœuds, B corps testés et K résultats,
le coût est O(V+B+K) en temps et O(1) en mémoire de requête.
Le nombre de visites facturées passe de 2(V+B) à V+B pour
une petite requête non vide. Les tests d'enveloppe, les
balayages et les révisions gardent la même preuve.

| Banc automatique T53, même Volume | Avant | T54 |
| --- | ---: | ---: |
| Enveloppes initiales | 64 | 64 |
| Voisinage | 704 | 448 |
| Balayages | 604 | 604 |
| Séparation totale | 2 088 | 1 832 |
| Navigation totale | 3 194 | 2 938 |
| Exécution physique | 4 008 | 3 984 |

Le banc garde deux créneaux et les mêmes arrivées. Le pic
PMR global reste à 144 004 octets et celui du calendrier
à 4 116 octets.
À 64 acteurs, le test de limite visite 127 nœuds et 64 corps,
avec 63 résultats publiés dans l'ordre sous 255 crédits.
À 65 acteurs, les deux traversées consomment 453 crédits
pour 64 résultats. Les refus de quota ou capacité laissent
le tampon intact. Deux maintiens dans le banc régional
consomment 2 crédits d'enveloppes, 10 de voisinage et 3 de
balayage avec couverture suffisante. Si la couverture est
incomplète, le refus survient après 1 crédit d'enveloppe,
1 de voisinage et avant le balayage.

Les mesures concordent sous Windows et Linux. Les 35
contrats noyau et 83 cas Studio ciblés passent sur les
deux plateformes. Les ressources du voisinage, la
couverture régionale et le banc automatique passent
sous ASan/UBSan Linux. Le formatage et le nommage des
huit fichiers C++ modifiés sont vérifiés.

<a id="studio-larger-physical-groups"></a>

### Groupes physiques configurables — T55

Le pilote ordinaire construit le corps de scène, le second
corps configuré et les membres supplémentaires dans leur
ordre déclaré. Les plafonds de membres et d'acteurs sont
vérifiés avant de créer les corps. Chaque ordinal possède
une paire distincte d'identités de route et d'exécution.
Le calendrier natif conserve ses contrôles de représentation,
de taille de recherche et de nombre de propositions.

Les observations, propriétaires, commandes et entrées de
preuve utilisent des espaces de travail PMR dimensionnés sur
les membres réels. Pour G membres, le pilote réserve O(G)
éléments et réutilise cette capacité pour préparer chaque
créneau. Les coûts du monde, des modèles, du calendrier,
de la preuve physique et des reçus sont séparés de cette
réserve. Le groupe physique conserve sa transaction et ses
reçus individuels. La copie de diagnostic possède ses données.
L'inspection de bureau projette les deux corps qu'elle dessine
sans construire cette copie. Le passage régional garde son
contrat de paire.

Un tableau fixe plus grand ferait payer cette capacité à
toutes les scènes. Plusieurs transactions indépendantes
demanderaient une preuve de séparation entre leurs membres.
La collection bornée conserve un groupe physique unique
quand les routes se croisent.
[Standley](https://trevorstandley.com/papers/Standley_AAAI10.pdf) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

| Volume | Créneaux | Crédits navigation | Crédits physiques | Pic recherche PMR (o) | Pic fenêtre PMR (o) | Pic total suivi (o) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Quatre membres | 2 | 2 374 | 5 527 | 2 864 | 131 168 | 163 300 |
| Cinq membres | 2 | 3 134 | 7 182 | 3 164 | 131 168 | 170 929 |

Le corpus ajoute des trajets directs séparés au croisement.
Un des deux corps au croisement tient sa position pendant
que le sous-groupe avance. Le reçu différé du dernier
membre suspend la progression commune et sa livraison ne
rejoue aucun déplacement. Les arrivées, l'ordre des
identités et les reçus appliqués sont observés. Le plafond
de membres, le scratch de transaction nul et l'horizon
hors représentation refusent avant publication.

Sur le banc automatique T54 à trois membres, les crédits et
les deux pics de recherche et de fenêtre restent identiques.
Le pic PMR total passe de 144 004 à 155 671 octets. Il inclut
désormais des tableaux de travail auparavant hors de la
ressource mesurée.
Ces pics excluent la pile, les copies de diagnostic et le
rendu. La comparaison ne mesure pas le RSS.

Les deux cardinalités donnent les mêmes compteurs sous
Windows et Linux. Les 86 cas Studio ciblés passent sur les
deux systèmes, dont les régressions Ground à trois, les
éditions et les passages régionaux à deux. Cinq cas passent
sous ASan/UBSan Linux. Les six fichiers C++ du lot passent
le formatage et le contrôle de nommage.

<a id="studio-larger-ground-recovery"></a>

### Maintien et reprise de quatre corps au sol — T56

Le banc reprend le croisement Ground et ajoute deux trajets
sur des plateformes séparées. Les quatre routes préparées
comptent 5, 5, 4 et 4 phases. Les deux politiques ont le même
horizon de 18 créneaux, le même corps et le même modèle de
contact. Les propositions automatiques sont plafonnées à
dix par état, ce qui couvre tous les sous-groupes propres
de quatre membres. Le banc vérifie l'appui, la hauteur,
l'horloge et le dégagement observé de toutes les paires.

Le groupe règle les commandes sous l'autorité de chaque
corps. Un corps conserve son appui et sa pose pendant que
plusieurs autres avancent. Le dernier reçu peut être différé.
La progression commune attend ce reçu et sa livraison ne
change ni la pose ni la version des observations.
[Detour](https://recastnav.com/classdtPathCorridor.html) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

| Politique sur le même croisement Ground | Créneaux | Crédits navigation | Crédits physiques | Pic fenêtre PMR (o) | Pic suivi (o) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Individuelle | 18 | 553 243 | 16 758 | 131 680 | 168 748 |
| Sous-groupes automatiques | 7 | 514 858 | 7 180 | 131 328 | 168 396 |

Une impulsion latérale après un premier créneau réglé
déclenche un freinage commun. Les quatre autorités restent
engagées tant que les reçus de freinage sont inconnus.
La reprise part des quatre poses arrêtées confirmées et
rejoint les buts d'origine avec 889 615 crédits de navigation
et 9 177 crédits physiques cumulés. L'annulation de cette
reprise règle aussi les arrêts sous appui et reste à 514 858
crédits de navigation et 3 171 crédits physiques. Le pic
suivi est de 168 396 octets dans les deux cas.
Le recalcul immédiat à partir d'une prédiction ne disposerait
pas des reçus et des appuis réellement observés.

Un horizon d'un créneau refuse après quatre routes trouvées.
La coupure d'une plateforme refuse la quatrième route avant
de construire le calendrier. Le scratch de transaction nul
refuse une proposition préparée. Dans ces trois cas, chaque
corps conserve sa pose et sa version sans acquérir d'autorité.
Les pics PMR excluent les copies de diagnostic, le RSS et
le rendu.

Les compteurs concordent sous Windows et Linux. Les 89
régressions Studio ciblées passent sur les deux systèmes.
Les trois nouveaux cas et deux régressions Ground passent
sous ASan/UBSan Linux. Le formatage et le nommage de
l'unité de tests sont vérifiés.

<a id="studio-regional-group-binding"></a>

### Rattachement d'un groupe régional — première unité de T57

La transaction ForceGroup vérifie déjà les commandes, prépare
les effets dans des hôtes temporaires et publie le groupe
entier. Le rattachement régional accepte désormais la liste
ordonnée des hôtes d'un même coordinateur, sous le plafond
de membres. Les hôtes doivent être au repos et disponibles.
Les identités sont distinctes. Le coordinateur refuse aussi
la cession d'un hôte dépendant ou pair dans une offre
encore enregistrée. Le grant réserve les écritures de tous
les membres avant de changer leur autorité.

Pour G membres, P slots de permis et E références de pairs,
le rattachement coûte O(G² + P + G × (P+E)) crédits et O(1)
scratch. Le groupe emprunte la liste. Après règlement des
reçus par l'appelant, le retour au coordinateur d'origine
coûte O(G) et ne crée aucune allocation. Une décomposition
en transactions par paire laisserait à prouver la séparation
entre elles. La conservation de routes physiques complètes
étendrait la résidence au-delà de la fenêtre utile.
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

| Banc Volume à deux fenêtres par corps | Pic fenêtres (o) | Fenêtres du membre au reçu inconnu (o) | Navigation | Rattachement | Travail hôte après offres |
| --- | ---: | ---: | ---: | ---: | ---: |
| Deux membres | 960 | 480 | 704 | 8 | 627 |
| Trois membres, maintien initial du dernier | 1 440 | 480 | 1 056 | 12 | 1 038 |

Les deux essais utilisent les mêmes fournisseurs et modèles.
Dans le trio, le dernier membre tient sa pose pendant la
première phase et avance dans la seconde. Les refus de scratch
et de révision laissent tous les hôtes et leurs fenêtres
intacts. Un reçu de transfert inconnu garde les deux fenêtres
du membre et empêche sa prochaine proposition. Un rejeu
de la transaction ne change aucune observation. Chaque
arrivée confirmée libère ses fenêtres. Les crédits hôte
incluent les refus et le rejeu, qui suivent le même protocole
dans les deux essais. Le pic mesure les fenêtres d'exécution
et exclut le scratch de transaction, le RSS et le détail
partagé d'un parcours régional complet.

Les mesures concordent sur Windows et Linux. Les 55 tests
régionaux ciblés passent sur les deux systèmes et quatre
cas ciblés passent sous ASan/UBSan Linux. Le formatage et
le nommage couvrent les quatre fichiers C++ modifiés.
Le pilote de passage enchaîne toujours ses régions pour
une paire. La généralisation de son calendrier, des maintiens
et du détail partagé reste dans T57.

<a id="external-force-admission"></a>

### Commandes physiques face à un voisin indépendant — T21b/D109

Le banc Volume utilise un voisin affine évalué à l'horloge
physique. Le voisin garde son identité et son propre mouvement.
La source publie l'enveloppe de ses hitboxes autour de la position
arrondie vers l'extérieur, avec une borne de vitesse, une région
de couverture et une échéance d'observation optionnelle. Pour deux
corps, les données analytiques et leur calcul coûtent **O(1)**,
hors index, preuve de séparation et allocations sous quotas.

L'hôte vérifie les coefficients de la trajectoire qu'il intègre.
Avant le premier effet, la preuve couvre la phase entière et un
maintien configuré à son endpoint au repos. Le freinage est
vérifié avant sa première décélération et les intervalles
appliqués sont contrôlés sous le même crédit physique. Au repos,
un maintien couvert permet de publier le reçu d'arrêt. Une
observation périmée laisse la dernière observation confirmée et
le reçu d'arrêt non résolu. Le repli sur le nominal déjà prouvé
reste à raccorder dans la scène interactive.

L'admission de cette tranche vise le Volume, avec des phases
sans impulsion et une vitesse terminale déclarée nulle. Les
sources distinguent freinage, occupation future et publication
du résultat physique.
[Fox et al.](https://www.ri.cmu.edu/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Fraichard et Asama](https://doi.org/10.1163/1568553042674662) ·
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html)

Le trajet direct est refusé avant la première commande appliquée.
Le détour arrive avec un reçu et le voisin a avancé selon sa
propre loi. Le freinage vérifié parcourt 0,5 unité en 0,5 s et
libère le corps au repos. Une perte de données refuse un pas
et le freinage qui demanderait cette observation. Les quotas
et l'horizon sont aussi testés. Les trois catégories et neuf
régressions passent sous Windows et Linux. Les trois catégories
passent sous ASan/UBSan Linux.
[Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="local-force-steering"></a>

## Steering local dans l'hôte de forces — T24j

Le banc de développement branche `ForceSteeringWorld` sur le
même `ForceHost` que les parcours existants. Le builder C++
prépare les vitesses de translation et garde l'autorité entre
phases. L'adaptateur résout l'extrémité à partir de la vitesse
observée, de la vitesse proposée et de la durée. L'hôte
reconstruit le mouvement effectif à partir des forces du modèle,
de la masse et de la gravité. Le support coplanaire et le
volume conservent leurs contrôles du corps et des contacts.
La configuration locale explicite active cette capacité.

Le permis de frontière est lié à la version du corps. À la
préparation et avant l'application, l'hôte vérifie le mouvement
effectif, le freinage et l'immobilité jusqu'à la fin de la
couverture. Une seule observation initiale et la borne de
déplacement du voisin couvrent cette trace composée. Les
prédictions du prochain échantillon ne servent pas d'observation.
Le repli réutilise le calcul de force et de freinage de l'hôte.
Quand l'heure d'arrêt demande un arrondi, l'hôte choisit un
instant représentable ultérieur et recalcule la force, puis
contrôle de nouveau la trajectoire et la durée. Chaque tick
doit correspondre exactement à l'horloge de la preuve.
[Fox, Burgard et Thrun, commandes réalisables et arrêt](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf) ·
[Mayne et al., horizon glissant et faisabilité](https://experts.illinois.edu/en/publications/constrained-model-predictive-control-stability-and-optimality/) ·
[LaValle, contraintes différentielles](https://lavalle.pl/planning/ch14.pdf)

Une preuve active retient une révision, une échéance et un
polynôme de freinage de taille fixe. Une requête de bornes
de trace utilise au plus deux enveloppes polynomiales et leur
union. Elle coûte O(1) calcul et mémoire locale, hors
subdivision, index de voisinage et validation géométrique.
Une nouvelle phase prend un instantané frais. La perte
d'échantillon permet encore de freiner si les bornes et l'état
physique restent valides. La révocation empêche de poursuivre
sous l'ancienne preuve et garde le reçu d'arrêt en attente.

Le banc CPU exerce la translation à forces affines, sur un
support horizontal ou en volume, avec un voisin indépendant.
Les deux phases durent 1 s et huit ticks. La seconde phase
conserve le support au sol et monte de 0,265165 unité de scène
en volume. Après perte de l'échantillon, le freinage parcourt
0,281250 unité de scène et le reçu confirme l'arrêt à 0,875 s,
dans les deux domaines. Une révocation garde l'autorité et
la pose observée, avec un reçu en attente. Un support qui
couvre le mouvement nominal mais manque sous le freinage
refuse la rétention avant le premier effet.

Windows et Linux passent chacun 26 tests ciblés Studio et
28 tests du noyau sur l'exécution du steering. Les cinq
nouveaux cas Studio passent aussi sous ASan/UBSan.
Le formatage et le nommage des huit fichiers C++ modifiés
sont vérifiés. La [portée de développement](../tools/test/DEVELOPMENT.md)
décrit la reproduction.

Le [contrôle graphique](#local-steering-desktop) réutilise cet hôte.
Les rotations et les contacts mixtes du steering local restent à qualifier.

<a id="hover-under-gravity"></a>

### Maintien d'une position 3D sous gravité — T24s

HOVER utilise `rgn.maintain-band` avec une cible fixe fournie
par l'hôte. Le rayon de tolérance et le temps de réponse sont
des réglages du profil de steering. Une observation de la
référence vaut pour l'instant de la phase et porte une vitesse
nulle. Le point de référence reste identique pendant la
correction. Son échantillon est renouvelé au prochain instant
observé du corps.

```cpp
steering.range = SteeringRangeSettings{0, 0, positionTolerance, responseTime};
const SteeringTargetObservation reference{
    holdPoint,
    SteeringTargetMotion{{}, frame, referenceRevision, time, time,
                         SteeringTargetTimeModel::instantaneous}};
SteeringComposition hover{};
hover.target = reference.view();
hover.radial = steeringAlgorithms::maintainBand;
```

Le réglage appartient à la configuration résolue avant la
préparation. `reference` reste vivant pendant l'appel.
À l'intérieur de la bande, la préférence demande une vitesse
nulle. Au-delà, la correction radiale ramène le corps vers
la bande sous les limites du profil. ARRIVE suit sa loi de
ralentissement en approchant un objectif. STOP freine à partir
de la vitesse courante. La bande représente directement la
tolérance de position autour d'une référence maintenue.
[PX4, mode Hold](https://docs.px4.io/main/en/flight_modes_mc/hold) ·
[ArduPilot, mode Loiter](https://ardupilot.org/copter/docs/loiter-mode.html) ·
[Reynolds, Arrival](https://www.red3d.com/cwr/steer/gdc99/)

La préparation de la phase, la correction et le repli passent
par l'hôte de forces existant. Il vérifie la couverture du
corps et la force qui compense la gravité. Le permis renouvelé
à une frontière observée permet de garder la même autorité.
Une phase finale la libère après le reçu. La correction de
distance coûte O(1) calcul et mémoire en 3D, hors validation
physique et évitement. La composition emprunte uniquement
l'observation courante de la référence.

Le banc maintient le point pendant huit pas de 0,125 s,
avec gravité verticale puis oblique. Un pas de maintien
explicite suit la libération. Depuis un écart de 1 unité
et une vitesse de 0,25 unité/s, six phases de 0,5 s
ramènent le corps au repos à 0,0791015625 unité du point,
dans une bande de 0,125. Les tests répètent la correction
sur trois axes. Ils vérifient aussi le refus d'une référence
périmée à la frontière, suivi de l'arrêt sous l'autorité
existante, et les refus initiaux sur force ou couverture.
Ces résultats concernent le modèle de forces et la gravité
uniforme du banc CPU Studio.

Les quatre catégories HOVER et les neuf régressions locales
passent sur Windows et Linux. Les quatre cas passent aussi
sous ASan/UBSan. Le formatage et le nommage du banc sont
vérifiés. Voir la [portée de développement](../tools/test/DEVELOPMENT.md).

<a id="spatial-avoidance"></a>

### Éloignement d'un point, sortie et détour — T24v

AVOID_POINT compose `rgn.flee` avec un point fixe daté
dans le repère du corps. Le profil fournit la distance de
sécurité. À la coïncidence et à partir de cette distance,
la préférence est nulle. La régulation et le modèle
déterminent le freinage effectivement réalisable.

Pour sortir d'une zone de consigne, l'hôte fournit une
observation de l'ensemble acceptable situé à l'extérieur.
`resolveSteeringRegion` choisit un point de sortie révisé
et la composition l'utilise avec ARRIVE. L'appartenance
porte sur l'ensemble acceptable. Un corps déjà à l'extérieur
peut garder sa position si elle satisfait ce but. L'hôte
décide des points acceptables et des autorisations de sortie.
Les obstacles physiques restent contrôlés pendant la phase
et son repli.

Pour un détour, le monde de forces reçoit les volumes
exclus avec sa géométrie. L'hôte ou le planificateur fournit
le trajet, puis la préparation vérifie la phase nominale
et le repli. La même autorité applique les étapes admises
et attend les reçus. Une phase obstruée refuse avant effet.
La répulsion seule exprime une préférence de vitesse. Une
zone de consigne peut autoriser une sortie de l'intérieur,
alors qu'un solide sert au contrôle des collisions.
[Reynolds, Flee et Obstacle Avoidance](https://www.red3d.com/cwr/steer/gdc99/) ·
[Nav2, Keepout Zones](https://docs.nav2.org/rolling/tutorials/general_tutorials/navigation2_with_keepout_filter/navigation2_with_keepout_filter/) ·
[LaValle, Checking a Path Segment](https://lavalle.pl/planning/node217.html)

Le banc de développement emploie des boîtes fixes, le
support coplanaire et le volume de forces sous gravité
uniforme. Le choix des sorties réutilise le
[résolveur régional](kernel.md#steering-region-target) et
son budget, en O(N) pour N points. La répulsion utilise
O(1) calcul et mémoire. Les coûts du détour et des
contrôles physiques appartiennent à leurs propriétaires.

Au sol et en volume, la sortie choisie permet au corps
entier de quitter la zone puis de s'arrêter. Un corps
déjà au repos à l'extérieur conserve sa pose. Le détour
fourni suit six phases sous la même autorité et se termine
au repos après 24 pas de forces en 3 s. La projection
d'évitement modifie les vitesses et le point d'arrêt
se trouve à 0,084042311 unité du centre, dans une zone
d'arrivée de rayon 0,125. L'approche directe, la sortie
obstruée et l'échantillon de sortie périmé sont refusés
avant déplacement.

Les 20 tests ciblés passent sur Windows et Linux. Les quatre
cas d'évitement spatial passent aussi avec le banc et le modèle
Studio instrumentés sous ASan/UBSan. Formatage et nommage du
banc vérifiés. Voir la [portée reproductible](../tools/test/DEVELOPMENT.md).

<a id="local-steering-desktop"></a>

### Steering local dans la fenêtre — T24k

Le scénario Studio réutilise l'horloge, la fenêtre et le rendu des
parcours existants. Il pilote le même hôte de forces en Ground ou
Volume. Le corps vert suit l'observation de l'hôte. Le corps orange
montre le dernier échantillon disponible de l'acteur indépendant.
La croix violette matérialise la cible. L'inspecteur distingue
les deux phases confirmées d'une arrivée à la cible.

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','ground','--local-steering','retarget'
```

Sous Linux, utiliser `bash tools/studio/run.sh --domain volume
--local-steering retarget`. Les deux lanceurs acceptent `ground`
et `volume`, avec `retarget`, `signal-loss` ou `revoked`.
`retarget` change la cible à la frontière confirmée sous le même
propriétaire. `signal-loss` conserve le dernier échantillon et
règle l'arrêt après freinage. `revoked` maintient l'observation
à la frontière avec un reçu inconnu et le motif de révocation.
La configuration de développement est dans
[`local_steering.json`](../tools/studio/config/local_steering.json).
L'ajout du marqueur coûte six sommets dans le quota de rendu.
Le scénario place le voisin hors du virage pour rendre la
réponse à la nouvelle cible visible. Les bornes de déplacement,
le contrôle continu et la validation du corps s'appliquent.
Les cas d'interception du [banc physique](#external-force-admission)
gardent leur couverture distincte.

Sur les deux backends, la jonction est confirmée à 0,5 s avec
le propriétaire `31/1`. À 1 s, Ground observe
`(0.750000, 0, 0.375000)` et Volume
`(0.750000, 5.265165, 0.265165)`, avec le contrôle libéré.
En perte de signal au sol, l'échantillon reste daté de 0,25 s.
Le corps freine sur 0,281250 unité et s'arrête à 0,875 s.
En révocation en volume, le temps reste à 0,5 s, le propriétaire
est encore `31/1` et le reçu est inconnu.

Les 24 tests ciblés passent sous Windows et Linux. Les quatre
catégories du contrôle passent aussi sous ASan/UBSan Linux.
Windows/D3D11 et Linux/X11 sous Xvfb/Mesa ont exécuté quatre
scènes graphiques chacun, un refus de capture hors quota et
la régression du trajet Volume autour de l'obstacle. Les
dix images à 900 × 650 montrent le rendu et les reçus attendus.
Le pilote Windows utilise le repli sans couche de débogage.
Le formatage et le nommage des sources C++ modifiées sont
vérifiés. La base Linux couvre 48 fichiers Studio sur 49.
`force_permit_coordination.h` est hors couverture et hors lot.
[Portée et reproduction](../tools/test/DEVELOPMENT.md)

Le scénario est borné à deux phases de translation ou au freinage.
Le corps finit la seconde phase avec la vitesse observée par l'hôte.
Le déplacement après cette frontière, le steering en rotation et
la physique Minecraft restent à qualifier.

<a id="external-nominal-fallback"></a>

### Repli après perte d'observation — T21b/D110

L'hôte conserve la révision de la borne de déplacement, l'heure
de départ et la version du corps liées à la preuve D109. Une
demande d'arrêt sans nouvel échantillon peut terminer la phase
déjà vérifiée, avec le maintien terminal couvert. Le reçu d'arrêt
est publié lorsque le corps a effectivement atteint ce point
au repos. Le crédit physique et les contrôles géométriques
continuent de s'appliquer à chaque pas.

L'horloge doit représenter exactement les deux extrémités de
l'intervalle par rapport au départ de la phase. Une somme bornée
par FastTwoSum vérifie cette condition en **O(1)**. La révision
de la borne est vérifiée avant publication. Une perturbation
ou un freinage différent commencé retire la preuve. Ces cas
conservent la dernière observation et l'autorité si l'arrêt
ne peut être établi. Un marqueur **O(1)** suffit, hors polynôme
et reçus que l'hôte conservait déjà. Le repli s'arrête à
l'endpoint, avec le seul maintien déjà couvert.

Les approches de repli supervisé, le calcul de l'occupation
et les contraintes de freinage motivent ces frontières.
[Bak et al.](https://www.taylortjohnson.com/research/bak2014rtss.pdf) ·
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Fox et al.](https://www.ri.cmu.edu/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf)

Le banc rejoint le point d'arrêt à 2 s malgré une perte de
données après le départ. Une révocation, une impulsion et un
pas à l'horloge inexacte refusent tout effet sous l'ancienne
preuve. Les quatre cas externes et neuf régressions passent
sur Windows et Linux. Les quatre cas passent aussi sous
ASan/UBSan Linux. Le format et le nommage ciblé passent.
La fenêtre et le raccord au propriétaire de parcours restent
à qualifier.

<a id="external-volume-desktop"></a>

### Voisin indépendant dans la fenêtre Volume — T21b/D111

Les trois scènes passent par le parcours Volume, le simulateur et
l'autorité existants. Le voisin suit sa propre loi à la même horloge
physique. L'inspecteur distingue le corps piloté, le dernier
échantillon daté du voisin, la validité de la borne de déplacement
et le reçu de commande. Le rendu dessine les formes du voisin à
la dernière position observée. La scène fixe la couverture de son
capteur et utilise des phases au repos avec un pas binaire de 0,125 s.

Les garanties du banc supposent une population connue. La recherche
prépare son détour autour de la géométrie statique. Le voisin
intervient à l'admission physique de la trajectoire. La replanification
autour d'un voisin et la physique Minecraft restent à qualifier.
[PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/Simulation.html) ·
[Dear ImGui](https://github.com/ocornut/imgui/blob/master/docs/FAQ.md) ·
[ROS message_filters](https://docs.ros.org/en/rolling/p/message_filters/doc/index.html)

```powershell
.\tools\studio\run.ps1 -StudioArguments '--domain','volume','--neighbor','passage'
```

Les variantes `conflict` et `signal-loss` s'ouvrent avec la même
commande. En fenêtre Windows/D3D11, le passage atteint la destination
à 22 s simulées. Le conflit publie un refus de couverture à 0 s,
avant le premier effet. Après perte d'observation, le corps termine
le repli vérifié à 2 s, au repos, avec son reçu d'arrêt. Les trois
cas terminent avec l'autorité libérée. Les captures du passage et du
repli montrent le reçu et l'horodatage, figé à 0 s pour la perte de
signal. Le pilote D3D11 standard a pris le relais de la couche de
débogage sur ce poste.

Les trois catégories et huit régressions CPU directes passent sur
Windows et Linux. Les trois catégories passent sous ASan/UBSan
Linux. Le format C++ et le nommage ciblé passent.
[Portée des tests](../tools/test/DEVELOPMENT.md)

<a id="external-departure-detour"></a>

### Détour après un refus avant le premier effet — T36a

Le scénario `--domain volume --neighbor detour --scenario forward` utilise
le même voisin que `conflict`. Le profil du scénario autorise une reprise
par intention. L'hôte associe le refus de la preuve externe à son reçu de
départ et à la révision de la borne. SceneJourney attend un reçu réglé et
vérifie la pose au repos, l'absence de propriétaire, la version, l'heure et
la fraîcheur de l'observation avant de lancer la recherche suivante.

La nouvelle recherche masque le mouvement refusé, identifié par le modèle,
les deux états, le corps et la durée. La vue emprunte le monde physique et
réutilise le provider Volume, le registre et la destination. Le filtre est
retiré avant la transmission du plan à l'exécution. L'hôte contrôle de
nouveau le balayage et le maintien terminal de chaque commande. Le refus
reste lié à cet épisode de recherche et à cette observation. La mémoire
propre au refus est O(1), et le filtre coûte O(1) par candidat, hors
validation, solveur et allocateur. La reprise conserve les grants cumulés.

Les deux parcours ci-dessous ont le même but. Le voisin de comparaison
se déplace à l'écart du segment direct. Les mesures PMR comprennent les
allocations du monde de test, du plan et de la preuve. Elles excluent le
RSS et les objets qui utilisent l'allocateur ordinaire.

| Parcours | Arrivée simulée | Navigation (crédits) | Hôte (crédits) | Pic PMR (octets) |
| --- | ---: | ---: | ---: | ---: |
| Direct | 2 s | 260 | 481 | 2 840 |
| Refus puis détour | 4 s | 656 | 1 239 | 2 840 |

Un graphe à portée réduite conserve le départ intact quand aucune route
alternative ne peut être préparée. Un reçu inconnu et une borne révoquée
sont exercés sur le cache de reçus de l'hôte. La perte de signal après
engagement suit le repli observé. Une attente ou une recherche
par intervalles sûrs exigerait sa propre couverture temporelle.
[Dellin et Srinivasa, validation d'arcs](https://arxiv.org/abs/1603.03490) ·
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Koenig et Likhachev, réparation du graphe](https://publications.ri.cmu.edu/d-lite).

Les 19 tests ciblés passent sur chacun des deux OS, avec les mêmes
compteurs. Les deux variantes de détour, la perte de signal et le test
de reçu de l'hôte passent sous ASan/UBSan Linux. Le scénario Xvfb atteint
la position (14, 4, 4) à 4 s, au repos et avec l'autorité libérée.
Le formatage épinglé et le nommage des 12 fichiers C++ modifiés passent
via sept unités Linux. Les autres unités restent hors périmètre.
[Commandes ciblées](../tools/test/DEVELOPMENT.md).

<a id="external-transition-detour"></a>

### Détour après un arrêt confirmé à la jonction — T36b

Le scénario `--domain volume --neighbor transition-detour --scenario forward`
place un solide éloigné qui divise le volume libre. Le premier segment
est appliqué avant que le voisin empêche l'admission de la transition.
Le reçu du refus identifie l'ancien propriétaire, la commande et la
borne du voisin. Le conducteur demande l'arrêt par l'autorité existante.

Le reçu d'arrêt est d'abord inconnu et l'ancien propriétaire reste engagé.
Le pas de sûreté valide le maintien au repos. Il règle ensuite l'arrêt
avec une nouvelle version et libère le propriétaire. À pose et heure
identiques, la preuve du refus est admissible pour une recherche depuis
cette nouvelle observation, sous la même borne externe. Le détour
réutilise le filtre et les grants de T36a. La commande suivante reçoit
une nouvelle preuve de l'hôte. Une annulation pendant le règlement
laisse le corps arrêté. Une modification de la pose ou de l'heure
invalide le refus ancien et exige une preuve au nouveau départ.

| Parcours | Arrêt simulé | Arrivée simulée | Navigation (crédits) | Hôte (crédits) | Pic PMR (octets) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Traversée dégagée | — | 6 s | 2 305 | 1 608 | 3 016 |
| Transition refusée puis détour | 2 s | 12 s | 27 857 | 3 380 | 12 680 |

Le coût du détour comprend le préfixe, le refus, le règlement et le
second plan. Les deux cas partagent la géométrie et la destination.
Le voisin du cas dégagé emprunte une ligne distincte. Le pic PMR suit
le monde, les requêtes et les preuves du banc, hors RSS et objets
alloués par l'allocateur ordinaire. L'information retenue pour le refus
est O(1). Les résultats concernent le profil Volume à jonctions au repos.
[Hönig et al., progression observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[RFC 5531, corrélation et effet inconnu](https://www.rfc-editor.org/rfc/rfc5531.html#section-5) ·
[Phillips et Likhachev, portée temporelle](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf).

T36 est qualifiée pour ces parcours Volume. Les 21 tests ciblés passent
sur Windows et Linux. Les cinq cas instrumentés passent sous ASan/UBSan
sur Linux. Sous Xvfb, la variante `transition-detour` atteint (14, 4, 4)
à 12 s simulées et publie un reçu d'arrivée avec le corps au repos et
le propriétaire libéré. Le formatage épinglé et le nommage des dix
fichiers C++ modifiés passent via cinq unités Linux. Les autres unités
restent hors périmètre. [Commandes ciblées](../tools/test/DEVELOPMENT.md).

<a id="external-shifted-stop"></a>

### Détour après un arrêt déplacé — T138

Le banc applique une impulsion pendant le règlement du reçu d'arrêt.
Le freinage déplace le corps et avance son horloge. Le reçu d'origine
reste inconnu tant que l'hôte ne prouve pas le maintien au repos. Seul
le reçu corrélé qui confirme la libération permet d'ouvrir un nouveau
plan depuis cette pose, avec le même but et les budgets restants.

Le reproducer initial vérifiait le voisin au départ du nouveau trajet.
Le premier segment passait, puis la transition suivante était refusée
à 4,03125 s. Pour le voisin affine de Studio, la reprise utilise
maintenant une enveloppe spatiale conservatrice pour toutes les phases
du trajet. L'intervalle des départs nominaux est borné par le nombre
de phases autorisé et la plus longue durée déclarée. Le balayage du
centre du voisin est élargi par les deux rayons maximaux, la marge,
l'erreur de suivi et le déplacement maximal couvert par le contrôle
local. Chaque phase passe aussi la validation de géométrie du monde.
L'hôte vérifie la trajectoire intégrée et son maintien à l'admission
de chaque commande selon l'observation et l'horloge effectives.

Le filtre se prépare en O(D) crédits pour D durées déclarées et retient
une seule boîte. Chaque phase ajoute une comparaison de boîtes et un
appel borné aux limites de sa trajectoire. L'ancienne exclusion exacte
reste applicable quand la pose, l'heure et la borne du voisin sont
identiques. Une recherche dans des intervalles sûrs pourrait accepter
un passage que l'enveloppe conservatrice écarte, avec des états
temporels et une autre qualification. Un contrôle du seul premier
segment laisse les transitions suivantes sans contrainte de reprise.
Cette approche couvre un voisin affine dans Studio. Elle peut refuser
des détours réalisables et laisse les autres modèles d'observation et
la planification temporelle dans le backlog.
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., progression physique observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[RFC 5531, corrélation et effet inconnu](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

Sur Windows et Linux, le corps s'arrête à 2,03125 s en
`(4, 4, 3.990234375)`. La reprise en cinq phases atteint le but
à 12,03125 s sans propriétaire restant. Le banc mesure 22 763 crédits
de navigation, 3 423 crédits hôte et 9 288 octets de pic PMR sur ce
parcours. L'annulation empêche la reprise. Le quota épuisé laisse la
pose d'arrêt confirmée. Si l'observation disparaît avant la preuve du
maintien à la nouvelle pose, le reçu reste inconnu et l'autorité
initiale demeure engagée.

Les sept tests Volume ciblés passent sur les deux plateformes. Les
deux cas d'arrêt déplacé, l'arrêt sans déplacement et la perte
d'observation passent aussi sous ASan et UBSan Linux.
[Commandes ciblées](../tools/test/DEVELOPMENT.md).

<a id="studio-regional-group-course"></a>

### Parcours régional conjoint avec trois corps — T57

Le pilote prend une liste de couloirs bornée par la configuration du groupe
et par l'encodage du calendrier. Chaque corps garde son hôte, ses fenêtres
et ses reçus. Les leases de la même région partagent le détail immuable.
Le pilote réserve les lectures de reçus avant l'application physique et
garde les fenêtres sortantes jusqu'au règlement du dernier reçu. La vue
desktop conserve les deux premières observations et le pilote expose les
observations par membre au banc.

La transaction porte sur le créneau entier. Une décomposition par paires
exigerait une preuve supplémentaire des interactions entre paires. Une
route physique complète augmenterait la résidence avec sa longueur.
L'horizon régional, le détail partagé et le règlement suivent les décisions
P01–P03 de T57. [Li et al.](https://arxiv.org/abs/2005.07371) ·
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

Le banc Volume suit les trois positions et les trois horloges à chaque
frame. Le troisième corps traverse une frontière à pose constante pendant
que les deux autres se déplacent. Le banc diffère son reçu et vérifie que
la résidence reste protégée. Un plafond de fenêtres dimensionné pour la
paire et une intersection des trajectoires refusent chacun le créneau
avant le moindre effet. Le banc vérifie la libération des leases à
l'arrivée et après ces refus.

| Corps × passages | Pic fenêtres (o) | Pic tuiles (o) | Pic régional (o) | Résumés (o) | Tuiles construites | Travail navigation | Travail physique |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 × 2 | 768 | 812 | 1 328 | 320 | 3 | 4 443 | 3 262 |
| 3 × 2 | 1 152 | 812 | 1 712 | 480 | 3 | 5 664 | 5 178 |
| 3 × 8 | 1 152 | 812 | 1 712 | 1 632 | 9 | 19 483 | 20 678 |

Ces compteurs Linux mesurent les allocations régionales et le travail chargé
par les grants. Les maxima des fenêtres et des tuiles peuvent être atteints
à des instants différents. Les résumés restent des données de l'itinéraire.
Cette première unité exigeait une phase préparée par segment et un
créneau complet au-delà de la paire.

Validation de cette unité. Les 56 tests régionaux passent sur Windows et
Linux. Le parcours à trois, le rattachement, le parcours Volume à deux,
le freinage Ground et les refus de la paire passent aussi sous ASan/UBSan
sur Linux.

<a id="multi-agent-qualification-baseline"></a>

### Qualification de la coordination multi-agent — T176

U02, U07, U09 et U16. Rejouer les contrats de coordination et d'exécution
sur les mêmes propriétaires pour Ground et Volume. Le calendrier décide
qui avance ou attend. La préparation vérifie les trajectoires et les corps
avant admission. L'hôte applique les commandes et le rejeu avance après
confirmation des reçus. Une vitesse locale admissible seule ne garantit
pas l'arrivée, et un faible écart mesuré entre deux poses ne remplace pas
le contrôle continu du balayage.

La comparaison couvre le contre-flux avec refuge et le refus lorsque le
refuge manque, puis l'attente sérialisée dans les deux ordres sur deux
routes en conflit. Le sous-groupe exerce l'avance simultanée avec un
coéquipier maintenu à l'arrêt. Un acteur indépendant est traité sous la
borne hôte avec arrivée, interception, couverture perdue ou révoquée et
freinage confirmé. L'alternative d'une seule vague est aussi exercée. Le
croisement de deux couloirs la rend inadmissible avant le premier effet.
La qualification concerne les routes, horizons et modèles hôtes des bancs.
[Stern et al., conventions MAPF](https://arxiv.org/abs/1906.08291) ·
[Van den Berg et al., faisabilité locale ORCA](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[LaValle, coordination le long de chemins](https://lavalle.pl/planning/node325.html).

Les cinq contrats natifs et les huit scénarios Studio ciblés passent
sur Windows et Linux x64. Le calendrier sélectionne cinq créneaux dans
les variantes de goulet Ground et Volume. Le transfert d'autorité
et le refus sous quota sont vérifiés séparément. Les compteurs
ci-dessous concordent.
Le pic des fenêtres et celui du détail séparent les dépenses par corps
des données partagées. Les résumés régionaux grandissent avec le nombre
de passages. Le pic PMR agrège les allocations suivies par l'hôte du
banc et inclut sa préparation. Il se distingue du RSS du processus.

| Domaine et scénario | Fenêtres (o) | Détail (o) | Pic PMR (o) | Navigation / physique (crédits) |
| --- | ---: | ---: | ---: | ---: |
| Ground, 3 corps et 2 passages | 2 016 | 154 968 | 322 720 | 968 011 / 2 565 |
| Ground, 8 corps et 2 passages | 5 376 | 154 968 | 371 040 | 1 116 480 / 9 448 |
| Ground, 16 corps et 2 passages | 10 752 | 154 968 | 448 384 | 1 323 664 / 27 748 |
| Ground, 8 corps et 32 passages | 5 376 | 154 968 | 386 400 | 4 646 500 / 145 768 |
| Volume, 8 corps et 32 passages | 3 072 | 248 | 243 288 | 215 848 / 231 184 |

Le plafond Ground de 3 500 000 crédits arrête le groupe au repos après
22 passages et 176 transferts confirmés. Le cas complet termine les
32 passages et les 256 transferts. Le reçu différé retient les protections
et le détail jusqu'au règlement. Le suivi des 8 et 32 passages atteste une
résidence stable des fenêtres et du détail pour le même groupe. Les mesures
du corpus et les [profils CPU](kernel.md#measured-navigation-envelope)
définissent l'enveloppe qualifiée. L'échelle d'un monde de production et un
acteur dont la couverture est inconnue restent hors de cette enveloppe.
Le [croisement physique 2D](kernel.md#planar-coordinated-crossing) complète
les témoins Ground et Volume avec attente explicite. Les
[cinq catégories du paquet Java](build.md#multi-agent-installed-java)
qualifient en plus le rejeu, les refus, les reçus et le voisinage depuis
le consommateur JNI. T176 est qualifié dans ces limites.
[Périmètre ciblé](../tools/test/DEVELOPMENT.md).

<a id="studio-regional-population-scale"></a>

### Coordination régionale de 3, 8 et 16 corps — T64

Le banc réutilise le contrôleur régional, deux passages et une
seule vague par passage. La largeur des tuiles et leur résolution
restent fixes lorsque le nombre de couloirs passe de 3 à 8 puis 16.
Chaque corps arrive à son but déclaré, au repos et sans autorité
restante. Un reçu de transfert inconnu retient les baux et le détail
pour tous les membres jusqu'au règlement. À 16 corps, le quota
dimensionné pour huit refuse la préparation sans modifier les corps.
Avec huit corps, les deux premiers couloirs se croisent dans le cas
de contention. Le calendrier refuse l'unique vague avant admission.

| Domaine | Corps | Fenêtres vivantes (o) | Pic détail (o) | Pic préparation régionale (o) | Pic PMR hôte (o) | Navigation / physique (crédits) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 3 | 366 624 | 157 928 | 387 152 | 555 808 | 2 945 980 / 2 565 |
| Ground | 8 | 977 664 | 157 928 | 998 192 | 1 217 408 | 3 147 199 / 9 448 |
| Ground | 16 | 1 955 328 | 157 928 | 1 975 856 | 2 276 000 | 3 437 303 / 27 748 |
| Volume | 3 | 1 152 | 176 | 1 328 | 172 052 | 4 606 / 3 966 |
| Volume | 8 | 3 072 | 176 | 3 248 | 226 432 | 13 529 / 14 464 |
| Volume | 16 | 6 144 | 176 | 6 320 | 313 472 | 31 661 / 41 876 |

Le détail partagé garde le même pic. Le maximum des fenêtres
actives représente 122 208 octets par corps Ground et 384 en
Volume sur ce corpus. Les résumés passent de 480 à 2 560 octets,
et le pic du snapshot de population de 1 036 à 3 896 octets.
Le pic PMR hôte inclut le tampon de transaction et les demandes
des propriétaires qui utilisent sa ressource. Ces pics peuvent
se recouvrir. Le RSS et les allocations hors PMR sont distincts.

Par corps et par passage, le coût physique Ground évolue de
428 à 591 puis 867 crédits. Volume évolue de 661 à 904 puis
1 309 crédits. La navigation Ground évolue de 490 997 à
196 700 puis 107 416 crédits par corps et passage, avec
amortissement du détail. Volume évolue de 768 à 846 puis 989.

| Corps | Paires possibles par phase | Calendrier, bornes / voisinage / balayages | Admission, bornes / voisinage / balayages |
| ---: | ---: | ---: | ---: |
| 3 | 3 | 12 / 84 / 32 | 0 / 84 / 20 |
| 8 | 28 | 32 / 544 / 252 | 0 / 544 / 140 |
| 16 | 120 | 64 / 2 112 / 1 020 | 0 / 2 112 / 540 |

Les crédits de séparation concordent entre Ground et Volume.
Le vérificateur commun charge les balayages d'intervalles et
les bornes supplémentaires. Il examine chaque paire interne
une fois par preuve, avec un coût dépendant du découpage des
intervalles. Les colonnes expriment des crédits de travail.
L'admission utilise les trajectoires
intégrées et les bornes analytiques de l'actuateur. Le
branchement de télémétrie retient un nombre constant de compteurs
et ne construit ni trace ni journal par paire.

Les scènes qualifient des groupes synchronisés dans l'hôte de
forces Studio, avec un cas de conflit, un quota réduit et
un reçu différé. Les résultats couvrent cette géométrie et
ces densités. Les 16 contrôles ciblés passent sous Windows
et Linux et quatre catégories passent sous ASan/UBSan Linux.
[Périmètre des tests](../tools/test/DEVELOPMENT.md) ·
[van den Berg et al.](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf) ·
[Hönig et al.](https://ojs.aaai.org/index.php/ICAPS/article/view/13796) ·
[Turpin et al.](https://roboticsproceedings.org/rss09/p30.pdf) ·
[Kalibera et Jones](https://kar.kent.ac.uk/33611/)

<a id="studio-ground-shared-samples"></a>

### Échantillons Ground partagés entre fenêtres — T65

Le détail Ground construit une seule table immuable des offres
et son index par tuile. Les fenêtres gardent les ancres exactes,
leurs choix de mouvement, leur identité de corps et le bail
du détail. La vue contrôle séparément la révision du sampler
du corps et celle de la table. Le sampler partagé du provider
utilise les mêmes plateformes, repère et profil que les corps
de la scène. La géométrie, les contacts et les preuves physiques
restent évalués sous les contrats existants.

Pour G corps, N offres et H ancres par vue, le stockage des
états passe de O(G × (N + H)) à O(N + G × H), hors choix
de mouvement et contrôles fixes. La construction de l'index est
partagée. À la requête, les H ancres précèdent les offres
échantillonnées. La vue garde le même encodage des actions.
Une étendue combinée hors borne impose le parcours sans
élagage pour conserver le refus numérique.

| Corps | Fenêtres Ground avant → après (o) | Pic PMR hôte avant → après (o) | Navigation avant → après (crédits) |
| ---: | ---: | ---: | ---: |
| 3 | 366 624 → 2 016 | 555 808 → 366 520 | 2 945 980 → 2 920 145 |
| 8 | 977 664 → 5 376 | 1 217 408 → 414 120 | 3 147 199 → 3 068 614 |
| 16 | 1 955 328 → 10 752 | 2 276 000 → 490 312 | 3 437 303 → 3 275 798 |

Les deux fenêtres retiennent 672 octets par corps dans ce
corpus. Le pic du détail Ground passe de 157 928 à 198 600
octets, avec la table mutualisée sous le plafond du détail
existant. Le pic de préparation régionale est de 199 048
octets aux trois tailles. Les crédits physiques et les
compteurs des deux preuves de séparation restent identiques
au [banc T64](#studio-regional-population-scale).

En Volume, les fenêtres et les crédits gardent les valeurs
T64. Le détail augmente de 32 octets pour les deux tuiles, dus à
la place du handle optionnel dans leur structure commune.
Les chiffres portent sur les octets demandés au PMR.
Les 15 contrôles natifs et les 45 contrôles Studio passent
sur Windows et Linux. Huit cas passent sous ASan/UBSan Linux.
Format et nommage vérifiés.
[Oracle natif et attribution des octets](kernel.md#ground-shared-sample-set) ·
[Périmètre des tests](../tools/test/DEVELOPMENT.md) ·
[Detour, contexte de requête](https://recastnav.com/classdtNavMeshQuery.html) ·
[Botea et al., HPA*](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[Pivtoraiko et al.](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf)

<a id="studio-long-regional-group"></a>

### Huit corps sur 8 et 32 passages régionaux — T131

Le banc de forces conserve la même tuile, la même résolution, les
mêmes huit corps et les mêmes plafonds physiques. Le reçu inconnu
arrive après quatre passages sur le parcours court et seize sur le
long. Il conserve les autorités engagées et les baux des deux côtés
du transfert. Le règlement confirme chaque transfert une fois. Les
256 transferts du parcours long se terminent par huit arrivées au
repos sans propriétaire ni fenêtre résidente. L'identité d'exécution
est comparée autour du transfert différé. Après une arrivée locale
réglée, le passage suivant peut admettre le corps à nouveau au repos.

| Domaine | Passages | Distance | Fenêtres au pic (o) | Détail au pic (o) | Pic régional (o) | Résumés (o) | Pic PMR hôte (o) | Navigation / physique (crédits) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 8 | 20 | 5 376 | 198 600 | 200 616 | 4 352 | 420 976 | 9 437 420 / 36 712 |
| Ground | 32 | 80 | 5 376 | 198 600 | 200 616 | 16 640 | 433 264 | 34 921 064 / 145 768 |
| Volume | 8 | 20 | 3 072 | 208 | 3 280 | 4 352 | 229 808 | 53 993 / 57 808 |
| Volume | 32 | 80 | 3 072 | 208 | 3 280 | 16 640 | 242 096 | 215 849 / 231 184 |

Le pic régional et les fenêtres restent identiques aux deux longueurs.
Le pic PMR hôte augmente de 12 288 octets, comme la capacité retenue
des résumés. Ces compteurs mesurent les allocations prises en charge
par les ressources PMR. Les entrées de test, la pile et les métadonnées
de l'allocateur relèvent du processus.

Au sol, le détail passe de 9 à 33 constructions et de 8 517 708 à
31 231 596 crédits, soit 89,4 % de la navigation à 32 passages.
Le plafond standard de 30 millions arrête les huit corps après
27 passages et 216 transferts confirmés, au dernier repos et sans
bail restant. Le banc fixe explicitement 40 millions de crédits de
navigation pour comparer les parcours complets. Les valeurs par
défaut et les plafonds de mémoire et de physique sont identiques
à ceux du banc initial. Le refus de mémoire et le conflit continuent
de refuser la publication du passage concerné.

Les 11 régressions régionales ciblées passent sous Windows et Linux
avec les mêmes compteurs. Quatre cas passent avec le modèle Studio
instrumenté ASan et UBSan sous Linux. Le formatage épinglé passe et
clang-tidy 22 analyse 132 fichiers à partir de 37 unités Studio sous
Linux, sans diagnostic. Les 279 autres fichiers sont hors de cette base.
L'audit Windows s'arrête dans les en-têtes MinGW de la partie graphique.

Une [capture CPU Linux Debug](evidence/t131-regional-ground.zip) conserve
le FlameGraph, son manifeste et les compteurs du même rejeu Ground.
`perf` échantillonne à 99 Hz sur un seul processus. Les piles qui
contiennent `PassageMap::load` représentent 9,45 % du poids échantillonné.
Une branche visible de `ProposalIndex::walk` porte 32,62 % de ce poids
en incluant ses appels. Une trame non résolue apparaît dans des piles
qui représentent 97,56 % du poids. La capture indique où séparer le
coût de recherche de celui des validations appelées. Elle ne permet
pas d'attribuer les coûts exclusifs, ni d'assimiler les crédits de
construction au temps CPU. L'archive compressée occupe 45 380 octets.
[Gregg, lecture des poids inclusifs](https://www.brendangregg.com/flamegraphs.html).

[Périmètre des tests](../tools/test/DEVELOPMENT.md) ·
[Botea et al., abstraction hiérarchique](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[Hönig et al., exécution sous contraintes physiques](https://www2.cs.sfu.ca/~hangma/pub/icaps16.pdf) ·
[Herlihy et Wing, validation d'effets](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Kalibera et Jones, mesure de performance](https://kar.kent.ac.uk/33611/).

<a id="studio-equivalent-regional-detail"></a>

### Détail physique partagé entre deux fenêtres — T136

La fenêtre de destination et sa précédente ont des tickets distincts
et désignent le même indice de tuile dans le parcours Studio. Cet
indice fixe le repère et les bornes pour la scène et le profil du
propriétaire. La révision du détail physique combine l'identité de
tuile avec l'époque de collision. La disponibilité peut avancer le
ticket de fenêtre indépendamment. Les sources de mouvement continuent
de porter leur ticket régional et leurs ancres propres.

La seconde fenêtre vérifie son ticket et consomme son crédit
d'acquisition avant de prendre le détail déjà résident dans l'autre
case. Deux baux distincts partagent un seul objet physique. La
libération du premier rend sa case disponible, même quand l'autre
bail conserve la tuile. Une édition refuse tant qu'un bail retient
la scène précédente. Une publication de disponibilité conserve les
tests de ticket courant, y compris quand la géométrie est déjà
résidente. Le partage reste en O(1) avec au plus deux cases et un
contrôle PMR par ticket équivalent. Le premier chargement doit
toujours construire le détail s'il n'existe pas de bail compatible.
Un cache global prolongerait sa rétention. Fusionner les tickets
lierait la fermeture des fenêtres et modifierait les révisions
des sources de mouvement.
[Detour, tuiles et références](https://recastnav.com/classdtNavMesh.html) ·
[WG21, alias et propriété partagée](https://eel.is/c++draft/util.smartptr.shared.const) ·
[RFC 9111, identité et validité avant réemploi](https://www.rfc-editor.org/rfc/rfc9111.html#section-4).

La sonde relève les deux acquisitions finales à 8 et 32 passages.
La dernière acquisition Ground passe de 884 760 crédits et
43 640 octets retenus à un crédit et 40 octets de contrôle.
Les deux détails résident simultanément à hauteur de 87 280 octets
avant et 43 720 après. En Volume, la dernière acquisition passe de
deux crédits et 104 octets à un crédit et 40 octets. Le pic de
détail Volume passe de 208 à 248 octets parce que le premier bail
équivalent est créé alors que la tuile précédente est encore
résidente. Les deux longueurs gardent le même pic dans chaque
domaine. Le pic Ground reste de 198 608 octets.

| Domaine | Passages | Builds avant → après | Crédits navigation avant → après |
| --- | ---: | ---: | ---: |
| Ground | 8 | 9 → 8 | 8 882 543 → 7 997 784 |
| Ground | 32 | 33 → 32 | 32 886 515 → 32 001 756 |
| Volume | 8 | 9 → 8 | 53 993 → 53 992 |
| Volume | 32 | 33 → 32 | 215 849 → 215 848 |

Les preuves, les reçus et les arrivées concordent. Sous 30 millions,
Ground s'arrête encore au repos après 29 passages et 232 transferts.
Le quota est atteint avant les deux acquisitions qui partagent
le détail. Le gain concerne le parcours complet.
[Captures et sonde T136](evidence/t136-equivalent-regional-detail.zip).

Les 36 cas ciblés passent sur Windows et Linux. Cinq catégories
directes passent sous ASan et UBSan Linux. Le test d'identité
exerce les deux ordres d'acquisition, l'indisponibilité, le
remplacement d'une case libre, le refus sous quota et la publication
après la libération des deux baux. Le formatage épinglé et le
contrôle de nommage sur les deux unités Studio modifiées passent.
[Portée de validation](../tools/test/DEVELOPMENT.md).

<a id="studio-regional-partial-course"></a>

### Traversées par sous-groupe avec maintien local — fin de T57

Le calendrier existant évalue les sous-groupes déclarés ou configurés
sur un passage. Il conserve la requête et son grant entre frames. Une
transaction couvre chaque créneau et vérifie le groupe entier. Les
membres qui restent à leur pose gardent un bail sur leur tuile courante
et utilisent une phase stationnaire à chaque segment. Le deuxième
maintien débute dans la même transaction que les transferts des autres
membres, sur la même horloge et après une preuve fraîche. Le dernier
reçu appliqué autorise la libération des fenêtres sortantes. Le pilote
conserve O(G) masques pour G membres, avec au plus G créneaux
progressifs et O(G) références de maintien. La recherche, les
comparaisons physiques et les callbacks consomment leurs grants.

Des transactions par sous-groupes indépendants demanderaient une
preuve intergroupe. Un transfert stationnaire utilise la couverture de
deux tuiles même si le corps n'en a besoin que d'une. Le créneau partiel
combine maintien local et transfert sous le même contrôle des corps,
dans l'horizon borné du passage. [Li et al.](https://arxiv.org/abs/2005.07371) ·
[Phillips et Likhachev](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al.](https://whoenig.github.io/publications/2019_RA-L_Hoenig.pdf)

En Volume, le même conflit refuse le passage imposé en un seul créneau
et passe en deux créneaux. Au sol comme en Volume, deux corps traversent
puis tiennent leur pose d'arrivée pendant que le troisième les rejoint.
Le banc observe les maintiens des deux côtés de la frontière, le reçu
différé, l'horloge commune, les destinations et la libération finale.
Le quota dimensionné pour la paire et une révision devenue périmée
sont vérifiés par les bancs associés du lot T57.

| Domaine × passages | Pic fenêtres (o) | Pic tuiles (o) | Pic régional (o) | Résumés (o) | Tuiles construites | Travail navigation | Travail physique |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Volume × 2 | 1 152 | 812 | 1 712 | 480 | 3 | 12 024 | 10 822 |
| Volume × 8 | 1 152 | 812 | 1 712 | 1 632 | 9 | 44 923 | 43 258 |
| Ground × 2 | 46 944 | 43 328 | 53 760 | 480 | 3 | 564 594 | 5 371 |

Le Volume conserve les mêmes pics qu'au créneau complet à trois. Le
deuxième créneau augmente les crédits physiques et de calendrier.
Les résumés augmentent avec la longueur parcourue. La variante
partielle qualifiée s'applique aux traversées préparées à une phase par
segment. Le [freinage pendant un créneau partiel](#studio-regional-partial-brake)
est qualifié séparément.

Qualification de T57. Les 95 tests régionaux, coordonnés et régressions
directes de la transaction passent sur Windows et Linux. Les six cas
ciblés sous ASan/UBSan passent sur Linux. Le périmètre et les commandes
sont décrits dans le [guide des tests](../tools/test/DEVELOPMENT.md).

<a id="studio-regional-partial-brake"></a>

### Fermeture et reprise pendant un créneau partiel — T58

Le freinage réutilise la transaction ForceGroup. Pour une traversée,
la fenêtre active doit encore être courante. Pour un maintien, la
phase active doit commencer et finir à la pose observée, déjà au
repos. Le modèle fournit alors une branche stationnaire. La
transaction prépare et balaie toutes les continuations jusqu'à la
même échéance avant de publier le premier effet. Le coût de stockage
temporaire des états, branches et traces est O(G) pour G membres.
Les vérifications de séparation, révisions et callbacks sont payées
séparément par le grant de freinage.

Le pilote ne retire le bail du maintien et les fenêtres des
traversées qu'après la confirmation de tous les reçus. La reprise
réutilise les observations confirmées et invalide les ports du
sous-groupe qui traversait. Les ports des corps en attente restent
disponibles. Des arrêts indépendants exigeraient la preuve
d'interactions entre leurs continuations. Le refus préventif de tout
créneau partiel retirerait la capacité de traiter une fermeture
en mouvement. [Hönig et al.](https://whoenig.github.io/publications/2019_RA-L_Hoenig.pdf) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Andreychuk et al.](https://ijcai.org/proceedings/2019/6)

Le banc ferme le passage après le transfert de deux corps, pendant
que le troisième reste dans sa tuile. Il observe les deux freinages,
le maintien à pose constante, le reçu différé, la reprise et les
trois destinations d'origine. Le scénario Volume à un crédit du
succès refuse avant publication et conserve les observations et
les baux engagés pour le règlement. Le refus de grant ne confirme
aucun arrêt.

| Domaine, deux passages | Travail navigation avant → avec fermeture | Travail physique avant → avec fermeture | Travail freinage et reçus | Scratch réservé (o) | Pic fenêtres (o) | Pic tuiles (o) | Pic régional (o) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ground | 564 594 → 928 140 | 5 371 → 6 180 | 118 | 131 072 | 46 944 | 43 328 | 53 760 |
| Volume | 12 024 → 15 009 | 10 822 → 12 283 | 150 | 131 072 | 1 152 | 812 | 1 712 |

Les pics régionaux restent ceux du même parcours sans fermeture.
Le scratch est la capacité configurée, les autres octets sont des
pics d'allocation. Cette qualification couvre une fermeture dans
l'hôte Studio avec couverture disponible pour la reprise.

Qualification de T58. Les 96 tests ciblés passent sur Windows et Linux.
Sept cas du binaire régional passent sous ASan/UBSan sur Linux.
Le [guide des tests](../tools/test/DEVELOPMENT.md) fixe le périmètre.

<a id="departure-link-inspection"></a>

## Inspection des franchissements au départ

Dans un trajet individuel, **Inspecter les liens** prépare la demande
courante et visite les offres émises depuis son départ canonique. Studio
affiche les offres admises, les refus, le coût de l'inspection et le
premier refus. L'exécution conserve l'autorité de mouvement.
La recherche utilise le reliquat du même crédit explicite. La liste
dépend du profil, de l'échantillonnage et de la révision du monde.
Une visite à la demande évite de stocker une liste à invalider pour
chaque corps et révision. La validation du balayage exclut les offres
qu'une simple distance entre les bords laisserait passer.

La visite native a passé ses tests ciblés sous Windows et Linux, dont
la comparaison avec les arcs de recherche, le balayage refusé, l'arrêt
volontaire et les changements de révision. Les trois tests ciblés du
diagnostic et des contrôles de Studio passent sous Windows.

[Mercuna, liens automatiques](https://mercuna.com/documentation/ground-nav-ue4-user-guide/#nav-links) ·
[Detour, connexions hors maillage](https://recastnav.com/structdtOffMeshConnection.html) ·
[OMPL, validation des mouvements](https://ompl.kavrakilab.org/core/stateValidation.html).


<a id="studio-regional-external-actor"></a>

### Un voisin autonome dans un passage régional — T59

L'hôte fournit les observations externes, leur repère, une région de
complétude et une borne de vitesse valable jusqu'à une échéance.
Le flux ajoute ses enregistrements sous le plafond du groupe.
L'index et le balayage existants traitent les traversées, les maintiens
et l'enveloppe des voisins externes. L'autorité de l'acteur autonome
reste chez son hôte. Les créneaux utilisant ce flux passent par
ForceGroup. Les observations de prévision alimentent la recherche
du calendrier. Une observation réelle couvre l'admission de chaque
départ, transfert et freinage.

La transaction garde une preuve de phase de taille O(1), liée à la
révision de la promesse et à la fin de l'intervalle vérifié. La perte
d'échantillon et la révocation de la promesse ont des effets distincts.
Le banc de perte d'échantillon atteint le repos au point de transfert
sous la preuve en cours, puis refuse le transfert. La révocation
interdit le pas suivant et laisse la dernière observation confirmée,
avec un résultat de couverture indécidable et des baux encore
protégés. Un freinage vérifié utilise des observations fraîches,
puis règle ses propres reçus.

La vitesse instantanée décrit un instant. Les déplacements futurs
exigent une borne. Une preuve réciproque exigerait une politique
compatible du voisin.
L'enveloppe de vitesse appliquée ici couvre les déplacements
possibles sur l'intervalle, au prix de refus conservateurs. Le
calendrier du banc utilise la loi affine de l'acteur pour les
prévisions. Un autre hôte doit fournir une prévision conservatrice
dans le repère du passage et garantir les limites qu'il publie.
[Van den Berg et al.](https://gamma-web.iacs.umd.edu/ORCA/) ·
[Phillips et Likhachev](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Fraichard et Asama](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf)

Le banc Volume suit trois corps sur deux passages partiels et un
quatrième corps autonome. L'interception de la pose maintenue refuse
le créneau avant tout effet. Le parcours libre, la perte d'échantillon
au transfert, la révocation en mouvement et le freinage avec reprise
qualifient les autres comportements. Les gardes de couverture sont
testées dans le modèle Studio. Le raccord Minecraft demeure distinct.

| Deux passages partiels Volume | Pic index (o) | Capacité d'entrée (o) | Pic régional (o) | Travail navigation | Travail physique | Freinage et reçus |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Référence | 1 036 | 648 | 1 712 | 12 024 | 10 822 | 0 |
| Voisin autonome | 1 256 | 864 | 1 712 | 12 298 | 10 910 | 0 |
| Voisin et fermeture | 1 256 | 864 | 1 712 | 15 336 | 12 393 | 161 |

Le pic index vient de la statistique d'allocation du snapshot natif.
La capacité d'entrée compte les enregistrements retenus entre captures.
Elle exclut le chevauchement temporaire des tampons pendant une croissance.
Le parcours régional et les réglages de preuve sont identiques dans
les deux premières lignes.

Les 108 tests ciblés passent sur Windows et Linux. Le nouveau banc
et sept régressions régionales passent sous ASan/UBSan sur Linux.
Le [guide des tests](../tools/test/DEVELOPMENT.md) fixe le périmètre.

<a id="studio-corridor-preferences"></a>

## Préférences de corridor dans Studio

Dans l’éditeur de parcours sol, volume et mixte, le sélecteur propose
le coût du modèle, la durée, le dégagement ou le compromis. L’auteur
renseigne la marge cible et le poids selon le mode. Le profil appelle
les [objectifs natifs](navigation.md#corridor-route-objectives). Studio
fournit la mesure de dégagement à partir du volume balayé par le corps,
des obstacles déclarés et des faces du domaine. Les supports sol sont des
contacts autorisés. Une fenêtre ancrée dont la couverture est incomplète
signale une donnée manquante. La borne peut être pessimiste sur un arc
courbe ou autour d’un corps composé. La mesure parcourt au plus les
obstacles déclarés sous crédit, avec une mémoire auxiliaire constante.

Si le lissage est refusé, une proposition initiale encore prête peut être
inspectée puis exécutée après une commande explicite de lecture ou de pas.
La vérification courante de l’admission s’applique toujours. Windows Debug
passe les trois tests de géométrie, parcours et édition et les trois
régressions de parcours ordinaires, de corps composés et de franchissements.
Les six cas passent aussi sous Linux avec les unités du modèle recompilées
et l’archive configurée du noyau complétée par ses unités modifiées.
Les trois tests de corridor passent sous Windows Release. Le binaire
desktop Windows est construit. Les tests pilotent le modèle sans rendu.
Le contrôle clang-tidy 22 à partir de la base Linux couvre les sept fichiers
C++ modifiés, sans diagnostic.

Sur Windows x64 (Ryzen 7 7735HS, MinGW GCC 13.1, Release), le pilote
`rgn.studio-journey profile-corridor <model|clearance> 8` a exécuté
20 séries appariées en alternant l’ordre, après deux paires d’échauffement
par mode. Chaque série prépare et exécute huit paires sol/vol jusqu’à
l’arrivée. La mesure inclut le lancement du processus et exclut le rendu.

| Mode | Médiane | p95 empirique | Crédits de navigation | Crédits physiques | Pic recherche |
| --- | ---: | ---: | ---: | ---: | ---: |
| Coût du modèle | 520,1 ms | 585,8 ms | 3 109 176 | 42 040 | 22 632 o |
| Dégagement, cible 0,25 | 459,5 ms | 524,2 ms | 2 565 044–2 565 050 | 39 360 | 22 632 o |

Les deux objectifs peuvent explorer et exécuter des trajets différents.
Ce résultat compare le parcours complet sur ces scènes. Le
[banc natif](navigation.md#corridor-scale-benchmark) complète la mesure
sur des graphes de 8 à 512 sections.

`rgn.studio-journey profile-corridor-frames <model|clearance> 12` utilise
les ordres de planification et de lecture et chronomètre `SceneJourney::frame`.
Chaque parcours se termine par une arrivée physique observée. Sur le même
poste Windows Release, trois séries alternées suivent une paire d'échauffement
par mode. Le pas de frame suit les paramètres de simulation de la scène.
Le rendu et la présentation de la fenêtre relèvent du bilan transversal.

| Étape | Mode | Frames par série | Médiane des médianes | Plage des p95 |
| --- | --- | ---: | ---: | ---: |
| Planification | Coût du modèle | 816 | 0,153 ms | 2,136–2,270 ms |
| Planification | Dégagement | 696 | 0,165 ms | 2,638–3,147 ms |
| Exécution | Coût du modèle | 6 864 | 0,0013 ms | 0,0018–0,0020 ms |
| Exécution | Dégagement | 6 960 | 0,0012 ms | 0,0020–0,0025 ms |

Le dégagement réduit le nombre de frames de recherche sur cette paire
de scènes et augmente le p95 de leur traitement. Le pic de recherche
est de 22 632 octets dans les deux modes. Les six tests ciblés incluent
géométrie, parcours, édition, corps composés et liens physiques.

<a id="studio-ranked-destinations"></a>

## Comparer des destinations

Dans une scène libre Ground, Volume ou mixte, ouvrir **Inspection →
Destinations**. Le panneau propose trois positions modifiables dans le
repère de la scène. Chaque ligne indique si l'hôte inclut la cible et
permet de saisir un coût terminal. En mode mixte, elle choisit aussi le
domaine. Le coût terminal s'additionne au score du trajet dans la même
unité. Les lignes affichent le coût du trajet et le coût total ainsi que
le statut retourné par le noyau.

**Classer les destinations** lance une seule recherche native, sous le
budget de navigation existant. Le résultat conserve la géométrie
immuable de la scène et les ancrages du classement. **Préparer** ouvre
le trajet sélectionné sur cette source avec le crédit restant. La
lecture utilise l'admission et l'exécution habituelles. Une édition
publiée invalide le classement. L'interruption annule une sélection
encore disponible. Les liens au sol et en vol conservent leurs états
d'entrée et de sortie, notamment les vitesses aux jonctions.

Le panneau effectue la comparaison pendant la frame de la demande.
L'adaptateur présente des cibles à vitesse nulle et propose au plus trois
lignes éditables. Les requêtes C++ et Java acceptent des listes selon
leurs quotas. La reprise des trajets Studio prédéfinis utilise leurs
propres intentions. Une destination choisie dans le classement peut
faire l'objet d'une nouvelle demande explicite après un arrêt.

Répéter une recherche par ligne revaliderait les mêmes arcs. Calculer
le score dans l'interface perdrait l'identité du graphe au moment de
préparer le trajet. Le panneau présente les données du modèle, qui
transfère la sélection au plan natif et partage les fournisseurs de
géométrie avec la scène. [Detour, recherche partagée sur le graphe](https://recastnav.com/classdtNavMeshQuery.html) ·
[Dear ImGui, exemple de tableau et d'actions par ligne](https://github.com/ocornut/imgui/blob/master/imgui_demo.cpp) ·
[C++ Core Guidelines, propriété partagée explicite](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptr).

Sous Windows Debug, les quatre catégories du classement et treize régressions
directes passent. Les parcours sélectionnés arrivent sur les scènes Ground,
Volume et mixtes avec une origine translatée. La scène mixte compare aussi
une cible aérienne à deux cibles au sol. Le modèle vérifie le filtre, le
coût terminal, la couverture, le quota et l'invalidation après édition.
Le binaire desktop démarre sur la scène mixte et exécute cinq frames.
L'interaction du panneau est testée au niveau des commandes du modèle.

<a id="studio-partial-navigation"></a>

## Trajet partiel et reprise après édition

Dans **Editer scene / profil**, le réglage **Trajet partiel** choisit la cause
autorisée, le modèle de maintien du profil hôte, sa durée et la progression
minimale. Dans une scène Volume, **Limiter la couverture Volume** règle la
boîte connue en coordonnées locales. Les commandes **Planifier** et
**Exécuter** préparent puis parcourent le préfixe. L'inspection affiche le
but initial, la cause, le coût et l'arrêt prévu, puis l'arrêt confirmé.

Après le maintien et le reçu de libération du corps, **Reprendre vers le
but** devient disponible. Une édition de la couverture valide la pose dans
la nouvelle scène. L'ordre de reprise conserve le but de la preuve, même
si la destination du brouillon a changé. Il ouvre une nouvelle demande
avec le crédit et le connecteur du profil courant. Le corps attend
l'exécution explicite de la proposition. Un support de destination dont
l'identité a changé donne un refus de révision visible.

Le modèle de scène garde la preuve et un seul résultat d'arrêt. Un trajet
mixte peut publier une édition au sol ou à partir d'un arrêt en vol validé.
Le préfixe conserve son maintien physique. Le lissage s'applique aux
trajets complets. Le suivi adaptable est incompatible avec ce mode dans
le planificateur statique.

Les cinq catégories passent avec les régressions directes. Le modèle
valide 27 contrats sous Windows Release et 13 sous Linux, y compris la
reprise mixte en vol, le refus de modèle, le crédit nul et la mutation du
support de destination. Le desktop démarre et rend quatre frames Volume
sous Windows et sous Linux avec Xvfb. Le raccord des commandes est vérifié
par les actions du modèle utilisées dans l'interface.

[Nav2, résultat partiel et point atteint](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/bt_plugins/actions/ComputePathThroughPoses/) ·
[MoveIt, états du corps et de la scène observés](https://moveit.picknik.ai/main/doc/concepts/planning_scene_monitor.html) ·
[ROS REP 105, continuité des repères](https://reps.openrobotics.org/rep-0105/).
