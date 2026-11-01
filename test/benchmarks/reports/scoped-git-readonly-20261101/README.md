# Git de validation en lecture sans rafraîchissement de l'index

1er novembre 2026, REG-002/ARCH-001 ; parent `9e4f4b278`.

La référence Linux du prochain lot natif a terminé en320,43s, dont80,28s de build
et0,75s de tests. La différence entre durée totale et étapes affichées laisse
239,07s de préparation. Pendant cette phase, le Git d'inventaire limité à deux
fichiers natifs possédait `.git/index.lock` et lisait une archive Studio hors
liste. Le processus a terminé naturellement ; la tentative d'interruption
ultérieure a trouvé son PID absent, aucun signal envoyé. Les deux CTests de
référence passent ; aucune source C++ n'est modifiée dans ce lot.

Le constructeur partagé de commandes impose `diff.autoRefreshIndex=false` pour
l'inventaire et le contrôle de whitespace uniquement. Ce réglage est documenté
par [Git](https://git-scm.com/docs/git-config). Il n'écrit aucune configuration
du dépôt ou de l'utilisateur et ne modifie pas la sélection des tests, les
pathspecs littéraux, délais, refus ou propagations d'exception.

Une désactivation seule ne suffit pas : `--name-only` signale alors des fichiers
dont seul le stat diffère. Les régressions des deux OS ont refusé ce faux positif.
L'inventaire utilise donc `--numstat --no-renames -z` pour comparer le contenu,
puis retient seulement le chemin après les deux compteurs. Les données binaires
et les chemins avec tabulation/newline sont conservés ; aucun patch retenu.
Le format et ses délimiteurs sont définis dans la [documentation Git diff](https://git-scm.com/docs/git-diff).
Les deux côtés des renommages restent des chemins distincts, comme avant.

Le témoin rouge Windows force des écarts de stat sans changer les contenus :
l'ancien inventaire réécrit l'index, en portée déclarée comme globale. Après
correction, le même test exige l'égalité binaire de l'index ; un véritable
changement puis une erreur de whitespace restent détectés. Les premières
phases rejetées, y compris le faux positif `name-only`, sont conservées.
Les échecs initiaux de préparation du script de référence (CRLF) sont aussi
documentés dans son propriétaire, sans lancement de build/test lors de cet échec.

Huit tests d'inventaire et22 régressions directes du runner passent par OS, dans
les deux seuls fichiers Python explicitement sélectionnés. Ils couvrent portée,
noms littéraux/binaire, suppressions/renommages/untracked, stat-only/index,
whitespace, timeouts, sélection et arrêt après erreur. Aucun test Native,Java,
Studio ou benchmark supplémentaire n'est lancé pour cette correction. Deux
sondes du vrai runner, en scope `docs`, ne font qu'inventaire/diff/révision sur
les deux chemins initiaux :1,23s Windows/1,51s Linux et index intact. Aucun
comparatif CPU contrôlé ni gain de navigation déduit de ces mesures uniques.

Pour R entrées, Git conserve sa lecture O(R) de l'index et ses métadonnées.
L'ancien refresh optionnel pouvait en plus hacher U octets hors périmètre ;
cette opération disparaît. Git doit maintenant établir le numstat du contenu
sélectionné, y compris pour les vraies modifications textuelles. Les coûts de
diff/attributs/I/O/allocations lui restent propres. Le coût Python pour C chemins
et B octets de métadonnées/noms reste O(B+C log C) comparaisons à longueur
variable et O(B+C) mémoire ; détails au helper. Pas de cache, retry, défaut
numérique augmenté ou garantie de temps total O(F) pour F fichiers sélectionnés.

Le cadre Intent/Candidate/Certificate/Admission/ExecutionAuthority de navigation
reste inchangé. L'extraction du producteur de candidat hors admission réservée,
puis sa composition Engine, reste la prochaine action ARCH-001/KIN-001. Les
références Native sont conservées sous leur propriétaire actif ; aucun SDK,
binaire ou worktree recopié. Scratch du lot borné8MiB, archive SHA-256 vérifiée
avant retrait exact ; `storage.json` borne l'inventaire final Linux.128/222 reste
inchangé, les tickets globaux sont ouverts.

Rejeu ciblé : `python -B -X utf8 tools/test/development.py --scope tools
--python-test test_development_inventory.py --python-test test_development.py
--path tools/test/development_inventory.py --path tools/test/test_development_inventory.py`.
`python -B verify.py` vérifie les preuves retenues sans relancer les tests.
