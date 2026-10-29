# Couture physique : contrat observé et propositions retirées

KIN-001/ARCH-001, 29 octobre 2026 ; base `ddfb7444`.
**Aucune correction de navigation n'est intégrée par ce lot.** Les essais de
capture cartésienne sont retirés du code de production : certains franchissent
la couture physique, mais perdent une arrivée historique Recast. Le seul code
conservé est un témoin optionnel dans le test existant `controller_frontier_tests`.
Il ne remplace aucune assertion du contrat CTest par défaut.

## Résultats qui changent la prochaine action

| Catégorie | Preuve retenue et limite |
| --- | --- |
| Couture isolée | 72 configurations par OS : trois échelles, quatre rotations, deux origines et trois cadences. 36 approches proches de zéro restent du côté entrant pendant16 pas ; 36 contrôles translatés franchissent. La translation arrondit ici le très petit décalage initial sur la couture : ces contrôles ne prouvent pas l'invariance universelle par translation. |
| Réponse hôte | Deux régions planes se joignent par une frontière concave. Le contrôleur certifie sa commande XYZ ; le petit hôte de fixture applique XY en conservant sa hauteur. Chaque commande et chaque déplacement observé sont contrôlés par la même géométrie indépendante. Ce témoin ne simule pas Jolt et ne prouve pas qu'un modèle cartésien garantit la progression sous une autre réponse hôte. |
| Régression historique découverte | Le seul `rgn.controller-lookahead`, compilé avec les deux sources de production originales vérifiées contre HEAD, refuse déjà `shape=2 points=128 scale=.5 vertical=0 reversed=0 reach=.25 dt=1/64 prediction=0`. Le budget reste inchangé ; ce défaut préexiste au lot. Il n'est ni skipped ni reclassé en passage dans CTest. |
| Capture locale insuffisante | Le premier prototype fait passer15 CTests et les72 nouveaux cas, mais réduit les arrivées Recast24→23. La variante à capture uniquement non consommée fait aussi passer ses trois CTests ciblés, tout en perdant la même arrivée. Entrées de scène et routes identiques ; `recast-7-1-1` devient `stalled`. Sources, commandes, métriques et la trace réelle perdue sont conservées. Ces prototypes ne sont pas livrés. |
| Contrat final et revue | Seul CTest `rgn.controller-frontier` rejoué sur chaque OS :24 parcours historiques arrivent sous les deux politiques ;36 représentations filtrées,48 refus géométriques et36 contrôles de limites conservés. Le flag `--seam-only` retourne1 avec36 limites reproduites par OS. La fixture finale passe strict et cognitive ; aucune propreté globale déduite. |

Les prototypes Jolt ont donné jusqu'à quatre allers linéaires, contre un dans
la référence, mais aucun aller-retour complet ; les deux autres préparateurs
gardaient12/12 allers-retours. Ces gains restent **des essais rejetés**, pas un
nouvel état livré du produit. Après retrait, les deux sources de production
retrouvent leurs empreintes originales et les11 exécutables consommateurs
construits pendant l'essai sont reliés à nouveau sur chaque OS. Ce relink n'est
pas un nouveau passage de tests. Le rapport de capture physique déjà livré
dans le lot précédent reste qualifié dans son périmètre.

## Contrats et suite

La chaîne existante reste unique : `navigate` possède Intent ; provider/plan et
follower préparent Candidate ; le contrôleur vérifie intégration cartésienne,
V/A/J et support retenu ; son état est admis avant l'exécution ; seul l'hôte Jolt
avance le corps et expose son reçu. Une commande certifiée n'est pas une preuve
que gravité et contacts produiront cette commande. Le nouveau témoin conserve
cette distinction ; il n'introduit aucun modèle, mode ou API publics.

La préparation actuelle transporte une borne scalaire d'approche ; la réponse
terminale possède une position finale, sans contrat équivalent qualifié pour
l'atteinte d'une jonction intermédiaire. **Hypothèse à vérifier**, pas nouvelle
architecture acquise : transmettre le besoin géométrique réel de cette jonction
par le contrat de Candidate existant, puis réutiliser le noyau de réponse/certification
au lieu de retoucher les coordonnées après filtrage. Commencer par le refus
cartésien historique ci-dessus, conserver son témoin, puis rejouer les32 routes
Recast et les contrôles de freinage/reprise. Pour le corps physique, examiner
ensuite `NavigationDrivenForecast`/`INavigationMotionModel` existants avant de
conclure à un manque d'API. Ne jamais inférer un support frais du compteur
cumulatif de contacts, ni transformer une observation physique en pose projetée.

Références primaires consultées : [DetourPathCorridor](https://github.com/recastnavigation/recastnavigation/blob/main/DetourCrowd/Source/DetourPathCorridor.cpp)
ajuste localement son corridor après la locomotion et contraint sa position à
la navmesh ; [Jolt CharacterVirtual](https://github.com/jrouwe/JoltPhysics/blob/master/Jolt/Physics/Character/CharacterVirtual.cpp)
distingue contacts de support, normale et vitesse du sol. Ces choix éclairent
la séparation des contrats ; ils ne sont pas copiés comme une permission de
déplacer le corps RGN ou de déclarer le contact sans observation.

Contacts/support, mutations après publication, autres corps et enveloppes nettes
restent ouverts. Remaining **128/222**,94 ouverts ; aucune case cochée. Les
compteurs historiques Recast24/32 restent ceux du code de production conservé,
sans qualification physique de ces rapports `unverified`.

## Rejeu et stockage

Construire le seul composant avec `tools/test/development.py --scope discrete-frontier`.
Son CTest normal doit passer. Lancer ensuite le même binaire
`rgn.controller-frontier --seam-only` pour le témoin explicitement rouge ;16 pas
par configuration sont une limite de fixture, pas un budget du moteur.

Le premier emballage Linux a dépassé l'estimation32Mio ; son scratch a été
automatiquement retiré sans archive. Ses résultats ne sont pas qualifiés. La
collecte négative suivante admet128Mio temporaires mesurés, dont environ74Mo
de sorties Recast, puis archive/vérifie avant retrait. Ce plafond de collecte
ne change aucun budget de navigation. La validation finale de la seule fixture
reste sous8Mio et utilise `/tmp` ; mêmes toolchains et builds, aucune copie SDK.
Un échec Windows d'ouverture d'un dossier temporaire système n'a lancé aucun
build ; la reprise utilise le scratch possédé du workspace.

L'archive conserve les échecs, reçus et sources des variantes disponibles. Les
sorties positives brutes des prototypes rejetés sont remplacées par identités
d'entrée/route, résultats et métriques ; la trace de l'arrivée perdue reste
brute. Les répertoires de comparaison actifs et builds courants sont conservés.
Voir `storage.json` pour le retrait des seuls scratchs et sorties supersédées,
sans gain VHD revendiqué. Pas de campagne CBS, Java ou de benchmark global.
Après vérification :100 168 120 octets logiques Windows retirés, dont81 sorties
générées de prototypes ; archive conservée5 835 832 octets. Les scratchs WSL
audités sont absents ; les builds courants et références actives restent présents.

L'[illustration native antérieure](../ground-rounded-step-20261029/rounded-step.png),
relue et inspectée pendant ce lot, montre le phénomène sur Jolt : orange avant
la réparation adjacente déjà livrée, vert après cette ancienne réparation,
encore asymptotique à la couture. Elle ne représente pas un résultat des
prototypes retirés ici et ne certifie pas la physique continue.

`python -X utf8 test/benchmarks/reports/ground-seam-contract-20261029/verify.py --check-source`
relit les preuves sans lancer de navigation ou de compilation.
