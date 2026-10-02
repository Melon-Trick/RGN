# Projection continue et suivi physique — 2–3 octobre 2026

Le rayon d'arrivée sélectionnait implicitement deux projections sur la courbe :
les régions explicites affinaient les cordes, le rayon nul et les extrémités
intermédiaires ne retenaient que les échantillons. Cette différence perturbait
la fenêtre de courbure et le freinage, loin de toute décision d'arrivée.

La projection géométrique est désormais commune à toutes les politiques :
chaque corde échantillonnée propose au plus un point, évalué sur la courbe réelle.
La fenêtre ordonnée, la progression monotone, les tolérances et les contrôles
de support/dynamique sont conservés. Le helper partagé ne contient plus un
dispatch piloté par le rayon d'acceptation. Aucune copie d'algorithme Java,
allocation ou interrogation supplémentaire de l'oracle n'est introduite.
Le budget physique reste 32 pas par défaut, avec le même dispatch de prévision.

## Régression et qualification ciblée

Le nouveau contrat C++ compare deux contrôleurs qui ne diffèrent que par leur
rayon final, sur des observations ordonnées loin du but. L'ancien code
`3187beec` échoue dès le deuxième échantillon ; le correctif passe. La tolérance
ne doit pas sélectionner un algorithme de suivi différent pendant la croisière.

Les cinq contrats ciblés passent : contrôleur, rapports Recast, trafic Recast,
escalier initial/édité dans les deux sens et extension transformée.
Cette extension passe de **8/9 à 9/9**, avec les neuf empreintes de scènes
strictement identiques (`case-comparison.json`). Les balayages corporels et
bornes de vitesse/accélération/jerk sont vérifiés par le contrat existant.
Les deux corpus Recast rejouent chacun 32 cas, initial/édité et aller/retour,
avec leur quota historique de 1 800 pas et les cas non exécutables conservés.
L'arrivée impose encore vitesse ET accélération exactement nulles.

![Avant/après, axes communs](support.png)

Gris : triangles du terrain ; vert : corridor natif ; bleu : route calculée ;
orange : mouvement observé ; rouge : refus. Les deux panneaux montrent la
même scène après inversion de sa transformation rigide, pour comparer les
axes. Les mesures sont celles des rapports natifs originaux. Le cas à
499 pas arrive désormais à 12,02 s, avec 722 balayages et un jerk maximal de
64 m/s³. La physique de contact d'un hôte reste non simulée.

## Campagne élargie

Clang 22 Release/Ninja, Ground/avoidance/GUI/Jolt activés : build complet et
**375/375 contrats fonctionnels Linux** passent. Java FFM, Spotless, Javadoc
et publication Maven locale passent également. La campagne séparée des
**21/21 contrats de benchmark** passe, sans modification des workloads ni
des seuils. GCC 13 Release compile l'objet `movement_controller.cpp` avec
ses avertissements stricts et `-Werror` ; ce contrôle n'est pas un build GCC complet.

Ces résultats ne qualifient pas un gain temporel comparé. Le framework de
régression précédent s'est arrêté sur sa référence à 369/373 ; le refus
historique de streaming à 363,485 ms pour un plafond de 320 ms reste conservé
dans le [rapport numérique](../numeric-default-format-20261002/README.md).
Son ancien résultat 20/21 ne devient pas un succès rétrospectif. Windows natif,
macOS, Vulkan et laboratoire restent hors de cette campagne.

## Diagnostics rejetés

Donner priorité au certificat de freinage terminal ne corrige pas les trois
refus : 2/5 contrats passent, extension 8/9. La sonde du certificat confirme
qu'un arrêt tenté plus tôt resterait encore hors de la zone d'arrivée.
Forcer la prévision à chaque frame fait passer l'extension 9/9 mais laisse
les deux refus Recast et augmente le travail ; ce prototype est écarté.
Le correctif retenu garde le déclencheur/budget physique et corrige le calcul
commun de progression. Les diagnostics négatifs restent conservés.

`source-inputs.json` identifie les sources ; le HEAD historique de la copie
Linux ne suffit pas à identifier ses modifications testées. L'audit retenu
compare 2 309 entrées propriétaires : Java/Python/configuration/shaders en texte
LF identique ; C/C++ par tokens hors commentaires/espacement, avec ordre
des inclusions canonique Clang 22 lorsque nécessaire. Aucune différence restante.
Les quatre fichiers C++ du correctif/prévision/régression sont identiques en
texte LF ; l'en-tête public diffère seulement par le commentaire de contrat.
Cette comparaison ne constitue pas une preuve complète du préprocesseur ou
des symboles. Le patch de la copie testée et sa configuration sont archivés.
Les rapports
gardent commandes, configurations et sorties dans `evidence.zip` : régression
rouge avant correction, cinq contrats ciblés, campagne complète, Java,
benchmarks, objet GCC, neuf variantes, corpus externes et diagnostics rejetés.
`archive-manifest.json` donne les empreintes de chaque entrée retenue.
Rejeu ciblé :
`python tools/test/development.py --scope motion-tracking --build <arbre>`.

Ce lot ne ferme pas KIN-001, ARCH-001, REG-002 ou les chantiers PLAN-001.
Les contacts, réceptions, corps non sphériques, mutations, grandes foules,
autres plateformes et performances comparées restent dans leur suivi.
