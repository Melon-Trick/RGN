# Publication Studio : admission des métadonnées physiques

KIN-001 / ARCH-001 / REG-002, base `10c8084d`, 28 octobre 2026.

Une proposition avec position/vitesse finies et accélération NaN était publiée
avec succès. Le reçu rouge du seul contrat `editor-actor-frame` reproduit ce
défaut sur l'ancienne production. `prepareMotion` vérifiait la pose et le centre
de collision, puis copiait les autres métadonnées sans admission de leurs valeurs.

Le propriétaire existant partage maintenant `validMetadata` entre les deux
entrées, individuelle et frame. Accélération finie, support natif, repère rigide
effectivement publié et payload modèle/contrôle satisfont leurs contrats natifs
avant admission de la trace et toute synchronisation. Aucun seuil ou réglage
métier n'est ajouté. Le garde précède aussi les politiques de maintien terminal :
une réception cinématique ne transforme pas une donnée invalide en arrêt accepté.
Le pas individuel refuse maintenant les mêmes timesteps invalides que la frame.

Intent et sources restent chez leurs propriétaires ; `ActorMotionPublication`
est candidat privé, les certificats corporels restent distincts. Admission valide
les données sélectionnées puis synchronise et publie selon le contrat existant.
`invalidObservation` conserve l'index d'origine, sans retry ni transfert d'autorité.
La synchronisation étrangère garde son contrat de refus partiel ; aucun rollback
de physique externe n'est promis. Le nouveau calcul pur est O(1) en temps/espace
pour les champs de taille fixe, sans allocation, callback ou cache. Le coût de
frame reste O(M+T) pour M slots et T échantillons copiés lors de croissance ;
allocations, solveurs et récupération gardent leurs coûts distincts. Aucun gain
CPU/RSS, optimum ou certificat de contact n'est déduit.

## Cinq catégories ciblées

La même matrice exerce les deux API, trois tailles de fixture, deux ordres et les
trois positions de refus. Dans chaque refus : zéro setter du solveur, observations
et traces précédentes conservées, proposition modèle non consommée.

- Accélération : 1 296 refus par OS, NaN et deux infinis, trois composantes,
  observation complète ou commande réservée, avec/sans réception terminale.
- Repères : 576 refus, axes nuls, parallèles ou non finis, forward/up et les
  deux sources de commande. Le contrat `NavigationTransform::valid` est réutilisé.
- Modèles : 324 refus, neuf champs couvrant état angulaire, moteur, repère,
  accélérations, traction/risque négatifs, contrôle non fini ou hors domaine.
  `NavigationMotionStep::valid` et `NavigationMotionControl::valid` restent uniques.
- Support : 72 refus de deux identités étrangères ; aucune proximité ou vitesse
  n'invente un contact. Les trois identités natives restent acceptées.
- Dérivées et préservation : un dépassement float du calcul d'accélération est
  refusé malgré une pose/vitesse finies. Six publications conservent exactement
  les valeurs choisies, avec repères non unitaires valides et accélération finie
  élevée ; une alternative positionnelle non sélectionnée ne peut les refuser.

Soit 2 269 refus de métadonnées par OS. Les quatre timesteps invalides passent
aussi par les deux entrées ; les 36 refus étrangers, trois échecs d'allocation,
quatre bornes de trace et 12 variantes de sources précédents sont conservés.

Le premier reçu à deux contrats conserve une fixture ancienne invalide : ses
commandes réservées avaient des axes nuls. La fixture fournit maintenant le
repère attendu du producteur natif ; ses assertions de pose/vitesse restent
inchangées. Les deux seuls contrats passent ensuite par OS. Un avertissement
de switch sans default dans le nouveau test est corrigé ; seul ce test est
rejoué ensuite sur chaque OS. Les trois unités strictes/cognitives passent,
avec la revue finale limitée au fichier changé. Aucun seuil n'est assoupli.

Memcheck des deux seuls consommateurs complets : frame 54 847 allocations et
libérations, individuel 399 ; zéro erreur et zéro octet restant chacun. La recette
`--soname-synonyms=somalloc=nouserintercepts` préserve l'injecteur `operator new`
du test, comme le lot de publication antérieur, sans suppression d'erreur/fuite.
Les deux archives C++ natives sont identiques à leur capture initiale.

![Cas mesurés dans les deux API](metrics.png)

Ce lot corrige l'admission des observations, pas les collisions, contacts,
limites dynamiques ou mutations du monde. Aucun test Runner/Jolt, Java, benchmark
ou autre campagne native n'est lancé. KIN-001/ARCH-001/REG-002 et la case composite
restent ouverts ; compteur `remaining` inchangé à 128/222, 94 ouvertes.

Rejeu : scope `actor-publication-contract`, quatre chemins source/test de la
qualification et un build existant via `tools/test/development.py`. Pour une
modification du seul test de frame, les reçus utilisent le scope ponctuel
`actor-publication-regression`. `verify.py --check-source` contrôle archive,
reçus rouges/verts, compteurs, revues et mémoire. Les copies de preuves sont
comparées intégralement avant retrait ; builds configurés et référence historique
ouverte restent conservés, sans nouvelle copie du SDK.
L'archive conserve 82 fichiers/3 418 107 octets dans 82 800 octets. Le
[retrait vérifié](cleanup.json) supprime 76 copies générées/3 215 098 octets ;
les deux scratchs Linux sont rapatriés, comparés puis retirés dans leurs invocations.
