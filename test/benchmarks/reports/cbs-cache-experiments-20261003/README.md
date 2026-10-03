# PLAN-001 — partitions et réutilisation des certificats

Trois essais **rejetés**, sous Linux x86_64 / Clang 22 Release / CPU :
partition par classe de conflit, caches relatifs à deux/quatre voies.
Aucune modification native intégrée. Le premier essai et le diagnostic
partent de `8a8e49ee`, les caches associatifs de `fb4bf454` ; les sources
natives concernées sont identiques. Runner et bibliothèque live restent inchangés.

## Cinq catégories conservées

1. **Partition des routes** : 3 584 cas / 7 168 plans, deux ordres de paires,
   restrictions unaires, classe de contact et masques ; 1 352 minima secondaires
   exacts, identités 0/31/63. Branches disjointes, union complète et route
   courante conservée ; un conflit au départ ne supprime pas une route future.
2. **Placement et ressources** : contrat statique distinct, implémentations
   directes/associatives séparées et sélection à la composition. 6 528 cas,
   capacités 1–17, annulation sans mutation ; 20 160 résultats comparés
   aux oracles sans cache, capacités nulles/petites, permutation, routes,
   signe canonique, décalage commun et frontières de blocs. Le contre-exemple
   de deux clés alternées passe de 200 appels d’oracle à deux, mais cela ne
   constitue pas un gain sur les scènes physiques. Même nombre et taille
   d’entrées, même PMR ; chaque sondage après le premier est chargé.
3. **Géométrie historique** : chaque cache candidat rejoue le fixture inchangé
   de bandes continues : 76 368 comparaisons, trois échelles, trajectoires,
   holds, signes, ordre, enrichissement positif et cache désactivé.
4. **Studio et diagnostic exact** : douze replays d’essais, six arrivées
   complètes au coût exact `57.51666966639459` et six refus au million ;
   audits corporels conformes. Quatre replays instrumentés supplémentaires
   reproduisent tous les paramètres fonctionnels et compteurs natifs des
   originaux, hors timing. Une session de cache par replay et identité
   `queries = hits + misses` vérifiées ; sources et artefacts live relus.
5. **Conventions et preuve** : gardes Java/RGN/IDE/diff conformes ; renderer
   qualifié du lot précédent inchangé, image ci-dessous inspectée. CRC,
   contenus, tailles et hashes d’archive vérifiés. Le premier refus de
   compilation de la partition, corrigé avec le type dépendant explicite,
   est conservé. Aucun nouveau contrat public ni changement C/Java/Studio.

| Essai | 12 aller : contrôles / états | 12 retour : contrôles / états | 24 aller : états au quota | 24 retour : états au quota |
| --- | ---: | ---: | ---: | ---: |
| Livré | 740 652 / 907 | 184 081 / 54 | 333 | 183 |
| Classes de conflit | 808 247 / 1 005 | 187 042 / 60 | 362 | 210 |
| Cache deux voies | 746 095 / 907 | 184 600 / 54 | 344 | 189 |
| Cache quatre voies | 764 021 / 907 | 185 875 / 54 | 348 | 185 |

![Contrôles et arrivées mesurés](comparison.png)

Bleu : arrivée complète ; rouge : refus au quota. Entrées et échelles communes.
Les caches associatifs améliorent un contre-exemple de réutilisation, mais les
sondages supplémentaires effacent le bénéfice sur les 12. Les 24 restent refusés.
Les comptes ne mesurent pas le temps CPU ; aucun gain temporel annoncé.

## Réutilisation observée dans le code livré

Chaque cache peut contenir 4 096 entrées sur ces scènes. Les clés relatives
regroupent 64 départs ; une absence de bit connu peut provoquer un miss même
si la clé est encore présente. Le premier contact conserve son contrat exact,
distinct de l’existence relative et du témoin d’enrichissement.

| Cas | Cache | Requêtes | Hits | Misses | Évictions | Clés distinctes |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 12 aller | Relatif | 147 495 | 144 033 | 3 462 | 638 | 616 |
| 12 retour | Relatif | 8 657 | 7 577 | 1 080 | 160 | 326 |
| 24 aller | Relatif | 112 504 | 101 086 | 11 418 | 5 884 | 936 |
| 24 retour | Relatif | 68 258 | 59 962 | 8 296 | 970 | 1 013 |
| 12 aller | Premier contact | 2 374 | 360 | 2 014 | 411 | 2 008 |
| 12 retour | Premier contact | 753 | 74 | 679 | 71 | 679 |
| 24 aller | Premier contact | 6 207 | 2 360 | 3 847 | 1 373 | 3 780 |
| 24 retour | Premier contact | 6 587 | 494 | 6 093 | 2 978 | 5 938 |

Le cache de coût de paire a respectivement 25/0/3/8 évictions et
37/13/32/40 plafonds devenus insuffisants ; ce dernier cas exige un nouveau
calcul, même avec la même clé. Toutes ses métriques figurent dans l’archive.
Les sets de clés et compteurs de diagnostic ajoutent des allocations hors PMR
et du temps : ils sont isolés et ne qualifient ni mémoire ni performance.

Suite : examiner les collisions de hash des clés réellement observées avant
de changer le rangement direct. Les deux originaux et les six variantes à 24
restent ouverts ; aucun verdict d’impossibilité, quota ou seuil relâché.
Les contre-exemples suffisent à rejeter ces trois essais : pas de nouvelle
campagne globale/Recast/Java répétée pour les intégrer.

`evidence.zip` : **183 entrées**, **10 947 421 octets**,
SHA-256 `a523a6556eead656b984738e7c9e17acfd259bbb394c15fc3e0d67441e111343`.
Sources, producteurs, exécutables isolés, scènes et mesures conservés.
