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

#### Étape active — suivi statique et terminaux de steering JNI

**Prochaine action concrète : auditer le transfert du plan statique vers
MovementExecution et ses grants avant de choisir le propriétaire JNI commun.**
Lire NavigationPlan::execution/follow, leur implémentation dans navigation.cpp,
PlanPeer, les conversions d'exécution actuellement liées à SessionPeer, les
consumers transport et les terminaux prepareSteering/coasting/boundary.

Le contrat natif du plan est distinct de celui de la session : follow utilise le
grant fourni pour préparer la politique, mais l'exécution retient le grant
d'origine du plan. Le slot optional de MovementExecution est non déplaçable et
doit être vide ; aucune autorité, même terminale ou pas encore démarrée, ne peut
être remplacée implicitement. PlanPeer détruit actuellement plan puis PMR/grant/
inputs. Lier leurs durées de vie au véritable slot d'exécution ; aucun emprunt
sur stack, copie de trajectoire, seconde autorité ou grant silencieusement renouvelé.

Raccorder admission, suivi, commandes/reçus, pending/sampling, interruption et
captures au même protocole propriétaire. Factoriser les conversions communes
sans recopier le comportement de NavigationSession ni fabriquer une interface
dont certaines opérations ne font rien. Préserver source/monde de planning et
monde courant distincts, observations de quotas, première cause et publication
après commit. Les permissions et ProgramSource réutilisent leurs services JNI
communs, les vraies recettes et la seule branche sélectionnée.

Puis exercer les rôles coasting/boundary et la vue du modèle avec leurs vrais
terminaux natifs, pas des probes physiques factices. L'hôte fournit ses données,
observations, pose et sweep continu corps/contact/actuation. Une préférence ou un
endpoint Java ne remplace jamais cette preuve. Déclarer les capacités manquantes
et refuser les cas non supportés, sans fallback caché.

Avant le code de ce nouveau propriétaire : inscrire ici la décision précise,
propriété/destruction, caps/publication, erreur/concurrence, alternatives et
limites. Reconsulter trois travaux primaires indépendants :
[Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines RAII/interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Ils motivent le raccord, pas un nouvel algorithme. Architecture déléguée :
implémenter sans nouvelle validation étape par étape.

Décision locale avant code, après audit : PlanPeer retient un seul optional de
MovementExecution, en dernier champ pour le détruire AVANT plan/PMR/grant/inputs.
L'admission appelle le vrai NavigationPlan::execution(slot, revision), follow le
vrai terminal avec ce même slot ; il n'est jamais remplacé, même terminal. Close
est refusé pour une commande pending ou une autorité non libérée. Aucun nouveau
peer d'exécution ou déplacement du grant : le propriétaire du plan reste celui
des ressources retenues. La taille inline du slot entre dans sizeof(PlanPeer),
donc dans le cap/report existant de création ; admission simple n'alloue pas de
contrôle additionnel et ne prend pas de nouveau crédit.

Le suivi statique expose ses propres limites de préparation/input/source, sans
champ de contrôle de grant ignoré : son budget de préparation est local au call,
son exécution retient le grant d'origine. Le suivi de session conserve son contrat
distinct et adopte son grant iff committed. Un lecteur d'inputs commun possède
modèles/permissions/source et recrée ses spans au terminal ; la configuration et
les rôles physiques restent natifs. Les sources partagées utilisent le PMR retenu
du propriétaire correspondant, pas une ressource locale au call.

Les conversions d'exécution prennent une vue de valeurs native (report, arrivée,
pending), sans interface virtuelle ou owner concurrent. Sampling et validation
des deux références utilisent une même fonction et le vrai MovementWorld. Les
façades Java implémentent un contrat interne de commandes complet : report,
propose/acknowledge/interruption/pending/sampling/engagement/stop. Il compose les
propriétaires existants ; aucune méthode par défaut, logique de mouvement Java,
copie d'autorité ou nouveau protocole enter/leave. Snapshot/cause sont publiés
avant acquittement ; une admission commise reste dans le slot si Java échoue.

Alternatives rejetées : peer détaché empruntant plan/grant, shared owner supplémentaire
pour permettre une fermeture indépendante prématurée, reconstruction via takeSequence,
duplication des conversions/boucles de permissions, grant temporaire retenu, ou
champ de budget public silencieusement ignoré. Trois travaux primaires ci-dessus
reconsultés : JNI pour références/scopes/exceptions, ISO pour ownership/destruction,
Core Guidelines pour RAII/interfaces cohérentes. Les calculs restent inchangés ;
le raccord des terminaux steering/coasting/boundary suit après ce propriétaire.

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
