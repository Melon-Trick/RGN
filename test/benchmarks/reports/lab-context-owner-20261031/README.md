# Propriétaire physique privé, cycle de vie commun

31 octobre 2026 — ARCH-001/KIN-001, référence `ba17d7ad`.
L'ancien `PhysicsWorld::Implementation` devient `physics_detail::JoltPhysicsContext`,
avec son état, ses sources initialisées, corps, listener, jobs et allocateur.
La façade garde ses méthodes publiques et un seul `unique_ptr` ; aucune allocation
de wrapper, hiérarchie virtuelle supplémentaire ou sélection publique de backend.

## Composition et responsabilités

`test/lab/src/physics/context.h` définit le concept privé `PhysicsContext` et
les orchestrations d'initialisation et de pas. Les consommateurs utilisent ce
contrat synchrone ; la composition World fournit la factory Jolt. Le concept ne
requiert que les opérations utilisées : préparer une source candidate, observer
l'actuation, préparer une commande, l'appliquer et porter état/diagnostic.
Le sommeil et la requête de terrain gardent leurs contrats du backend existant.

`physics/jolt_context.h/.cpp` possède les données et les opérations Jolt, sous le
même ordre de construction/destruction. Le lease de runtime reste déclaré en
premier et libéré en dernier. Le contexte ne peut être copié ou déplacé : les
listeners et identités de corps désignent cette instance précise. Les moves de
World transfèrent seulement son pointeur, comme avant. Les sources de scénario
restent copiées, le terrain immuable épinglé, les réglages/limites inchangés.

La factory retourne un nouveau contexte possédé non nul ou lève ; elle ne peut
aliaser le contexte courant. Les entrées invalides ne construisent aucun candidat.
Une préparation refusée transmet son diagnostic et détruit seulement le candidat ;
une exception conserve l'ancien propriétaire. Le swap précède la destruction de
l'ancien contexte. Cette publication interne ne consomme aucun temps physique.

Le pas conserve validation → observation → préparation → application unique.
Un refus conserve l'observation et consomme zéro intervalle. Un backend terminé
en erreur conserve ses faits et le temps consommé ; une exception ne déclenche
ni retry ni rollback physique. Commandes et borrows ne quittent pas l'opération
sérialisée. Pas de mutation/réentrée concurrente ou de callback utilisateur caché.

SOLID : le backend possède les ressources et la physique ; le noyau statique
possède les portes communes et l'ordre de publication ; World choisit le backend.
Les deux adaptateurs de fixture local et délégué vérifient ce même contrat de
cycle de vie. Ils sont scriptés, sans prétendre simuler une réponse physique ;
les véritables parcours Jolt sont rejoués séparément. Aucun nouvel Engine ou bus.

Intent garde les arguments publics. Candidate reste privé jusqu'au swap ou au
pas préparé. Les contrôles numériques ne sont pas un Certificate de contact.
Admission atomique interne et ExecutionAuthority du contexte vivant restent
distinctes de l'acquittement de physique externe. Le reçu existant porte les faits.

Les orchestrations ont O(1) travail/stockage local, hors validation, factory,
préparation/observation/application du backend, diagnostics et destruction.
Ces opérations gardent leurs allocations, verrous et coûts propres ; aucun
gain CPU/mémoire global ni nouveau budget de second contexte n'est revendiqué.

## Qualification ciblée

![Cinq catégories de cycle de vie](outcomes.png)

Par OS, les deux adaptateurs exécutent 18 refus de source, 24 chemins de
remplacement/succès/échec, 36 refus de requête, 18 chemins de préparation sans
application et 18 applications uniques/sorties en erreur. Trois échelles ; les
constructeurs/destructeurs, observations, préparations, applications et arguments
temporels sont contrôlés. Les exceptions de factory/préparation/application sont
distinctes ; aucune application n'est remboursée ou rejouée.

Les quatre seuls scopes existants `lab-agent-body`, `lab-update-observation`,
`lab-physics-admission`, `lab-ground-physics` passent sur Windows/Linux. Aucun
scope Python, Java, Studio, Recast, benchmark ou général ajouté. La référence est
la cohorte conservée du commit précédent : ses huit identités de source sont
vérifiées contre ce HEAD et l'archive authentifiée. Elle est comparée en lecture
streamée, sans nouvelle extraction/copie des mêmes traces ni rebuild inchangé.

Par OS, les sorties historiques gardent 854/143/2/25 lignes, hors nouvelle ligne
de conformité et les deux métriques CPU de résumés. Les douze CSV physiques sont
identiques octet pour octet ; 92 JSON et 57 NDJSON ont les mêmes valeurs, après
exclusion des seuls `metrics.initial_query_milliseconds` et
`metrics.wall_clock_milliseconds`. L'ensemble des fichiers est aussi conservé.
La précédente ligne de préparation physique et ses assertions restent actives.

La comparaison de code conserve 24 blocs : helpers, filtres, champs/ordre de
libération, initialisation, calculs, callbacks, observations, application et
contrats publics. Seuls blancs/commentaires, noms privés/receiver, découpage du
garde de pointeur nul et accolades d'un return seul sont normalisés ; aucune
arithmétique, constante, comparaison ou étape physique n'est normalisée.
Les trois unités candidates et l'ancien World passent strict/cognitif, sans
suppression. Cinq fichiers sont formatés intégralement et les portions modifiées
du header public seulement. Le client agent/body continue à compiler sans
répertoire Jolt/interne SDK : le contrat de cycle de vie est indépendant de Jolt.

Les premiers builds échouent sur la comparaison float/double de la nouvelle
fixture. Clang signale aussi l'élargissement de son intervalle et les includes
après extraction. Conversions explicites/includes sont réparés avant le rejeu
des mêmes contrats. Aucun seuil ou garde relâché ; diagnostics initiaux conservés.
Une analyse planifiée en scratch signale le linkage de son harness, sans constat
de production ; les revues finales portent les véritables unités.
Les occurrences de duplication historiques de l'ancien World restent des décisions
datées, sans réécriture d'approbations. Leur réconciliation par fragments reste
ouverte sous ARCH-001 ; aucune qualification globale de duplication déduite.

Le premier build Linux prend 517,91 s avec régénération CMake sur le montage
Windows ; le build suivant réutilise ses objets et prend 93,28 s. Ce relevé
n'est pas une mesure contrôlée de performance. Mêmes outils/cache/générateur ;
aucun arbre/SDK supplémentaire, aucune relance d'un processus encore vivant.

## Limites et suite

L'extraction permet de composer un worker avec le même backend privé, sans
overlay de diagnostic ni inclusion de `.cpp`. Elle ne crée pas ce worker ou son
snapshot. La [documentation Jolt 5.5](https://jrouwe.github.io/JoltPhysicsDocs/5.5.0/index.html#rolling-back-a-simulation)
limite `SaveState` aux propriétés modifiées par l'update : topologie, identités,
réglages externes et ordre des commandes restent à rendre compatibles. Les
systèmes possèdent leurs propres corps ; seules les formes peuvent être partagées.

Suite : capture possédée du solveur et des faits externes pertinents, validité
source/observation, horloge explicite et workspaces/travail bornés, puis raccord
au driver sous leurs contrats. Aucun World vivant restauré, modèle stateless
modifié, parking promis, nouveau mode ou nouvelle configuration publique.
Les limites de ressources héritées restent une dette ; elles ne budgètent pas
implicitement la création de plusieurs workers. La recherche58 reste distincte.

**128/222**, 94 ouverts et 11 tickets actifs ; aucune case composite close.
Sources pertinentes, commandes, comparaisons et diagnostics sont archivés avec
déduplication vérifiée avant retrait des seuls scratchs possédés. La référence
du lot précédent, les builds configurés et autres références actives restent intacts.
Au bilan final, le scratch Linux est déjà absent ; les cohortes et revues avaient
été copiées dans le workspace. Leurs copies sont archivées ; aucun archivage
intégral du `/tmp` disparu ou volume Linux récupéré n'est revendiqué.
