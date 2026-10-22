# Propriétaire de tentative et publication du trafic réservé

Qualification bornée ARCH-001/PLAN-001 du **22 octobre 2026**, depuis `347158f1`.
`ReservedTrafficAttempt`, privé dans le même fichier Engine, possède maintenant
la capture de trafic, les bindings/requêtes et la séparation entre tentative et
remplacement. Le corps précédent est remplacé ; aucun fichier de production,
type public, mode, algorithme, configuration ou changement ABI **1.138** ajouté.

| Contrat | Propriétaire conservé |
| --- | --- |
| Intent | Observations/configurations empruntées ; capture ordonnée des bindings et réglages sous `operationMutex`, source de trafic immuable possédée. |
| Candidate | Requêtes privées du contexte ; `ServicePlanning` conserve la préparation des routes, contrôleurs et prévisions. |
| Certificate | Comparaison native des horaires actuels/proposés sous la même capture, contrôles physiques et revalidation de provenance natifs. |
| Admission | Port existant `ServicePlanning::reconsiderReservations`, sans nouvelle stratégie ni publication de mouvement dans le contexte de capture. |
| ExecutionAuthority | `switched`, dernière position et présence d'observation mis à jour uniquement après remplacement publié/installé ; aucun corps avancé ou acquittement hôte ajouté. |

Une capture complète précède tout enregistrement des horloges de tentative.
L'enregistrement précède l'admission et reste consommé sur refus/exception : c'est
un fait de tentative, pas une autorisation de mouvement. Tables, identités,
révisions, temps, intervalle/cooldown et dernière commutation gardent leurs critères.
L'ordre de réservation des vecteurs et leur destruction avant la capture reste
inchangé. Inputs/callbacks synchrones ne s'échappent pas et ne réentrent pas sous
le verrou. Exceptions de mémoire/autres gardent leurs traductions d'origine.

## Cinq catégories

1. **Architecture.** Douze étapes appariées Clang22/clang-tidy production/tests
   passent. Entrée cognitive **28→5**, étapes extraites **≤6**. Le port natif et
   les politiques de requête conservent leurs interfaces existantes, y compris
   comparaison directe/composition Engine et prévisions pilotées/composites.
2. **Horloge de tentative.** Deux nouveaux contrôles dans quatre scénarios,
   **huit assertions** passent avant/après : un dernier binding invalide ne
   publie aucun préfixe d'horloge ; après correction l'admission reste possible.
   Un candidat refusé conserve l'horloge et un nouvel appel au même temps diffère.
3. **Parcours complets.** Deux et64 acteurs, dans les deux directions : sorties
   complètes strictement identiques au test avant extraction, **132 arrivées**,
   champ `steps=196` dans les quatre parcours. Identités, horaires et sweeps
   corporels sont vérifiés. Les64 agents occupent des couches distinctes ; ces
   cas ne qualifient pas à eux seuls une foule densément couplée.
4. **Mémoire.** Memcheck intégral, sans suppression : **zéro erreur/fuite**,
   **11 930 305 allocations libérées**,1 222 733 836 octets alloués au total,
   zéro octet retenu à la sortie. Le total alloué n'est ni un pic mémoire ni le
   ledger simultané. Le premier essai atteint sa durée d'analyse300s et reste
   **inconclusif** ; la même suite complète, isolée, termine avec une limite
   d'analyse900s. Aucun test supprimé, seuil fonctionnel/CPU, budget de navigation
   ou instrument Memcheck affaibli ; aucun gain mémoire/CPU revendiqué.
5. **Consommateurs.** **78 contrats par OS**, Java/FFM/publication et cinquante
   rapports Studio complets par OS concordants hors neuf noms CPU. Prévisions
   pilotées/composites, sources, interruptions, formations et requêtes hors CBS
   restent dans cette sélection ; aucun transport Java/C ni schéma modifié.

Le grand scénario historique de test garde sa complexité héritée29→30 après
l'assertion composée supplémentaire ; il n'est pas présenté comme une fonction
entièrement restructurée. Les unités de production extraites restent bornées.

## Vérification

```text
python test/benchmarks/reports/reserved-traffic-owner-20261022/verify.py --current
```

Le manifeste SHA-256 indexe l'archive : code avant, campagnes officielles/logs/XML,
revue, sorties complètes, mémoire et timeout initial, scripts, deux sources
maintenues. Les rapports Studio sont reconstruits sans perte de contenu JSON
depuis l'[archive du contrat partagé](../catalog-member-contract-20261022/README.md),
avec empreinte et télémétrie CPU complète ; le formatage brut n'est pas conservé.
Les scripts nécessitent les builds et outils indiqués dans leurs commandes.

La migration reste prioritaire et ouverte : consolider/qualifier le contexte de
tentative cumulé déjà présent dans cohorte native et transfert Studio, les
capacités composées exécutables et les parcours individuel/dense/perturbé avec
autorisation/application/acquittement hôte. Aucun grant global implicite, physique
externe atomique, clôture des neuf grands refus Ground ou des huit optimums CBS.
