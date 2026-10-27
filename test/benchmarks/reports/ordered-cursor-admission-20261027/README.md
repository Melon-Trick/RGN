# Admission continue et audit du curseur

Base `ab2ed6dc`, KIN-001/ARCH-001/REG-002. L'entrée brute `setPath` acceptait
encore les liens et portails non découpés que MotionPlan refusait déjà : un
follower pouvait traiter une frontière sémantique comme une corde continue.
Le garde commun ferme ce contournement, sans qualifier toute la progression.

**Le défaut de projection en fenêtre large reste ouvert : six configurations
sur seize déclarent l'arrivée à la première observation, sans parcourir la boucle.**
La comparaison temporelle reste aussi inconclusive. `remaining` reste 123/222.

## Propriétaires et comportement

`NavigationPathFollower::preparePath` refuse toute discontinuité ou traversée de
portail non découpée avant de changer source, suffixe ou curseur. Les setters
propriétaires/partagés et `MovementController::setPath` utilisent cette admission.
Le port C garde `RGN_NAVIGATION_INVALID_ARGUMENT` ; l'ancien plan reste installé.
Les indices/identités malformés ne deviennent pas une permission de marcher.

Intent reste le Path et les réglages publics. Candidate est l'entrée non admise ;
la validation commune vérifie seulement son admissibilité au suivi continu.
Elle n'ajoute aucun Certificate de collision. Admission garde le mouvement
précédent après refus ; ExecutionAuthority, actions et acquittements hôtes
restent chez les propriétaires existants du plan/Engine. Aucun nouveau mode,
réglage, défaut, budget, ABI ou moteur parallèle. Le garde de métadonnées ajoute
O(1) temps/stockage ; préparation normale O(P) points, O(1) auxiliaire, sans
callback. Copies des entrées et destruction gardent leurs coûts séparés.

## Cinq catégories ciblées

1. **Rouge puis vert.** Deux contrats échouent avant le correctif, puis passent.
   192 variantes par OS : trois échelles, quatre rotations, deux origines,
   ownership propre/partagé, quatre formes de frontières (lien, portail, deux,
   marqueur malformé). Les deux setters sont refusés, soit 384 appels après
   correction ; source, curseur et distance restante de l'incumbent sont conservés.
   C++ et C vérifient aussi la conservation d'un plan Ground déjà installé.
2. **Progression locale observée.** 48 paires de followers par OS, source propre
   et partagée, sur croisements et retours proches : quatre jambes, dix-sept
   positions par jambe, observation répétée. Les curseurs ne reculent pas, ne
   sautent pas de jambe et n'annoncent pas l'arrivée avant le dernier endpoint
   dans ces fenêtres locales. Trente-six parcours courbes par OS, trois familles,
   trois échelles/quatre orientations, vérifient aussi l'ordre des segments et
   l'arrivée. Ce sont des observations autoritaires de fixture, pas une preuve
   de déplacement physique/avoidance ni de faisabilité à tout look-ahead.
3. **Consommateurs directs et frontières.** Six contrats passent par OS :
   path-following, provider-link-motion, movement-controller, engine-action-execution,
   motion-route et ground-motion-corpus. Le cycle réel des deux liens, boucle
   avant action, absence de handler/capacité, landing incorrect et acquittements
   restent dans les contrats existants. Dungeon, douze paires, édition et deux
   sens sont conservés sous le contrat cinématique sélectionné. Après formatage,
   seuls trois contrats Windows sont répétés ; après imports, seul le contrôleur
   est rejoué par OS. Pas de Java/Studio/CBS ou campagne sans rapport.
4. **Préservation et revue.** Linux : 96 entrées ordinaires, **13 056 commandes /
   235 008 champs flottants identiques au bit près**, plus indices et flags
   sérialisés explicitement sans padding. L'ancien seul objet du follower précède
   le même SDK, avec le même observateur. Quatre unités strictes propres après
   deux imports directs corrigés dans le test du contrôleur ; diagnostic initial
   conservé, aucun garde supprimé. Java reçoit seulement la documentation du refus ;
   son appel natif précède toujours le remplacement des sources retenues. Aucun
   nouveau passage FFM déduit de cette lecture.
5. **Mémoire et coût bornés.** Deux Memcheck passent : follower **2 108** et
   provider-link/C **60 518** allocations/libérations, zéro erreur/fuite ;
   2 038 872 et 5 389 890 octets cumulés, pas du RSS. Le seul benchmark
   path-following passe les contrats absolus avant/après : 10 000 points,
   1 000 préparations, zéro allocation dans préparation/suivi et checksum
   49 995 000. Huit triplets sous +10 %/jitter 5 ms inchangés donnent médianes
   92,203 ms référence / 97,216 ms candidat, limite 101,423 ms. Le même binaire
   de contrôle donne 102,498 ms : **contrôle instable, verdict inconclusif**.
   Il n'y a pas de qualification temporelle ni de gain CPU revendiqué.

## Défaut suivant démontré

![Observations aux croisements](observations.png)

Traces avant/après des observations natives d'une paire ordinaire, superposées ;
même échelle 2D/3D. Elles ne représentent pas une simulation des commandes.

![Fenêtres de projection](wide-window.png)

La sonde native construit une boucle carrée fermée, puis fournit sa **première**
observation à proximité du départ, sur la future dernière jambe. Les seize
réglages publics sont valides. Orange : arrivée prématurée ; bleu : continuation.
La projection choisit la branche future proche dans six cas, puis satisfait
le contrôle d'arrivée. Le garde d'admission de ce lot ne touche pas ce calcul.
Les dix continuations ne prouvent pas l'arrivée finale : aucune boucle n'est
physiquement exécutée dans cette sonde.

La documentation primaire [Nav2, `max_robot_pose_search_dist`](https://docs.nav2.org/jazzy/configuration_and_development/configuration_guide/controller_plugins/configuring_regulated_pp/)
signale aussi les raccourcis possibles aux boucles/intersections quand la
recherche de pose proche couvre plusieurs branches. C'est un rapprochement de
diagnostic, pas une preuve qu'un paramètre Nav2 résout RGN. Prochaine action :
définir la progression locale ordonnée et la prévisualisation dans les propriétaires
existants, avec les observations/provenances requises ; aucun réglage utilisateur
réduit silencieusement ni exception de scène ajoutée. Jonctions entre providers,
contacts, perturbations et jerk restent ouverts.

## Preuves et reproduction

`qualification.json` indexe `evidence.zip` : sources avant/après, ancien seul
objet, recettes, rapports de développement, sorties natives, diagnostics et
mesures. Les erreurs d'observateur (accolade et réglage invalide), scope CLI
inexistant et premier lien du benchmark sans son allocation_probe restent
conservés comme erreurs d'outillage ; aucune n'est un test produit passant.
Le benchmark final compile une fois le workload et son allocation_probe requis
par CMake, puis les partage entre référence et candidat.

Exécuter `python test/benchmarks/reports/ordered-cursor-admission-20261027/verify.py --check-source`.
Les recettes/scopes privés sont archivés ; ne restaurer que les entrées nécessaires.
Les reports WSL terminés sont copiés depuis `/tmp` avant sortie. `cleanup.json`
décrit le retrait borné des duplications vérifiées, en conservant les SDKs et
références actives ; aucun gain d'allocation NTFS/VHD revendiqué.
Les copies archivées retirées totalisent 5 622 020 octets logiques ; seul le
pointeur de reprise reste dans le scratch. L'empreinte avant retrait dépasse
l'estimation initiale de 4 Mo. Les empreintes de sources sont normalisées LF
pour la vérification Windows/Linux ; l'archive garde les octets réellement lus.
