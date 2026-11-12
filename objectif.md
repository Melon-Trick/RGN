# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une validation ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

L'utilisateur autorise à refaire le binding et demande une architecture propre
et complète. JNI direct est [retenu et sourcé](docs/architecture.md#jni-binding-refoundation).
U03/U07/U14/U25 : le DSL, les modèles et les algorithmes restent C++. Java expose
les mêmes choix, réglages, quotas, callbacks, pilotage et diagnostics.

Le [support commun](docs/build.md#jni-common-support), commit fd4395654, est
consommé par le banc : propriétaires, références JNI, frames/diagnostics et
QueryContext réel. Le produit public reste FFM/ABI25 pendant la reconstruction,
sans backend de production sélectionnable. Préserver ses contrats comme oracle.
Sampler indépendant PUBLIC et checks physiques riches restent ouverts.
L'essai ABI26 non qualifié reste dans le stash local
b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c ; sa provenance est dans docs/build.md.
Ne pas le réappliquer aveuglément.

#### Étape active — raccord public et fermeture des dépendances

L'[audit](docs/architecture.md#jni-common-support) identifie onze consommateurs
directs des racines/prêts et leur fermeture native : modèles/candidats,
catalogues/profils, contextes/agents, plans/sessions, engagements et suivi.
Il identifie aussi une dépendance nécessaire des callbacks : les helpers
Vec3/Bounds/rotations passent encore par GeometryOperations/FFM et le chargeur.

Commencer le raccord PUBLIC par ces valeurs et le chargement/version du produit,
puis porter le graphe de propriétaires fermé. Cette coupe sans handle évite
une passerelle RgnMovementModel temporaire et prépare les callbacks réels ;
elle ne réduit pas l'objectif de migration complète.

Prochaine action : lire intégralement GeometryOperations, RotationWire,
PlacementRotation/Rotation, PlanarControls et les settings/frames géométriques
concernés ; relever les consommateurs et tâches de régression. Inspecter le
build Java/CMake, le packaging et NativeLibrary AVANT d'ajouter les terminaux JNI.
Documenter les décisions nouvelles ici avant code : objets/records typés,
références locales bornées, génération javac -h, compatibilité de version,
chargement unique et construction ciblée de la bibliothèque partagée.
Garder un seul kernel dans la bibliothèque du produit ; supprimer les anciens
helpers Java/registrations FFM qui perdent leurs usages, sans toucher aux ABI/
contrats C encore effectivement consommés pendant la migration.
Aucun calcul géométrique ou algorithme recopié en Java.

**Décisions de cette coupe, avant code.** JNI prend/retourne les records/enums
publics typés ; les helpers Java ne font que composer Optional. Les champs JNI
sont vérifiés, références locales bornées, aucun cache global de classes qui
retienne un ClassLoader. L'identité des constantes enum est comparée explicitement,
sans ordinal utilisé comme ABI. Les maths appellent directement les propriétaires
C++ (Vec3/Aabb/GroundFrame/GroundSettings/RigidRotation/PlanarControls).
RotationWire reste seulement pour ses encodages encore utilisés par placements.
GeometryOperations et PlanarControlsWire disparaissent avec leurs derniers usages.

Le même rgn_java reçoit les objets JNI, compilés dans un OBJECT target pour ne
pas changer les options des anciens transporteurs C. javac -h du source set main
produit les headers avant configureNative. Un petit Java de compatibilité dérive
l'ABI C de navigation.h ; la révision des déclarations JNI appartient à NativeLibrary
(@Native, reprise dans le header javac). Le chargeur vérifie les deux via JNI,
sans importer RgnNative. L'ABI C25 ne change pas ; DLL/JAR JNI1 doivent correspondre.
Une DLL sans ces exports échoue en LinkageError avant navigation.

Le build commun distingue buildProduct (cibles propres au produit) de buildNative
(campagne native complète). Kernel package et binding/package/tests Java utilisent
les seuls produits requis ; les probes de layout/parité ont des cibles explicites.
Kernel/Studio et les campagnes complètes gardent leurs chemins de qualification.
Pas de copie SDK ni dépendance de production supplémentaire.

Alternatives : buffers C réencodés, arrays à offsets, maths Java, cache JNI global,
seconde DLL/kernel, ou build de tous les tests à chaque appel Java. Elles ajoutent
protocole, rétention ou travail sans servir cette coupe. Sources indépendantes :
[Oracle JNI/javac](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[Gradle CompileOptions](https://docs.gradle.org/current/dsl/org.gradle.api.tasks.compile.CompileOptions.html),
[CMake target_sources](https://cmake.org/cmake/help/v3.23/command/target_sources.html).
Compléments : ISO C++/SWIG déjà relus pour RAII et les conversions.
Limites : coûts VM exclus, pas de gain CPU supposé ; les autres familles restent
FFM et leurs DTO C gardent leurs codecs tant que consommés.

#### Contrats à appliquer pendant la suite

Organisation : support JNI commun ; adaptateurs par famille ; valeurs et DSL
Java ; kernel inchangé sauf besoin public démontré. Call/invoke protège les
opérations propriétaires ; invokeValue permet les valeurs pures dans un callback.
Ne pas utiliser la barrière propriétaire pour toutes les fonctions JNI.

QueryContext conserve MemorySegment/Arena pour les accès mémoire vérifiés, sans
Linker/stub FFM et sans JNI par octet. L'arena Java ferme les vues avant libération
C++. Un refus natif reste mémorisé même si l'hôte l'intercepte. La première
exception hôte conserve son identité après PopLocalFrame et ne doit pas être
confondue avec notre exception technique de quota. Pas de crédits renouvelés.

Les captures natives retiennent les callbacks auprès de leurs vrais objets
partagés ; aucune liste de racines Java par consumer. JavaVM est conservée,
JNIEnv est obtenu par thread/appel. La VM survit aux références ; le nettoyage
peut attacher/détacher temporairement son thread, sans callback métier.
Résoudre cycles, quotas retenus de création/capture et statistiques exactes
dans les propriétaires publics. Mémoire JVM et contrôle d'allocateur distincts.

La factory privée de fixture retournant un entier avant new Model n'est pas un
modèle de publication : la vraie factory doit conserver le propriétaire C++
jusqu'à construction/publication Java réussie, y compris en cas d'OOM.
Les quotas réels du MovementBuilder/sampler indépendant doivent être réglés
avant le terminal public ; ne pas fabriquer une limite à partir d'un sizeof
inconnu ou déguiser le sampler en HostMovementModel.

Fondements indépendants relus : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[draft C++ shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html).
Compléments Oracle, non indépendants : Invocation API, MemorySegment/Arena et
javac -h. Alternatives génération/runtime : JavaCPP, pas de dépendance ajoutée.
Compléter les sources primaires pertinentes pour chaque décision nouvelle,
avec alternatives/limites AVANT code. Trois travaux indépendants ; aucune
nouvelle demande de validation d'architecture dans ce périmètre.

#### Qualification et fin de tâche

Fixer les noms exacts des tests dans tools/test/DEVELOPMENT.md avant exécution :
seulement composant modifié et régressions directes, trois à cinq catégories
par comportement, Windows puis Linux. Public : tester les vraies méthodes Java
et leurs consommateurs, pas seulement des signatures ou un accès interne.

-Xcheck:jni, headers javac -h et version ; C++ formatter épinglé write/check,
naming sur DB ciblées APRÈS génération des headers terminée, non-parsés explicites.
Java formatage/tokens/idempotence/imports. Aucun build simultané Windows/Linux
de la compilation Java partagée. Kernel inchangé : réutiliser configuration/
archive et construire les seules cibles sélectionnées ; pas de relink massif
des anciens tests. Aucun SDK copié ou cache/report par essai.

Puis poursuivre modèles, catalogue/profil, source/préparation, plans/sessions,
search/incremental, smoothing/steering/avoidance, coordination, DSL et consommateurs
jusqu'à parité. Auditer builds/CI/scripts/tests/docs avant suppression des chemins
FFM/C devenus inutiles. Garder licences/provenance ; adapter puis retirer la
fixture technique doublonnante. Pas d'alias mort, fonction factice ou faux succès.

À chaque unité validée : contexte/décisions/résultats/limites dans docs/,
commit/push segmentés puis remplacer le contexte courant. Le backlog ne bouge
que sur les obligations closes. Pas de qualification globale ou gain CPU/RSS
supposé ; mesurer des parcours comparables si une amélioration est avancée.

#### Ressources

Arbres JNI du banc : 5,94 Mo, objets/bibliothèques/configuration compris, sans
archive brute ou copie SDK. Réutiliser les outils/objets/libs/classes configurés.
Garder FlameGraph et fixtures. Préserver steering.txt utilisateur et foxglove.
Retirer seulement les sorties inactives après jobs terminés et vérifications
canoniques/non liées/non suivies. Pas d'IO runtime implicite.
