# Propriétés terminales composées du même rejeu physique

1er novembre 2026, ARCH-001/KIN-001. Sources de référence `4285d1a40` ;
le commit documentaire intermédiaire `6006f4021` ne change pas leur comportement.

Le consommateur privé Ground sépare les vérifications de chaque pas et la
propriété terminale. `GroundContinuationSteps` possède les contrôles natifs
des dérivées réelles et du support balayé, ainsi que leurs compteurs factuels.
`GroundPhysicalContinuation<Rule>` satisfait le port statique existant
`PhysicsContinuationPolicy` ; la composition choisit une règle pure :

- `GroundRestRule` exige vitesse finale nulle et accélération finale nulle ;
- `GroundArrivalRule` ajoute la région du but résolu et réutilise ce même repos.

La première propriété n'autorise aucune conclusion d'arrivée. Le repos observé
sur un rejeu fini n'est pas une garantie de résistance aux perturbations futures.
La source fermée, le replay et ses coûts restent au noyau existant ; World garde
seul l'application. Les adaptateurs ne possèdent ni grant ni source exécutable.
La fixture continue à utiliser le même adaptateur d'arrivée, avec son constructeur
historique ; les lecteurs des compteurs passent par leur propriétaire `steps`.
Il n'y a ni nouvelle stratégie publique ni moteur parallèle ni chemin remplacé
conservé. C++, C, Java et Studio publics sont inchangés.

Les valeurs de règle sont possédées ; les emprunts profil/support ne durent que
le replay synchrone. Pas de nouveau callback, allocation, historique ou bus.
Le forwarding et les propriétés pures ont un coût propre O(1) en temps/espace ;
le solveur, l'oracle, les allocations et la récupération gardent leurs contrats
de coût. La valeur d'arrivée mesure72 octets et celle de repos56 sur chaque OS.
Aucun gain de CPU/RSS ou optimisation d'algorithme n'est annoncé.

## Qualification limitée au composant modifié

Trois seuls CTests par OS : `rgn.lab-physics-branch`, `rgn.lab-terminal-linear`,
`rgn.lab-terminal-natural`, via `tools/test/development.py` et les scopes
`lab-physics-branch` + `lab-terminal-profile`, dans les builds configurés existants.
Les commandes et leurs sorties sont conservées ; pas de campagne Native,
Recast, Java, Studio ou CBS ajoutée pour cette extraction de fixture.

Douze variantes à trois échelles, deux axes et deux signes comparent les deux
producteurs sur cinq catégories : repos au but, repos hors but, mouvement,
accélération non nulle malgré une vitesse nulle et frontière inclusive du rayon.
Une mauvaise signature est refusée à la compilation. Les douze vrais cas World
existants rejouent aussi le même repos pendant64 pas avec la nouvelle règle :
mêmes premier/dernier reçus que l'arrivée, même support,65 crédits réellement
dépensés en plus, sans application ni mutation du World source. Les anciens
refus de support/but/protocole restent actifs.

Les48 anciens allers-retours par OS sont comparés au lot natif précédent :
métriques, prédictions et CSV exacts, y compris les deux parcours mode7 modifiés
par le correctif précédent. Les six stdout historiques sont identiques après
retrait du seul nouveau compteur et mise à jour du nombre de vérifications
physiques48→60. Les huit revues strictes/cognitives des quatre headers passent.
`comparison.json` conserve les comparaisons ; aucun seuil n'est relâché.

## Limites et suite

Le [diagnostic précédent](../ground-actuator-domain-20261101/README.md) conserve
le refus masse3/sans amortissement : il reste à certifier une continuation
d'arrêt depuis des sources antérieures, avant l'admission d'un nouveau suivi.
Cette extraction fournit la portée explicite des propriétés, pas cette nouvelle
orchestration. Matrice corporelle14/15 par OS toujours non intégrée ; aucun
nouveau passage global, capacité SDK ou clôture. Compteur128/222,11 tickets.

`plan.json`, scripts, snapshots de source, revues, commandes et logs vivent dans
l'archive indexée SHA-256. Les CSV inchangés utilisent des références canoniques
vérifiées aux rapports précédents. Scratch possédé plafonné à16MiB par plateforme,
builds réutilisés et aucun binaire/SDK/worktree copié ; `storage.json` rapporte
son retrait vérifié et les limites du dernier inventaire `/tmp`.

`python -B verify.py` vérifie les preuves retenues sans lancer de compilation.
