# Biais géométrique ORCA

`orca_intent_tests.cpp` caractérise uniquement la stratégie de préférence. Le calcul ne promet ni séparation continue, ni faisabilité dynamique : le solveur et les certificats physiques restent responsables de ces propriétés.

Les cas permanents couvrent deux préférences absentes, un voisin immobile, des limites nominales différentes (3 et 1 m/s), des corps différents (rayons 0,2 et 0,8 m), des préférences dépassant ces limites, les sens réciproques, une trajectoire qui passe à côté, les bornes temporelles, une normale de plan inclinée, le choix déterministe d’un axe en 3D et des géométries dégénérées. Un acteur dont la préférence est nulle peut recevoir un biais si son voisin approche ; ce résultat reste une proposition, et non un déplacement imposé.

Le test échoue avant sur la même direction exprimée avec une magnitude finie de 1e20 ou 1e-30 : la norme float au carré devient infinie ou nulle, effaçant l’intention. Avec une magnitude de 1e-22, la norme au carré sous-normale déforme aussi le cap nominal ; `subnormal-before.log` conserve cette reproduction. Le correctif conserve exactement le calcul pour une norme au carré normale et finie, et utilise une norme double dans les autres cas. Après correction, le test passe aussi pour une préférence sous-normale. Une géométrie dont les calculs intermédiaires ne sont pas représentables conserve un biais optionnel fini ; aucune garantie d’évitement universel n’est ajoutée.

La sonde compile la stratégie et le test avec les flags du build commun, puis utilise l’archive native cohérente. `before.log` et `after.log` conservent le résultat. Clang-tidy des deux unités passe. La validation collective et la certification des mouvements restent dans les tests physiques exécutés par le coordinateur.
