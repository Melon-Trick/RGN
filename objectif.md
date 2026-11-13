# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) : **17/22**, objectif actif. Une qualification ciblée
ne qualifie ni une famille entière ni le produit.

## Tâche courante — T172 — Composition native et parité Java

### Action courante — P46 — Migration complète du binding vers JNI

#### Contexte et résultat requis

U03/U04/U05/U06/U07/U14/U25. L'utilisateur demande des bindings professionnels
avec le même contrôle que le C++, et autorise leur refonte. [JNI direct est retenu](docs/architecture.md#jni-binding-refoundation).
Le DSL, les modèles, résolutions et algorithmes restent natifs. Java compose leurs
configurations, quotas, callbacks, diagnostics, requêtes et exécution. La parité
publique complète est le résultat requis ; les probes internes ne sont pas un
SDK achevé. Retirer les anciens chemins après leurs derniers consommateurs.

Les contrats, décisions, sources et qualifications des propriétaires JNI déjà
raccordés sont archivés dans docs/architecture.md et docs/build.md. Le
[monde capable et le suivi de session](docs/architecture.md#jni-following-world)
utilisent désormais les vrais rôles, registre, modèles, politique et autorité ;
leurs [preuves et limites](docs/build.md#jni-following-world) ne ferment pas P46.
Ne pas recopier leur journal dans ce fichier.

JNI2/C25 dans l'unique bibliothèque. Les autres familles restent FFM pendant
leur migration ; aucun backend de production sélectionnable ou mux FFM/JNI.
L'essai ABI26 non qualifié reste au stash b4fde60a02a142a1d5426a5faf1cb0bd23f39e3c :
ne pas le réappliquer. Les constructeurs JNI2 existants restent compatibles ; une
vraie rupture publique requiert son garde de compatibilité.

#### Étape active — population et requêtes d’évitement JNI

Le [raccord steering/coasting/frontière](docs/architecture.md#jni-steering-execution)
partage désormais le vrai slot, les commandes/reçus et les convertisseurs avec
plans/sessions ; ses [preuves et limites](docs/build.md#jni-steering-execution)
sont archivées. Ne pas recopier son journal ici. Le [comparatif RFUI](docs/architecture.md#rfui-binding-comparison)
conserve les frontières utiles : produit C++ autonome, binding technique, services
applicatifs séparés, contrôle de dérive et retrait des chemins remplacés.

**Prochaine action concrète : auditer NeighborPopulationBuilder, NeighborSource::query,
AvoidancePopulation::prepare, AvoidancePhaseInput et leurs consumers dans
avoidance_snapshot.cpp, steering_phase.cpp, following et coordination_phase.cpp.**
Partir des vrais propriétaires/rapports publics C++, pas des handles C ni des
layouts FFM existants. Le résultat requis reste la parité publique complète P46 ;
un nouveau snapshot interne seul ne suffit pas à terminer cette action globale.

Définir avant code l'owner JNI de la population observée/indexée et de sa préparation
avoidance : monde/population/frame, temps/coverage, observations et géométrie du
corps, connaissance de vitesse, politique réciproque seulement explicitement
fournie, réglages, quotas et diagnostics natifs. Rendre l'héritage de PMR explicite
jusqu'à la destruction des dernières références fortes/faibles du NeighborSource.
Partager de vrais snapshots immuables ; chaque query garde son propre crédit et
output. Pas de copie d'index par agent, nouveau répertoire de racines, JNIEnv
retenu ou pseudo-snapshot fabriqué depuis un DTO de preuve.

Raccorder les requêtes publiques réellement fournies par NeighborSource : indices
locaux à la population/version, AABB fermées, exclusion, count/requiredCount et
statistiques, erreurs et output inchangé sous refus. Respecter limites acteur/
feuille/payload, travail/PMR agrégés, doublons, précision double et identités uint64.
Le budget est cumulatif ; un retry, refresh ou partage ne l'augmente jamais.

Puis composer les vrais inputs d'évitement avec les terminaux et owners existants,
sans Java ORCA ni deuxième autorité : selfIndex, couverture continue du hull,
plan de vitesse optionnel, engagements/commitments et permis réellement disponibles.
Leur ownership exact doit être audité avant décision. Les callbacks bornés et
vues expirées réutilisent QueryContext/ModelScope/TrajectoryScope. Les calculs,
projections et certifications demeurent natifs ; une préférence n'est ni une
preuve de séparation ni une arrivée garantie. Garder refus explicites pour une
capacité ou un input requis encore absent, plutôt que masquer la section configurée.
Les autres terminaux/coordination et le cutover public restent à réaliser.

Qualifier les hypothèses de population complète, région couverte, freshness,
horizon et enveloppes, acteurs coopératifs ou indépendants, connaissance absente
et observations obsolètes. Une région absente ne signifie pas espace libre ;
une politique réciproque n'est jamais déduite d'un owner de mouvement. Les
preuves incluent vrais modèles/trajectoires/receipts sur les consumers raccordés,
pas seulement taille d'index ou retour READY d'une query.

Inscrire ici chaque décision avant code : contexte, contrat, durée de vie,
rollback/commit, coûts/caps, alternative et limites, en reconsultant trois travaux
primaires indépendants : [Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared) et
[C++ Core Guidelines RAII/interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Ils motivent le raccord. Si un calcul ou une hypothèse de voisinage/ORCA change,
reconsulter ses travaux primaires correspondants avant de l'implémenter ; ne pas
transformer un détail de transport en nouvelle politique de navigation.
Architecture déléguée : pas de nouvelle validation étape par étape.

Fixer le scope exact dans tools/test/DEVELOPMENT.md avant exécution : trois à cinq
catégories significatives de population/requêtes et consumers effectivement
raccordés, puis leurs seules régressions directes. Windows puis Linux, même noyau,
JDK25/-Xcheck:jni, javac -h séquentiel et rgn_java seul. Réutiliser builds/objets/
classes/outils ; pas de campagne globale, archive brute, SDK copié ou writer runtime.
Parité factories/DSL, recherche/incrémental custom, sampler indépendant et retrait
FFM/C demeurent requis en P46 ; ne pas fermer le backlog 17/22 sur ce seul lot.

#### Contrats communs et parité restante

NativeOwner enter/leave, readPeer sous Call et publishPeer sont les mécanismes
uniques. Copier le vrai owner natif avant fin d'emprunt ; rollback jusqu'au graphe
résultat entièrement construit pour un nouveau peer. Une mutation commise
conserve son ownership même si la publication échoue. Pas de prêt/registre de
racines par famille, JNIEnv retenu ou callback au cleanup. Un partage d'owner
ne prouve pas la sûreté concurrente d'une extension.

QueryContext/ModelScope/TrajectoryScope fournissent le vrai crédit/scratch,
latche des dépassements ignorés et scopes expirés. Les vues Java se ferment avant
libération native ; masquer le parent pendant les queries enfants. Première cause
hôte distincte du refus technique ; acquitter seulement après publication vérifiée.
Les snapshots copiés ne deviennent pas des certificats ou effets hôtes.

La parité publique reste requise : recherche/incrémental custom, steering/suivi/
avoidance, coordination, terminaux avancés et basculement cohérent factories/DSL/
consumers. WorkContext complet pour extensions, sampler indépendant réellement
sélectionnable par le builder commun. Aucune section ignorée ou opération factice.
Auditer builds/CI/scripts/tests/docs avant suppression des derniers chemins FFM/C
devenus sans consumer. Ne pas présenter un raccord interne comme le produit fini.

#### Qualification et cycle

Fixer les tâches exactes dans tools/test/DEVELOPMENT.md AVANT exécution : trois à
cinq catégories significatives par comportement, composant modifié et régressions
directes seulement. Vrais owners/callbacks, compositions intégrées/custom, physique,
versions, quotas, captures fermées, première cause/refus et scopes expirés.
Windows puis Linux, JDK25/-Xcheck:jni ; javac -h séquentiel. Réutiliser arbres/
objets/libs/classes, rgn_java seul, jamais campagne globale/buildNative par défaut.
Si main est inchangé, compiler seulement les tests modifiés.

CPP formatter épinglé write/check et naming sur commandes finales, avec modifiés
non parsés explicites ; Java tokens/idempotence/imports. Aucun chiffre CPU/RSS
sans mesure comparable. Un lot qualifié ne ferme pas P46 ou le total 17/22.
À chaque unité validée : archiver contexte/décisions/sources/preuves/limites dans
les documents existants de docs/, commit/push cohérents et segmentés, puis remplacer
le bloc actif ici. Pas de journal des tâches closes ou autre Markdown de suivi.

Le stockage est un budget : aucun SDK copié par tentative, archive brute ou writer
runtime implicite. Conserver ressources réutilisables, FlameGraph, Studio/fixtures
utiles, licences/provenances, worktrees et sauvegardes. Ne pas modifier/stager
docs/edgn/steering.txt ni modifier test/integrations/foxglove. Retirer seulement les
sorties inactives possédées après vérification canonique/non liée/non suivie.
