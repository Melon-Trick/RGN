# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif demeure actif jusqu'à sa réalisation complète ; terminer une unité
ne ferme aucune obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43b2 — Source physique et profil hôte dans les bindings Java

#### Contexte et résultat requis

U03/U20 laissent les mouvements et les requêtes physiques à l'hôte ; U04/U07
imposent profils explicites, partage borné et lifetimes contrôlés. U19/U25
imposent les contrats natifs puis une façade Java complète, sans moteur Java
parallèle. L'[audit géométrie/source](docs/kernel.md#geometry-source-parity)
reste l'inventaire des capacités exposées et des écarts avancés ; T172 et le
backlog global **17/22** restent ouverts.

Le [transport C de source physique](docs/kernel.md#host-physical-source-transport)
et le profil sans sélection résolue sont maintenant disponibles, commit
69873498a poussé. Leurs [40 contrôles ciblés](docs/build.md#host-physical-source-transport)
ne prouvent ni nouveaux layouts FFM ni façade Java. Résultat requis de cette
action : exposer ce même contrat aux chaînes et appels directs Java, avec
modèles possédés, callbacks hôtes, quotas/diagnostics et parcours physiques
statique/réparable jusqu'aux commandes et reçus. Pas d'alias factice.

#### Raccord retenu et décisions à appliquer

1. Générer depuis le même navigation.h : ajouter les trois exports
   rgnNavigationProfileAssembleForSource, rgnNavigationContextSource et
   rgnMovementSourceEmit à la whitelist, et les quatre records
   RgnMovementNodeResult, RgnMovementTransition, RgnMovementLookup,
   RgnMovementSourceCallbacks avec leurs typedefs de callbacks nécessaires.
   Étendre le probe C/FFM des tailles, alignements et offsets réels. Ne pas
   recopier manuellement les layouts. ABI 11 et anciens records inchangés ;
   cap d'arguments 65 536 inchangé. Outils JDK/jextract 25 locaux, deux OS.
2. Exposer le contrat physique dans une famille Java dédiée, plutôt que le
   confondre avec SearchSpace/RevisableSearchGraph : revision/state/expand/
   describe, présence/entrants/completeness optionnels, transition complète
   avec modèles du catalogue immuable et MovementRequest. Réutiliser les
   services de callback existants (crédits, scratch, statuts et failure fence)
   après lecture de leurs codecs, sans second protocole de quotas ou calcul.
   Les index de modèles suivent le répertoire trié de cette version, pas les
   IDs de modèles ni l'ordre d'entrée. Les IDs d'états/actions conservent leurs
   64 bits, dont zéro et bit haut ; ne pas les tronquer en ordinal Java int.
3. Ajouter NavigationContext.source(...) en réutilisant create/Lifetime/
   HostCallbacks et les owners de registres actuels. Retenir une part native
   indépendante du catalogue et les références Java nécessaires aux modèles
   hôtes/stubs. Lire MovementCatalogue.share et ses accès internes avant
   d'ajouter une rétention ; fermer l'original après capture doit fonctionner
   sans copier le catalogue ni créer un répertoire Java parallèle. Un modèle
   hôte encore utilisé doit conserver son refus de fermeture et ses stubs.
4. Exposer le terminal explicite de profil pour source hôte dans le builder
   commun (resolveForSource si compatible avec les terminaux existants).
   Réutiliser l'assemblage/options/sections/réparation natifs, sans catalogue
   ni sélection résolus. Refuser les données de mouvements concurrentes,
   y compris une sélection explicitement vide ; conserver la distinction
   absence/vide. Ne jamais retirer des mouvements d'un profil déjà publié ni
   déduire ce mode automatiquement du contexte ou de l'absence d'une liste.
   Les terminaux existants et leurs lifetimes restent qualifiés séparément.
5. Garder le contrat native owner-thread/non réentrant. Stubs et objets de
   callback restent vivants jusqu'à destruction acceptée des dépendants ;
   aucun arena libéré après un close refusé. Catcher toute exception d'upcall,
   conserver sa cause hôte et laisser le défaut/les limites natifs latched.
   Une exception de métadonnées ne devient pas une vue zéro valide ; ce défaut
   exige un nouveau contexte explicite. Pas de retry ou croissance de grant.
6. Les révisions source des sessions sont celles du callback hôte. Les
   snapshots de planning restent immuables jusqu'à leur retraite ; une
   réparation ne publie pas le monde courant. rgnSessionPublishWorld reste
   explicite. Une séquence statique préparée possède ses modèles et ne
   réinterroge pas la topologie retirée ; ne pas inventer un nouveau refus
   d'admission. L'autorité existante réalise et observe chaque mouvement.

Les signatures Java exactes se choisissent après lecture du builder et de ses
lifetimes ; les décisions de conception sont déléguées, pas de nouvelle porte
d'approbation. Conserver le même contrat public natif et corriger les consumers
si une forme de façade le contraint. Les ressources techniques PMR, userdata
et contrôles JDK/allocateur restent explicitement distingués des quotas de
payload ; pas de prétention RSS. Les appels Java réels deviennent la preuve.

Alternatives exclues : produire seulement un graphe de coûts, forcer cette
source dans Ground/Volume, retourner des modèles temporaires non retenus,
recréer le moteur dans Java ou effacer une sélection pour accepter le profil.
Un nouveau handle par classe C++ ne prouve pas une capacité. Ne pas étendre
ce lot aux lectures/injections GroundMesh/Volume, rotations exactes ou contrôles
planaires déjà listés comme écarts distincts dans remaining.md.

Trois sources indépendantes du contrat à reconsulter pour les détails FFM :
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
(layouts/upcalls/arenas et exceptions),
[Rustonomicon FFI](https://doc.rust-lang.org/nomicon/ffi.html#asynchronous-callbacks)
(callbacks synchrones sur le thread appelant et unwind),
[CPython ctypes](https://docs.python.org/3/library/ctypes.html#callback-functions)
(rétention des callbacks utilisés par C). Alternatives, déductions RGN et limites
sont archivées dans docs/architecture.md#host-physical-source-transport ; les
sources ne sont pas présentées comme une prescription du vocabulaire RGN.

#### Étape de génération P43b2a

Le protocole est qualifié séparément avant la façade : le probe compare tous
les offsets des quatre nouveaux records, avec le même contrôle strict pour
chaque ancien record (longueur attendue propre à sa ligne, pas un nombre libre).
Trois catégories JVM appellent réellement profil/contexte/émission/callbacks
et search ; une sonde d'exports à pointeurs nuls ne constitue pas la preuve.
Leurs erreurs et lifetimes sont testés dans leur contrat FFM brut. Les hôtes
et mouvements sont des fixtures de test, sans nouveau service de production.
La façade et son test physique complet restent l'action après cette étape.

#### Validation et fin

Inscrire le scope avant tests dans tools/test/DEVELOPMENT.md. Cinq catégories
Java significatives : composition physique statique/réparable ; contrats et
causes hôtes ; ressources/staging ; ownership/threads/réentrance/GC ; révisions,
réparation/publication et receipts. Réutiliser les fixtures génériques et les
owners de suivi/exécution. Inclure la fermeture des catalogues/profils d'origine,
les modèles hôtes retenus, index/IDs exacts, flags/refus natifs, optionalité des
capacités et absence de callback après retraite. Les étapes FFM seules peuvent
être qualifiées séparément, sans prétendre clore la façade.

Régresser seulement ABI et consommateurs directs de profils/contextes/catalogue
modifiés. Pas de campagne entière, Studio/Paper, nouveau package/arbre/SDK ou
rapports implicites. Windows/Linux x64, builds et caches existants ; cache WSL
--project-cache-dir build/gradle/root/cache. Ne supprimer buildNative/generateFfm
des commandes que si leurs produits correspondent aux inputs réellement qualifiés.
C++ formatter 22.1.8 via tools/format_cpp.py write/check ; nommage ciblé sur bases
existantes avec non parsés explicites. Java possédé : format idempotent et garde
de tokens, commentaires/littéraux conservés. UTF-8 explicite sous Windows.
Préserver steering.txt, foxglove et FlameGraph. Commit/push des unités validées.

À la fin, archiver contexte/décisions/preuves/limites dans docs/, actualiser la
matrice de parité et le backlog sans fermer d'obligation globale non prouvée,
puis remplacer ce bloc entier par l'écart suivant. L'objectif complet demeure
actif. Prochaine action : lire whitelist/probe et codecs de callbacks/catalogue,
puis générer et qualifier les nouveaux stubs/layouts avant la façade Java.
