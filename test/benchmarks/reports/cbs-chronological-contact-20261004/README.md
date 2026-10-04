# CBS — premier contact par phases chronologiques

4 octobre 2026, référence `bd3ea969`, Linux x86_64 / Clang 22 Release, CPU.
Le retour Studio à 12 passe de **169 163 à 168 400 contrôles** (−763, −0,45 %),
avec mêmes routes, coût et mémoire de recherche. L’aller garde 719 643 contrôles.
Les huit cas à 24 restent refusés au quota : PLAN-001 et ARCH-001 restent ouverts.

## Contrat et architecture

Chaque attente initiale termine au début du mouvement de sa trajectoire.
La phase attente/attente précède les intersections mixtes ; ces intersections
ne peuvent pas avoir toutes deux une durée positive, et précèdent la phase
mouvement/mouvement. Un premier contact certifié dans une phase antérieure
permet donc d’arrêter les phases suivantes. Les premières racines continues
restent calculées par le même oracle, sans approximation ou translation.
Les délais sont non négatifs, les trajectoires monotones, les horizons retenus
compatibles avec leurs mouvements ; les intersections temporelles vides sont exclues.

`reservation_contact_phase_contract.h` définit oracle et stratégie.
`contact_phases/chronological_first.h` porte la stratégie statique ; la composition
de `ReservationTrajectoryIndex::conflict` la choisit et son overload consomme
le contrat substituable. L’adaptateur fournit les ranges et charges existants ;
feuilles exactes, bornes spatiales, stockage PMR et cache restent partagés.
Aucun callback n’est retenu ; aucune allocation de phase ni nouveau mode
C++/C/Java/Studio. L’implémentation exhaustive de test utilise le même contrat.
Complexité ciblée : stratégie **10**, adaptateur **4** ; moteur **22**,
préparation **11** conservés. Revue des consommateurs cache, bandes, témoin,
tiers/participants et capture ; ceci n’établit pas une conformité globale.

## Diagnostic conservé

Les quatre diagnostics sur la composition courante reproduisent exactement
les métriques non temporelles. Aucun départ commun positif, aucune comparaison
de réemploi entre décalages distincts : ces runs ne prouvent pas une translation
bit-à-bit des premiers contacts. Aucun cache de temps traduit n’est introduit.
Le profil des phases compte 763 visites ultérieures évitables sur le retour à 12,
3 260 / 7 739 sur les originaux à 24. Ces comptes instrumentés ne sont pas des
mesures de vitesse. Les replays de production confirment seulement les résultats
consignés ici ; aucun cas à 24 n’est résolu.

## Cinq catégories de validation

| Catégorie | Preuves retenues |
| --- | --- |
| Contrats finis / ressources | Régression rouge avant, verte après sur 36 transformations/ordres/horloges ; 20 736 cas de phases et 196 608 paires physiques, 61 056 contacts bit-à-bit ; oracle exhaustif indépendant, stratégie substituée, holds/délais/rayons/3D/zéro signé, absence d’allocation PMR et refus à chaque phase visitée |
| CBS / corpus externes | 11/11 ciblés, 18/18 élargis ; Recast, mondes édités et deux sens ; anciens tests et oracle physique de 512 catalogues conservés |
| Engine / transports | 35/35 coordination, Java FFM avec Gradle nativeTest, Javadoc et publication locale |
| Studio varié | Quatre originaux et six variantes d’ordre, transformation, corps/vitesses ; deux arrivées à 12, huit refus à 24, audits continus verts |
| Benchmarks / revue | 21 contrats historiques et 21 comparaisons contrôlées, huit paires et contrôles de référence, 546 logs ; seuils/workloads inchangés, lint strict sur deux unités, sept gardes de dépendances, RGN/Java/IDE |

Les bibliothèques sont relinkées avec les mêmes objets et options ; la finale
est exactement celle mesurée. Cette campagne ciblée ne se présente pas comme
native-all complet ni comme un gain CPU démontré du CBS. Les huit catalogues natifs gardent leurs 41 métriques stdout exactes.

![Contrôles et arrivées](comparison.png)

Bleu : arrivées vérifiées ; rouge : refus au quota ; échelle commune.
Studio garde quatre routes, 4 096 nœuds, un million de contrôles et 64 MiB.
Les originaux à 24 admettent 360/201 états et zéro arrivée. Leur budget ne
prouve pas l’impossibilité ; les variantes restent également refusées.
`physics=not_simulated` ne certifie pas les contacts hôte ; un corpus fini
ne garantit pas toutes les scènes ou tous les préfixes de budget.

Les tentatives de génération/compilation et leurs logs restent conservés :
indentation du premier pilote, concept C++20 mal contraint lors de l’intégration,
premier diagnostic arrêté et assertion de timing appelée après les dix replays
avant la mesure. L’admission finale vérifie les mêmes sources et la bibliothèque
exacte après les 21 comparaisons ; aucun refus historique n’est effacé.

Suite : essayer l’évaluation différée de la borne coûteuse sous contrat,
avec priorités stables et identités canoniques immuables, puis oracles finis,
budgets et originaux avant toute intégration. [Sources et critères](../../../../docs/cbs_scalability.md).

[Résumé](summary.json), [manifest](manifest.json), [preuves et producteurs](evidence.zip).
843 entrées, 3198871 octets, SHA-256
`5817823d6af8895c2ff4908dd2bd40d6d3820d8bbb8cad55f46c82e5770da390`. Sources, options, commandes, logs et refus
retenus ; exécutables et bibliothèques lourds exclus.
