# CBS : alternatives au coût unaire courant

PLAN-001 / ARCH-001, 8 octobre 2026, parent `09ec873c95f7f3bc7573ac98dec073f29193709a`.
Diagnostic privé et banc indépendant ; aucun comportement activé dans main.

## Résultat

3364 captures :3305 préparations présentes et59 absentes, sans dépassement de
capacité. 3295 présentes n'ont qu'une option à chaque coût unaire courant ;un
acteur possède deux alternatives dans dix nœuds du retour24 standard.
L'analyse RELAXE les trous unaires et contraintes temporelles :elle ne certifie
ni leur admission physique individuelle ni le minimum d'un plan complet.

Un triplet de domaines singletons ne peut pas être impossible avec toutes ses
paires possibles. La piste d'une incompatibilité entre choix de coût égal est
donc limitée aux dix nœuds à alternatives dans les préfixes observés.
5119840 triplets de profils ont été examinés, dont2530 contiennent cette
alternative. Aucun nouveau solveur de groupes n'est ajouté sur cette seule idée.

L'observation passive copie78457 résultats de prédicats déjà payés, représentant
16816 identités relatives cohérentes. 300 triplets sont déjà exclus par une
paire ;2230 restent possibles avec9040 cellules inconnues répétées, soit160
identités manquantes. Inconnu reste possible ;le relevé est rétrospectif sur
toute la requête, sans garantie de disponibilité en ligne ou dans le cache borné.

Ces160 inconnues sont ensuite résolues dans un BANC SÉPARÉ, avec160 contrôles
payés retenus. 96 routes et30060 points sont copiés exactement en hexadécimal
depuis le snapshot admis ;index et oracles restent ceux du kernel natif partagé.
Les2530 triplets ont alors toutes leurs relations physiques connues :430 sont
déjà exclus par une paire et2100 possèdent un témoin de géométrie de paire.
**Zéro exclusion supplémentaire de triplet.** Cela ne prouve pas que ces2100
tuples passent les trous unaires, les contraintes temporelles ou les21 autres
acteurs ;aucun nouveau plancher de navigation n'est publié.

Le banc paie59832 contrôles de préparation d'index et13641 contrôles de sondage
en configuration originale (deux oracles,320 cellules). Les160 inconnues coûtent
3591 contrôles first-contact et2596 witness. Ces comptes ne sont pas une économie
dans CBS :ils excluent capture/copie/orchestration,utilisent des index reconstruits
et un budget propre1000000/8MiB. Les caps livrés1000000/4096/64MiB restent identiques.

## Quatre catégories

1. Contrats et architecture :observateur synchrone noexcept,types non copiables,
   copies possédées et refus de capacité ;aucun borrow retenu,oracle/budget/cache
   natif supplémentaire. Horloge,masques,contacts,export,I/O et analyse séparés.
   I/O après destruction des verrous. Quatre builds NDEBUG/Werror Windows GCC13,
   Linux Clang22/GCC13 et ASan/UBSan ;1324 valeurs de l'objectif CbsArrivalCost réel
   par build reproduites bit à bit. Revue native stricte et fixtures au seuil17.
   Les réparations de déclarations/includes sont retenues ;binaires avant/après
   ownership explicitement non copiable strictement identiques,CRC/SHA vérifiés.
2. Optima de données et régressions :30368 profils comparés à une énumération
   exhaustive des ticks/routes ;frontières63/64/65/127/128/129,arrondis1e16/2^53,
   horizons jusqu'à2^64−1 sans matérialiser les plateaux. 4096 relations ternaires
   binaires,32768 combinaisons singletons et112 variantes d'identité relative.
   Inconnu possible ;978 CSP synthétiques de dépendance supérieure existent,
   sans prouver une telle dépendance dans notre corpus. Trois mutants compilés
   rouges :copie d'option altérée,résultat physique perdu,hold horizon pris pour coût.
3. Studio et historiques :dix replays passifs des12/24,corps mixtes,ordre,
   transformations et retour ;tous les champs non temporels,sécurité,quotas et
   arrivées reproduisent les témoins historiques. Deux12 arrivent,huit24 restent
   au million. Deux replays additionnels du retour24 (contacts puis export)
   conservent résultats et tous les profils de nœuds. Sources natives livrées
   inchangées,gardes de68 inputs vérifiées ;les anciens lots CBS/Recast sont
   conservés, sans prétendre à un nouveau rejeu large après instrumentation seule.
4. Compatibilité et physique indépendante :160 cellules nouvelles +160
   contrôles ;first-contact/witness sous contrats partagés sur quatre builds.
   1280 comparaisons par build :original,ordre inversé,échelle×2/translation et
   permutation d'axes. Résultats identiques,quotas propres et annulation avant
   publication vérifiés. Toutes les2530 relations de triplets sont complètes
   dans ce banc ;aucun solveur ni algorithme physique copié. Deux figures :bleu
   =domaines singletons ou exclusion par paire,orange=alternatives ou témoins
   de géométrie ;axes homogènes,comptes mesurés,sans verdict temporel.

| Cas | Présentes | Avec alternatives | Arrivées | Contrôles natifs |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 817 | 0 | 12 | 690750 |
| catalog-12-volume-True | 53 | 0 | 12 | 163975 |
| catalog-24-volume-False | 369 | 0 | 0 | 1000000 |
| catalog-24-volume-True | 191 | 10 | 0 | 1000000 |
| catalog-24-volume-True-order | 202 | 0 | 0 | 1000000 |
| catalog-24-volume-True-transform | 224 | 0 | 0 | 1000000 |
| catalog-24-volume-False-mixed | 486 | 0 | 0 | 1000000 |
| catalog-24-volume-False-order | 349 | 0 | 0 | 1000000 |
| catalog-24-volume-False-transform | 339 | 0 | 0 | 1000000 |
| catalog-24-volume-True-mixed | 275 | 0 | 0 | 1000000 |

## Décision et suite

Écarter une heuristique fondée uniquement sur les alternatives au coût unaire
courant pour ces préfixes :aucun écart de triplet supplémentaire observé,même
après résolution de toutes les inconnues. Le profil fini ne prouve ni absence
universelle de groupes utiles ni faisabilité globale ;les59 absences et les
préparations interrompues ne sont pas des profils présents complets.

Prochaine action :mesurer les échanges route/délai à coût supérieur contre les
certificats canoniques de groupes disjoints existants. Exiger un écart réel face
à la borne déjà payée,partager support/objectif/physique et compter préparation
et sondages avant une nouvelle heuristique. Ne pas soustraire un coût global
pour inventer une borne de paire ni copier une sémantique de MDD de grille.

Huit refus exacts et11 tickets restent ouverts. Aucun verdict CPU,mémoire totale,
Java,GUI,architecture globale ou progrès universel. Scope development.py docs
qualifie seulement diff/revision. [WDG des auteurs](https://www.ijcai.org/proceedings/2019/0063.pdf)
et [CBSH2-RTC](https://github.com/Jiaoyang-Li/CBSH2-RTC/blob/main/src/CBSHeuristic.cpp)
restent des références de dépendance sous contraintes, sans garantie transférée.
