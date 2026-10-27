# Arrivée à état physique complet — diagnostic du 27 octobre 2026

KIN-001/ARCH-001/REG-002, état natif `31139521`. **Le diagnostic V8/A16/D16/J32
reste en refus borné : aucune arrivée physique dans les 2 048 pas originaux.**
Ce rapport réduit la cause à un contrôleur individuel ; il ne livre pas de
correctif comportemental et ne ferme aucune case de `remaining`.

## Reproduction fidèle et variations ciblées

La source `independent-preview/preview.cpp` du [20 octobre](../reservation-wait-geometry-20261020/README.md)
est rejouée octet pour octet, SHA256
`600e5543c75044967385d9bd0160c757267e13954466e112b5d697045d67bb0e`.
Windows et Linux rendent encore `forecast=4 steps=2048` avant toute réservation
ou attente. Configuration : route droite12 m, volume ouvert, V8/A16/D16/J32,
rayon0,4 m, look-ahead2 m, ralentissement2 m, tolérances0,2 m, dt1/32 s.
Le rayon de construction du plan reste celui de l'entrée originale (0), dans
un oracle acceptant explicitement tous les rayons finis non négatifs.

Une trace directe du même contrôleur, sans ordonnanceur de prévision, produit
2 048 commandes valides sans repos final. La matrice varie trois axes, deux
sens et dt1/64,1/32,1/16 s ; **0/18 arrivées par OS** au même plafond de pas.
Chaque commande est contrôlée contre les différences réelles de vitesse et
d'accélération, en norme double sans epsilon ; champs exportés identiques aux
dérivées réelles. Toutes atteignent au plus V8/A16/J32, sans dépassement.
La région géométrique est traversée 39,74 ou13 fois selon la cadence, puis
quittée 39,73 ou13 fois. Ce fait ne constitue jamais une arrivée physique.
L'oracle reste stable et ouvert ; il n'y a ni CBS, action, foule ni obstacle.

![Trace native, intervalle complet et zoom final](arrival-oscillation.png)

Bleu : écart signé au but ; orange : vitesse observée ; vert : rayon final
utilisateur. Les deux premiers panneaux couvrent64 s ; le troisième zoome les
huit dernières secondes. Les positions et vitesses viennent exclusivement des
commandes natives appliquées ; Python ne génère aucun mouvement. Le maintien
des bornes physiques est distinct de la convergence de l'arrivée.

## Cause réduite et essai exclu

La loi d'approche dépend de la distance et d'une vitesse souhaitée ; son filtre
respecte vitesse/accélération/jerk mais ne résout pas l'état terminal de position,
vitesse et accélération ensemble. L'entrée dans le rayon demande l'arrêt ;
l'élan entraîne une sortie avant le repos, puis le suivi demande le retour.
Les entrées/sorties observées établissent ce mécanisme sur la campagne finie,
sans prétendre démontrer une périodicité infinie ou une impossibilité physique.

Un essai privé borne aussi la vitesse par les dérivées idéales de v=c*d^(2/3) :
a=(2/3)*v²/d et j=(2/9)*v³/d². **Seulement6/18 arrivées Windows**, après de
nombreuses oscillations ; il est donc **exclu**. Ce n'est ni un réglage livré,
ni une augmentation silencieuse du ralentissement, ni une nouvelle stratégie
de production. Source et résultats rejetés sont conservés pour éviter sa reprise.

Prochaine action : traiter l'approche terminale comme un candidat vers un état
physique complet, dans le propriétaire cinématique partagé. Réutiliser les
frontières géométriques produites et les certificats existants ; conserver le
modèle d'intégration discret, les limites utilisateur, les quotas, le rollback
et l'autorité unique. Ne pas considérer chaque waypoint/look-ahead comme un arrêt.
La formulation de la [génération à état cible complet sous jerk borné](https://www.roboticsproceedings.org/rss17/p015.html)
fournit un point de comparaison théorique ; elle ne prouve pas la correction de
notre intégrateur discret et n'implique aucune dépendance Ruckig ajoutée.

## Preuves et limites

Trois groupes ciblés : reproduction historique sur les deux OS ;18 variantes
et audit des dérivées par OS ; trace/native et contre-exemple du correctif naïf.
Les programmes de diagnostic peuvent retourner0 tout en rapportant18 échecs
d'arrivée : le vérificateur contrôle les champs, pas seulement le code processus.
Pas de campagne Java, Studio, GPU ou benchmark sans rapport. Aucun gain CPU ni
besoin de quota supérieur déduit ; aucune nouvelle qualification globale.

Les produits remplacés sont retirés après archivage vérifié ; seule la référence
Windows de la matrice reste dans le scratch actif pour le prochain comparatif.
Son empreinte est conservée, aucune copie de SDK n'est créée. `evidence.zip`
conserve sources/recettes, sorties initiales, traces, matrice et prototype exclu.

```sh
python test/benchmarks/reports/high-speed-arrival-diagnostic-20261027/verify.py
```

Les six maintiens à grandes coordonnées corrigés dans le [lot précédent](../braking-response-lattice-20261027/README.md)
restent une cause distincte.125/222 cases validées,97 ouvertes ; ne pas les
rouvrir ni qualifier le présent refus de configuration utilisateur invalide.
