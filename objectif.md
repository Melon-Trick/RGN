# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T65 — Réduire la résidence des fenêtres Ground par corps

### Contexte et exigences

U02, U07 et U08 demandent une navigation multi-agent et régionale
sobre. Le [banc T64](docs/studio.md#studio-regional-population-scale)
mesure 122 208 octets de fenêtres vivantes par corps Ground et
384 en Volume, avec un pic de détail partagé stable. À 16 corps,
les fenêtres Ground retiennent 1 955 328 octets.

### P01 — Auditer la frontière entre échantillons, vues et baux

Le provider de Studio partage le maillage par tuile et construit
une source Ground pour chaque fenêtre et corps. La fenêtre native
garde ces sources avec le graphe joint, qui contrôle encore leurs
révisions pendant l'exécution. Distinguer la table des états
échantillonnés, son index, les ancres, le modèle, les données de
recherche et les garanties nécessaires à l'autorité.

Une vue sur des états immuables pourrait amortir la construction
pour les corps compatibles. Elle doit préserver les identités,
les variantes offertes, les modèles et la révision du sampler.
Une libération après préparation demanderait une preuve distincte
de validité et de durée de vie. Réduire le nombre d'échantillons
changerait le graphe et pourrait retirer un chemin. Comparer
ces options sur les mêmes mouvements et les mêmes refus avant
de choisir l'implémentation.
[Detour, contexte de requête](https://recastnav.com/classdtNavMeshQuery.html) ·
[Botea et al., HPA*](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[Pivtoraiko et al.](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf)

### P02 — Partager l'index des échantillons avec des vues ancrées

Le noyau peut publier une table immuable et son index sous quota.
Chaque vue ajoute ses ancres avant les échantillons, conserve
les mêmes identités d'actions et vérifie à la fois la révision
de la table et celle du sampler du corps. Les mouvements et
les coûts restent propres à la vue. L'ordre des offres est
préservé, y compris lorsque la portée numérique impose un
parcours sans élagage.

Studio construit un seul sampler de tuile selon le même profil
et la même scène que les corps régionaux. Le sampler ne lit
pas leur identité, leur pose courante ni leurs commandes.
La table suit le bail du détail et le plafond de détail déjà
existant. La vue possède le contrôle de révision par corps.
Conserver les baux évite de dissocier les preuves de révision
de leurs données. Cette optimisation concerne les offres
identiques déclarées par l'hôte, avec un graphe intact.
[Detour, contexte de requête](https://recastnav.com/classdtNavMeshQuery.html) ·
[Botea et al., HPA*](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[Pivtoraiko et al.](https://www.cs.cmu.edu/~alonzo/pubs/papers/JFR_09Final.pdf)

### Critères de fin

1. Attribuer le coût par corps aux données de source et aux
   baux, puis mesurer la réduction sur 3, 8 et 16 corps Ground.
2. Préserver les chemins et reçus, les identités des ancres,
   les variantes, l'expiration et les refus de quota.
3. Mesurer les pics individuels et partagés, ainsi que le
   coût de construction et de recherche avant et après.
4. Rejouer les cas Ground, Volume et les régressions directes
   de révision et de transfert sous Windows et Linux.

### Validation et prochaine action

L'[oracle natif](docs/kernel.md#ground-shared-sample-set) conserve
l'ordre des états et des actions, les refus, les révisions
et les deux quotas. Le [raccord Studio](docs/studio.md#studio-ground-shared-samples)
réduit les fenêtres à 672 octets par corps et mesure le coût
du détail partagé. Soixante contrôles ciblés passent par OS
et huit cas passent sous ASan/UBSan Linux. Format et nommage
vérifiés sur les sept fichiers C++.

Consigner T65 et reprendre la parité de préparation
Volume dans le binding généré.
