# RequÃªtes spatiales â€” 21 septembre 2026

ABI 1.60, 336 fonctions et 21 familles de configuration contrÃ´lÃ©es.
Projection scalaire/par lots, navigabilitÃ© et Ã©chantillonnage dÃ©lÃ¨guent au service
C++ existant. Rayon, distance, visites, tentatives, graine et admission de scratch
traversent le binding ; aucune recherche n'est rÃ©implÃ©mentÃ©e en Java.
Sources vivantes et gÃ©nÃ©rations capturÃ©es ont des contrats distincts explicites.

| VÃ©rification | RÃ©sultat |
| --- | --- |
| Windows ARM64 Release, suite native complÃ¨te | 164/164 |
| Windows minimal | 103/103 |
| Linux ARM64 Release | 137/140 ; 3 Ã©checs conservÃ©s |
| Contrats spatiaux C/C++ Windows, minimal, Linux | passent |
| Java complet Windows/Linux et minimal Windows | passent |
| Spotless, Javadoc, layouts, paritÃ©, schÃ©ma | passent |
| clang-tidy, six unitÃ©s modifiÃ©es | aucun diagnostic |
| Initialiseur ABI et dÃ©fauts numÃ©riques | 73 candidats classÃ©s ; valeurs opÃ©rationnelles inchangÃ©es |

La campagne rejoue les anciens contrats, benchmarks fonctionnels, corpus Recast,
mondes Ã©ditÃ©s et trajets inversÃ©s. Les suites ciblÃ©es finales couvrent les
corrections d'inclusions et l'initialiseur du rÃ©sultat ; elles ne remplacent pas
les Ã©checs de la campagne complÃ¨te. Le probe avant/aprÃ¨s refuse le header 1.59
et compile avec le header 1.60. Le test d'archive dÃ©pendant de l'identifiant 77
est corrigÃ© sÃ©parÃ©ment : [preuve](../archive-identity-20260921/README.md).

## Refus et limites

WSL a bloquÃ© le thread principal du test scheduler dans `clock_nanosleep`
(attente prÃ©vue de 10 ms, test terminÃ© en 211,18 s avec compteurs invalides).
Le lanceur headless a ensuite expirÃ© ; une pile du lanceur de campagne Python
montre aussi `clock_nanosleep` alors que son enfant natif est dÃ©jÃ  zombie.
Piles et rÃ©sultats nÃ©gatifs sont conservÃ©s. Cette campagne Linux n'est pas validÃ©e
et ne rÃ©sout pas REG-002. L'attachement du dÃ©bogueur est indiquÃ© dans les preuves.
Aucun seuil ni assertion n'est relÃ¢chÃ©, aucune relance jusqu'au vert.

Le budget couvre le scratch de projection, pas les vecteurs ni caches. Un
allocateur PMR arbitraire reste une capacitÃ© C++ ; Java fournit un ledger retenu.
Les providers non-Volume sont refusÃ©s. Ã‰chantillon navigable ne signifie pas
accessible depuis une origine : connectivitÃ©, raycasts dÃ©taillÃ©s, tactique et
suivi autonome restent distinguÃ©s dans l'inventaire ARCH-001.

## Duplication

AST : 1 167 fichiers, 6 737 mÃ©thodes, 133 fichiers avec erreurs de parsing ;
aucun groupe exact substantiel en production/support. Normalisation : 45 groupes
C++ et 51 Java ; les deux nouveaux candidats concernent les factories d'ownership
et leur dÃ©lÃ©gation vers deux sources diffÃ©rentes. PMD exact : 13 groupes C++
historiques, zÃ©ro Java/support. jscpd conserve ses deux groupes d'importations
Java et son refus au seuil zÃ©ro. Ces scans ne prouvent pas zÃ©ro duplication globale.

[evidence.zip](evidence.zip) contient logs, XML, layouts/probes, audits et manifeste
SHA-256. Pas de revendication de gain de performances ; le comparatif historique
20/21 reste ouvert. [Contrat](../../../../docs/spatial_queries.md).
