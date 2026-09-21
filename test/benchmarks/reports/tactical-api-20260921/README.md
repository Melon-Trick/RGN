# Tactique — 21 septembre 2026

ABI 1.63 : 360 fonctions, 25 familles de configuration contrôlées. Construction,
graphe, visibilité et classement délèguent aux services C++ existants. Les sources
et résultats sont retenus ; une génération vivante périmée refuse le classement.
Tous les champs, modes et paramètres passent par C et Java avec leurs builders.

| Vérification | Résultat |
| --- | --- |
| Windows ARM64 Release complet | 169/169, 220,24 s |
| Windows minimal ciblé | 2/2 |
| Linux ARM64 ciblé | 6/6 |
| Java complet Windows/Linux et minimal Windows | passent |
| clang-tidy, cinq unités | aucun diagnostic après annotation du test négatif |
| Spotless/Javadoc, layouts, parité, génération | passent |
| Défauts numériques | sept littéraux migrés sans changement, 68 candidats |

Comparaisons exactes au natif : géométrie et métadonnées des régions, adjacences,
visibilité activée/désactivée, trois préférences de classement, poids négatifs,
ordre des candidats, budgets, plages et sortie transactionnelle. Fermeture des
sources, mutation vivante et capture immuable sont vérifiées en C et Java.
Le probe ABI échoue avec le header précédent et compile avec le nouveau.
La suite complète conserve corpus Recast, mondes édités, sens inversés, benchmarks
fonctionnels et campagnes éditeur. Les anciens refus Linux globaux et REG-002
restent ouverts ; ce lot ne mesure aucune amélioration comparative.

Le diagnostic initial clang-tidy sur la conversion d'un enum inconnu est conservé.
Une annotation locale au seul test négatif permet de vérifier son refus public ;
aucune suppression globale ou en production n'est ajoutée.

AST : 1 195 fichiers, 6 960 méthodes, 135 fichiers avec erreurs de parsing ; aucun
groupe exact substantiel production/support. 45 groupes normalisés C++ et 57 Java.
Le nouveau groupe normalisé rapproche deux codecs de structures différentes,
avec types/champs distincts : pas de logique commune supplémentaire à extraire.
PMD conserve 13 groupes C++ exacts de production, zéro Java/support. jscpd signale
trois groupes d'importations Java (un nouveau), et refuse toujours son seuil zéro.
Ces résultats ne prouvent pas zéro duplication globale.

Les quotas natifs de régions/résultats limitent les sorties, pas tout le travail
ni le pic mémoire. La tactique ne certifie ni accessibilité ni passage corporel.
Le statut de mutation pendant construction est exposé, sans reproduction
concurrente déterministe dans ce lot. [Contrat](../../../../docs/tactical_queries.md).

[evidence.zip](evidence.zip) conserve diagnostics initiaux, résultats, audits,
probe et manifestes SHA-256 des preuves et sources.
