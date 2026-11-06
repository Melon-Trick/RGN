# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T21a : raccorder un parcours multi-agent à Studio

### Contexte et exigences

U02, U03, U07, U19 et U22 demandent une composition multi-agent
observable, avec mouvements hôtes et configuration explicite.
[D97](docs/kernel.md#coordination-slot-search) sélectionne des
créneaux, [D98](docs/kernel.md#coordination-slot-replay) les lie aux
effets et [D103](docs/kernel.md#coordination-simultaneous-permits)
compose des dépendances actives. Ces preuves sont disponibles dans
les bancs natifs. Il reste à les exercer dans une scène Studio
avec le même moteur, les mêmes corps observés et la même autorité.

### Travail et critères de fin

1. Auditer les services du Studio interactif et les bancs natifs.
   Choisir un parcours éditable et la façon d'exposer ses agents,
   phases, permis et observations avec le rendu et l'inspecteur
   existants. Identifier les propriétaires et les quotas.
2. Raccorder au moins un parcours coordonné de la scène à la
   publication physique. Utiliser les providers et les profils
   existants, les preuves de séparation et les reçus. Montrer la
   distinction entre route proposée, effet observé, refus et arrêt.
3. Qualifier trois à cinq catégories ciblées avec des variantes
   de scène. Vérifier séparation, arrivée, refus et ressources
   dans le modèle Studio sous Windows et Linux, puis contrôler le
   scénario dans la fenêtre Studio Windows.

### Sources à confronter

- Les variantes MAPF doivent expliciter les conflits, le temps et
  leurs hypothèses de benchmark. [Stern et al.](https://arxiv.org/abs/1906.08291).
- Les événements de suivi imposent des contraintes temporelles
  jusqu'à l'exécution physique. [Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf).
- Les contraintes d'occupation se formulent dans l'espace et le
  temps. [LaValle, chapitre 7](https://lavalle.pl/planning/ch7.pdf).

### Prochaine action

Cartographier les propriétaires du cycle Studio et les commandes
du banc de goulet. Déterminer ce qui peut être réutilisé pour
une scène modifiable avec un pas physique et une seule autorité
par corps.
