# PLAN-001 — certification spatiale des formations

Référence **e8c70085**, Windows ARM64, LLVM MinGW Release. La certification
des pas utilise des boîtes balayées conservatrices, triées sur l'axe le plus
étendu. Les boîtes disjointes sont écartées ; les autres paires passent toujours
par le prédicat continu partagé. Les petits groupes gardent la boucle directe.
Le scratch est réutilisé, comptabilisé et libéré ; construction, tri et tests
restent soumis aux mêmes budgets et annulations. Aucun contrat public modifié.

## Validation

- 630 dispositions comparées à un oracle exhaustif indépendant en double :
  448 acceptations et 182 refus, tailles 2 à 128, trois échelles, rayons et
  décalages différents. Croisements entre instants et tangence testés séparément.
- Régression 128 corps : **512 contrôles et 7 168 octets**, sous un quota de
  4 096. L'ancienne boucle exige 8 128 paires et échoue avec ce même quota.
- **33 contrats natifs et Java**, puis quatre suites physiques Studio :
  Ground/Volume 8/16 aller-retour, Ground 24, groupes et tiers réservés.
- Sur Ground 24, les trajectoires et dates d'arrivée restent identiques :
  contrôles aller **732 298 → 436 197**, retour **927 802 → 547 540**.
- clang-tidy : deux unités propres ; aucun nouveau doublon substantiel ni
  erreur de parsing dans les fichiers modifiés. L'audit global garde ses
  213 erreurs de parsing historiques et ne certifie pas zéro duplication.

## Mesures isolées

2 000 certifications de pas par taille, huit alternances, échauffement et
contrôles référence/référence. Politique historique inchangée : 10 % + 5 ms.
Les six tailles et la stabilité passent. Médianes en millisecondes :

| Agents | Référence | Candidat |
| --- | ---: | ---: |
| 8 | 2,67 | 2,81 |
| 16 | 11,40 | 6,15 |
| 24 | 26,49 | 11,89 |
| 32 | 47,73 | 15,88 |
| 64 | 195,51 | 32,39 |
| 128 | 785,03 | 65,13 |

Ce gain concerne la certification, pas le temps total de navigation. Les
déformations difficiles restent ouvertes : le prototype 32 Ground épuise
encore le budget pendant la restauration finale, et certains rétrécissements
débordent de la salle. Les contre-exemples précédents sont conservés dans
[la campagne 24/32](../formation-scale-20261001/README.md).

[Contrats](contracts.json), [Studio](studio.json), [mesures](timing.json),
[audit ciblé](summary.json), [logs, sonde et traces natives](validation.zip).

![Trajectoires natives et contrôles mesurés](24-ground.png)
