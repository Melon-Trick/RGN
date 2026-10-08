# CBS : certificats physiques retenus par blocs

PLAN-001 / ARCH-001, 8 octobre 2026, parent `40f620e8f70ea596dccd1969999809f64e30d42e`.
Prototype privé, aucune activation native livrée.

## Résultat

725/725 preuves, 65 paires localement
vides, 0 minima de paire renforcés et 0 résultats
non classés. 2690 lectures payées de blocs, 616 corners
certifiés libres, 1677 certifiés occupés, 397 recours
à l'oracle physique partagé. La somme des longueurs de runs binaires est
47651 :ce compteur RAW précède l'intersection avec les floors et
l'intervalle du nœud. Il ne mesure PAS des probes natifs évités ; seuls les
contrôles natifs et les lectures payées servent à comparer le travail.

Les deux catalogues12 arrivent ;huit catalogues24 restent refusés au million.
Caps1000000 contrôles/4096 nœuds/64MiB,exact/facteur1 et sécurité conservés.
L'aller12 passe de699742 (prototype par corner) à694323, contre690750 livré ;
le retour de163997 à163978, contre163975 livré. Admissions817/53 inchangées.
La réutilisation réduit le surcoût du prototype ;elle ne résout aucun grand
exact et reste plus coûteuse que le livré sur ces deux petits cas. Ne pas
activer cette preuve dans main. Les témoins reproduisent les historiques hors
temps ;les nouvelles admissions24 ne constituent ni gain CPU ni preuve d'arrivée.

## Cinq catégories

1. Contrats et architecture. Lecture synchrone payée,readonly,sans allocation,
   mutation ni publication de l'owner. Copie keyed de known/hits ;inconnu reste
   inconnu,identités d'acteurs/routes/signe/bloc et snapshot identiques.
   Normalisation/adresse et sélection partagées avec les lectures scalaires.
   Un SEUL parcours de deux bras sous contrat d'objectif typé et contrat
   d'avancement physique ;probes scalaire et par blocs dans leurs fichiers,
   kernel de corner/cursor/run positif,admission de paire,adaptateurs,composition
   et I/O séparés. Aucune copie du matching,d'algorithme par scène ou en Java.
   Propriétaires privés du domaine ET du stockage distincts des objets historiques.
   Le rapport privé hérité sans consommateur a été retiré après découverte.
   Revue stricte native ;helpers CBS et fixtures au seuil17,sans suppression.
2. Optima et signes. 7654296 optima indépendants par build pour quatre niveaux
   de connaissance (aucun,tous,alternés,positifs seuls),masques de contacts
   arbitrairement disjoints,floors/intervalles et trois objectifs/arrondis.
   1913574 optima de paire et autant d'optima complets du parcours scalaire
   historique restent passants ;18 écarts physiques5→7 et72 agrégations disjointes.
   864 variantes de frontières63/64/65/127/128/129,signes,ordre des acteurs,
   floors et coûts. La nouvelle variante inversée a trouvé un défaut du PROTOTYPE
   autour de zéro :normaliser le sens d'avancement avec l'identité du cache.
   Régression ciblée rouge avant/verte après conservée ;zéro négatif non canonique
   gardé inconnu dans la vue copiée. Aucun cas spécial de scène dans le code.
3. Ownership,numérique et refus. Quatre builds NDEBUG/Werror :Windows GCC13,
   Linux Clang22/GCC13 et ASan/UBSan. Deux vrais layouts de clés,lecture payée
   avant accès,y compris cache vide ;pas d'éviction lors d'une lecture inconnue.
   Routes/signes/ordre gardés,annulations sans publication ;neuf points de refus
   des lectures de bloc. Quatre vrais domaines prouvent1e16+2→1e16+4 tout en
   conservant coût unaire,cache scalaire et métadonnées positives non contraintes.
   Quatre mutants compilés rouges :trou clair comblé,inconnu traité libre,sens
   non normalisé,lecture non payée ;motifs réels de refus retenus.
4. Historiques. Les fixtures historiques de cache inchangées sont recompilées
   contre le nouveau propriétaire sur quatre builds :330240 requêtes de slots,
   cinq capacités,stratégie move-only,refus ;324 scènes physiques/125712 requêtes,
   3125 roundtrips,25 pools,16 sélections et départs extrêmes. 21 CTest CBS/Recast
   relinkés,cinq consommateurs de domaine recompilés contre les types privés.
   Preuve désactivée par défaut dans ces templates directs ;appels réels à la
   bibliothèque activée,preuve activée qualifiée par la fixture dédiée.
   Dix CSV Dungeon/Undulating,ordinaires et groupes2/4/8/16,phase0/1,direction0/1.
5. Studio.20 replays exacts,12/24,corps mixtes,ordre,transformations et aller/retour,
   configuration/caps consommés et sécurité vérifiés. Sources réelles copiées pour
   compiler,guard et candidate finaux vérifiés identiques ;aucune source changée
   pendant les campagnes. Trois figures issues des sorties natives :bleu=arrivée,
   rouge=quota,axes communs par figure. Aucun verdict temporel ni GUI/Java/global.

| Cas | Preuves | Vides | Lectures payées | Fallback | Arrivées | Contrôles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 155/155 | 0 | 578 | 115 | 12 | 694323 |
| catalog-12-volume-True | 1/1 | 0 | 3 | 0 | 12 | 163978 |
| catalog-24-volume-False | 95/95 | 3 | 314 | 17 | 0 | 1000000 |
| catalog-24-volume-True | 56/56 | 18 | 202 | 13 | 0 | 1000000 |
| catalog-24-volume-True-order | 61/61 | 20 | 217 | 12 | 0 | 1000000 |
| catalog-24-volume-True-transform | 59/59 | 17 | 210 | 12 | 0 | 1000000 |
| catalog-24-volume-False-mixed | 74/74 | 0 | 283 | 46 | 0 | 1000000 |
| catalog-24-volume-False-order | 92/92 | 5 | 313 | 32 | 0 | 1000000 |
| catalog-24-volume-False-transform | 83/83 | 2 | 381 | 116 | 0 | 1000000 |
| catalog-24-volume-True-mixed | 49/49 | 0 | 189 | 34 | 0 | 1000000 |

## Suite et limites

Le budget paie chaque lecture avant accès ;un run binaire constant de64 bits
réutilise des certificats existants,sans inventer de collision ni de clairance.
Un bit inconnu appelle le même oracle payé. Le matching exact/conservateur
existant certifie les groupes disjoints et garde les caches originaux ;pas de
soustraction d'un coût global pour créer un gain. Les runs peuvent dépasser
la fin de la fenêtre du nœud ;le parcours s'arrête à ses bornes et ce compteur
brut ne doit pas être extrapolé en économie de travail.

Prochaine action :MESURER la compatibilité des alternatives de routes au coût
unaire courant dans de petits groupes,en conservant les inconnus possibles.
Établir s'il existe une dépendance de groupe que les minima de paire manquent,
avant de choisir une heuristique. Cette hypothèse n'est pas démontrée ici.
Conserver objectifs canoniques,physique,budgets,PMR et contrats partagés ;aucun
MDD de grille supposé équivalent au catalogue physique RGN.
Java,desktopGUI et timings contrôlés non rejoués dans ce lot ;aucun CPU/mémoire
totale/progrès universel/architecture globale qualifié. Huit refus exacts et11
tickets restent ouverts. Scope development.py docs :diff/revision seulement.

[CBSH2-RTC des auteurs](https://github.com/Jiaoyang-Li/CBSH2-RTC/blob/main/src/CBSHeuristic.cpp)
et [WDG §5–6](https://www.ijcai.org/proceedings/2019/0063.pdf) construisent des bornes
de dépendance par paires sous contraintes. Cela ne prouve ni leur rentabilité
sur nos catalogues ni l'existence d'une dépendance supérieure dans ce corpus.
Les travaux de grille/learning consultés ne sont pas copiés ou transférés.
