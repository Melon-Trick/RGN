# Retour Python limité aux fichiers du composant

Le runner n’offrait que la découverte Python globale. `--python-test FILENAME`,
répétable avec un scope Python explicite, admet désormais des noms exacts de
fichiers existants sous `tools/test`, sans chemin, doublon ou wildcard.
La sélection est inscrite dans `python_tests`, puis dans un stage par module.
Les autres scopes demandés gardent leurs contrôles ; `tools` seul conserve la
suite globale pour les campagnes explicitement demandées.

Le worker charge directement le module choisi depuis son répertoire propriétaire,
avec les sorties et le contrat unittest ordinaires. Un pattern exact passé à la
découverte récursive ne suffisait pas : celle-ci importe aussi des packages voisins
et peut rencontrer le même basename. Les scopes/fichiers sont admis avant toute
lecture Git ; un scope incompatible ne peut plus déclencher un inventaire global.
Un échec arrête la sélection, sans retry ni repli vers une autre suite.
Une sortie sans compte unittest ou avec zéro cas reste un refus.

Base : `e27024c2c5c72fc3102a191a6eef1a6892860ca4`.
[Source et empreintes LF](qualification.json), [guide](../../../../tools/test/DEVELOPMENT.md).
La règle du dépôt rappelle maintenant l’option pour les validations Python ciblées.

## Cinq catégories de preuves

1. **Admission.** Noms exacts et ordre conservés ; doublons, chemins, wildcards,
   nom absent/casse différente et nouvelle ligne refusés. Scopes automatiques,
   implicites ou sans Python refusés avant création d’un rapport. La régression
   impose aussi l’absence de tout appel à l’inventaire Git pour un scope refusé.
2. **Périmètre réel.** Sonde standard unittest sur un petit arbre possédé : la
   découverte récursive échoue sur le hook d’un package étranger ; le worker
   exact passe le seul cas choisi. Le test permanent contient aussi un doublon
   de basename étranger. Les rouges et commandes sont conservés.
3. **Ordre, refus et compatibilité.** Stages dans l’ordre demandé, pas de découverte
   globale en mode ciblé, refus de suite vide/sortie sans compte, arrêt après le
   premier échec. La découverte globale antérieure reste vérifiée séparément.
   Le compteur unittest inclut ses skips éventuels : ceux-ci restent visibles
   dans les logs et ne qualifient pas les comportements ignorés.
4. **Consommateurs directs.** Trois fichiers seulement par OS : `test_development.py`
   **22**, `test_development_scopes.py` **9**, `test_development_inventory.py` **6**,
   soit **37 cas sélectionnés par OS**, dont neuf nouveaux contrats du runner.
   La sonde CLI du nouveau contrat appelle aussi son consommateur d’inventaire,
   sans build. Les commandes, sélections et stages sont retenus ; aucun test
   Native, Java, Studio, benchmark ou garde CMake global exécuté pour ce lot.
5. **Diagnostic et ressources.** Refus CLI initial de l’option conservé. Le premier
   essai Windows est inconclusif sur le répertoire temporaire du sandbox ; le
   propriétaire temporaire final est explicitement sous `build/`. Un essai Linux
   intermédiaire montre le scope `docs` suivi d’un `git diff --name-only ... HEAD --`
   global : sous-arbre précis identifié puis arrêté volontairement avant correction.
   Tous ses PID sont ensuite absents ; sa sortie interrompue n’est pas un passage.
   Le wrapper conserve/vérifie ses preuves puis retire son `/tmp` dans le même
   processus. Pas de SDK, source de production ou arbre CMake copié par essai.

## Architecture et limites

Le même compositeur de scopes reste propriétaire de la sélection. L’admission
de noms porte le contrat de données ; `python_steps` orchestre le contrat existant
`Report.run(name, command, timeout) → texte`, vérifié avec double de rapport et
rapport réel. `Report` reste l’unique propriétaire de l’exécution, de l’erreur et
des faits de stages ; aucun second runner natif ou algorithme de navigation.
Le worker ne change ni le cwd ni l’environnement du processus enfant ; le choix
CMake de la boucle existante reste inchangé. Pas de nouveau fichier de mécanisme
ou cache persistant. L’ancien bloc inline est remplacé par ce propriétaire partagé.

La validation préalable évite l’inventaire de G chemins pour une commande rejetée.
Pour D entrées de répertoire, P noms et longueur maximale L, le coût CPU attendu
est O((D+P²)·L), mémoire auxiliaire O(D·L+P), plus P sondages de fichiers ; coûts
du compositeur, latence des fichiers, subprocess et destruction séparés. Commentaire
au point d’admission ; aucun gain CPU robuste ou asymptotique global revendiqué.

Cette sélection ne résout ni les479,3s de configuration CMake observées dans le
[lot physique](../ground-compact-body-20261029/README.md), ni tout coût Git/WSL.
Suite : mesurer les phases du garde des includes avec ces seuls fichiers de tests,
préserver les contrôles de propriété et la fraîcheur des symlinks. Aucun changement
d’algorithme, ABI, défaut ou budget de navigation. REG-002/ARCH-001 et les cases
globales restent ouverts ; **remaining128/222**,94 cases ouvertes, inchangé.

## Vérification et stockage

`python test/benchmarks/reports/scoped-python-tests-20261029/verify.py --check-source`
relit les manifestes, sources, commandes,37 cas par OS et refus ; ne relance aucun
test. Archive : **21 568 octets,47 fichiers,147 591 octets bruts**.
[storage.json](storage.json) décrit les112 320 octets Windows logiques retirés
après comparaison de chaque fichier ; [cleanup.json](cleanup.json) confirme le
retrait. Les références physiques/historiques actives restent intactes.
