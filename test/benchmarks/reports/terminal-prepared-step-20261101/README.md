# Préparation terminale séparée de l'application World

1er novembre 2026, ARCH-001/KIN-001 ; parent `84d60a262`.

`GroundTerminalExecution` expose maintenant `prepare`, sans argument World,
puis l'application unique de son objet `PreparedStep`. Le même propriétaire
garde la séquence, les refus et l'acquittement. L'entrée historique `step()`
compose ces deux phases ; son ancienne application n'existe plus en parallèle.
Cela rend le candidat terminal disponible pour une future composition Service,
sans appliquer de physique dans un producteur de candidats.

La préparation revalide toujours le suffixe ENTIER depuis la même capture et
sous le même ledger. Elle conserve les faits source, le certificat et la première
commande. Cette commande est copiée du callback de rejeu déjà nécessaire ; pas
de nouvelle évaluation `sequence.at`. Les getters ne font ni intégration ni
callback. `prepared` est un nouvel état privé, ajouté après les identités
existantes ; il ne satisfait pas `succeeded()` et ne contient aucun reçu d'application.

L'objet préparé est non copiable/non déplaçable et construit seulement par son
owner. Il emprunte cet exécuteur et cette tentative, qui doivent rester vivants
jusqu'à sa destruction ; aucun World ou contrôle de corps n'est retenu. Une seule
préparation peut rester active. Abandonner l'objet ou préparer une seconde fois
rend l'exécuteur terminal, sans replay, permission renouvelée ou refund. L'API
ne permet pas d'appliquer le candidat avec une autre tentative.

L'application consomme l'objet avant tout callback d'admission ou backend,
marque l'owner refusé, puis garde la porte de coordination, l'accès final à la
commande et le seul `WorldAttempt.apply` dans leur ordre. Le corps original de
l'application/acquittement est inchangé. Seul un reçu réussi et conforme au
premier état prévu réarme la séquence ; un reçu complété en échec consomme son
intervalle, une exception après effet ne promet aucun rollback World.
Une répétition d'apply retourne unavailable sans nouveau reçu ni opération.
Les faits déjà retournés restent des diagnostics, jamais une nouvelle permission.

`extraction.json` vérifie le corps d'application original, les membres retenus
de l'exécuteur, les identités anciennes et les deux sites `sequence.at` conservés.
La copie du premier contrôle ajoute O(1) valeurs/temps ; l'objet préparé utilise
O(1) pile et aucune allocation propre. Pour H commandes, le rejeu conservateur
reste O(H²), avec stockage de la séquence V et métadonnées fixes. Les coûts de
séquence, callbacks, capture/restauration, backend, allocations et libérations
restent distincts. Aucun gain CPU ou nouveau plafond numérique n'est revendiqué.

Trente-six cas par OS couvrent trois échelles, deux axes/sens et cinq catégories :
séquence complète, abandon, double préparation, source périmée et admission
(refus ou exception). Les six séquences complètes appliquent432 pas réels et
atteignent le même endpoint ordonné au repos, avec égalité exacte de chaque
premier reçu prévu et de la réponse réelle. Les autres cas n'appliquent aucun
pas de navigation ; leurs setups physiques restent réels. Le certificat seul
ne contourne ni le stamp vivant ni la permission d'application.

Trois seuls CTests passent avant/après sur Windows et Linux : branche physique,
terminal linéaire et terminal naturel. Les10 655 lignes historiques Windows et
10 877 Linux restent identiques après retrait du seul nouveau bloc ; deux CSV
CLI par OS sont identiques octet pour octet. Les anciens refus, erreurs tardives,
parcours et débits sont conservés. Les six décisions finales strictes/cognitives
et le format couvrent les trois sources sans seuil relâché. Le seul diagnostic
de fixture après reprise était un produit entier élargi implicitement vers
size_t ; le compteur attendu est maintenant typé explicitement.

Une exécution initiale a été interrompue : handles disparus, aucun processus
possédé restant, absence de résultat de build et copies de revue/assembleur
contenant des octets nuls. Ces artefacts sont conservés comme invalides, jamais
comptés comme réussites. Les trois sources ont été vérifiées contre leurs
empreintes de formatage. Seule l'unité de test a été invalidée par horodatage,
sans modifier ses octets, puis réellement recompilée dans le même arbre/outillage.
`interruption-audit.json` et `recovery-input-invalidation.json` conservent les
constats ; la sortie assembleur inutilisable est conservée compressée.

Cette extraction qualifie la séquence terminale privée. Le raccord de son candidat
au producteur Service et le parcours Service physique complet restent à faire.
Aucun mode public, modèle mutable déguisé, API/ABI C/Java/Studio ou nouvelle
garantie d'enveloppe physique continue n'est livré. Dense, actions et parités
restent ouverts ; ARCH-001/KIN-001 partiels, compteur128/222 inchangé.

Rejeu ciblé : `python -B -X utf8 tools/test/development.py --build <build-existant>
--scope lab-physics-branch --scope lab-terminal-profile
--path test/lab/tests/support/ground_terminal_execution.h
--path test/lab/tests/support/terminal_prepared_contract.h
--path test/lab/tests/physics_branch_tests.cpp`.

Scratch8MiB par plateforme, sorties closes compressées/vérifiées et archive
vérifiée avant retrait exact. Les arbres configurés sont conservés, aucun SDK,
binaire ou worktree copié. `storage.json` borne l'inventaire final Linux sans
prétendre restituer toute l'histoire de `/tmp`. `python -B verify.py` vérifie
les preuves sans compiler.
