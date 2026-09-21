# Navigateur autonome — 21 septembre 2026

ABI 1.65 : 381 fonctions, 27 familles de configuration. Le port C/Java délègue
au navigateur natif : itinéraires, poursuite, regard, arrêt, annulation, événements,
recalcul après édition et limites. [Contrat](../../../../docs/autonomous_navigation.md).

| Vérification | Résultat |
| --- | --- |
| Windows ARM64 Release complet | 171/171 |
| Windows minimal ciblé | 3/3 |
| Linux ARM64 ciblé | 7/7 |
| Java complet Windows/Linux et minimal Windows | passent |
| clang-tidy, sept unités | aucun diagnostic final |
| Spotless/Javadoc, layouts, parité, génération | passent |
| Défauts | sept paramètres migrés sans changement ; 63 candidats |

Le test C compare frames, identités et événements au navigateur C++ ; Java rejoue
les itinéraires, cibles mobiles, modificateurs, éditions, budgets, fermeture des
handles de services pendant une recherche et échec d'un callback sur worker.
L'admission asynchrone ne transforme pas une course du worker en exception Java
synchrone. Les services restent possédés et les événements drainés indépendants.
Probe compilée : ancien header ABI 1.64 refusé, nouveau accepté.

AST : 1 218 fichiers, 7 112 méthodes, 137 fichiers avec erreurs de parsing ; aucun
groupe exact substantiel production/support, 45 groupes normalisés C++ et 60 Java,
inchangés. PMD : 13 groupes exacts C++ historiques, zéro Java/support. jscpd : trois
groupes d'importations Java, seuil zéro refusé. Aucun certificat global de zéro
duplication n'est déduit de ces scans.

Le corpus externe et les campagnes éditeur font partie de la suite complète.
Les anciens refus Linux globaux, LINT-002 et REG-002 restent conservés. Pas de
nouvel algorithme ni revendication de gain de performance ; les limites propres
au service Volume et aux compteurs natifs sont documentées dans le contrat.
Les diagnostics initiaux d'includes manquants restent dans l'archive.

[evidence.zip](evidence.zip) conserve résultats, audits et manifestes SHA-256.
