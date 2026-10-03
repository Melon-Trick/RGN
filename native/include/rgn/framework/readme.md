# Kernel technique

Le module CMake `rgn_framework` ne dépend d'aucun module métier. Les includes
résolus vers navigation, planning, monde ou Engine sont refusés, même si une
dépendance est ajoutée au registre CMake.

| Propriétaire | Contrat et consommateurs |
| --- | --- |
| `identity` | Identifiants typés et ensembles ; les noms et significations restent propres aux fonctionnalités. |
| `scheduling` (interne) | File prioritaire stable, retrait transactionnel et capacité réservée ; Engine possède admission, annulation et exécution. |
| `execution` | Vue empruntée des signaux d’annulation, composition des propriétaires et échéance monotone ; aucun observateur ou statut métier. |
| `memory` | Admission partagée, réservations RAII, allocateurs et ressources PMR ; adaptateur interne de pic admis, indépendant du domaine. Les algorithmes gardent leurs quotas et leurs décisions de repli. |
| `registry` | Handles à génération, retrait sans rebouclage et stockage transactionnel générique. Les registres typés de providers/modèles restent dans Engine. |
| `dispatch` (interne) | Table de stratégies immuable avec clés explicites ; chaque fonctionnalité possède son catalogue et ses implémentations. |
| `concurrency` (interne) | Publication de snapshots partagés et workers à durée de vie bornée ; le propriétaire gère erreurs et annulation. |
| `hashing` (interne) | Primitives de mélange d'identités ; la fonctionnalité définit les clés et leur invalidation. |

Les contrats sont des types valeurs, concepts implicites/explicites, templates
ou interfaces standard (`std::pmr::memory_resource`) selon le mécanisme. Aucun
service locator ni registre global de fonctionnalités n'est introduit.

Les namespaces C++ existants sont conservés pour la compatibilité des symboles.
Les quatre anciens headers publics mémoire/handle/identifiant réexportent les headers
canoniques ; les consommateurs internes utilisent directement `framework`.
Les anciens headers privés sont retirés.

`rgn.framework` lie uniquement le module technique et vérifie
ownership, rollback d'allocation, snapshots, workers et générations. Une unité
distincte compile les anciens points d'entrée publics. Le profil de développement
`framework` ajoute les consommateurs historiques et les contrats C/Java.

`QueryControl` conserve ses champs publics, propriétaires, observateur et ledger.
Il délègue la composition et le polling à `execution/cooperative_control.h` ;
l’adaptateur de planning traduit l’interruption technique en `PathStatus`.
La vue emprunte sans allocation ni copie de propriétaire. Les flags atomiques
peuvent changer pendant le polling ; leur collection doit rester stable et vivante.
L’ordre reste signal appelant, signaux runtime puis horloge, avec lectures relaxed.
Ce signal ne remplace pas une barrière de publication de données.
