# Sélection CBS par supports natifs — 8 octobre 2026

PLAN-001 / ARCH-001. Le sélecteur est branché dans une composition **privée**,
mesurée sous les quotas d'origine. Aucun mode de production, ABI ou algorithme
Java n'est ajouté. Les huit grands refus exacts de production restent ouverts.
La réussite des contrats ci-dessous ne qualifie pas leurs arrivées physiques.

## Contrats et architecture

La collection lit uniquement des minima complets réellement conservés pour les
masques du même état racine, avec minima de ticks zéro. Elle décline les entrées
absentes, normalisées, NoPath, hors grille et non positives. Les supports complets
sont construits par le service natif du lot précédent ; aucun noyau de collision,
énumérateur de départ ou solveur CBS n'est recopié. Toute la collecte utilise les
ports de départ, objectif, géométrie, contrôle et mémoire de la requête réelle.

Une stratégie indépendante choisit la première union canonique de deux supports
disjoints incompatibles. Un résultat inconnu pour chevauchement ne devient pas
une obstruction. Un support complet vide exclut seulement ce coût. La sélection
ne calcule aucun supplément de coût et ne publie aucun NoPath.

La composition choisit collection, sélection, oracle de groupe et politique de
publication via leurs contrats. Le solveur de groupe existant calcule le coût
joint ; la composition existante des paires extérieures fournit la borne totale.
La borne exacte de racine est transmise aux descendants par le mécanisme partagé.
Les supports PMR temporaires sont détruits avant le solveur de groupe. Aucune
identité de scène, coordonnée, nombre d'agents ou ordre d'entrée n'est branché
dans le comportement. Les boucles sont génériques et intégralement payées.

Ce sélecteur explore une opportunité et n'affirme pas choisir le meilleur groupe.
Sa stratégie canonique peut changer sous permutation des identités. Cela ne
change pas le contrat d'admissibilité de la borne ni le coût exact attendu.

## Cinq catégories retenues

1. **Sélection indépendante** : 8 192 graphes par configuration, deux domaines
   de routes, 6 518 sélections, comparés à une énumération brute des options de
   paires. Les ports sont des oracles finis synthétiques ; le service de supports
   est natif. Windows GCC, Linux Clang/GCC et ASan/UBSan : 32 768 comparaisons.
   La qualification du véritable départ natif appartient au
   [lot précédent](../cbs-native-pair-support-20261008/README.md), inchangé ici.
2. **Refus et publication** : chaque point des 322 interruptions et des 39
   allocations est refusé, sans résultat partiel, fuite ou admission de nœud.
   Cinq types de métadonnées invalides, support complet vide et chevauchement
   inconnu restent distincts. Les deux nouvelles factories passent huit variantes
   d'observation et quatorze refus par build ; publication, appel unique, absence
   d'observateur, erreurs host et plafonds mémoire/nœuds restent vérifiés.
3. **Régression historique** : les contrats de groupes, identités, bornes actives
   et anciennes stratégies passent sur les quatre configurations. Ils conservent
   notamment 1 536 cas d'optimum sous deux politiques, 393 216 identités et les
   anciens graphes finis. Il s'agit de ces contrats privés compilés, pas d'un
   nouveau passage du scope CTest/Java complet.
4. **Studio réel** : 76 replays : dix grands catalogues sous quatre compositions,
   puis douze scènes historiques sur quatre topologies sous trois compositions. Production,
   anciens contacts, supports observés et supports actifs sont distingués.
   Les 22 contrôles conservent tous les champs non temporels historiques ; les
   six anciens contacts déjà mesurés restent identiques. Douze replays nouveaux
   couvrent six scènes, aller/retour, taille du corps, dynamique et ordre cyclique.
   Les douze scènes historiques et six scènes nouvelles arrivent, restent sûres et les
   six nouveaux objectifs exacts sont identiques au contrôle. Les grands refus
   sont conservés, jamais convertis en passes d'arrivée.
5. **Architecture et preuves rouges** : revue stricte, complexité cognitive ≤17,
   aucune nouvelle suppression. Deux mutants compilés sont rouges : acceptation
   d'une entrée normalisée et traitement d'un chevauchement inconnu comme conflit.
   Le premier essai du second mutant survivait : le test de chevauchement manquait.
   Ce trou de validation a été corrigé et les quatre derniers builds le couvrent.
   259 dépendances de main vérifiées à HEAD ;
   74 headers privés atteints par les includes de la
   translation physique, copie compilée byte-identique au candidat. Ceci ne
   certifie pas une utilisation runtime de tous les outils optionnels historiques.

La revue sémantique relève une extraction encore requise sous ARCH-001 et
PLAN-001 : le prédicat d'admission des certificats positifs est répété entre
le nouveau collecteur et l'ancien adaptateur de contacts. Cette composition
reste une expérience conservée, sans intégration dans la production. Mutualiser
ce prédicat dans la prochaine construction paresseuse et conserver les mêmes
refus ; la revue stricte seule ne clôt pas ce constat architectural.

## Mesure aux quotas inchangés

États admis et travail du probe racine (sélection, supports, solveur, composition).
Le compteur d'états inclut aussi les nœuds du sous-solveur de groupe.
Un état admis n'est pas une arrivée. Les valeurs de gain sont en secondes de
somme d'arrivées ; `None` signifie aucune borne composée complète publiée.

| Catalogue | Production | Contacts | Observation | Actif | Travail racine actif | Gain de borne | Arrivés actifs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 12 A | 817 | 851 | 851 | 851 | 158860 | 0.08333333767950535 | 12 |
| 12 R | 53 | 70 | 53 | 53 | 104254 | None | 12 |
| 24 A | 369 | 349 | 271 | 271 | 242434 | 0.4333333559334278 | 0 |
| 24 R | 191 | 196 | 148 | 148 | 236587 | 0.06666667014360428 | 0 |
| 24 A mixte | 486 | 483 | 376 | 369 | 174666 | 0.05000000260770321 | 0 |
| 24 A ordre | 349 | 332 | 256 | 256 | 242877 | 0.4333333559334278 | 0 |
| 24 A repère | 339 | 331 | 264 | 264 | 239698 | 0.4333333559334278 | 0 |
| 24 R mixte | 275 | 300 | 268 | 264 | 179574 | 0.18333334289491177 | 0 |
| 24 R ordre | 202 | 208 | 154 | 154 | 234118 | 0.06666667014360428 | 0 |
| 24 R repère | 224 | 223 | 167 | 167 | 233847 | 0.06666667014360428 | 0 |

![États et travail payés](work.png)

Légende : A = aller, R = retour ; « mixte » varie les profils, « ordre » permute
les agents et « repère » transforme les coordonnées. Les quatre couleurs
identifient les compositions indiquées au-dessus ; le trait rouge est le quota
global de travail.

La variante active refuse 8 des dix grands catalogues.
Les sorties réelles, scènes, logs et refus se trouvent dans `evidence.zip`.
Les capacités de repos, les obstacles extérieurs et la géométrie viennent ici
des ports de la requête Studio réelle, contrairement au holding élargi du banc
géométrique précédent. Les différences entre participants restent relaxées dans
les supports ; la projection n'est pas présentée comme un plan complet.

Les temps bruts sont conservés mais aucune campagne CPU/RSS contrôlée n'est
qualifiée. Java, interface desktop et corpus externe Recast ne sont pas rejoués
pour cette composition privée sans activation. Le dernier scope historique
Linux interrompu du lot précédent ne devient pas une réussite par ce rapport.

## Sources primaires et décision suivante

[Li et al., IJCAI 2019](https://www.ijcai.org/proceedings/2019/0063.pdf) discutent
le coût des heuristiques WDG, leur évaluation paresseuse et l'héritage des bornes.
[Shen et al., ICAPS 2023](https://jiaoyangli.me/files/ShenICAPS23.pdf) séparent
détection de clusters, bypass à coût égal et amélioration de borne avec un sous-CBS
limité. Notre sélecteur n'implémente ni leur propagation MDD ni leur bypass.

Interprétation RGN : le coût d'une détection plus forte doit être comparé au
travail conservé pour la recherche. Étudier ensuite une construction paresseuse
des supports et une sélection de groupe mieux informée, avec le même oracle et
les mêmes garanties de provenance. Un arrêt sur quota reste un refus ; un futur
contrat de borne de frontier partielle doit être prouvé séparément avant usage.

Les exécutables et archives de compilation sont conservés dans le stage local,
avec leurs SHA et commandes dans le ZIP ; ils ne sont pas multipliés dans Git.
La référence immuable est `2c63cb3b8df26c6cb58b41d19d792d3b6e17cabe`.
Les campagnes WSL recopient les résultats dans le dépôt dans le `finally` du
même processus. Les sorties préliminaires refusées restent séparées des preuves
finales ; aucun log historique n'est reconstitué.
