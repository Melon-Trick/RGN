# Navigation Studio

Les [scènes de foule reproductibles](tests/CROWD_MATRIX.md) permettent de tester
64 à 128 agents au sol/en vol, plusieurs destinations, profils et passages.
Le catalogue conserve aussi les blocages connus ; ses rapports et scènes sont
identiques entre le runner headless et l'import Studio.

Dans les propriétés d'agent, **Execution des actions** expose le délai maximal,
la gravité des arcs, le pas de vérification, les plafonds de points par action
et par plan, le dégagement au-dessus d'un bord et la tolérance du contrôleur.
Le contrôle **Projection max. des acces (cellules)** choisit la distance maximale
de déplacement des accès authored, en multiples de la plus grande dimension de
cellule. Zéro exige le point exact ; les obstacles et le corps restent contrôlés.
Les sept réglages hôtes appartiennent à `action_settings` dans les scènes de
schéma 12 ; les schémas 10/11 restent lisibles, l’omission du nouveau champ dans
11 hérite de deux cellules. Les anciennes scènes omettant le groupe retrouvent leurs défauts
du schéma de configuration. Le délai commence à l'engagement natif et inclut
l'approche du départ. Un quota insuffisant refuse la préparation sans désactiver
les vérifications. Le plafond par plan compte une fois les échantillons de chaque
action sélectionnée ; les copies de ces points et les courbes natives restent
hors de ce compteur. Il ne borne pas la mémoire totale du processus.
Le pas contrôle la vérification préalable par segments ; la courbe native garde
son évaluation temporelle, et chaque frame exécutée est contrôlée séparément.
Ces réglages de l'hôte Studio ne certifient pas une simulation de contacts.

Les agents configurés avec un champ incrémental partagent ses calculs par
destination et profil. **Champ** affiche les directions natives ;
le rapport géométrique les exporte aussi. Une reconstruction répare une copie
des coûts précédents dans le worker, sans modifier le contexte de la scène
encore affichée. [Contrats et limites](../../docs/incremental_routes.md).

Les propriétés de l’agent sélectionnent **LPA* inverse**, **D* Lite** ou
**Bellman-Ford par lots**. Ce dernier propose **CPU** ou **Vulkan** lorsque le
backend est compilé et disponible ; une capacité absente produit un refus
explicite. [Activation et mesures GPU](../../docs/gpu_routing.md).

**Chronologie → Évitement physique** choisit les contraintes ORCA ou le freinage
réciproque, avec un quota de calcul. Le runner conserve les observations réellement
appliquées et contrôle les limites individuelles de vitesse, accélération et jerk.
[Contrat physique et limites](../../docs/physical_avoidance.md).

**Chronologie → Formation du groupe** calcule les places et l'affectation native,
puis réserve les déplacements physiques des agents. Ligne, colonne, grille,
chevron, cercle et places libres sont enregistrés avec la scène. La reconstruction
s'effectue dans le worker ; GUI et headless utilisent le même runner.
Les routes avec sauts, échelles et escalade participent à l'affectation avec leurs
durées physiques et les capacités individuelles des agents.
Le quota **Affectations candidates** permet d'essayer d'autres places après un
conflit de réservation ; le calcul et les refus sont les mêmes en headless.
**Maintenir la formation en mouvement** ajoute une ligne guide, une adaptation
rigide ou adaptative et une progression continue ou avec arrêts aux repères.
La courbe commune, les sondes de largeur et les quotas se règlent dans ce panneau.
[Utilisation, API et limites](../../docs/studio_formations.md).

Les propriétés de l'agent exposent **Pas de prévision max** : 32 par défaut, 0 pour
désactiver. Si la poursuite rectiligne risque de quitter le support, le contrôleur
simule brièvement ses propres commandes et anticipe la courbure lorsqu'il prévoit
un refus. Le budget borne le travail supplémentaire à chaque pas ; scène, rapport
et runner headless conservent le même réglage. Cette prévision cinématique ne
simule pas les futurs contacts, l'avoidance de l'hôte ni les actions.
[Contrat et configuration C++/C/Java](../../docs/movement_prediction.md).

Chronologie → **Trafic global** active la collecte des corps pour les prochains
calculs de chemin. Influence, coût, fréquence et filtrage sont sauvegardés dans
la scène et utilisés par le même runner headless. Le calque **Trafic** montre les
zones de coût du dernier échantillon ; les rapports exportent leurs bornes,
pressions et timestamps. Une modification des réglages demande une reconstruction.
**Propriétés de l’agent → Adaptation au trafic** active séparément l’arbitrage des
trajets continus, avec gain minimal, délai entre changements et prévisions bornées.
Un candidat refusé conserve la navigation active. Scènes, rapports et chronologie
retiennent les réglages et résultats. [Contrat, exemples et limites](../../docs/traffic_routing.md).
Chronologie → **Réservations temporelles** active séparément les horaires du
contrôleur, les attentes et l’arrêt complet. Réglages, rapports et calque
**Réservations** suivent le même runner GUI/headless ; la chronologie conserve
les horaires des anciens trajets. Les modèles dynamiques utilisent la même
prévision et les mêmes actuateurs à l’exécution. Le modèle peut activer l’exécuteur
explicite **Courbes d’actions, réception inélastique** ; il conserve la pose et
impose un arrêt à la réception. Un trajet physiquement non suivi reste refusé.
Les routes cinématiques peuvent composer marche, saut, chute,
échelle et escalade avec le même exécuteur hôte à la prévision et à l'exécution.
**Coordination → CBS — départs physiques** coordonne les départs des trajectoires
préparées. Ses quotas et son mode sont persistés et exportés ; les priorités
restent disponibles. [Configuration et portée](../../docs/physical_cbs.md).
Le mode **CBS — catalogue de routes** prépare aussi plusieurs chemins fins
par agent avant de choisir les départs ; son catalogue et la recherche restent bornés.
**Recaler le groupe** active la reprise d'un horaire absent
ou d'une observation hors marge ; **Reprendre / recaler** la demande au prochain
pas, en conservant vitesse et accélération. Le résultat est atomique pour le
groupe. **Freiner le groupe** prévoit puis exécute un arrêt avec les limites
physiques du contrôleur ; **Freiner si conflit** tente ce même arrêt en cas de
reprise refusée. Le groupe au repos maintient son occupation jusqu'à une reprise
admise. Un freinage impossible conserve les horaires précédents et interrompt
le runner. Compteurs, temps de calcul, instant simulé et durée de freinage/attente
volontaire sont exportés. **Décaler les départs après arrêt** tente une reprise
automatique au repos après un freinage de conflit, avec attentes occupées et
horaires atomiques alignés sur le pas du runner. Le freinage manuel attend une
commande de reprise. Une action engagée termine sa réception avant de freiner ;
aucun lien suivant ne démarre pendant l’arrêt. Le trafic ne reprend pas
automatiquement une route freinée.

**Replanifier depuis les poses**, dans la Chronologie, reconstruit le terrain
édité en arrière-plan puis recalcule les routes et horaires du groupe réservé.
Positions, vitesses, accélérations, objectifs courants et horloge sont conservés.
Un refus conserve le runner précédent ; la scène éditée reste disponible pour
correction. Les agents doivent conserver leur configuration et leur ordre.
Cette reprise accepte les déplacements continus Ground/Volume, cinématiques ou
avec modèle dynamique ; l’orientation, les rapports et les commandes sont aussi
conservés. Les routes cinématiques avec actions sont aussi acceptées avant
engagement et après réception, en conservant le compteur des actions terminées.
Une action en cours et les politiques hôtes personnalisées refusent cette
reconstruction ; **Reprendre / recaler** conserve l'action en cours et son horaire.
Le rapport et la timeline démarrent un nouvel épisode de géométrie à l'heure
conservée (`report_start_s`), sans mélanger les traces de terrains différents.
Le runner headless expose la même capture `continuation()` et
`rebuild(document, &capture)` ; `SceneJob::continueBuild` fournit le worker commun.
[Contrat et configuration](../../docs/navigation_coordination.md#horaires-physiques--abi-180).

La popup agent expose **Courbe** et **Optimiseur** : Hermite, Catmull–Rom
centripète, spline cubique naturelle ou polyligne, avec recherche directionnelle
ou descente de gradient optionnelle. Les [réglages de lissage](../../docs/smoothing_algorithms.md)
sont conservés dans les scènes et utilisés à l'identique en headless.

Les [modèles dynamiques par agent](../../docs/editor_dynamics.md) partagent le runner
GUI/headless : paramètres natifs, registres hôtes retenus, contrôles de poses,
chronologie et rapports. Popup agent → Modèle dynamique ; Chronologie → Dynamique.
Le [pilotage des actionneurs](../../docs/motion_driver.md) est partagé avec le SDK
C++/C/Java ; ses poids d’orientation et de rotation sont configurables dans Pilotage.
Les contacts physiques restent distincts des balayages de collision.

Les calques natifs et les rapports utilisent le [contrat commun d'inspection](../../docs/navigation_inspection.md).
« Voxels » affiche aussi le raster Ground ; les capacités suivent l'agent sélectionné.
Une capture limitée est signalée, et les données indisponibles désactivent leur option.
« Limites d'inspection » règle le nombre de primitives, le travail et le scratch.
Ces valeurs sont conservées dans la scène, le build en arrière-plan et le headless.
Les régions incluent les composantes Surface et les cellules libres de la hiérarchie
Flight, sans réutiliser le maillage Ground d'un autre agent.
Les [corridors Ground, Surface et Flight](../../docs/navigation_corridors.md) partagent
la géométrie possédée par la requête. « Cellules du corridor » règle la limite par
agent ; l'export conserve les générations et le repère, comme le rendu.

Les [capacités de requête](../../docs/query_capabilities.md) pilotent les choix
d'algorithme : les adaptations vers A* sont indiquées, les modes indisponibles
sont désactivés. Les rapports conservent le profil natif effectif de chaque agent
dans `query_capabilities`.

Éditeur de bureau C++20, Dear ImGui docking, ImGuizmo et Sokol : Direct3D 11 sous Windows,
OpenGL sous Linux et Metal sous macOS. Sources tierces épinglées, licences et SHA-256
dans `vendor/manifest.json`, sans téléchargement pendant la compilation.
Les headers Sokol sont conservés sans modification.

## Lancer l'éditeur

Depuis la racine du dépôt, sous PowerShell :

```powershell
.\modules\rgn-studio\run.ps1
# Ouvrir une scène déjà enregistrée :
.\modules\rgn-studio\run.ps1 -SkipBuild chemin\scene.json
```

Sous Linux/WSL ou macOS :

```sh
./modules/rgn-studio/run.sh
./modules/rgn-studio/run.sh --skip-build chemin/scene.json
```

Les scripts configurent le preset `editor`, compilent la cible existante puis la
lancent. `-SkipBuild` / `--skip-build` réutilise le binaire. Les chemins de scène
et les arguments natifs (`--view`, `--capture`, etc.) restent relatifs au dossier
d'appel. PowerShell découvre aussi CMake dans le cache de build, les outils sous
`build/toolchains` et ceux fournis avec CLion. LLVM-MinGW local est sélectionné
selon l’architecture Windows, avec Ninja, pour un nouveau build sans compilateur imposé.
Si `build/Windows/editor` n’est pas configuré, le lanceur réutilise un build
`native-dev` ou `ide-dev` de ce dépôt ayant l’éditeur activé. Un `-BuildDirectory`
explicite reste prioritaire. Depuis `modules/rgn-studio`, lancer simplement `.\run.ps1`.
Linux requiert
les bibliothèques graphiques listées ci-dessous. Sous WSL, une session WSLg est
nécessaire pour afficher la fenêtre. L'éditeur ne dépend pas de Rerun.
Fermer l'instance Windows avant de recompiler son exécutable, ou utiliser
`-SkipBuild`. Un build séparé peut être choisi avec `-BuildDirectory` sous
PowerShell ou `RGN_EDITOR_BUILD_DIR` sous Bash ; ces chemins partent du dossier d'appel.

Contrôle automatique des lanceurs (session graphique nécessaire) :

```sh
python modules/rgn-studio/tests/launcher_smoke.py --build-directory build/Linux/native-performance --output /tmp/editor-launcher-check
```

Sous Windows, utiliser `build/Windows/native-dev` et un dossier de sortie local ;
`--powershell pwsh.exe` sélectionne PowerShell 7. Le contrôle compile l'éditeur,
vérifie deux captures natives, les chemins avec espaces et le refus d'un build absent.

Navigation Studio est l'atelier de reproduction et de validation visuelle du projet.
Son rôle est de conserver le lien entre terrain source, capacités de l'agent,
navigation native, exécution observée et preuve d'échec. Une image seule ne suffit
pas : exporter le rapport JSON permet de réimporter exactement la scène et ses
politiques, puis de rejouer le défaut. Les tests moteur et les benchmarks restent
les références automatisées ; cet outil permet de comprendre leurs résultats et
de construire les cas manquants.

## Rapports, chronologie et capacités

### Tester toutes les cartes sans fenêtre

```sh
python modules/rgn-studio/headless.py --all
python modules/rgn-studio/headless.py modules/rgn-studio/examples/campaign/flight-shaft.json
```

Le lanceur utilise **rgn.editor-report**, le même modèle natif que
l'interface. Il n'ouvre aucune fenêtre. Chaque exécution crée un dossier distinct
sous `build/editor-campaign` et affiche son chemin. `--output`, `--executable`,
`--manifest`, `--timeout` et `--steps` permettent de choisir les entrées, le binaire
et les budgets. Un dossier explicite déjà rempli est refusé pour préserver les preuves.

Le [catalogue](examples/campaign/manifest.json) contient 24 terrains modifiables :
entrepôt, ville, corniche, escaliers, rampe, parkours, chutes, échelle, escalade,
foules et vol 3D. Ouvrir n'importe quel JSON avec **Importer** pour rejouer ou
modifier ses objets et agents. Le générateur `campaign/generate_maps.py` écrit
des scènes, sans réimplémenter la navigation. Le manifeste conserve leurs SHA-256
et un budget de 18 000 pas par cas. Le lot de fluidité valide **24/24 cartes**,
plus **24 variantes** dans les deux sens et après édition du terrain.
Les anciens échecs restent conservés dans les preuves.

`--all` applique aussi `campaign/quality-policy.json` : durée maximale par carte,
vitesse maximale de l'agent et absence de longues phases au ralenti entre objectifs.
Pour les trajets continus, une phase sous 20 % de la vitesse maximale ne doit pas
dépasser 0,5 s ; le cumul est limité à 0,5 s par étape du programme. Les approches
finales sont exclues de cette mesure. Les cartes avec actions ont un budget de
durée distinct, car les sauts, rails et atterrissages imposent leurs propres vitesses.
`--quality-policy chemin.json` permet de fournir une autre politique, aussi pour
une scène seule. Une arrivée hors critères renvoie un échec et conserve les mesures.
CTest exécute le catalogue entier avec `editor-campaign`, et les variantes des
six régressions avec `editor-fluidity`. Chaque campagne conserve un nouveau dossier
de rapports ; un second lancement n'écrase pas les preuves du premier.
Le garde ciblé `editor-headless-launcher` a un cycle séparé des campagnes :
il conserve une seule archive complète dans
`<build>/tools/editor/headless-contracts/retained-contracts/latest.zip`.
La tentative courante utilise le répertoire temporaire de l’hôte (Linux `/tmp`) ;
chaque fichier est vérifié dans l’archive avant retrait du scratch. Une nouvelle
invocation explicite remplace l’archive précédente, même en échec : conserver
ailleurs une preuve encore nécessaire avant reprise. Un timeout/interruption ou
un échec de stockage conserve la réservation `active` et les diagnostics ;
aucun nouvel essai n’est alloué tant que cette situation n’est pas inspectée.
Les anciens `contracts-*` et le `summary.json` historique ne sont pas adoptés
ni supprimés. [Contrat et reprise explicite](../../docs/storage_lifecycle.md#Garde-headless-Studio).

Ces bornes détectent les régressions du catalogue, sans certifier un mouvement
optimal ou une simulation physique complète dans tout monde.

La portée `python tools/test/development.py --scope coordination-maps` ajoute
douze scènes coordonnées sur entrepôt, corniche, anneaux et puits, avec trois
agents, aller/retour et ordre inversé. Les scènes et rapports restent ouvrables
dans Studio. Ground utilise les champs LPA*/D* Lite ; Volume utilise explicitement
la recherche ordinaire. Les tests de capacité conservent séparément huit refus
de capture du graphe fin Volume, sans bascule automatique ni quota élargi.
Le catalogue CBS transmet désormais son conflit à la boucle commune des
affectations : elle peut essayer les alternatives demandées par la configuration.
[Preuves et limites](../../test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

Le code de sortie Python vaut 0 uniquement si toutes les arrivées attendues sont
obtenues sans échec détecté. Cela ne certifie pas la dynamique physique.
Les métriques incluent distance, vitesse, accélération, jerk, temps d'arrivée et
ralentissements sous 20 % de la vitesse réglée, hors approche finale et pauses.
Ces métriques rendent les défauts visibles ; elles n'établissent pas encore une
garantie de confort universelle. Les benchmarks historiques restent obligatoires.

Pour construire le runner seul, sans ImGui, Sokol, X11, OpenGL ou Metal :

```sh
cmake --preset editor-headless
cmake --build build/Linux/editor-headless --target rgn.editor-report --parallel 4
```

Remplacer `Linux` par `Windows` ou `Darwin` selon l'hôte et utiliser son compilateur
C++ habituel. Sous Windows, le lanceur Python découvre aussi le binaire déjà
construit dans `native-dev` par `run.ps1`.

La comparaison graphique est **une commande séparée**, qui ouvre réellement les
fenêtres et conserve des captures :

```sh
python modules/rgn-studio/tests/gui_parity.py --build-directory build/Windows/native-dev --output build/editor-parity
```

Elle compare exactement les scènes, routes, corridors, traces, compteurs, métriques
de mouvement et échecs des deux exécutables ; seuls les temps de calcul sont exclus.
Les deux passent par `RunExecution`, avec le même pas de 1/60 s, la même politique
d'arrêt et `Runner`. La parité a été constatée sur les **24 cartes**, y compris les
cinq échecs. Elle concerne ces binaires et cette configuration ; elle ne garantit
pas des résultats bit à bit identiques entre compilateurs ou architectures.

### Import et reconstruction

Lecture du fichier, construction du monde, maillages spécifiques aux agents,
collision et planification s'exécutent dans `SceneJob`. L'interface conserve la
scène courante jusqu'à publication d'un résultat complet et rejette un résultat
dont la révision est périmée. Un seul travail s'exécute à la fois. La capture de
la géométrie reste une copie sur le thread GUI ; le budget des très gros imports
et l'annulation d'un travail en cours restent à améliorer.

**Chronologie → Mesures** détaille import, navmesh, volume 3D, maillages agents, debug, collision et
planification. Les rapports conservent aussi les phases Ground. Sur le port, le
maillage détaillé occupe l'essentiel des deux constructions successives ; sortir
ce travail de la boucle graphique ne réduit pas à lui seul son coût total.

Les réglages de l'agent proposent **Recherche et suivi** : algorithme, raccourcissement,
anticipation et freinage. Les scènes de vol choisissent explicitement A* avec
raccourcissement. **Budget points** règle l'extraction Ground : un budget dépassé
reste signalé comme tel, sans devenir un générique « aucun chemin ».

Scène prête à ouvrir : [Port des Aiguilles](examples/port-montagne.json).
Départ sur le pont, quais, cargo, entrepôts et montée vers le refuge du sommet ;
56 objets modifiables et deux autres agents sur les quais. Ouvrir le JSON avec
**Importer**, puis **Lecture** dans la vue navigation. Les six trajets aller/retour
ont atteint leur cible ; [captures et limites](../../test/benchmarks/reports/editor-port-20260915/README.md).

Le panneau **Chronologie → Bilan** affiche le verdict, l'arrivée et le premier
échec par agent. **Pause au premier échec** est activée par défaut. **Exporter
rapport JSON** ouvre le dialogue du système : le fichier contient la scène complète,
les politiques des agents, les métriques mesurées, les traces et la position/heure
de détection. Importer ce rapport recharge la scène pour un nouveau run ; il ne
restaure pas un état de simulation physique.

Le panneau inférieur **Chronologie** propose curseur, glissement sur la bande,
pas précédent/suivant, lecture de l'historique et accès direct aux échecs rouges.
Corps, vitesses, routes et corridors correspondent à l'image sélectionnée. Le
terrain éditable garde les poses de départ. **Retour au direct** revient au dernier
état calculé ; reprendre le calcul ne crée pas une branche depuis une ancienne
image. Reconstruction/reset effacent l'historique. Conservation bornée à 18 001
images (environ 5 min à 60 Hz) et 64 Mio de données comptabilisées, hors surcoûts
d'allocateur ; un avertissement signale les images évincées. Les routes inchangées
partagent une capture, sans recopier leurs corridors à chaque image.

La popup d'agent regroupe **Marche**, **Saut**, **Chute**, **Escalade**, **Échelle**
et **Accélération et freinage**. Chaque action a son autorisation et ses paramètres.
La hauteur de saut est l'apex au-dessus du décollage ; portée et vitesse horizontale
limitent aussi l'arc. L'escalade a une hauteur maximale et une vitesse ; l'échelle
a sa propre vitesse. Modifier un réglage ne change que l'agent sélectionné et
invalide le calcul courant. Les anciennes scènes héritent de leurs limites de
construction jusqu'à la première édition. Les configurations identiques partagent
leur maillage ; les calques montrent celui de l'agent sélectionné.
Accélération/freinage/jerk concernent le suivi au sol ; les rails imposent leur
vitesse et le saut applique une impulsion. Les mesures rendent ces transitions visibles.

Activer saut/chute active la génération des liens si nécessaire. Les arcs sont
exécutés avec une gravité de 9,80665 m/s² et balayés avec le corps réel. Un arc
obstrué, trop long ou trop rapide est refusé. Une chute dont le départ accroche
le bord du terrain reste refusée : le runner n'invente pas un dégagement physique.

Placer une **Échelle** active son passage guidé. Pour une surface à escalader,
choisir **Franchissement → Escalade** dans la popup de l'objet. **Entrée locale**
et **Sortie locale** définissent ses accès, transformés avec l'objet. Ils doivent
atteindre deux surfaces navigables ; le rail monte devant la face, passe au-dessus
du bord puis rejoint la sortie. Les deux sens sont contrôlés indépendamment.
Ce sont des passages explicitement construits : pas une reconnaissance automatique
de toutes les parois ou des prises. Les trajectoires d'action apparaissent en rose,
les portions marchées en cyan et les traces exécutées en orange.

`NavigationService` natif possède la recherche, les segments et les acquittements
d'action. L'hôte éditeur exécute les arcs/rails, balaie chaque frame avec Jolt et
refuse une frame entière lorsqu'un autre corps bloque le passage. Il ne remplace
pas une action par un déplacement ORCA hors du rail. Les trajectoires sont conservées
dans la chronologie. Budgets : 120 s par action, 64 000 échantillons par route.
Le filtre final de droits reste conservateur : il peut refuser un chemin contenant
une action interdite sans rechercher toutes les combinaisons alternatives.

### Sens des résultats

Le rayon et la hauteur sont transmis à la navigation : Ground construit son
maillage avec le maximum des gabarits actifs (diagonale horizontale pour les
boîtes), puis chaque requête et plan utilisent l'enveloppe de leur agent.
Cela reste une approximation navigable, pas une preuve de non-collision du corps.
Après projection des départs, Jolt contrôle les poses réellement retenues, y
compris les agents immobiles et les paires d'agents. Un chevauchement initial
refuse toute exécution à **0 pas**, indépendamment de « Pause au premier échec ».
Corriger le départ, le terrain ou le gabarit puis reconstruire ; Reset recontrôle
les mêmes poses. Le runner ne recherche pas automatiquement un autre emplacement.
Ce garde-fou ne corrige pas les collisions susceptibles de survenir pendant le trajet
et ne remplace pas un test de confinement dans l'intérieur d'un solide fermé.

- `navigation=succeeded` : programme fini, selon le contrôleur natif ; un programme
  infini ou un budget de pas insuffisant reste incomplet.
- `verdict=failed` : refus de route/support, blocage, capacité interdite,
  franchissement obstrué, collision corporelle ou erreur de contrôle. Le premier échec est conservé,
  même si l'on poursuit la lecture de debug.
- `verdict=unverified`, `physics=not_simulated` : aucune certification physique.
  Jolt 5.5.0 contrôle les chevauchements et balayages des capsules/boîtes contre les
  triangles source et les déplacements relatifs des autres acteurs ; tolérance de
  contact explicite de 1 mm. La gravité analytique des sauts ne remplace pas un
  solveur de corps rigides, les forces de support ou les réactions aux contacts.
  `motion_model` précise le modèle cinématique avec actions balistiques/guidées.
  Les vitesses/accélérations sont mesurées, pas une preuve
  du respect de toutes les contraintes dynamiques.

Automatisation sans fenêtre :

```sh
rgn.editor-report scene.json rapport.json 7200
```

Codes de sortie : **1** échec détecté, **2** erreur d'entrée/export, **3** validation
physique incomplète, même si l'arrivée réussit. Aucun code zéro ne certifie la physique.
Le budget est exprimé en pas de 1/60 s, entre 0 et 100 000. Les rapports contiennent
les échecs du corpus externe au même titre que les arrivées réussies.

Pour distinguer une attente temporaire d'une impasse, le diagnostic explicite
`--observe-stalls` poursuit après une alerte native `stalled`, dans le budget
de pas demandé. Il conserve les réglages de la scène, le premier échec, le verdict
`failed` et le code de sortie **1**, même si tous les acteurs finissent par arriver.
Il s'arrête sur un autre refus, une erreur ou un échec corporel, et lorsque les
acteurs actifs sont garés. `terminal_observed` décrit uniquement un acteur
effectivement garé, arrivé et au repos à la fin de l'observation ; ce champ ne
remplace ni `arrival_s` ni la qualification de progression. `body_failed` reste
visible même lorsqu'une alerte de stagnation précède le contact. `--debug` peut
être combiné à cette observation.

```sh
rgn.editor-report scene.json observation.json 3600 --observe-stalls
```

Captures reproductibles : `--steps 329 --seek 120 --view navigation --capture image.ppm`.
`capture_scenarios.py` rejoue les contrats, les rapports et les vues natives ; son
statut de capture ne doit pas être confondu avec une réussite physique du scénario.

```sh
cmake --preset editor
cmake --build --preset editor --parallel 4
ctest --preset editor
# Linux (Windows : .exe ; générateur Visual Studio : sous-dossier Release)
build/Linux/editor/tools/editor/rgn.editor
```

Linux requiert `libx11-dev libxi-dev libxcursor-dev libgl1-mesa-dev` et `zenity`
(ou KDialog) pour les dialogues de fichiers.
Windows requiert un compilateur C++20 et le SDK Windows (MSVC ou LLVM-MinGW).
macOS requiert Xcode Command Line Tools. La matrice CI couvre ces trois systèmes ;
sa configuration ne prouve pas encore leur validation. Les essais locaux couvrent
Windows ARM64 et Linux ARM64/WSL.

## Utilisation

Sans fichier en argument, le logiciel ouvre l'éditeur sur un terrain plat vide,
sans objet ni agent. Les exemples restent disponibles par import.

- **Navigation & régions** : onglet de navigation, calques sélectionnables et filtrage
  des trajets par acteur. **Trajets**, **Régions** et **Maillage** préparent des vues
  lisibles ; les diagnostics supplémentaires se déplient à la demande. La vue initiale
  affiche terrain, corps, chemin et corridor du seul agent sélectionné ; les autres
  agents restent visibles. Décocher le filtre pour comparer leurs trajets.
  Régions colore les triangles Ground/Surface ou les boîtes libres Flight selon leurs IDs natifs ;
  saisir un ID pour isoler une région, `-1` pour toutes. Masquer Terrain ou activer
  Voir à travers pour inspecter les régions sous un plafond. Les IDs sont locaux au provider.
  Le remplissage suit le relief reconstruit et utilise des teintes atténuées avec éclairage.
  Le navmesh reste une approximation voxelisée : une pente refusée peut rester grise.
- **Éditeur de terrain** : onglet 3D complet avec caméra indépendante, palette et
  inspecteur. Blocs, dalles, murs, rampes, escaliers, échelles, colonnes et passerelles :
  choisir puis cliquer, ou glisser depuis la palette. Un aperçu montre la forme à placer.
  Sélection au clic ou dans la liste ; poignées **W** déplacement, **E** rotation,
  **R** dimensions ; axes locaux/globaux, grille et aimantation réglables.
  En mode rotation, régler le **Pas d'angle** ; la popup propose aussi **Tourner ±90 deg**.
  Glisser directement un objet conserve le point saisi et son altitude ; les poignées
  permettent aussi le déplacement vertical. **Clic droit** ouvre sa popup de propriétés :
  nom, transformation, segments, activation, duplication et suppression.
- **Ctrl+D** duplique, **Suppr** retire, **F** cadre la sélection ; **Ctrl+Z / Ctrl+Y**
  annulent/rétablissent l'édition. Une manipulation continue crée une seule étape.
  Générer remplace le terrain et ses objets. Relief avancé règle altitude, fréquence,
  octaves, persistance et graine ; Terrain plat prépare une surface sans bruit.
  Élever/Creuser/Aplanir/Lisser peignent la surface de base en maintenant le clic, avec aperçu,
  rayon, force et altitude cible. Chaque geste continu crée une seule annulation.
  Les échelles ont une géométrie éditable ; leur escalade physique n'est pas encore exécutée.
- Bouton droit : orbite ; bouton central : déplacement ; molette : zoom ; Cadrer :
  adapter la caméra aux bornes. Les trois axes conservent la même échelle.
- Dans **Éditeur de terrain**, **Placer un agent** puis cliquer le terrain. Glisser son
  corps pour déplacer son départ ; un clic simple ou droit ouvre sa popup de propriétés.
  Le glisser droit reste l'orbite. La popup règle capsule/boîte, rayon, hauteur, vitesse
  et activité. Ses actions ferment temporairement la popup pour placer départ, arrivée,
  centre ou points au clic. « Replacer dans la vue » modifie un point existant ;
  Terminer/Échap termine l'ajout de points et rouvre la popup. Départ/Arrivée
  se placent au clic ou par coordonnées ; les corps sont visibles avant construction.
  Cet onglet montre toujours la pose de départ éditable, même après une simulation.
  L'onglet Navigation affiche les positions simulées et permet seulement de sélectionner
  un agent : ses propriétés et son départ s'éditent dans l'éditeur de terrain.
- **Programmes** : Trajet simple rejoint l'arrivée une fois ; Aller-retour alterne
  départ et arrivée ; Patrouille suit les points puis revient en sens inverse ;
  Boucle suit les points puis rejoint le départ ; Cercle suit un anneau échantillonné
  (centre, rayon, sens et nombre de points réglables) ; Immobile reste sur place.
  Ajouter et réordonner les points dans l'inspecteur. Pause s'applique à chaque étape,
  Cycles limite les répétitions (`0` = sans fin). Une destination inaccessible arrête
  le programme avec un diagnostic. Reset reprend depuis le départ.
- Le calque **Programme** montre les objectifs demandés en pointillés violets ; **Chemins**
  affiche les routes natives calculées en cyan et **Traces** les déplacements exécutés en orange.
  **Corridors** remplit en vert translucide la surface détaillée des polygones retenus
  pour la route ; cette zone peut être large et ne représente pas le gabarit de l'agent.
  **Détail corridor**, dans les diagnostics, affiche ses triangles. **Navmesh** montre
  tous les triangles navigables. Départ trajet/Cible repèrent les extrémités du trajet
  sélectionné, avec des étiquettes superposées à la vue.
- **Construire et calculer** : reconstruire après édition. Lecture/Pause, Pas et Reset
  pilotent le contrôleur natif et ORCA à 60 pas/s. Une sortie du support arrête toute
  la frame avant publication ; un reset est nécessaire. Un blocage de progression
  apparaît explicitement. Les durées affichées sont des mesures du processus courant.
- **Importer** ouvre le navigateur de fichiers du système ; déposer un fichier fonctionne aussi : OBJ Y-up, scénario du laboratoire JSON,
  scène sauvegardée ou rapport JSON.
  **Enregistrer** ouvre le dialogue du système pour choisir le fichier JSON, avec
  confirmation d'écrasement. Annuler laisse la scène et les fichiers intacts.
  L'emplacement proposé suit le chemin courant, initialement le dossier de lancement.
  La sauvegarde écrit une scène autonome (surface, objets paramétriques, acteurs,
  politiques et calques). Le schéma 2 conserve objets, corps et programmes ; les scènes
  anciennes sans ces champs restent lisibles, avec trajet simple et capsule par défaut.
  Les chemins relatifs partent du dossier depuis lequel le logiciel est lancé ;
  un chemin absolu ou le dépôt d'un fichier évite cette dépendance.

## Tests et images reproductibles

```sh
python modules/rgn-studio/verify_vendor.py
build/Linux/editor/tools/editor/rgn.editor-tests \
  test/fixtures/recast-v1.6.0/dungeon.obj \
  modules/rgn-studio/tests/fixtures/imported-plane.json build/editor-evidence
build/Linux/editor/tools/editor/rgn.editor \
  build/editor-evidence/edited-terrain.json --view terrain --capture build/editor-evidence/terrain.ppm
build/Linux/editor/tools/editor/rgn.editor \
  build/editor-evidence/avoidance-crossing.json --steps 1200 \
  --capture build/editor-evidence/avoidance.ppm
```

Sous Linux sans écran, préfixer les captures par `xvfb-run -a` (paquet `xvfb`).
`python modules/rgn-studio/capture_scenarios.py --build <dossier-exécutables> --output <dossier-preuves>`
automatise les contrats, les événements ImGui de clic/glissement et 21 captures : démarrage vide, terrain, objets, régions Recast, relief sous trois vues, avoidance,
scène importée, agents, popups, rapports, historique, saut, échelle, escalade et passage bloqué. `--inspect agent|object`
ouvre la popup de la sélection initiale pour reproduire ces captures. La CI
Linux l'exécute sous Xvfb et conserve images, journaux et empreintes du binaire.
Le PPM provient du framebuffer natif, GUI et terrain compris ; aucune image de
substitution. Capture implémentée Windows/Linux, pas encore Metal. Le fixture `tests/fixtures/imported-plane.json` conserve la
géométrie et le profil de l’ancienne capture, convertis par son lecteur natif.

## Architecture et limites actuelles

`document` possède la scène ; `scene_object` les primitives et transformations ;
`scene_history` assemble la géométrie et possède annulation/rétablissement ;
`scene_io` la persistance ; `behavior` décrit les objectifs ordonnés ; `runner_behavior`
recalcule chaque étape depuis la position courante, sans téléportation ; `runner`
appelle les providers, MotionPlan, MovementController et LocalAvoidanceSystem natifs.
`action_session` raccorde NavigationService et `action_trajectory` l'exécution des
franchissements par l'hôte ; les arcs/rails et leurs résultats restent inspectables.
La portée de saut s'applique aux endpoints réellement projetés sur le navmesh,
sans bonus lié à la résolution raster. Le moteur élimine les liens hors capacité
avant de choisir le passage ; le runner vérifie ensuite l'exécution corporelle.
`ground_motion` prépare le gabarit réel dans le corridor conservé, avec le budget
de marche de l'agent et les sweeps du terrain source ; `actors/body` partage
dimensions, géométrie et forme native d'avoidance ;
`terrain_brush` partage l'application des quatre pinceaux et soude le lissage par
coordonnées communes. `scene_edit` possède le geste de déplacement testable sans interface ; `scene_input`
traduit les événements souris, `actor_panel` possède les popups et programmes.
`panels` gère les commandes et `object_panel` la palette/inspection ; `viewport`
partage les mêmes matrices entre rendu, sélection et ImGuizmo ; `render_target` isole le framebuffer. Le terrain
procédural et les solides réutilisent `test/lab`, le lecteur OBJ est partagé dans
`tools/scene`. Aucun algorithme de navigation n'est réimplémenté dans l'interface.
`panels/reservation_cbs_controls` adapte les réglages publics au panneau CBS depuis
le catalogue natif, dans `rgn_editor_interaction` ; `view` conserve seulement les
valeurs visuelles indépendantes du SDK et du backend graphique.

Ground monolithique et Volume sont disponibles. Le streaming des chunks, le détail
hiérarchique complet, la simulation dynamique Jolt et l'inspection temporelle des anciennes
télémétries restent à raccorder. Import et construction utilisent des jobs asynchrones ;
leur annulation et le coût de copie des grandes scènes restent à traiter. Importer un scénario du
laboratoire importe sa géométrie et son acteur ; son obstacle mobile et son exécution
physique ne sont pas rejoués. Un croisement ORCA parfaitement symétrique peut rester
bloqué : le test conserve ce résultat, sans prétendre que les acteurs arrivent.
L'avoidance utilise les formes natives capsule/boîte, centrées à mi-hauteur du corps.
Ground réserve la diagonale horizontale des boîtes ; Volume utilise une enveloppe
conservatrice autour du point d'ancrage aux pieds, qui peut refuser des passages étroits.
Les corps rendus et ces enveloppes ne remplacent pas la simulation physique Jolt.
Budgets : 2 millions de triangles, 4 096 objets, 128 acteurs importés, 8 annulations sous budget
géométrique, 200 000 primitives par vue, 10 000 positions de trace par acteur.
Les captures de validation et limitations sont suivies par `EDIT-001`.

Le preset `editor-lint` active les mêmes règles Clang-tidy strictes que le moteur :
`cmake --preset editor-lint`, puis `cmake --build build/<OS>/editor-lint --target rgn.editor rgn.editor-tests rgn.editor-input-tests`.

Voir [l'audit des outils remplacés](TOOL_AUDIT.md).
Preuves du lot : [tests et images Windows/Linux](../../test/benchmarks/reports/editor-20260914/README.md).
Évolutions : [objets et régions](../../test/benchmarks/reports/editor-objects-20260914/README.md),
[corps et programmes](../../test/benchmarks/reports/editor-agents-20260914/README.md).
[Interactions](../../test/benchmarks/reports/editor-interactions-20260914/README.md) ;
[surfaces détaillées et corridors](../../test/benchmarks/reports/editor-regions-20260914/README.md).

### Vol par agent

Scène prête à tester : [croisement marcheur / volant](examples/mixed-ground-flight.json).

Dans la popup de l'agent, cocher **Autoriser le vol**, puis choisir
**Déplacement → Vol 3D** pour son programme. Le droit et le déplacement sont
séparés : un agent autorisé à voler peut garder un programme au sol. Ajuster
l'altitude de ses points ; la permission seule ne déplace pas son corps.
Les autres agents conservent leur navmesh, leur gabarit et leurs droits.

Le runner construit les domaines nécessaires et partage l'avoidance entre tous
les agents. Chaque pas garde la contrainte de son domaine et le contrôle Jolt
contre le terrain et les autres corps. En scène mixte, le volume global ne bride
pas les marcheurs ; la validation de support reste individuelle. Le programme
choisit un domaine : les transitions automatiques décollage/atterrissage ne sont
pas encore proposées par l'éditeur.

Les scènes enregistrées utilisent le schéma 4 : `actors[].navigation_domain`
(`ground` ou `volume`) choisit le déplacement, `actors[].profile.domains` conserve
les permissions natives. Les scènes 1/2 restent importables ; leur ancien
`ground_mode: false` est migré dans chaque agent sans écraser une liste de droits
explicitement sauvegardée. Aucun interrupteur global de déplacement n'est conservé.

**Lecture / Pause**, **Pas**, **Reset**, cadence et export du rapport sont réunis
au-dessus des onglets **Timeline**, **Bilan** et **Mesures**. Les calques ne
contiennent plus les commandes de simulation.

**Chronologie → Mémoire des champs** limite la mémoire des recherches retenues
et des flow fields de la scène. Le plafond en octets est commun aux agents et
au worker de reconstruction ; `0` conserve le fonctionnement sans plafond.
La scène sauvegarde ce réglage et les rapports GUI/headless exposent le compteur
réel lorsqu'il est activé. Un refus apparaît comme `route_budget_exceeded`.
Les champs partagés sont comptés une fois, leurs copies de calcul séparément.

### Cadence des réservations

**Chronologie → Réservations temporelles → Pas d’attente (s)** choisit la cadence
indépendamment du pas de simulation. Le nombre maximal de pas multiplié par cette
cadence borne la fenêtre de départ ; le panneau et le rapport affichent cette
durée configurée en secondes. Le scheduler peut quantifier la cadence selon les
contraintes physiques sans agrandir cette fenêtre. Le budget CBS reste distinct.

Le schéma 4 sauvegarde `reservations.delay_step_seconds`. Une nouvelle scène utilise
le défaut natif partagé de `config/navigation.schema.json` (0,05 s actuellement).
Les scènes 1/2/3 sans cette propriété conservent exactement leur ancienne cadence,
le pas de simulation flottant de 1/60 s : 100 pas donnent environ 1,67 s.
La sauvegarde réécrit explicitement ce choix migré ; elle ne lui substitue pas le
défaut des nouvelles scènes. Les cadences non positives/non finies et les fenêtres
dont la durée déborde sont refusées. Augmenter la fenêtre explicitement peut rendre
un horaire admissible, sans garantir une solution dans le budget de recherche.

### Priorités de départ

Dans les réservations de la Chronologie, **Ordres de priorite max** borne les
ordres d'allocation essayés si un corps au repos bloque un autre départ. Activer
les départs différés et mettre une valeur supérieure à un pour admettre le
groupe entier avec cette recherche. Un conserve l'ordre de la scène. La même
configuration est sauvegardée, exportée dans les rapports et exécutée en
headless. Les routes et capacités physiques restent celles des agents ; cette
option ne remplace pas CBS et ne recalcule pas d'autres chemins.

### Rejouer un mode de lissage

```sh
python modules/rgn-studio/headless.py --all --smoothing comfort --output build/comfort-check
```

`linear`, `rounded` et `comfort` utilisent le même runner que l'éditeur. L'option
remplace uniquement le mode de chaque agent, conserve ses autres paramètres et
sauvegarde les scènes réellement exécutées sous `scenes/`. Les empreintes de la
source et de cette copie figurent dans le rapport. Les seuils de fluidité du
catalogue restent actifs ; un dépassement fait échouer la campagne.

Le mode `comfort` compare une courbe arrondie certifiée à une courbe dont les
sommets ont été optimisés en 3D. Il sélectionne leur meilleur score de longueur,
courbure et dégagement selon les poids de l'agent. Chaque candidat respecte les
mêmes budgets de fitting et le même support ; le score de confort n'est pas une
preuve de collision. Les acteurs Ground bornent l'évitement au plan horizontal
en conservant la vitesse verticale demandée par leur suivi du terrain.

### Prévision d’avoidance

Dans **Évitement physique → Prévision**, **Jusqu’à destination** garde le mode
historique ; **Arrêt collectif** essaie des avancées dont le freinage reste
compatible avec les autres agents. Ce choix est conservé par les scènes, rapports
et le runner headless. Les budgets restent communs et bornés.

```sh
python tools/test/development.py --scope editor-crowd
```

Ce contrôle rejoue les 128 agents et audite toutes les paires balayées ; son
répertoire de résultats contient la scène JSON décompressée, importable dans
Studio. Voir [le contrat et ses limites](../../docs/physical_avoidance.md).

### Arbitrage collectif du trafic

Les prévisions froides d'avoidance des trajets continus passent aussi en
arrière-plan pendant la simulation. La Chronologie indique **Calcul de
trajectoires...** ; corps, arrivées et temps simulé restent sur la dernière frame
publiée. La fin du calcul publie exactement un pas. Pause laisse ce pas demandé
se terminer ; Reset, import et changement de terrain l'annulent. Le mode headless
exécute les mêmes capture/calcul/admission sans lancer de worker.

Ce raccordement réutilise le contrat natif ABI 1.120. Il ne rend pas le calcul
lui-même plus rapide : capture et certificat final restent sur le thread
propriétaire. Les participants avec actions, modèles ou réservations suivent
leur politique explicite de composition réactive ; ils ne reçoivent pas une
prévision continue fictive. [Parité et mesures](../../test/benchmarks/reports/studio-intent-step-20260929/README.md).

Dans la Chronologie, activer la collecte du trafic, les réservations et
**Trafic global → Arbitrage du groupe réservé → Réévaluer le groupe**. Les
réglages de gain, délai et budget sont persistés et exportés. Les scores
incluent les attentes de départ. Une alternative n'est appliquée que si elle
est exécutable et améliore assez le score du groupe entier.

La prévision GUI tourne sur un worker ; le temps simulé attend sa fin tandis
que le rendu reste disponible. Le headless utilise le même calcul et la même
publication. Une modification de scène rejette le résultat en attente. Ce
mode couvre les routes Ground/Volume continues, les modèles dynamiques et les
trajets avec actions prédites. Une action déjà engagée ne peut pas être remplacée
géométriquement. Les compteurs d’actions et le départ différé sont conservés lors
d’un remplacement ; un appel manuel aligne la table sur le temps simulé courant. [Contrat C++/C/Java](../../docs/traffic_routing.md).

[Prévision et exécution physique réservée](../../docs/driven_motion.md) : contrat partagé C++/C/Java, état complet, parking explicite et reprise atomique.


Le pas des courbes d’action utilise désormais `advanceActionTrajectory`, partagé
avec la prévision C++/C/Java (ABI 1.97). La reprise d’une courbe garde son horloge
locale ; la réception n’est pas inventée par la prévision. Les réservations de
groupes Studio utilisent la composition complète décrite ci-dessous.
[Contrat et composition](../../docs/action_trajectories.md).


Les réservations prennent en charge les trajets Studio composés de marche,
échelles et sauts : la prévision rejoue le même `ActionSession` sur une capture
indépendante. Départ différé, contrôle du déplacement à chaque tick et arrêt final
partagent les règles du runner. La réception reste la politique inélastique Studio ;
la reprise temporelle collective conserve les exécuteurs engagés ; la
reconstruction géométrique attend leur réception.
[Validation](../../test/benchmarks/reports/action-playback-20260925/README.md).
