# Contrats d'acteurs Studio

`definition.h` contient la configuration d'un acteur. Corps, capacités et
modèle dynamique ont leurs contrats dans `body.h`, `capabilities.h` et
`dynamics.h`. Ils consomment le SDK natif ; ils ne dépendent ni du document,
ni du runner, ni de l'application graphique.

`runtime/actor_state.h` décrit l'état vivant et ses propriétaires retenus.
Le Runner orchestre ses transitions ; la timeline et la publication de frame
consomment cet état sans inclure l'orchestrateur. La capture conserve des copies
de poses et des routes partagées immuables, pas une copie de l'exécuteur.

`runtime/motion_publication.h` certifie le support puis publie un mouvement déjà
admis à travers `ILocalAvoidance` et `IPhysicalAvoidance`. Le module autonome
`rgn_editor_actor_motion` ne lie ni Runner, ni scène, ni Jolt. La politique de
réception reste celle de l'hôte Studio ; les algorithmes natifs restent derrière
leurs interfaces. Un refus de synchronisation est terminal, sans rollback promis.
Le contrat pur `selectActorPose` choisit la même position/vitesse pour le contrôle
et la publication : modèle, état d'action complet, position d'action, puis état
physique ordinaire ou intégration. Une réservation garde la commande réservée,
sans emprunter la pose du solveur réciproque. Le contrôle du support et la
publication des métadonnées restent des responsabilités distinctes ; ces valeurs
ne constituent pas une transaction de frame ni un contrat de reprise.
Le profil `editor-motion` couvre ce contrat et ses consommateurs GUI/headless.

Ce sont des contrats de données et d'ownership. Les stratégies natives gardent
leurs interfaces et leur composition ; aucune hiérarchie virtuelle parallèle
n'est ajoutée pour ces valeurs.

`check_studio_boundaries.py` refuse les dépendances directes ou transitives vers
les orchestrateurs. Le profil `editor-architecture` vérifie les captures, la
persistance et la parité GUI/headless ; `editor-actors` couvre les consommateurs
physiques et formations historiques. Les autres packages Studio restent en revue.
