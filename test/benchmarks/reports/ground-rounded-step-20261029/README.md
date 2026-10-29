# Représentation du pas après filtrage dynamique

KIN-001 / ARCH-001, 29 octobre 2026. Base
`0914cdc68131b14e50d31c3e4c76c1a79ebd50f4`.

Une régression du contrôleur reproduit la perte de progression **après** le
filtrage V/A/J : commande valide `(-1,19208e-6, 1,19208e-6, 0,499996)`, mais
aucun déplacement X/Y représentable au pas 1/64 s. Le Z virtuel bouge ; un hôte
physiquement contraint sur cet axe peut rester bloqué. Le lift commun de la
préférence en amont ne garantit pas la représentation de la réponse finale.

Après admission du pas nominal, le contrôleur propose maintenant un déplacement
d’une valeur adjacente pour les seules composantes non nulles perdues par
l’arrondi et orientées vers sa cible. Les autres composantes restent identiques.
Il recertifie le vecteur complet : plafond de vitesse de route original,
intégration binary32 exacte, limites V/A/J et continuation, balayage du même
support retenu. Un refus conserve le pas nominal déjà certifié. Le changement
de direction ne s’applique ni au freinage ni au mouvement imposé dans le facing.
Le corps réel n’est jamais déplacé ou arrondi par cette proposition.

La préférence en amont conserve son lift commun sur un même rayon ; la réparation
Cartésienne en aval a un autre contrat et reste derrière la certification physique.
Le prédicat de certification du nominal et de la proposition est partagé dans le
propriétaire existant. Pas de nouvelle famille, mode, Engine, ABI, configuration,
événement ou autorité. Intent/Candidate restent privés ; Certificate et Admission
gardent leurs propriétaires ; seul l’hôte avance ensuite son corps.

Coûts explicités au code : O(D)=O(1), D=3, stockage O(D), aucune allocation ni
rétention. Une proposition, au plus un appel de support supplémentaire lorsqu’elle
change et passe les gardes numériques ; son travail est réel, sans remboursement
ou renouvellement de quota. Les coûts de géométrie/callback/allocation/réclamation
restent ceux de l’oracle. Le stencil de réparation des pas refusés, les budgets,
horizons et limites ne changent pas. Aucun gain CPU revendiqué.

| Catégorie du contrat | Preuve conservée par OS |
| --- | --- |
| Réponse filtrée | 36 cas de progression : trois échelles, quatre rotations, trois cadences |
| Refus géométrique | 48 variantes avec déplacement horizontal interdit sous une marche : la proposition refusée conserve le pas nominal soutenu |
| Limites et observation | 36 variantes translatées : commande bornée et supportée, observation inchangée ; aucune promesse de progression dans une enveloppe trop mince |
| Consommateurs historiques | 96 préparations de frontière et 24 anciens parcours contrôleur complets ; anciens contrôles de freinage/facing du consommateur conservés |
| Physique et Recast directs | 24 arrivées plates, 16 198 observations, 768 maintiens et 12 retours du même corps ; 24/32 arrivées Recast sans perte |

La fixture finale est rejouée avec les deux sources Native exactes de la base :
échec sur le nouveau contrat, autres stages du runner passants. Les octets
qualifiés sont ensuite restaurés, recompilés et ce seul CTest repasse. Les deux
reçus, les versions originales/finales et leurs empreintes LF sont conservés.
Les variantes translatées ne qualifient que leurs bornes : la première attente
inconditionnelle de progression y était trop forte. Cette attente expérimentale
et son échec restent conservés ; aucun ancien test, seuil ou plafond n’est affaibli.

Six seuls CTests passent par OS : `kinematic-position`, `path-following`,
`movement-controller`, `controller-frontier`, `lab-ground-physics` et
`editor-route-trace`. Pas de Java, autre suite Studio, ancienne campagne Lab
globale ou benchmark sans rapport. Deux unités strictes/cognitives passent ;
les deux dépassements initiaux à 32 sont corrigés par extraction dans leurs
propriétaires, sans suppression. La fixture finale est revue après ajout du
filtre `--filtered-step-only`. Memcheck utilise ce filtre pour les seuls 120
nouveaux cas : zéro erreur, zéro octet restant. Aucun replay Memcheck Jolt.

Les 32 tableaux de routes Recast restent identiques. Dix parcours prennent
5 à 74 pas supplémentaires après la réponse numérique corrigée, tous sous
leurs plafonds inchangés ; les autres durées en pas sont identiques. Ce n’est
pas une identité des trajectoires/commandes, ni une amélioration de leur durée.
Les quatre Recast-2 incomplets et quatre routes indisponibles restent ouverts.
Le corpus Studio conserve `physics=not_simulated` et `verdict=unverified` :
son passage ne qualifie pas une simulation physique d’hôte.

Le seul benchmark `navigation-engine` passe les contrats absolus et huit paires
contrôlées : médiane processus **51,557→53,672 ms**, sous 56,713 ms ; contrôle
51,410 ms stable dans les deux sens. Workload, baseline, résultats et ressources
restent conformes aux règles partagées. Hausse mesurée d’environ 4,1 %, aucun
gain CPU ; pas de répétition pour obtenir un vert ou qualification des autres
benchmarks. Les binaires proviennent du même build Release réutilisé.

![Observation physique avant et après le pas représentable](rounded-step.png)

Orange : blocage au premier coin ; vert : ce coin est franchi, puis l’approche
de la couture X=0 devient asymptotique. À gauche, mêmes axes XY et boîte réelle ;
à droite, distance positive à cette couture en échelle logarithmique. Le but
reste à X=-4, pas à cette couture. CSV natifs/Jolt conservés, figure inspectée.

L’audit boîte conserve **sept refus et cinq plafonds par OS**, aucun aller-retour
complet. Quatre variantes inverses aux échelles 1 et 2 passent du waypoint 13
au waypoint 18 avant leur plafond ; elles ne sont pas déclarées résolues.
La demi-échelle inverse progresse mais reste incomplète ; un autre aller finit
puis son retour refuse. Les refus physiques d’origine restent au même bord baked.
Le runner `--barrier` retourne 1 et reste séparé du CTest plat passant.

Un essai plus large de capture exacte des coordonnées était physiquement
certifiable par pas mais faisait tenir au repos les **24 anciens parcours**
du contrôleur, sous ses deux politiques. Il est **retiré du code**, avec son
source et son reçu rouge conservés. Ne pas le réintroduire sur la seule foi d’un
certificat instantané : il faudrait démontrer la continuation/progression.
La réparation adjacente qualifiée ici garde ces 24 parcours passants.

Suite concrète : séparer le besoin de support physique après publication du
besoin de progression vers une couture exacte quand une autre coordonnée cible
reste hors réponse de l’hôte. Le modèle réel/gravité/contact n’est pas le modèle
Cartésien certifié par `update()`. Aucun snap des observations, normale de support
inventée, marge cachée, gravité désactivée ou budget augmenté ne doit masquer cet
écart. Réponse aux refus, mutations, autres corps/modèles et enveloppes nettes
restent ouverts. ARCH-001 conserve aussi la configuration des amortissements
Lab et la fraîcheur après erreur Jolt tardive, identifiées au lot précédent.

La case composite de `remaining.md` reste ouverte : **128/222**, **94 ouverts**.
L’archive conserve 201 fichiers / 94 795 337 octets bruts dans 8 261 892 octets
compressés, avec manifestes SHA-256 imbriqués et sources qualifiées. La référence
Recast déjà archivée est référencée par empreinte, sans nouvelle copie ; le JSON
comparatif intégral redondant et le binaire de comparaison clos ne sont pas retenus.
Les scratchs WSL sont archivés/vérifiés/retirés dans leur processus propriétaire.
Le résumé intégral redondant avait atteint 289 542 800 octets et dépassé
l'estimation initiale de 150 Mo : erreur de rétention intermédiaire corrigée,
sources conservées et règle de comparaison actualisée. Au total 392 487 375
octets Windows sont retirés après vérification, sans nouvelle copie de SDK/sources.
Le [retrait Windows vérifié](storage.json) garde les deux builds courants et
`build/ground-host-contact-reference`, encore nécessaire au cas ouvert.

```text
python test/benchmarks/reports/ground-rounded-step-20261029/verify.py --check-source
```
