# CBS : provenance du cache positif

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `a5b8dc4d`.
L’observateur isolé attribue les bits réellement produits par l’enrichissement
aux lectures du cache relatif, à ses évictions et à sa fin de preview.
Il lit le compteur réel de travail avant/après chaque enrichissement, y compris
celui interrompu par un refus. Aucun résultat, crédit ou appel géométrique
n’est ajouté ; aucun comportement de production modifié.

## Trois catégories

1. **Contrat du diagnostic** : 72 traces sur le vrai cache/admission face au
   source inchangé : trois capacités, quotas 0/1/17/4096, succès, annulation
   settings, deadline, host refusant ou lançant bad_alloc. Résultats, géométrie,
   appels hôte, charges/statuts et pic PMR exactement conservés. Réutilisation,
   évictions sans usage et reset vérifiés. Une attribution vivante indépendante
   et une isolation thread passent ; 146 ledgers respectent les identités.
   La séquence initiale ne couvrait pas les évictions sans usage : échec retenu,
   ordre des requêtes de test corrigé, observateur/production inchangés.
2. **Studio** : dix replays, routes/coûts/statuts/arrivées, travail/admissions/
   scratch et sécurité exactement égaux à la production. Originaux 24 aller/
   retour : **142 494/149 806 contrôles d’enrichissement** (14,25 %/14,98 %),
   **29 629/14 650 bits nouveaux**, **6 369/10 259** utilisés au moins une
   fois, **22 426/3 311** évincés sans lecture. Les lectures répétées positives
   sont 15 338/24 069 ; elles ne mesurent pas le travail économisé.
   Les huit 24 restent au million, zéro arrivée ; les deux 12 réussissent.
3. **Isolation/conventions** : sources, bibliothèque et runner production SHA
   inchangés ; helper identique dans test/replays, données propres à chaque
   thread/session. Aucun résultat natif ne dépend des métadonnées. La map privée
   est hors PMR : aucune qualification CPU ou mémoire totale instrumentée.
   Java/RGN/IDE/diff contrôlés ; aucun source retiré/dossier source devenu vide.
   Le 11/11 CBS du commit précédent reste daté, aucune nouvelle campagne globale
   ni C/Java/publication annoncée pour ce diagnostic sans changement de production.

## Lire les mesures

Un bit nouveau exclut le résultat de l’oracle sur le tick demandé. Une lecture
unique compte une fois par résidence de slot ; des réinsertions après éviction
créent une nouvelle résidence. Conservation : nouveaux = uniques lus + évincés
sans lecture + restants sans lecture. « Restant » est mesuré à la fin sous le
budget configuré, pas une preuve d’inutilité future. Les charges sont admises ;
un enrichissement refusé conserve sa portion admise sans publier ses bits.

![Provenance et charges mesurées](positive-provenance.png)

Vert : lus ; orange : évincés avant usage ; gris : restants sans lecture.
Bleu : part des charges réelles dans l’enrichissement. Axes communs par métrique.
La mesure révèle du travail anticipé non consommé, sans prédire un gain.
Prochaine comparaison : admettre l’enrichissement après une observation
antérieure du même bloc, contrat pur, sans état/stockage ajouté. La réduction
ne vaut que si tous les consommateurs et gardes restent satisfaits.

| Scène | Charges enrichissement | Nouveaux bits | Uniques lus | Évincés sans lecture | Restants sans lecture |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 38311 | 2406 | 1906 | 208 | 292 |
| catalog-12-volume-True | 15569 | 2286 | 1394 | 0 | 892 |
| catalog-24-volume-False | 142494 | 29629 | 6369 | 22426 | 834 |
| catalog-24-volume-True | 149806 | 14650 | 10259 | 3311 | 1080 |
| catalog-24-volume-False-mixed | 60520 | 9610 | 3591 | 5296 | 723 |
| catalog-24-volume-False-order | 141903 | 28232 | 6433 | 20966 | 833 |
| catalog-24-volume-False-transform | 142258 | 26200 | 6642 | 18730 | 828 |
| catalog-24-volume-True-mixed | 78448 | 8261 | 5941 | 1767 | 553 |
| catalog-24-volume-True-order | 147182 | 14685 | 10290 | 3314 | 1081 |
| catalog-24-volume-True-transform | 147990 | 14963 | 10120 | 3557 | 1286 |

Physique hôte not_simulated. Linux x86_64 Clang22.1.8 Release/libstdc++13,
CMake3.28.3/Ninja1.11.1/JDK25, CPU ; Studio/Ground/avoidance/Jolt ON,
Vulkan/LAB/profiling OFF ; WSL c738208ce6e18a2b83eb3d1b52e892d73479ad5f.
Sources, commandes, scènes, logs, échec initial et reçus dans
[evidence.zip](evidence.zip) : **73 entrées**, **1130535
octets**, SHA-256 `59a19aac796376d7edabd4083e312fdf6a20b172a40dfc9a804fe93d9c3afada` ; archive relue.
[Manifest](manifest.json), [mesures](summary.json), [gardes](guards.json).
Rejouer les producteurs sur a5b8dc4d avec les chemins adaptés et le build existant,
rapports vivants sous Linux /tmp. PLAN-001/ARCH-001 restent ouverts.
