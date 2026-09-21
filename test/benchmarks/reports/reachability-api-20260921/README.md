# Requêtes d'accessibilité — 21 septembre 2026

ABI 1.62 : 353 fonctions, 23 familles de configuration contrôlées. Les requêtes
spatiales retenues exposent longueurs scalaires/par lots, candidats accessibles
et échantillonnage géométrique borné des Path. Les politiques, callbacks,
observateurs et builders existants sont réutilisés.

| Vérification | Résultat |
| --- | --- |
| Windows ARM64 Release complet | 168/168 |
| Windows minimal, contrats ciblés | 4/4 |
| Linux ARM64, contrats ciblés | 6/6 |
| Java complet Windows/Linux et minimal Windows | passent |
| clang-tidy, quatre unités du port | aucun diagnostic |
| Spotless/Javadoc, layouts et parité | passent |
| Schéma et défauts numériques | inchangés, 75 candidats |

Les résultats C sont comparés exactement au service C++ : sens inversés,
générations avant/après édition, échantillonnage déterministe filtré, tableaux
ordonnés et refus de plages sans écriture. Les échantillons possédés survivent à
la mutation du Path source. Java contrôle aussi les callbacks, leur cause
d'exception, les builders et les quotas. Le probe public échoue sur le header
précédent et compile avec l'extension.

Les défauts natifs trouvés avant ce port ont leur [commit et preuves séparés](../reachability-fix-20260921/README.md).
La suite complète rejoue les contrats historiques, corpus Recast, mondes édités,
directions inversées, benchmarks fonctionnels et campagnes éditeur. Les tests
Linux ciblés ne remplacent pas les anciens refus globaux dus aux attentes ;
aucune clôture REG-002 ni amélioration comparative n'est déduite de ce lot.

Les premières compilations et assertions de la nouvelle fixture sont conservées :
accès erroné à `PathData.length` puis assertion d'identité de l'exception alors que
le contrat partagé conserve son identité comme cause. Les corrections suivent
le contrat existant sans changer sa propagation ni relâcher une ancienne assertion.

## Limites

Le service certifie une route complète selon les règles de projection natives,
pas un contact physique exact. Un résultat absent ne détaille pas la cause d'échec.
La génération aléatoire filtre ses candidats sans les remplacer. Les budgets de
recherche sont par candidat ; le scratch spatial ne borne pas ces recherches.
Les échantillons de Path sont géométriques, actions comprises. [Contrat](../../../../docs/reachability_queries.md).

AST : 1 183 fichiers, 6 879 méthodes, 134 fichiers avec erreurs de parsing ;
aucun groupe exact substantiel production/support, 45 groupes normalisés C++ et
56 Java. PMD conserve les 13 groupes C++ exacts historiques et zéro Java/support.
jscpd conserve deux groupes d'importations Java et son refus au seuil zéro.
Ces limites empêchent toute affirmation « zéro duplication globale ».

[evidence.zip](evidence.zip) contient logs, XML, audits, probe et manifestes SHA-256.
