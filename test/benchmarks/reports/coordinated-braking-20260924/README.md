# PLAN-001 — freinage collectif et reprise

24 septembre 2026, Windows ARM64 Release ; ABI 1.82, 456 fonctions, 42 configurations.
Le SDK C++/C/Java et Studio utilisent le même contrôleur pour prévoir et exécuter
un freinage sous limites d'accélération/jerk et contrainte de terrain retenue.
La reprise demande une nouvelle admission atomique. Aucune arrivée n'est déduite
du seul repos ; aucun refus ne retire l'occupation précédente.

## Validation

- Campagne finale **202/202**, profil minimal **131/131**, Java FFM réel et
  publication Gradle réussis. Les **25 contrats ciblés** après correction passent.
- Refus de trajectoires qui se croisent, freinage avec élan, même état terminal en
  prévision/exécution, refus quand la distance d'arrêt manque, reprise refusée
  conservant le freinage, puis arrivée après choix d'une route sûre.
- Studio : freinage automatique après conflit, commande manuelle, attente au-delà
  du premier horizon, maintien de l'occupation, reprise et audit des corps.
- Recast dungeon : **26/32 arrivées**, dont **22 freinages puis reprises** en
  mouvement, mondes initiaux/édités et deux directions. Quatre routes finissent
  avant le déclenchement ; six routes auparavant indisponibles restent des refus.
- Préfixes C 1.80/1.81 acceptés ; extensions tronquées et flags inconnus refusés.
  Getter/setter du contrôleur, prévision et récupération exercés par Java FFM.
- **19 unités C++** contrôlées par clang-tidy ; garde de parité et défauts générés
  acceptés. Audit AST : 1 392 fichiers, 8 072 méthodes ; aucune méthode substantielle
  de production exactement dupliquée dans le périmètre analysé. Les 157 fichiers
  avec erreurs de parse restent signalés. jscpd reste refusé sur les quatre clones
  historiques d'imports Java : aucune affirmation de zéro duplication global.
- Les 21 contrats de benchmark passent dans CTest. Comparaison temporelle bornée
  Engine/suivi/trajectoire acceptée contre `441c3faa`, contrôles et seuils inchangés.
  `diagnostic_passed` décrit ces trois mesures ; elles ne sont pas une campagne
  temporelle globale et ne clôturent pas REG-002.

La première campagne complète a échoué sur quatre contrats : mauvais minimum de
taille C sur deux factories existantes, macro d'initialisation déplacée par erreur,
exports manquants. Les corrections et la campagne finale sont conservées avec
les échecs. Le premier Javadoc refusait les paramètres des constructeurs de
compatibilité ; la documentation corrigée est ensuite passée avec `-Werror`.

`validation.tar.xz` conserve logs, JUnit, audits et rapports Studio complets ;
`provenance.json`, `corpus.json`, `timings.json` et l'image résument les preuves.

## Limites

Les actions, modèles dynamiques et mutations de terrain demandent encore leurs
adaptateurs. Un arrêt sûr ne résout pas le conflit de route : reprise temporelle,
replanification et arbitrage restent à intégrer. Les réservations utilisent des
sphères englobantes. Le lot ne clôt ni PLAN-001, ni les consommateurs incrémentaux,
flow fields, formations/CBS, ni le GPU.
