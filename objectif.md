# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

U03/U04/U05/U06/U07/U14/U25. L'utilisateur demande des bindings professionnels,
multilangues et maintenables, avec le même contrôle que le C++, en citant RFUI.
[Frontière, alternatives et sources](docs/architecture.md#generated-language-bindings).
Les headers C++ font autorité ; les politiques sélectionnent noms/types/propriété,
sans miroir de signatures ou d'algorithmes dans Java/Rust. Le DSL et sa résolution
restent natifs. La génération remplace la poursuite de glue manuel opération par
opération ; elle ne retire aucune exigence de parité publique.

[Première preuve owner/uint64](docs/architecture.md#generated-owner-probe) et
[qualification ciblée](docs/build.md#generated-owner-probe) archivées. Réutiliser
le banc platform-test/bindings-generation et le support privé déjà construit.
Aucun générateur n'est adopté globalement ; les autres formes restent à prouver.
Ne pas recopier leur journal ici, ni compter ce prototype comme du glue produit
supprimé ou un point global clos.

#### Étape active — callbacks générés et WorkContext emprunté

**Prochaine action concrète : générer le raccord d'un vrai MovementContingency
et de ses valeurs depuis motion/avoidance.h, avec le vrai WorkContext, puis
exercer le callback natif→Java→natif sous Call/QueryScope.** Examiner d'abord
les directors/typemaps réellement produits et les contraintes noexcept ; ne pas
créer un contrat artificiel plus facile uniquement pour faire réussir le banc.

Décisions dans le périmètre délégué : SWIG4.5.1 reste le premier candidat Java,
pas une garantie de résultat. Conserver les mécanismes NativeOwner, Call,
GlobalReference, QueryScope et NativeQueryContext. La politique du premier lot
est réservée aux owners/scalaires sans callback ; ne pas l'appliquer telle quelle
aux emprunts, partages ou autorités physiques. Les signatures et champs viennent
des vrais headers. Une adaptation de forme peut appeler ces contrats sans recréer
leurs règles métier ou une seconde famille de quotas.

Points à résoudre avant implémentation : génération de valeurs copiées et des
retours optionnels ; durée de vie du contexte et de ses vues scratch ; masquage
parent/enfant ; première cause Java avec références JNI valides ; refus mémorisé
si le callback ignore un dépassement ; synchronisme/confinement/réentrance ;
publication et destruction sans callback de cleanup. Un noexcept natif ne permet
pas de propager librement une exception director : expliciter la politique de
capture/refus et les points de publication, sans affaiblir le contrat du kernel.
Toute évolution de mécanisme commun doit servir les deux consumers et avoir ses
régressions directes, sans copie de son implémentation dans le banc.

Décisions de ce lot avant implémentation : la lecture du director brut révèle
une référence description() non possédée et une exception possible sous noexcept.
Un adaptateur de forme natif conservera donc la vraie description copiée ; seul
bounds hérité sera dispatché. Les records/enum Java et leurs conversions seront
dérivés des champs publics de l'AST Clang, pas d'une liste de champs manuscrite.
Aabb gardera sa factory native fromCorners et ses getters publics via une politique
explicite. Cette extraction bornée n'est pas un nouveau parseur C++ généraliste.
Le contexte sera ouvert/fermé par la politique native autour de l'upcall, avant
la conversion du résultat ; Call doit pouvoir capturer l'exception sans dépiler
le frame qui contient encore le résultat. Réutiliser sa logique de première
cause, sans second automate. Alternatives écartées : référence director brute,
contexte à fermer par l'utilisateur ou duplication des DTO/quotas en Java.
Sources de ces choix : SWIG director typemaps/exception specifications,
Oracle JNI references/exceptions, ISO except.spec/except.terminate et Clang AST.
Les callbacks noexcept de métadonnées ne seront pas rendus artificiellement
throwing ; aucune exception hôte ne sera effacée pour obtenir un succès.

L'inspection suivante révèle aussi un upcall de destruction et un protocole
d'ownership propres aux directors. Pour éviter de remplacer nos garanties par
ces mécanismes, essayer une politique callback dérivée de l'AST Clang et utilisant
le CallbackDispatch déjà qualifié ; SWIG génère les downcalls du propriétaire.
Les interfaces/records/conversions et signatures d'override viennent des headers.
Seules la classification métadonnée figée/calcul emprunté et les politiques de
types/scopes sont écrites. Ce choix évite un second runtime callback et ne demande
pas de modifier Call. Refuser les formes hors politique au lieu de produire une
adaptation JNI par opération. Ce backend expérimental reste à mesurer et qualifier.

Sources primaires indépendantes à reconsulter avant choix de politique :
[SWIG Java](https://www.swig.org/Doc4.5/Java.html)
(typemaps, directors, références et exceptions),
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html)
(threads, références et erreurs),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared)
(propriété/destruction),
[Clang LibTooling](https://clang.llvm.org/docs/LibTooling.html)
(structure réelle des types).
Distinguer recommandation, décision et preuve. Consigner ici raisons,
alternatives et limites avant de coder ; pas de nouvelle validation utilisateur
pour une étape d'architecture dans le périmètre déjà autorisé.

#### Qualification et critères de poursuite

Fixer le scope exact dans tools/test/DEVELOPMENT.md avant exécution, trois à cinq
catégories : génération/valeurs réelles ; callbacks/scopes expirants ; ownership/
thread/réentrance/première cause ; crédits/scratch et dépassement ignoré ;
consommateur natif réel. Windows puis Linux JDK25/-Xcheck:jni. Un seul runtime
JNI par JVM ; une bibliothèque dont la liaison est terminée avant chargement.
Ne pas qualifier un producteur SWIG Linux par le seul test des sorties Windows.
Réutiliser objets/libs/classes ; main inchangé : javac/JVM directs, pas de Gradle
ni campagne globale. Rejouer seulement le composant et ses régressions directes.

L'adoption exigera encore valeurs double/uint64/optional/collections, owner partagé,
close refusé avant règlement physique, publication vérifiée et chaînage fluent
réel. Mesurer politiques/glue ajoutés et code produit effectivement retiré, sans
gain CPU/RSS ou pourcentage de génération inventé. Si la politique impose de
recopier les API/automates, documenter le refus et comparer une alternative
sourcée plutôt que promouvoir un prototype incomplet.

Rust doit consommer le même contrat via un backend adapté (CXX/autocxx ou surface
C générée à comparer), sans JNI, module vide ou promotion de l'ancien C25.
RFUI reste une référence de packaging/contrôles/retention ; son générateur
Java→JNI ne remplace pas notre autorité C++. Aucun nouveau mux FFM/JNI.

La registration physique des permis, les autres terminaux coordonnés, sources
custom, recherche/incrémental custom, sampler et basculement cohérent du DSL/
factories restent obligatoires en P46. JNI2/C25 dans l'unique rgn_java ; les
familles historiques restent FFM pendant leur migration. Auditer builds, CI,
scripts, tests et documentation avant retrait des derniers chemins sans consumer.
Ne pas réappliquer le stash ABI26 non qualifié ni restaurer le lot manuel retiré.

#### Cycle et ressources

CPP formatter épinglé write/check puis naming sur commandes finales, modifiés
non parsés explicites ; Java format/tokens/idempotence/imports. Aucune copie SDK
par tentative ni archive brute. Outils de développement explicites/épinglés,
sorties bornées sous build, retrait des seules sorties possédées et chemins
canoniques contrôlés. Pas d'écriture runtime implicite ou téléchargement produit.
Conserver FlameGraph, Studio/fixtures utiles, licences, worktrees et stashes.
Ne pas modifier/stager docs/edgn/steering.txt ni modifier test/integrations/foxglove.

À chaque unité validée : archiver contexte/décisions/sources/preuves/limites dans
les docs existantes, commit/push segmentés, puis remplacer le bloc actif entier
ici. Pas de journal de tâches closes ni document de stratégie parallèle.
Le jalon P46, le backlog 17/22 et l'objectif global restent ouverts jusqu'à leurs
vrais critères de fin ; ce lot ne réduit pas leur périmètre.
