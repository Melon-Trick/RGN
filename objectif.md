# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 demandent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U04/U07 gardent
configurations publiques commune/par profil et ressources bornées. U20 garde
les descriptions de mouvements et requêtes physiques chez l'hôte. Java compose
et transporte ces contrats, sans algorithme ni autorité de navigation copiés.

Les contrats/propriétaires présents appartiennent aux docs :
[profil C++](docs/kernel.md#native-profile-following-chain),
[requête native](docs/kernel.md#native-agent-request),
[contexte capturé](docs/kernel.md#native-navigation-context),
[chaîne Java de contexte/requête](docs/build.md#java-native-context-chain),
[suivi/reprise de profil C/Java et ABI 6](docs/build.md#profile-following-recovery-bindings),
[décisions de ce raccord](docs/architecture.md#profile-following-recovery-bindings),
[reprise native](docs/kernel.md#native-recovery-policy),
[suffixe engagé](docs/kernel.md#engaged-phase-retarget) et
[redémarrage explicite C++](docs/kernel.md#explicit-navigation-restart).
Les nouveaux blocs couvrent le niveau profil et les requêtes autorisées ;
l'entrée commune historique n'expose pas encore la politique de reprise complète.
Ce raccord commun reste à traiter dans T172 avec les autres écarts, sans
attribuer artificiellement une origine commune à un choix de profil.
Le grand chaînage complet, sa parité et le produit entier restent l'objectif.
remaining.md reste 17/22 ; une tranche ne ferme pas les cinq obligations larges.

### Action courante — P36e2 — preuve d'arrêt possédée et afterStop C/Java

#### Problème à résoudre

C++ possède NavigationStop et AgentPlanRequest.afterStop : une preuve scellée
vient de MovementExecution.stopped() ou NavigationSession.stopped(), puis une
nouvelle requête peut choisir ses entrées canoniques, son connector et ses grants.
La chaîne C/Java de contexte/requête n'expose pas encore ce contrat. Son diagnostic
recovery.stopObserved n'est pas cette preuve et ne doit pas pouvoir la fabriquer.
Les anciennes entrées régionales ou reanchorFromStop ne couvrent pas l'ouverture
autonome d'une nouvelle requête native possédée.

Relier le contrat existant jusqu'aux bindings, sans renouvellement implicite de
budget/admission et sans conserver une ancienne exécution vivante par commodité.
Le contexte mixte/orienté et les autres écarts du DSL gardent leur périmètre ;
une nouvelle méthode ne les clôt pas à elle seule.

#### Audit initial constaté

NavigationStop est une valeur scellée (constructeur privé), contenant seulement
MovementObservation et SourceRevision d'exécution. Sa capture lit stopped() ;
celui-ci exige phase interrupted, interruption émise, aucune commande pending
et autorité notOwned. Session.stopped() délègue à la même capture si elle n'est
pas occupée. stop_origin.cpp vérifie corps, observation fraîche et connector,
puis afterStop possède des champs fixes et au plus un modèle partagé, sans
ancienne exécution retenue. Ces faits ne définissent pas encore leur transport.
La recherche des entrées C de contexte/requête et de l'interface Java ne trouve
aucun afterStop/NavigationStop : c'est le raccord à réaliser, pas un nouveau
contrat natif à réinventer. Il reste à auditer les gardes/owners transport et à
sourcer puis inscrire le choix C/Java avant code.

#### Prochaine action concrète

1. Auditer NavigationStop, NavigationStopConnector, AgentPlanRequest.afterStop,
   stop_origin.cpp et les émetteurs stopped() statique/session ; puis RgnPlan,
   execution/session transport et NativeAgentPlanRequest. Identifier les preuves
   et champs effectivement possédés, les gardes de thread/réentrance, les sources
   planning/courante, quotas, callbacks et échecs avant toute nouvelle API.
2. Rechercher au moins trois sources primaires indépendantes pertinentes, puis
   écrire ici la décision avant code : représentation C de la preuve immuable,
   acquisition/fermeture et partage, transfert des champs/connector hôte et limites.
   Comparer valeur/owner opaque et conservation d'anciens handles, compatibilité
   additive ABI 6 et coût de surface. Aucun nouveau contrôleur ni résolveur Java.
3. Exposer uniquement une preuve créée par le kernel après reçu appliqué : corps,
   état, observation, source et ancienne identité gardent leurs contrôles natifs.
   Inconnu, corps libre, fermeture et simple booléen stopObserved ne suffisent pas.
   Détruire le plan/session après capture ne doit pas invalider une vraie preuve
   possédée ; une capture absente ou un mauvais owner doit rester un refus explicite.
4. Transmettre afterStop au même AgentPlanRequest natif. La requête possède ses
   entrées de setup et garde les modèles/callbacks/scopes requis ; pas de nouveau
   comportement walk/jump/dash du kernel. Un connector traverse le préparateur
   physique commun, sous capacités et ressources explicites, jamais une téléportation.
5. Garder nouvelle demande/recherche et admission explicites : from/goal/monde/
   planning, révisions et grants fournis. Une ancienne autorité n'est pas réutilisée,
   un remesh sans mapping n'utilise pas ses anciens IDs, et un source périmé ne
   provoque ni retry ni recharge. Le problème physique d'origine reste observable.
6. Définir avant tests trois à cinq catégories dans tools/test/DEVELOPMENT.md :
   preuve et refus ; ownership après fermeture/GC ; vrais parcours Ground/Volume
   statiques/réparables depuis arrêt avec/sans connector ; quotas exacts/insuffisants ;
   révisions/capacités/callbacks. Vérifier les cas qui refusent aussi bien que le
   chemin réussi. Un actionneur sans support ne doit pas prétendre l'avoir appliqué.
7. Qualifier seulement les composants modifiés et leurs régressions directes
   C++/C/JVM sur Windows/Linux, probes ABI si touchées. Réutiliser arbres, JDK,
   jextract et produits existants, pas de copie SDK ni campagne Studio/Paper globale.
   Formatter C++ --write puis --check avant compilation, Java lisible, nommage
   audité avec bases existantes et unités non parsées annoncées. Pas de gain CPU/RSS
   sans mesure comparable ; commenter les coûts des optimisations à l'implémentation.

#### Décision documentée avant code — P36e2

Preuve C opaque, immuable et confinée au thread, contenant NavigationStop par
valeur et aucune racine vers ancien plan/session/monde/callback. La capture part
du véritable owner d'exécution C++ (session ou exécution statique), renvoie ABSENT
avant un arrêt prouvé et publie une info par valeur (observation, ancienne identité,
bytes du owner). MaximumBytes borne sizeof(owner) avant allocation ; contrôles
allocateur/VM restent exclus. Java possède le handle et une info copiée, ferme
explicitement ; l'ancienne façade d'exécution ne doit pas être retenue par la preuve.
Un booléen ou une implémentation Java étrangère ne crée pas une preuve native.

Le setter afterStop emprunte cette preuve puis copie sa valeur dans le véritable
AgentPlanRequest. L'absence explicite transmet nullopt : le kernel conserve son
problème et refuse l'ouverture, jamais un redémarrage ordinaire silencieux.
La preuve peut être fermée dès ce setter. Données mal formées/owner invalide,
réentrance, mauvais thread ou ressources insuffisantes refusent avant publication.
La validité physique/canonique et les révisions restent vérifiées à l'ouverture
et à l'admission, comme en C++. Aucune exécution ni grant nouveau dans le setter.

Connector : référence explicite à un modèle déjà résolu dans un profil hôte,
choisi par clé et durée. Partager le modèle sélectionné dans NavigationStopConnector,
puis ne retenir ni handle de profil ni catalogue/ancien plan. Cela réutilise les
modèles et leur préparateur commun, sans factory spécifique cubic/dash/jump ni
copie d'algorithme Java. Le contrat accepte les modèles que le profil peut
réellement contenir ; l'ajout futur d'autres modèles au catalogue ne requiert
pas une nouvelle famille d'endpoints afterStop. Les modèles opaques non encore
exposables dans les profils C/Java demeurent un écart global, pas une capacité
inventée par ce setter. Les IDs d'état hôte gardent leur durée de vie externe.

Lookup sérialisé sous maximumWork/maximumKeyBytes explicites, avec rapport de
setup travail/status et wire côté Java. Pour M modèles et K octets de clé :
O(M + M*K) pire cas chargé, O(1) temporaire et un partage modèle retenu ; chaque
comparaison de longueur coûte un crédit et les comparaisons de contenu chargent
K crédits avant lecture. Une unité finale charge la publication de la copie.
Pas d'index permanent supplémentaire pour ce setup froid. Unknown key =>
UNSUPPORTED, aucun scan au-delà du grant, aucun retry/renouvellement automatique.
MaximumWireBytes de la requête borne records et clé encodée ; le profil/proof
sont empruntés via leurs gardes existantes et ne restent pas racines JVM après appel.

Alternatives : DTO de preuve réinscriptible rejeté (permet de fabriquer les faits),
ancien plan retenu rejeté (rétention/autorité inutiles), modèle cubic dédié rejeté
(rétrécit le contrat et double ses factories), owner public de modèle supplémentaire
non retenu ici (le profil possède déjà cette ressource), index par agent rejeté
(coût retenu pour un lookup de setup). Trois fonctions C additives : capture,
destruction, afterStop ; nouveaux records seulement, layouts ABI 6 existants
inchangés. FFM et probes sont régénérés/vérifiés sur chaque OS.

Sources primaires indépendantes consultées le 10 novembre 2026 :
- [ROS 2 Actions](https://design.ros2.org/articles/actions.html) distingue demande,
  exécution/canceling et états terminaux. Appuie la séparation requête/résultat ;
  n'est pas une preuve de freinage physique. Notre preuve dépend exclusivement
  des reçus et invariants du kernel, pas d'un état ROS ou d'un booléen Java.
- [C++ Core Guidelines R.34](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-sharedptrparam-owner)
  rend le partage de propriété explicite. Appuie la copie de faits et le partage
  du modèle déjà résolu, pas le maintien d'une exécution ou d'un catalogue entier.
  Ne garantit ni source fraîche ni respect des contraintes de mouvement.
- [JDK 25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
  définit durée de vie et confinement des segments. Appuie arènes temporaires,
  copie de métadonnées et fermeture explicite des handles ; une portée JVM ne
  certifie pas un reçu ni la propriété physique d'un corps.

Cinq catégories définies avant tests dans tools/test/DEVELOPMENT.md. Les refus
et limites sont aussi des preuves ; aucune déclaration de DSL/produit complet
ne découle d'une façade ajoutée.

#### Frontières à conserver

- C++ définit le DSL, possède la logique et compose les services. Java n'ajoute
  ni politique de reprise ni décision physique ou algorithme de recherche.
- Une seule autorité : planning/annulation/fermeture ne sont pas un arrêt appliqué.
  Un reçu inconnu conserve commande et autorité ; aucun effet n'est resoumis.
- Profils/contextes partagés immuables ne signifient pas état d'agent partagé.
  Capture, wire, géométrie, calcul, publication et exécution gardent leurs quotas.
- Les capacités orientées/poses/coordination/passivité et l'évitement protégé gardent
  leurs refus. Le contexte C/Java n'a pas encore les callbacks orientés ; les axes
  orientés n'autorisent pas les ponts de reprise. ExecutionDriver refuse RETARGET.
- Les callbacks ont scopes et racines fortes ; une fermeture refusée conserve ces
  ressources. Aucun historique de stubs ou ancienne exécution retenue sans besoin.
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
