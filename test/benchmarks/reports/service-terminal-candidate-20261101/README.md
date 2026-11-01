# Candidats terminaux à travers le Service

1er novembre 2026, ARCH-001/KIN-001 ; parent `a5c55f1c7`.

`GroundTerminalDrivenPreparation` satisfait le port Motion existant depuis une
lease `GroundTerminalExecution::PreparedStep`. Il transmet la première réponse
du suffixe entièrement certifié, sans nouveau fit, capture ou replay dans
Service. Le même producteur est revendiqué une seule fois, avant les callbacks.
La lease non copiable garde seule son application et son acquittement World.

La source, son accélération observée et l’intervalle doivent correspondre aux
faits du rejeu. La première commande conserve maintenant cette accélération.
La carte explicite doit permettre un contrôle normalisé représentant exactement
la commande brute ; singularité, sortie hors contrat ou inverse inexact refusent
sans clipping, epsilon ou autre stratégie. Les limites de vitesse/accélération/
jerk viennent du propriétaire natif. Intention, dernier support, commande et
enregistrement du suivi réutilisent la finalisation Motion partagée, avec
transaction externe et admission réservée inchangées.

État linéaire, validation de requête et conversion de réponse ont un seul
propriétaire dans `physics/motion_driver_rollout.h`, également consommé par
l’ancien rollout. Corps strictement translationnel/orientation identité requis ;
aucun contact, moteur, rotation ou support n’est inféré. Le corps d’application/
acquittement et les membres de l’exécuteur sont identiques ; hors commentaires,
la seule modification de ce dernier est la copie de l’accélération source dans
la commande préparée. Les formules anciennes et leurs anciens replays sont conservés.

Le producteur emprunte lease et carte pendant l’appel sérialisé. Il ne retient
ni World, worker, callback, allocation ou nouvelle autorité. Intention du Service,
candidate/forecast physiques, certificats, admission logique et application hôte
gardent leurs propriétaires. Composition prépare contre le même leaf/profil
immuable ; les limites et le support du contrôleur Service sont recontrôlés.
Refus et exceptions gardent les crédits déjà dépensés. Les valeurs publiées ne
sont ni une permission physique ni une transaction avec l’hôte.

Le travail propre ajouté par appel est O(1) en temps/valeurs, sans allocation ni
appel backend. L’inverse de taille structurelle fixe, l’intention, les limites,
l’oracle, l’enregistrement, callbacks, allocations et libérations gardent leurs
coûts. Le ledger reste cumulatif ; `modelSteps` transporte le nombre réellement
rejoué pour ce suffixe, sans le débiter une seconde fois. Pour H commandes,
l’exécuteur conserve son rejeu conservateur O(H²), auquel s’ajoutent H admissions
natives. Aucun gain CPU ni borne RSS nouvelle n’est revendiqué.

La fixture utilise le terrain, les réglages et les bornes d’origine ; Service
possède son provider/curseur, le contrôleur de référence partage son leaf.
L’Engine de fixture reste inactif et il n’existe qu’un World. Une prévision
indépendante de H commandes, payée sur le même ledger, fixe les H+1 points de
réservation AVANT l’exécution. Ce vecteur O(H) est limité par la séquence explicite
et appartient au test. Aucun tube réservé depuis le candidat de la frame, aucun
renouvellement de grant, rayon réduit ou pose/vitesse artificielle.

Soixante-six cas par OS couvrent trois échelles, deux axes/sens et cinq catégories :
séquence complète, réservation refusée/périmée, mutation World après publication,
observation/intervalle incohérent et contrôle non représentable. Les six séquences
complètes appliquent432 pas, avec réponse exacte du Service, premier reçu réel,
acquittement et arrivée ordonnée au repos. Trente autres cas appliquent un préfixe
jusqu’à une observation réellement mobile, puis refusent le pas perturbé en
conservant cet élan ;462 pas réels au total. Les refus initiaux n’appliquent rien.
Réservation incorrecte = conflict, révision tardive = stale ; mutation World =
staleSource, dérivée/grille incohérente = invalid_argument, carte singulière =
commandRejected. Chaque revendication traverse Service une seule fois, sans
évaluation physique supplémentaire ; les preuves vérifient le ledger autour
de l’appel. Répéter l’application d’une lease consommée n’agit ni ne rejoue de reçu.

Le repos final reste model/advanced : la fixture ne promet aucun parking hôte
indéfini. Le parcours de séquence termine physiquement, tandis que Service reste
followingPath ; aucune arrivée logique n’est fabriquée. La réservation certifie
des segments sphériques à vitesse constante entre observations, pas la trajectoire
Jolt continue entre ces observations. Le tube contient la capsule choisie.

Trois seuls CTests passent avant/après sur Windows et Linux : lab-physics-branch,
lab-terminal-linear et lab-terminal-natural. Les10 765 anciennes lignes Windows,
10 987 Linux et deux CSV terminaux par OS sont exactement identiques. Les premiers
36 cas passent aussi ; les imports directs sont ensuite réparés et les témoins
mobiles ajoutés. Les huit décisions finales strictes/cognitives couvrent quatre
sources ; le point d’entrée n’ajoute qu’un include/un appel. Reconstruction réelle
du consommateur final et empreintes des entrées conservées, aucun seuil relâché.

Rejeu ciblé : `python -B -X utf8 tools/test/development.py --build <arbre-existant>
--scope lab-physics-branch --scope lab-terminal-profile`, avec les cinq chemins
explicites du `plan.json` archivé. Aucun Java, Studio ou benchmark implicite.
`python -B verify.py` vérifie les preuves sans reconstruire. Scratch16MiB,
sorties closes compressées sans perte et archivage vérifié avant retrait Windows.
Le scratch Linux final est absent ; `storage.json` borne la portée de ce constat.
Arbres configurés conservés, aucun SDK, binaire ou worktree copié.

Suite : composer suivi et choix d’arrêt/arrivée sous le même Service, puis
qualifier son parcours complet et l’autorité finale. Dense, autres corps/actions,
enveloppe physique continue et parités publiques restent ouverts. Aucun nouveau
mode SDK/C/Java/Studio ou contrat de parking livré ; API/ABI/défauts/budgets publics
inchangés. ARCH-001/KIN-001 partiels, compteur128/222 et11 tickets inchangés.
