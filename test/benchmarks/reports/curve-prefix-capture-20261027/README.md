# Préfixes courbes couverts — 27 octobre 2026

KIN-001/ARCH-001/REG-002 ; référence `4fb16ce7`. Une petite branche retournante
restait non consommée par la projection alors que le preview guidait le corps
au-delà. Le nouveau certificat est une condition suffisante conservatrice :
la courbe ajustée complète jusqu'au blocage doit tenir dans la boule de tolérance
de waypoint de l'utilisateur autour de la position courante. Aucun plafond,
mode, défaut, retry ou champ ABI n'est ajouté.

## 1. Propriétaires et preuve

Le localisateur d'arc est partagé avec le sampler ; ordre, ties et interpolation
restent identiques. `PrefixCapture` lit seulement la courbe immutable. Son
implémentation enferme les contrôles de Bézier restreints dans des intervalles
binary64 et ajoute une borne d'erreur d'évaluation binary32. Un préfixe extérieur,
une preuve partielle, un overflow possible ou un mode d'arrondi non supporté
conserve la projection de branche. Le preview virtuel n'acquiert pas ce droit.

Le producteur transmet une proposition privée dans les owners existants ; le
checkpoint restaure le curseur lors d'un refus, l'admission reste atomique et le
contrôleur conserve seul l'autorité d'exécution. La preuve de préfixe ne certifie
ni collision, ni monde/source courant, ni arrivée physique. Les contrôles du
support balayé, des dérivées réelles et du freinage terminal restent obligatoires.
K spans/A échantillons : O((K+1) log A) lectures, O(K) calculs fixes et O(1)
espace auxiliaire/retention ; aucun callback, allocation ou crédit supplémentaire.

## 2. Régressions géométriques et physiques

Par OS : 96 variantes de hulls sur quatre familles, axes/sens/repères/échelles,
refus de préfixes extérieurs et d'arrondi ; 144 parcours en support ouvert à rayon de corps positif,
deux politiques/cadences. Normes double V/A/J et dérivées réellement produites,
arrivée au repos sous le plafond original de 2 048 pas. Trois contrats ciblés
passent. Les douze entrées originales passent de 0/12 à 12/12 arrivées en 72–73 pas.
Un bulge Hermite a ses deux endpoints à 1,00778 du centre, dans le rayon 1,01,
mais son intérieur atteint 1,07369 : le certificat refuse. Les modes non-nearest
sont refusés sans changer l'arrondi appelant. Le contrat permanent échoue au
plafond original après substitution du seul ancien producteur et de son header
de projection dans le SDK courant ; ce contrôle ne prétend pas rejouer un ancien
SDK complet. L'échec sur SDK complet et le contrôle historique restent dans
le rapport précédent ; l'empreinte du SDK avant ce lot est conservée séparément.

![Douze entrées natives originales](prefix-capture.png)

Légende : arrivées au repos / six variantes par repère ; 2 048 désigne le
plafond atteint avant correction, pas une arrivée. La sonde originale a un
rayon de corps nul ; les 144 parcours permanents utilisent un rayon positif.

## 3. Consommateurs et corpus historiques

Par OS : neuf consommateurs directs passent, puis Dungeon et Undulating walk.
Undulating links reste rouge : après huit requêtes monolithiques contrôlées
(quatre arrivées physiques/quatre refus initiaux) et deux arrivées streaming,
la politique identité épuise le budget de recherche. Le diagnostic
sans Engine/contrôleur/mouvement reproduit le même refus : source streaming,
phase 0, cas 2, status 4, « multi-domain expansion budget exhausted » ; la requête
sans callback réussit (`expandedNodes=17`, polygones de corridor Ground,
pas expansions du graphe multidomaine). Ce refus distinct n'est pas supprimé ou
transformé en succès. Les anciens départs physiques refusés restent conservés.
Les bilans complets sont identiques sur les deux OS : Dungeon 30 arrivées/2
refus initiaux, walk 14/18, links 6/4 avant le refus de requête. Les sorties
complètes CTest sont conservées : le JUnit tronque les sorties passantes à
1 024 octets et ne suffit pas à recomposer ces comptes. Sur les 15 contrats
ciblés par OS, 14 passent et links reste rouge. Les trois retours rapides finaux
passent aussi après extension des fixtures ; aucun rejeu des 12 autres requis,
SDK inchangé au bit près. Aucune campagne Java/Studio/GPU ou qualification
globale déduite.

## 4. Revue, mémoire et coût

Les cinq unités passent la configuration Clang stricte et le contrôle cognitif
à 25. Les constats initiaux de dépendances des fixtures et l'ancien include
unused sont conservés avec les échecs de lancement/compilation initiaux.
Memcheck : 12 parcours supplémentaires au repos, 434 allocations/libérations,
173 536 octets alloués au total, zéro erreur/fuite. Callgrind mesure 411 848 591
instructions sur ces parcours, dont 3 347 337 (0,81 %) inclusives dans
PrefixCapture ; la prévision reste la charge principale. Ce profil ne mesure
ni durée CPU réelle ni amélioration globale.

Sur 428 membres de chaque SDK, seuls le sampler et le producteur changent,
avec un membre ajouté pour le certificat ; aucun autre noyau n'est modifié.
Les trois objets de benchmark sont identiques à leurs références. Le binaire
path-following reste identique : pas de mesure répétée. Navigation-engine et
avoidance passent les plafonds absolus, ressources/résultats et huit triplets
référence/candidat/contrôle du framework de régression, sans modifier la politique.
Médianes de processus : 35,685→37,346 ms et 64,360→64,596 ms ; contrôles
référence 37,435/64,836 ms, conformes aux mêmes limites. Aucun gain revendiqué.
Les étapes de configuration Linux (retour initial 1 475,58 s, dont build
1 075,22 s) restent dans les reçus ; arbre/outils réutilisés, aucune copie SDK.

Les anciennes propositions restent conservées : capture inconditionnelle rejetée car elle
perd un ancien replan ; capture seulement au blocage intégrée avec sa condition numérique conservatrice.
Les limites de l'arithmétique sont détaillées dans numeric-contract.md.

## 5. Limites et suite

Remaining reste 126/222 cochés, 96 ouverts ; aucun ticket global clos. Les
historiques hors ce périmètre, actions/mutations/providers et corps non sphériques
restent ouverts. Prochaine unité : qualifier le contrat de coût de la requête
streaming avec liens et son budget d'expansion, sans relever les seuils ni
modifier le mouvement pour masquer son refus. Le mode exact CBS conserve ses
refus documentés et n'est pas une condition de clôture de ce lot.

Validation conservée dans `evidence.zip`, empreintes dans `qualification.json`.
Exécuter `python verify.py --check-source` depuis ce dossier pour vérifier aussi
les sources courantes ; sans cette option, la preuve reste datée et indépendante
des changements futurs. Les recettes et profils sont conservés ; les binaires
provisoires et références de comparaison terminées sont retirés après vérification.
Voir `storage.json` pour le bilan, sans promesse de contraction du VHD.
