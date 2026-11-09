# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T170 — Sections typées complètes des requêtes

### Contexte et exigences

U04/U07/U25 exigent les mêmes choix et limites en C++, C et Java, composables
dans les profils/demandes communs. Le [raccord T169](docs/build.md#java-movement-request)
est archivé et commité ; il couvre sélection, objectifs et génération des
mouvements après T168 recherche/chemin. L'[audit de couverture](docs/build.md#binding-contract-coverage)
laisse explicitement ouverts les autres blocs de NavigationOverrides. Cette
tâche les raccorde au résolveur natif existant, sans moteur ni autorité parallèle.
Le DSL général, les registres utilisateurs et la spline naturelle ne sont pas
prouvés par ce raccord et restent des écarts distincts.

### Périmètre exact et constat du code

NavigationOverrides, dans navigation/configuration.h, possède onze sections :
stratégie, recherche, checks, séquence, exécution, chemin, ressources
incrémentales, steering, smoothing, following et steeringAvoidance.
Recherche/chemin sont déjà transportés ; les neuf autres doivent être
exposées avec permissions et provenance, pas seulement disponibles lors
de la création du profil. Le contrat natif remplace une section entière ;
absence hérite, zéro explicite garde son sens, absence n'efface pas une section.
Toute couche fournie est validée, y compris une valeur remplacée ensuite.

Le protocole unique est navigation_request.cpp. Les deux snapshots d'un profil
réparable dérivent de la racine statique originale ; ils utilisent un budget
cumulé et deux révisions fraîches. Le snapshot incrémental adopte aujourd'hui
sa stratégie et ses ressources depuis parent->repair. Ne pas remplacer cette
sélection par une stratégie statique, ni écraser silencieusement une surcharge
incrémentale demandée. Une base déjà requête demeure interdite.

navigation_profile.cpp accorde actuellement stratégie/incremental en interne
pour construire le snapshot de réparation. Ces autorisations ne signifient
pas que le propriétaire a accordé une surcharge externe à l'utilisateur.
Conserver cette distinction dans le contrat C et ses tests. Aucune requête
ne peut accorder sa propre permission, même si la valeur égale celle du profil.

configureProfileOptions, dans following.cpp, convertit ensemble following et
steering, ainsi que des axes orientés et un évitement du suivi. Le contrat
natif possède des sections distinctes : ne pas transformer une surcharge
following en modification implicite de steering, ni confondre l'évitement
des phases de steering avec celui de la sélection de suivi. Réutiliser les
conversions utiles et découper leur couplage seulement là où nécessaire.

Les inputs historiques Ground/Volume utilisent positionError/velocityError
pour plusieurs usages. applyProfilePhysics puis les constructeurs RgnPlan
alimentent aussi des contrôles locaux ; openResolvedPlan conserve néanmoins
la configuration native. Auditer la préparation, l'admission, le sampling,
le suivi et les sessions avant d'exposer checks/execution séparément.
Vérifier leurs effets avec des valeurs volontairement différentes : un
rapport correct ne prouve pas que le consommateur utilise le bon réglage.
Aucun défaut actuel n'est déclaré corrigé sur ce seul constat.

### Décisions et alternatives

Conserver NavigationConfigurationBuilder comme seul résolveur de permissions,
validation et publication immuable. Ajouter un contrat de sections typées
au transport commun, avec DTO/fonctions additifs lorsque les dispositions
existantes ne suffisent pas ; les anciennes fonctions délèguent au même
protocole. Ne pas allonger les DTO existants sans version ni multiplier les
fonctions par domaine ou par section. En Java, réutiliser les valeurs
publiques et conversions existantes lorsque leur sémantique correspond
exactement ; aucune copie de solveur ni de résolution des permissions.

Les stratégies statique et incrémentale ont des familles distinctes. Définir
explicitement dans le DTO quelles surcharges s'appliquent à chaque snapshot,
et refuser une sélection incompatible. Ne pas déduire la politique externe
de la présence d'un réparateur. Les sections physiques restent soumises
aux permissions du propriétaire et à la validation native/hôte ; elles
ne remplacent pas les définitions des mouvements ni leurs capacités.

Les poids/clés/chaînes empruntés doivent être possédés par le résultat avant
le retour ; leurs quotas de conversion et de résidence sont explicites.
Un tableau following modifié peut créer un nouveau bloc par snapshot :
borner le pic combiné comme pour les mouvements T169, en conservant les
owners de quota au-delà du builder. Les tables inchangées restent partagées.
Ne pas employer un PMR local comme upstream d'un résultat survivant.
Séparer les nouveaux payloads mouvements/following, les valeurs/clés natives,
le wire Java, les contrôles fixes et les allocations VM/hôte ; ne pas annoncer
un plafond RSS. Un refus ne publie ni handle ni configuration partielle.

Les rapports doivent exposer valeurs et provenance de chaque section fournie,
la présence optionnelle et les coûts de nouveau stockage/partage pertinents.
Ils restent lisibles après fermeture du handle. Le snapshot ne conserve
aucune chaîne de parents et ne modifie pas les plans/autorités déjà ouverts.

Alternatives rejetées : reconstruire le profil en Java perd provenance et
partage ; patcher chaque ouverture duplique le protocole ; du JSON sans
contrat typé complique unités/absence/erreurs ; changer les dispositions C
existantes casse leurs lecteurs. Ajouter un DTO n'est pas une preuve de
compatibilité : vérifier les anciens consommateurs et les fonctions déléguées.
Les signatures détaillées restent à arrêter après l'audit des conversions.

### Sources indépendantes revérifiées

- [C++ Core Guidelines I.1/I.4/I.26](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#i1-make-interfaces-explicit) :
  contrats et types explicites, frontière ABI C ; elles ne définissent pas
  nos politiques de navigation ni notre comptabilité de quotas.
- [Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  disposition/alignement et durées de vie des appels et callbacks FFM ;
  conserver les conversions générées du même en-tête, pas une disposition
  inventée côté Java.
- [Google AIP-180](https://google.aip.dev/180) : distinguer compatibilité source,
  transport et sémantique. Les règles protobuf/JSON ne rendent pas extensible
  une structure C ; les dispositions anciennes doivent rester intactes.
- [Draft C++, memory_resource](https://eel.is/c++draft/mem.res.class) :
  allocation/désallocation et équivalence des ressources. Un quota doit vivre
  autant que ses allocations ; cette référence ne prouve pas nos pics mesurés.

Ces sources motivent le raccord, pas une nouvelle famille d'algorithmes.
Chaque choix supplémentaire de contrat/conversion sera expliqué ici avec
ses alternatives et limites avant réalisation.

### Contrat C retenu après audit des conversions

Étendre le masque de permissions explicites du profil, sans changer sa
disposition C. Le handle conserve ce masque externe séparément des permissions
natives nécessaires à sa réparation interne. Les anciennes fonctions de
requête n'acceptent toujours que leurs deux sections ; une entrée additive
ResolveSections reçoit des surcharges typées optionnelles et les mouvements
optionnels T169. Toutes les entrées rejoignent resolveProfileRequest.

La stratégie statique est un choix A*/Dijkstra ; le bloc incrémental remplace
ensemble stratégie LPA*/D* Lite/D* et quotas, seulement si la racine possède
déjà un réparateur. Les autres sections sont communes aux deux snapshots.
Un bloc incrémental sur une racine statique est refusé : il ne crée pas
implicitement un nouveau mode de planification. Cette séparation explicite
évite de laisser une stratégie statique remplacer celle du réparateur.

Les DTO steering/following séparent les seuls paramètres de configuration
de l'état observé et des callbacks. Les axes du suivi ne contiennent pas
ses réglages steering. Les axes exigent le cadre orienté déjà possédé par le profil ; le changer
exige un nouveau profil et des callbacks cohérents. L'évitement déclare son
cadre explicitement et doit respecter celui du profil orienté s'il existe.
Les nouvelles tables following ont un plafond de pic combiné distinct des
mouvements. Les conversions de chaînes smoothing conservent leur plafond
existant ; les clés/valeurs de configuration natives restent des coûts séparés.

L'inspection des valeurs résolues utilise des vues C empruntées au handle
et des champs scalaires copiés, avec une lecture indexée des clés de passes.
Java devra copier clés/poids pendant la validité du handle, puis conserver
des records indépendants. Pas de callback de sérialisation, de protocole JSON
ou de seconde allocation de catalogue pour produire les diagnostics.
Les sources ci-dessus motivent frontière typée, propriété et ABI ; ce choix
de vues bornées est local et doit être qualifié par les tests de durée de vie.

### Façade Java retenue

NavigationSections porte les neuf sections optionnelles, avec records possédés
et immuables. Sa Policy est un ensemble fermé de sections autorisées ; une
surcharge requestPolicy remplace la politique complète du builder, tandis que
l'ancienne Policy conserve sa sémantique recherche/chemin. Les anciennes
surcharges forRequest rejoignent le même protocole de publication/nettoyage.
Le nouvel appel compose sections et mouvements T169 dans une seule résolution.

Réutiliser Steering.Settings/CompositionSettings/SpringSettings, les choix de
recherche, PlanSmoothing.Settings et les types FacingTarget/Avoidance existants.
Following/axes doivent décrire seulement leur propre section : réutiliser le
PathFollowing.Settings historique entier réintroduirait ses réglages steering.
Le diagnostic smoothing ne doit pas inventer maximumConfigurationBytes :
c'est une borne de conversion d'entrée, absente de la configuration native.

Les Limits séparent wire d'entrée, conversion native, nouveaux payloads
mouvements/following, nombre de passes copiées et payload logique du rapport
(clés UTF-8 et doubles). Contrôles fixes, objets Java/VM et données appelantes
restent hors de ces compteurs ; aucune limite RSS n'en découle.
Copier les vues d'inspection pendant la validité du handle, sous une borne
cumulée pour les deux snapshots. Deux writers partagent les octets d'entrée
par B puis B-utilisés, avec les bornes de clé propres aux stratégies et aux
mouvements ; une borne de stratégie ne doit pas réduire celle d'un mouvement. Sur refus de copie après résolution, libérer
le fils et conserver le travail natif réellement dépensé dans l'erreur ;
ne pas transformer une résolution native READY en faux diagnostic natif.

Le plafond changedStates conservé par Java doit provenir du snapshot
incrémental résolu : reprendre celui du parent ignorerait la surcharge et
pourrait refuser une réparation pourtant autorisée. Les sources indépendantes
I.1/I.4, Linker et AIP-180 ci-dessus motivent type/propriété/compatibilité ;
les tests doivent prouver ce raccord effectif, pas seulement ses records.

### Qualification et critères de fin

Cinq catégories ciblées, sur Windows/Linux x64 et paquet Java installé :

- Permissions indépendantes, héritage, zéro et provenance, y compris refus
  d'une surcharge externe malgré les permissions internes de réparation.
- Invalidité et refus atomiques : sections remplacées entièrement, valeurs
  non finies, stratégies incompatibles, absence d'effet sur la racine.
- Quotas conversion/travail/nouvelles tables, partage immuable et pic combiné
  des deux snapshots ; durée de vie après fermeture, thread et réentrance.
- Effets réels dans Ground/Volume/mixte : recherche, checks et exécution
  distincts, séquences et ressources, passes/steering/suivi/évitement modifiés.
  Conserver les refus physiques et la publication contrôlée des commandes.
- Réparation et orientation : stratégies des bonnes familles, nouvelles
  révisions, planning/live distincts, absence de remplacement d'une autorité
  engagée et maintien des réglages après blocage/réouverture.

Mettre à jour la portée dans tools/test/DEVELOPMENT.md avant les nouveaux tests.
Réutiliser les helpers T168/T169 et les arbres existants. N'exécuter que les
régressions directes du résolveur/profil et des conversions modifiées, pas
les campagnes Studio/Paper ni tous les solveurs. Régénérer FFM sans retrancher
de déclarations, formatter les fichiers possédés et vérifier le nommage C++
sur les unités modifiées ; signaler les fichiers hors base. Aucun gain de
performance annoncé sans mesure comparable. Après validation, archiver dans
docs/, mettre à jour l'audit/backlog, commit/push, puis remplacer ce bloc.

### Dernier consommateur à raccorder

L'audit Java identifie un dernier écart pour le critère d'effet steeringAvoidance :
le profil transporte/inspecte cette section, mais preparePhase de steering_phase.cpp
reconstruit aujourd'hui ses NavigationSettings depuis un RgnSteeringPhaseInput
autonome et passe nullptr comme AvoidancePhaseInput. Le builder C++ possède déjà
buildSteeringExecution avec configuration et population d'évitement. Ne pas
annoncer que l'inspection Java prouve l'effet de cette section sur une phase.

Après la façade/copie Java qualifiée, raccorder le profil résolu à cette préparation
native existante, avec un modèle explicitement choisi dans sa sélection, les
observations/callbacks courants et la couverture/identité d'une population.
Conserver l'unique autorité et la distinction suivi/phase locale ; aucune copie
Java de l'ORCA, du modèle ou du résolveur. Compléter les DTO/quotas/durées de vie
avant de coder cette entrée, avec les sources de contrats ci-dessus et les sources
d'évitement natives déjà documentées. T170 ne se ferme pas sur un champ seulement
inspectable quand son critère exige un effet physique.

### Raccord des phases locales depuis un profil — décision T170

Le point d'entrée additif `rgnNavigationProfilePrepareSteeringPhase` emprunte
le profil propriétaire, une observation complète, le monde/repère/gravité,
une clé de mouvement sélectionnée, une durée et les quotas de transport/travail.
Il reçoit exactement une composition, sélection simple ou sélection à gardes,
les callbacks hôtes, une pose hôte optionnelle et une frontière optionnelle.
Les réglages physiques, steering et steeringAvoidance proviennent exclusivement
du snapshot résolu. Aucun modèle ni réglage alternatif n'est fourni par cet appel.
Les champs de réponse plane/rendezvous des intentions doivent correspondre à
ceux du profil : ils ne sont pas un contournement de ses permissions.

Réutiliser preparePhase et continuePhase, SteeringHostWorld et MovementExecution.
La sélection de clé empruntée fait O(M × K) travail maximal pour M entrées et
K octets comparés, O(1) mémoire temporaire ; débiter les comparaisons dans le
grant commun. Partager le modèle sélectionné et conserver la configuration
résolue pour une frontière retenue, sans conserver le handle du profil.
Le transport conserve séparément checks/execution, comme les plans résolus.
Les anciens DTO/fonctions gardent leur disposition et leur comportement.

La continuation additive `rgnSteeringContinueProfilePhase` réutilise ce snapshot,
la même autorité et le grant restant. Elle choisit explicitement une nouvelle
clé de la sélection conservée, et emprunte une population fraîche pour la
nouvelle phase. Les entrées historiques à modèle libre refusent les phases
issues d'un profil ; elles ne peuvent substituer un modèle hors sélection.
Un effet non réglé refuse la continuation avant conversion.

La population et son repère/monde sont vérifiés avant la garde de callback,
puis empruntés uniquement pendant la préparation. L'attestation du hull propre
et l'éventuel plan de vitesse sont explicites. L'entrée RgnAvoidanceAttempt est
réutilisée ; un permis de pairs y est refusé UNSUPPORTED explicitement dans ce
raccord local, jamais ignoré ou converti en réciprocité non prouvée. Les voisins
indépendants suivent le contrat conservateur déjà implémenté. L'évitement
projette la préférence puis le corps entier doit être validé par le même hôte ;
ce n'est pas une garantie pour des voisins dont le mouvement sort des bornes
annoncées. Ce raccord n'ajoute pas de protocole de coordination de groupe.

Resolve/validate/frontière sont empruntés par appel. Le sampler de pose est
conservé par la vue monde jusqu'à destruction du plan : Java doit allouer son
stub dans l'arène du plan, pas dans celle de la préparation. La population
n'est pas conservée après la préparation. Les quotas bornent les payloads
documentés, pas les allocations fixes C++/FFM/VM ou le RSS.

Alternatives rejetées : réencoder un profil en paramètres autonomes reproduit
le défaut ; ajouter une deuxième autorité duplique reçus/arrêt ; conserver le
snapshot de voisins pour toute la session réemploierait une observation périmée ;
présumer une responsabilité réciproque sans preuve serait incorrect.

Sources indépendantes revérifiées pour ce raccord :
- [ORCA, auteurs UNC](https://gamma-web.iacs.umd.edu/ORCA/) : responsabilité
  réciproque et hypothèses cinématiques ; motive le refus de permis non
  transportés, ne certifie ni notre corps complet ni l'hôte.
- [OMPL, validation des états et mouvements](https://ompl.kavrakilab.org/stateValidation.html) :
  distinction endpoint/mouvement, dépendance aux validateurs hôtes et limites
  d'un contrôle discret ; conserver la validation entière déjà exigée.
- [Java 25 Linker](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Linker.html) :
  ABI et durée de vie des upcalls ; le sampler doit survivre au retour.
Les Core Guidelines et AIP-180 ci-dessus motivent aussi la propriété explicite
et les fonctions/DTO additifs plutôt qu'une modification des anciens layouts.

Valider cinq catégories : sélection/permissions, effet d'évitement et validation
physique, quotas/refus avant effet, durée de vie/thread/réentrance, puis
continuation observée avec population fraîche et refus sous reçu pendant.
Qualifier C et Java Windows/Linux et les régressions directes historiques.

### État qualifié et prochaine action

Le [raccord C](docs/build.md#native-request-sections) et la [façade Java](docs/build.md#java-request-sections)
sont implémentés. Cinq catégories passent par OS dans le build et le paquet
installé, ainsi que sept régressions Java directes. Les 18 CTests par OS
qualifient l'unité native inchangée. Les dix fichiers Java sont formatés en
22.1.8 avec préservation des tokens et idempotence. La génération FFM conserve
170 fonctions, 235 structs, 18 callbacks et 200 constantes ; argfile Windows
39 242 octets sous le plafond existant. Les SDK temporaires sont retirés.

Le transport C du [raccord local](docs/build.md#profile-local-steering-native) est
implémenté et qualifié : cinq catégories et sept régressions directes passent
sur Windows/Linux. Les fonctions additives rejoignent preparePhase/continuePhase,
le profil résolu et l'autorité existante. Les modèles restent sélectionnés,
la population courante est explicite et le sampler peut survivre au profil.

La [façade Java et les paquets](docs/build.md#profile-local-steering-java)
sont également qualifiés sur Windows/Linux : cinq catégories, trois régressions
directes, pose après fermeture du profil et arrivée avec tolérance d'exécution
distincte des checks. Le dernier témoin de tolérance est passé en direct/paquet
sur chaque OS. T170 est archivée dans docs/build.md et peut être remplacée après
le commit Java par la prochaine tâche. L'objectif global et les cinq points
du backlog restent ouverts ; ne pas les déclarer achevés sur cette tranche.
