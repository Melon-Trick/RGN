# Propriétaire synchrone du replan collectif Engine

Qualification bornée du **22 octobre 2026**, ARCH-001/PLAN-001, depuis `982124e3`.
**77 contrats par OS**, FFM/publication, revue Clang appariée, Memcheck ciblé,
dix cas de callbacks et **50 rapports historiques concordants par OS**. ABI
**1.138**, configuration et comportements conservés. Aucun ticket clos.

`ServicePlanning::replanReservations` possédait dans un seul corps les candidats,
playbacks actuels/proposés, prévisions, callbacks de contrôle, attribution des
refus et installation. `ReservationReplanPreparation`, privé dans le même fichier,
possède maintenant ces éléments pendant le même appel synchrone sérialisé.
Non copiable/non déplaçable, il emprunte service, table, requêtes, configuration,
stratégie et résultat. La durée de vie des callbacks/spans est explicitée sur
le port existant `ReservationAdmissionStrategy` ; aucun nouveau type public.

| Contrat | Propriétaire/frontière conservés |
| --- | --- |
| Intent | Requêtes, observations, configurations et permissions empruntées sous le propriétaire de session existant. |
| Candidate | Remplacements, contrôleurs/playbacks, prévisions ordinaires et de trafic possédés et stables après réservation des capacités. Aucun candidat installé pendant la préparation. |
| Certificate | Contrôle externe des générations, puis interruption, puis provenance des routes proposées et des routes courantes lorsque le comparateur est présent. Les vérifications physiques restent natives. |
| Admission | Stratégie injectée existante ou `recoverMotionReservationsChecked` ; acceptation signifie publication effectuée, refus terminal sans installation. |
| ExecutionAuthority | Installation seulement après admission acceptée et succès ; publication des identifiants de nouvelles requêtes après installation du groupe. Aucune intégration physique supplémentaire. |

Les étapes nommées séparent stockage, préparation par membre, prévisions de
trafic, interruption, validation, admission et installation. Les données de
prévisions sont détruites avant les remplacements/playbacks qu'elles empruntent.
L'ordre de réservation des capacités et celui des membres restent inchangés.
L'ancien corps monolithique est remplacé, aucun fichier de production ajouté.

Deux distinctions sont conservées : les entrées tenues sans contrôleur préparé
sont ignorées par l'interruption/revalidation de ce replan ; le catalogue a sa
propre portée. Une admission non acceptée retourne avant l'attribution finale
`invalidAgent` : le `failedAgent` fourni par la stratégie n'est pas écrasé.
Le contrôle externe des générations précède toujours celui de l'annulation.

## Cinq catégories validées

1. **Architecture et ownership.** Douze étapes Clang22/clang-tidy avant/après
   production et tests passent. Entrée cognitive **78 → 3**, unités extraites
   **≤12** ; nouveaux helpers de tests≤7. Un propriétaire local implémente le
   contrat synchrone existant, avec substitution native/stratégie injectée ;
   aucune seconde architecture ou nouveau mécanisme de recherche.
2. **Refus et ordre des callbacks.** Cinq cas dans les deux directions,
   **dix cas permanents**, passent déjà avant l'extraction : membre tenu avec
   signal annulé, attribution fournie conservée malgré interruption d'un autre
   index, génération externe prioritaire, source modifiée après prévision et
   publication native déléguée. Requêtes/destinations et tous les nœuds des
   horaires publiés restent identiques lors des refus. Une source devenue
   périmée ne rend pas l'ancien parcours exécutable par cette conservation.
3. **Publication et transfert.** Le callback de stratégie délègue la vraie
   publication native ; les identifiants vivants restent anciens dans ce
   callback après publication, puis changent ensemble après son retour accepté.
   Les deux parcours Volume édités atteignent leurs buts en **205 frames**
   chacun. Replays complets des deux OS identiques au test Windows avant
   extraction, hors le seul champ CPU `replan_ms`. CSV candidats retenus,
   sans prétendre une comparaison de CSV avant/après non conservée.
4. **Ressources et consommateurs historiques.** Memcheck du test enrichi et de
   ses anciens parcours termine sans erreur : **233 633 allocations libérées**,
   zéro octet retenu en sortie. **50 rapports Studio par OS**
   conservent tous leurs faits hors neuf champs CPU : configurations, mémoire,
   trajectoires, refus et arrivées. Les grands refus restent des refus.
5. **Ports et régression élargie.** **77 contrats par OS** via les scopes
   `arrival-subregions`, `coordination-variants`, `cbs-bounds`, `coordination`,
   `formations`, `query-execution` ; actions/dynamiques et trafic composite,
   formations, sources périmées et requêtes hors CBS inclus. Gradle
   check/nativeTest/build/verifyPublication passe par plateforme ; aucun
   transport C/Java, identité, défaut ou schéma modifié.

Le nouveau contrôle du port interne utilise les mêmes déclarations privées et
un include de cible CMake explicite ; le même corps de test passe avant/après.
Les includes propriétaires ont été complétés sans changement de scénario.

## Preuves et vérification

```text
python test/benchmarks/reports/collective-replan-owner-20261022/verify.py --current
```

`qualification.json` indexe `evidence.zip` par SHA-256 : campagne native ciblée
avant extraction, source de référence, campagnes officielles/logs/XML, revue,
replays, mémoire, scripts et quatre sources maintenues. Les scripts supposent
les outils et builds locaux de leurs commandes.

Les rapports Studio complets se reconstruisent sans perte de contenu JSON sur
l'[archive du contrat partagé](../catalog-member-contract-20261022/README.md),
référencée par empreinte, avec la totalité de leur télémétrie CPU actuelle.
Les empreintes canoniques sont vérifiées ; le formatage textuel brut n'est pas
reconstructible. Les neuf noms CPU exclus sont explicités dans les comparaisons.

## Limites et suite

Aucune optimisation algorithmique, amélioration CPU/RSS ou identité de la trace
globale d'allocations annoncée. Les callbacks capturent désormais le propriétaire
stable par pointeur ; leur wrapper `std::function` peut utiliser son stockage
interne différemment. Les quotas et frontières d'erreur existants restent ceux
des contrats ; aucune limite globale de travail entre opérations n'est introduite.

Prochaine tranche : séparer la capture d'intention/observation et la publication
des destinations dans `navigation_engine_reservations.cpp`, derrière son port
d'admission existant. Conserver la boucle d'alternatives de formation, ses
permissions et crédits, sans retry implicite ni mutation avant publication.
Les parcours individuel/dense/perturbé généralisés, le contexte entre opérations
et l'acquittement physique hôte restent à qualifier. ARCH-001/PLAN-001 et les
neuf grands refus Ground restent ouverts ; le lot fonctionnel ABI1.139 reste séparé.
