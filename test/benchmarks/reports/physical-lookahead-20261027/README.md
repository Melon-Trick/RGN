# Look-ahead physique et construction de vitesses couplées

**Case locale de look-ahead qualifiée : 125/222 cochées, 97 ouvertes.** Les onze
tickets globaux restent ouverts. [Qualification vérifiée](qualification.json)
et [vérificateur sans rejeu](verify.py) ; périmètre et limites ci-dessous.

Base : `955fea2c`, 27 octobre 2026 ; KIN-001, ARCH-001, REG-002. Le correctif
précédent de double inset reste conservé dans son
[rapport](../velocity-lens-20261027/README.md). Ce lot remplace la réparation
métrique indépendante par un constructeur de candidats couplés dans le noyau
cinématique partagé. Aucun mode public, ABI, réglage ou défaut n'est ajouté.

La matrice élargie révèle un refus à la troisième observation d'un parcours
Hermite inversé et transformé, à faible vitesse. L'intention est valide ; le
freinage arrondi et les deux anciens stencils refusent. Une recherche de
diagnostic trouve pourtant une vitesse satisfaisant le certificat strict :
déplacer une grande composante de quelques ULP peut exiger de déplacer une
petite composante de centaines d'ULP, au-delà du même voisinage métrique.
Les deux OS reproduisent le refus initial ; le test numérique permanent
ajoute la seconde capture avec les mêmes variations d'échelle, cadence, axe,
signe et préférence que la première, soit 216 variantes.

Pour chaque axe libre, le nouveau constructeur fixe les deux autres aux
voisins du freinage, puis intersecte analytiquement les tranches des trois
sphères immédiates. Les rayons viennent de `kinematicVelocityBalls` ; la somme
du centre de jerk reste en double pour cette proposition. Les deux bornes et
le milieu sont arrondis vers des valeurs float. **Seul le certificat inchangé
sur les dérivées réelles** peut accepter un candidat. Un intervalle vide ou
l'épuisement n'est pas une preuve d'impossibilité physique.

Avec E=4 et n=2E+1, trois axes × n² tranches × trois propositions donnent au plus
729 appels au certificat, comme l'ancien stencil métrique remplacé. Le premier
stencil par composante, les 512 itérations du projecteur et les 16 bissections
restent inchangés. Les lignes de voisins coûtent O(nE), les tranches O(n²),
hors callbacks ; mémoire auxiliaire O(n), dont 108 octets de lignes à E=4,
plus l'état scalaire fixe. Aucune allocation ni mémoire retenue. Le commentaire
documente hypothèses, garanties et coûts exclus ; aucun gain CPU n'est supposé.

L'ancien `visitMetricFloatLattice`, son seul consommateur et ses contrôles
spécifiques au quantum sont remplacés ; il ne subsiste aucun appel de production.
Les gardes d'entrées, les extrêmes finis, la borne de 729 candidats et la sortie
au premier certificat restent des régressions du nouveau contrat. Les quatre
captures historiques Recast/Slalom/monde mobile et leurs replays restent présents.

Le calcul est dans `motion/constraints`, consommé par `velocity_envelope` dans
le contrôleur et les stratégies d'arrivée/détour. Intent garde observation et
limites ; Candidate ne publie rien ; Certificate conserve son source identique ;
Admission et ExecutionAuthority gardent leur propriétaire et leurs contrôles
géométriques. Le callback est emprunté/synchrone, non retenu, et son exception
sort de la visite. Aucune nouvelle autorité, file d'événements ou implémentation
de navigation parallèle.

La matrice permanente utilise un corridor en S, union de trois prismes érodés
par le rayon. L'oracle indépendant clippe la totalité de chaque corde et exige
une couverture sans trou ; il refuse explicitement les diagonales dont les
seuls endpoints sont dedans, et les passages dont le corps dépasse. Quatre
familles, trois échelles, deux repères/sens/portées/vitesses/cadences donnent
384 parcours complets par OS. Chaque parcours demande deux freinages, huit
observations au repos par arrêt puis une reprise explicite ; plan et courbe
restent les mêmes propriétaires, arrivée au véritable endpoint et au repos.
Les dérivées float sont vérifiées indépendamment en double sans epsilon.

La durée physique de fixture reste 512 secondes : 16 384 pas à 1/32 s ou
32 768 pas à 1/64 s, sans temps supplémentaire à cadence fine. Aucun refus
n'est converti en retry. Le premier test regroupant les quatre familles a
dépassé ses 180 secondes Windows, malgré un passage fonctionnel Linux ; ce
timeout est conservé. Les quatre cas CTest par famille exécutent le même
ensemble de 384 parcours, chacun sous 180 secondes, et donnent des diagnostics
de famille précis. Aucun seuil de navigation ni borne de parcours n'est relevé.
Avec les quatre jobs explicites du scope, leur groupe complet reste aussi sous
les 180 secondes écoulées d'origine : 61,26 s Windows et 34,33 s Linux, vérifiées
par le vérificateur retenu. Le travail et les cas ne sont pas supprimés.

La variante expérimentale fondée sur l'inversion des dérivées n'a pas terminé
son essai Linux en 300 secondes : non qualifiée, non intégrée. Le prototype
géométrique conservé passe séparément les 384 parcours Windows. Les erreurs
initiales de tri de petite table et d'import du nouveau test, les anciens
rapports rouges et les timeouts de régénération CMake restent dans l'archive.
Un timeout de construction n'est jamais présenté comme un passage physique.

| Catégorie ciblée | Résultat retenu |
| --- | --- |
| Noyau et rouge → vert | 216 variantes par OS et repos exact en au plus 256 frames ; entrées invalides, extrêmes finis, borne de 729 et première acceptation vérifiés. Rouge original conservé ; reproduction avec les trois headers de `955fea2c` reconstruite et exécutée séparément, sans copie de SDK. Certificat strict source identique. |
| Parcours et consommateurs | 384 parcours/768 cycles par OS, quatre cas CTest de 96 parcours ; cinq autres contrats directs par OS : velocity-envelope, reachable-velocity, physical-intents, movement-controller, ground-motion-corpus. Dungeon édité dans les deux sens, anciennes récupérations et croisements conservés. Neuf noms de tests uniques par OS, couverture ciblée. |
| Revue et mémoire | Cinq revues strictes : nouveau test de parcours, test numérique, contrôleur, arrivée et détour. Memcheck du noyau : 222 allocations/libérations, 79 584 octets, zéro erreur/fuite ; la construction des fixtures est incluse. Le nouveau constructeur n'alloue pas. |
| Requalification historique | Les 64/64 anciennes trajectoires brutes restent cinématiquement valides et arrivées par OS, sans certificat de monde retenu. Aucune nouvelle amélioration 59→64 n'est attribuée à ce lot : celle-ci appartient au correctif précédent. |
| Non-régression et preuve visuelle | Deux comparatifs seulement, huit triplets chacun, objets workloads identiques, contrôles fonctionnels/ressources/absolus et temporels passants ; trace native rendue et inspectée. Neuf tests de composition des scopes passent. |

| Benchmark Linux | Médiane référence | Médiane candidat | Plafond conservé |
| --- | ---: | ---: | ---: |
| navigation-engine | 32,012 ms | 32,001 ms | 37,012 ms |
| avoidance | 57,899 ms | 57,471 ms | 63,689 ms |

Contrôles de référence stables, médianes 31,922 et 58,956 ms. Le pic de contrôle
avoidance de 66,904 ms est conservé ; les médianes ne promettent aucun temps réel
universel et n'établissent pas un gain CPU global. Aucun benchmark n'est rejoué
pour chercher un passage. Les références comprimées ont été préparées avant le
changement, contre le SDK courant `955fea2c`, sans copier le SDK.

Les résultats sont réunis par contrat : le premier rapport Windows à six tests
reste globalement rouge à cause de son agrégateur expiré, ses cinq autres tests
passent ; le rapport à quatre familles les complète. Les anciennes erreurs de
revue restent rouges ; seule leur correction relance le test numérique par OS
et les quatre revues manquantes. La première revue du test de parcours passante
est conservée. Cette union n'annonce jamais que tous les rapports historiques
étaient verts. Les deux timeouts CMake à 600 s sont conservés. La configuration
seule est ensuite terminée séparément en 587,666 s avec `/usr/bin/cmake` et
`/usr/bin/ninja` du cache, sous un délai d'outil de 1 200 s ; les tests gardent
leurs 180 s par famille et les budgets de navigation ne changent pas.

![Vitesse, accélération, jerk exporté et déplacement de la seconde capture](continuation.png)

Vert : mesures natives du nouveau chemin de réparation ; six pas à 1/32 s
jusqu'au repos exact, limites 0,03125 m/s, 2/3 m/s² et 16 m/s³ inchangées.
Le déplacement part du premier échantillon, le jerk vient de la commande
exportée. Image générée par `tools/visualization/render_braking_recovery.py`
et inspectée. Le [profil daté du noyau](../velocity-lens-20261027/README.md)
reste conservé ; ce lot ne lui attribue pas de nouveaux gains CPU.

La qualification vise le **span retenu stable**, avec corps sphérique et
observation compatible, sous les budgets publics. Elle ne prouve pas toutes
les physiques hôtes, le jerk continu, les actions, mutations ou transitions
multi-providers. Ces obligations conservent leurs cases distinctes. L'absence
d'arrêt superflu à chaque waypoint reste à vérifier séparément.

Reproduction courte : `python tools/test/development.py --scope controller-lookahead`
avec l'arbre configuré choisi. Pas de campagne Java, Studio, GPU ou de benchmarks
sans lien dans ce lot. Les sources, commandes, contrôles mémoire, références de
comparaison et refus sont conservés avec leurs empreintes ; les SDK sont réutilisés.

[Archive](evidence.zip), [reçu de nettoyage](cleanup.json). Les 11 534 274 octets
logiques du scratch propriétaire sont retirés après vérification de chaque entrée,
remplacés par une archive de 4 012 665 octets ; SDK et références antérieures
intacts, aucun scratch WSL du lot restant au contrôle final. Pas de contraction
du VHD ou d'audit disque global revendiqué.

`python test/benchmarks/reports/physical-lookahead-20261027/verify.py --check-source`
vérifie sources, manifeste, verdicts et reçus, sans compilation ni nouvelle mesure.
