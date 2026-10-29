# Préparation retenue et parcours Ground physiques

KIN-001 / ARCH-001, 29 octobre 2026. Base
`4fa9ed4652e8f59cb31951cf15b78b884eb4d556`. **Aucun changement de production** :
la fixture compose les stratégies et propriétaires déjà livrés.

Le cas linéaire seul ne permettait pas de distinguer une limite de guidage d’un
refus de préparation. Le driver accepte désormais `--barrier [smoothing-id]`,
identité native du mode existant. `0` conserve le comportement antérieur ;
`7` sélectionne la recherche par coordonnées sur polyligne, `8` le gradient sur
polyligne. Les autres identités ne sont pas qualifiées par cette campagne.
Quatre formes d’entrée invalides sont refusées avant création du dossier de sortie.

Les paramètres physiques, tolérances, limites, cadence et plafond de 2 048 pas
par leg sont identiques. Pour les deux nouveaux choix de fixture, le déplacement
maximal des knots et la préférence souple de dégagement viennent du schéma et
sont multipliés par l’échelle, comme le corps et le terrain. Ils valent à échelle
1 : 1,5 et 0,5 ; huit itérations, poids inchangés. Aucun défaut augmenté ou réglage
modifié en production. Cette préparation optimise la géométrie sous le même
certificat ; elle ne déplace pas l’observation réelle dans le navmesh.

Un seul CTest par OS, `rgn.lab-ground-physics`, conserve les 24 arrivées plates,
16 198 observations, 768 maintiens et 12 retours avec le même corps. Les trois
matrices optionnelles ci-dessous retournent toutes 1 : leurs échecs ne sont pas
convertis en succès global. Une seule unité revue stricte/cognitive, sans
suppression ; pas de Native général, Java, Studio, benchmark ou nouveau Memcheck
Jolt. Les seules sources modifiées appartiennent au test Lab.

| Configuration, par OS | Allers-retours complets | Arrivées réelles | Refus / plafonds | Maintiens |
| --- | --- | --- | --- | --- |
| Linéaire, mode 0 | 0/12 | 1/24 | 7 / 5 | 32 |
| Polyligne, coordonnées, mode 7 | 11/12 | 23/24 | 1 / 0 | 736 |
| Polyligne, gradient, mode 8 | 11/12 | 23/24 | 1 / 0 | 736 |

Les douze situations couvrent trois échelles, deux axes et deux sens, puis un
retour explicitement demandé au même corps endormi. Chaque maintien comporte
32 observations physiques supplémentaires, sans pose/vitesse/accélération forcée.
Les captures linéaires Windows restent identiques octet par octet au témoin
précédent ; aucune ancienne régression n’est modifiée pour obtenir ces résultats.
Mode 7 : 7 844 observations par OS. Mode 8 : 7 902 Windows / 7 901 Linux ; les
issues sont identiques mais pas toutes les durées de trajectoire.

Une mesure indépendante sur les observations compare la capsule verticale,
rotation verrouillée, à la boîte réelle de la fixture : distance latérale à la
boîte moins rayon, divisée par l’échelle. Minimum mode 7 : **+0,044317** ; mode 8 :
**+0,044225**, deux OS. Le positif donne une séparation latérale même en présence
des contacts avec le sol. Le linéaire conserve **−0,000678** : aucune qualification
de séparation stricte ou de physique parfaite ne lui est attribuée. Les limites
V/A/J de la commande ne sont pas les dérivées nettes du contact Jolt ; la conformité
globale de ces dernières reste ouverte, sans seuil relâché.

![Préparation existante et résultats physiques mesurés](physical-preparation.png)

À gauche : même boîte, même échelle XY et même moteur physique ; orange linéaire
refusé, vert mode 7 terminé pour l’aller illustré. À droite : 0/12 contre 11/12
allers-retours ; la ligne à 12 rappelle l’objectif encore non atteint. Figure
générée depuis les CSV natifs/Jolt conservés et inspectée.

Le dernier retour à demi-échelle échoue sous les deux préparateurs pour une
raison vérifiable : `MotionPlanStatus::fittingFailed`, statut de construction
`noCollisionFreeCurve`, puis guidage discret de secours explicitement identifié.
Le consommateur reçoit déjà une corde source refusée, points **12→13**. Les
autres 23 legs reçoivent un plan `certifiedGround`. La faute ne doit donc pas
être masquée par une nouvelle tolérance dans le contrôleur ou le fitter.

Prochaine action sous STREAM-001/KIN-001 : vérifier la fusion approchée des points
voisins lors de l’émission du funnel. Une intersection calculée juste avant un
coin peut conserver sa position et récupérer les métadonnées du coin exact ;
le segment suivant n’est alors plus soutenu. Garder les ancres distinctes et
leurs refus de capacité, puis rejouer le producteur et ces consommateurs directs.
Aucun correctif du producteur n’est déclaré livré par ce lot de test.

La documentation officielle [Detour PathCorridor](https://recastnav.com/classdtPathCorridor.html)
explique que sa position reste contrainte au navmesh et peut différer de la
position demandée. Ce résultat ne peut pas remplacer notre observation Jolt :
le corps et l’autorité physique restent inchangés dans ces mesures. La solution
testée ici utilise la préparation disponible et conserve les refus.

`remaining.md` reste **128/222**, **94 ouverts**. Ces parcours élargissent les
preuves de contacts/obstacles et identifient une cause commune en amont ; le
linéaire, le dernier fitting, mutations et autres corps/modèles restent ouverts.

L’archive contient 144 fichiers, 5 443 956 octets compressés, captures et reçus
Windows/Linux, source qualifiée et source originale, revue et arguments exacts.
Les sorties Linux sont archivées/vérifiées avant retrait dans leur processus.
Le [retrait Windows vérifié](storage.json) garde les builds courants, la référence
physique active et le chantier distinct du producteur. Aucun SDK/source checkout
copié ; comparaison par métriques, sans JSON intégral avant/après redondant.

```text
python test/benchmarks/reports/ground-physical-preparation-20261029/verify.py --check-source
```
