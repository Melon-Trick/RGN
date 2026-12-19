# Profilage conservé — FlameGraph

**FlameGraph reste conservé**, avec les versions des outils dans
`analysis-tools.lock`, les bootstraps Windows/Linux et leurs contrats de sélection.
L’outillage est indépendant du runtime ; aucun téléchargement en production.

```powershell
.\tools\profiling\bootstrap_analysis_tools.ps1 -List
.\tools\profiling\bootstrap_analysis_tools.ps1 -Tool FlameGraph
```

```sh
bash tools/profiling/bootstrap_analysis_tools.sh --list
bash tools/profiling/bootstrap_analysis_tools.sh --tool FlameGraph
```

Le cache existant reste dans `tools/profiling/.cache`, sans copie supplémentaire.

Le pilote courant du suivi est `rgn.studio-following profile ground 64` ou
`rgn.studio-following profile volume 64` dans l'arbre Studio configuré. Le nombre
est obligatoire, positif et explicite ; sortie stdout seulement. Il mesure la
composition CPU réelle de Studio avec smoothing/suivi et physique hôte, sans
GPU ni oracle de clearance propre aux tests. Les commandes de collecte, trois
répétitions, ressources et limites des piles sont conservées dans
[la preuve T16d.4](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#profil-du-pipeline-suivi-et-fin-de-t16d4).
Sur le desktop, `--frames 128 --frame-profile 96` mesure le callback
réel après 32 frames d'échauffement. La sortie distingue cadence, mise à
jour, rendu CPU et soumission. [Mesures du desktop](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#desktop-frame-profile).
Les profils Debug sont des diagnostics, sans comparaison de gain Release.
Les anciennes commandes `run_flamegraphs.*` compilaient le moteur supprimé et
sont retirées. Le prochain raccord doit accepter les exécutables du nouveau
kernel ; ne pas rétablir la liste des anciens benchmarks pour le rendre vert.

FlameGraph lui-même et ses scripts restent utilisables avec une capture choisie
explicitement. Sous Linux/WSL, `perf record` capture l’exécutable sélectionné,
`perf script` exporte les piles ; les scripts `stackcollapse-perf.pl` puis
`flamegraph.pl` du checkout épinglé produisent le SVG. Voir les
[instructions officielles de FlameGraph](https://github.com/brendangregg/FlameGraph).
La disponibilité des compteurs et droits `perf` doit être vérifiée sur l’hôte.

La [référence T63](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#reference-performance-thresholds)
capture `rgn.native-regional-contracts profile ground 128` sous WSL.
Son manifeste conserve la commande et les versions. La collecte utilise
un dossier temporaire possédé, `perf record --max-size=16M` et un
plafond de taille de fichier. La résolution des symboles peut prendre
plus d'une minute sur un arbre monté depuis Windows. Le SVG et le
manifeste sont conservés sous 256 Kio, les traces brutes sont retirées.

La [capture T88](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#measured-navigation-envelope)
emploie les mêmes plafonds pour 40 processus
`rgn.studio-coordinated mixed-joint-profile`. Le manifeste indique
le binaire, la révision de FlameGraph, le nombre d'échantillons
et les poids inclusifs. Les mesures de temps répétées sont séparées.

Le futur profilage mesure aussi allocations, mémoire retenue et pic ; le kit
conserve notamment heaptrack, Tracy, Bloaty et les outils complémentaires.
Une flamme n’est pas une mesure de mémoire ou une preuve de gain de bout en bout.
Séparer instrumentation et timing comparable, avec mêmes entrées et résultats.

Le pilote natif actuel `rgn.ground-contracts profile <corpus.obj> <répétitions>`
permet une capture Ground ciblée. Il inclut chargement OBJ, construction/rebuild,
oracle de topologie et recherche commune : ne pas l'annoncer comme benchmark
runtime Release. Le lanceur `/usr/bin/perf` peut refuser le noyau WSL alors que
le binaire installé sous `/usr/lib/linux-tools-*/perf` fonctionne ; vérifier
effectivement les événements/droits avant toute installation. La capture T08
emploie `cpu-clock:u`, 199 Hz et piles DWARF ; `stackcollapse-perf.pl` conserve
les poids de période de perf, pas le nombre de lignes/samples. Étiqueter la
flamme en conséquence. Voir [les preuves et limites](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md).

Les scripts hors runtime de `tools/visualization` restent utilisables :
`render_ground_evidence.py` lit les captures géométriques,
`render_stall_observation.py` les refus observés et `render_metric_table.py` les
CSV mesurés. Consulter leur `--help` ; entrées et sorties sont explicites,
dépendances dans `tools/visualization/requirements.txt`. Ils ne simulent pas la
navigation ; conserver les données sources avec les images.
`render_ground_topology.py` lit les captures du nouveau pilote Ground ; ses
segments relient des centres de polygones et ne valident aucun mouvement physique.

Écritures uniquement en développement dans un emplacement utilisateur explicite,
avec taille/rétention bornées ; réutiliser l’outillage installé et les arbres
configurés, ne pas copier un SDK par tentative. Ne pas supprimer les entrées
ou captures non possédées. La navigation ne crée pas de profil implicitement.
Voir les [scopes ciblés](../test/DEVELOPMENT.md) et le
[ancien cahier des charges](https://github.com/Melon-Trick/RGN/blob/add744c82935bff27a5f5852b4f323439969cd96/cahier_des_charges.md).
