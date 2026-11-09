# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T171 — Spline cubique naturelle et réalisation physique

### Contexte et exigences

U24 exige des passes natives sélectionnables/composables préservant jonctions,
événements et contraintes physiques ; U04/U07 imposent réglages publics et
ressources bornées ; U19–U22 gardent les mouvements chez l'hôte ; U25 demande
le même service via le binding. L'utilisateur a précisé « naturelle » pour sa
question sur Cubic Spline Path Smoothing. Cela identifie une famille, sans
transformer Catmull–Rom en cette spline ni prouver sa présence actuelle.

Au démarrage, le registre proposait greedyShortcut, catmullRom et
gradientDescent. Le lot C++ ajoute maintenant naturalCubic et sa réalisation
physique qualifiée ; le transport C/Java reste à terminer. Résultat natif :
[docs/kernel.md](docs/kernel.md#natural-cubic-smoothing). Le contexte de la tâche
précédente est archivé dans [docs/build.md](docs/build.md#profile-local-steering-java).

### Constat vérifié

SmoothingPass.reshape ne reçoit que des nœuds internes ; les états et temps
extérieurs restent fixes, y compris les vitesses. Catmull–Rom recalcule les
tangentes intérieures et garde celles des bords. Copier cette pratique ne
prouverait ni une naturelle ni la continuité C² du mouvement exécuté.

Une naturelle impose les dérivées secondes nulles aux extrémités de son paramètre.
Ses dérivées premières résultent de l'interpolation : elles ne coïncident pas
en général avec deux vitesses physiques imposées. Distinguer géométrie et temps
physique. Une courbe n'est pas une preuve de collision, de dynamique réalisable
ou d'arrêt. applyShape et la réalisation des modèles restent à auditer.

### Décisions et alternatives à instruire

Réutiliser registre, préparation physique et publication existants. Algorithme
concret sous motion/smoothing/algorithms/ ; seuls mécanismes partagés utiles
sous detail/. Aucun moteur de courbes/autorité parallèle. Définir le paramètre,
les conditions de bord et la réalisation avant d'ajouter l'API ou une clé.

Étudier le système tridiagonal non uniforme, trois composantes et factorisation
commune : cible O(N) construction/stockage pour N nœuds, sous quotas, assembly/
élimination/substitution débitées. Séparer coûts de lookup/évaluation, modèle,
validation et résultat. Pas de matrice dense, échantillonnage illimité ou grant
renouvelé. Implémenter nos formules, sans importer le code consulté ni ajouter
une dépendance de production à ces projets.

Comparer spline temporelle naturelle avec refus des vitesses de bord incompatibles,
géométrie naturelle avec réalisation/retiming explicites par les mécanismes hôtes,
et interpolation à dérivées imposées. Cette dernière reste une alternative,
pas une naturelle rebaptisée. Ne pas affaiblir les états protégés pour réussir
un exemple. Si un contrat commun doit évoluer, documenter unités, ownership,
capacités, quotas, ABI et consommateurs avant son implémentation.

Traiter dégénérescences, paramètres non croissants, non-finis, overflow et
sous-résolution explicitement ; aucun epsilon comportemental privé. Vérifier
compatibilité mathématique et physique ; ne pas promettre C² final si une
passe suivante modifie la courbe. Le contrat natif est défini ci-dessous ; sa représentation C/Java reste à arrêter.

### Sources indépendantes revérifiées

- [Carl de Boor, cubspl / A Practical Guide to Splines](https://pages.cs.wisc.edu/~deboor/pgs/cubspl.f) :
  système tridiagonal non uniforme, conditions de dérivées et coefficients.
  Source primaire consultée, aucun code repris ; ne certifie pas nos mouvements.
- [SciPy, CubicSpline](https://docs.scipy.org/doc/scipy/reference/generated/scipy.interpolate.CubicSpline.html) :
  distingue natural/clamped/not-a-knot/periodic, abscisses finies croissantes
  et dérivées. Oracle de développement éventuel, pas de dépendance runtime.
- [Boost Math, cardinal cubic B-spline](https://www.boost.org/doc/libs/latest/libs/math/doc/html/math_toolkit/cardinal_cubic_b.html) :
  alternative à pas uniforme, dérivées de bord et construction linéaire ;
  ses conditions ne définissent pas notre naturelle non uniforme.
- [OMPL, validation états/mouvements](https://ompl.kavrakilab.org/stateValidation.html) :
  endpoint/géométrie insuffisants, validateurs hôtes et limites du contrôle
  discret ; conserver la validation physique existante.

Les décisions détaillées doivent confronter ces apports et leurs différences
aux contrats du dépôt ; trois liens ne remplacent pas la justification.

### Décision du raccord natif — nœuds libres et certificat de référence

Le temps physique existant est le paramètre, sans retiming implicite.
Les positions/vitesses extérieures et jonctions protégées restent fixes.
Pour une fenêtre de nœuds libres, calculer la naturelle puis projeter leurs
positions sur les deux contraintes linéaires de vitesse extérieure. Choisir la
correction de norme euclidienne minimale, sans poids caché : ce critère définit
l'algorithme, et non un réglage utilisateur. Les nœuds protégés divisent les
fenêtres. Les points intérieurs ne sont pas des passages obligatoires ; l'hôte
doit les protéger s'ils le sont. C'est une naturelle passant par les nœuds
ajustés, pas une interpolation qui promet de garder tous les points originaux.

Deux réglages nouveaux explicites dans SmoothingNaturalSettings :
maximumDisplacement (longueur) et maximumAccelerationError (longueur/temps²).
Aucun défaut privé. Refuser la proposition si le déplacement excède sa borne.
Les cas de rang insuffisant ne peuvent satisfaire arbitrairement deux vitesses :
ils conservent l'entrée sur refus, sans changer une extrémité ni réessayer.
La préparation physique et le coût exact restent les arbitres de publication.

Une factorisation tridiagonale commune résout les dérivées et les deux adjoints
qui donnent les sensibilités aux vitesses de bord. Projection à deux lignes
par orthogonalisation puis réorthogonalisation fixes : O(N) temps/mémoire,
sans matrice dense ni équations normales qui carréent le conditionnement.
Ces deux passes font partie de l'algorithme ; ce ne sont pas des retries.
Pivots, normes, valeurs et sous-résolutions non représentables donnent un
refus numérique explicite, sans epsilon caché ni budget accru.

Ajouter au modèle une capacité optionnelle cubicReference : quatre contrôles
Bézier relatifs à la position initiale, référence cubique exacte interprétée
par sample/bounds. Par défaut elle est inconnue ; le déclaratif l'atteste avec
ses contrôles existants. Une extension opaque doit l'attester pour bénéficier
de ce contrôle, pas réussir un échantillonnage fini supposé prouver une cubique.
Cette extension C++ est compatible source par défaut, mais impose de reconstruire
les binaires ; le produit n'est pas encore une release SDK stable.

Ajouter une surcharge commune reshape avec contraintes de courbe :
continuité d'accélération et accélération extérieure nulle sous la borne
publique, contrôlées sur les cubiques réellement préparées. L'ancien reshape
garde son contrat. La préparation, le corps, les contacts, les prix, les
versions et le rollback restent dans le propriétaire commun. Le modèle ne
change pas, aucune autorité nouvelle. Les refus comptent comme propositions
rejetées ; READY inchangé ne constitue pas une preuve de naturelle réalisée.
Une passe suivante peut modifier cette propriété, à documenter.

Sources indépendantes complémentaires :
- [Stanford EE263, moindres normes](https://web.stanford.edu/class/archive/ee/ee263/ee263.1082/lectures/min-norm.pdf) :
  projection minimale sous égalités ; ne fournit pas notre raccord spline/hôte.
- [LAPACK, DGTSV](https://netlib.org/lapack/explore-html/d6/ddb/group__gtsv_ga6b06a11b8e2dced10bc9cd3c20a09484.html) :
  structure tridiagonale, RHS multiples, pivot nul explicite. Notre matrice
  naturelle est symétrique à diagonale strictement dominante ; aucune reprise
  de son code à pivotement général.
- [LAPACK Working Note 204](https://netlib.org/lapack/lawnspdf/lawn204.pdf) :
  orthogonalisation et seconde passe ; pas une garantie pour des données hors
  plage de représentation.
- [Eigen, méthodes de moindres carrés](https://libeigen.gitlab.io/eigen/docs-nightly/group__LeastSquares.html) :
  perte de précision des équations normales, alternative QR/SVD.
Les sources de Boor/SciPy/Boost ci-dessus définissent la famille et les
alternatives ; OMPL motive le maintien de la validation de toute la trajectoire.

La première unité implémente/qualifie le service C++ dans son registre.
T171 reste ouverte jusqu'au transport C/Java complet : les DTO C actuels ne
doivent pas être allongés en silence pour y ajouter les réglages naturels.
Auditer et documenter la compatibilité cohérente pour profils et appels directs,
puis leur copie/inspection et leurs tests sur les deux OS.

### Qualification et critères de fin

Cinq catégories ciblées dans les arbres Windows/Linux existants :

1. Mathématiques : interpolation, dérivées aux jonctions et conditions naturelles
   aux bords, avec exemples analytiques indépendants des formules implémentées.
2. Numérique : deux nœuds, points confondus, intervalles non uniformes, non-finis,
   temps sous-résolus et translations lointaines ; refus explicites.
3. Physique/propriété : réalisation sol/volume, états et vitesses protégés,
   collisions, corps/modèles hôtes ; aucune autorité sur refus ou tangente
   extérieure modifiée silencieusement.
4. Composition/ressources : seule et en chaîne, jonctions remappées, plafonds
   nœuds/travail/scratch/sortie, pic cumulé, entrée conservée.
5. Transport/Java : algorithme natif identique, profils/permissions/provenance,
   FFM régénéré si nécessaire, direct et paquet installé.

Mettre la portée dans tools/test/DEVELOPMENT.md avant les nouveaux tests.
Rejouer smoothing et ses seuls consommateurs directs ; pas de campagne entière
Studio/Paper. Format/noms, sources et provenance éventuelle obligatoires.
Aucun gain de performance sans mesure comparable. Après preuve, archiver
contexte/résultat/limites dans docs/, actualiser audit/backlog, commit/push,
puis remplacer entièrement cette tâche.

### Prochaine action

Terminer le raccord C/Java du contrat natif validé : auditer la version d'ABI,
les DTO partagés, tous leurs consommateurs et les vérifications de chargement.
Documenter le choix de compatibilité avec trois sources indépendantes, puis
exposer sélection/réglages naturels, copie/inspection et profils dans le même
convertisseur. Régénérer les FFM et qualifier appels directs et paquet installé
sur Windows/Linux. Aucun accord d'architecture supplémentaire dans ce périmètre
délégué. T171 et l'objectif global restent ouverts.


### Résultat intermédiaire et régression du banc

Les cinq catégories natives passent sous Windows et Linux. L'oracle
non uniforme utilise une élimination/KKT rationnelle indépendante des adjoints
et de la projection QR. Le travail/scratch de 16 puis 32 phases est mesuré
par les crédits et allocations demandées, sans promesse de temps/RSS.

Le test legacy navigation-smoothing-native-integration échouait avant le
smoothing (Ground NO_PATH, un état, zéro arc). Le témoin reconstruit depuis
HEAD 130e3ebbe, sans les modifications T171, reproduit exactement cet échec.
Les sources ont été restaurées et l'arbre existant reconstruit ; aucun SDK
ou worktree de comparaison n'est conservé.

Sa géométrie plaçait le sol à la hauteur de référence du corps, au lieu de
plane() - shape.bottomOffset(). Avec cellule verticale .25 et décalage .1,
les sommets rasterisés à .25 dépassaient la couverture attendue : tous les
états générés étaient rejetés. La fixture de suivi applique déjà la convention
correcte (commit f9c721ca3). Le banc de smoothing construit désormais sa surface
depuis la même enveloppe. La correction du banc est isolée dans le commit
57de34342, poussé. Les 22 tests ciblés passent sur Windows et Linux après
reprise effective de l'exécuteur. Le contrôle ressources confirme 914 crédits /
6 088 octets pour 16 phases et 1 842 / 10 632 pour 32 phases sur les deux OS.
Le transport C/Java des nouveaux paramètres reste ouvert dans T171.

Contrôles du lot natif : clang-format 22.1.8 conforme sur 441 fichiers possédés ;
nommage sans diagnostic via les quatre unités modifiées, 58 fichiers couverts.
Les 383 autres fichiers sont hors de cette base ciblée et ne sont pas audités
par ce résultat. Aucun changement du document utilisateur steering.txt.


### Décision du transport — ABI 4 explicite, conversion unique

Audit actuel : rgnAbiVersion retourne 3, GroundPlanner.loadLibrary exige 3
avant d'ouvrir les propriétaires, et les tests C vérifient ce même numéro.
RgnSmoothingSettings alimente déjà appels directs, créations de profils et
surcharges ; RgnNavigationSmoothingInfo est incorporé au rapport d'inspection.
Ajouter des champs changerait les tailles/offsets. Le numéro d'ABI passe donc
explicitement à 4, annoncé dans le header par une constante extraite, utilisée
dans la bibliothèque et sa façade Java. Un ancien JAR exigeant 3 refuse la
nouvelle bibliothèque ; le nouveau refuse la 3 avant les appels de navigation.
Les clients C doivent vérifier la version avant toute utilisation des DTO ;
la bibliothèque ne peut déduire la taille réelle d'un pointeur C ancien.

La refonte n'est pas une release SDK stable. Choisir la rupture explicite plutôt
que dupliquer les fonctions Ground/Volume/Mixed/session/profil pour chaque
DTO V2, ou introduire une chaîne d'extensions générique pour deux valeurs.
Aucun champ existant n'est réaffecté. Les IDs 0–3, dont HOST=3, sont conservés ;
NATURAL_CUBIC est ajouté après eux. Deux scalaires et une présence typée copient
SmoothingNaturalSettings dans le convertisseur commun, puis l'inspection les
recopie ; aucune seconde résolution ni algorithme Java. Les signatures Java
historiques gardent un constructeur qui laisse le nouveau réglage absent.
Une nouvelle surcharge reshape contrainte délègue au même emprunt/buffer,
avec la même durée de vie et les mêmes quotas, sans moteur de preuve distinct.

Limites : reconstruire et redéployer bibliothèque, JAR, clients C/C++ et
consommateurs locaux ensemble ; le numéro d'ABI n'est pas le numéro SemVer du
produit. Pas de promesse de migration binaire 3→4 ni d'extension indéfinie du DTO.
Un protocole structSize/version serait à définir pour une future ABI stable.

Sources indépendantes revérifiées :
- [WG14 N1570, §6.2.7](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) :
  correspondance/ordre des membres et types compatibles entre unités C ;
  ne fournit pas de mécanisme de version de bibliothèque.
- [Oracle Java 25, Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  layouts et descripteurs doivent décrire l'ABI réellement appelée ; FFM ne
  transforme pas un ancien record en un nouveau.
- [SemVer 2.0.0](https://semver.org/) : rupture publique à communiquer et API de
  développement non stable ; ne dicte pas le choix de notre compteur d'ABI.

Qualification transport prévue dans les arbres existants : mathématiques
observables depuis Java, options invalides/refus physique, profils/permissions/
inspection possédée, limites/versions et composition/emprunt. Régénérer FFM
Windows/Linux avec jextract 25 épinglé, puis vérifier les mêmes scénarios en
direct et depuis les paquets installés isolés. Exercer le refus de version
avec une petite bibliothèque de test portant seulement rgnAbiVersion ; jamais
installer ce témoin comme produit. Ne pas relancer Studio/Paper globalement.

### Critères vérifiés à la clôture

Les cinq catégories natives, les 22 CTests de smoothing par OS, les huit CTests
du transport par OS, le contrat Java naturel (dont profil fluide réellement
consommé après fermeture des parents) en direct/paquet sur les deux OS, les
régressions sections/Volume et le rejet d'ABI sont validés. Format/noms, absence
de distribution jextract temporaire et préservation de steering.txt contrôlés.
Résultats et décisions archivés dans [docs/build.md](docs/build.md#natural-cubic-binding)
et [docs/kernel.md](docs/kernel.md#natural-cubic-smoothing). Commiter/pousser cette
unité, puis remplacer intégralement la tâche par le prochain chantier du DSL.
Le backlog global reste ouvert.
