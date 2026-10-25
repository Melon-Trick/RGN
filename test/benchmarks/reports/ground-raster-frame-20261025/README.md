# Origine raster : cause commune de différences de composant

STREAM-001 / ARCH-001, 25 octobre 2026, référence `c148f67b`.
Le déplacement de l'origine raster suffit à modifier la connectivité, à géométrie,
rayon, résolution et budgets identiques. La classe se reproduit avec six triangles.
Une copie expérimentale alignée supprime les quatre extras initiaux du corpus ;
elle conserve les deux extras de projection après édition et 33 différences d'actions.
La production reste inchangée par ce lot de diagnostic.

## Cinq catégories

1. **Contrôle sur le monde réel.** Les trois requêtes historiques Dungeon sont
   rejouées dans les deux sens, avant/après la même suppression de 55 triangles.
   Seize origines et trois partitions donnent 96 constructions de contrôle,
   288 demandes et leurs homologues Dijkstra par OS. Deux paires refusées deviennent
   joignables avec un décalage Y de 0,15 m, sur une grille inchangée de 248×330.
   Les endpoints, triangles, résolution et budgets restent les mêmes.
2. **Réduction géométrique.** Deux pièces et un passage, six triangles, neuf
   largeurs et quatre phases donnent 108 constructions par OS. À largeur 1,65 m,
   les phases Y 0 et 0,075 m refusent ; 0,15 m passe avec la même grille 87×60.
   Les passages étroits refusés et larges admis restent des contrôles explicites.
   Il s'agit d'une réduction de classe, pas d'un sous-ensemble minimal du fichier OBJ.
3. **Stratégies séparées.** Watershed, monotone et layers retrouvent les mêmes
   changements de joignabilité. Dijkstra et la requête ordinaire concordent sur
   les 288 demandes de composant par OS ; la cause précède le choix de corridor.
4. **Deux systèmes.** Les 289 lignes de contrôle réel, entrée incluse, et les
   108 lignes synthétiques sont identiques entre Windows et Linux. Les SDK déjà
   configurés sont réutilisés, sans nouveau build du moteur ni qualification CPU.
5. **Hypothèse de composition testée.** Un seul objet copié est modifié et lié
   devant l'archive SDK Linux. Il aligne les bornes sur le repère autoritaire,
   au pas grossier de cette fixture, et agrandit sa capture d'un pas. Les trois
   configurations divergentes rejouent 768 comparaisons : zéro route perdue,
   malformée, erreur de requête ou point refusé ; extras 6→2, actions 45→33.
   La copie et sa configuration expérimentale sont conservées séparément ; elle
   n'est pas intégrée au code de production.

![Phase raster mesurée](frame.png)

Rouge : aucune route ; vert : route. Chaque case conserve sa géométrie et ses
budgets. Les axes indiquent les décalages et la largeur réels, pas une tolérance
ajoutée au solveur. Les deux panneaux gardent les quatre mêmes phases Y.

## Contrat à intégrer

Le partitionneur actuel construit ses bornes depuis `coordonnée × tileSize − border`.
Le builder utilise leur minimum comme origine raster. Avec tileSize=16 et
cellSize=0,3 dans la fixture, les tuiles ne partagent donc pas la même phase.
La [démo officielle Recast v1.6.0](https://github.com/recastnavigation/recastnavigation/blob/v1.6.0/RecastDemo/Source/Sample_TileMesh.cpp)
emploie des tailles de tuile en cellules, un ancrage commun et un padding entier
en cellules. L'adaptation à notre contrat de tuiles en unités monde doit garder
la taille publique et ses quotas ; cette conclusion d'intégration est une inférence.

Le propriétaire de composition doit capturer une intention immuable avant les
callbacks, posséder un repère stable pendant les mises à jour partielles, puis
préparer les bornes et captures propres à chaque résolution. Le calcul de grille
reste partagé avec le propriétaire Ground ; aucun second Engine ou bus global.
Les candidats restent privés, la provenance inclut le repère, et seule la
publication atomique réussie engage le nouvel état. Les refus gardent l'état admis.

La copie expérimentale ne satisfait pas encore ce contrat : son repère est repris
de chaque plage autoritaire, son pas est celui de la fixture grossière et son
surcroît de capture ne traite pas toutes les résolutions ou admissions. Il faut
qualifier mises à jour partielles, premiers refus, refinements, quotas, publications
et anciens consommateurs avant toute intégration. Aucun défaut numérique ou seuil
n'est relevé. Les points/cordes observés ne certifient ni corps ni exécution physique.

```text
python test/benchmarks/reports/ground-raster-frame-20261025/verify.py
```

L'archive conserve sources, entrées, commandes, journaux et les copies expérimentales.
Le vérificateur contrôle les sources historiques contre leur commit, les compteurs
et l'ensemble des résultats entre OS ; il ne relance pas les SDK. Les preuves
corporelles, temporelles, ports et benchmarks restent celles de leurs rapports
précédents. Aucun ticket ou case générale de remaining n'est clos par ce diagnostic.

Les 44 artefacts Windows fermés (2 594 904 octets) et trois exécutables WSL
(10 732 856 octets) sont retirés après vérification des empreintes. Les reçus
et le script borné restent dans `retirement.zip`. Les SDK et références actifs
sont conservés ; ces volumes logiques ne revendiquent pas de contraction du VHD.
