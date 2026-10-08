# Revue des références et du moteur CBS

Consultation du 8 octobre 2026. Références primaires, pas de classement universel.

| Référence | Garantie ou mécanisme pertinent | Conséquence pour RGN |
| --- | --- | --- |
| [CBS original, Sharon et al. 2015, §4–5](https://webdocs.cs.ualberta.ca/~nathanst/papers/sharon2015cbsjournal.pdf) | Recherche de contraintes, optima de bas niveau, couverture des solutions et priorité admissible ; coût exact au but | Contrôler le moteur, les partitions et l'objectif indépendamment de la vitesse |
| [CCBS, Andreychuk et al. 2019, §3](https://www.ijcai.org/Proceedings/2019/0006.pdf) | Adaptation SIPP et paires de contraintes préservant les solutions en temps continu | Les preuves des contraintes discrètes ne se transfèrent pas automatiquement à la géométrie continue |
| [Améliorations CCBS, 2021, §4](https://cdn.aaai.org/ojs/17338/17338-13-20832-1-2-20210518.pdf) | Priorités de conflits et heuristiques admissibles consommées par l'ordre de recherche | Une borne enregistrée seulement dans un diagnostic ne teste pas son effet sur la recherche |
| [CBSH2-RTC, dépôt de l'auteur](https://github.com/Jiaoyang-Li/CBSH2-RTC) | Priorités cardinales, bypass, CG/DG/WDG, symétries et disjoint splitting | Référence pour les prochaines hypothèses ; vérifier les conditions de preuve de chaque technique avant adaptation |
| [EECBS, article 2021](https://cdn.aaai.org/ojs/17466/17466-13-20960-1-2-20210518.pdf), [code de l'auteur](https://github.com/Jiaoyang-Li/EECBS) | Guidage estimé avec file admissible de contrôle pour la sous-optimalité bornée | Famille bornée distincte ; aucune estimation non admissible dans le mode exact |
| [MAPF-LNS2, article 2022](https://ojs.aaai.org/index.php/AAAI/article/download/21266/21015), [code de l'auteur](https://github.com/Jiaoyang-Li/MAPF-LNS2) | Réparation de sous-groupes et bonnes performances empiriques, sans garanties générales d'optimalité/complétude | Piste de réparation séparée ; aucune publication physique avec collisions résiduelles |
| [CBS-AA, AAMAS2026](https://arxiv.org/html/2603.18866v1) | Contraintes pour actions asynchrones et conditions de complétude des attentes | Occupation des extrémités d'arêtes distincte des corps balayés ; pas de transfert direct |

Lecture du code auteur :[CBS.cpp](https://raw.githubusercontent.com/Jiaoyang-Li/CBSH2-RTC/main/src/CBS.cpp)
et [CBSHeuristic.cpp](https://raw.githubusercontent.com/Jiaoyang-Li/CBSH2-RTC/main/src/CBSHeuristic.cpp)
pour CBSH2-RTC,[cbs.cpp](https://raw.githubusercontent.com/PathPlanning/Continuous-CBS/master/cbs.cpp)
pour CCBS. CBSH2-RTC distingue heuristique rapide héritée (pathmax),heuristique
informée CG/DG/WDG et classification des conflits. CCBS compose l'heuristique
des conflits cardinaux avec le coût des enfants avant insertion. Le présent
essai ne devient pas une implémentation complète de ces variantes :il ajoute
une borne de groupe à la racine,ensuite héritée. Les heuristiques des références
raisonnent aussi sur les contraintes propres aux nœuds descendants. Les profils
RGN précédents n'ont pas trouvé de bypass à coût égal dans leurs préfixes ;
ne pas annoncer cette piste comme une nouvelle découverte ou une absence universelle.

RGN n'est pas une copie de CCBS/SIPP ou CBSH2-RTC. Son domaine de réservations
choisit dans les catalogues fournis et les départs admis dans une fenêtre finie.
Les trajectoires et tests de collision sont physiques ; cela ne rend pas les
départs arbitrairement continus ni les catalogues exhaustifs de tous les chemins.
L'optimalité vérifiée concerne ce domaine admis et cet objectif d'arrivée.

La revue du code livré identifie une boucle de réservations
`searchReservationCbs`, deux domaines de contraintes (catalogue général et
différences temporelles admises), deux stratégies publiques de recherche
(exacte et bornée), des politiques de conflit et des services partagés.
Les domaines ne sont pas des exceptions de scènes. Les noms des six scènes
rejouées n'apparaissent pas dans la logique native de production examinée.

Le graphe d'includes littéraux porte sur 82 headers CBS possédés : 78 atteints
depuis des sources de production potentielles, quatre atteints uniquement
depuis les tests. Les quatre sont le slot du premier scalaire, l'enveloppe à
routes fixes, sa réduction d'objectif et le minimum d'enveloppes. Le premier
est une comparaison de régression contre l'adressage par masque complet ; les
trois autres forment un service d'enveloppes validé hors moteur, déjà décrit
comme tel dans `docs/frameworks.md`. Aucun header sans usage n'est établi ici.
Cette accessibilité ne prouve ni fréquence d'exécution ni utilité de chaque
abstraction ni absence globale de duplication sémantique. Aucun fichier supprimé.

L'essai actif compose la borne de groupe complet et les contributions extérieures
disjointes à la préparation de racine. Le même moteur transmet le maximum
de cette borne et de la borne locale aux descendants. Les coûts, partitions,
clés, solveurs bas niveau, fenêtres et quotas sont conservés. Le diagnostic
est facultatif et ne conditionne plus l'exécution du mode privé actif.
