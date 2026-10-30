# Rétention du garde headless — 30 octobre 2026

ARCH-001/PUB-001, base `78e0b401`. Périmètre : le seul garde
`editor-headless-launcher`, son propriétaire de tentative et ses consommateurs
Python directs. Aucun changement C++, ABI, mode, défaut ou budget de navigation.
Les huit cas du garde et leurs attendus sont conservés.

## Défaut reproduit et résultat

L’ancien garde crée un nouveau `contracts-*` à chaque invocation et ne le retire
jamais. Trois vrais appels avec le même binaire/entrées reproduisent sa croissance.
Le nouveau garde conserve un seul `latest.zip` dans le conteneur marqué
`<sortie choisie>/retained-contracts`, contenant les rapports, entrées, logs,
commandes, reçus par cas et résultat/exception de la tentative. Le scratch est
retiré après archivage vérifié. Les anciens `contracts-*` et `summary.json` ne
sont ni adoptés ni effacés ; une preuve historique à conserver reste à son propriétaire.

| Hôte | Ancien, après 1 / 2 / 3 appels | Nouveau, après 1 / 2 / 3 appels |
| --- | --- | --- |
| Windows | 40,533 / 81,065 / 121,596 Mo ;25/49/73 fichiers | 4,927 / 4,927 / 4,927 Mo ;2 fichiers |
| Linux | 40,525 / 81,050 / 121,575 Mo ;25/49/73 fichiers | 4,926 / 4,927 / 4,927 Mo ;2 fichiers |

Mo décimaux, fichiers logiques. Les tailles ZIP varient avec les mesures CPU ;
la borne porte sur le nombre de générations, pas sur un plafond de taille du
rapport. [Mesures exactes](metrics.json).

## Contrat, ownership et SOLID

`RetainedAttempt` est un context manager synchrone qui prête un scratch privé.
Le garde compose le port existant `campaign.evidence.archive_reports` : archivage
sans modification des sources, vérification de chaque fichier et publication
exclusive du candidat ZIP. Seul le propriétaire de tentative remplace ensuite
`latest.zip` et retire son propre chemin créé en mémoire. Il ne supprime jamais
un chemin relu depuis un fichier de réservation. Les huit scénarios restent
séparés dans `exercise` ; aucune sémantique de navigation dans le propriétaire.
Deux adaptateurs ZIP (vérificateur existant et adaptateur ZIP_STORED indépendant
de fixture) satisfont la même suite de cycle de vie.

Une réservation par mkdir exclut les concurrents. Un timeout/interruption rend
l’état des descendants incertain : scratch et réservation restent en place,
sans archivage, suppression ni allocation supplémentaire au retry. Un échec
d’archivage/retrait garde aussi la réservation pour inspection explicite. Celle-ci
n’est jamais présentée comme preuve de processus vivant. Sur échec ordinaire du
garde, la preuve est archivée avant retrait et l’exception originale remonte.
Une nouvelle invocation explicite remplace la preuve précédente, même échouée :
archiver ailleurs un diagnostic encore utile avant reprise.

Pour K invocations d’un même workload F fichiers/B octets, les générations
retenues passent de O(K) à O(1), stockage O(K*(B+F)) à O(B+F) après succès.
Pendant remplacement, ancien ZIP, scratch et candidat peuvent coexister.
Les coûts d’archivage/compression/hashing/I/O restent ceux du port existant ;
aucune amélioration CPU ou mémoire d’exécution native revendiquée. Commentaire
de complexité à l’implémentation ; seul ce commentaire a été ajouté après les
passes, avec AST strictement identique conservé dans `final-comment.json`.

## Cinq catégories de qualification

| Catégorie | Preuve ciblée |
| --- | --- |
| Cycle et rétention | Trois répétitions sous chacun des deux adaptateurs ; preuve complète vérifiée avant retrait, dernière archive remplacée sans historique supplémentaire. |
| Échec et diagnostic | Assertion originale, reçu de cas/log natif conservés ; timeout, échec d’archivage « disk full » et refus de retrait injectés, scratch/ancienne archive ou nouvelle archive vérifiée conservés selon l’étape. |
| Exclusion | Concurrents local et vrai processus Python enfant refusés ; retry d’un claim interrompu refusé avant `mkdtemp`. |
| Ownership | Conteneur étranger, entrée inconnue et alias refusés ; vrai lien Linux, vraie jonction Windows et sentinelle inchangée ; sorties historiques préservées. |
| Consommateur réel | Un seul CTest et26 tests Python par OS (10 cycle/7 archivage/9 sélection) ;3 appels anciens/3 actuels par OS, huit cas attendus chacun, binaires/entrées inchangés. |

Commande de feedback : `tools/test/development.py --scope headless-retention`
avec `--build build/Windows/editor` ou `build/Linux/editor-headless` et les seuls
`--python-test test_headless_retention.py`, `test_campaign_evidence.py`,
`test_development_scopes.py`. Les chemins déclarés portent uniquement sur les
cinq entrées modifiées de cette frontière. Les commandes et logs complets sont
conservés. CMake/Ninja existants sont repris depuis le cache ; les deux builds
répondent `no work to do`. Aucun SDK recopié ou reconstruit.

Les quatre rapports natifs complets arrivée/comfort/budget/qualité de chacune des
trois références anciennes sont comparés à la dernière archive actuelle :24
comparaisons passant, trajectoires et autres champs conservés. Seuls les champs
CPU observés `build_ms`, `build_phases_ms`, `ground_stages_ns`, `last_audit_ms`,
`last_step_ms`, `agents[*].query_ms` sont exclus. Les binaires et les entrées
scène/politique gardent leurs SHA-256 avant/après sur chaque OS. Aucun seuil
fonctionnel, qualité, timeout ou timing n’a été relâché.

## Diagnostics conservés et limites

Le test direct de l’archive conservait l’import périmé `tools.editor` : l’échec
original est retenu, ses imports sont raccordés au propriétaire relocalisé et
ses sept tests passent. Aucun autre test/campagne n’est ajouté implicitement.
Le premier feedback sandbox Windows échouait à accéder au répertoire temporaire
fourni par l’environnement ; le répertoire TMP possédé du lot résout cette
configuration. Le premier essai natif direct manquait les DLL MinGW (code3221225781) :
PATH est ensuite dérivé du compilateur déjà en cache, commun aux appels ancien/
nouveau. Ces échecs d’environnement restent archivés, jamais comptés comme passes.

Le protocole est coopératif sur système local, sans mutations extérieures dans
son conteneur. La réservation après arrêt brutal demande inspection/récupération
explicite ; aucune qualification d’arrêt de tous les descendants, disque
physiquement plein, panne électrique ou système réseau. Les erreurs de stockage
sont injectées à la frontière ; leur politique de conservation est vérifiée.
Les campagnes utilisateur et autres writers gardent leurs propres contrats.
La production de navigation ne crée aucun nouveau fichier.

[Entrées](inputs.json), [archive vérifiée](archive.json), [preuves](evidence.tar.xz),
[stockage retiré](storage.json). L’archive garde le payload intégral d’une référence
ancienne et de la dernière tentative actuelle par OS, ainsi que toutes les
commandes/inventaires/reçus des répétitions ; les enveloppes ZIP anciennes ne sont
pas conservées. Les scratchs Linux sont copiés/vérifiés puis retirés.
ARCH-001/PUB-001 restent ouverts ; compteur128/222,11 tickets actifs inchangés.
Suite : provenance attente réservée/action du corps piloté, dans un autre lot.
