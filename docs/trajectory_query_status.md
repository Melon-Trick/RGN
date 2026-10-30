# Résultat typé des requêtes de segment

`TrajectoryConstraint::permitsSegment` conserve son contrat booléen : seule
une permission certifie le tube balayé complet. Un refus historique peut provenir
de la géométrie, d'un quota ou d'une limite numérique ; il ne prouve pas que le
problème de navigation est insoluble.

Le port optionnel `ClassifiedTrajectoryQueries`, dans
[`trajectory_segment_query.h`](../modules/rgn-engine/include/rgn/world/geometry/trajectory_segment_query.h),
fournit la provenance **de l'appel courant**, sans dernier statut mutable partagé.
La fonction `classifyTrajectorySegment` valide les entrées avant tout callback,
contrôle les identités retournées et adapte les anciens oracles : `true` devient
`permitted`, `false` devient `unclassifiedRefusal`. Les exceptions se propagent.

| Résultat | Signification |
| --- | --- |
| `permitted` | Certification de tout le segment balayé |
| `rejected` | Requête géométrique terminée qui refuse la certification |
| `invalidRequest` | Source ou entrées invalides |
| `budgetExceeded` | Crédit de travail ou admission mémoire refusé |
| `staleSource` | Source capturée devenue périmée |
| `cancelled` | Annulation coopérative |
| `timedOut` | Échéance absolue atteinte |
| `unclassifiedRefusal` | Ancien refus booléen ou limite sans provenance certifiée |

Un consommateur peut envisager une autre proposition après `rejected` seulement
si son propre contrat l'autorise. Les autres refus n'autorisent aucune relance
implicite. Aucun crédit, effet de callback ou délai n'est remboursé. La durée de
vie du support et la stabilité de son stamp restent des obligations du consommateur.

Ground et Volume partagent chacun leur noyau entre appels booléens et typés.
L'épuisement des avancements Volume est `budgetExceeded` ; un progrès non
représentable reste non classé. La composition Studio propage les résultats
typés du terrain et distingue ses propres contacts, annulations, quotas et
changements de génération. Son chemin booléen conserve les appels historiques.

Le port réutilise `ConcurrentTrajectoryQueries` : présence du résultat typé ne
signifie pas autorisation de travailler en parallèle. Le support peut rester
réservé au thread propriétaire. L'adaptation utilise O(1) mémoire auxiliaire et
un appel d'oracle ; coût RTTI, géométrie, allocations, callbacks et destruction
restent distincts. Aucun cache par requête ni algorithme Java n'est ajouté.

ABI C **1.133** : `RgnTrajectoryConstraint.classify_segment` est une extension
optionnelle à l'offset 48 (taille 56 en ABI 64 bits), après le préfixe ancien de
48 octets. Le préfixe obligatoire historique de 40 octets reste admis ; une
extension typée tronquée est refusée avant lecture. Le callback retourne
`SUCCESS` après une identité connue ; échec ou identité inconnue conserve la
sortie du nouvel export `rgn_navigation_constraint_classify_segment` intacte.
Les entrées géométriques invalides donnent `SUCCESS` avec `INVALID_REQUEST`,
sans callback. L'entrée de dispatch est ajoutée en fin de table.

Java expose `ClassifiedTrajectoryConstraint`, `TrajectorySegmentStatus` et
`RetainedTrajectoryConstraint.classifySegment`. Une seconde rétention conserve
le port, les propriétaires et les causes originales des exceptions hôtes.

Cette capacité ne constitue pas encore le préparateur natif multi-comportement,
la publication d'une cohorte ou la résolution des grands refus Ground.
