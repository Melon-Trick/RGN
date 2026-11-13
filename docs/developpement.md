# Développement par objectif et tâches

## Cycle demandé par l’utilisateur

L’objectif Codex suit [objectif.md](../objectif.md), seul contexte d’exécution
courant. Le [cahier des charges](../cahier_des_charges.md) porte les exigences,
et [remaining.md](../remaining.md) reste le backlog global.

Chaque tâche décrit son contexte, son périmètre, ses décisions et leurs raisons,
les alternatives, sources, validations attendues et prochaine action.
Identifier exigences utilisateur, recommandations et décisions approuvées.
Le brainstorm reste applicable dans son ensemble : chaque tranche indique les
exigences qu'elle matérialise et les limites encore ouvertes. Une démo ne réduit
pas le périmètre ; un rappel utilisateur ne devient pas une nouvelle demande
d'autorisation. Vérifier la frontière convenue avant d'ajouter une API ou un
comportement. Si le code s'en écarte, corriger ce portage et ses consommateurs ;
demander un arbitrage seulement pour une intention produit manquante ou un
changement du périmètre convenu.
Les choix techniques ont au moins trois sources solides, sans compter plusieurs
pages d’un même travail comme des preuves indépendantes.

Le 5 novembre, l'utilisateur délègue les choix d'architecture dans le produit
convenu : ne plus demander une validation à chaque étape. Documenter le contexte,
la décision, au moins trois sources indépendantes pertinentes, les alternatives,
les limites et la qualification, puis réaliser. Une nouvelle API ou un choix
d'ownership n'est pas à lui seul une porte d'approbation. Demander un arbitrage
seulement si l'intention produit manque ou si le périmètre convenu doit changer.
Cette délégation ne transforme ni une source en preuve du code ni un test ciblé
en qualification de tout le produit. Elle remplace la revue systématique préalable.

À la fin d’une tâche validée : conserver dans `docs/` son contexte, ses décisions,
résultats, preuves et limites ; commiter l’unité ; puis remplacer entièrement
son bloc dans `objectif.md` par la prochaine tâche. Ce fichier ne devient ni
un journal ni une liste de tâches closes. Regrouper les réalisations par sujet,
sans nouveau Markdown par essai. Git conserve les versions précédentes.

## Stockage des validations

L'utilisateur demande le 11 novembre de supprimer les caches devenus inutiles :
la conservation des preuves ne justifie pas une accumulation sur son PC.
Conserver les conclusions et commandes dans docs/Git, avec les entrées utiles
de profilage et de Studio. Pas d'archives cumulatives de rapports bruts ni de
copies SDK par tentative. Une conservation volumineuse demande un besoin réel,
une destination possédée et une limite de taille/rétention explicite.

Les binaires de tests hors scope peuvent être retirés ; leurs objets de
compilation, bibliothèques et outils locaux restent réutilisables. Avant CTest,
construire les seules cibles nécessaires. Une modification Java seule ne
justifie pas de régénérer tous les exécutables Kernel/Studio. Garder les
références, sources, licences, worktrees et sauvegardes utilisateur.
[Nettoyage local et artefacts conservés](build.md#local-build-retention).

## Tests du noyau sous Windows

Après configuration de l'arbre natif, CTest transmet aux tests du
noyau le répertoire du compilateur MinGW configuré. Windows y trouve
le runtime requis au démarrage. Cette règle couvre aussi un appel
direct à CTest depuis le terminal ou l'IDE, sans réglage du PATH
utilisateur. Un lancement direct de l'exécutable hors de CTest suit
l'environnement de son lanceur.

La propriété par test évite la copie des DLL et la liaison statique
répétée dans chaque binaire de test. CMake a généré la règle pour les
616 entrées du noyau Windows. Cinq contrats ciblés ont passé depuis
un processus parent dont le PATH contenait seulement les répertoires
système, dont le banc de coordination qui échouait au chargement.
[CMake, environnement de test](https://cmake.org/cmake/help/v3.23/prop_test/ENVIRONMENT_MODIFICATION.html) ·
[Microsoft, recherche des DLL](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order) ·
[GCC, options de liaison statique](https://gcc.gnu.org/onlinedocs/gcc/Link-Options.html).

## Formatage C++ commun

À la demande de l'utilisateur, le style LLVM existant du dépôt est appliqué par
**clang-format 22.1.8**, version épinglée dans `.clang-format-version` : quatre
espaces, 100 colonnes, méthodes/contrôles dépliés. L'ordre des includes/using et
le contenu des commentaires/littéraux sont préservés. S90/LLVM, S91/Google et
S18/Core Guidelines NL motivent l'outillage uniforme, sans adopter toutes leurs
conventions ni considérer le formateur comme une preuve sémantique.

```text
python tools/format_cpp.py --write
python tools/format_cpp.py --check
./gradlew formatCpp
./gradlew checkCppFormat
```

Sous Windows : `gradlew.bat`. L'outil utilise le binaire installé, ou le même
script/configuration dans WSL si aucun formateur Windows n'est disponible.
Chemin explicite : `--formatter`, variable `RGN_CLANG_FORMAT` ou propriété Gradle
`rgn.clangFormat`. Version différente refusée ; aucun téléchargement automatique.
Ces tâches de développement ne sont pas une dépendance du build du produit.

Périmètre : include/src/tests C++ RGN, ainsi que les seules sources possédées dans
platform-test/bindings-generation/cpp (également inventoriées pour le nommage).
Les autres intégrations restent exclues. Recast repris, vendor,
références, intégrations, templates et fichiers générés sont exclus. Parmi 132
fichiers sélectionnés, 129 sont reformattés ; leur séquence de caractères non
blancs reste identique à Git. Ce garde-fou et l'idempotence ne prouvent pas à eux
seuls la sémantique C++. Compilation/package/consommateur SDK kernel et modèle
Studio passent sur Windows/Linux ; desktop Windows reconstruit et help vérifié.
Aucune campagne de solveurs ou nouvelle qualification graphique n'est déduite.
L'édition utilisateur de steering est conservée hors commit. Les preuves de
navigation antérieures restent liées à leurs commits, avant changement de lignes.
Preuve bornée : [manifest et quatorze logs de validation](evidence/format-cpp.zip)
(24 806 octets), base `92ce2212a`, empreintes avant/après pour les 129 fichiers.
Les commandes Gradle write/check passent ; write est ensuite idempotent.

## Nommage C++

Le style RGN existant est désormais explicite, à la demande de l'utilisateur :

| Déclaration | Convention | Exemple |
|---|---|---|
| Types, alias, paramètres de template de type | PascalCase | `MovementObservation`, `Algorithm` |
| Fonctions, méthodes, variables, paramètres | lowerCamelCase | `maximumClimb`, `createSearchRegistry` |
| Constantes, valeurs d'enum, paramètres de template de valeur | lowerCamelCase | `workLimit`, `family`, `operation` |
| État d'instance privé/protégé, même const | lowerCamelCase + `_` | `limits_`, `ranking_` |
| Champs de structures de données publiques | lowerCamelCase | `sampledAt`, `maximumActors` |
| Namespaces, fichiers | minuscules snake_case | `movement_detail`, `best_first.cpp` |
| Macros propres au produit | UPPER_SNAKE_CASE, préfixe RGN | `RGN_KERNEL_VERSION` |

Exceptions précises : catalogues publics existants `searchAlgorithms`,
`incrementalSearchAlgorithms`, `steeringAlgorithms`, `smoothingAlgorithms` ;
noms standard requis (`value_type`, `do_allocate`, `do_deallocate`, `do_is_equal`,
etc.), contrats et types importés. Un état d'implémentation exposé au builder
local peut conserver son suffixe `_` ; cela n'autorise pas à exposer l'état
encapsulé dans une nouvelle API publique. Pas de préfixe I pour les interfaces
RGN ni de préfixes encodant le type. Acronymes intégrés comme des mots : `Aabb`,
`BodyId`, `maximumCpuTime` ; aucune abréviation obscure à grande portée.

La longueur reflète la portée : `i` dans une boucle, `a/b` dans un comparateur,
`x/y/z`, `g/rhs` dans les récurrences commentées et `N` pour une dimension de
template restent adaptés. Une requête conservée sur une longue méthode mérite
un nom métier explicite. Les identifiants réservés (`__`, `_Upper`, `_global`)
sont interdits pour nos déclarations, sans réécrire les macros des plateformes.
Les booléens expriment un fait/une capacité ; les fonctions expriment l'opération.
Les unités et domaines ambigus doivent être précisés, sans suffixe systématique
redondant lorsque le type et le contrat les portent déjà.

**Décision D52 et alternatives.** Les [Core Guidelines NL](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-naming)
motivent cohérence et longueur proportionnelle à la portée ; le
[guide Google](https://google.github.io/styleguide/cppguide.html#Naming) motive
intention et distinction des membres ; [ISO lex.name](https://eel.is/c++draft/lex.name)
définit les identifiants réservés. Ces trois sources indépendantes ne prescrivent
pas le même style : la casse RGN est une convention locale, pas une norme C++.
Une conversion générale vers snake_case ou l'introduction de préfixes casserait
les usages sans gain fonctionnel. Préserver le style majoritaire et corriger
ses écarts est préférable. Les sources reprises gardent leurs conventions.

**Contrôle reproductible.** `.clang-tidy` active uniquement
[identifier-naming](https://clang.llvm.org/extra/clang-tidy/checks/readability/identifier-naming.html)
et reserved-identifier, avertissements traités comme erreurs. Le script requiert
un clang-tidy **22 installé** (version complète inscrite dans le rapport), vérifie
les options et utilise les bases CMake existantes avec
`-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`. Aucun téléchargement, correctif automatique,
build ou fichier de résultat implicite. Exemple depuis Linux/WSL :

```text
python3 tools/check_cpp_naming.py --jobs 2 \
  --database build/gradle/products/rgn-kernel/native/Linux \
  --database build/gradle/products/rgn-studio/native/Linux
```

La sortie JSON (< 4 Mio) décrit les commandes, diagnostics, empreintes, fichiers
inclus réellement parsés et fichiers manquants ; la progression va sur stderr.
`--require-complete` refuse une couverture incomplète au lieu de la masquer.
Windows : fournir `--tidy` et, si nécessaire, des `--extra-arg=...` explicites
pour la cible GNU/les en-têtes intrinsèques du compilateur. Le script ne devine
pas un SDK compatible. Une analyse qui échoue ne contribue pas à la couverture.
Les branches conditionnelles non actives et templates non instanciés restent
une limite de l'analyse. Ce contrôle ne juge ni toute la sémantique des noms ni
la qualité de l'architecture ; la revue des contrats et des portées reste requise.
La règle de suffixe des membres const privés/protégés reste aussi une vérification
de revue : clang-tidy 22 traite leur casse comme celle des constantes sans
distinguer leur accès. Imposer un suffixe à tous les champs const casserait la
convention des données publiques. Le cas de contrôle conserve cette limite
visible ; les membres concernés du code audité sont vérifiés explicitement.

**Audit D52 réalisé.** Inventaire commun au formateur : **161 fichiers propres
à RGN**, dont 28 headers publics. Linux analyse 87 unités/152 fichiers ; desktop
Windows 18 unités/55 fichiers. Leur union couvre 161/161, sans diagnostic restant.
Ce sont deux configurations réellement parsées, pas toutes les branches possibles.
La revue ciblée des noms complète ce contrôle : neuf membres privés du résolveur
de profils alignés, douze paramètres de définition Ground rendus identiques à la
déclaration publique, trois contrats internes Studio renommés par rôle, paramètre
de template valeur `Operation` devenu `operation`. Références documentaires et
consommateurs changés ensemble, sans anciens alias conservés.

Les neuf fichiers C++ modifiés conservent les mêmes tokens après normalisation
des seuls renommages relus (garde conservatrice, pas preuve sémantique).
Compilation kernel et **14 tests ciblés par OS** : quatre configuration navigation,
cinq profils, quatre Ground et package. Modèle Studio : cinq catégories journey
par OS ; desktop Windows reconstruit, help passe. Formatage 161/161 conforme.
Les contrôles de l'outil couvrent cas valide/standard, mauvaise casse,
identifiant réservé, membre privé et erreur de parsing ; le cas const privé
conserve explicitement la limite de revue ci-dessus.
[Manifest, rapports, commandes et logs](evidence/cpp-naming.zip) : 48 675 octets,
base `3c008081b`, SHA256
`e84cb8823c7f7e660737340a61f512b666395596905dd61352bd7fda201bbdd6`.
Pas de campagne générale, nouvelle mesure de performance ou qualification
graphique déduite de ces renommages. Édition utilisateur, upstreams, intégrations,
clés persistées et licences préservés. Le diagnostic CPU T17a reprend ensuite.

## T01 réalisée — mise en place du pilotage

**Contexte.** Le moteur ancien est retiré. L’utilisateur demande un objectif
Codex lié à un Markdown, une tâche courante expliquée et une documentation
des réalisations hors de ce contexte actif.

**Résultat.** Objectif Codex créé et actif, pointant vers `objectif.md`.
Les règles de transition ci-dessus sont reprises dans `AGENTS.md`. Les liens
d’entrée et le contrôle documentaire prennent en compte ces deux fichiers.
Les décisions de cette tâche appliquent directement le protocole demandé ;
elles ne choisissent ni l’organisation C++, ni un binding, ni un algorithme.

**Validation.** Rejeu ciblé par
`python tools/test/development.py --scope refoundation` : cinq catégories de
contrôle structurel, sans compilation du moteur ou campagne de navigation.
La création réelle de l’objectif est vérifiée par l’outil d’objectif Codex.

**Limites.** Ce pilotage ne qualifie pas à lui seul l’architecture ou les bindings.
L’accord T02 est documenté dans [l’architecture](architecture.md), et la
réalisation T03 du build dans [son propriétaire](build.md).
La première reprise T04 du shell graphique et ses limites sont documentées
dans [Studio](studio.md). Les contrats T05 sont désormais
[approuvés](navigation.md) ; le parcours navigable reste à réaliser et qualifier.
La géométrie commune T06 est [qualifiée comme valeurs](kernel.md), sans navigation.
T07 ajoute [A* et les ressources partagées](kernel.md#recherche-et-ressources-communes-t07),
qualifiés sur graphes et consommateurs installés. T08 ajoute
[Ground public et son adaptateur](kernel.md#ground-public-t08), vérifiés sur
trois corpus et leurs éditions. La [fermeture des grands contours](kernel.md#fermeture-des-contours-et-fin-de-t08)
et les refus sont qualifiés : T08 est terminé. T09 qualifie ensuite le
[premier parcours natif observé](kernel.md#observed-execution), avec ses modèles,
génération Ground, recherche commune et application physique par un hôte de test.
T10 qualifie la [tranche Ground de Studio](studio.md#scene-edits) : scène 3D,
corps appliqué et observé, commandes/interruption, éditions admises après arrêt,
révisions/refus et parcours modifié. Ses preuves CPU/mémoire/FlameGraph et fenêtres
D3D11 sont conservées dans le propriétaire Studio ; les limites coplanaires et
l'absence de clic manuel automatisé sont explicites. Le contexte et les décisions
de cette tâche restent dans la documentation Studio, pas dans le contexte actif.
T11 qualifie le [provider Volume et son graphe relié à A*](kernel.md#volume-search),
avec ancrages exacts, données manquantes et ressources bornées. T12 passe aux
mouvements de vol réellement validés et observés avant leur raccord Studio.
Le [parcours natif Volume et son arrêt/maintien](studio.md#free-control-native)
sont ensuite qualifiés dans leur hôte physique de développement. T12 termine le
[raccord au Studio commun](studio.md#volume-studio), avec scène Volume éditable,
provider substituable et preuves ciblées ; Minecraft reste ouvert. Aucune qualification multi-agent
n'est déduite de Ground ou d'un graphe de points.
T13 termine ensuite [catalogue et profils natifs](kernel.md#movement-profile-resolution),
puis leur [consommation Studio](studio.md#movement-profiles) et le retrait de
MovementRegistry. Contrats, décisions, preuves et limites restent dans ces deux
propriétaires ; objectif.md passe à la stratégie statique suivante, sans journal.
T14 ajoute ensuite [Dijkstra dans le même noyau statique qu'A*](kernel.md#dijkstra),
avec cinq catégories par stratégie, parcours natifs et packages qualifiés.
La tâche suivante prépare le contrat de réparation et sa composition future
multi-agent ; elle ne réintroduit pas des sessions ou un CBS par anticipation.
Le dépôt distant est privé, constaté avec `gh repo view Melon-Trick/RGN
--json isPrivate,visibility,url`. Ce constat de visibilité ne modifie aucune
licence existante et ne publie pas un nouveau kernel.
