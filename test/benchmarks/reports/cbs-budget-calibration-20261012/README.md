# CBS : coût réel, quotas et préparation

**12 octobre 2026 · PLAN-001 / ARCH-001 · source `fc39d23c`.**
GCC 13.3, Linux x86_64/WSL, Release `-O3 -g`, piles natives préservées.
Instrumentation privée, sans changement des algorithmes, ABI ou limites livrés.

## Résultat

La préparation initiale prend **64–76 secondes** sur les quatre scènes natives
observées. Le scheduler CBS prend seulement **50–91 millisecondes**, capture et
contrôles physiques compris. Les flamegraphs natifs attribuent **44,7–49,8 %**
du temps CPU à `exactObstacleDistance`, puis **17,8–19,9 %** à `spatialEncode`.
Le scheduler représente **0,05–0,094 %** du temps CPU échantillonné.
La lenteur de cette préparation et les refus exacts sont deux problèmes distincts.

| Scène native | Planification initiale | Capture + recherche CBS | Travail | États | Résultat |
| --- | ---: | ---: | ---: | ---: | --- |
| Aller exact | 63,83 s | 85,67 ms | 1 000 000 | 651 | quota de travail |
| Aller mixte exact | 75,75 s | 76,44 ms | 1 000 000 | 706 | quota de travail |
| Retour ordre, facteur 1,25 | 64,38 s | 50,22 ms | 547 194 | 199 | plan admis |
| Retour repère exact | 64,55 s | 91,12 ms | 1 000 000 | 577 | quota de travail |
| Mixte, diagnostic à 10M | 75,29 s | 399,23 ms | 5 645 692 | 4 096 | quota d’états |

Les quatre scènes originales gardent **1M / 4096 / 64 Mio**. Le diagnostic mixte
modifie uniquement le quota de travail. Il consomme 8 457 504 octets admis :
augmenter le travail seul ne résout donc pas ce cas. La mémoire du processus entier
est distincte de ces compteurs et reste dans les observations brutes.

Les huit modèles à certificats physiques figés produisent leur première solution
en **0,49–1,22 ms** et leur optimum en **7,07–67,90 ms** (médianes de trois runs
neufs). Le travail varie de 1,418 à 13,371M pour l’optimum ; les huit refusent encore
à1M. Les optima restent identiques aux références et les solutions sont vérifiées
indépendamment contre domaines, bandes, exclusions unaires et coût.
Ce sont des modèles finis, pas des validations de géométrie hôte vivante.

## Cinq catégories conservées

1. Scope `development.py --scope cbs-bounds` : **21/21**, sélection et JUnit archivés.
2. **Cinq couples natifs** runner original/observateur : mêmes métriques fonctionnelles,
   routes, octets et quotas ; somme des charges par phase égale au compteur publié.
3. **96 exécutions finies** : huit cas, faisabilité/optimum, 1M/100M, trois états neufs.
4. **Six captures CPU** : deux scènes natives et quatre profils finis. Les répétitions
   des profils finis recréent leurs propriétaires ; elles ne mesurent pas une latence.
5. Figure inspectée ; CRC, SHA des archives, sources, inputs, commandes et résultats
   vérifiés. Les refus et les essais interrompus restent conservés.

Le passage natif est un **diagnostic unique par rôle et scène**, après un pilote
de64 s : ses répétitions inchangées ont été arrêtées. Il ne qualifie pas une médiane
native, un gain de performance ni une limite produit. Les runs natifs s’arrêtent
après planification, à **zéro pas simulé** ; aucune nouvelle arrivée n’est annoncée.
Les huit grands exacts et la substitution du noyau privé restent ouverts.

## Lecture des profils et de la figure

![Phases mesurées](calibration.png)

Gris foncé : monde et requêtes initiales ; gris clair : catalogue hors scheduler ;
jaune/bleu : capture et recherche avec contrôles physiques. Vert : première solution
du modèle ; violet : résolution complète avec preuve, première solution comprise.
A/R signifient aller/retour. Les axes séparent secondes natives et millisecondes finies.

[Natif mixte](catalog-24-volume-False-mixed-exact.svg),
[natif borné](catalog-24-volume-True-order-bounded_arrival.svg),
[première solution mixte](catalog-24-volume-True-mixed-exact-FEASIBLE.svg),
[optimum mixte](catalog-24-volume-True-mixed-exact-SOLVE.svg),
[première solution transformée](catalog-24-volume-False-transform-exact-FEASIBLE.svg),
[optimum transformé](catalog-24-volume-False-transform-exact-SOLVE.svg).

Événement `cpu-clock:u`,997 Hz, piles DWARF8K. Les périodes sont pondérées en
nanosecondes, les infobulles affichent des millisecondes CPU ; il ne faut pas confondre
ces poids avec le nombre d’événements. Les captures natives contiennent75 319 et
68 165 événements. Les six piles sélectionnées ont zéro feuille inconnue. La
symbolisation inline initiale émettait des erreurs `addr2line` ; ses sorties sont
conservées, puis les **mêmes données brutes** sont décodées sans inline, sans rejeu.

## Reproduction et décision

`producers.zip` contient les producteurs et le noyau privé exact. Restaurer leurs
chemins relatifs à la racine. Concaténer `evidence.zip.part01` à`part03` dans l’ordre
pour retrouver `evidence.zip` ; vérifier son SHA via `manifest.json` avant extraction.
`replay-inputs/` contient les scènes et modèles à restaurer aux chemins indiqués.
Le runner utilise une copie Linux du commit, puis écrit ses rapports sous `/tmp` ;
les fichiers terminés sont copiés dans le workspace. Lancer
`build/cbs-budget-calibration-20261011/campaign.py` sous WSL avec des sorties neuves.
`finish_pilot.py` explique l’arrêt du premier plan de campagne ; le rejeu normal
utilise désormais un passage natif unique. Renderer : `render_cbs_budget_calibration.py`.

La prochaine correction vise le **rejet géométrique conservateur du balayage des
distances Volume**, en réutilisant le contrat d’occupation et sans changer ses
résultats. Les anciens quotas restent des régressions explicites ; leur calibration
produit doit distinguer temps, mémoire, première solution et preuve d’optimalité.
Ni hausser les seuils ni supprimer les tests ne résout le diagnostic.
