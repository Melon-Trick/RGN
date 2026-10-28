# Préférence de suivi possédée, comportement conservé

ARCH-001 / KIN-001 / REG-002, base `db4d7848`, 28 octobre 2026.

Le cas Recast courant conserve son plafond de 1 800 pas. La trace est produite
uniquement par le test, après chaque publication réelle, sans deuxième update
ni sondage supplémentaire du contrôleur. Elle compare commande, préférence
avoidance, vitesse/accélération/jerk et déplacement publié. Les autres modes
ne créent pas de CSV ; la navigation distribuée ne reçoit aucun writer.

La vitesse commandée, préférée et observée est identique à chaque pas. Le
retard se prépare dans le suivi, avant avoidance/publication. L'ancien rapport
local (22 rapports/huit scènes conservés au lot précédent) utilise le même
parcours et les mêmes réglages hors migration d'action sans action exécutée :
1 799 pas/82,264 m, contre 1 800 pas/78,761 m et 3,562 m restant actuellement.
Ce fichier local n'établit pas une identité de source/toolchain historique.

## Contrat extrait

`TrackingIntent::preference` possède maintenant la valeur `TrackingPreference` :
cap et vitesse avant certification physique. Sans support retenu, la préférence
conserve l'aperçu filtré. Avec support physique, elle prépare la cible géométrique
et la vitesse de route, puis compose les caps d'approche et de corde existants.
Ces interprétations sont distinctes ; elles ne sont pas interchangeables.
Orientation, état observé, réponse terminale, prévision, support balayé et
publication restent aux propriétaires existants. Le helper de vitesse privé du
contrôleur et sa reconstruction inline du cap sont supprimés.

Le calcul est O(1) en temps et mémoire auxiliaire, sans allocation, callback,
nouveau quota ni état retenu. Fitting, prévision, certificats et libération de
leurs sources gardent leurs coûts. Aucun gain CPU, RSS ou temps de trajet n'est
revendiqué : il s'agit d'une extraction d'ownership, à comportement conservé.
Défauts, réglages, identités publiques et transport C/Java restent inchangés.

Douze repères (trois échelles, deux orientations/deux origines) couvrent cinq
catégories : aperçu et source immuable, préférence géométrique physique, cap
d'approche, borne de corde par pas et terminaison. Les nouveaux helpers passent
la revue stricte/cognitive ; le test conserve ses anciennes vérifications de
réponse terminale, de projection et d'enveloppe des dérivées réelles.

## Variantes refusées

- Changer le déclenchement du cap sur cible raccourcie : aucune différence des
  commandes ou de la progression. Ce changement est retiré.
- Employer le cap filtré avec la vitesse géométrique : 81,490 m au même quota,
  mais l'ancienne régression de look-ahead spline naturelle refuse une commande.
- Employer aussi la vitesse filtrée : 82,106 m au même quota, même refus sur
  spline naturelle. Cinq autres contrats passent ; cela ne rend pas l'essai admis.

Les sources et reçus de ces essais restent dans l'archive. Aucun branchement
par scène, coordonnées ou identité de spline n'est intégré. Le noyau livré
conserve les deux interprétations de préférence et leurs certificats.

## Vérification et limites

Les cinq CSV Windows sont identiques octet par octet avant/après extraction,
ainsi qu'après réparation des imports. La référence Linux réellement reconstruite
avec le contrôleur de db4d7848 conserve aussi ses cinq CSV à l'identique ; le
retour au source extrait retrouve l'empreinte exacte de la bibliothèque qualifiée.
L'enrichissement final ne change aucun des champs précédents et ajoute les
vecteurs : leurs composantes commande/préférence/vitesse publiée sont égales,
sur les deux OS. Seul ce test de trace est rejoué après cet ajout d'observation.
Huit contrats natifs directs passent par OS :
enveloppes/préférence, follower, contrôleur, frontière et quatre familles de
look-ahead, avec la spline naturelle conservée. Le seul consommateur Recast
reste en échec au plafond original ; il n'est pas compté comme passant.
Aucune campagne Java, GPU ou benchmark global n'est déduite du relink.

![Périmètre de contrôle](metrics.png)

![Vitesse commandée/publiée et variantes rejetées](profile.png)

La figure utilise les traces natives retenues ; les trois courbes restent
incomplètes à 1 800 pas. Les deux courbes plus rapides ne sont pas livrées.
Il s'agit de temps simulé, pas d'un profil CPU ou d'un gain d'exécution mesuré.

Trois unités passent le strict. Les deux constats cognitifs hérités sont
reproduits sur les copies exactes des fichiers principaux : certifyRoundedStep
26 inchangé, corpusContracts 72→71. Les helpers ajoutés restent sous 25.
L'overlay initial qui conservait les lignes du fichier courant est écarté ;
les entrées de compilation des copies sauvegardées fondent la comparaison.
Aucun seuil ou suppression Clang modifié.
Memcheck du seul test natif préférence/enveloppe : 330 allocations/libérations,
80 448 octets alloués cumulés, zéro erreur et zéro bloc restant. Jolt n'est pas
exécuté par ce contrôle. Un wrapper de lancement défaillant avant exécution
est conservé comme tel, puis remplacé par des arguments subprocess explicites.

Le prochain correctif doit composer une préférence physique générique qui
préserve le contre-exemple naturel, puis satisfaire le quota original. Le
compteur reste 128/222, 94 ouverts ; aucune clôture de physique ou durée.

Stockage : entrées et sorties vérifiées avant retrait de 55 582 101 octets
Windows, 46 706 350 octets de scratch Linux et 12 569 920 octets de copies de
travail. Archive conservée : 5 822 360 octets ; builds configurés et anciens
rapports gardés, aucun SDK dupliqué. Les quatre scratchs Linux et celui de
Memcheck sont retirés ; seul NEXT reste sous le propriétaire de ce lot.
Ces tailles sont logiques et ne mesurent pas une contraction du VHD.

Rejeu : `tracking-preference` pour les huit contrats, `tracking-preference-value`
pour la seule valeur/enveloppe, `studio-route-trace` pour le diagnostic encore
en refus. `verify.py --check-source` vérifie reçus, sources, référence reconstruite,
traces, variantes exclues, données de la figure et contrôle mémoire ; aucun résultat refusé
n'est converti en succès de navigation.
