# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T136 — Partager le détail physique des fenêtres régionales équivalentes

### Contexte et exigences

[T135](docs/kernel.md#ground-raster-span-pool) ramène le parcours
Ground de huit corps à 32 886 515 crédits. Le plafond standard
atteint 29 passages. Les 32 passages complets construisent 33
détails. Dans `PassageMap::load`, la fenêtre terminale et la
précédente calculent le même indice de tuile, le même repère et
les mêmes bornes. Elles ont des tickets régionaux distincts.
U07–U09 demandent un coût faible et borné sans changer le contrat
de révision ni les preuves physiques.

### P01 — Vérifier ce que les deux fenêtres peuvent partager

Mesurer, sur les parcours Ground et Volume à 8 et 32 passages,
le coût et la résidence des deux derniers détails. Suivre
l'identité logique de la fenêtre, la révision du monde physique,
les leases des deux cases et la provenance des offres. Inclure
un reçu différé et une édition de collision. Confirmer que
l'identité physique d'un détail couvre aussi le repère, les
bornes, la scène et la configuration de son propriétaire.
Les identités de polygones et les révisions d'offres gardent leur
portée actuelle.
[Detour, tuiles et identités de polygones](https://recastnav.com/classdtNavMesh.html) ·
[WG21, durée de vie sous propriété partagée](https://eel.is/c++draft/util.smartptr.shared) ·
[RFC 9111, identité et validité avant réutilisation](https://www.rfc-editor.org/rfc/rfc9111.html#section-4).

### P02 — Réutiliser un détail physique déjà résident

Comparer le partage d'une lease existante sous les deux tickets
à la reconstruction actuelle. La réutilisation exige les mêmes
entrées physiques dans le propriétaire courant, après les contrôles
de ticket, de disponibilité et d'époque. Conserver les fenêtres,
ancres et autorisations de chaque agent. Le ticket manquant ne
peut être rétabli par la présence de la tuile, et une édition
reste soumise au refus si une ancienne lease est vivante.
Limiter le partage aux deux cases existantes. Un cache global
allongerait la rétention et devrait définir une autre invalidation.
Fusionner les identités de fenêtre changerait le protocole
d'exécution. Garder une reconstruction réelle lorsque les entrées
diffèrent ou qu'aucune lease n'est disponible.
[Detour, références dépendantes de la tuile](https://recastnav.com/classdtNavMesh.html) ·
[WG21, propriété partagée](https://eel.is/c++draft/util.smartptr.shared) ·
[RFC 9111, validation avant réemploi](https://www.rfc-editor.org/rfc/rfc9111.html#section-4).

### Critères de fin

1. Attribuer le coût et les octets de la dernière reconstruction
   sur Ground et Volume, puis comparer avec le partage.
2. Rejouer les parcours longs et les cas d'identité, d'édition,
   de disponibilité différée et de quota sur les deux OS. Vérifier
   les arrivées, les reçus, l'arrêt au repos, les pics et le nombre
   réel de builds. Rejouer les catégories directes sous ASan/UBSan.
3. Comparer les crédits et la progression sous 30 millions
   et documenter la portée du partage et ses limites.

### Prochaine action

Deux baux indépendants partagent le détail physique en O(1) sous
le quota existant. La révision de tuile est distincte du ticket
régional. La dernière acquisition Ground économise 884 759 crédits.
Le pic Ground reste identique et le contrôle du premier bail
équivalent ajoute 40 octets au pic Volume. Le plafond standard
s'arrête encore après 29 passages, avant ce partage. Les 36 cas
ciblés passent par OS et cinq sous ASan/UBSan.
[Résultats, alternatives et preuves](docs/studio.md#studio-equivalent-regional-detail).
Après commit et push, mesurer si les tuiles de repères distincts
peuvent partager leur topologie locale.
