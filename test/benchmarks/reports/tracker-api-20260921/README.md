# Tracker autonome — 21 septembre 2026

ABI 1.64 : 365 fonctions, 26 familles de configuration contrôlées. C++/C/Java
partagent le tracker natif, ses quatre paramètres, décisions, projection et reset.
Les sources vivantes/capturées sont retenues ; les callbacks de lissage de la
trajectoire sont réutilisés. [Contrat](../../../../docs/trajectory_tracking.md).

| Vérification | Résultat |
| --- | --- |
| Windows ARM64 Release complet | 170/170 |
| Windows minimal ciblé | 3/3 |
| Linux ARM64 ciblé | 6/6 |
| Java complet Windows/Linux et minimal Windows | passent |
| clang-tidy, quatre unités du port | aucun diagnostic final |
| Spotless/Javadoc, layouts, parité, génération | passent |
| Défauts | quatre paramètres migrés sans changement ; 66 candidats |

Trois anciennes lignes étaient candidates à l'audit numérique ; l'initialiseur
ABI de résultat est classifié comme état de transport (statut INVALID, zéros),
sans réglage opérationnel ajouté hors schéma.

C compare exactement les décisions, projections et endpoints au tracker C++ :
hystérésis cumulative, cible refusée répétée, édition, observation invalide,
headers transactionnels, reset et ownership. Java vérifie aussi une source
capturée après édition, la fermeture du service spatial, un espacement infime,
un quota de un, les causes d'exceptions de callbacks, la fermeture réentrante
refusée et la récupération après échec. Probe : ancien header refusé, nouveau accepté.

Le [correctif numérique précédent](../tracker-projection-20260921/README.md)
conserve son rouge/vert et sa comparaison du benchmark historique acceptée.
La suite complète rejoue corpus externes, mondes édités et campagnes éditeur.
Les anciens refus Linux globaux, LINT-002 et REG-002 ne sont pas annulés.

Les diagnostics initiaux de fixture (overload ambigu, includes directs manquants)
et Javadoc (@return absent) sont conservés avec leurs corrections.
AST : 1 205 fichiers, 7 006 méthodes, 136 fichiers avec erreurs de parsing ; aucun
groupe exact substantiel production/support, 45 groupes normalisés C++ et 60 Java.
Les nouveaux groupes normalisés sont des codecs, captures de defaults typés et
lectures de structures différentes, sans algorithme recopié. PMD : 13 groupes C++
exacts historiques de production, zéro Java/support. jscpd : les trois mêmes
groupes d'importations Java, seuil zéro toujours refusé.

Le tracker projette discrètement, peut retargeter la courbe, mais n'effectue
aucune recherche ni simulation physique. Il conserve le domaine Volume du
service autonome natif. Les MotionPlans multi-domaines restent les contrats
communs d'exécution. Une observation périmée conserve la dernière projection ;
il faut traiter le statut. Les appels et mutations sont sérialisés.

[evidence.zip](evidence.zip) conserve diagnostics, résultats, audits et manifestes SHA-256.
