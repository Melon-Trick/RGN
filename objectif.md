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

#### Étape active — registration physique des permis et terminaux coordonnés JNI

Les [inputs coordonnés et alternatives hôtes](docs/architecture.md#jni-coordinated-inputs)
composent désormais les vrais engagements et vérifications continues dans
build/continue steering ; [preuves et limites](docs/build.md#jni-coordinated-inputs)
sont archivées. Leur DTO de permis ne protège aucun mouvement à lui seul.
Conserver les frontières du [comparatif RFUI](docs/architecture.md#rfui-binding-comparison) :
produit C++ autonome, binding technique et services applicatifs distincts.
Ne pas recopier le journal des lots précédents dans ce fichier.

**Prochaine action concrète : raccorder le vrai CoordinationPermitRegistration
aux commandes pending des propriétaires JNI existants.** Lire le contrat et son
implémentation, puis les consumers permit_protection.cpp et execution::View.
Définir avant code ownership, caps, crédit, rollback/publication et règlement.
Offre/commit/révocation, état/deadline, correspondance, endpoint et interruption
vérifiée doivent déléguer à l'objet C++ non déplaçable. L'hôte vérifie ses peers
et appelle commit dans la même transaction que le premier effet, après les
checks faillibles. Offrir un permis ne vérifie pas ces preuves à sa place.

La sélection d'effet doit emprunter la vraie commande pending par clé
execution/sequence, via NativeOwner/readPeer sous Call, sans pointeur C/FFM ou
commande reconstruite depuis un DTO. Factoriser cette lecture pour les vrais
owners plan/session/steering ; une implémentation Java arbitraire de Owner ne
peut pas devenir une autorité native. Ne retenir ni source d'autorité, ni grant,
ni root/borrow global dans la registration. La propriété appartient au Thread
Java réel, y compris virtuel ; l'ancien std::thread::id appartient au transport
C, pas au contrat natif CoordinationPermitRegistration.

La fermeture refuse un état offert ou physiquement protégé. UNKNOWN, reçu avec
mauvais permis, révocation après commit et publication Java échouée ne libèrent
pas l'effet. Appeler complete au vrai endpoint observé qui nomme encore son
owner, dans la transaction physique avant libération ; aucun endpoint fabriqué
depuis le candidat pour satisfaire cette précondition. L'interruption doit
régler le vrai pending INTERRUPT et son reçu APPLIED avec tous les échos corrects.
Les snapshots et callbacks de branches peuvent fermer après borrow, mais l'hôte
maintient les programmes admis jusqu'au règlement physique.

Composer ensuite les inputs coordonnés complets avec propose/follow et autres
terminaux concernés dans les mêmes propriétaires, sans copie de trajectoire ou
nouvelle autorité. Conserver scopes/caps/grants/causes communs, refus natifs et
signatures/constructeurs existants ; variantes JNI additives, JNI2/C25.
Aucun algorithme Java, appel au transport C/FFM ou calcul du kernel changé pour
faire passer une fixture. Ne pas annoncer une coopération complète avant ce
protocole et ses consumers réellement raccordés.

Inscrire chaque décision avant code : contexte, coûts/quotas, durée de vie,
commit/rollback, alternatives, limites et trois travaux primaires indépendants
reconsultés : [Oracle JNI design](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html),
[draft ISO shared_ptr](https://eel.is/c++draft/util.smartptr.shared),
[C++ Core Guidelines RAII/interfaces](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-raii).
Ils motivent le binding, pas une politique ORCA. Reconsulter les travaux
algorithmiques si un calcul/hypothèse change. Architecture déléguée, sans nouvelle
validation étape par étape.

Fixer les tâches exactes avant exécution dans tools/test/DEVELOPMENT.md : trois à
cinq catégories significatives, vrais pending/modèles/receipts, ouverture/commit,
révocation/UNKNOWN, endpoint/interruption observés, refus et quotas/lifetimes.
Seulement le composant modifié et ses régressions directes, Windows puis Linux,
JDK25/-Xcheck:jni, javac -h séquentiel, rgn_java seul ; arbres/classes réutilisés.
Attendre la fin confirmée de la liaison avant tout chargement de la bibliothèque.
**Main inchangé : compiler uniquement les fixtures modifiées via javac/JVM directs ;
ne pas relancer Gradle.** Les headers réémis après un changement de plateforme
recompilent inutilement des unités JNI ; l'écriture conditionnelle RFUI reste
une piste de build à implémenter/qualifier, pas un correctif livré.

Sources NeighborSource custom, recherche/incrémental custom, sampler indépendant,
factories/DSL et retrait FFM/C restent requis en P46. Équiper cette famille ne
termine pas la parité publique ou le backlog 17/22. Aucun SDK copié, archive brute,
profil/exécutable natif supplémentaire ou writer runtime implicite. Préserver
steering.txt utilisateur, licences et matériaux Studio/FlameGraph ; ne pas modifier
test/integrations/foxglove.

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
