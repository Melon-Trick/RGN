# Réparation physique d'arrêt — 27 octobre 2026

Depuis `52d3031a`, sous KIN-001/ARCH-001/REG-002. **Les six immobilisations du
préfixe de freinage sont corrigées : 24/24 arrivées Ground par OS, contre 18/24.**
La paire Recast, dans les deux sens et mondes initial/édité, passe de **6/8 à 8/8**
avec les deux politiques. Les quotas, tolérances, identités et défauts sont inchangés.

## Cause et contrat

Le premier pas nominal était valide ; le premier pas de freinage prévu sortait
du support après arrondi XY à grandes coordonnées. Sa réparation exigeait de
réduire la distance à sa cible, pourtant égale à la pose courante : aucun voisin
non nul ne pouvait satisfaire cette condition. Le suivi et l'arrêt n'ont pas
le même objectif géométrique. Le défaut se reproduit sans CBS, action ou Engine,
sur un demi-espace diagonal et un état cinématique observé admissible.

Le même fait d'arrêt est maintenant transmis à la mise en forme et au certificat
arrondi. Un arrêt explicite, terminal ou de support répare sa **réponse physique**
dans le stencil existant, sans projection vers le look-ahead ni progression
impossible vers sa pose. Le suivi conserve ses projections et son progrès vers
la cible. Chaque voisin garde les mêmes contrôles de vitesse, accélération,
jerk et balayage réintégré. Un échec refuse ; aucun arrêt instantané ou arrivée
n'est inventé. La première réponse certifiée est retenue, sans promesse d'arrêt
optimal en temps/distance ; l'élan et le jerk peuvent imposer une accélération
transitoire. Les modèles pilotés et leurs capacités restent distincts.

| Contrat | Propriétaire existant |
| --- | --- |
| Intent / Candidate | `StepIntent`, `makeIntent`, mise en forme privée |
| Certificate | Enveloppe cinématique, pas arrondi et support retenu ; politique de prévision choisie |
| Admission | Transaction du contrôleur et commit après certification |
| ExecutionAuthority | Contrôleur existant ; l'hôte applique et observe |

Aucune nouvelle interface publique, donnée retenue ou allocation. Les tailles
C++ restent 368/760 ; formats C/Java et configuration inchangés. Avec extent L,
le suivi garde M=8 grilles, O(M(2L+1)³) candidats ; l'arrêt ne répète pas huit fois
sa grille identique, O((2L+1)³), au plus 729 à L=4. Les deux rangées du helper
coûtent O(L) pile, O(1) mémoire retenue. Géométrie, callbacks, allocation éventuelle
de l'oracle et destruction gardent leurs coûts ; les crédits ne sont pas remboursés.
Ce correctif autorise un travail physique précédemment refusé, sans gain CPU annoncé.

## Cinq catégories ciblées

1. **Régression minimale.** Avant : refus au premier arrêt à ±5000, repos en trois
   commandes près de zéro. Après : arrêt physique en six commandes à ±5000,
   toujours en trois près de zéro. Le programme permanent échoue sur le SDK
   parent. 216 variantes passent par OS : trois échelles, quatre rotations,
   trois permutations d'axes, trois origines et deux rayons, dont positifs.
   Dérivées, intégration et support sont vérifiés indépendamment à chaque pas,
   route conservée et aucune arrivée déclarée. Le plafond vérifié est de deux
   tentatives ordinaires, chacune un sweep nominal et 729 voisins au maximum.
2. **Parcours et historique.** La matrice Ground passe à 24/24 par OS ; toute
   immobilisation est désormais un échec de test, sans exception par politique
   ou repère. Sept CTests directs par OS couvrent aussi les consommateurs
   historiques et les quatre familles de trajectoires. Windows les compose en
   trois puis quatre contrats ; Linux en sept. Après la revue, seul le contrat
   du contrôleur est relancé par OS pour une conversion explicite de type dans
   l'assertion de quota, sans changement de valeur ; SDK bit à bit identiques
   avant/après cette finition. Aucun plafond CTest relevé.
3. **Recast et conservation.** Avant Linux : deux `brakingPrefix` avec action
   restent en mouvement à 16 384 pas, action acquittée, à 18,4449329 m du but.
   Après Windows/Linux : huit arrivées. Suivi : 832/5 082 pas ; freinage :
   838/5 082. Sans action, ce dernier demande quatre pas de plus qu'avant (834),
   avec réponse d'arrêt réparée et distance finale 0,168489248 contre 0,181490988 ;
   mêmes configurations de route et seuils. Les trajectoires exécutées ne sont
   pas déclarées identiques. Les 64 parcours ordinaires/12 142 commandes et
   512 observations publiques Linux, eux, restent **entièrement identiques**, même
   les tailles en tête du flux. Les anciennes preuves 18/24 et 4/4 restent datées.
4. **Revue, mémoire, profil.** Trois unités passent la configuration stricte.
   Memcheck des seuls 216 arrêts : 1 514 allocations/libérations, 271 360 octets
   cumulés, zéro erreur/fuite. Callgrind : 13 670 831 instructions, 51,01 %
   inclusives dans `certifyRoundedStep`, 12,58 % dans `Vec3::finite` ; ces coûts
   inclusifs ne s'additionnent pas et ne sont ni des cycles ni un gain mesuré.
   Profil brut compressé et annotation inspectés. Les anciennes dettes cognitives
   (follower113, fixture59, six conversions exactes à expliciter pour le scan
   spécialisé) restent ouvertes ; aucune revue transversale propre annoncée.
5. **Coût des consommateurs.** Workloads, objets et seuils inchangés. Deux ELF
   modifiés passent leurs contrats absolus et huit triplets à références stables :
   navigation-engine 31,496010→31,002776 ms sous 36,496010 ; avoidance
   65,584105→63,875917 sous 72,142515. Le troisième, path-following, est **identique**
   au bit et n'est pas remesuré. Aucun gain CPU général ni épuisement des
   optimisations déduit. Pas de campagne Java, Studio, GPU ou corpus sans rapport.

## Trace native

![Freinage prévu sur la feuille Ground capturée](speeds.png)

Orange : ancien propriétaire de pas, compilé contre le layout correspondant et
lié devant le SDK courant ; 32 commandes de maintien au départ, à 18,4449329 m.
Ce contre-factuel isole un propriétaire et ne prétend pas qualifier un SDK parent
complet. Bleu : 1 997 commandes, arrivée au repos à 0,241749421 m sous la tolérance
0,25. Chaque pas émis est contrôlé contre support et limites ; Python ne calcule
aucun mouvement. Ligne grise : recommandation maximale de route, 1 m/s ; borne
corporelle V=4, A=12, D=16, J=96, rayon0/hauteur2 et dt=1/32 s indiqués en légende.
La durée orange est celle d'une trace interrompue, pas un temps d'arrivée.

Hypothèses : intégrateur cinématique ordinaire, observation compatible et support
retenu stable, corps sphérique/inset selon son contrat. Actions cinématiques de
fixture en 32 pas et acquittement explicite ; **physique hôte non simulée**.
Ni contacts, avoidance future, mutations, formes non sphériques ni jerk continu
ne sont qualifiés par ces tests. Un horizon fini ne prouve pas l'arrêt au-delà.

Prochaine action : expliciter les six conversions exactes du helper cinématique,
puis requalifier le diagnostic conservé V8/A16/D16/J32 et auditer les critères
de clôture des enveloppes natives. 125/222 cases cochées, 97 ouvertes, 11 tickets
globaux ; aucun critère global n'est fermé sur cette seule campagne.

## Reproduction et rétention

Utiliser `tools/test/development.py --scope path-tracking --scope discrete-frontier
--scope controller-lookahead` avec le build existant. Les recettes archivées
conservent la composition Windows, le retour de revue ciblé et tous les essais
incomplets : premier warning de fixture corrigé sans suppression, puis multiplication
à typer explicitement après les sept passages Linux. Les paramètres restent fixes.

Vérifier les preuves sans rebuild ni nouvelle mesure :

```sh
python test/benchmarks/reports/braking-response-lattice-20261027/verify.py --check-source
```

`evidence.zip` conserve entrées, sources avant/après, recettes, sorties et profils.
Les exécutables générés et le bundle binaire de comparaison close sont retirés
après vérification ; empreintes, métadonnées et commandes restent disponibles.
Les SDK courants sont réutilisés. Aucun writer/cache persistant de production
n'est ajouté ; le nettoyage ne vise que les scratchs propriétaires clos.
