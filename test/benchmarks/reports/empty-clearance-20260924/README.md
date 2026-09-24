# PLAN-001 — dégagement vide et récupération de groupe

24 septembre 2026, Windows ARM64 Release. Source `94047ca0` et patch conservé.
Le raccourci ne s'applique que si les compteurs statique **et** dynamique du
volume consulté sont nuls. Les limites du monde restent vérifiées. Aucun cache
d'absence d'obstacle ne traverse une mutation ou un snapshot.

64 agents en vol, trois vitesses, déviation observée puis récupération physique :
8 triplets alternés référence/candidat/contrôle, un échauffement, politique native
inchangée. Prévision médiane **153,373 → 37,873 ms** ; admission **9,255 → 9,191 ms** ;
récupération complète **162,208 → 47,546 ms**, soit **3,41×**. Les deux exécutables
utilisent le même workload : 9 864 points, 64 arrivées au repos. Ce gain concerne
ce volume vide, pas toutes les scènes. Le profilage instrumenté reste uniquement
diagnostique ; les comparaisons utilisent les exécutables sans instrumentation.

Les **21 benchmarks** historiques passent, métriques fonctionnelles et ressources
inchangées, contrôles de référence stables. **15/15 contrats ciblés** passent :
Volume, snapshots, réservations, dungeon Recast et récupération Studio (mondes
édités et deux directions). Le test nouveau vérifie trois échelles, insertion/
retrait statique, propriétaires dynamiques superposés, limites tangentes et
snapshots antérieurs. clang-tidy passe sur les trois unités modifiées.

`measurements.json` conserve mesures, commandes, politique et empreintes ;
`validation.tar.xz` conserve logs, JUnit, patch et scripts de profilage.
Les exécutables avant/après restent localement dans `build/reservation-broadphase`.
Le recalage général après conflit, les actions et autres intégrations PLAN-001
ne sont pas clos par cette optimisation.
