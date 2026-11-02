# Tentative collective native Lab

Qualification du 2 novembre 2026, parent `d1b012982`.
ARCH-001/KIN-001 restent ouverts. Extraction des propriétaires, sans nouvelle
stratégie, API/ABI publique, valeur de défaut ou hausse de budget.

## Propriétaires

`test/lab/src/navigation/service/jolt_cohort_attempt.h` possède maintenant
`JoltServiceCohortAttempt<B,N>`, adaptateur natif Lab des deux contrats existants
`IServiceCohortPreparation` et `IServiceCohortAdmission`. Son read-set synchrone
emprunte contexte/identités/masses/agents/ordre/frame/ledger ; configuration,
carte d'actionnement, intervalle, capacité de capture et permission sont explicites.
Toutes les références et propriétaires restent exclusifs jusqu'au retour de
l'admission ; aucun callback ou span d'intentions n'est conservé entre appels.

| Contrat sémantique | Propriétaire effectif |
| --- | --- |
| Intent | Service capture les intentions géométriques et les profils natifs avant le seul préparateur collectif. |
| Candidate | L'adaptateur capture une branche fermée, ajuste via Motion, puis produit les réponses possédées ; aucune mutation de la source. |
| Certificate | Read-set et état fermés de la branche ; limites natives Motion et contrôle de toutes les réponses après ajustement d'un voisin. Ces faits ne promettent pas une physique externe arbitraire. |
| Admission | Service prépare la publication entière ; la branche revalide source, permission et travail avant le callback non levant. False ne publie ni n'applique. |
| ExecutionAuthority | Le contexte Jolt d'origine applique une fois après publication logique. Une erreur ultérieure n'annule pas cette publication et ne constitue pas un rollback physique. |

Motion garde recherche, objectif et limites ; la branche garde worker, payload,
phases, source et crédits. Le préparateur ne recopie aucun algorithme. Le dossier
`navigation/service` possède cette composition qui dépend d'Engine et de Motion ;
la nouvelle factory physique n'ajoute aucune dépendance Engine à la branche.

Le `JourneyAttempt` de fixture ne choisit plus que la configuration et la faute
de source tardive ; sa boucle de préparation et son application concurrentes
sont retirées. Le wrapper vide `SingleCohortOwner` est supprimé : ses deux
consommateurs utilisent la factory native `JoltCohortBranch::capture`. Celle-ci
partage admission/allocation/capture avec la factory existante, sans second chemin.
`CapturedScene` conserve son historique utile aux tests de replay, inchangés.

## Validation ciblée et provenance

Six seuls CTests avant/après par OS : `rgn.lab-physics-branch` et les cinq
`rgn.lab-shared-scene-{0..4}`. `tools/test/development.py` reçoit les scopes
explicites `lab-shared-scene`/`lab-physics-branch` et les chemins du plan.
Arbres configurés, commandes CMake/Ninja et racine Linux de sorties conservés.

Les **23 285 anciennes lignes par OS restent exactement identiques**, sans
normalisation ou exception, après retrait des seules trente lignes nouvelles.
Les trente arrivées Ground/soixante corps et trente Volume restent acquises ;
maxima de travail observés 1 276 et963. Les variantes de scène font varier
échelle, ordre, forme du corps et géométrie de contact, dans leurs bornes finies.

Trente nouveaux essais directs de l'adaptateur natif à un acteur, six variantes
par catégorie, complètent les parcours historiques de la même implémentation
à trois corps et un/deux/trois agents actifs. Publication contrôlée de test pour
ces trente essais ; les parcours historiques gardent la vraie publication Service.

| Catégorie | Travail cumulé | Publications / callbacks / vrais Updates |
| --- | --- | --- |
| Accepté | 7 | 1 / 1 / 1 |
| Permission refusée | 6 | 0 / 0 / 0 |
| Source périmée | 7 | 0 / 0 / 0 |
| Publication refusée | 7 | 0 / 1 / 0 |
| Application déjà consommée | 8 | 1 / 1 / 1 au total après le deuxième appel |

Chaque préparation consomme cinq crédits et une prédiction réussie ; aucune
écriture source avant admission. Une application consommée débite encore sa
tentative et conserve son refus, sans nouveau callback, Update ou grant.

La première revue signalait des dépendances indirectes, des includes devenus
inutiles et les opérations spéciales à déclarer explicitement. Diagnostics
conservés ; copies/moves déjà interdits par les interfaces rendus explicites,
imports directs corrigés, sans suppression. Les quatre consommateurs changés
repassent leurs huit revues ; les deux revues exactes de la branche inchangée
sont réutilisées, soit dix qualifications strictes/cognitives. Cinq seuls CTests
finaux par OS rejouent ce nettoyage ; le sixième inchangé garde son passage
candidat. Builds réels et hashes des cinq inputs concordent avec les formats
et revues retenus. Aucun test Java/Studio/benchmark ou campagne globale ajouté.

## Stockage et complexité

La capture utilisée dans les parcours ne retient plus l'historique attendu de
la fixture : **2 304 contre 6 912 octets** de propriétaire, sur les deux OS.
Différence 4 608 octets ; worker, payload, blocs de contrôle, pile et RSS restent
des coûts distincts. Les anciennes fixtures de replay gardent leurs 6 912 octets.
Il ne s'agit pas d'une mesure du pic mémoire global ni d'un gain CPU.

Pour B corps, N actifs et F fits : O(N+B+F×B) de boucles/copies propres,
O(N+B) de métadonnées de tentative ; recherche Motion, solveur, callbacks,
allocations/libérations et capture ont leurs coûts séparés. Le propriétaire
natif garde O(B) d'observations au lieu des O(B×R) incluant R frames attendues
inutiles dans ces parcours. Hypothèses, coûts exclus et mesure sont commentés
à l'implémentation. Aucun quota n'est remboursé en libérant la mémoire.

![Compte de travail et publication](capture.png)

Même valeur sur les six variantes de chaque catégorie et les deux OS. « Travail »
compte les crédits physiques cumulés ; « Callback » comprend l'appel retournant
false. « Déjà tenté » conserve l'unique publication/application du premier appel.

## Limites et suite

Cet adaptateur est natif Lab et utilise encore les ports privés Service. Il ne
livre pas de mode collectif public C++/C/Java/Studio. Les N agents actifs forment
le préfixe physique [0,N), avec une permutation explicite ; tous les B corps
restent dans le même solveur. Aucun support des autres sous-ensembles, actions,
formations, mutations concurrentes ou backends futurs n'est déduit de ces essais.
Qualifier ensuite les capacités composées exécutables et les frontières publiques
avant exposition ; autres constats ARCH-001/KIN-001 conservés dans le suivi.

## Preuves et rétention

`evidence.tar.xz` conserve sources, commandes, logs complets compactés, revues
initiales/finales, métriques et scripts. `archive.json` authentifie chaque fichier
logique et déduplique les octets identiques. `storage.json` décrit le scratch
possédé (budget 32 MiB) retiré après vérification ; arbres et références conservés,
aucune famille commune de rapports physiques supprimée par ce lot.

Rejeu indépendant des preuves, sans rebuild :

```powershell
python -X utf8 test/benchmarks/reports/jolt-service-cohort-owner-20261102/verify.py
```
