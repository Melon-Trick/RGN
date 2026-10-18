# Transport C : retrouver une responsabilité

Les sources de ce dossier adaptent les contrats natifs à l'ABI C. Les headers
privés suivent les mêmes souspackages dans
[`native/internal/rgn/ffi`](../../internal/rgn/ffi).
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
