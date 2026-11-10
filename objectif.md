# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U04/U07 gardent
configurations publiques commune/par profil et ressources bornées. U20 garde
les descriptions de mouvements et requêtes physiques chez l'hôte. Java compose
et transporte ces contrats, sans algorithme ni autorité de navigation copiés.

Les contrats/propriétaires et preuves se trouvent dans :
[profil C++](docs/kernel.md#native-profile-following-chain),
[requête native](docs/kernel.md#native-agent-request),
[contexte capturé](docs/kernel.md#native-navigation-context),
[chaîne Java de contexte/requête](docs/build.md#java-native-context-chain),
[suivi/reprise de profil C/Java](docs/build.md#profile-following-recovery-bindings),
[preuve d'arrêt et afterStop C/Java](docs/build.md#owned-stop-restart-binding) et
[ses décisions sourcées](docs/architecture.md#owned-stop-restart-binding).
L'entrée commune complète de reprise, les contextes mixtes/orientés, les modèles
hôtes non exposés dans les profils et le reste du DSL gardent leurs écarts.
Le grand chaînage complet, sa parité et le produit entier restent l'objectif.
remaining.md reste 17/22 ; une tranche ne ferme pas les cinq obligations larges.

### Action courante — P36e3 — configuration commune complète des profils

#### Problème à résoudre

Le kernel accepte MovementExecutionSettings.recovery dans les valeurs communes
de NavigationConfigurationBuilder, puis les sections entières de profil/requête
peuvent le remplacer sous leurs contrats. Les bindings exposent ces dernières
sections et leurs diagnostics, mais leur entrée commune historique ne fournit
que les tolérances/pas/bytes d'exécution. commonSteering traite un cas particulier ;
il ne représente pas un mécanisme général de réglages communs typés. Il manque
la possibilité de configurer la reprise commune sans fausser son origine en profil.

Rendre cette composition fidèle aux owners et au résolveur C++, sans ajouter
un endpoint par champ, un résolveur Java ou un second graphe de configuration.
Ne pas rétrécir le grand DSL à cette lacune ; les autres écarts restent au périmètre.

#### Audit initial constaté

RgnNavigationProfileInput contient positionError/velocityError/timeError,
maximumStep et samplingBytes, sans politique de reprise. RgnNavigationSteeringLayers
contient seulement commonSettings/common/profile/composition pour les choix
steering. Builder.execution(PreparationSettings) règle le niveau commun ;
execution(NavigationSections.Execution) appelle la sous-chaîne du profil.
Aucun commonExecution complet n'est présent. Les C Compose/Sections/Steering
convergent déjà sur composeProfile/resolve ; il faut auditer cette composition
avant d'étendre sa surface. Les DTO ABI 6 existants ne peuvent pas s'agrandir
silencieusement. Aucun choix de transport nouveau n'est décidé par ce constat.

#### Prochaine action concrète

1. Auditer configuration/capture/ProfileComposition C++, NavigationSettings et
   origines/permissions ; puis toutes les entrées C de profil, leurs consommateurs
   C/Java, couches steering, encodeurs et limites. Identifier réglages communs
   encore incomplets et rôles réellement nécessaires ; ne pas confondre bloc
   atomique commun, bloc de profil et override de requête.
2. Rechercher au moins trois sources primaires indépendantes pertinentes, puis
   écrire ici décision/alternatives/limites avant code. Comparer entrée agrégée
   et couches typées avec wrappers actuels ; éviter nouvelles variantes par champ,
   layouts ABI 6 cassés implicitement, configuration parallèle ou handlers sans
   consommateur. La décision d'architecture est déléguée, pas un nouveau vote.
3. Composer les valeurs communes via le vrai NavigationConfigurationBuilder avant
   capture/résolution, sous les grants et limites publics. C++ garde le contrat de
   propriété, priorité/provenance et validation ; Java ne fusionne pas les couches.
   Réutiliser les sections et propriétaires actuels, avec clés/poids/choix acquis
   correctement, sans placer observations/callbacks/exécution dans un profil.
4. Garder les blocs entiers : absence hérite, zéro est littéral, substitution
   explicite remplace. Une configuration commune de reprise doit rester COMMON
   dans les snapshots principal/réparable ; profil et requête gardent leurs origines
   et permissions exactes. Coût/préférence ne crée aucune capacité physique.
5. Migrer les consommateurs nécessaires vers le chemin réellement unifié ; avant
   suppression, vérifier builds, scripts, CI, tests et documentation. Retirer les
   aliases/registrations devenus inutiles avec leurs usages, conserver explicitement
   les consommateurs encore nécessaires. Pas de bloat de wrappers prétendument SOLID.
6. Définir avant tests trois à cinq catégories pertinentes dans tools/test/DEVELOPMENT.md :
   valeurs/origines/substitutions, permissions/validation, ownership/immutabilité,
   quotas exacts/insuffisants, parcours physiques Ground/Volume statiques/réparables
   avec la reprise commune. Qualifier C++/C/JVM et leurs seules régressions directes
   sur Windows/Linux ; probes ABI/FFM si touchées, sans Studio/Paper global.
7. Réutiliser builds/outils/JDK/jextract/produits, aucune copie SDK ni nouveau cache
   par essai. Formatter C++ --write puis --check avant compilation, Java lisible,
   types qualifiés seulement dans imports ou par owner imbriqué importé. Auditer
   nommage via bases existantes, unités non parsées annoncées. Commenter les coûts
   des optimisations et mesurer toute affirmation CPU/RSS.

#### Décision documentée avant code — P36e3

Remplacer les trois endpoints Compose/ComposeSections/ComposeSteering par
rgnNavigationProfileAssemble(assembly, output, report), avec un DTO agrégé de
setup (entrées existantes, options/politique, composition, blocs communs typés,
additions et choix steering commun/profil/composition). Retirer le DTO spécialisé
RgnNavigationSteeringLayers et l'API Java commonSteering après migration des
consommateurs trouvés : fixture C, deux contrats C++, Volume/contexte C et
ProfileProgramContract/NativeNavigationProfile Java. Pas de wrappers morts.
Les autres Create/Resolve encore consommés gardent leur chemin partagé existant.

ABI **7 explicite**, car des symboles sont retirés ; aucune compatibilité ABI 6
n'est annoncée. Ne pas élargir silencieusement un DTO existant. Régénérer FFM,
probes et consommateurs sur les deux OS. C'est un SDK en refonte non publié ;
ni anciens paquets ni changement de licence/visibilité. Alternatives écartées :
endpoint commonExecution puis autres par bloc (prolifération), nouveau moteur de
configuration/owner (duplique le kernel), élargissement non versionné (dangereux),
conserver les wrappers sans appelant après migration (code mort).

Java common(NavigationSections, ConfigurationLimits) acquiert les valeurs et
partage le choix dans l'owner actuel, composé seulement comme commonSteering
jusqu'ici. Il remplace entièrement la sélection commune précédente ; les champs
absents viennent des entrées legacy du même bloc commun, sans dépendance à l'ordre
des setters legacy. C'est la construction d'UNE valeur NavigationSettings avant
NavigationConfigurationBuilder.common, pas une nouvelle couche de résolution.
Les blocs entiers sélectionnés remplacent leurs données legacy ; ces dernières
ne sont alors pas des valeurs actives fournies au résolveur. La validation de
toutes les couches réellement fournies (common/profile/request) reste native,
même si l'une est ensuite masquée. Profil/requête ne changent pas leurs permissions.

Le lecteur de sections existant convertit les données. L'assemblage C++ copie
les blocs communs complets dans NavigationSettings avant capture ; pas de merge
Java ni origine profil fabriquée. strategy/incremental communs sont exclusifs :
incremental convertit sa famille et ses ressources vers les champs natifs communs,
sans créer une réparation. Routing.repair garde la sélection/révision et les
ressources explicites de la vue réparable. Choisir une clé incrémentale commune
sans sélectionner une stratégie statique pour la vue statique ne fabrique pas
un solveur compatible : l'ouverture garde son refus réel. Les callbacks/observations
n'entrent jamais dans les profils. Les extensions/contexts non exposés restent ouverts.

Les bornes de résolution Following deviennent explicites dans l'assembly et
ProfileComposition.Settings (maximumFollowingCandidates/maximumFollowingBytes),
au lieu de dépendre implicitement du bloc gagnant. Zéro est littéral, pas une
croissance de grant. Les limites de chaque bloc préflitent sa conversion ; le
résolveur natif valide les couches avec le cap global et publie le bloc choisi
sous min(cap global, cap de publication sélectionné). Capture/staging/policy/wire
restent distincts. Les consommateurs/factories de tests choisissent leurs caps ;
Java ne déduit pas un max de toutes les couches. Le choix des origines/priorités
reste exclusivement dans le résolveur C++ existant.

K caractères, W poids, P passes : conversion/capture O(K+W+P), état supplémentaire
O(1) pour le DTO/rôles fixes, payloads possédés sous les quotas existants. Aucun
index par agent, historique de snapshots, nouveau grant ou effet physique. Les
allocations standard/VM et le coût hôte restent séparés des compteurs PMR ; aucun
gain CPU/RSS n'est revendiqué. Toute nouvelle optimisation porte ces limites au code.

Sources primaires indépendantes consultées le 10 novembre 2026 :
- [ROS 2 Parameter API design](https://design.ros2.org/articles/ros_parameters.html) :
  groupes atomiques, validation et propriété explicite. Appuie les blocs typés
  et leur propriétaire ; c'est un document de conception, pas une preuve de notre
  implémentation, et ni ROS ni un blackboard ne sont ajoutés au runtime.
- [Abrahams, Exception Safety](https://www.boost.org/doc/libs/1_31_0/more/generic_exception_safety.html) :
  invariants, absence de fuite et distinction de garanties. Appuie acquisition
  puis publication/retirement des ressources ; un effet natif publié n'est pas
  annulé fictivement si une observation ou un consommateur échoue ensuite.
- [C++ Core Guidelines R.1/R.34](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii) :
  RAII et partage explicite, réutilisation des owners. Ne prouve pas les quotas,
  la validité physique ou une origine de configuration.
- [Libabigail overview](https://sourceware.org/libabigail/manual/libabigail-overview.html) :
  symboles/layouts exportés appartiennent à l'ABI. Justifie ABI 7 lors de ces
  suppressions et probes indépendantes ; le document concerne ELF, pas PE,
  donc la validation Windows reste indispensable.

La génération FFM remplace son répertoire possédé par OS après vérification
canonique de chaque parent sous le build. Sinon les sources du DTO retiré
resteraient présentes malgré la nouvelle whitelist. Suppression sans suivre les
liens, aucune action dans les autres builds/caches/paquets ; échec de génération
explicite, jamais sources périmées présentées comme produit neuf. Cette opération
est un outil de build opt-in, pas une écriture implicite du runtime.

Le nettoyage généré vérifie aussi le chemin réel de chaque répertoire AVANT
sa descente (y compris les jonctions Windows), visite les fichiers sans suivre
les liens et supprime en post-ordre. F entrées, profondeur D : O(F) visites et
O(D) état de parcours ; pas de tri O(F log F) ni de liste globale des chemins.
[Files.walkFileTree, JDK 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/file/Files.html)
documente parcours/erreurs/liens ; les checks canoniques gardent notre frontière
possédée, sans prétendre résoudre une mutation concurrente hostile du filesystem.

Cinq catégories avant tests dans tools/test/DEVELOPMENT.md ; toutes les suppressions
viennent avec leurs migrations/registrations. Une unité ne clôt pas T172.

#### Frontières à conserver

- Le DSL et les services sont d'abord C++. Une option Java ne qualifie pas une
  capacité absente ni une physique copiée. Les mouvements restent déclarés par l'hôte.
- Une seule autorité : planning/annulation/fermeture ne sont pas un arrêt appliqué.
  UNKNOWN garde commande/autorité ; aucun effet resoumis, retry ou grant renouvelé.
- afterStop copie les faits scellés et au plus un modèle partagé. Un Info/diagnostic,
  une preuve vide ou Java étrangère ne remplace pas la preuve native. Nouvelle
  demande, révisions, budgets et admission demeurent explicites ; pas de vieux IDs
  réutilisés après remesh sans mapping, ni anciennes exécutions retenues en cache.
- Les refus orientés/poses/coordination/passivité et évitement protégé restent
  explicites. Le contexte C/Java n'a pas les callbacks orientés ; ces axes n'ont
  pas de pont de reprise. ExecutionDriver refuse RETARGET.
- Portées/racines fortes des callbacks conservées, fermeture refusée sans retrait
  prématuré. Capture, wire, géométrie, calcul et publication ont leurs quotas.
- Préserver docs/edgn/steering.txt, licences, FlameGraph et intégrations non concernées.

### Qualification et critères de fin de T172

Conserver tout le périmètre : corps/mouvements/domaines, recherche/réparation,
smoothing, steering/gardes, évitement/reprise, limites et agent/monde/but. Il faut
les grands chaînages possédés natifs, puis la parité Java, mêmes configurations/
provenances/permissions et réalisations physiques Ground/Volume. Un transport
ou une syntaxe ne qualifie pas un service absent ni toute une obligation globale.

Après chaque unité qualifiée : archiver contexte/décisions/sources/preuves dans
docs/, commiter/pousser conventionnellement par lots cohérents, puis remplacer
ce bloc par la prochaine lacune réelle. Aucun journal de tâches closes ici.
Architecture déléguée : poursuivre sans validation étape par étape, demander
seulement une intention produit manquante ou un vrai changement de périmètre.
L'objectif global reste actif tant que ses exigences complètes ne sont pas prouvées.

Le premier generateFfm Windows de qualification échoue en reparsage libclang
avec TEMP/TMP hérités du sandbox. Après terminaison vérifiée, le même jextract,
header et arguments réussissent avec TEMP/TMP dirigés vers le scratch déjà
possédé et vérifié. La propriété Java java.io.tmpdir ne configure pas les
bibliothèques natives. Le task donnera donc aussi TEMP/TMP à son processus
jextract Windows, sans changer l'environnement global ni créer de cache.
Le scratch reste celui de génération explicite et les erreurs restent fatales.
Retirer également de la whitelist FFM les cinq fabriques Create de profil
sans appelant Java depuis Assemble ; leurs exports C consommés restent présents.

Références complémentaires du réglage outil (10 novembre 2026) :
[Clang, variables de temporaires](https://clang.llvm.org/docs/CommandGuide/clang.html),
[Microsoft GetTempPathW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-gettemppathw)
et [Gradle Exec.environment](https://docs.gradle.org/current/dsl/org.gradle.api.tasks.Exec.html).
Elles décrivent respectivement les variables natives, leur résolution Windows
et l'environnement de l'enfant. Le test comparatif local motive le contournement ;
il ne prouve pas que tous les incidents libclang ont cette cause.
