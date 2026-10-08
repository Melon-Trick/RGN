# CBS : provenance des rayons sur les lectures scalaires payées

PLAN-001 / ARCH-001, 8 octobre 2026, parent `637ef0adfc8303bd19510f4cfa845897e0b28fff`.
Diagnostic privé, aucune activation dans main, aucun ticket clos.

## Décision et résultat

1785 projections inchangées, 408 résultats non
classifiables, 259 historiques absents/discordants ;
0 renforcements et 0 projections vides.
Les 20 replays sont identiques aux historiques hors temps : deux cas12 arrivent,
huit cas24 exacts atteignent encore1000000 contrôles. Quotas4096 nœuds/64MiB,
facteur1 et sécurité conservés. Conserver les tests et refuser l'activation de
cette rétention seule. Ces résultats ne classent ni les lectures agrégées non
observées ni les entrées écrasées, et ne montrent aucune garantie universelle.

## Cinq catégories

1. Contrats et architecture : notification noexcept seulement sur un scalaire
   éligible réellement lu, après son admission payée ; aucune seconde lecture,
   aucun solve/charge gratuit. Adaptateur empruntant les quatre callbacks,
   identité du nœud et cap copiés. Historique borné2048 à ownership de requête,
   indépendant du cache réel, séparé de l'I/O et du kernel radial partagé.
   Copie du rayon seulement après le kernel terminé ; clé demandée originale
   conservée avant l'appel, distincte des départs admis. Toutes les six parties
   de la clé, le cap et les bits du scalaire/exactitude doivent correspondre.
   Routes, fenêtre et snapshot immuables ; réutilisation entre requêtes interdite.
   Les masques/intervalle courants remplacent seulement l'identité du nœud,
   jamais l'origine du rayon. Absence,écrasement et discordance restent inconnus.
   Aucun coût relatif au nœud ou noPath écrit dans les caches ; Node/ABI inchangés.
2. Oracles :197676 optima entiers,262144 entrées physiques à plafonds finis/infinis
   et échelles.125/1/16,2096 vraies DBM/quatre layouts/deux orientations.
   Historiques vide/écrasé, six clés discordantes, cap/scalaires discordants,
   composante partielle et routes non fixées. Une capture du vrai kernel conserve
   demandé(0,0),admis(0,2),rayon3 ; projection chaude serrée vide et large non vide,
   sans nouvelle géométrie. Vrai memoizer : hit exact,primé,partiel suffisant,
   partiel insuffisant et miss ; valeurs,calculs et charges d'admission vérifiés.
   GCC13 Windows,Clang22/GCC13 Linux et ASan/UBSan,quatre builds NDEBUG/Werror.
3. Strict native et fixtures≤17 sans suppressor ajouté. Trois mutants compilables
   rouges :clé entière ignorée,scalaire discordant accepté,notification sur miss
   non réutilisé. Sources finales identiques aux quatre builds ; headers natifs
   identiques à la bibliothèque privée et revue. La fixture finale ajoute le
   pipeline réel et corrige ses définitions de header en inline. Échec ODR,
   assertion initiale de floor demandé et erreurs de chemins/producteurs conservés
   ou reproductibles par les producteurs archivés ; aucun passage tiré d'un échec.
4. Consommateurs :21 CTest historiques CBS/Recast relinkés ; cinq de ces contrats
   recompilés contre les headers candidats puis exécutés. Dix CSV externes
   Dungeon/Undulating ordinaires et groupes2/4/8/16,phase0/1 et direction0/1
   vérifiés. Objets historiques seuls ne certifient pas les templates remplacés.
5. Studio :20 replays,deux12 et huit24 par variante, corps mixtes,ordre,transformations,
   aller/retour ; tous les compteurs hors temps identiques. Figures issues du
   renderer partagé et sorties natives,bleu=arrivée/rouge=quota,axes communs par
   figure. Temps,Java,desktopGUI et mémoire totale ne sont pas qualifiés.

| Cas | Inchangé | Non classé | Historique absent/discordant | Renforcé / vide |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 493 | 14 | 4 | 0 / 0 |
| catalog-12-volume-True | 18 | 13 | 0 | 0 / 0 |
| catalog-24-volume-False | 231 | 48 | 38 | 0 / 0 |
| catalog-24-volume-True | 61 | 53 | 40 | 0 / 0 |
| catalog-24-volume-True-order | 70 | 57 | 39 | 0 / 0 |
| catalog-24-volume-True-transform | 85 | 54 | 40 | 0 / 0 |
| catalog-24-volume-False-mixed | 267 | 31 | 6 | 0 / 0 |
| catalog-24-volume-False-order | 211 | 58 | 41 | 0 / 0 |
| catalog-24-volume-False-transform | 202 | 54 | 43 | 0 / 0 |
| catalog-24-volume-True-mixed | 147 | 26 | 8 | 0 / 0 |

## Limites et prochaine action

Les exemples sont bornés à32 par catégorie et requête ; les compteurs de lectures
scalaires observées couvrent toutes leurs notifications. L'historique n'a aucune
preuve de présence dans le cache agrégé ni de compatibilité avec ses évictions.
442368 octets d'historique,26624 octets de samples chauds et buffer froid hors PMR,
cap privé8 octets ; aucune conclusion sur CPU ou mémoire totale. Aucune source
native livrée modifiée. Le précédent refus froid reste une preuve indépendante.

Suite :intersecter les corners originaux avec les floors certifiés du nœud actuel,
en conservant leur origine. Ne pas déplacer cette origine puis ajouter à nouveau
le rayon. Comparer à max(plancher radial original,somme des floors actuels),pour
ne pas annoncer comme gain une contrainte déjà propagée. Une publication de coût
nécessite toujours le certificat canonique de l'objectif entier.

[WDG §5–6](https://www.ijcai.org/proceedings/2019/0063.pdf) et
[CBSH2-RTC auteurs](https://github.com/Jiaoyang-Li/CBSH2-RTC/blob/main/src/CBSHeuristic.cpp)
consultés ; les garanties de leurs grilles ne sont pas transférées aux catalogues
finis et corps continus RGN. Aucun code externe copié.
