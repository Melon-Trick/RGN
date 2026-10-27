# Arrivée à état complet — 27 octobre 2026

KIN-001/ARCH-001/REG-002, référence `1313b41d`. Le contrôleur ordinaire prépare
maintenant sa réponse terminale depuis la position, la vitesse et l'accélération
observées. Le cas V8/A16/D16/J32 passe de **0/18 à 18/18 arrivées au repos**,
avec le plafond original de 2 048 pas : 275, 137 ou 66 pas selon la cadence.
Ce correctif ne change aucun défaut, budget, mode public ou transport.
`remaining` passe à **126/222 cases cochées, 96 ouvertes** ; aucun ticket global clos.

## 1. Noyau et contrats

Le producteur géométrique transmet un endpoint final sélectionné, ordonné et
visible dans `TrackingIntent`. Un preview mobile, un waypoint intermédiaire ou
une proposition invalide ne l'autorise pas. `ControllerIntent` transporte cette
proposition privée et son plafond géométrique, sans état retenu ni autorité.
Le noyau `TerminalResponse` propose une vitesse ; les contrôles existants des
dérivées réelles, de la position arrondie, du corps balayé et du préfixe prévu
restent obligatoires. La transaction existante possède admission/rollback ;
l'exécuteur courant reste le seul propriétaire du déplacement.

Pour un nombre N de pas fixé, le calcul minimise la somme des carrés des jerks
de l'intégrateur discret semi-implicite avec état final `(but, 0, 0)`. Les trois
équations de contrôle sont projetées sur leur Gramien ; **180 comparaisons**
avec un solveur indépendant long double vérifient les coefficients. Le calcul
fermé est O(1) en temps et stockage, sans allocation, callback ni boucle en N.
N est une durée de réponse, pas un quota de prévision ou un rollout alloué.
Les limites A/J de l'utilisateur donnent la durée ; la vitesse borne la
préférence suivante. Les saturations et la recomposition à chaque observation
ne fournissent aucune preuve d'optimalité ni de convergence générale.

Le zéro exact reste possédé par l'ancien mécanisme de capture, qui vérifie aussi
la libération d'accélération au pas suivant. La correction de représentabilité
existante reste nécessaire aux coordonnées où une petite vitesse ne déplace
plus un float. Le suivi contraint par l'orientation et les modèles pilotés
conservent leur propriétaire physique. Aucun arrêt intermédiaire ajouté.

## 2. Régressions physiques et consommateurs directs

**216 parcours permanents par OS** varient trois échelles, trois axes, deux
sens, trois cadences, chemin brut/support retenu et deux politiques de prévision.
Chaque commande respecte les normes double V/A/J sans epsilon et exporte les
dérivées effectivement produites. Tous atteignent le vrai endpoint au repos
dans 2 048 pas et traversent les waypoints collinéaires sans arrêt superflu.
Le test échoue sur la référence originale. Les cinq frontières de métadonnées,
192 variantes du producteur courbe et les régressions anciennes sont conservées.

Dix contrats natifs directs par OS sont sélectionnés explicitement avec
`tools/test/development.py` : enveloppes, suivi, contrôleur, frontière retenue,
quatre familles de look-ahead, réservations et modèle piloté. Les familles
rejouent leurs parcours, supports, faibles vitesses, arrêts/reprises et budgets
originaux. Aucune campagne Java, Studio, GPU ou globale n'est déduite du relink.

![Observations natives, avant et après](terminal-response.png)

Orange : référence arrêtée au quota sans arrivée ; bleu : réponse corrigée ;
vert : rayon final utilisateur. Zoom commun 0–8 s, mêmes échelles par grandeur.
Ce sont les observations avant application de chaque commande, pas une trajectoire
calculée en Python. Le dernier pas applique le repos exact. Un dépassement puis
un retour subsistent : aucune monotonie ou absence de dépassement n'est promise.

## 3. Parcours historiques et frontières inchangées

Les **64 parcours historiques** terminent avec 12 566 commandes par OS, dont les
dérivées sont auditées indépendamment. Les **512 observations publiques** Linux
restent identiques à la référence, et les tailles C++ restent 368/760. Les
commandes exécutées changent intentionnellement avec la réponse terminale.
Après extraction des étapes de préférence, les flux complets avant/après sont
identiques par OS : 1 412 688 octets, 64 parcours et 512 observations.

**Huit parcours Engine Recast par OS** conservent les arrivées : une paire
Undulating historiquement concernée, deux sens, monde initial/édité et deux
politiques de prévision. Le trajet avec action exécute et acquitte cette action
une fois. Les trajets prennent 844/850 ou 5 098 pas, contre 832/838 ou 5 082 :
12 ou 16 images supplémentaires, pas une accélération globale. L'action du
probe utilise son hôte cinématique explicite ; cela ne qualifie pas une physique
externe arbitraire ni les mutations pendant une action.

## 4. Revue, mémoire et coût

Les six unités modifiées passent leur configuration Clang stricte. La revue
cognitive sépare direction, vitesse géométrique et préférence terminale :
`makeIntent` passe sous 25 depuis 31 ; le nouvel `applyStep` à 40 est corrigé
avant intégration. Aucun nouveau dépassement. Les dettes héritées demeurent :
`certifyRoundedStep` 26, `prepareTracking` 113 et fixture de frontière 59.
Ces scans ciblés ne constituent pas un audit global du projet.
L'inventaire Linux conserve ses 428 objets, dont trois seulement changent :
contrôleur, follower discret et producteur courbe ; aucun objet ajouté ou retiré.

Memcheck et Callgrind portent sur douze parcours terminaux natifs : 80 allocations
libérées, 89 200 octets alloués au total, zéro erreur/fuite. Le profil final compte
78 288 808 instructions ; 84,61 % inclusives dans la prévision de freinage,
24,80 % dans la certification arrondie. Les coûts inclusifs ne s'additionnent pas.
L'extraction ajoute 0,55 % d'instructions face au candidat non séparé sur ce
probe ; aucun gain CPU global revendiqué. Les seuls comparatifs concernent
path-following, navigation-engine et avoidance, sous workloads, objets de charge
et seuils originaux. Un ELF identique n'est pas chronométré à nouveau.
Les trois ELF concernés diffèrent ici ; leurs contrôles fonctionnels, ressources,
portes absolues et huit triplets de temps processus passent :

| Workload | Référence (ms) | Candidat (ms) | Plafond original calculé (ms) |
| --- | ---: | ---: | ---: |
| navigation-engine | 34,497 | 36,718 | 39,497 |
| avoidance | 73,775 | 72,385 | 81,153 |
| path-following | 113,344 | 107,254 | 124,678 |

Contrôles référence/référence stables dans les deux sens ; ces médianes de
processus et leur bruit ne démontrent pas une accélération des algorithmes.

## 5. Contre-exemples, stockage et portée

Les essais rejetés restent conservés : plafond de distance seul (6/18, rapport
précédent), durée fondée sur d/V qui conserve trop longtemps l'élan latéral à
faible vitesse, capture zéro sans libération d'accélération et vitesse réelle
inférieure au quantum de position. Aucun réglage spécifique à une fixture livré.
Le premier transport binaire Windows utilisait `freopen` sans activer le mode
binaire ; ses octets sont invalides pour comparer les commandes. Le probe audité
utilise `_setmode`, vérifie le format et conserve le premier essai comme échec
de transport, sans lui attribuer une qualification d'identité.

Les SDK configurés sont réutilisés. Le propriétaire scratch possède un plafond
de 48 Mo, référence compacte et nettoyage après vérification des archives ;
aucun rapport/cache disque implicite dans le runtime. Sources, recettes, échecs,
policies exactes, sorties, profils et contrôles sont conservés dans `evidence.zip`.

La case des enveloppes natives est qualifiée dans son contrat discret :
observations compatibles, chemins admis, supports stables et corps sphériques
pour les balayages concernés. Cela n'établit ni jerk continu d'une physique
hôte arbitraire, ni progression universelle, ni résolution des grands Ground,
contacts, actions/mutations ou autres cases distinctes. Les tickets globaux
KIN-001/ARCH-001/PLAN-001 restent ouverts.

```sh
python test/benchmarks/reports/terminal-response-20261027/verify.py --check-source
```

### Dérivation de la durée

Pour l'intégrateur `a+=j*h; v+=a*h; p+=v*h`, N≥3 et D=N(N+1)(N+2),
le premier contrôle est `60*d/(D*h³) - 12*(3N-4)*v/(D*h²)
- 3*(3N²-3N+2)*a/(D*h)`. L'implémentation utilise 1/N et T=Nh pour
éviter les puissances de N. Pour un état initial au repos, l'accélération au
pas k est `60*d*k*(N-k)*(N-2k)/(h²*N*(N²-1)*(N²-4))`.
Avec `max|z(1-z)(1-2z)|=1/(6√3)` et le facteur de dénominateur ≥40/81,
la norme est bornée par 12|d|/T². Le jerk est quadratique : extrêmes aux
extrémités pour N≥4, milieu vérifié pour N=3 ; borne 60|d|/T³.
La durée est donc `max(sqrt(12|d|/A), cbrt(60|d|/J))`, arrondie vers le
haut avec au moins trois pas. Ce sont des coefficients mathématiques, sans
poids caché. Après saturation ou état initial mobile, seul le certificat du
pas réel fait autorité. [Rappel du contrôle discret par Gramien](https://solmaz.eng.uci.edu/Teaching/MAE274/Lecture4.pdf).
