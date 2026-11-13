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

#### Étape active — engagements et permis de phase d’évitement JNI

Les [populations/requêtes et le steering indépendant](docs/architecture.md#jni-avoidance-population)
partagent désormais le vrai index et son PMR, et composent les inputs sans
coopération implicite ; leurs [preuves et limites](docs/build.md#jni-avoidance-population)
sont archivées. Ne pas recopier leur journal ici. Garder les frontières du
[comparatif RFUI](docs/architecture.md#rfui-binding-comparison) : produit C++
autonome, binding technique et services applicatifs distincts.

**Prochaine action concrète : auditer MovementEngagement, AvoidanceCommitment,
MovementContingency/Window, MovementPhasePeer/Permit, leurs validations natives
et les consumers coordination_phase.cpp/permit_protection.cpp/steering/following.**
Réutiliser NativeEngagement scellé et les vrais captures/trajectoires. Ne pas
reconstruire un engagement depuis un candidat ou une observation Java, ni
présenter un DTO de permis comme un certificat produit par le kernel.

Définir avant code les inputs coordonnés : indices locaux strictement ordonnés,
révisions/population/frame, observation/receiptSequence réellement confirmés,
trackingError, branches/offsets/coverage et durée ; propriétaire exact de chaque
modèle/engagement/source callback/PMR pendant le borrow. Le permis est émis et
maintenu par l'hôte jusqu'au règlement physique. Les checks natifs restent seuls
juges de cohérence et séparation ; aucune coopération déduite du propriétaire
ou de la seule présence d'une politique réciproque.

Les callbacks de bounds/contingency réutilisent WorkContext, QueryContext et les
scopes expirables, crédit/scratch de l'appel, caps logiques et observation des
échecs ignorés. Préserver première cause, réentrance et Thread réels, scopes enfants
masquant le parent, destruction/publication sans callbacks au cleanup. Aucune
racine globale, trajectoire copiée ou nouveau grant/autorité par famille.
Prévoir les fenêtres de branches réellement prévues par C++ ; ne pas créer une
entrée promettant des variantes qui sont ignorées ou remplacées par défaut.

Composer les inputs complets avec les terminaux build/continue/propose/follow
concernés, dans leurs propriétaires existants. Les commandes et reçus conservent
l'écho de coordination ; UNKNOWN et permis incohérent gardent l'effet pending.
Les fermetures de snapshots après leur emprunt ne règlent pas un effet physique.
Les anciennes signatures JNI et constructeurs restent compatibles ; variantes
nouvelles additives, sans type privé de builder exposé ou transport C/FFM réutilisé.
Ne pas ajouter d'algorithme Java ni modifier les calculs natifs pour passer une fixture.

Inscrire chaque décision avant code avec contexte, coûts/quota, durée de vie,
commit/rollback, alternatives et limites ; reconsulter trois travaux primaires
indépendants : [Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr/PMR](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines RAII/interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Ils motivent le binding, pas une nouvelle politique ORCA. Reconsulter les travaux
algorithmiques correspondants si un calcul/hypothèse change. Architecture déléguée :
implémenter sans nouvelle validation étape par étape.

Décisions du lot en cours, après lecture des contrats et des trois sources ci-dessus :

- Ajouter des inputs JNI coordonnés typés, en conservant Independent et toutes
  ses signatures. Chaque engagement est copié du vrai NativeEngagement scellé ;
  les DTO hôte décrivent seulement branches et permis. Le noyau vérifie indices
  ordonnés, observations complètes, séquences, révisions, durée et couverture.
  Déduire un permis ou reconstruire un engagement depuis un candidat est exclu.
- Le convertisseur non déplaçable possède population, engagements et tableaux
  de références jusqu'au retour synchrone. Les adaptateurs de branches/fenêtres
  ont des adresses stables dans des listes PMR ; leur description est figée une
  fois et leurs bounds délèguent au callback hôte sous QueryScope expirant.
  Conversion O(P+B), espace temporaire O(P+B), pour P pairs et B branches ;
  limites explicites pairs/branches/input/callback sous le PMR et crédit du
  propriétaire. Les coûts des requêtes hôte/VM sont exclus de cette estimation.
  Une copie du graphe physique, des grants par pair ou un registre de racines
  global sont exclus ; un second passage sur des listes Java mutables est évité.
- Les callbacks empruntent le vrai WorkContext ; cap enfant sans renouvellement
  du crédit, parent masqué pendant le scope enfant, échecs de ressources ignorés
  observés et première exception hôte conservée. Les métadonnées virtuelles sont
  O(1) et ne rappellent pas Java. RAII retire toutes les références après borrow,
  y compris lors d'un refus avant publication. Aucun callback au cleanup.
- Raccorder build/continue steering d'abord, puis les autres terminaux dans les
  mêmes propriétaires. Ce lot ne clôt pas le protocole : le vrai propriétaire
  CoordinationPermitRegistration, son commit avec commande pending et son
  règlement physique restent à raccorder avant de déclarer la coopération JNI
  complète. Un DTO de permis seul ne protège aucun mouvement dans l'hôte.

Apport des sources reconsultées : Oracle impose les règles de références,
threads et exceptions ; le draft ISO fixe partage/destruction des vrais owners ;
les Core Guidelines motivent RAII, interfaces et absence de transfert implicite.
Ce sont trois travaux indépendants, sans modification d'ORCA ou de sa preuve.

Fixer les tâches exactes avant exécution dans tools/test/DEVELOPMENT.md : trois à
cinq catégories significatives, vrais engagements/modèles/receipts, callbacks et
bornes, stale/coverage/refus, quotas, captures fermées et protocole de permis.
Seulement le composant modifié et ses régressions directes, Windows puis Linux,
JDK25/-Xcheck:jni, javac -h séquentiel, rgn_java seul, builds/objets/classes réutilisés.
**Main inchangé : compiler uniquement la fixture modifiée via javac et lancer
la JVM contre classes/JAR/bibliothèque conservés ; ne pas relancer Gradle**, dont
le changement de plateforme a effectivement régénéré les headers et reconstruit
42 unités JNI pour un test seul. La synchronisation conditionnelle des headers
observée dans RFUI reste une piste de build à qualifier, pas un correctif livré.

Sources NeighborSource custom, autres terminaux, recherche/incrémental custom,
sampler indépendant, factories/DSL et retrait FFM/C restent requis en P46.
Équiper cette seule famille ne termine pas la parité publique ni le backlog 17/22.
Aucun SDK copié, archive brute, profil/exécutable natif supplémentaire ou writer
runtime implicite. Préserver steering.txt utilisateur, licences et matériaux Studio/
FlameGraph ; ne pas modifier test/integrations/foxglove.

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
