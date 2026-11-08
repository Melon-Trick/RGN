# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T133 — Réduire le travail de construction du détail Ground régional

### Contexte et exigences

[T131](docs/studio.md#studio-long-regional-group) qualifie huit corps sur
32 passages. La construction du détail consomme 31 231 596 des
34 921 064 crédits Ground. Le plafond standard arrête le groupe au
repos après 27 passages. [T132](docs/kernel.md#ground-proposal-gap-threshold)
réduit le temps du parcours des propositions sans modifier les crédits
de construction. U07–U09 demandent de réduire le travail réel et la
résidence des trajets longs, avec des limites explicites.

### P01 — Attribuer la dépense au propriétaire de chaque étape

Mesurer à géométrie et résolution égales la préparation des triangles,
les étapes Recast et la construction de la table d'offres de T65.
Séparer crédits de parcours et d'allocation, octets et temps CPU.
Utiliser le corpus régional ainsi qu'un relief ou plusieurs niveaux
pour vérifier que le diagnostic ne dépend pas d'un corridor plat.
Garder les observations et compteurs dans le propriétaire du build ou
le banc. Éviter les journaux par cellule et les écritures en production.
[Recast, étapes de construction et contexte de diagnostic](https://recastnav.com/group__recast.html) ·
[Botea et al., détail local dans une recherche hiérarchique](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[Kalibera et Jones, répétitions et variabilité](https://kar.kent.ac.uk/33611/) ·
[Gregg, attribution CPU](https://www.brendangregg.com/flamegraphs.html).

### P02 — Éliminer du travail redondant sous le même contrat

Choisir une réduction étayée par les mesures, dans une étape existante.
Conserver le repère, les révisions, la topologie et l'oracle de mouvements
physiques. Garder les plafonds de travail et de mémoire, les vérifications
de représentation et la libération sur refus. Une hausse du quota, une
facturation moindre pour la même opération ou un cache implicite par
trajet ne démontrerait pas une réduction. Comparer tout partage à sa
clé d'identité, son coût résidant et son comportement lors d'une édition.
Si une piste est rejetée, mesurer son compromis avant de passer à la
suivante. Voir P01 pour les sources et leurs périmètres.

### Critères de fin

1. Attribuer les crédits et le temps des 8 et 32 passages aux étapes du
   détail, avec un scénario Ground de relief comme contrôle.
2. Démontrer une réduction réelle et reproductible avec mêmes résultats
   physiques et plafonds. Rejouer le quota standard de 30 millions et
   documenter la portée obtenue et le comportement à la frontière.
3. Rejouer les contrats de construction Ground, la table partagée et
   le groupe régional sous Windows et Linux. Exercer les refus de
   ressources et une catégorie instrumentée. Documenter les gains,
   les limites et le coût de toute mémoire ajoutée.

### Prochaine action

Instrumenter les frontières déjà possédées du build et du sampler,
puis établir la répartition avant de choisir la passe à modifier.
