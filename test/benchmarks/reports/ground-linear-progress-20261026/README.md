# Progression Ground aux coutures et plan complet

Base : `39f2f7a2`. Périmètre KIN-001/STREAM-001/REG-002 ; les tickets globaux restent ouverts.

Le suivi pouvait rester sur un segment entrant presque nul orienté à l'opposé
du trajet sortant. La capture native atteint alors la limite inchangée de
16 384 pas, à 13,1317 m de la destination résolue. Le prédicat de progression
reconnaît désormais une observation avancée sur le rayon sortant, dans la
fenêtre et la tolérance publiques. Il respecte les espaces de référence/volumes
entrants et sortants ; les vérifications de support du prochain déplacement
restent obligatoires. Aucun snapping ni epsilon métier ajouté.

Le rejeu historique élargi a aussi révélé un refus d'assemblage : une courbe
refusée pouvait posséder une union Ground valide et toutes ses cordes supportées,
mais perdre son plan discret complet. MotionPlan conserve cette unique feuille
avec son statut explicite `fittingFailed` et ses contrôles ordinaires par pas.
Une union invalide, un corps incompatible ou un quota dépassé restent refusés ;
aucun repli en feuilles locales omettant la couture n'est admis.

Les cinq contrats restent portés par les propriétaires existants : intention et
configuration publiques ; proposition MotionPlan privée ; certificat de support
Ground ; admission du plan par le contrôleur ; autorité d'exécution inchangée.
Le prédicat pur coûte O(1) temps/mémoire ; le balayage monotone des nœuds inspectés
coûte O(N), avec O(1) mémoire locale, hors callbacks, support et destruction.
Aucun mode, ABI, défaut, budget, autorité ou chemin concurrent ajouté.

## Cinq catégories de validation

1. Régressions avant/après : capture native 16 384 pas sans arrivée → **415 pas**
   sur les deux OS ; **1 008 variantes** d'axes/échelle/sens/petits segments,
   observations et espaces, avec/sans contrainte. Les rouges capture, transfert
   entrant et assemblage sont conservés. La régression d'assemblage vérifie
   aussi les refus de gabarit, trou et quotas.
2. Consommateurs : **29/29 contrats par OS**, puis Gradle/FFM/publication,
   y compris corpus historique réservé et consommateurs Studio headless. Le
   premier passage 28/29 reste archivé, sans exclusion du test initialement rouge.
3. Corpus externes : six configurations Recast par OS, mondes avant/après
   édition et deux sens, **1 536 comparaisons par OS**, zéro perte, point hors
   support ou erreur. Les 64 parcours par OS donnent **30 arrivées**, 16 refus
   de corps et 18 refus d'observation ; **zéro limite d'itérations** contre six
   auparavant. Les 24 départs projetés compatibles arrivent. Les quatre routes
   supplémentaires conservent le contrat de projection ; les 37 différences
   d'actions et leurs 54 actions attachées ne prouvent pas leur exécution.
4. Revue et mémoire : cinq unités Clang passent sans suppression ; trois contrats
   Memcheck totalisent 2 650 153 allocations/libérations, zéro erreur/fuite.
   Les deux erreurs initiales d'import de test sont conservées et corrigées.
5. Ressources : 21 gardes absolus et quatre comparaisons contrôlées de huit
   triplets passent aux seuils inchangés. Les objets de workload restent identiques ;
   quatre clients changent. Pas de gain CPU général déduit. Profil courant de trois
   replays réservés : 14 037 échantillons, zéro perdu, 58 268 149 523 cycles estimés ;
   `covers` représente 18,13 % des cycles propres. Le profil inclut préparation,
   requêtes et contrôleur ; certaines bases DWARF restent inconnues. Il ne constitue
   ni une comparaison avant/après ni une preuve d'horloge globale.

![Parcours et capture](progress.png)

La première figure distingue les arrivées des refus attendus et des limites non
passantes, sur la même population de 64 cas ; la capture compare une limite
atteinte avec une arrivée mesurée.

![Profil courant](flamegraph.png)

[Flamegraph interactif](flamegraph.svg) : largeur = cycles échantillonnés estimés,
hauteur = pile ; cliquer pour zoomer. Aucun pourcentage de contrôle universel.

## Preuves, stockage et limites

`qualification.json` indexe les résultats ; `evidence.zip` conserve commandes,
entrées, sorties, identités et rouges. `verify.py --check-source --check-references`
vérifie l'archive et les 20 références courantes. Le profil brut et ses piles
textuelles sont compressés séparément dans le scratch ignoré, sous le chemin et
les empreintes de `raw-profile.json` ; `--check-profile` vérifie leur conservation.
Le reçu `cleanup.json` mesure les octets logiques retirés après archivage vérifié,
pas une contraction du VHD. Les SDK/caches et références actives restent en place.

La revue automatique a initialement refusé Clang pendant un build CMake Linux.
Elle a été différée jusqu'à sa fin puis exécutée avec succès, sans contournement.
Le reçu initial est conservé.

Ces parcours intègrent cinématiquement les observations sous l'enveloppe du
provider. Ils ne qualifient pas tous les contacts physiques hôtes/Jolt, les actions,
les obstacles inconnus, tous les arrêts/reprises ou le Lab interactif. Prochaine
obligation : exécuter les différences d'actions et vérifier leur publication et
leur autorité physique. **remaining : 122/222 validées, 100 ouvertes** ; ce lot
résout les six stagnations connues sans clore une obligation plus large.
