# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43b — Audit géométrie, sources et ressources du contexte

#### Contexte et résultat requis

U19/U25 imposent les contrats de composition définis en C++, puis exposés par
les bindings Java : corps/mouvements hôtes, profils, domaines, recherche/réparation,
smoothing, steering/conditions/axes, évitement, reprise, monde/but, quotas,
pilotage et diagnostics. U03/U20 laissent comportements et requêtes physiques
chez l'hôte ; U04/U07 imposent configuration commune/profil et partage sobre.
Une capacité avancée peut avoir une entrée Java directe ou un écart précisément
inscrit selon U25 ; aucune de ces possibilités ne vaut façade factice ou parité
annoncée sans preuve.

La [table de destination générique](docs/kernel.md#generic-destination-table) et
ses [58 contrôles ciblés](docs/build.md#generic-destination-table) sont archivés,
commit ba0d8ca3a poussé. Le [tableau de couverture](docs/build.md#binding-contract-coverage)
distingue ce contrat désormais exposé des autres limites restant à vérifier.
L'inventaire initial est de 62 headers publics dans les six familles ; il ne
prouve pas 62 contrats qualifiés. Backlog **17/22**, T172 et refonte entière ouverts.

Résultat visé : établir la parité fonctionnelle réelle de la géométrie, des
sources et de leur détention/capture, puis corriger le premier écart important
prouvé. L'absence d'un handle par classe C++ ne suffit pas à conclure un manque :
un contexte partagé, des valeurs ou callbacks peuvent déjà exposer la même
capacité. Inversement, une recherche abstraite n'expose pas à elle seule un
MovementSource physique ni ses possibilités de composition.

#### Audit avant code

1. Comparer world/{ground,volume,geometry,cardinal_rotation,rigid_rotation,
   planar_controls}.h et les contrats pertinents de movement/navigation avec
   les transports, whitelists et façades Java actuels. Relever opérations,
   unités/capacités, erreurs, limites, versions, thread et durées de vie.
2. Examiner NavigationBuilder et NavigationContext natifs, notamment les
   surcharges ground/volume possédées ou empruntées, source(shared_ptr<MovementSource>,
   initial, terminal), capture et leurs propriétaires. Ces déclarations sont
   présentes dans navigation/navigation.h ; vérifier leurs consommateurs avant
   de juger leur équivalent Java.
3. Lire NavigationContext, NavigationSourceComposition, AgentPlanRequest,
   NativeNavigationContext et leurs codecs C/Java. Pour chaque possibilité native,
   lier choix/réglages/quotas/callbacks/diagnostics à l'entrée Java qui la fournit,
   fluide ou directe. Distinguer données copiées, ressources partagées, contrôles
   de lifetime et entrées purement techniques propres à C++ (PMR/pointeur opaque).
4. Vérifier la capture commune et ses consommateurs réels : plusieurs demandes,
   profils/corps, providers optionnels, géométrie/révisions, poses et orientation,
   sources générales ou régionales. Lire les qualifications citées et les tests
   actuels ; ne pas transformer une preuve Ground en capacité d'un autre provider.
5. Mettre à jour les lignes correspondantes de docs/build.md et l'usage dans
   docs/kernel.md, sans nouveau journal de dettes. Classer chaque point : exposé
   avec preuve, forme différente mais capacité démontrée, limitation explicite,
   manque concret ou preuve insuffisante. Corriger aussi les remarques périmées
   de remaining.md. Ne pas masquer un manque par une nouvelle promesse réduite.
6. Si un manque produit réel est confirmé, noter ici avant signatures/code son
   contrat, propriétaires, unités/quotas, alternatives, limites et trois sources
   primaires indépendantes pertinentes. Réutiliser les services existants,
   supprimer le chemin remplacé et ses registrations inutiles ; pas de second
   moteur Java, source dupliquée par domaine ou handle ajouté pour la symétrie.

Les décisions dans le produit sont déléguées ; aucun nouveau consentement par
étape d'architecture n'est requis. Demander seulement une intention produit
manquante ou un changement de scope. Cadre déjà sourcé :
[Core Guidelines I.1/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit),
Oracle [Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)/[Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
(un travail), draft ISO C++
[shared_ptr](https://eel.is/c++draft/util.smartptr.shared)/[memory_resource](https://eel.is/c++draft/mem.res)
(un travail). Relire les sources spécifiques au premier choix nouveau issu de
l'audit ; les exigences utilisateur ne sont pas des recommandations à réapprouver.

#### Validation et fin

Fixer le scope dans tools/test/DEVELOPMENT.md avant les tests des seuls correctifs
réels : trois à cinq catégories significatives et seules régressions directes.
Un nom de méthode, un appel nul ou une génération ABI ne prouvent pas une
navigation physique ou toute une surface de configuration. Réutiliser les
fixtures avec leurs hypothèses et les mêmes produits/builds Windows/Linux.

JDK/jextract 25 locaux, cap d'arguments 65 536 inchangé, pas de SDK/cache ou
campagne/rebuild global implicite. Exclure buildNative et generateFfm seulement
quand leurs mêmes inputs/produits sont qualifiés. Cache WSL :
--project-cache-dir build/gradle/root/cache. Formatter épinglé 22.1.8, C++ via le
script du dépôt et naming scopé via les bases existantes, non parsées explicites ;
Java possédé avec garde de tokens/idempotence, commentaires/littéraux conservés.
UTF-8 explicite dans les scripts Windows. Préserver steering.txt, foxglove et FlameGraph.

Ce lot ne peut clore T172 que si l'audit complet prouve chaque exigence de
composition, ou ses écarts avancés permis par U25 sont précisément conservés
au backlog approprié. Le reste du cahier des charges et l'objectif ne se ferment
pas avec cette tâche. Archiver contexte/décisions/preuves/limites dans docs/,
commit/push des unités terminées puis remplacer entièrement ce bloc.
#### Premier écart confirmé et contrat de correction — P43b1

L'audit des six headers world et des consommateurs est archivé dans
docs/kernel.md#geometry-source-parity. La capture Ground/Volume partage bien
la géométrie entre demandes ; la différence de handles seule n'est pas un bug.
En revanche, NavigationBuilder::source(shared_ptr<MovementSource>, ids) permet
un graphe physique hôte absent du transport et de Java. SearchSpace et
RevisableSearchGraph n'en sont pas des équivalents : ils n'offrent ni états
physiques, modèles, ni requêtes reproductibles pour préparation/admission.

Décision : adapter le MovementSource existant dans le transport, sans nouveau
solveur, sans nouveau propriétaire d'exécution, ni handle public par source.
Une entrée additive rgnNavigationContextSource reçoit les callbacks copiés,
les IDs opaques des extrémités, un catalogue natif immuable de modèles, les
registres et les limites de capture existants. Le contexte partage catalogue
et adaptateur ; chaque transition désigne l'index dans l'ordre documenté du
catalogue et transporte from/target/action + MovementRequest complet.
Le catalogue sert ici de propriétaire de modèles, sans génération implicite
de voisins ou réinterprétation des durées de la source. Le profil ne doit pas
résoudre une seconde sélection de mouvements : le refus natif unsupported
existant est conservé avant callbacks. Les requêtes utilisent le même repère
commun que l'hôte ; aucun tag Ground/Volume n'est déduit.

Le consommateur révèle une dépendance supplémentaire : resolve dans
navigation_profile.cpp appelle movements(...) inconditionnellement et
createProfile exige catalogue/sélection. Même vide, une sélection résolue
est distincte d'absence de sélection et reste incompatible avec source().
Ajouter donc un terminal explicite de profil pour source hôte, réutilisant
le résolveur et ses sections/permissions/réparation, avec absence réelle de
configuration de mouvements. Refuser catalogue/sélection/overrides de mouvements
concurrents ; ne jamais retirer silencieusement ces données d'un profil publié.
Préserver tous les terminaux existants. Un paramètre interne explicite peut
sélectionner ce mode dans le résolveur commun ; pas de chemin de résolution
parallèle. La façade Java devra proposer le même choix explicite, partagé
avec son assemblage natif, et ses diagnostics de mouvements indiquer l'absence.

Callbacks requis : revision, state, expand, describe. presence/incoming sont
optionnels et restent unsupported lorsqu'absents ; exhaustion absent conserve
le ready natif pour le problème fini déclaré. Chaque callback de calcul reçoit
un token temporaire du SourceScope existant : crédits/scratch communs via
rgnSearchRemaining/Consume/ScratchAllocate. L'émission physique ne copie aucun
graphe, acquiert le modèle partagé avant le retour, et doit arrêter au premier
refus du sink ; erreurs/indices/flags invalides et refus de ressources sont
latched. Les IDs gardent les 64 bits, y compris zéro. Les états canoniques,
corps et demandes restent vérifiés par MovementSearchSpace, préparation,
publication et autorité existants. Révision et métadonnées restent cohérentes.

Le contexte reste owner-thread/non réentrant. Les callbacks/userdata C vivent
jusqu'à sa destruction acceptée et celle de ses dépendants ; fermer un owner
retenu refuse. Java retiendra ses objets/stubs dans ce même owner, fermera les
arenas seulement après destruction acceptée et conservera les exceptions hôtes.
Les objets catalogue et modèles hôtes suivent leurs lifetimes déjà qualifiés.
PMR process-lifetime dans le transport ; statistiques de capture et contrôles
fixes séparés des charges catalogue/hôte/VM, pas de prétention RSS.

Alternatives : exposer seulement SearchQuery perd la préparation physique ;
reconstruire Ground/Volume ne permet pas une topologie hôte ; retourner des
pointeurs de modèles temporaires depuis les callbacks fragilise les stubs ;
dupliquer le catalogue ou ajouter un owner source/exécuteur est inutile.
L'index exige de conserver la version immuable du catalogue : aucune stabilité
entre versions n'est promise. Les capacités géométriques avancées recensées
dans l'audit restent des écarts séparés, pas résolues par ce raccord.

Trois sources primaires indépendantes relues le 11 novembre :
- [Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html#upcallStub(java.lang.invoke.MethodHandle,java.lang.foreign.FunctionDescriptor,java.lang.foreign.Arena,java.lang.foreign.Linker.Option...)) :
  signatures/layouts exacts, stub lié à son arena et aucune exception sortant
  d'un upcall. Motive le DTO C et la rétention/translation des erreurs Java.
- [Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks) :
  callbacks synchrones sur le thread appelant, synchronisation nécessaire sinon,
  et règles d'unwinding à la frontière. Motive le contrat owner-thread sans
  nouveau thread ni exception traversant l'ABI ; ce n'est pas une dépendance Rust.
- [CPython ctypes, callbacks](https://docs.python.org/3/library/ctypes.html#callback-functions) :
  les références des callbacks doivent vivre tant que C les utilise. Confirme
  indépendamment le besoin de retenir les stubs, sans importer l'API Python.
Ces sources motivent la discipline FFI ; le choix de composition/catalogue est
une déduction des propriétaires et contrats RGN lus, pas une API imposée par elles.

Validation prévue avant exécution dans tools/test/DEVELOPMENT.md : cinq catégories
C (composition physique statique/réparable, contrats/échecs, ressources, propriété,
révisions/publication), puis leurs homologues Java et layouts générés. Régressions
directes contexte/recherche/catalogue seulement ; builds existants Windows/Linux.
Un passage C ne qualifiera pas la façade Java. Prochaine action : raccorder
d'abord le profil sans sélection et l'adaptateur source au transport commun,
puis les cinq catégories ; ensuite génération/layouts et façade Java sous le
même contrat. La correction n'est pas terminée avec ce seul audit de lecture.
