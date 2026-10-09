# Supports CBS construits à la demande — 9 octobre 2026

PLAN-001 / ARCH-001. Composition privée testée, **aucune activation de production**.
Les groupes choisis et les bornes complètes restent exactement ceux du
[lot immédiat](../cbs-support-selection-20261008/README.md) au commit `246c3abb`.
Le compteur mesure le travail payé, pas la durée CPU. Les huit refus exacts de
production restent ouverts ; les résultats ci-dessous ne ferment pas PLAN-001.

## Architecture et contrats

L'admission des certificats est mutualisée dans un token immuable de racine :
inconnu, NoPath, normalisé et hors grille sont refusés avant utilisation. Le token
conserve la preuve de grille et compare le coût courant sur cette même preuve.
L'ancien adaptateur de contacts et les collecteurs utilisent ce contrat commun.
Le constat de duplication du lot précédent est réparé dans cette composition
privée ; aucun scan global ARCH-001 n'est annoncé.

La collecte conserve seulement les opportunités payées (acteurs, masques de
routes, ticks zéro, coût admis). Un accès PMR de portée requête construit le
support natif une seule fois, lorsqu'une union disjointe le demande. Les entrées
ne se déplacent plus après construction de l'accès : les pointeurs empruntés
restent stables. L'inconnu est mémorisé séparément du support complet vide.
Les exceptions propagées ne remboursent pas le travail et ne publient rien.
Les supports et leurs opportunités sont détruits avant le sous-solveur.

Le sélecteur immédiat et le différé utilisent le même noyau de parcours canonique
et de compatibilité. Collection, accès, construction native et sélection ont
des contrats explicites indépendants ; la composition choisit ces dépendances.
Le solveur relatif, la borne des paires extérieures et la publication certifiée
existants sont réutilisés. Aucun algorithme géométrique n'est copié, aucun nom de
scène ni configuration de fixture n'intervient dans le comportement. Une union
incompatible sert uniquement à choisir un groupe, sans fabriquer de supplément
de coût. La sélection canonique ne prétend pas choisir le meilleur groupe.

## Cinq catégories retenues

1. **Oracle indépendant et substitution** : 8 192 graphes par build, deux domaines
   de routes ; 6 518 groupes sélectionnés. Résultat comparé à l'énumération brute
   et à la version immédiate. Windows GCC, Linux Clang/GCC et ASan/UBSan donnent
   32 768 comparaisons. Les ports finis synthétiques consomment le service natif
   de supports ; le véritable départ natif a sa qualification datée dans le
   [lot de supports](../cbs-native-pair-support-20261008/README.md).
2. **Budgets, ownership et capacités** : les 256 points d'interruption et 28
   points d'allocation du cas sélectionné sont tous refusés sans fuite, admission
   de nœud ni résultat partiel. Cinq métadonnées invalides ; support vide et
   chevauchement inconnu. Neuf vérifications d'accès : construction différée,
   appel unique, inconnu distinct, vide complet, pointeurs stables, libération,
   chevauchement évité, compatibilité disjointe inconnue et gain de travail.
   Le cas ciblé passe de 322 à 256 contrôles. Les deux factories conservent huit
   capacités d'observation/publication et quatorze refus par build.
3. **Contrats historiques** : quatre builds conservent les anciens groupes,
   identités, refus et bornes actives : notamment 1 536 optima sous deux politiques
   et 393 216 identités retenues. Ce scope privé compilé n'est pas un nouveau
   passage du CTest CBS/Recast ou de Java. Les sorties initiales précèdent l'ajout
   du test de compatibilité inconnue ; les quatre builds `*-final` l'incluent.
4. **Studio physique** : 54 replays nouveaux : dix catalogues sous ancien contact
   (admission mutualisée), différé observé et différé actif ; douze anciennes
   scènes sur quatre topologies sous les deux modes différés. Les dix contacts
   restent identiques hors temps au lot précédent. Les douze scènes historiques
   arrivent et conservent leur objectif exact. Douze replays supplémentaires
   comparent six variantes aller/retour de corps, dynamique et ordre au binaire
   de contrôle précédent gardé par SHA. Arrivées, sécurité et objectifs exacts
   sont conservés. Les anciens contrôles et immédiats sont réutilisés avec leurs
   preuves, sans être présentés comme de nouvelles exécutions.
5. **Revue et preuves rouges** : revue configurée stricte avec seuil cognitif 17,
   sans nouvelle suppression. Trois mutants compilés sont rouges : normalisé
   admis, inconnu assimilé à incompatible, cache recomputé. Les dependencies de
   main (259) sont gardées à HEAD ;
   81/81 headers privés sont
   atteints par les includes physiques. Copie compilée byte-identique. Ceci ne
   prouve pas une utilisation runtime de tous les outils optionnels du dépôt.

## Travail réellement payé et limite

Le probe inclut collecte, supports, sélection, sous-solveur et composition.
Le compteur d'états inclut les nœuds du sous-solveur. Gain négatif = surcoût.

| Catalogue | Immédiat actif | Différé actif | Contrôles évités | États immédiats | États différés | Arrivés différés |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 12 A | 158860 | 90385 | 68475 | 851 | 851 | 12 |
| 12 R | 104254 | 104266 | -12 | 53 | 53 | 12 |
| 24 A | 242434 | 102358 | 140076 | 271 | 341 | 0 |
| 24 R | 236587 | 74872 | 161715 | 148 | 188 | 0 |
| 24 A mixte | 174666 | 43727 | 130939 | 369 | 462 | 0 |
| 24 A ordre | 242877 | 102883 | 139994 | 256 | 329 | 0 |
| 24 A repère | 239698 | 105841 | 133857 | 264 | 324 | 0 |
| 24 R mixte | 179574 | 57621 | 121953 | 264 | 285 | 0 |
| 24 R ordre | 234118 | 74632 | 159486 | 154 | 201 | 0 |
| 24 R repère | 233847 | 74632 | 159215 | 167 | 217 | 0 |

![Travail et états mesurés](work.png)

A = aller, R = retour ; mixte = profils, ordre = permutation, repère =
transformation. Les couleurs distinguent production, immédiat actif, différé
observé et différé actif ; le trait rouge indique le quota global d'un million.
Les groupes et les bornes calculées sont inchangés. Les huit catalogues exacts
à 24 restent refusés au quota : économie locale et arrivée sont deux critères
différents. Lorsque toutes les opportunités sont consultées, la gestion du cache
peut ajouter quelques contrôles ; ce cas est conservé dans la table.

Les scènes, sorties, logs, sources et refus sont retenus dans `evidence.zip`.
Quotas, options, capacités natives et obstacles restent ceux des entrées réelles.
La relaxation des différences entre participants n'est pas un plan de mouvement
complet. Aucune campagne CPU/RSS contrôlée, GUI desktop, Java ou Recast externe
n'est qualifiée pour cette composition privée ; les temps bruts restent bruts.

## Décision suivante et sources

[Li et al., IJCAI 2019](https://www.ijcai.org/proceedings/2019/0063.pdf) séparent
borne peu coûteuse et évaluation différée d'une heuristique plus informative.
[Shen et al., ICAPS 2023](https://jiaoyangli.me/files/ShenICAPS23.pdf) évaluent
les clusters avec une sous-recherche limitée et une borne de frontier ouverte.
Notre cache à la demande n'est pas leur implémentation MDD/bypass.
La [notice des auteurs, Lee et al., 2026](https://pure.kaist.ac.kr/en/publications/in-depth-cluster-conflict-based-search-for-multi-agent-path-findi/)
décrit aussi le choix de l'agent de référence et l'équilibre du coût de détection
de clusters. Seul le résumé institutionnel a été consulté : aucune
implémentation ni vitesse transférée à RGN. Les scopes de lecture sont retenus
dans `research.json`, sans classement d'un solver universellement meilleur.

La sélection du premier groupe ne donne ici qu'un faible renforcement de borne.
Comparer une sélection mieux informée avec le même oracle, puis qualifier un
contrat de borne minimale de frontier partielle dans le noyau partagé : arrêt
uniquement entre expansions entièrement terminées, couvertures exhaustives,
ordre exact, preuve de grille et distinction borne/optimum/NoPath. Ne jamais
convertir une exception de quota en optimum ou borne certifiée.

La référence Linux immuable reste `2c63cb3b8df26c6cb58b41d19d792d3b6e17cabe`.
Ses SHA et commandes sont conservés ; les producteurs recopient leurs rapports
dans le dépôt dans le même processus WSL. Les binaires restent dans le stage
local, avec SHA, sans copies supplémentaires dans Git. Aucun ticket clos.
