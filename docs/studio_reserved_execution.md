# Exécution réservée exacte dans Studio

`Document::reservedExecution` est une permission explicite, désactivée par défaut.
Elle choisit l'hôte cinématique exact de `ReservedMovementContinuation` pour les
routes indépendantes **déjà réservées** ; elle ne cherche ni ordre, ni départ,
ni trajet alternatif. Le chemin individuel historique reste disponible quand
cette permission est désactivée. Aucun algorithme natif n'est recopié dans Studio.

## Capacités et refus

La scène exige des réservations, des programmes simples `once`/`idle`, sans
actions, modèles dynamiques, recalage automatique, trafic, remplacement réactif
de destination ou formation mobile. La correction coopérative d'intentions doit
être désactivée : elle pourrait changer les observations exactes attendues.
Une combinaison incompatible est refusée explicitement avant l'exécution ;
aucun repli réactif ou changement de mode n'est inventé.

Les sources de route et leur configuration restent stables. Le contrôleur possédé
par la continuation est la seule autorité d'exécution ; le contrôleur local de
l'acteur reste une source de géométrie et de préparation. Le port natif privé
`MovementContinuationAccess::progress` fournit seulement un diagnostic par valeur,
sans transfert de curseur ou de contrôleur. `ActorState::movementProgress` sert
les consommateurs de progression, y compris l'audit et les rapports.

Une continuation Studio de reconstruction à chaud n'est pas exportée pour ce
propriétaire exact : cela redonnerait implicitement un nouveau contrôleur, ledger
ou délai. Un changement de scène révoque l'autorisation ; reset/reconstruction
explicite exige un nouveau grant. La récupération après révocation, les actions,
les modèles et les formations mobiles demandent leurs contrats distincts.

## Propriété et frame

`IReservedActorContinuation`, dans `coordination/reservations`, sépare le contrat
d'hôte de l'implémentation native. Ce module ne dépend ni du Runner, ni du document,
ni de Jolt. La composition du Runner fournit acteurs, table mutable, contrôles et
pas. Tous les corps physiques activés font partie du groupe ; un membre fixe
possède une occupation, sans commande de mouvement fictive.

À chaque frame, l'adaptateur vérifie identité, bindings, révisions et horloge,
renouvelle ensemble les occupations des membres déjà au repos, puis demande une
frame native. Les renouvellements peuvent rester publiés après un refus ; ils
ne libèrent ni ne déplacent aucun corps. Les observations physiques restent
inchangées avant publication de la frame complète.

Le Runner propose les états complets rendus par le natif : position, vitesse,
accélération, orientation et support. Certification de terrain, collision corporelle
et publication utilisent la même sélection d'autorité, sans nouvelle intégration
Euler. Les capacités des traces sont admises avant synchronisation ; les poses et
métadonnées physiques sont appliquées ensemble après la dernière synchronisation.
Les membres fixes conservent aussi leur état complet, y compris les zéros signés.

Une publication hôte refusée révoque l'exécution ; elle n'acquitte aucune frame.
La synchronisation du solveur peut être partielle et demande reset, sans rollback
étranger promis. Les commandes déjà autorisées ne peuvent être retirées rétroactivement.
`authorized_frames` compte les transactions natives ; `applied_frames` compte les
publications physiques acquittées. Comportement/terminaison et I/O des rapports
gardent leurs frontières propres ; un refus ne fabrique pas de freinage physique.

Les opérations et mutations sont sérialisées. Une inspection ou révocation depuis
un callback synchrone est permise ; une avance réentrante est refusée avant toute
mutation de table, sans invalider l'opération extérieure. Une exception révoque
le propriétaire et se propage.

## Capture avant publication

`capturePreparedReservedActorContinuation` accepte des membres de staging : index
acteur, contrôleur initial emprunté, binding futur, observation physique complète
et révision d’intention future. Les indices strictement croissants prouvent leur
unicité sans tableau de tous les acteurs. L’adaptateur capture ces valeurs avant
les callbacks ; records et contrôleurs temporaires peuvent disparaître au retour.
L’entrée historique conserve sa capture des acteurs déjà réservés. Les deux
utilisent le même propriétaire admis et le même exécuteur natif.

La table fournie peut être privée, mais ses occupations doivent déjà être
publiées. Le consommateur vérifie capacités, faits hôtes et permission, puis
installe atomiquement bindings, contrôleurs de support, observations, révisions
et buffers de points complets avant toute avance. Il conserve les états terminaux
et programmes compatibles ; la capture ne publie rien et ne choisit aucun ordre.
La [transaction Runner et son grant persisté](studio_stationary_cohort.md) sont
qualifiés dans leurs périmètres ; le transfert explicite depuis une récupération
au repos conserve ce même exécuteur. Les propriétaires précédents sont retirés
après publication, avec rétention RAII jusqu'à la fin du commit. Le déclenchement
automatique et les neuf grands refus Ground restent ouverts.
[Capture et limites](../test/benchmarks/reports/studio-prepared-continuation-20261021/README.md).

Un membre de staging sans contrôleur peut déclarer `fixedHoldMargin` : padding
du hold fixe déjà publié, repris à l'identique lors des renouvellements. Sans
override, l'ancienne marge collective reste appliquée. Un membre contrôlé,
une valeur négative/non finie ou un rayon élargi non fini sont refusés. Zéro
représente une occupation fixe exacte ; il ne relâche ni le corps physique,
ni l'observation complète exigée. Le tableau de marges n'est alloué que si un
override existe ; les anciens consommateurs gardent leur représentation scalaire.

## Configuration et ressources

Les valeurs omises viennent de `runtime.studioReservedExecution` dans le schéma
partagé et ses constantes générées C++/C/Java. Le schéma de scène9 conserve :

- `reserved_execution.enabled` : permission explicite ; défaut désactivé.
- `maximum_workspace_bytes` : ledger cumulatif de l'adaptateur et du propriétaire
  natif, métadonnées et workspaces ; zéro conserve l'allocation hôte sans ledger.
- `maximum_seconds` : délai monotone des autorisations natives, converti une fois
  à la capture ; zéro désactive l'échéance. Les pauses ne redonnent pas de temps.

L'échéance reste coopérative ; elle ne constitue pas une garantie temps réel sur
la physique, les callbacks ou l'I/O hôtes après une autorisation native. Elle
n'est redémarrée ni par une frame, ni par un renouvellement, ni par un poll UI.

Le ledger n'inclut pas les anciennes tables, leurs transactions de publication,
les acteurs, traces, captures de terrain ou coûts d'allocateur préexistants. Le
workspace de publication physique a sa propre configuration. Ces limites ne
constituent pas une admission mémoire transversale ni une borne RSS.

Pour M membres, le transport hôte retient O(M) d'indices/bindings et de points de
renouvellement. Il réutilise les buffers et emprunte les frames natives ; il ne
copie pas les routes par frame. Pour N emplacements d'acteur, le staging parcourt
O(N+M) éléments, y compris les emplacements désactivés. Les coûts du noyau natif, de la table, des oracles,
de Jolt, des allocations et destructions restent distincts. Aucun gain CPU global
n'est impliqué par cette organisation.

Les contrôles, snapshot, codec, rapport et compteur UI consomment ces valeurs.
Le bouton de révocation ne freine pas un corps ; les contrôles de recalage sont
indisponibles pour ce propriétaire. Les lecteurs anciens refusent le schéma9 au
lieu d'ignorer la permission et ses contrôles.

Le raccordement d'une recherche générique d'ordre/dépendances et d'occupations
futures pour les neuf grands refus Ground reste distinct. Ce contrat d'exécution
ne transforme pas un témoin privé de préparation en ordonnanceur livré.
