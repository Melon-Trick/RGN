# Transport C : retrouver une responsabilité

Les sources de ce dossier adaptent les contrats natifs à l'ABI C. Les headers
privés suivent les mêmes souspackages dans
[`modules/rgn-engine/internal/rgn/ffi`](../../internal/rgn/ffi).
Le contrat public reste [`native_api.h`](../../include/rgn/native_api.h).

| Souspackage | Responsabilité |
| --- | --- |
| `abi` | Version, dispatch, tailles des structures C et handle de budget |
| `framework/ownership` | Emprunt et rétention des handles/callbacks ; headers privés |
| `framework/transport` | Copie bornée ou vue readonly à stride validé des tableaux C ; headers privés |
| `framework/execution` | Adaptation des contrôles d'exécution et budgets |
| `engine` | Engine, événements, observation et registres |
| `agents` | Navigator, suivi, replanification et mouvement piloté |
| `queries` | Fournisseurs, requêtes, résultats et politiques |
| `world` | Géométrie, inspection, raycast et requêtes spatiales |
| `world/ground`, `world/streaming`, `world/persistence`, `world/topology` | Adaptateurs de terrain, résidence, archives et topologie |
| `motion`, `motion/actions`, `motion/avoidance` | Plans, modèles, actions et avoidance |
| `coordination`, `coordination/formations` | Trafic, propositions géométriques d'arrivée/guidage stationnaire, réservations, CBS/MAPF et formations |
| `planning` | Services incrémentaux et backend de calcul |

Ajouter un adaptateur dans la famille propriétaire. Garder les helpers métier
avec cette famille ; réserver `framework` aux mécanismes communs du transport.
La logique de navigation appartient aux contrats natifs, jamais au binding.
CMake refuse les nouveaux `.cpp` ou `.h` directement à la racine de `ffi`.

`engine/native_api_engine_regions.cpp` partage `publishGroundRegion` entre création
et remplacement monolithique ABI 1.140. Conversions et propriété des triangles
restent communes ; seul Engine prépare/publie le provider. Le transport Java
partage aussi ses allocations confinées entre les deux commandes. Pour T triangles,
la conversion reste O(T) en temps et mémoire temporaire ; aucun gain ou budget
mémoire transversal n'est déduit de cette extraction. Le remplacement refuse
les régions stream/périmées et les bornes modifiées sans publier de préfixe.

`agents/native_api_driven_receipt.cpp` encode seulement les faits du producteur
natif dans le reçu séparé ABI1.141. Les anciens résultats imbriqués et champs
réservés restent inchangés. Les entrées pilotées anciennes/nouvelles partagent
les mêmes propriétaires ; stockage valide vidé avant validation/callbacks,
aucun pointeur de sortie retenu ni nouvelle autorité physique.
`abi/native_api_driven_dispatch.cpp` assemble les onze anciens ports pilotés
et trois nouveaux ; le dispatch central conserve version et copie bornée.
[Contrats, refus et qualification](../../../../test/benchmarks/reports/driven-receipt-abi-20261030/README.md).

`abi/native_api_provider_dispatch.cpp` assemble les ports publics des services
fournisseurs, estimations et contraintes retenues. Son contrat privé n'importe
que l'ABI publique ; le dispatch principal garde version et copie bornée de la
table. `queries/native_api_provider_services.cpp` transporte aussi le résultat
typé des segments (ABI 1.133), sans interpréter un ancien refus booléen comme une
collision. Le port natif et ses limites sont dans
[`trajectory_query_status.md`](../../../../docs/trajectory_query_status.md).

`agents/native_api_movement_policy.cpp` transporte aussi le mode de prévision
ordinaire. Son champ ABI 1.132 commence après le préfixe complet 1.131 ; le padding
ancien n'est jamais interprété comme une configuration. Le convertisseur refuse
une extension tronquée ou une identité inconnue et délègue la validation au
contrat natif ; les algorithmes restent dans `motion/control/prediction`.

`motion/native_api_movement_preparation.cpp` transporte la préparation ordonnée
ABI 1.134 : propriétaire de diagnostics/prévision et export d'un contrôleur initial
indépendant. Les identités empruntées passent au même point d'entrée natif que
C++, sans copie de l'algorithme. Le transport possède ses handles, le noyau admet
les charges et conserve tous les quotas entre essais.

`motion/native_api_movement_continuation.cpp` transporte la continuation possédée
ABI 1.136 des occupations déjà publiées : capture, frame entière, état et révocation.
Les lecteurs synchrones alimentent directement le propriétaire natif admis, sans
vecteur intermédiaire non admis. Aucun choix de départ, intégrateur, rollback ou
certificat n'est recopié dans le transport. Voir le
[contrat de continuation](../../../../docs/movement_continuation.md).

`coordination/native_api_stationary_ground.cpp` transporte aussi le choix de
visibilité ABI 1.135. Son champ optionnel commence après le préfixe 1.130 complet
de 56 octets ; les anciennes allocations n'ont pas à contenir la nouvelle queue.
Le défaut omis vient du schéma, sans lecture du padding ou d'un champ partiel.
Les capacités et les algorithmes restent dans `motion/control/guidance` ; aucun
fallback de backend ou remboursement de quota n'est introduit par le transport.

`coordination/native_api_stationary_cohort.cpp` transporte la capture collective
ABI 1.137 : emprunts C synchrones, tableaux de conversion admis, propriétaire natif
et copies bulk sans préfixe partiel. Le port de composition
`abi/stationary_cohort_dispatch.h` ne dépend que des types ABI publics ; le dispatch
central garde la copie/version des anciens préfixes. Le handle de candidat réutilise
le propriétaire `RgnPreparedMovement` partagé par `motion`, sans second algorithme
ni représentation concurrente. Voir le [contrat de cohorte](../../../../docs/stationary_cohort_preparation.md).

`framework/transport` possède le contrat d'erreur par thread et l'admission des
préfixes de structures. Les helpers d'ownership et de copie l'utilisent sans
inclure les handles métier. Le test `ffi-transport` vérifie cette fondation sans
lier Engine ou la bibliothèque native agrégée ; CMake garde cette frontière.

Les handles opaques sont définis dans leurs familles (`volume_handles.h`,
`engine_handles.h`, `motion_handles.h`, etc.) ; les conversions ont des contrats
distincts. Inclure directement la famille dont on accède aux membres. Le header
global `native_api_internal.h` est retiré et CMake refuse sa réintroduction.
Le transport de version/dispatch ne peut pas importer les détails des fonctionnalités.
Le framework FFI n'est pas une fondation utilisable par le moteur : les couches
natives ne doivent pas dépendre de leur adaptateur C.
