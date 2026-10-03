# PLAN-001 — attribution des contrôles CBS

Les dix replays mesurent chaque unité admise par `CbsExecutionAdmission` à son
appelant réel, avec `std::source_location`. Les sommes par site sont exactement
égales au compteur natif. Le diagnostic est compilé et lié dans une copie
isolée ; les sources, la bibliothèque et le runner qualifiés restent inchangés.
Les allocations de la map et son overhead ne sont pas des mesures de performance.

## Quatre catégories vérifiées

1. **Isolation et comptage** : mêmes flags Release, HEAD **6413051a**, objet
   de remplacement dans une copie d’archive native, aucun remplacement live.
   Treize sources facturées figées et identiques au dépôt ; hashes du runner
   et de la bibliothèque live inchangés. Toutes les unités des dix previews
   sont attribuées une fois, sans charge ajoutée au quota natif.
2. **Quatre originaux exacts** : les catalogues 12/24, dans les deux sens,
   conservent codes, arrivées, coût, routes, diagnostics, admissions, mémoire,
   quota et sécurité des receipts Linux historiques. Les deux 12 arrivent ;
   les deux 24 restent refusés à 1 000 000 contrôles.
3. **Six variantes comparées au runner non instrumenté** : ordre inverse,
   rotation de 90°/translation via le helper existant, et corps/vitesses
   mixtes, dans les deux sens. Tous les champs non temporels et la sécurité
   sont exactement conservés ; elles restent elles aussi refusées au quota,
   zéro arrivée. Leur sécurité immobile ne qualifie pas leur progression.
4. **Outillage et conventions** : 145 tests recensés, 142 exécutés, trois
   ignorés pour Windows ; scope `tools` conforme. Renderer du kit partagé,
   figure inspectée, imports Java, identité RGN, IDE et diff vérifiés.

| Scène Volume | États admis | Contrôles de comparaison d’indices | Part du quota |
| --- | ---: | ---: | ---: |
| 24 aller | 333 | 283 710 | 28,37 % |
| 24 aller, ordre inverse | 312 | 310 927 | 31,09 % |
| 24 aller, repère transformé | 318 | 312 905 | 31,29 % |
| 24 aller, corps/vitesses mixtes | 488 | 141 747 | 14,17 % |
| 24 retour | 183 | 471 469 | 47,15 % |
| 24 retour, ordre inverse | 195 | 457 658 | 45,77 % |
| 24 retour, repère transformé | 217 | 446 461 | 44,65 % |
| 24 retour, corps/vitesses mixtes | 402 | 221 097 | 22,11 % |

Ce poste correspond à `ReservationTrajectoryIndex::compare`, ligne 192,
comprenant visites internes, rejets conservateurs et feuilles continues.
Les builders, recherches de segments et enrichissements sont distincts dans
les données par site. À l’aller original, propagation 111 744, cache relatif
101 086, scan de la borne 73 562 et fermeture 55 872 contribuent aussi au quota.
L’attribution décrit le travail facturé ; elle ne mesure pas le coût CPU par
unité. La variation de repère prépare 94 routes contre 96 à l’origine : la
géométrie est rigidement transformée, le catalogue discrétisé n’est pas annoncé
comme invariant. La comparaison instrumenté/non instrumenté reste exacte.

![Répartition mesurée des charges et admissions](work-charges.png)

Bleu : certificats, index, enrichissement et cache géométrique ; violet :
bandes/fermeture/propagation ; orange : cache relatif ; gris : domaine relatif,
bornes et partitions ; vert : autres contrôles. Barres inférieures : vert
pour les arrivées, rouge pour les refus au quota. Échelles et légende communes.

La prochaine expérience compare un matching de paires disjointes ordonné par
surcoût certifié, en gardant la borne actuelle comme plancher. Cette piste suit
les [heuristiques CCBS publiées](https://arxiv.org/abs/2101.09723), mais doit être
adaptée aux alternatives physiques et validée sur RGN. La sélection par impact
reste complémentaire. Aucun nouvel algorithme n’est intégré par ce diagnostic.
Quotas, objectif et seuils historiques restent inchangés ; PLAN-001 demeure ouvert.

`evidence.zip` : **116 entrées**, **3 938 783 octets**,
SHA-256 `dd05b3e2d5eccefdd35ea91c457436f692fd276be1c2cf53c1ee8e66789c3bd7`.
CRC, tailles, hashes et contenu relus ; aucun verdict temporel ou global.
