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

Le raccord des commandes et observations est réalisé par l'unité suivante.

<a id="ground-journey"></a>

## Parcours Ground appliqué — deuxième unité de T10

**Composition.** `navigation/GroundJourney` compose les contrats publics du kernel
et l'[hôte de développement partagé](kernel.md#shared-development-host). Les trois
modèles sont configurés puis enregistrés dans `MovementRegistry`. La source Ground,
A*, la préparation et `MovementExecution` restent ceux du kernel ; aucune copie
du solveur dans Studio. Départ et destination sont des ancrages exacts, sans
téléportation vers une cellule. Chaque jonction est revalidée depuis l'observation.
Les valeurs et quotas sont générés depuis `config/journey.json`, avec un catalogue
CMake propriétaire. Alternative : lier une fixture ou écrire les liens de ce décor.
S02/S03/S40 ; paramètres et ownership S18/S45/S03.

La vue possède seulement `IJourneyControl` : lecture des faits et soumission d'un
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
.\modules\rgn-studio\run.ps1 -StudioArguments '--scenario','forward','--simulation-delta','0.05','--frames','240'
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
python modules/rgn-studio/tests/journey_desktop.py --executable build/gradle/products/rgn-studio/native/Windows/rgn.studio.exe --output build/gradle/validation/mon-essai --case edited --case editing --width 800 --height 500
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
