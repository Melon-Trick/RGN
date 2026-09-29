# Représentation du freinage après arrondi

Deux anciens scénarios refusaient une continuation physiquement possible : Slalom édité (`slalom-gates-5-1-0`) et continuation Ground après édition de géométrie. Le défaut précède les balayages de corps. La grille de ±4 ULP par composante manquait les témoins lorsque les composantes avaient des exposants différents.

Pour Slalom, un témoin requiert +7 ULP en x et −1 ULP en y. Pour Ground, le témoin requiert −2 ULP en x et −64 ULP en y : un ULP en x vaut 128 ULP en y. Les traces conservent les états et le refus initial ; `jobs-eight.log` montre qu’agrandir uniformément la grille à ±8 ne corrige pas le second cas.

Le helper commun visite ensuite une grille métrique au pas du plus grand ULP, dans l’ordre centré 0,−1,+1,…,−4,+4. Au maximum 729 candidats supplémentaires sont certifiés ; le certificat vitesse/accélération/jerk/continuation reste inchangé. Les origines non finies, les voisinages de ±FLT_MAX et les rayons invalides sont refusés sans appeler le certificat. Aucun mode public nouveau ni relaxation physique.

Validation isolée contre les archives natives/Studio cohérentes du checkpoint commun, en recompilant contrôleur, prédiction et tests concernés :

- La régression des deux observations échoue avant et passe après ; les quatre observations totales vérifient sept directions demandées puis 128 pas, avec calcul indépendant de v≤3, a≤8 et j≤64.
- `smoothing-metric.csv` : 48/48 replays réussis, quatre lissages, trois scènes, les deux sens, avant/après édition ; balayages et durée maximale de rampement conservés.
- `jobs-metric.csv` : suite jobs complète réussie, import/build asynchrones, isolation, révisions périmées, échecs et reprises.
- Le test natif frais vérifie aussi les gardes d’entrée et le nombre maximal de candidats (`velocity-tests-live.log`).

Ce lot démontre la correction fonctionnelle, pas un gain de performance. Les limites d’itération existantes restent identiques. Le checkpoint partagé est réalisé par le coordinateur ; ces sondes isolées ne valent pas campagne globale.
