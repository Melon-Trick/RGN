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
Les anciennes commandes `run_flamegraphs.*` compilaient le moteur supprimé et
sont retirées. Le prochain raccord doit accepter les exécutables du nouveau
kernel ; ne pas rétablir la liste des anciens benchmarks pour le rendre vert.

FlameGraph lui-même et ses scripts restent utilisables avec une capture choisie
explicitement. Sous Linux/WSL, `perf record` capture l’exécutable sélectionné,
`perf script` exporte les piles ; les scripts `stackcollapse-perf.pl` puis
`flamegraph.pl` du checkout épinglé produisent le SVG. Voir les
[instructions officielles de FlameGraph](https://github.com/brendangregg/FlameGraph).
La disponibilité des compteurs et droits `perf` doit être vérifiée sur l’hôte.

Le futur profilage mesure aussi allocations, mémoire retenue et pic ; le kit
conserve notamment heaptrack, Tracy, Bloaty et les outils complémentaires.
Une flamme n’est pas une mesure de mémoire ou une preuve de gain de bout en bout.
Séparer instrumentation et timing comparable, avec mêmes entrées et résultats.

Les scripts hors runtime de `tools/visualization` restent utilisables :
`render_ground_evidence.py` lit les captures géométriques,
`render_stall_observation.py` les refus observés et `render_metric_table.py` les
CSV mesurés. Consulter leur `--help` ; entrées et sorties sont explicites,
dépendances dans `tools/visualization/requirements.txt`. Ils ne simulent pas la
navigation ; conserver les données sources avec les images.

Écritures uniquement en développement dans un emplacement utilisateur explicite,
avec taille/rétention bornées ; réutiliser l’outillage installé et les arbres
configurés, ne pas copier un SDK par tentative. Ne pas supprimer les entrées
ou captures non possédées. La navigation ne crée pas de profil implicitement.
Voir les [scopes ciblés](../test/DEVELOPMENT.md) et le
[cahier des charges](../../cahier_des_charges.md).
