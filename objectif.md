# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md).
[Backlog global](remaining.md) : l'objectif reste actif jusqu'à réalisation complète,
sans réduire son périmètre à une sous-tranche qualifiée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P43e — Provider Volume Java et captures possédées

#### Contexte et résultat requis

U09/U19/U25 : ressources légères communes, précision et bindings fidèles au C++.
Le [transport C du Volume externe](docs/build.md#host-volume-transport) et ses
[décisions](docs/architecture.md#host-volume-transport) sont archivés, ainsi que
l'[import Ground](docs/build.md#host-ground-topology-import). ABI actuelle **16**,
arguments FFM **64160 octets par OS** sous 65536 inchangé. Backlog **17/22**.
L'[audit géométrie](docs/kernel.md#geometry-source-parity) conserve ouverts la
façade du provider et ses parcours physiques, ainsi que les opérations unitaires.

Exposer les callbacks complets du Volume hôte en Java, puis utiliser cette même
représentation dans les contextes simples/mixtes, profils, plans et sessions.
Aucun rebuild SVO, classifier de remplacement, copie d'arbre par agent ou
algorithme de navigation dupliqué en Java. Une façade sans consommation physique
ne clôt pas la tranche. Le noyau C++ reste l'autorité et possède déjà Volume
substituable et sa capture partagée dans NavigationBuilder.

#### Faits relus et contrat à implémenter

- RgnVolumeHostDefinition fixe les métadonnées et cinq callbacks persistants.
  SourceScope partage work/scratch ; RgnVolumeHostOffer mémorise les refus du sink.
  Les branches inactives sont contrôlées. Les DTO/stubs/probes ABI16 sont coordonnés.
  Le producteur C garde données/stubs jusqu'au succès Destroy ; avec des captures
  natives, Destroy retourne AuthorityUnresolved. Les builds internes restent
  indépendants de la fermeture de leur handle.
- NativeVolume actuel ne conserve qu'un GeometryHandle ; son classifier de build
  est temporaire. Étendre cet owner existant pour retenir l'arena/callbacks d'un
  provider et ne fermer cette arena qu'après succès de destruction native.
  En cas de refus, garder le handle, les stubs, le provider et la cause utilisables.
  Pas de global arena, cleaner arbitraire, pointeur nu ou propriétaire parallèle.
- NativeNavigationContext.volume et SourceCompositionWire.Resources ne gardent
  aujourd'hui que des borrows de géométrie pendant create. Ajouter une rétention
  forte O(1) du seul owner de callbacks externes dans les contextes capturés,
  puis la libérer après destruction native réussie. Ne pas retenir toutes les
  tables d'entrée ni les lambdas de setup. Les agents/plans/sessions gardent déjà
  leur contexte ; vérifier chaque terminal de capture et chaque échec create.
- Exposer un rôle VolumeProvider dans la famille geometry/volume avec révision,
  locate/cell/classify/visit, résultats typés et sink stoppable. Réutiliser les
  valeurs VolumeGeometry.Cell/CellRef/Detail et la lecture commune des métadonnées.
  Config publique : contrôle natif, scratch provider, wire de création et wire de
  callback. Les statistiques hôtes restent déclarées ; aucun compteur Java ne
  prétend mesurer le RSS ou le stockage physique réel.
- Réutiliser le mécanisme SearchCallback existant pour crédits, scratch, scope
  Java, erreurs mémorisées et expiration. Ses trois opérations techniques sont
  aujourd'hui déclarées dans SearchSpace.Context. Extraire un contrat technique
  commun dans support si nécessaire, en gardant SearchSpace.Context compatible ;
  le provider géométrique ne dépend pas d'un contrat d'algorithme de recherche.
  Un contexte de rôle peut déléguer au mécanisme existant, sans nouveau token ou
  deuxième protocole d'ownership. Finaliser les signatures après lecture complète
  de SearchCallback/view/finish et du codec des cellules.
- Les exceptions de callbacks sont isolées et gardées dans les diagnostics du
  bon owner/demande. Étudier HostCallbacks/NavigationRegistryBindings pour propager
  leur cause jusqu'aux plans/sessions sans last-error global ou chaîne d'owners
  non bornée. Révision changée, token périmé, fermeture refusée, mauvais thread,
  work/scratch/wire et interruption restent explicites.
- Aucun besoin de nouvelle stratégie ou mouvement hôte codé dans le noyau.
  Conserver les modèles physiques, corps/profils et reçus réels existants.
  Ne pas déduire la sécurité physique de fullyKnown, d'un ID de corps ou des seuls
  tests A*/Dijkstra ponctuels du lot C.

#### Sources indépendantes et alternatives

[Core Guidelines F.27](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-shared_ptr)
pour la propriété partagée,
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)
pour durée de vie/confinement des stubs et segments,
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html)
pour responsabilité de libération du producteur. Reconsultées pour le contrat
archivé ; compléter les références pour tout choix nouveau avant code.
Alternatives écartées : duplication des mécanismes de callback, transfert d'un
pointeur sans rétention, fermeture d'arena après refus, reconstruction SVO et
release finale sur thread non défini. Aucun code/dépendance Arrow repris.

#### Validation, stockage et prochaine action

Avant tests, scope exact dans tools/test/DEVELOPMENT.md : trois à cinq catégories
significatives avec un provider Java manuel différent du SVO natif. Métadonnées
et queries ; refus/causes/quotas ; ownership/expiration/fermeture ; consommation
physique simple et mixte avec plusieurs profils/corps, plans/sessions/admissions,
commandes et reçus. Variante connue/incomplète, révision changée et sink arrêté.
Les tableaux DTO ou le seul statut Found ne suffisent pas.

Régresser seulement les composants modifiés. Si le contexte technique commun
touche SearchCallback, cibler aussi ses consommateurs directs, sans campagne
totale. Formatter et imports Java propres ; C++/ABI uniquement si modifiés.
Réutiliser les arbres, bibliothèques, objets, probes et outils existants. Huit
anciens binaires hors scope ont été retirés ; relinker les cibles nécessaires.
Aucun SDK, rapport brut, cache ou copie par essai. Préserver steering.txt,
foxglove, licences, références, sources utilisateur et FlameGraph.

Prochaine action : lire les helpers de callback/diagnostics et les captures,
fixer ici le contrat public Java final, puis implémenter et qualifier les
consommateurs physiques. Archiver l'unité dans docs/, commit/push segmentés,
remplacer tout le bloc par la suite. Les autres obligations de parité restent.