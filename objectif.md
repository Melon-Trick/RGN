# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T19a : référence très longue distance sous quotas

### Contexte et exigences

Le cahier des charges demande la navigation sur de très longues distances
avec des budgets explicites et peu de mémoire. [D83](docs/studio.md#studio-mixed-journey)
et [D84](docs/studio.md#studio-mixed-resume) qualifient les parcours mixtes
locaux et la reprise. Les origines translatées qualifient le repère, tandis
que les parcours existants couvrent des distances courtes. La prochaine
tranche doit mesurer les vrais coûts d'une route qui traverse un grand monde
et déterminer le premier point d'extension du noyau commun.

### Travail et critères de fin

1. Auditer le coût de construction, les états, les propositions, le contrôle
   physique et la rétention du chemin dans Ground et Volume. Séparer la
   géométrie partagée, les allocations par requête et les sorties de preuve.
2. Construire un corpus déterministe Ground et Volume avec une distance
   réelle croissante, des détours, des points de raccord mesurables et un
   oracle indépendant du résultat. Conserver la densité locale, la précision
   et les unités déclarées pour interpréter les coûts. Mesurer crédits,
   états, mémoire résidente et pic par étape, avec temps de référence
   répétables et profil FlameGraph opté si le coût le justifie.
3. Mesurer les ruptures de couverture et les limites de travail/mémoire
   séparément d'une absence de chemin. Comparer ensuite un graphe monolithique,
   des tuiles reliées par ports et une recherche hiérarchique avec raffinement
   physique. Documenter le compromis sur les résultats et une cible réaliste
   pour l'implémentation suivante, sans présumer d'une stratégie gagnante.
4. Qualifier trois à cinq catégories et les régressions directes sous Windows,
   Linux et ASan/UBSan. Garder les données du corpus déterministes et les
   traces optées bornées dans les arbres de développement existants.

### Sources à confronter

[Botea, Müller et Schaeffer, HPA*](https://webdocs.cs.ualberta.ca/~mmueller/ps/hpastar.pdf),
[Detour, représentation d'un maillage tuilé](https://recastnav.com/DetourNavMesh_8h_source.html),
[Museth, volumes creux hiérarchiques VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).

### Prochaine action

Inventorier les bancs existants et leurs compteurs pour construire le corpus
sans dupliquer les outils de profilage ou stocker des cartes volumineuses.
