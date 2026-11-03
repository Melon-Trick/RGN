# Admission des headings nominaux — 3 novembre 2026

Parent : `21c566125c9a455546a861d65a8d8f578eb404d6`. Lot ARCH-001/KIN-001/REG-002.

## Défaut et propriétaire

Le rejeu Studio stopping édité/allant refusait sa commande au pas471. Le même
refus existait avec les sources antérieures, conservées dans la [preuve de
publication de formation](../studio-formation-publication-20261103/README.md). Les probes actuels reproduisent ce refus sur Windows
et Linux : contrôleur/source/observation valides, intention géométrique valide,
enveloppe V/A/J et intégration représentable admises, segments nominal et freinage
refusés par le support. Le snapshot Ground complet refuse aussi le segment avec
les limites du contrôleur. Ce n'est donc pas une justification pour élargir le
corridor, la tolérance ou les quotas.

La vitesse précédente était exactement la préférence du contrôleur, mais son
heading sortait du support sur la distance de preview configurée. Le test
`velocity != observed.preferred` dans `IntentStep::needsRecovery` excluait ce cas.
Un pas instantané admissible ne prouve pas une continuation : le jerk borné peut
retenir une composante latérale jusqu'à un état sans pas suivant exécutable.

Le même propriétaire vérifie désormais chaque heading proposé avant le choix
réactif/prévision. Aucun nouveau moteur, stratégie, fallback Studio ou mode de
freinage permanent. Préparation, prévision physique, refus typés, revalidation et
publication atomique gardent leurs propriétaires. Le preview reste un trigger,
jamais un certificat suffisant de continuation ou une garantie d'arrivée générale.
Le coût supplémentaire est au plus une requête de support par contrôleur visité,
O(n) requêtes/O(1) mémoire auxiliaire, hors oracle et prévision bornée.

## Qualification retenue

- Contre-épreuve native rouge sur les deux OS : préférence inchangée et petit
  mouvement latéral dans un oracle en bande. Ancienne condition réellement
  restaurée/recompilée, échec sur l'assertion de preview nominal.
- Matrice finale : 18 parcours nominaux et18 historiques corrigés,
  trois bases × trois échelles × deux stratégies, jusqu'au repos terminal réel.
- Six seuls CTests par OS : physical-intents, intent-preparation,
  intent-forecast-replacement, prepared-avoidance-api et les deux rejeux Studio.
- Studio : deux stratégies × Ground/Volume × original/édité × aller/retour,
  soit16 parcours par OS, égalité de chaque frame synchrone/asynchrone.
- Les rapports de succès omettent les traces JSON redondantes ; les comparaisons
  frame par frame et assertions d'arrivée restent dans le test. Le code privé
  des probes et son include CMake temporaire ne sont pas livrés.

Revue stricte des trois unités passée. Production et tests de continuation/Studio
respectent le seuil cognitif ; `partialRequestedChangesRequireForecast`52 reste
identique octet pour octet au parent sous LINT-002. Aucun défaut/budget/schema/ABI
augmenté. Les deux premiers trajets stopping historiques changent :2489→2412 et
2548→2552 pas,190592→201712 et192601→196077 pas prévus, même pic14512 octets.
Ces écarts sont conservés, aucun gain CPU annoncé. Aucun gate de performance,
nouveau corpus Recast ou rejeu Java complet n'est revendiqué.

## Preuves et stockage

Les sources/commandes/logs, refus originaux, probes, revue, comparaisons et captures
compactes sont conservés dans une archive unique authentifiée. Les arbres
CMake/outils existants sont réutilisés, sans copie de SDK/exécutable de référence.
L'estimation initiale de scratch8MiB a été dépassée puis corrigée explicitement à
32MiB pour cette preuve de développement ; quota de sorties du composant32MiB,
aucun quota runtime modifié. Après vérification,33 sorties Windows/16 569 180 octets et21 146 115 octets de
scratch sont retirés, arbres/références conservés. Le premier garde Linux refusait
le nom préfixé `rgn-` ; les deux échecs sont conservés. Après correction du nom
exact, sorties et scratch Linux sont observés absents ; les compteurs de la
première boucle n'ont pas été conservés et aucun volume Linux récupéré n'est
revendiqué. L'archive commune conserve tous les JSON natifs byte-for-byte, en
retirant leurs enveloppes LZMA individuelles redondantes :12 763 408→2 462 772 octets.
La capture est produite par `tools/visualization/render_metric_table.py`, à partir
du CSV authentifié, puis inspectée. Aucun fichier de simulation supplémentaire,
aucune nouvelle copie de SDK, aucun gain CPU ou contraction du VHD revendiqués.

Ce lot ne ferme ni ARCH-001/PLAN-001, ni les capacités physiques/parités encore
ouvertes. Le compteur global128/222 reste inchangé. Suite : qualifier le nouveau cas nominal
et ses refus de budget dans les ports C/Java avec le corpus partagé ; aucun
algorithme ne doit être recopié dans le binding.

[Authentification](verify.py), [qualification](qualification.json), [métriques](metrics.csv), [rétention](storage.json).

![Rejeux Studio natifs](capture.png)
