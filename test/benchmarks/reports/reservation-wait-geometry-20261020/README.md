# Attente réservée et géométrie retenue

Lot PLAN-001 / KIN-001 du 20 octobre 2026. Les cinq catégories ci-dessous sont
validées dans leurs périmètres ; les neuf grands refus Ground restent ouverts.

Le témoin collectif publie ses occupations, puis l'ancien SDK refuse le deuxième
contrôleur au premier pas. Le corps est au repos, son attente couvre le pas,
le terrain l'accepte et `checkStep` accepte sa position immobile. Le refus vient
du garde qui assimile `Path::length == 0` à une trajectoire nulle. Cette métadonnée
reste à zéro dans un chemin construit par la guidance ; elle ne décrit pas sa
géométrie exécutable. La régression retenue reproduit ce refus.

La décision utilise maintenant la longueur de la courbe retenue, ou le calcul
géométrique partagé pour un chemin discret. Courbe : O(1) ; discret à P points :
O(P) temps, O(1) mémoire auxiliaire et retenue, sans allocation ni callback.
Les requêtes de terrain et la reconnaissance d'arrivée gardent leurs coûts
propres. Aucun rayon, budget, défaut, marge, tolérance ou contrat ABI ne change.
Ce correctif ne revendique pas un gain CPU.

## Périmètre de validation

1. Régression rouge/verte et variantes géométriques : 72 configurations croisent
   trois échelles, trois axes, deux sens, linéaire/Hermite et longueur source
   nulle/inexacte. L'attente ne consomme pas la continuation ; le départ reproduit
   exactement les dérivées ordinaires et termine au repos sous rayon réservé exact.
2. Contrats historiques : exécution/récupération/révisions, mouvements pilotés,
   intentions, courbes, corpus Ground/Recast et consommateurs Studio ; ports C,
   Java FFM et publication locale. Les passages sont limités aux tests listés.
3. Revue du propriétaire, inventaire cognitif, sanitaires partiels et mémoire.
   Aucun scan global ou instrumentation complète du SDK n'est revendiqué.
4. Comparaison des anciens benchmarks : mêmes clients protégés et flags, SDK
   de référence `027fde96`, seuils originaux et contrôles de référence conservés.
5. Témoin de publication/exécution native : ordre explicite de fixture,
   occupations de tous les corps, attente réelle, commandes, identité des états,
   collisions continues et révocation. Son statut reste distinct de Studio.

Windows et Linux GCC13 Release : 58 contrats sélectionnés et Java FFM/publication
locale passent par plateforme. Le desktop est reconstruit et trois gardes ciblés
passent, sans session GUI interactive. La remise en forme finale conserve l'objet de test exactement et son
contrat repasse. Les mêmes fixtures finales sont rouges avec l'ancien SDK et
vertes avec le propriétaire corrigé sous Clang/ASan/UBSan partiels. La revue
Clang stricte du propriétaire passe ; complexités cognitives 12 pour l'attente,
15 pour l'exécution. Memcheck sur le contrat GCC/SDK configuré libère ses
6 116 allocations, zéro erreur/fuite. Un seul objet natif change sur 412.
Ces résultats ne qualifient pas le projet entier.

Le témoin Windows/Linux publie 64 occupations / 1 158 points. Il exécute 3 087 commandes
sur 1 029 pas, dont 1 078 attentes, et termine les trois contrôleurs au repos à
54,400003 s dans l'horizon original. Les états complets restent identiques bit à
bit aux continuations correspondantes ; 2 074 464 paires d'intervalles sont
vérifiées exactement. Les trois bindings révoqués refusent toute commande.
Les 5 293 / 8 192 crédits de préparation et l'unique essai par membre sont
conservés. Aucun événement d'arrivée n'est fabriqué dans les acteurs Studio.

![Exécution native et attentes](actual-execution.png)

Trois couleurs : contrôleurs effectivement exécutés ; points : états initiaux ;
étoiles : fins natives au repos ; pointillés : limites de vitesse des profils.
Les autres corps restent immobiles et sont inclus dans l'audit continu, sans
être dessinés. Coordonnées et vitesses proviennent des états réellement appliqués.
Le temps du graphique commence à la publication ; les 54,40 s incluent l'exécution
antérieure capturée dans la scène. Les résultats JSON décodés sont identiques
entre les deux plateformes. L'image a été inspectée après correction de
la légende tronquée dans le rendu initial.

Les 21 contrats de benchmark passent sur référence et candidat ; 20 binaires
sont identiques. `navigation-engine` passe ses dix métriques et son comparatif
original : médianes 32,076 → 32,334 ms, contrôle 32,186 ms. Seuils, clients,
workloads et contrôles de référence sont conservés ; aucun gain CPU revendiqué.

## Profil du témoin complet

[Flamegraph interactif](flamegraph.svg) · [Aperçu](flamegraph.png).
438 échantillons à 49 Hz, zéro perte/pile inconnue. Le binaire client et tous
les faits natifs restent identiques entre exécution ordinaire et profilée.
`executeReservedMovement` représente 26,94 % des échantillons inclusifs ; la
comparaison exacte représente 39,04 %, audit privé inclus. Ces proportions se
recouvrent et ne sont ni des nombres d'appels ni un profil du seul produit.
L'absence de frame visible pour l'attente ne prouve pas un coût nul. Préparation,
contrôles indépendants des 2 074 464 paires et sérialisation sont inclus.

Le profil confirme qu'il faut distinguer la certification indépendante du témoin
et l'exécution produit. Il ne justifie pas une nouvelle optimisation du proposant
comme substitut au propriétaire de continuation/publication encore à livrer.

Le premier prototype de test multipliait vitesse/accélération/jerk par quatre
en conservant les distances de suivi. Sa prévision discrète refuse à 2 048 pas ;
le diagnostic isolé le reproduit sur référence et candidat, avant tout appel au
garde d'attente. Ce refus borné reste à examiner sous KIN-001 ; il ne prouve ni
invalidité des réglages ni absence de solution à un autre quota. Source et reçus
sont conservés. Les variantes de similitude finales mettent aussi les
distances de suivi à l'échelle ; aucun réglage de production n'est modifié.
Le premier build Linux dépasse le lancement court à 240 s pendant la régénération
CMake ; sa reprise utilise le délai standard de développement. Les délais des
tests et les budgets comportementaux restent inchangés.

## Limites de livraison

Le témoin utilise explicitement le contrat cinématique exact du SDK et les rayons
physiques. Il ne réduit pas la marge de récupération CBS demandée : le contrôle
séparé des tubes élargis doit conserver leur refus. Les réservations du corpus
Studio source restent désactivées. Aucune bascule silencieuse n'est ajoutée.

L'ordre de fixture, les préparations conditionnelles et leur propriétaire privé
ne constituent pas un ordonnanceur générique livré. Sélection d'ordre/dépendances,
publication dans les acteurs Studio, permissions, mémoire transversale et physique
hôte restent à contractualiser et valider. Les neuf grands refus Ground restent
ouverts ; ce lot ne ferme aucune case de `remaining.md`.

Les recettes, entrées, résultats, échecs et sources gelées sont dans `evidence.zip`.
Les hashes et périmètres sont dans `qualification.json` ; les sources textuelles
sont comparées après normalisation CRLF/LF. Relecture conservatrice :

```text
python test/benchmarks/reports/reservation-wait-geometry-20261020/verify.py
```
