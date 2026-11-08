# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T113 — Raccorder l'itinéraire régional aux bindings C et Java

### Contexte et exigences

U07 et U08 demandent une navigation très longue distance à
mémoire bornée. Le [noyau régional](docs/kernel.md#regional-route-topology)
sépare déjà le choix abstrait des ports du détail physique.
Les [fenêtres natives](docs/kernel.md#regional-movement-window)
limitent les données détaillées à la zone nécessaire. Le binding
Java ne propose encore aucun contrat d'itinéraire régional.

### P01 — Transporter la topologie et détailler une étape à la demande

Identifier la frontière C commune au registre de recherche,
aux consultations d'ancres et au chargement borné d'une fenêtre.
La topologie hôte doit préserver les IDs d'état et d'action,
les ports parallèles, le coût abstrait et la révision. Les
données physiques restent détaillées par le builder natif
avec les mêmes contrôles que les plans locaux. Charger toute
la géométrie au début ferait dépendre le pic de la distance.
Reconstruire la recherche en Java dédoublerait les quotas et
le traitement de la fraîcheur. Un guide abstrait ne suffit
pas à autoriser le corps ou confirmer son arrivée.
[Botea, Müller et Schaeffer, HPA*](https://webdocs.cs.ualberta.ca/~mmueller/ps/hpastar.pdf) ·
[Dellin et Srinivasa, recherche et évaluations coûteuses](https://arxiv.org/abs/1603.03490) ·
[OpenJDK, génération des bindings](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### Critères de fin

1. C et Java peuvent rechercher et lire un itinéraire de
   ports sous révision et plafonds explicites, avec A* ou
   Dijkstra dans le registre existant.
2. Le raffinement charge le détail de l'étape sélectionnée,
   respecte ses bornes et produit un plan physique sous le
   propriétaire natif. Les ports concurrents et les refus
   de couverture, de fraîcheur et de quota sont distincts.
3. Qualifier un itinéraire de plusieurs régions avec mémoire
   de détail bornée, ainsi que l'exécution et le reçu observé
   d'une étape. Distinguer la fin d'une étape du but global.
4. Rejouer les contrats directs et documenter le périmètre
   de parité et les limites du premier raccord régional.

### Prochaine action

Tracer `RegionalRouteTopology`, `resolveRegionalStep` et le
chargement des fenêtres. Comparer les callbacks de recherche
du binding existant à la frontière régionale et préciser
les durées de vie, quotas et retours de refus avant de coder.
