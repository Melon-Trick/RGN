# Raycasts et cônes — 21 septembre 2026

ABI 1.61 : 346 fonctions C et 23 familles de configuration contrôlées.
Les sources spatiales vivantes/capturées partagent les raycasters natifs ; les
résultats possèdent leurs données, y compris les voxels qualifiés par Volume.
Builders C++/Java, rayons, parcours, quotas et troncature traversent la même ABI.

| Vérification | Résultat |
| --- | --- |
| Windows ARM64 Release, suite complète | 165/165, 166,14 s |
| Windows minimal, contrats ciblés | 4/4 |
| Linux ARM64 après redémarrage Ubuntu, contrats ciblés | 7/7 |
| Java complet Windows/Linux et minimal Windows | passent |
| Spotless/Javadoc, layouts, parité et schéma | passent |
| clang-tidy, cinq unités modifiées | aucun diagnostic |
| Défauts numériques | 75 candidats classés, valeurs opérationnelles inchangées |

Comparaisons exactes C/C++ : rayons dans les deux sens, extérieur, segment nul,
quatre rayons corporels et collecte activée/désactivée ; cônes simples/multiples,
quotas zéro/partiels, sources répétées, invalidité et plages transactionnelles.
Java vérifie aussi générations, mutations et survie des résultats après fermeture
des sources. Le test a révélé une initialisation masquée par les paramètres dans
le builder Java : échec puis correction conservés. Le probe compile avec l'ABI
1.61 et échoue sur le header précédent 1.60.

La suite Windows rejoue les contrats historiques, benchmarks fonctionnels,
corpus Recast, mondes modifiés et directions inversées. Les contrats ciblés Linux
ne remplacent pas le refus global précédent 137/140 : ses blocages d'attente et
piles restent dans le [rapport spatial](../spatial-api-20260921/README.md).
REG-002 et son comparatif historique 20/21 restent ouverts. Aucun gain mesuré
de performance n'est revendiqué et aucun seuil n'est relâché.

## Limites natives conservées

Les gaps hors des Volumes ne sont pas considérés occupés : un rayon libre n'est
pas un certificat de couverture/connectivité. Les quotas des cônes bornent les
cellules retournées, pas le travail ni le scratch d'énumération. La règle de
troncature exacte diffère entre simple et multi-Volume ; les sources répétées
restent répétées. [Contrat et exemples](../../../../docs/raycast_queries.md).

## Duplication

AST : 1 179 fichiers, 6 841 méthodes, 134 fichiers avec erreurs de parsing ;
aucun groupe exact substantiel production/support. Normalisation : 45 groupes
C++ et 56 Java ; les nouveaux candidats sont les factories de deux résultats
distincts, codecs de coordonnées/types et copie de paramètres du builder.
PMD conserve 13 groupes C++ exacts historiques, zéro Java/support. jscpd conserve
deux groupes d'importations Java et son refus au seuil zéro. Ces audits ne sont
pas une preuve d'absence globale de duplication.

[evidence.zip](evidence.zip) contient logs positifs/négatifs, XML, probes, audits
et manifestes SHA-256 des preuves et des sources du lot.
