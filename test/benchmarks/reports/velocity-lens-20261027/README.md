# Intersection numérique des contraintes de vitesse

Base contrôlée : `dab696a8`, 27 octobre 2026. Tickets KIN-001, ARCH-001,
REG-002. Correction du seul propriétaire de production
`native/internal/rgn/motion/control/velocity_envelope.h` ; aucun nouveau mode,
réglage, ABI ou limite physique. **Remaining reste à 124/222, 98 ouverts** :
ce lot corrige un défaut rencontré pendant la qualification du look-ahead,
sans clore cette obligation plus large.

Un parcours retenu en S, Hermite, portée 8 m et vitesse 0,125 m/s refusait sa
troisième commande. L'accélération binaire32 observée avait une norme
2,0000000397028943 ; son freinage théorique arrondi redonnait la même vitesse,
mais remettre cette accélération à zéro exigeait un jerk
64,000001270492618 pour une limite de 64. Cela ne prouve pas l'absence d'une
autre vitesse admissible. Les entrées et le refus original sont conservés.

Le préparateur réduisait les rayons avant un projecteur appliquant déjà son
inset : cette double réduction pouvait effacer une intersection mince.
L'inset est maintenant appliqué une seule fois et borné par les rayons et les
recouvrements des paires : `2*m <= r1+r2-distance`. Cette condition nécessaire
ne certifie pas l'intersection complète. Si l'ancre de freinage arrondie refuse
le certificat existant, le même projecteur reçoit une préférence de repos.
Zéro reste un objectif projeté, pas une commande d'arrêt instantané.

Le statut de succès du projecteur **et** le certificat physique binaire32
inchangé restent obligatoires. Aucun résultat épuisé n'est accepté. Voie rapide,
512 itérations, voisinage de réparation 729, 16 bissections, limites publiques,
défauts et contrats de refus sont conservés. Dykstra et les autres stratégies
de projection ne changent pas. Pas de branche liée à une scène ou à une entrée.

La borne géométrique coûte O(B²) en temps, O(1) en mémoire auxiliaire/retenue,
sans allocation/callback/réclamation ; B=3 dans ce propriétaire, trois paires.
Le commentaire décrit cette correction de préparation, sans prétendre à une
amélioration asymptotique du solveur. Le freinage calculé est partagé par la
préparation et le fallback, sans seconde autorité de mouvement.

Le contrat de valeur commun reste dans `motion/control`, consommé par le
contrôleur et les stratégies d'arrivée/détour. Intent garde les limites et
l'observation ; Candidate propose une vitesse sans publier ; Certificate
vérifie ses dérivées réelles ; Admission et ExecutionAuthority restent chez
leurs propriétaires. Aucun bus, registre ou chemin de publication parallèle.

| Catégorie ciblée | Preuve retenue |
| --- | --- |
| Rouge → vert du noyau | Test permanent : 108 variantes par OS, trois échelles spatiales, trois cadences, trois plans, deux signes, deux préférences initiales ; repos exact en au plus 256 frames, normes calculées indépendamment en double sur les dérivées float, sans epsilon. Le premier cas refusait à la frame zéro avant correction. |
| Parcours et consommateurs directs | Cinq contrats uniques par OS : velocity-envelope, reachable-velocity, physical-intents, ground-motion-corpus et movement-controller. Dungeon édité dans les deux sens ; 18 anciens parcours de bordure et leurs limites de 600 pas conservés, plus les anciennes récupérations/boucles/croisements. Sonde native archivée : 16 parcours retenus en S par OS, quatre modes, deux portées/vitesses, deux arrêts explicites avec huit observations au repos puis reprise, support balayé et cinématique vérifiés par pas. |
| Requalification historique | Même SDK courant et même workload, seul ancien propriétaire superposé depuis la base : 59/64→64/64 arrivées cinématiquement valides par OS. Les cinq anciens refus de commande sont séparés du certificat. Cette sonde `setTrajectory` ne possède aucun certificat de monde retenu ; elle ne qualifie pas les collisions hôtes. Les sept alertes combinées d'une sonde plus ancienne gardent leur date et leur contexte. |
| Revue et mémoire | Cinq unités strictes Clang passent : deux tests, contrôleur, arrivée et détour. Memcheck du noyau : 114 allocations/libérations, 78 720 octets, zéro erreur/fuite. Aucun relevé global du dépôt déduit. |
| Non-régression et observation CPU | Deux seuls exécutables de benchmark concernés : navigation-engine et avoidance, huit triplets chacun, mêmes objets workload et gardes historiques. Profil natif du corps de test répété 1 024 fois dans un processus : 126 échantillons, zéro perdu, oracle de test inclus. Profil et trace inspectés. |

Les premiers rapports à cinq tests sont **globalement en échec** : leurs quatre
autres contrats passent, mais le test de bordure exigeait qu'une implémentation
interne refuse. La sonde indépendante constate désormais 18/18 commandes directes
sûres et 18/18 parcours complets arrivés. Le test permanent accepte cette
amélioration uniquement après vérification du support balayé, des dérivées et
du certificat inchangé ; ses parcours complets et sa limite restent obligatoires.
Le contrat contrôleur final est relancé seul par OS. Un include manquant du
nouveau test est ensuite corrigé ; seul le noyau est relancé. Les rapports
initiaux rouges et les diagnostics de compilation/revue restent dans l'archive.

| Benchmark Linux | Référence médiane | Candidat médian | Plafond inchangé | Contrôle |
| --- | ---: | ---: | ---: | --- |
| navigation-engine | 31,654 ms | 31,056 ms | 36,654 ms | Stable, passant |
| avoidance | 55,757 ms | 55,924 ms | 61,333 ms | Stable, passant |

Les contrôles fonctionnels, ressources et absolus passent. Le pic candidat
avoidance de 73,325 ms reste conservé ; les médianes ne promettent pas un temps
réel universel. Le profil montre encore la projection parmi les coûts du
workload ; 126 échantillons ne justifient aucune conclusion CPU fine. Le pilote
initial dominé par le lanceur Python est conservé séparément, sans attribution
de ses coûts à la navigation. Aucun benchmark n'est rejoué pour chercher un vert.

![Continuation mesurée : vitesse, accélération, jerk exporté et déplacement](continuation.png)

Vert : sorties natives et intégration, six pas à 1/32 s jusqu'au repos exact.
Le jerk affiché vient de la commande exportée, pas d'une dérivation graphique.
Le déplacement est mesuré depuis le premier échantillon.

![Profil natif du workload de contrat](flamegraph.png)

Largeur : échantillons de cycles ; hauteur : pile d'appels. Version interactive
dans `profile/flamegraph.svg` de l'archive, outil FlameGraph fixé au commit
`d9fcc272b6a08c3e3e5b7919040f0ab5f8952d65`. Release, attribution aux fonctions,
oracle inclus, aucune qualification de toutes les boucles du projet.

Les essais de garde de décroissance et d'acceptation de diagnostic épuisé sont
rejetés et archivés : ils perdaient des variantes. Seule la préparation finale
est intégrée. `release-witness-proposal/matrix.cpp` est le workload de corridor
original avec poursuite des 16 cas ; les replays finaux le lient au SDK réel,
sans les overlays expérimentaux. La borne de 16 384 pas reste inchangée.

Le contexte de viabilité vitesse/accélération/jerk est documenté dans la source
primaire [Ruckig](https://github.com/pantor/ruckig). Son modèle continu n'est pas
le certificat discret RGN ; aucun code ou dépendance n'en est intégré.

Les contrats retenus supposent une observation compatible et un monde/support
stable. Le lot ne qualifie ni toutes les situations physiques, ni le jerk
continu, les actions/mutations multi-providers, ni l'absence d'arrêt superflu
à chaque waypoint. Prochaine action : conserver une matrice permanente des
parcours physiques de look-ahead avec sens, repères, échelles, arrêts/reprises.
Pas de campagne Java/Studio/GPU ou de benchmarks sans lien déclenchée ici.

Preuves : [qualification](qualification.json), [archive](evidence.zip),
[reçu de nettoyage](cleanup.json), [vérificateur](verify.py).
`python test/benchmarks/reports/velocity-lens-20261027/verify.py --check-source`
vérifie les hashes et verdicts, sans reconstruire ni rejouer les mesures.
17 579 307 octets logiques de scratch, sources/rouges/profils inclus, remplacés
après vérification par une archive de 5 389 219 octets. SDK configurés réutilisés ;
aucun clone. Scratchs WSL du lot absents au contrôle final ; aucune contraction
du VHD ou mesure disque globale revendiquée.
