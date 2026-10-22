# Composition partagée des contrôles d'interruption

Qualification bornée du **22 octobre 2026**, ARCH-001/PLAN-001, depuis `cd761469`.
**77 contrats par OS**, Java/FFM/publication, dix-huit étapes de revue appariée,
Memcheck ciblé et **50 rapports historiques concordants par OS**. ABI **1.138**
conservée. Aucun ticket clos ni nouveau comportement public livré.

L'audit du contexte de tentative retrouve sept copies de la même transmission
d'échéance et de signaux entre requêtes, groupes et préparations privées. Elles
utilisent maintenant `query_detail::inheritQueryInterruption` dans le header
interne existant `planning/core/query_interruption.h`, sans nouveau fichier de
production ni type public. Le helper suit un contrat de transformation de données
synchrone ; les propriétaires existants gardent commandes, événements et autorité.

| Consommateur | Frontière conservée |
| --- | --- |
| Remplacement Engine | Contrôle de groupe vers requête individuelle avant préparation. Le fallback de ledger reste ensuite dans son propriétaire. |
| Formation Engine | Contrôles des requêtes vers le contrôle de l'affectation. |
| Trafic réservé Engine | Contrôles individuels vers la comparaison collective. |
| Catalogue Studio | Contrôles des acteurs vers le groupe, puis du groupe vers chaque requête privée. |
| Trafic réservé Studio | Contrôles des définitions vers la comparaison collective. |
| Placement d'arrivée Studio | Contrôles des acteurs vers la préparation des sous-régions. |

Le contrôle conserve l'échéance absolue la plus proche, puis retient le signal
primaire source et ses signaux runtime dans l'ordre d'insertion, sans doublons
supplémentaires ni transfert du signal primaire cible. Aucun polling, lecture
d'horloge, callback ou renouvellement de tentative. Une exception d'allocation
propage après l'échéance et le préfixe retenu, comme les anciennes instructions.
L'auto-composition reste valide. La mutation des collections est sérialisée ;
seules les valeurs atomiques des flags peuvent changer en concurrence.

Pour s slots source et t slots cibles, la déduplication linéaire existante garde
un coût O((s+1)·(t+s+1)), O(1) espace local et jusqu'à O(s+1) entrées retenues
supplémentaires, hors allocation/reclamation du vecteur. Contrat détaillé au code ;
aucune optimisation asymptotique, CPU ou RSS revendiquée.

## Portées du contexte de tentative

| Élément | Propriétaire et garantie effective |
| --- | --- |
| Annulation/échéance | `QueryControl` possède les signaux ; la composition commune transmet les obligations. Les contrôles de préparation/admission existants traduisent les refus. |
| Observer | Reste celui du contrôle cible ; aucun transfert ni appel pendant la composition. |
| Ledger mémoire | Reste celui du contrôle cible, même s'il est absent. Les règles métier de fallback/admission restent dans les propriétaires et ne sont pas fusionnées avec l'interruption. |
| Quotas de travail | Les plafonds des requêtes/CBS gardent leurs unités et portées existantes. Ni compteur global entre appels, ni crédit remboursé lors d'un refus ou d'une libération n'est introduit. |
| Provenances et autorité | `ServicePlanning::Work`, remplacements, contextes privés Engine/Studio, table et exécuteurs existants ; aucune source/certification ou publication déplacée dans le helper. |

Le workspace de publication de cohorte préadmet puis concatène ses slots de
signaux sous un contrat distinct, sans déduplication linéaire par insertion.
Le scheduler ajoute aussi son contrôle propre selon son contrat. Ces chemins
ne sont pas remplacés par une opération aux coûts/portées différents.

## Cinq catégories de validation

1. **Échéances et refus.** Neuf combinaisons min/époque/max : minimum conservé,
   source inchangée. Chaque signal caller/runtime provoque `cancelled` avant un
   délai expiré ; après remise à faux, `timedOut` reste observable.
2. **Identités et durée de vie.** Slots nuls et doublons source, ordre retenu,
   composition répétée et avec soi-même ; le signal survit à son parent puis
   expire après libération du dernier propriétaire cible. Memcheck sur le test
   complet de politiques/query et ses cas C ABI/Ground/Volume/Surface : zéro erreur.
3. **Quotas et observateurs.** Ledgers distincts chargés à5/7 octets et plafond
   de recherche13 conservés ; cible vide toujours sans ledger/observer. Aucun
   observer invoqué ou transféré. Pas d'injection dédiée de `bad_alloc` dans ce
   lot ; la séquence des opérations pouvant lever reste vérifiée à la source.
4. **Architecture et consommateurs.** **18 étapes Clang22/clang-tidy** avant/après
   sur remplacement Engine, catalogue Studio et tests de politiques. Helper
   cognitif1, nouveaux contrats4/3/2/1. Les six corps consommateurs correspondent
   exactement aux sept substitutions après exclusion des includes/formatage,
   avec littéraux préservés ; sources avant/après retenues. Les orchestrateurs
   hérités hors de ce changement ne sont pas déclarés conformes par cette revue.
5. **Parcours et ports.** **77 contrats par OS** via les scopes composés
   `arrival-subregions`, `coordination-variants`, `cbs-bounds`, `coordination`,
   `formations`, `query-execution` : remplacements/refus, trafic réservé,
   actions/dynamiques, formations, multi-domaines, politiques de recherche,
   arrivées Ground et consommateurs Studio. Gradle check/nativeTest/build/
   verifyPublication passe par plateforme. **50 rapports Studio par OS** gardent
   leurs faits hors neuf champs CPU ; les grands refus restent des refus.

## Preuves et vérification

```text
python test/benchmarks/reports/query-interruption-composition-20261022/verify.py --current
```

`qualification.json` indexe par SHA-256 les artefacts de `evidence.zip` : retours
officiels/logs/XML, revue, substitutions exactes, mémoire, scripts et huit sources
maintenues. Les scripts supposent les outils/builds locaux de leurs commandes.
Les rapports Studio complets se reconstruisent sans perte de contenu JSON depuis
l'[archive du contrat partagé](../catalog-member-contract-20261022/README.md),
référencée par empreinte, et les overlays de télémétrie CPU actuelle. Empreintes
canoniques des objets complets vérifiées ; le formatage textuel brut n'est pas
reconstructible. Les neuf noms CPU exclus sont explicités dans les comparaisons.

## Limites et prochaine action

Cette brique clarifie l'héritage des interruptions ; elle ne réalise pas à elle
seule un contexte global entre navigation initiale et remplacement. Poursuivre
la séparation des provenances, contrôles de validation et durée de vie des callbacks
dans `ServicePlanning::replanReservations`, en conservant ses conditions d'admission.
Le grant de travail entre opérations, les parcours individuel/dense/perturbé
généralisés et l'acquittement physique externe restent ouverts. Les neuf grands
refus Ground et ARCH-001/PLAN-001 restent ouverts ; aucun changement du lot
fonctionnel ABI1.139 conservé séparément.
