# Kernel technique

Le module CMake `bts_framework` ne dépend d'aucun module métier. Les includes
résolus vers navigation, planning, monde ou Engine sont refusés, même si une
dépendance est ajoutée au registre CMake.

| Propriétaire | Contrat et consommateurs |
| --- | --- |
| `memory` | Admission partagée, réservations RAII, allocateurs et ressources PMR. Les algorithmes gardent leurs quotas et leurs décisions de repli. |
| `registry` | Handles à génération, retrait sans rebouclage et stockage transactionnel générique. Les registres typés de providers/modèles restent dans Engine. |
| `dispatch` (interne) | Table de stratégies immuable avec clés explicites ; chaque fonctionnalité possède son catalogue et ses implémentations. |
| `concurrency` (interne) | Publication de snapshots partagés et workers à durée de vie bornée ; le propriétaire gère erreurs et annulation. |
| `hashing` (interne) | Primitives de mélange d'identités ; la fonctionnalité définit les clés et leur invalidation. |

Les contrats sont des types valeurs, concepts implicites/explicites, templates
ou interfaces standard (`std::pmr::memory_resource`) selon le mécanisme. Aucun
service locator ni registre global de fonctionnalités n'est introduit.

Les namespaces C++ existants sont conservés pour la compatibilité des symboles.
Les trois anciens headers publics mémoire/handle réexportent les headers
canoniques ; les consommateurs internes utilisent directement `framework`.
Les anciens headers privés sont retirés.

`beyond-the-stars.framework` lie uniquement le module technique et vérifie
ownership, rollback d'allocation, snapshots, workers et générations. Une unité
distincte compile les anciens points d'entrée publics. Le profil de développement
`framework` ajoute les consommateurs historiques et les contrats C/Java.

Cette première extraction ne déplace pas aveuglément `QueryControl` et ses
observateurs métier. La file générique de priorité et les identifiants typés
restent encore à extraire de leurs packages historiques.
