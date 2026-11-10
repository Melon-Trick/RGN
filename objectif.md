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
configurations communes/par profil et ressources bornées ; U20 garde les mouvements
et requêtes physiques chez l'hôte. Le produit complet et le backlog 17/22 restent
la cible : cinq obligations globales ouvertes, aucune réduction aux témoins.

Les propriétaires à consommer sont le [DSL natif de profils](docs/kernel.md#native-profile-following-chain),
les [requêtes possédées](docs/kernel.md#native-agent-request), le
[contexte capturé](docs/kernel.md#native-navigation-context) et la
[composition native des sources](docs/kernel.md#native-source-composition).
Les [ouvertures mixtes à profil](docs/kernel.md#profile-composition-transport) et
les [entrées historiques sans profil](docs/kernel.md#raw-composition-transport)
consomment le même service. Décisions et preuves sont dans docs/architecture.md
et docs/build.md. Le DTO historique à deux transferts n'est pas toute la
composition native, ni la parité complète Java ou l'achèvement de T172.

### Action courante — P36f3 — composition capturée et ports arbitraires C/Java

#### Écart à corriger

Le natif compose domaines optionnels Ground/Volume, rôles de mouvements,
ports/transferts arbitraires, frames, corps et profils résolus sous quotas. Son
NavigationContext possède les tables une fois, partage les providers/géométries
et prépare une source privée par requête, statique ou réparable. Il acquiert un
GroundStateSampler compatible avec le corps via GroundSamplerProvider et expose
les IDs immuables de ports dans NavigationSession::sourcePorts.

Le transport de contexte C/Java expose les setups Ground ou Volume et les requêtes
possédées, mais pas encore cette composition générale. Le mixed historique est
une ouverture dédiée à deux transferts. Il faut exposer le service natif complet
dans les mêmes propriétaires C puis Java, sans nouvelle orchestration de graphes,
faux builder, source()/catalogue contourné ou algorithme recopié en Java.

#### Périmètre et invariants

- Setup possédé et partagé : domaines Ground/Volume optionnels, rôles par clés,
  variantes, ports avec état complet, liens dirigés avec clé/durée, frame du
  Volume et domaines initial/terminal explicites. Tables et clés copiées une
  seule fois sous le quota de capture ; géométrie et registries partagées.
- Quotas natifs publics, transmis explicitement : comptes, octets de clés,
  retenu/scratch de composition, génération des enfants et capture. Ne pas
  reprendre les tailles fixes 4/2 ou le mapping de caps du DTO historique comme
  nouveaux défauts. Zéro reste un vrai plafond, overflow/refus explicites.
- Résolution de mouvement et préparation restent natives, contre la configuration
  complète effective de chaque requête. Sélection explicite par profil, surcharges
  autorisées et modèles immuables ; générations distinctes conservées sans union
  des couples horizon/durée. Pas d'activation automatique de catalogue.
- Contrat de sampler réellement adapté au corps : ne pas partager une politique
  préliée à un autre corps. Auditer les callbacks/acquisitions et leur propriété
  avant de choisir une représentation C. Sampler immuable, planning snapshot et
  monde courant restent distincts. Un callback ne construit pas un graphe.
- Callbacks et données étrangères restent valides tant que les dérivés les
  utilisent ; la fermeture effective du contexte est refusée pendant ce temps. Propriété,
  confinement/réentrance, exceptions, erreurs d'acquisition et retraite explicites,
  sans cycle ni arena de pile retenue. Réutiliser les mécanismes des bindings.
- from/goal et ports gardent le repère canonique du domaine explicitement choisi :
  Ground commun, Volume local, séquence physique commune après transport unique.
  Bornes de rotation inchangées. Pas de snap ou observation mondiale interprétée
  comme locale ; afterStop Volume conserve son from explicite requis.
- Les IDs publiés viennent de la session native, qualifiés par la source et dans
  l'ordre des ports. Réparation et delta restent la responsabilité du publisher ;
  aucun ID dense deviné, remesh sans mapping ou couverture géométrique prétendue.
- Les requêtes statiques/réparables, profils et corps différents réutilisent les
  propriétaires existants. Une autorité engagée n'est jamais remplacée par la
  réparation ; UNKNOWN ne resoumet rien, fermeture n'est pas arrêt appliqué.

#### Audit et sources avant implémentation

Lire navigation_context.cpp, ses owners ContextData/AgentData/Plan, les callbacks
Ground/Volume, les convertisseurs, les façades/contextes Java et leurs leases.
Comparer au capture/prepareSource/AgentPlanRequest natifs et à leurs limites.
Inspecter builds, jextract, probes de layout/symboles/ABI, scripts et tous les
consommateurs concernés. Les nouvelles structures/fonctions et leur politique de
version doivent être cohérentes avec ces probes ; aucune décision d'ABI acquise ici.

Les [contrats natifs sourcés](docs/architecture.md#native-source-composition) et
les [règles de transport](docs/architecture.md#profile-composition-transport)
sont le départ : setup/query, corps/physique, ports, C/RAII/erreurs. Relire au
moins trois sources primaires indépendantes pertinentes pour le choix précis
de représentation, callbacks, mémoire et durée de vie FFM. Consigner ici décision,
rationale, alternatives, limites et exigences utilisateur séparées, AVANT code.
L'architecture est déléguée ; ne demander que l'intention produit réellement
manquante ou un changement de périmètre, pas une nouvelle approbation par étape.

Alternatives à comparer : adaptation des propriétaires actuels avec DTO typés,
handles possédés des inputs nécessaires, ou callback d'acquisition ciblé conforme
au provider natif. Exclure factories de graphes opaques, modèle généré par cas,
state machine d'exécution concurrente et duplication de préparation dans Java.
Les modèles hôtes non exposés demeurent une obligation de T172 ; ne pas annoncer
leur disponibilité avec cette surface de composition seule.

#### Décision de transport après audit — avant code

Réutiliser les propriétaires ContextData/AgentData/Plan et capture existants.
Ajouter une entrée C de composition à NavigationContext, puis la façade typée
Java correspondante ; aucun graphe, solveur ou exécuteur nouveau. Les convertisseurs
C temporaires ne sont pas des données retenues en parallèle du capture natif.

Descripteurs C : domaines Ground/Volume optionnels (géométrie, source, rôles,
variantes/frame), table de ports avec domaine/état, table de transferts avec
indices/clé/durée, domaines initial/terminal et NavigationSourceCompositionLimits
transmis champ pour champ. Réutiliser RgnGroundGeometryInput, RgnGroundProfileSource,
RgnVolumeRegionInput, RgnVolumeVariant, RgnMixedFrame et RgnSteeringKey. Pas de tailles
4/2 ni de somme de caps héritée du DTO historique dans cette nouvelle surface.
Les caps de capture/setup/wire restent ceux de NavigationContextLimits ; addition,
produits, pointeurs et reserved sont validés avant les requêtes de géométrie.
Chaque domaine conserve sa révision géométrique déclarée. Les domaines des endpoints
restent liés au setup comme dans le contrat natif actuel, pas devinés par Java.

Le GroundStateSampler natif peut émettre plusieurs états, tandis que le callback
C historique en renvoie un sans corps. Le nouveau provider C contient deux callbacks
et son user : acquirePolicy(body,available,work) renvoie une révision immuable
non nulle ; sample(body,policy,polygon,worldPoint,buffer,capacity,count,available,work)
remplit un lot d'états. Le proxy natif lie corps + révision pour cette ouverture,
sans cache global ou tableau par agent. Unsupported/missing/stale sont explicites.
Aucun callback n'est une factory de graphe ni un moteur physique du binding.

Le provider garde deux plafonds publics : maximumStatesPerSample et
maximumConversionBytes. Le buffer temporaire est PMR, dans le WorkContext donné,
sous le second plafond et les caps du générateur. Initialisation/validation et
émission sont chargées ; dépassement de count ou flags/révision invalides sont des
erreurs de callback, jamais une troncature READY. READY avec zéro état est permis.
Zéro quota n'est pas un défaut automatique. Les buffers ne sont jamais retenus par
le sampler ; les petits contrôles standards par contexte/ouverture sont distincts
des payloads géométrie/source, comme dans les contrats natifs existants.

Le token de politique n'est pas une adresse ou une ressource étrangère acquise.
L'hôte conserve sa politique immuable et répond pour le couple (body,policy) ; aucun
release callback ou handle de sampler parallèle n'est nécessaire. Les fonctions et
user data vivent jusqu'à destruction effective du contexte et des dérivés. Le
sampler, le planning snapshot et le monde actuel restent trois propriétaires.
Les modèles sont encore revalidés après acquisition et avant publication native.

L'audit précise la fermeture : les API C/Java actuelles refusent de fermer contexte
ou requête quand un dérivé les retient. Conserver cette règle testée, plutôt que
fermer une Arena encore utilisée ou introduire une retraite différée différente.
Une tentative refusée ne coupe aucun callback. Le C++ conserve son propre partage
RAII ; ce transport ne change pas les garanties de ses propriétaires.

Ajouter un getter de statistiques de composition basé sur le rapport natif existant
et une copie bornée des IDs sourcePorts pour les sessions. Ces IDs viennent du
kernel, avec source qualifiée et ordre de déclaration ; pas de cache de ports C,
de mapping privé ou de certificat de couverture implicite. Les lectures sont
synchrones, owner-thread, sous capacités fournies par le demandeur.

La version du contrat passe à ABI 8 pour rejeter une ancienne bibliothèque avant
navigation avec le nouveau binding. Même si les anciens layouts restent intacts,
la nouvelle surface requiert des symboles/callbacks nouveaux et le gate actuel ne
vérifie que rgnAbiCurrent. Mettre à jour header, manifests jextract, probes de
layout, bibliothèque de mismatch et vérifications C/FFM ensemble. Réutiliser les
installations jextract/JDK25 et les arbres existants, sans téléchargement ni SDK neuf.
Les commentaires de preuves ABI 7 historiques ne sont pas réécrits comme preuves 8.

Extraire seulement les déclarations privées de capture/geometry utiles dans un
header de transport et mettre l'adaptation de composition/callbacks dans un fichier
cohésif, plutôt que gonfler navigation_context.cpp ou exporter ses détails internes.
Les méthodes d'agent actuelles restent l'unique chemin d'ouverture statique/session.
Java possède des records/chaînes, encode les valeurs et conserve les stubs dans
l'Arena confinée du contexte ; pas de sélection, génération ou dynamique Java.

Sources primaires indépendantes relues le 10 novembre 2026 :

1. [JDK25 Arena](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
   et [Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html)
   définissent portée, confinement et stubs d'upcall. Une seule source indépendante,
   motive la durée de vie explicite et l'absence d'exception échappant à l'upcall.
2. [C++ Core Guidelines R.1/I.26](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
   motive propriété RAII et frontière C ; ne prescrit pas nos DTO/caps/version.
3. [SEI CERT ERR59-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/exceptions-and-error-handling-err/err59-cpp/)
   motive les erreurs traduites avant une frontière d'exécution incompatible.

Les sources OMPL/MoveIt/Detour/LPA* déjà liées motivent la séparation setup/query,
corps/validité et IDs stables ; aucune de ces sources ne prouve ce binding.
Alternatives écartées : sampler prélié au premier corps, un état imposé par point,
factory de graphe, cache de politiques par agent, Arena globale non bornée,
fermeture de stubs encore retenus, ou ajout de champs dans les rapports ABI 7.
Le contrat final reste celui du natif ; modèles hôtes non exposés et reste du DSL
restent visibles au backlog. Validation C puis Java, cinq catégories ciblées,
régressions directes de contexte et probes ABI sur les deux OS.

#### Prochaine action concrète

1. Auditer les propriétaires natifs/C/Java, leurs callbacks, scopes/lifetimes,
   frames, états et caps ; relever précisément ce qui manque dans le transport.
2. Documenter le contrat minimal de représentation/acquisition/capture, ses
   limites, erreurs et version/probes avec trois sources indépendantes, puis
   l'implémenter dans les propriétaires existants sans nouveau moteur/support.
3. Exposer le même chaînage à Java, avec données/handles typés et contrôle natif,
   sans calcul de navigation Java. Retirer les convertisseurs/registrations
   devenus obsolètes après recherche de leurs consommateurs.
4. Qualifier cinq catégories : composition/parcours (>2 liens et plusieurs
   profils), ownership/callbacks/corps, ressources exactes/moins un, frames et
   statique/réparation/autorité. Domaine unique et mixte, sélection vide/inconnue,
   générations partagées, fermeture/exception/réentrance et stale inclus.
   Windows/Linux, produits et arbres existants ; seuls consommateurs directs.
5. Archiver les décisions/preuves dans docs/, commit/push, remplacer entièrement
   ce bloc par la prochaine capacité manquante, notamment les modèles hôtes non
   exposés et le reste du grand chaînage. Ne pas réduire T172 à ces témoins.

#### Frontières et critères de fin

Un seul kernel/recherche/préparation/exécuteur, configuration complète et données
possédées sous quotas. Pas de retry, faux succès, budget accru ou renouvelé, snap,
contrôle physique affaibli ou stub d'algorithme. Conserver les accords T13/T15 et
les gardes avancés/régionaux sous catalogue, unités, capacités et versions.

Formatter --write puis --check sans compilation pendant write ; nommage via bases
existantes et fichiers non parsés explicites. Commenter les optimisations :
tailles, temps/mémoire, hypothèses/exclusions et mesures pour tout gain annoncé.
Java : types qualifiés seulement dans imports. Intégrations hors modules core.
Pas de campagne globale Studio/Paper, nouveau paquet/SDK/cache par essai ou rapport
runtime implicite. Réutiliser builds/outils, borner les sorties opt-in, vérifier
les chemins canoniques avant suppression. Préserver steering utilisateur,
Foxglove, licences, FlameGraph et inputs utiles. L'objectif global reste actif,
backlog 17/22 ; aucune clôture avant preuve de toutes les exigences.
