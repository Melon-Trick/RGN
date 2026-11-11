# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43b2b — Façade Java de source physique

#### Contexte et résultat requis

U03/U20 laissent mouvements, topologie physique et requêtes à l'hôte. U04/U07
imposent profils explicites, partage borné et lifetimes contrôlés. U19/U25
imposent la composition C++ puis ses bindings réels, sans moteur Java parallèle.
Le [transport C](docs/kernel.md#host-physical-source-transport) et le
[protocole FFM/layouts](docs/kernel.md#host-physical-source-ffm) sont disponibles,
commits 69873498a et ba31905d8 poussés ; preuves archivées dans docs/build.md.
Le [terminal public de profil source](docs/kernel.md#java-source-profile) est
raccordé au résolveur existant. Il ne livre pas une façade publique MovementSource.
Résultat requis : exposer celle-ci sur les mêmes propriétaires, puis qualifier
le chemin Java jusqu'aux commandes/reçus statiques et réparables. T172, l'objectif complet et backlog **17/22** restent ouverts.

Contrainte de stockage réaffirmée : les [caches locaux inutilisés](docs/build.md#local-build-retention)
sont retirés. Les bibliothèques, objets, outils et probes actifs restent disponibles.
Ne pas reconstruire en bloc les exécutables Kernel/Studio hors scope en reprenant
ce lot Java ; construire seulement les cibles réellement nécessaires.

#### Contrat et décisions à appliquer

1. Définir la surface Java de source physique dans une famille dédiée :
   revision/state/expand/describe requis, présence/entrants/completeness
   optionnels, états canoniques et transitions complètes avec from/target/
   action/index de modèle et HostMovementModel.Request existant. Pas de graphe
   de coûts seul ou de mouvements nommés du kernel. Les indices suivent le
   répertoire trié du catalogue immuable sous cette version. Les IDs opaques
   conservent leurs 64 bits, dont zéro et bit haut ; pas de conversion en int.
2. Réutiliser les services de token SourceScope et les codecs Java de travail/
   scratch après lecture de SearchCallback, SearchSourceCallbacks, SearchWire
   et des familles voisines. Un adapter d'émission physique est nécessaire ;
   ne pas recopier le protocole de crédits, expiry ou erreurs. Si une extraction
   ou visibilité interne est nécessaire, conserver les mêmes contrats et
   régresser ses consommateurs directs, sans nouveau framework. Les quotas
   de staging par callback sont publics et explicites, distincts du work/
   scratch natif et des allocations VM/hôte ; pas de réglage caché.
3. Raccorder NavigationContext.source(...) à NativeNavigationContext.create,
   HostCallbacks et aux owners de registres existants. Le C capture déjà les
   modèles/catalogue immuables et les descripteurs ; inspecter borrow/share du
   catalogue avant d'ajouter une rétention Java. La fermeture de l'original
   après capture doit fonctionner, sans copier le catalogue ni créer un arbre
   d'ancêtres/répertoire Java parallèle de modèles. Les HostMovementModel restent
   caller-owned et suivent leur contrat de stubs : fermeture native refusée
   tant qu'ils sont utilisés, arena conservé. Documenter et tester les racines
   Java réellement nécessaires plutôt que supposer qu'un handle supplémentaire
   garantit le lifetime. Les callbacks de source sont retenus avec le contexte.
4. Consommer resolveForSource du builder commun, déjà raccordé au terminal C.
   Préserver son absence réelle de catalogue/sélection et son refus des données
   de mouvements concurrentes, y compris vides. Les contextes ne choisissent
   pas implicitement ce mode. Réutiliser assembly/options/sections/recherche/
   réparation natifs ; les anciens terminaux restent sélectionnés explicitement.
5. Garder owner-thread/non réentrant, close refusé sans libération de stubs,
   callbacks synchrones et causes hôtes préservées. Le callback de révision FFM
   renvoie une valeur sans RgnStatus : une exception Java traitée produit zéro,
   refusé INVALID par le C, avec cause Java. Le callback d'état peut retourner
   CALLBACK_FAILURE. Préserver la différence réelle de statut ; aucune exception
   d'upcall ne traverse C et aucun retour zéro ne vaut succès.
6. Examiner précisément les resets de HostCallbacks et les diagnostics des
   plans/requêtes existants. Le défaut natif de métadonnées reste latched dans
   la source, sans nouvel upcall : sa cause doit survivre à un nouvel appel
   sur ce contexte défectueux. Une erreur transitoire d'un calcul ne doit pas
   devenir la cause périmée d'un plan indépendant. Réutiliser les failure fences
   actuelles en tenant compte du lifetime contexte versus query ; ne pas ajouter
   de registre global ni attribuer toutes les erreurs à la dernière source.
7. revisions.source d'une session est la révision réelle du callback hôte.
   Les snapshots de planning restent immuables jusqu'à retraite ; les batches
   de réparation et la publication du monde courant sont séparés. La séquence
   statique préparée possède ses modèles, sans réinterroger la topologie retirée.
   Conserver les admissions et l'unique autorité existantes. Les tags Ground/
   Volume ne sont pas inventés sur une source avancée ; capabilities absentes
   restent unsupported. Pas de retry, renewal de grant ou succès factice.

Les signatures exactes découlent de la lecture des interfaces/owners existants.
Les décisions sont déléguées : documenter toute précision avant implémentation,
sans nouvelle demande de validation d'architecture. Les mêmes contrats C++
gouvernent les façades ; corriger une contrainte de frontend qui les rétrécit.
Les ressources PMR, contrôles fixes et VM/hôte restent séparées des payloads.

Alternatives exclues : un deuxième moteur Java, adapter artificiellement en
Ground/Volume, des modèles temporaires non retenus, effacer une sélection pour
ouvrir la source, ou un nouveau handle par type C++ sans capacité démontrée.
Ce lot ne ferme pas les lectures/injections géométriques, rotations exactes et
contrôles planaires recensés dans l'audit ; ne pas les effacer de remaining.md.

Trois sources indépendantes reconsultées le 11 novembre pour la frontière :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(signatures, layouts, arenas et exceptions d'upcall),
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks)
(thread des callbacks synchrones et unwind),
[CPython ctypes](https://docs.python.org/3/library/ctypes.html#callback-functions)
(rétention des callbacks utilisés par C). Oracle Arena appartient au même travail
et n'est pas une quatrième source indépendante. Déductions, alternatives et
limites RGN : docs/architecture.md#host-physical-source-transport et
#host-physical-source-ffm. Reconsulter les pratiques spécifiques d'un choix nouveau.

#### Validation et fin

Fixer le scope avant tests dans tools/test/DEVELOPMENT.md. Cinq catégories Java :
composition physique statique/réparable ; contrats/causes ; ressources/staging ;
ownership/thread/réentrance/GC ; révisions/réparation/publication et receipts.
Réutiliser fixtures génériques et owners de suivi/exécution. Vérifier source
à IDs/actions non contigus et bit haut, catalogue/profil originaux fermés,
modèles hôtes retenus et close refusé, absence de callback après retraite,
profil à sélection vide refusé avant callbacks, crédits/scratch exacts et
moins un, optionalité et défaut de métadonnées persistant avec cause originale.

Régressions directes ABI/protocole FFM, puis consommateurs de codecs/profils/
contextes/catalogue effectivement changés. Pas de campagne globale, Studio/Paper,
nouveau package/arbre/SDK ou rapports implicites. Les deux générations/probes
actuels correspondent à ba31905d8 (arguments 63 743/63 712, cap 65 536 conservé).
Ne pas reconstruire/régénérer sans changement de leurs inputs ; les façades ne
justifient pas un nouveau moteur natif. JDK 25 locaux ; cache WSL existant
--project-cache-dir build/gradle/root/cache. Formatter C++ 22.1.8 write/check et
nommage ciblé avec non parsés explicites si C/C++ change. Java possédé : format
idempotent/tokens conservés, commentaires/littéraux inchangés. UTF-8 explicite
sous Windows. Préserver steering.txt, foxglove et FlameGraph.

À la fin : archiver contexte/décisions/preuves/limites dans docs/, mettre à jour
la matrice et le backlog sans fermeture globale non prouvée, commit/push puis
remplacer tout ce bloc. Prochaine action : préciser MovementSource et son raccord
NavigationContext.source à partir des owners lus. Réutiliser le scope SearchCallback
pour les crédits/scratch/expiry ; distinguer le défaut de métadonnées persistant
et les erreurs transitoires dans HostCallbacks. Fixer le scope puis implémenter
la façade et ses cinq catégories, sans nouveau résolveur ou rétention de tableaux.
