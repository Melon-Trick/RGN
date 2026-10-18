# Placement initial et réservations sous contrat

Lot du 18 octobre 2026, préparé sur `978619f0`. Le démarrage Studio peut composer
les places d’arrivée avec des réservations explicitement activées. Le catalogue
conserve maintenant la sous-région et sa précision dans ses requêtes privées,
ses prévisions et son admission. Aucun réglage, défaut, rayon, marge, fenêtre,
quota ni ABI n’est augmenté ; les cibles originales restent dans le document.

Cette livraison porte sur **16 cohortes de quatre acteurs par plateforme**,
soit 64 arrivées Windows et 64 Linux, plus quatre reprises de catalogue/16 arrivées
supplémentaires par plateforme. Ce ne sont pas des cohortes de 64 ou 80 résolues. PLAN-001,
ARCH-001 et Ground restent partiels ; `remaining` garde 108 cases cochées et 104 ouvertes.

## 1. Autorité et admission au démarrage

Le placement était refusé dès que les réservations étaient activées. Une
régression C++ reproduit ce refus avant modification ; les quatre autres
contrats du scope passent dans la même exécution rouge.

Le propriétaire de groupe prépare désormais les contrôleurs placés, puis le
propriétaire de réservations prévoit et certifie ces contrôleurs avant le premier
mouvement. Les deux transactions gardent leurs quotas et leurs responsabilités.
Ce ne sont pas une nouvelle implémentation CBS ni un réarmement de la guidance.
Le placement ne sélectionne jamais une stratégie de réservation à la place de l’utilisateur.

`allow_rested_retarget` et `allow_stationary_guidance` doivent rester désactivés
avec les réservations : leurs remplacements en cours d’exécution ne possèdent
pas de transaction commune couvrant les horaires. Les trois combinaisons de ces
grants restent refusées avant publication des sous-régions, pour les deux placements.
Actions/modèles, trafic, formations et autres capacités non représentées gardent
leurs refus. Aucune permission ni méthode de recherche n’est activée implicitement.

Un refus du placement conserve les contrôleurs initiaux. Une admission géométrique
réussie peut ensuite être suivie d’un refus temporel : le résultat reste inspectable,
avec les contrôleurs placés mais aucun mouvement autorisé. `Runner::rebuild` peut
alors réussir comme construction tout en conservant un verdict de navigation
`failed` ; ce résultat n’est jamais une autorisation de démarrer.

## 2. Réparer la destination active dans le catalogue

L’audit du nouveau chemin trouve un autre défaut de composition : le catalogue
reconstruit ses candidats depuis `live.targets`, qui conserve le but original.
Il perd ainsi la place déjà attribuée et récupère la précision originale, plus large.
Après la seule ouverture du démarrage, deux des quatre scènes catalogue sont
refusées ; les deux variantes transformées annoncent quatre terminaisons tout en
finissant à 1,9–3,2 m des places dont la tolérance vaut 0,20 m.
Ces rapports rouges sont retenus, sans les présenter comme des arrivées à la place.

Les adaptateurs de valeur du propriétaire du catalogue conservent la région capturée.
Une alternative déclarée peut proposer une sous-région ; l’absence de nouvelle
région conserve celle de la route source. Le port natif de confinement certifie
chaque candidat, et la fabrique de contrôleur applique sa précision. Les sorties
restent ensuite soumises au catalogue physique natif et à sa publication atomique.
Les nouvelles requêtes ne réécrivent jamais les cibles du document ou de l’acteur vivant.
Les consommateurs sans placement conservent la destination physique de leur route de base.

Les quatre scènes corrigées finissent toutes au repos dans la place, avec des
écarts finaux inférieurs à 0,20 m. L’essai isolé précède l’intégration ; les mêmes
propriétés sont ensuite des assertions permanentes du contrat C++ de placement.

## 3. Exécution complète, géométrie et tubes natifs

| Axe | Valeurs qualifiées |
| --- | --- |
| Placement | grille tangente, périmètre à coût minimal |
| Réservation | priorité, CBS exact, CBS borné facteur 1,25, catalogue CBS borné facteur 1,25 |
| Variation | originale ; ordre inversé, rotation/translation, vitesse à 75 %, dimensions corporelles à 80 % |
| Population | quatre sphères, sur le plan Ground importé |
| Plateformes | Windows x64 GCC13, Linux x64 GCC13 |

Les 16 cohortes de chaque plateforme arrivent réellement au repos, dans chacune
des sous-régions attribuées. Les verdicts sont `succeeded`, les premières alertes
restent absentes, les réglages et buts demandés restent inchangés.

L’audit indépendant partagé vérifie toutes les trajectoires sphériques balayées,
les échantillons de corps, la vitesse, l’accélération et le jerk enregistrés.
La séparation physique minimale mesurée est 0,10209067 m dans ce périmètre.
Un vérificateur C++ séparé réadmet les horaires initiaux et soumet chaque pas
observé au vrai `NavigationReservations::checkStep` : **25 856 contrôles par
plateforme**, avec la marge configurée de 0,05 m, passent. Aucun nouveau rayon,
timing ou oracle géométrique n’est introduit par ce vérificateur.

Pour les 16 cas de démarrage, le nombre d’admissions reste identique entre le
rapport initial et la fin ; le compteur à un des cas CBS correspond à l’admission
initiale à t=0. Le vérificateur ne masque donc pas une modification d’horaire.

Quatre autres cohortes par plateforme demandent explicitement un recalage du
catalogue après l’arrivée du premier membre, pendant que les autres bougent.
La régression rouge refuse alors la préparation du membre tenu sans contrôleur.
Le membre au repos suit maintenant la prévision stationnaire existante, sans
reconstruction de contrôleur ; sa région reste certifiée par le catalogue.
Les quatre groupes terminent leurs 16 acteurs, avec une seule nouvelle admission
et les positions déjà arrivées conservées exactement. Le test soumet tous les
pas observés à la table courante, y compris après remplacement : **6 472 checks
supplémentaires par plateforme** passent, ainsi que l’audit physique indépendant.
Une route de base hors région est refusée avant tout accès aux alternatives ;
elle ne peut laisser un préfixe vide utilisé comme candidat de base.

![Grille et catalogue, horaires natifs et observations](reserved-catalog.png)

![Périmètre transformé et dynamique variée](reserved-perimeter.png)

Bande pâle : horaire natif alloué ; ligne colorée : positions exécutées ; rond :
départ ; étoile : fin observée. Vitesse calculée depuis les positions natives.
Les métriques affichées décrivent ces exécutions, sans comparaison de gain CPU.
Les graphes représentent la cinématique du runner ; `physics=not_simulated`
reste distinct d’une qualification de physique hôte externe.

## 4. Refus, anciens consommateurs et ports

Pour chaque placement et plateforme, trois refus distincts restent prouvés à
zéro pas : chevauchement physique (`actor_collision`), corps physiquement disjoints
mais marges en conflit (`reservation_initial_overlap`), quota CBS d’un octet
(`reservation_recovery_failed`). Ni arrivée, ni élan, ni réglage réécrit n’apparaît.
L’attente erronée du premier diagnostic est corrigée dans le test, après capture
du rapport natif ; le garde physique reste prioritaire, sans changement de production.

Une campagne de **77 contrats par plateforme**, puis Java FFM et publication locale,
passe avant l’intégration du dernier adaptateur du catalogue. Ses sources et rapports
sont capturés séparément. Elle comprend les corpus Recast, mondes édités et sens
inversés, suivi, incrémental, formations, contrôles de frontière et transports.
Après l’adaptateur et sa revue finale, **15 contrats Studio/configuration par
plateforme** repassent, puis les cinq contrats du scope ciblé après séparation
de la fixture de reprise : nouveaux groupes, réservations, reprises, actions, trafic
réservé, rapports et les trois anciens catalogues (`slot`, variantes physiques, 12).
Les binaires natifs hors Studio et leurs contrats ne changent pas entre ces phases.

Les deux archives natives sont identiques à la qualification du noyau de freinage.
Les hashes des 21 benchmarks figés et de ses sources sont vérifiés inchangés :
leurs preuves restent [datées et limitées](../ground-occupation-recovery-20261018/README.md).
Aucun nouveau comparatif de timing ni gain de performance n’est revendiqué ici.
Le panneau conserve les choix explicites et son texte décrit la nouvelle compatibilité,
sans modifier les permissions. Le desktop Windows final est compilé ; aucune session GUI interactive ou qualification
macOS/ARM64/globale des tests Studio n’est ajoutée.

## 5. Architecture, ressources et limites

La composition réutilise les ports de placement, de requête, de confinement,
de prévision et de réservations. Les helpers de destination ne portent que des
valeurs ; ils n’exécutent ni recherche ni callback et ne retiennent aucun propriétaire.
Aucune identité publique ou copie d’algorithme n’est ajoutée dans les consommateurs.
Les constantes générées et l’ABI1.131/561 exports restent inchangés.

Trois unités passent le lint strict Clang22. Les refus pour imports C++
indirects sont conservés puis corrigés par l’inclusion des propriétaires.
Complexité cognitive mesurée : admission initiale 10→12 ; orchestrateur du catalogue
137→131, avec adaptateurs de valeur 1/1/3 et préparation privée8. La fixture initialement à 27 est séparée par rôle :
variation3, exécution7, matrice6 ; reprise37→13. Le catalogue conserve une orchestration héritée
encore trop vaste ; ce constat reste sous ARCH-001/PLAN-001. Ce lot ne constitue
pas un scan statique ou une qualification architecturale globale, ni un nouveau
passage Clang d’exécution/ASan/UBSan pour l’adaptateur Studio. Après la séparation
finale de l’adaptation de valeur, 76 rapports complets (38 par plateforme) restent
identiques hors les durées CPU explicitement déclarées, dont `reservations.recovery_ms` ;
aucune trajectoire, ressource ou alerte n’est exclue de cette comparaison.

Le ledger spatial et le budget de réservation sont distincts. Un diagnostic
initial de 64 contrôleurs utilise d’abord les 3 MiB du propriétaire de guidance :
les quatre appels exact/borné sont refusés au budget. Les quatre autres appels
utilisent ensuite les 64 MiB déjà configurés pour CBS, sans hausse de réglage :
les corps initiaux sont admis mais les deux catalogues de routes fixes restent
`noPath`, en exact comme en borné, dans la fenêtre de départ configurée.
Ces prévisions diagnostiques prolongent le maintien final jusqu’à la fin commune
dérivée des plafonds (environ 275,733 s), pour représenter des corps restant garés.
Ce maintien diffère du dwell nominal d’une seconde ; le verdict ne doit pas être
présenté comme une exécution du démarrage produit avec son seul dwell nominal.
Ces huit previews privés n’installent aucun plan ni réservation et ne qualifient
pas l’exécution collective ou la mémoire globale. Leurs rapports initiaux sont
identiques à ceux du rapporteur sans instrumentation, hors les durées CPU déclarées.

Les grands flux, capsules lentes, capacités mixtes/inclinées et physique hôte
restent ouverts. Les [régressions du réarmement](../ground-occupation-divergence-20261018/README.md)
restent conservées ; aucune relance privée n’est réintroduite. La prochaine action
est d’évaluer les grands flux avec cette composition explicite et de distinguer
les limites de catalogue/fenêtre/points des défauts génériques de progression,
sans augmenter les défauts ou plafonds. Les huit grands optimums exacts ne
redeviennent pas un critère de clôture du [CBS borné accepté](../../../../docs/cbs_delivery_scope.md).

## Preuves et rejeu

`qualification.json`, `validation.tar.xz` et son manifeste/hash retiennent les
scènes, rapports, états rouges/verts, recettes et identités, contrôles physiques
et de tubes, publications Java, logs statiques et images inspectées. Les binaires
ne sont pas embarqués ; les archives de référence restent des entrées de validation.

Le feedback ciblé reproductible est `python tools/test/development.py --scope arrival-storage`
sur l’arbre configuré. Le scope final `arrival-reserved-catalog-final` et les
recettes de plateformes sont conservés dans l’archive ; Linux headless n’a pas
la cible desktop Windows. Les rapports Linux actifs sont écrits sous `/tmp`, puis
copiés après terminaison. Les scripts de diagnostic exigent les SDK/objets
préparés indiqués dans leurs recettes ; ils ne constituent pas une installation autonome.
