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

#### Étape active — terminaux steering, coasting et boundary JNI

Direction utilisateur du 13 novembre : examiner RFUI avant de poursuivre. La
[comparaison du binding](docs/architecture.md#rfui-binding-comparison) décrit les
frontières, la vraie génération par fragments JNI, la synchronisation conditionnelle
des headers et les limites de propriété/parité observées. Reprendre les frontières
utiles ; pas de framework ni génération Java faisant autorité sur le DSL C++.
Le cutover public et la suppression des chemins remplacés restent requis, sans
nouvelle validation d'architecture ni réorganisation cosmétique du dépôt.

Le [contrat de commandes et l'exécution statique](docs/architecture.md#jni-static-execution)
partagent désormais les conversions et permissions avec les sessions ; leurs
[preuves et limites](docs/build.md#jni-static-execution) sont archivées. Ne pas
recopier leur journal ici. Les façades gardent leurs vrais owners/grants ; leur
contrat interne ne constitue pas encore la parité publique complète.

**Prochaine action concrète : auditer NavigationBuilder::buildSteeringExecution
et continueSteeringExecution, les consumers de steering_phase.cpp, les modèles
natifs et les callbacks World déjà raccordés.** Le PreparedSteeringPhase du builder
est privé : ne pas l'exposer comme ABI ni reconstruire un candidat/autorité pour
simplifier un binding. Partir des terminaux publics et du vrai slot non déplaçable.

Définir avant code l'owner JNI qui retient configuration/modèle/registre/monde,
PMR et grant jusqu'à résolution physique. Réutiliser NativeOwner, les conversions
View/sampling/receipts/engagement/stop et le contrat Java NativeExecution.Owner ;
aucune seconde autorité, copie de modèle/trajectoire ou protocole par famille.
Préciser contrôle et payload, destruction, publication/commit, révisions et
limites. Le budget de continuation reste celui de l'exécution existante.

Raccorder les six axes et les requêtes réellement acceptées par les builders :
recette/programme et acquisition de la seule branche choisie, settings natifs
complets, corps/observation/frame, durée et séquence/révision d'exécution. Réutiliser
les vrais snapshots/choix ; pas de parser ou calculateur de steering Java.
Les sections configurées ne sont jamais ignorées. Une capacité ou un input
avoidance manquant garde le refus natif ; son raccord complet demeure requis
dans la famille correspondante, sans préférence ou certificat fabriqué.

Exercer les rôles SteeringMovementWorld, coasting et boundary avec de vrais
terminaux, pas des probes. Le monde ordinaire doit rester incapable de steering,
le steering-only doit suffire quand following n'est pas nécessaire. Le modèle
de coasting est celui réellement sélectionné : revision/passivité/supportsAdvance/
predict, contexte enfant masquant son parent et vues expirées. Le contrôle hôte
couvre corps/pose, contacts et actuation sur tout le sweep continu ; translation
simple ou deux samples seuls ne remplacent pas cette preuve.

Un boundary est une permission hôte pour garder le contrôle à l'endpoint, avec
fallback physique borné. Préserver son écho dans la commande ET le reçu, le
frontier confirmé et l'autorité existante pour continuer ; aucun effet hôte
implicite, renouvellement de grant, reprise de pending ou remplacement de slot.
Les cas non supportés et les hypothèses de fixtures sont explicites.

Reconsulter les contrats/implémentations avant de décider l'ownership exact.
Inscrire ici chaque décision avec raisons, alternatives et limites avant code,
en reconsultant trois travaux primaires indépendants :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines RAII/interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Ils motivent le raccord, pas de nouveaux calculs physiques ; consulter les travaux
primaires correspondants si un calcul devait changer. Architecture déléguée :
implémenter sans nouvelle validation étape par étape.

Décision locale avant code : un NativeSteeringExecution possède configuration
immuable, registre partagé, monde capable, corps, grant et PMR, puis le seul slot
MovementExecution en dernier champ. Il appelle buildSteeringExecution et
continueSteeringExecution publics ; le modèle demandé est copié du vrai peer et
le slot/pending en retient le propriétaire nécessaire. Aucun PreparedSteeringPhase
privé exposé ou candidat reconstruit. Avant publication initiale, un slot non
démarré n'a ni pending ni effet et peut être détruit si la publication échoue.
Après publication, close exige pending absent et autorité libérée ; continuation
adopte la transition native avant résultat Java, sans renouveler le crédit.

Le contrat NativeExecution.Owner, View et sampling/receipts/engagement/stop sont
réutilisés. Le PMR observé par opération de SessionPeer devient un mécanisme
navigation/detail partagé, sans reset du cap/résident/peak ou du WorkBudget.
Le rapport conserve counters natifs, provenance/branche/préférence, refus, cause
et refus de ressource observé ; aucune étape non entrée n'est annoncée mesurée.
L'acquittement de cause attend le graphe résultat entier, aussi en continuation.

Les inputs sont des données : composition, table de programme, source synchrone,
conditions ou forêt de guards. Les choix de profil restent les vrais snapshots.
Les sélecteurs publics selectSteeringBranch évaluent les conditions/guards, puis
seule la composition choisie est convertie. Un programme de profil ne peut pas
être contourné avec une sélection éphémère. Les tables/sources utilisent le vrai
SteeringProgramQuery et recipe.bind ; extraire les convertisseurs/table/rapports
déjà utilisés, sans recopier les calculs. La source reçoit observed/epoch/durée,
branche/axes/settings et renvoie un snapshot vérifié corps/source/version/epoch.

Chaque conversion a caps explicites entrées/clés/bytes/source et le même grant.
PMR temporaire et callbacks sont bornés dans le cap agrégé de l'owner ; les
contrôles fixes/descripteurs et payloads VM/hôte sont identifiés séparément.
Les entrées empruntées expirent avant retour ; aucune façade source ou JNIEnv
retenu par l'exécution. Le registre/monde/configuration partagent leurs vrais
owners. Le type de monde doit réellement offrir SteeringMovementWorld ; les
rôles coasting/boundary manquants conservent leurs refus natifs.

Alternatives écartées : interprétation/physique Java, modèle ou recette par DTO,
copie des branches inactives, seconde autorité, source/grant sur stack retenu,
reset de budget à la frontière, nouveaux sélecteurs/guards parallèles, interface
avec opérations factices. Les trois travaux primaires ci-dessus ont été reconsultés
pour les scopes/références/exceptions, ownership/destruction et RAII/interfaces.
Le raccord avoidance/coordination et le cutover public restent requis en P46 ;
une section configurée sans input ne devient jamais un succès de substitution.

Précision du diagnostic avant raccord : Preparation est absent tant que le
terminal natif n'a pas retourné. Son detail/refusal/counters sont ceux du C++ ;
la préférence est absente avant la liaison native au profil. Un refus de
conversion possède inputIssue distinct, sans fabriquer un MovementStatus natif.
Report expose delta/total de travail, résident/pic agrégés, pic de conversion,
contrôles fixes et refus de ressource observé. Continued contient le résultat de
commandes commun, et committed signifie une nouvelle transition native pending.
frontier copie seulement le frontier réellement confirmé ; resources n'efface ni
refus ni compteur. Les payloads du monde/registre/profil/modèles déjà possédés,
métadonnées shared_ptr/allocateur et données VM/hôte restent exclus de ces tailles.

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
