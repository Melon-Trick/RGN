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

Le [support commun](docs/architecture.md#jni-common-support) possède appels/erreurs,
références, confinement et QueryContext réel. Les [valeurs publiques et le chargeur](docs/build.md#jni-public-values)
sont raccordés à l'unique bibliothèque JNI2/C25 ; les autres familles y restent
FFM pendant la reconstruction, sans backend de production sélectionnable.
Leurs contrats restent l'oracle. Sampler indépendant PUBLIC et checks physiques
riches restent ouverts. L'essai ABI26 non qualifié est dans le stash local
b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c ; provenance dans docs/build.md.
Ne pas le réappliquer aveuglément.

#### Etape active — configuration/profils JNI et fermeture des captures publiques

Les [modèles/préparations JNI](docs/architecture.md#jni-movement-owners) et le
[catalogue JNI réel](docs/architecture.md#jni-catalogue-owner) sont disponibles ;
[preuves ciblées](docs/build.md#jni-catalogue-owner). Le terminal catalogue reste
interne tant que sélection/profil et leurs consommateurs ne sont pas raccordés.
La [sélection JNI possédée](docs/architecture.md#jni-selection-owner) est également
disponible, avec inspection copiée et capture explicite de définition ; ses
[preuves](docs/build.md#jni-selection-owner) sont archivées. La factory publique
historique ne doit pas retourner un owner C incompatible.
Le graphe public complet reste le résultat requis ; ne pas terminer P46 sur les
qualifications internes, ni réimplémenter un autre protocole de capture.

**Prochaine action.** Raccorder configuration/résolution et profils aux snapshots
de NativeSelection/NativeCatalogue et aux mêmes shared_ptr de modèles, puis contextes/agents/plans/
sessions/engagements et suivi. Utiliser NavigationConfigurationBuilder et
NavigationProfileBuilder, révisions immuables, patches/permissions/coûts et quotas
existants ; aucun résolveur Java, C DTO pour calculer, racine de callback copiée
ou prêt temporaire RgnMovementModel. Le sampler indépendant doit devenir réellement
sélectionnable dans le builder commun lors du basculement des façades.

La sélection native doit copier ses clés, durées et patches typés sous ressources
publiques et capturer les vraies définitions C++, sans garder leurs façades Java.
Inspecter les getters Selection.keys/patches/limits et leurs usages réels : une
inspection ne doit pas créer des propriétaires de modèles cachés à fermer, ni
renvoyer un faux modèle inutilisable après la fermeture de la source. Distinguer
si nécessaire données d'entrée et métadonnées d'inspection avec le contrat public
correspondant ; conserver tout le contrôle disponible sur les définitions/patches.
Les profils conservent ensuite leurs configurations résolues/provenances natives.

Documenter ici AVANT code les détails d'ownership, publication et rapports, caps,
conversions, introspection et consumers ; trois sources indépendantes pertinentes,
alternatives/limites, puis implémentation sans nouvelle validation d'architecture.
NativeOwner.peerValue/readPeer sous Call est le seul accès de capture synchrone ;
NativeOwner enter/leave protège les opérations du peer. Réutiliser le codec UTF-8
exact, Model.Build et publishPeer ; ne pas restaurer begin/end ou des prêts par
famille. MovementDescription reste l'unique déclaration commune Java.

Qualifier trois à cinq catégories significatives sur les owners réels et leurs
consumers, puis les vrais terminaux publics après leur basculement cohérent.
Fixer les noms dans tools/test/DEVELOPMENT.md avant exécution ; seulement les
régressions directement concernées et arbres existants. Retirer les anciens
prêts/racines/codecs avec leurs derniers usages. Pas de mux FFM/JNI, placeholder,
select factice ou budget renouvelé implicitement. Le backlog reste 17/22 et la
parité complète du DSL reste requise. Les sources et décisions du catalogue fini
sont archivées en docs, pas dans un journal de tâches closes ici.

#### Action suivante — propriétaires natifs de configuration et profils

Le [propriétaire de choix JNI](docs/architecture.md#jni-steering-choice-owner)
retient maintenant le vrai variant SteeringRecipe/SteeringProgram. Capturer son
ChoicePeer.value par readPeer dans les couches commune/profil/requête, sans
reconstruire des clés depuis Snapshot. Ses [preuves](docs/build.md#jni-steering-choice-owner)
ne qualifient ni le profil ni les évaluations de steering. builtinRecipe est
explicitement limité au registre intégré ; les registres personnalisés et
évaluations complètes restent des raccords nécessaires avant basculement public.
Le graphe public complet reste le résultat requis, sans interface factice.

U03/U04/U07/U14/U25. NativeSelection possède le snapshot MovementSelection que le résolveur C++ sait
consommer ; le binding doit maintenant capturer les entrées de NavigationConfigurationBuilder
puis créer/partager/dériver le vrai NavigationProfile. Le modèle de résolution,
les permissions et la provenance existent dans le kernel : les appeler, sans
reproduire leur logique en Java, sans C DTO ou fausse configuration minimale.
Utiliser NavigationConfigurationInput et les mécanismes de capture communs,
pas un deuxième propriétaire de clés/patches dans le transport JNI.

Prendre en compte les sections publiques existantes, la sélection optionnelle
(profil de source physique sans catalogue compris), les révisions, domaines,
réparation, suivi/recovery, smoothing, steering/avoidance et choix/registries.
Le raccord de leurs propriétaires JNI est une dépendance réelle : ne pas ignorer
une section ou annoncer une parité sur le seul profil simple. Aucun factory
public ne bascule vers un graphe de modèles/choix/registres incompatibles ;
aucun mux, prêt C ou chemin concurrent de résolution pour contourner ce raccord.
Le sampler indépendant doit rester un vrai choix du builder public au basculement.

Documenter AVANT code les détails d'API, conversions, ownership des sections,
rapports/caps, publication et consumers. Lire les usages réels du builder Java
et des profils avant remplacement. Les entrées copiées sont immuables ; catalogues,
modèles, recettes et registries sont capturés par leurs vrais propriétaires C++.
Les snapshots ne retiennent pas les façades Java sources ni listes de callbacks.
Configurer puis résoudre avec un grant unique explicite ; zéro reste zéro.
Une requête ne peut fournir une nouvelle capacité physique ; le vrai résolveur
contrôle coûts, génération et permissions. Publier les erreurs/provenances réelles.

Les métadonnées de sélection sont PatchInfo/DefinitionInfo sans modèle caché ;
les patches d'entrée restent distincts. Migrer les getters et limites historiques
avec leurs consommateurs, pas en modifiant leur sens silencieusement. Les caps
natives/conversion/peer/travail n'ont pas le nom wire quand aucun wire n'existe.
Conserver capture de définition explicite, NativeOwner/readPeer/Call, Sequence
du support et createDeclaredModel/buildModel/publishPeer communs ; aucune famille ne recopie
le protocole de publication ou de durée de vie.

Fondements à revérifier pour les nouveaux détails :
[Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines RAII](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii)
et [SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html).
Trois travaux indépendants pertinents, alternatives et limites par choix local ;
aucune nouvelle demande de validation d'architecture pour ce périmètre délégué.

Les builders Java doivent capturer leurs données/capacités à la mutation selon
leur contrat existant, notamment les recettes d'un programme, sans garder des
façades sources fermables jusqu'à build. Conserver statut de premier refus et
fermeture/seal ; les getters status() C++ permettent cette composition sans
conversion après un backend déjà refusé. Inspection = valeurs, capture = owner.
Aucun nouveau grant, retry ou renouvellement d'autorité implicite.

Qualifier trois à cinq catégories significatives sur les vrais profils et
requêtes (configuration, provenance/permissions, ressources, durée de vie,
consommateurs physiques), puis les factories/DSL publics après raccord cohérent.
Fixer les noms/scopes dans tools/test/DEVELOPMENT.md AVANT exécution. Ne pas
recompter les tests de snapshot comme une qualification de profil ou produit.
Windows/Linux, headers avant naming, objets/libs/arbres réutilisés, aucun SDK/
rapport brut. Le contexte des lots terminés est archivé en docs ; objectif.md
ne conserve que ce travail courant. P46, le graphe public complet et 17/22 restent
ouverts jusqu'à preuve du résultat requis.

#### Contrats à appliquer

Organisation : support JNI commun ; adaptateurs par famille ; valeurs et DSL
Java ; kernel inchangé sauf besoin public démontré. Call/invoke protège les
opérations propriétaires ; invokeValue permet les valeurs pures dans un callback.
Ne pas appliquer la barrière propriétaire à toutes les fonctions JNI.
Les calculs passent par les contrats C++, jamais leurs DTO C ni une copie Java.
Les enums sont explicitement mappées, les champs/signatures typés et vérifiés.

QueryContext conserve MemorySegment/Arena pour les accès mémoire vérifiés, sans
Linker/stub FFM et sans JNI par octet. L'arena ferme les vues avant libération
C++. Un refus natif reste mémorisé même si l'hôte l'intercepte. La première
exception hôte conserve son identité après PopLocalFrame ; ne pas la confondre
avec notre exception technique de quota. Aucun crédit renouvelé implicitement.

Les captures natives retiennent les callbacks auprès de leurs vrais objets
partagés ; aucune liste de racines Java par consumer. JavaVM est conservée,
JNIEnv obtenu par thread/appel. La VM survit aux références ; le nettoyage peut
attacher/détacher temporairement son thread, sans callback métier. Résoudre
cycles, quotas de création/capture et statistiques dans les propriétaires réels ;
mémoire JVM et contrôle d'allocateur restent distincts.

Le banc utilise déjà publishPeer avec rollback vérifié ; sa factory privée n'est
pas un terminal public. La factory publique conserve le propriétaire C++ jusqu'au
graphe de résultat Java complet, y compris en cas d'OOM. Régler les quotas
réels du sampler/peer et utiliser le build à ressource possédée ; ne pas fabriquer
une limite depuis un sizeof inconnu ni déguiser le sampler en HostMovementModel.
Préserver les conventions/capacités de l'API C++.

Fondements indépendants : [Oracle JNI](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html),
[draft C++ shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[SWIG Java/directors](https://www.swig.org/Doc4.4/Java.html).
Invocation API, MemorySegment/Arena et javac -h complètent Oracle, sans constituer
trois autres travaux. Recontrôler les sources primaires pertinentes avant les
choix nouveaux, expliquer alternatives/limites. Aucun framework ajouté par défaut.

Le [profil C++ possède la politique externe de requête](docs/architecture.md#native-profile-request-policy),
avec [preuves C++/C/Java ciblées](docs/build.md#native-profile-request-policy).
ProfilePeer JNI doit capturer cette valeur et déléguer ses requêtes au profil,
sans recopier les douze permissions dans le binding. Réparation interne et
droits du demandeur sont distincts ; hériter ne signifie pas modifier.

**Action immédiate : implémenter le propriétaire JNI du profil**, en consommant
NativeSelection/NativeChoice et les sections complètes. Les mutations du builder
capturent les snapshots C++ au moment de leur appel ; aucun emprunt de façade
Java retardé jusqu'à build. Le builder conserve le grant explicite de setup,
son build utilise le résolveur natif commun, et le profil publié ne conserve ni
builder mutable, scratch temporaire, monde ni autorité. Détailler les conversions,
rapports et limites avant ce code, puis tester ses consommateurs réels ; aucun
nouveau détour de politique par famille ni faux profil minimal/public.

#### Qualification et fin de tâche

Définir les noms exacts de tests dans tools/test/DEVELOPMENT.md avant exécution :
composant modifié et régressions directes seulement, trois à cinq catégories par
comportement, Windows puis Linux. Exercer les vraies façades publiques et leurs
consommateurs, callbacks/captures et reçus ; pas uniquement des signatures.

-Xcheck:jni, headers javac -h et version ; formatter C++ épinglé write/check,
naming sur DB ciblées APRÈS génération terminée, non-parsés explicites. Java
formatter/tokens/idempotence/imports. Compilation Java Windows/Linux séquentielle.
Les tâches courantes construisent buildProduct kernel/binding et les probes
explicitement nécessaires, jamais buildNative par défaut. Réutiliser les objets,
libs, classes et outils ; pas de relink des anciens tests hors scope ou SDK copié.

Puis poursuivre search/incremental, smoothing/steering/avoidance, coordination,
DSL et consommateurs jusqu'à parité. Auditer builds/CI/scripts/tests/docs avant
suppression FFM/C. Adapter puis retirer la fixture technique doublonnante.
Aucun alias mort, fonction factice, retry caché ou faux succès.

À chaque unité validée : contexte/décisions/résultats/limites dans docs/,
commit/push segmentés, puis remplacer le contexte courant. Le backlog ne bouge
que sur les obligations closes. Aucun gain CPU/RSS supposé ni qualification
produit globale ; mesurer des parcours comparables pour toute revendication perf.

#### Ressources

Réutiliser les arbres configurés et la petite vue de compilation naming, sans
archive brute ni nouvelle copie SDK. Garder FlameGraph et fixtures. Préserver
steering.txt utilisateur et foxglove. Retirer seulement les sorties inactives
après jobs terminés et vérification canonique/non liée/non suivie. Pas d'IO
runtime implicite ni nettoyage des autres arbres/worktrees.
