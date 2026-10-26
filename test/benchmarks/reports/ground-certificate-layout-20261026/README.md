# Limite de taille du certificat Ground

Base `ce372c9f`, sous ARCH-001/REG-002. La reconfiguration incrÃ©mentale a rÃ©vÃ©lÃ©
un refus rÃ©el : `ground_trajectory_constraint.cpp` dÃ©passait la limite CMake de
600 lignes (613 selon son compteur). La campagne prÃ©cÃ©dente avait utilisÃ© un
arbre dÃ©jÃ  configurÃ© ; elle ne prouvait pas cette reconfiguration.

Les distances XY entre frontiÃ¨res sont maintenant des calculs purs dans le
header privÃ© `ground_surface_distance.h`. Le certificat garde ses propriÃ©taires,
ses vues et toutes ses dÃ©cisions. Les corps des trois calculs dÃ©placÃ©s sont
identiques hors espaces ; aucun epsilon, seuil ou rÃ©glage ne change. La limite
CMake reste 600. `arithmetic.json` et `evidence.zip` conservent ces constats.

La validation est limitÃ©e au certificat Ground. Le test du contrÃ´leur ajoutÃ©
pour le lot suivant reste volontairement rouge dans le reÃ§u Windows combinÃ© ;
ce rÃ©sultat n'est pas un passage global. Aucun ticket ou point de remaining
n'est clos par cette extraction.

Le certificat Ground et la reconfiguration CMake passent sur les deux OS. Le
[lot du contrôleur](../ground-discrete-prediction-20261026/README.md) conserve le
reçu Linux final des cinq contrats ciblés ; le test Ground en fait partie.
Les timeouts Linux initiaux 180/600 s restent non passants. La reprise finale
dans le même arbre termine en 1 100,11 s, dont 10,33 s de tests ; aucun SDK copié.
