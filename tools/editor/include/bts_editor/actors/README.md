# Contrats d'acteurs Studio

`definition.h` contient la configuration d'un acteur. Corps, capacités et
modèle dynamique ont leurs contrats dans `body.h`, `capabilities.h` et
`dynamics.h`. Ils consomment le SDK natif ; ils ne dépendent ni du document,
ni du runner, ni de l'application graphique.

`runtime/actor_state.h` décrit l'état vivant et ses propriétaires retenus.
Le Runner orchestre ses transitions ; la timeline et la publication de frame
consomment cet état sans inclure l'orchestrateur. La capture conserve des copies
de poses et des routes partagées immuables, pas une copie de l'exécuteur.

Ce sont des contrats de données et d'ownership. Les stratégies natives gardent
leurs interfaces et leur composition ; aucune hiérarchie virtuelle parallèle
n'est ajoutée pour ces valeurs.

`check_studio_boundaries.py` refuse les dépendances directes ou transitives vers
les orchestrateurs. Le profil `editor-architecture` vérifie les captures, la
persistance et la parité GUI/headless ; `editor-actors` couvre les consommateurs
physiques et formations historiques. Les autres packages Studio restent en revue.
