# Courbure future et fin d’arrêt physique

Sous KIN-001/ARCH-001/REG-002, référence `24847643030067370f0bd6590dd6c87a9eadf087`.
Deux causes communes du défaut Recast sont corrigées, sans réglage supplémentaire.

La courbure du preview était appliquée comme si le corps se trouvait déjà au
virage. Le producteur partage maintenant la relation déjà employée par son scan
anticipé : `v_now² <= A/k + 2*D*gap`, avec la distance d’arc ordonnée jusqu’au
virage. C’est une préférence géométrique ; les certificats réels de vitesse,
accélération, jerk, position et balayage restent obligatoires. L’endpoint final
visible conserve sa règle distincte de fin au repos. Aucun scan ou quota ajouté.

Dans la zone d’arrivée, la réponse vers le centre pouvait remplacer un premier
pas de freinage qui admettait déjà une capture exacte. Le critère existant est
partagé dans `prepareExactRestCapture` : zéro vitesse au prochain pas, puis zéro
accélération sous les limites originales. Ces deux pas ont un déplacement nul
avec l’intégrateur semi-implicite. Le contrôleur conserve la proposition seulement
si son endpoint arrondi reste dans la tolérance publique et si cette suite est
admissible. Le préfixe mobile reçoit ensuite le certificat physique commun.
Une éventuelle réparation du préfixe ne transporte aucun ancien grant de queue :
la décision est recalculée depuis l’observation réelle. Aucun arrêt instantané,
publication, retry, horizon ou transfert d’autorité supplémentaire.

Intent/Candidate restent au producteur et à `ControllerIntent`; les calculs purs
portent des contrats de valeurs. Admission/rollback et certificats restent dans
le contrôleur, publication/autorité dans leurs propriétaires existants. Le
helper de capture ne certifie ni support, source, arrivée ni autorité à lui seul.
Les limites futures de capture satisfont simultanément A et D ; l’ancien capteur
immédiat garde son comportement avant le certificat final commun. Les deux
helpers sont O(1) en temps/stockage auxiliaire, sans allocation ni callbacks ;
scans de courbe, certification, allocation et réclamation aval exclus. Le scan
existant garde ses 17 échantillons. Aucun gain CPU ou asymptotique revendiqué.

| Contrôle ciblé | Résultat par OS |
| --- | --- |
| Courbure future, trois familles, échelles/axes/sens/reach | 162 cas + 12 frontières numériques ; échecs sur les versions précédentes |
| Capture dans la région, quatre familles/échelles/axes/sens/cadences | 216 suites de trois commandes ; échec sans le nouveau choix de capture |
| Régressions directes du suivi | Neuf CTests natifs passent, dont les 216 anciens parcours terminaux et la spline naturelle ; 192 anciens refus de contact conservés |
| Recast ordinaire, aller/retour, monde initial/édité | 32 cas : 20→24 arrivées, quatre récupérées, aucune perdue ; assertion des 1 800 pas et minimum de 22 arrivées inchangés |
| Observations effectivement publiées | 29 220 trames : normes V≤3, A≤8, J≤64, sans epsilon ; composantes commande/préférence/vitesse observée identiques |

Les dix seuls CTests sélectionnés passent sous Windows et Linux. Les 32 routes
et verdicts sont concordants entre OS, ainsi que les 29 220 observations et
leurs maxima stricts. Quatre unités passent le strict ; les nouvelles fonctions
restent sous 25. Deux constats hérités restent ouverts : `certifyRoundedStep` 26,
dont le corps est identique à la référence, et `corpusContracts` 71 inchangé.
Memcheck du seul nouveau test : 10 264 allocations/libérations, 2 173 016 octets
cumulés, zéro erreur et zéro bloc restant. Aucun Memcheck Jolt ou suite globale.

La revue a aussi reproduit `2*D*0 -> NaN` après débordement d’un D fini. Le calcul
élargit cet intermédiaire lorsque son double ne tient pas en float, puis borne
par le plafond utilisateur avant conversion. La frontière est une propriété de
représentation IEEE, pas un nouveau réglage. Les 32 CSV ordinaires restent
identiques octet par octet après ce correctif numérique. Ces 12 frontières du
producteur ne qualifient pas les autres coefficients ou profils physiques
extrêmes, dont les plages complètes restent sous ARCH-001.

La matrice de référence est réellement reconstruite : archive Native Windows
identique à l’empreinte qualifiée `acafb82…9fbc`. Le test conserve l’échec d’arrivée,
mais l’évalue après collecte des 32 situations indépendantes ; son verdict reste
rouge. Les 32 géométries de route sont identiques avant/après. Les quatre trajets
`recast-1-{0,1}-{0,1}` terminent en 1 799/1 762 pas, dans les deux états du monde.
Le défaut de suivi aux ralentissements est donc corrigé sur cette matrice finie.

Huit cas gardent leurs verdicts : quatre routes indisponibles au départ et quatre
parcours `recast-2` incomplets au plafond. Ils ne sont pas déclarés résolus. Un
CTest passant ne transforme pas ces refus en arrivées et ne qualifie pas toute
la physique Studio, les contacts d’un hôte, les actions ou le multi-agent.
C/Java et les autres familles ne sont pas rejoués ; ABI, schéma et configuration
publique sont conservés. Aucun benchmark global ou profil CPU n’est déduit du
relink des bibliothèques.

Le freinage inconditionnel dès la région est exclu : il refusait un ancien parcours
terminal non retenu. Le simple correctif de courbure atteignait la zone mais ne
relâchait pas encore l’accélération au plafond. Sources/recevabilité/échecs et
comparaison complète restent dans l’archive. Les nouveaux témoins rouge/vert
isolent séparément les deux causes ; aucune identité de scène ou de mode dans
le comportement de production.

![Observations du trajet et relâchement final](profile.png)

Gris : référence ; orange : distance seule ; bleu-vert : correctif complet.
Orange et bleu-vert se confondent hors capture finale. Distances réellement
parcourues, temps simulé, axes communs ; le tracé XY n’inclut pas les obstacles.
Le graphe illustre un trajet, la matrice ci-dessus en couvre 32.

Rejeu court : `tracking-response` pour les nouvelles régressions ; ajouter
`tracking-preference` pour les huit consommateurs natifs et `studio-route-trace`
pour le seul corpus Recast concerné. Scopes/chemins déclarés, builds réutilisés.
`verify.py --check-source` contrôle les preuves conservées sans lancer de test.
Stockage : `storage.json` ; 330,68 Mo Windows et 158,77 Mo Linux logiques
retirés après conservation de 14,68 Mo de preuves dédupliquées vérifiées. Builds
courants et 57 anciens rapports conservés, aucun SDK dupliqué ; aucune
contraction du VHD revendiquée. Compteur **128/222, 94 ouverts** ;
les tickets et les périmètres globaux restent ouverts.
