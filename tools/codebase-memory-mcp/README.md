# Codebase Memory — copie de travail locale

[Dépôt upstream](https://github.com/DeusData/codebase-memory-mcp), licence MIT.
Version épinglée : `v0.10.8`, commit `46ae198fc11cda80e817acbc5f5908d7c2de7032`.

`source/` est un vrai clone Git modifiable, sur `codex/beyond-the-stars`, avec le
remote `upstream`. Le projet principal versionne l'installation reproductible et
ses empreintes ; le clone, ses objets Git, les exécutables et les caches restent
locaux et ignorés. Aucun fork distant n'est créé. Les licences upstream et tierces
restent dans le clone et accompagnent le binaire.

## Installation

Depuis la racine du projet, avec Python 3 et Git :

```sh
python3 tools/codebase-memory-mcp/setup.py
```

Sous Windows ARM64, `python tools/codebase-memory-mcp/setup.py --platform linux-arm64`
prépare le binaire destiné à WSL. Linux x86-64 est également disponible. Le script
vérifie le commit source et le SHA-256 de l'archive avant extraction. Une nouvelle
exécution préserve la branche et les modifications du clone ; elle refuse un
binaire différent déjà présent. Elle n'installe pas de configuration globale de
client, de hooks ou de mise à jour automatique.

## Utilisation sous Linux / WSL

```sh
bash tools/codebase-memory-mcp/run.sh --version
bash tools/codebase-memory-mcp/run.sh cli --progress index_repository --repo-path .
bash tools/codebase-memory-mcp/run.sh cli list_projects
```

Reprendre le nom exact retourné par `list_projects` pour les recherches :

```sh
bash tools/codebase-memory-mcp/run.sh cli search_graph \
  --project mnt-c-Users-vriegert-v-BeyondTheStars \
  --name-pattern NavigationTrajectoryTracker --format json
```

Depuis PowerShell 7, `./tools/codebase-memory-mcp/run.ps1` transmet les mêmes
arguments et le flux MCP à Ubuntu. `BTS_CBM_WSL_DISTRO` et `BTS_CBM_WSL_USER`
permettent de choisir la distribution et l'utilisateur. La validation de cette
machine utilise `$env:BTS_CBM_WSL_USER = 'root'`, comme les tests natifs WSL.

Sans argument, `run.sh` ou `run.ps1` lance le serveur MCP sur stdin/stdout. Un
client Windows peut aussi lancer directement `wsl.exe` avec les arguments :

```json
["-d", "Ubuntu", "-u", "root", "--cd", "C:/Users/vriegert/v/BeyondTheStars/tools/codebase-memory-mcp", "--", "bash", "./run.sh"]
```

Adapter le chemin et l'utilisateur sur une autre machine. Le serveur a été testé
via le protocole MCP ; son enregistrement dans les paramètres d'un client reste
une opération distincte.

## Stockage et périmètre

Le cache persistant est `${XDG_CACHE_HOME:-$HOME/.cache}/beyond-the-stars-codebase-memory`
dans Linux, soit `/root/.cache/beyond-the-stars-codebase-memory` pour les essais
effectués ici. Il occupait environ 200 Mio après le premier index complet.
`CBM_CACHE_DIR` permet de le déplacer vers un autre emplacement privé Linux.
Le volume Windows `/mnt/c` ne satisfait pas les contrôles de permissions de CBM.

Le lanceur fixe la racine indexable au dépôt et utilise quatre workers par défaut
(`CBM_WORKERS` surchargeable). `.cbmignore` écarte le clone de l'outil et le SDK
Rerun ; les exclusions Git s'appliquent aussi. Les tests du projet restent indexés.
Rejouer `index_repository` pour rafraîchir explicitement le graphe après édition.

## Validation réelle et limites

Le 9 septembre 2026, le binaire publié ARM64 a indexé BeyondTheStars en 105,335 s :
52 615 nœuds et 231 960 relations. Ce temps inclut le démarrage du service temporaire
et ne constitue pas un benchmark répété. L'outil rapporte 1 090 fichiers avec
analyse partielle, zéro fichier sauté pour échec et 129 fichiers exclus par règle.

Le test ci-dessous échange de vraies requêtes JSON-RPC : initialisation, liste des
outils, recherche de `NavigationTrajectoryTracker::update`, couverture du fichier,
trace d'appels et lecture de la correction présente dans le code. Il exige aussi
que la régression historique `retargetCache` figure parmi les appelants.

```sh
python3 tools/codebase-memory-mcp/smoke_test.py \
  --project mnt-c-Users-vriegert-v-BeyondTheStars
```

Sous Windows, utiliser `python` dans un environnement disposant de PowerShell 7.
Le test a passé avec le lanceur Windows/WSL et directement sous Linux. Sa sortie
JSON et stderr sont enregistrés dans `.cache/` par défaut, ou avec `--report`.
[Résumé conservé](validation.json).

Le graphe n'est pas une preuve d'exhaustivité : même le tracker, déclaré sans
problème de couverture enregistré, possède des relations heuristiques incorrectes
(`std::min` associé à `BtsAabb::min`) et omet l'appel réel depuis
`MovementController::maintainTrajectory`. Demander `include_evidence`, vérifier
`check_index_coverage`, puis confirmer dans les sources avec `rg` et la lecture
du code. Les résultats négatifs et les listes d'appelants demandent cette vérification.

## Modifier le fork

Éditer et committer dans `source/`. Pour conserver des adaptations avec le projet,
exporter les commits utiles en patches versionnés à côté de ce README ; une simple
modification dans le clone ignoré ne sera pas partagée par un commit BeyondTheStars.

Le point d'entrée de compilation upstream est `source/scripts/build.sh` et son
binaire standard est `source/build/c/codebase-memory-mcp`. Après compilation,
pointer `BTS_CBM_BINARY` sur son chemin absolu pour l'utiliser avec nos lanceurs.
Fermer les sessions CBM en cours avant de changer de build : upstream impose un
même exécutable et un même cache aux processus coordonnés. La validation de ce lot
porte sur le binaire publié, pas sur une recompilation des 162 grammaires.
