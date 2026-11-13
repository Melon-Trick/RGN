# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

U03/U04/U05/U06/U07/U14/U25. Les bindings doivent rester complets, maintenables
et dérivés des contrats C++, avec les mêmes possibilités de composition. RFUI
sert de référence de frontières/outillage ; Java ne définit pas le kernel ou
son DSL. [Décisions et alternatives](docs/architecture.md#generated-language-bindings).
Les headers font autorité ; la sélection d'export ajoute des politiques, sans
second inventaire manuscrit de champs/signatures ou résolution Java.
La parité publique et le retrait des chemins remplacés restent requis.

Les preuves [owner](docs/build.md#generated-owner-probe),
[valeurs/callbacks](docs/build.md#generated-callback-probe),
[profils partagés](docs/build.md#generated-profile-probe) et
[fermeture refusée d'autorité](docs/build.md#generated-execution-probe) sont
archivées avec leurs limites. Les formes éprouvées permettent maintenant une
première intégration par famille ; aucun SDK généré complet n'est déclaré livré.
Ne pas prolonger les prototypes sans traiter une forme réellement nécessaire.

#### Étape active — première famille du produit : changements partagés et collections

**Prochaine action concrète : inventorier SearchChangeSet/SearchChangeSetBuilder
(planning/search_graph.h), NativeChanges et son changes.cpp JNI, leurs consumers
sessions et le SearchChanges public encore FFM. Tracer les captures, états et
largeurs de scalaires, puis remplacer l'adaptation JNI de cette famille par la
génération au sein du produit compilé, avec collections bornées et vrais consumers.**
Le périmètre est une famille fonctionnelle complète, pas un wrapper scalaire de
plus ou une nouvelle démo. Garder le même moteur, les mêmes données et snapshots.

Choix de trajectoire : conserver Clang pour les déclarations et SWIG/JNI avec les
politiques éprouvées comme premier backend ; intégrer une famille cohérente avant
d'étendre à tout le SDK. Le backend doit générer les opérations/conversions/valeurs
répétitives et permettre le retrait concret du glue remplacé. Aucun pourcentage
ou gain CPU annoncé sans mesure. Les collections et outillage sont traités dans
cette intégration, sans qualifier par avance toutes les signatures ou Rust.
Documenter ici les décisions détaillées, raisons, alternatives, sources et limites
avant leur implémentation. Architecture déléguée : pas d'approbation répétée.

Contraintes à préserver dans ce lot :

- SearchChangeSet partage son répertoire C++ immuable ; pas de copie par agent
  ou de conversion en table Java servant de seconde source de vérité.
- L'upstream vit jusqu'au dernier snapshot. Les arrays d'entrée sont capturés
  sous leurs caps/grants avant retour ; aucun span ou pin JVM conservé par un
  builder. states() natif emprunte son owner ; les pages Java sont des copies
  bornées sous limites explicites, sans sortie partielle présentée comme succès.
- Les IDs gardent tous leurs bits uint64, dont zéro et bit haut. Distinguer leur
  représentation des comptes/tailles Java limités, sans conversion signée implicite.
  Les révisions, ordre/dédoublonnage, quotas et résultats viennent du kernel.
- Préflight, construction, publication et refus restent distincts. Pas de retry,
  reset de grant, débordement ignoré ou chute sur un ancien résultat. Réutiliser
  NativeOwner/Call/PMR/publishPeer, sans registre d'owners parallèle.
- Le contrat C++ n'est pas recopié dans des records/signatures manuscrits à chaque
  langage. Les politiques sémantiques précisent copie/partage/emprunt et erreurs ;
  une forme inconnue échoue explicitement. Pas de DTO JSON ou méthode opaque
  générique pour contourner une opération manquante.

Auditer les consumers avant bascule : SearchChanges.create public est encore
FFM ; NativeChanges alimente les sessions JNI internes qualifiées. Un handle
C25 et un peer JNI ne sont pas interchangeables. Remplacer une chaîne cohérente,
retirer ses anciennes registrations ensemble, et ne pas aiguiller la factory
publique vers des consumers incompatibles. L'intégration interne ne clôt pas
la migration publique. Conserver les familles historiques encore consommées
jusqu'à leur migration, sans ajouter de mux sélectionnable ou rétablir un stub.

Sources indépendantes à confronter aux choix précis :
[Clang AST](https://clang.llvm.org/docs/IntroductionToTheClangAST.html),
[SWIG Java](https://www.swig.org/Doc4.5/Java.html),
[Oracle JNI functions/arrays](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html#array-operations),
[draft ISO span](https://eel.is/c++draft/views.span).
Consulter leurs sections pertinentes avant code ; trois pages du même outil
ne sont pas trois travaux indépendants. Les limites mémoire/temps observées
et les règles d'ownership RGN se démontrent par les vrais consumers.

#### Qualification et critères de poursuite

Décisions du lot, après lecture des consumers : conserver SearchChanges public
FFM jusqu'à la migration de ses consumers ; remplacer NativeChanges interne et
son adaptation JNI en entier. Son peer garde exactement un SearchChangeSet C++
partagé, sans nouvel état de navigation. Le header C++ de projection possède les
caps et métadonnées spécifiques au binding ; Java/records/conversions répétitives
en découlent. Cette projection JNI n'est pas une ABI universelle ni une dépendance
du futur backend Rust, qui repart des mêmes contrats C++ du kernel.
Les tableaux utilisent Get/SetLongArrayRegion par blocs fixes, pas de pin retenu
ou copie JVM entière implicite. Le préflight précède la staging PMR et le même
grant couvre copie et build. Une page emprunte le snapshot seulement pendant
l'appel ; le tableau Java est publié intégralement ou l'appel échoue.
Les signatures natives générées remplaçant les anciens symboles, avancer
explicitement le garde JNI (C25 inchangé), sans stubs ou fallback ABI2 silencieux.
Sources relues : Oracle JNI arrays, draft ISO span, SWIG Java typemaps et Clang AST
ci-dessus. Alternatives écartées : Java comme contrat, nouveau C ABI commun,
copie des IDs par session, DTO opaque ou maintien de deux adaptations JNI.
Extraire les seuls mécanismes de génération réutilisés vers tools/bindings ;
le build du module ne dépend pas des fixtures platform-test. Outils locaux
épinglés/paramétrés, aucun téléchargement implicite ; le SDK ne les exécute pas.
Les sorties C++/Java courantes sont versionnées avec leurs empreintes, dans
src/generated/changes, et vérifiées par Gradle/CMake. Le stage reste sous build ;
la régénération est une commande de développement explicite, sans outil à installer
pour un simple checkout/consumer. Pas d'archive par essai ; une seule génération
canonique revue, champs/signatures toujours dérivés des headers et sorties périmées
refusées. Le garde passe à JNI3 ; le constructeur privé de l'owner garde (J)V,
le readPeer de session capture toujours exactement le même SearchChangeSet.

Fixer le scope exact dans tools/test/DEVELOPMENT.md avant exécution. Cinq
catégories : génération/dérive ; capture/IDs/révisions/dédoublonnage ; partage/
parent fermé ; ressources/publication/pages bornées ; réparation native par les
sessions consommatrices. Tester Windows puis Linux JDK25/-Xcheck:jni, composant
changé et seules régressions directes. Une seule bibliothèque JNI par parcours,
liaison terminée avant chargement ; aucune qualification globale extrapolée.

Brancher les sorties et leur retrait dans le build du vrai module, pas uniquement
le banc platform-test. Outillage de développement épinglé, entrées explicites et
sorties reproductibles/possédées ; aucune dépendance GitHub ou téléchargement
implicite du build/runtime. Le frontend expérimental Windows SWIG/Clang WSL et
son chemin JDK Linux ne sont pas une portabilité déjà acquise : régler les entrées
et limites nécessaires à l'intégration, distinguer génération et consommation.
Le produit installé n'exécute pas le générateur. Les coûts VM/temporaires et
métadonnées hors PMR doivent rester explicites.

Après cette famille, poursuivre les autres opérations/collections, sous-chaînes,
registres et sources custom, sampler, registration physique des permis et autres
terminaux coordonnés, puis factories et DSL public. JNI2/C25 restent dans l'unique
rgn_java pendant migration ; une rupture publique exige son garde de version.
Ne pas réappliquer le stash ABI26 non qualifié ou le lot manuel retiré. Rust devra
consommer les contrats C++ via son backend sans JNI ni module vide. La parité
publique complète et le retrait des consumers obsolètes restent les critères P46.

#### Cycle et ressources

Formatter C++ épinglé write/check et naming sur les commandes finales, modifiés
non parsés explicites ; Java format/tokens/idempotence/imports. Réutiliser les
arbres/objets/libs/classes : seul le composant changé est reconstruit. Pas de
buildNative, campagne, copie SDK par essai ou archive brute. Sorties bornées
sous build, erreurs disque propagées ; retirer les seules sorties possédées
inutiles après contrôle canonique. Préserver outils, FlameGraph, Studio/fixtures,
licences, worktrees et stashes. Ne pas modifier/stager docs/edgn/steering.txt
ni modifier test/integrations/foxglove.

Après chaque unité validée : archiver contexte/choix/sources/preuves/limites dans
les docs existantes, commit/push segmentés, puis remplacer le bloc actif entier
ici. Pas de journal de tâches closes ou document de stratégie parallèle.
P46, le backlog 17/22 et l'objectif global restent ouverts jusqu'à leurs vrais
critères de fin, sans réduction au sous-ensemble déjà qualifié.
