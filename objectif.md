# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif jusqu'à réalisation complète.
Une validation ciblée ne qualifie pas tout le produit ou une famille entière.

## Tâche courante — T172 — Composition fluide native et parité Java

### Action courante — P44g — Contextes physiques des modèles hôtes

#### Contexte et résultat requis

U03/U04/U19/U25 : un modèle hôte Java doit disposer des mêmes moyens coopératifs
que MovementModel natif pour prédire, échantillonner et enclore : WorkContext
réel avec crédits/scratch, et sampleInWorld avec monde cohérent. Le kernel reste
seul propriétaire des calculs natifs ; ni budget fictif, scratch Java autonome,
interpolation inventée ou physique dupliquée. La [parité](docs/kernel.md#movement-binding-parity)
garde aussi le sampler indépendant de MovementBuilder et les checks riches
historiques ouverts ; ne pas les supprimer du périmètre ou fermer le backlog.

Socle **544dfd8fd**, poussé : [insertions Java communes et racines](docs/build.md#java-shared-model-insertion),
ABI **24**, 462 FFM Java/OS, cap jextract65536. Les modèles capturés/traces se
réinsèrent sans callbacks synthétiques ; les owners conservent les capsules
initiales plutôt que des wrappers fermés. Ne pas restaurer le relais handle
spécifique retiré ou les anciens DTO Request/Candidate/Sample/Coverage.

#### Lecture initiale et prochaine action — audit du scope existant

movement.h fournit predict/sample/bounds(WorkContext&) et sampleInWorld(candidate,
elapsed, MovementWorld&, WorkContext&) avec fallback natif sample. host_movement.cpp
n'override pas sampleInWorld ; invoke charge un dispatch puis le travail déclaré
par le callback. Les callbacks C ne reçoivent que available/used. HostMovementModel
Java suit ce protocole, sans QueryContext/scratch réel ni monde live de même rôle.
Ces différences observées sont l'écart, pas un motif de nouveau moteur.

Comparer d'abord ces propriétaires avec les mécanismes existants :
transport/search_query.h et search_wire::SourceScope, movement/trajectory.h/.cpp,
Java SearchCallback/QueryContext/TrajectoryCall, MovementWorld/PreparedMovementWire,
HostCallbacks et les gardes de scopes imbriqués. Tracer consume/allocation,
erreurs ignorées latched, expirations, thread/réentrance, relectures metadata,
queries de pose/validation et sampling pendant la validation d'une trajectoire.
Ne pas supposer qu'un token de trajectoire est toujours disponible ou autorisé
pendant predict/bounds. Interdire les cycles de validation/préparation sans
interdire les queries synchrones légitimes du modèle dans son monde.

Écrire ici le contrat retenu avant code : moyens de requête du monde, ownership,
unités, mémoire/travail, traduction des refus et diagnostic original ; au moins
trois sources indépendantes, alternatives et limites. Rechercher une extension
des scopes/protocoles existants avant d'ajouter des exports/records ou un owner.
Décider explicitement de la migration de availableWork/Result.work afin de ne
pas compter deux fois les consommations, créer un second budget ou conserver
un chemin de compatibilité inutilisé. Une ABI modifiée coordonne header,
layouts/probes, FFM local et consommateurs C/Java, sous le même cap de génération.
Pas de régénération/rebuild pour une modification Java seule.

Sources primaires à recontrôler selon la décision :
[draft C++ memory_resource](https://eel.is/c++draft/mem.res),
[Oracle Linker 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html),
[Oracle Arena 25](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html),
[Arrow C Data Interface](https://arrow.apache.org/docs/format/CDataInterface.html).
Linker et Arena appartiennent à une même source indépendante, pas deux travaux.
Ces textes ne prouvent pas nos quotas ou lifetimes : les tests doivent les exercer.
L'utilisateur a délégué ces décisions ; aucune nouvelle approbation d'architecture.

#### Qualification à définir avant tests

Trois à cinq catégories pertinentes pour les callbacks : valeurs/monde cohérent,
contrats et refus, ressources exactes/réduites, ownership/scopes, consommateurs
physiques jusqu'aux commandes/reçus. Inclure overspend/allocation échouée ignorée,
callback qui lève, contexte/scratch après retour, mauvais thread, réentrance,
révision monde changée, sampleInWorld distinct de sample et fallback explicite,
callbacks après fermeture des captures/profils. Les métadonnées/capacités O(1)
ne doivent pas recevoir implicitement un nouveau grant ou déclencher une actuation.
Inscrire les noms exacts des seuls composants/régressions dans tools/test avant
exécution ; pas de campagne générale Kernel/Studio/Paper. Les 15 tâches du lot
précédent ne sont pas une obligation de répétition si leurs composants ne changent pas.

C++ : python tools/format_cpp.py --write puis --check épinglé, naming ciblé avec
compilation DB existante, non-parsés explicites. Java : formatter épinglé,
tokens/idempotence et types qualifiés seulement dans imports. Compiler Windows
puis Linux séquentiellement, tmp incrémental encore commun. Exclure compile tasks
seulement après compilation explicite inchangée. Pour une mutation native,
reconstruire/relinker uniquement les cibles du scope, jamais tous les exes retirés.

#### Ressources et fin de lot

Build **3 676 327 029 octets logiques (3,68 Go)**. Les quatre exes catalogue/modèle
retirés sont inactifs, leurs objets/libs/probes restent réutilisables : ne les
relinker que si le nouveau scope les nécessite. Aucun SDK copié, rapport brut
cumulatif ou téléchargement de source de production. Nettoyer les seuls stashes,
rapports régénérables et exes hors scope après jobs terminés et contrôle canonique,
non suivi/non lié. Conserver FlameGraph (115 SVG/folded build), fixtures, licences,
steering.txt utilisateur et foxglove ; pas de tests hors tâche comme preuve.

À qualification, archiver contexte/décisions/résultats/limites dans docs/, actualiser
l'audit/backlog uniquement sur preuves, commit/push segmentés, puis remplacer
entièrement cette action. Pas de journal de tâches terminées dans objectif.md.

#### Décisions retenues avant code — scope modèle unique

ABI25 remplace availableWork/used des trois callbacks physiques C par le token
d'un SourceScope existant, au-dessus du vrai WorkContext. Les résultats Java
ne portent plus work : predict/sample/bounds reçoivent QueryContext et consomment
explicitement leurs crédits. Un seul dispatch est facturé par invocation ; les
appels délégués ne re-déclarent pas le travail déjà consommé. Migrer les fixtures
et consommateurs compilés ensemble, sans surcharge ancienne/chemin de compatibilité.
Le scope réutilise rgnSearchRemaining/Consume/ScratchAllocate et leur latch ;
aucun budget, allocator global ou registre de tokens parallèle. Les blocs scratch
sont rendus au retour ; la vue Java confinée expire aussi au retour.

Un hook evaluateInWorld optionnel de même type que evaluate rejoint la définition
C existante. Le fallback C réutilise sample avec le même contexte, une seule fois.
La façade Java ajoute sampleInWorld et son fallback sample sur QueryContext commun.
Deux exports donnent metadata et pose au modèle courant via le même token :
révision/gravité du monde prêté et samplePose du modèle/candidat courant, sans
DTO candidat reconstruit ou nouveau handle. L'output pose est hostState + detail,
sans record supplémentaire. Les pointeurs restent locaux et les champs ajoutés
au record de définition ont leurs probes C/FFM complètes.

La vue Java MovementWorld.View est un rôle d'observation metadata/samplePose,
pas un second validateur : elle n'autorise ni validation récursive de la même
trajectoire, préparation ou actuation depuis un callback du modèle. La validation
du corps reste dans le MovementWorld propriétaire après les calculs du modèle.
Le C++ MovementWorld conserve son API complète pour les modèles C++ ; cette vue
Java ne prétend pas permettre la validation d'une trajectoire arbitraire créée
par Java. Les queries géométriques propres à l'hôte restent ses services explicites.

Le prêt monde n'existe que pendant sampleInWorld, attaché au candidat fourni.
Metadata et pose vérifient sa source avant/après la query ; changement, valeurs
invalides et erreurs fatales sont mémorisés même si le callback les ignore.
UNSUPPORTED pose est un déclin normal, pas un succès ni un échec fatal caché.
Suspendre le token parent pendant une query de monde ; une pose hôte appelée
ne peut réutiliser le contexte modèle en cours. Le scope SourceScope imbriqué
masque déjà le token de la validation de trajectoire. Pas de pointeur monde public.

Coûts propres : O(1) stack/slots/vues par callback et query, pas de croissance
retenue ; Le stockage de scratch demandé (N octets), les B blocs et leur
libération O(B) sont distincts ; les coûts de l'allocator, physique/hôte/VM
et conversions sont exclus. Le layout
fixe des slots Java détermine son plafond structurel, sans réglage comportemental
caché. Les grants existants de préparation/sampling contrôlent les allocations.

Alternatives écartées : conserver Result.work en plus de consume (deux conventions
de facturation), contexte Java simulé, nouveau registre/scopes de budget, monde
Java possédé ou validation appelant récursivement le modèle. Sources indépendantes
relues avant code : draft C++ memory_resource, Oracle Arena/Linker25 et Arrow C
Data Interface (liens ci-dessus). Elles motivent allocation/expiration/FFI et
ownership, sans prouver nos quotas. Aucun code tiers repris. La parité restante
(builder pose/checks historiques) reste ouverte ; ce lot ne ferme pas T172.
