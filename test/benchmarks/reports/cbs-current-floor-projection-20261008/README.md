# CBS : projection correcte sur les floors actuels du nœud

PLAN-001 / ARCH-001, 8 octobre 2026, parent `f9a934a489a3fd783aa33f1c1ecfe48919457345`.
Diagnostic privé uniquement ; aucune source native livrée modifiée, aucun ticket clos.

## Résultat et décision

1 renforcements, 0 projections vides,
1784 projections inchangées et 408 non classées
sur les lectures scalaires corrélées. Les absences/discordances de l'historique
restent 259 inconnues supplémentaires. Ces compteurs couvrent
les notifications scalaires observées, pas les hits agrégés ni historiques écrasés.
Deux cas12 arrivent et huit cas24 exacts restent au million de contrôles ; les
20 replays sont identiques aux historiques hors temps. Ne pas activer cette
projection seule au vu du gain limité. Les bornes sont des preuves de relaxation,
aucun coût canonique de l'ensemble des agents n'est publié par le diagnostic.

## Cinq catégories

1. Contrat et architecture :un kernel entier partagé projette les deux corners
   d'origine dans l'intervalle L≤x−y≤U et les floors certifiés actuels. Une politique
   typée consomme ce kernel, distincte des classifications complète/composante et
   de l'observateur/I/O. La requête certifie ses floors sur les mêmes routes fixées,
   fenêtre et snapshot. Le rayon conserve son origine ; seules les coordonnées
   des corners sont maximisées avec les floors. La projection est comparée à
   max(floor radial original,somme des floors effectifs actuels),pour ne pas
   réannoncer une contrainte déjà propagée comme gain. Zéro mutation de matrice,
   Node ou cache,aucun solve supplémentaire ; preuve locale seulement.
2. Oracles :136530 optima indépendants énumèrent origines,rayons,floors actuels
   et intervalles,m≤4. Ils vérifient minimum/statut et substitution de l'ancien
   kernel quand les floors restent identiques. Régression originale :origine(0,0),
   rayon2,floors(2,2) donne4,et non6 ; les floors hors fenêtre restent inconnus.
   197676 anciens optima,262144 entrées physiques/plafonds finis-infinis/trois
   échelles,2096 DBM/quatre layouts/deux orientations,ports/historique/admission
   et interruption rejoués. Dix-huit contre-exemples du vrai kernel de paire,
   fenêtres8/12/24,échelles.125/1/16 et orientations inversées :la borne radiale
   donne5 ticks sous un intervalle où l'énumération physique donne7 ; la fenêtre
   large donne5. Cela prouve une faiblesse de la relaxation,sans attribuer à ces
   fixtures les huit refus historiques ni invalider la borne sûre.
   GCC13 Windows,Clang22/GCC13 Linux,ASan/UBSan :quatre builds NDEBUG/Werror.
3. Revue stricte native/fixtures≤17,sans nouveau suppressor. Trois mutants
   compilables rouges :origine déplacée,floors actuels ignorés,gain déjà propagé
   compté à nouveau. Sources finales identiques aux quatre builds ; tous les
   headers natifs et la TU identiques à la bibliothèque/revue. La fixture finale
   ajoute les contre-exemples physiques après le build ; son erreur initiale
   de déclaration auto multitype et sa source sont conservées,aucune qualification
   de cet échec. Guards source,commandes,CRC et SHA conservés.
4. Anciens consommateurs :21 CTest CBS/Recast relinkés ; cinq de ces contrats
   recompilés contre les nouveaux headers puis exécutés. Dix CSV Dungeon/Undulating
   ordinaires et groupes2/4/8/16 ; mondes originaux/édités et aller/retour vérifiés
   sur chaque CSV. La recompilation est distincte de la réutilisation d'objets.
5. Studio :20 replays exacts,deux12 et huit24 par variante,ordre/corps mixtes/
   transformations/aller-retour. Sécurité et caps1000000/4096/64MiB conservés,
   facteur1. Toutes les métriques hors temps restent identiques aux historiques.
   Figures du renderer partagé,sources natives,bleu=arrivée/rouge=quota et axes
   communs par figure. Java,desktopGUI et timings contrôlés non rejoués.

| Cas | Inchangé | Non classé | Renforcé | Vide |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 492 | 14 | 1 | 0 |
| catalog-12-volume-True | 18 | 13 | 0 | 0 |
| catalog-24-volume-False | 231 | 48 | 0 | 0 |
| catalog-24-volume-True | 61 | 53 | 0 | 0 |
| catalog-24-volume-True-order | 70 | 57 | 0 | 0 |
| catalog-24-volume-True-transform | 85 | 54 | 0 | 0 |
| catalog-24-volume-False-mixed | 267 | 31 | 0 | 0 |
| catalog-24-volume-False-order | 211 | 58 | 0 | 0 |
| catalog-24-volume-False-transform | 202 | 54 | 0 | 0 |
| catalog-24-volume-True-mixed | 147 | 26 | 0 | 0 |

## Limites et suite

Historique de diagnostic indépendant2048 entrées/442368 octets,128 exemples
chauds/26624 octets plus buffer froid hors PMR ; quatre compteurs courants ajoutés,
cap privé8 octets. Aucune qualification CPU ou mémoire totale. Exemples bornés,
hit agrégé/absence/discordance/interruption inconnus. Pas d'ABI public,nouveau
mode Java ou fichier inutilisé sous native/main. Aucun progrès universel démontré.

Prochaine action :une preuve de paire locale au nœud doit rechercher les départs
relatifs autorisés par son intervalle,en réutilisant l'oracle physique partagé
et en facturant son travail. Retenir le contre-exemple5→7 comme régression initiale.
Son identité doit inclure contraintes/routes/floors/cap/snapshot ; ne jamais
écrire ce résultat dans les caches actuels sans intervalle. Une publication de
borne doit évaluer le fold canonique de tous les acteurs via le contrat existant.
Une relaxation de paire n'est pas une solution ni une preuve d'optimalité globale.

[WDG §5–6](https://www.ijcai.org/proceedings/2019/0063.pdf) et
[CBSH2-RTC auteurs](https://github.com/Jiaoyang-Li/CBSH2-RTC/blob/main/src/CBSHeuristic.cpp)
consultés :leur solve2Agents reconstruit les contraintes du nœud et leur clé de
mémoïsation dépend de ces contraintes. Le diagnostic RGN conserve uniquement
les preuves d'origine ; il ne constitue pas ce solveur conjoint. Les garanties
sur grilles ne sont pas transférées aux catalogues finis/corps continus.
