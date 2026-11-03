# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats approuvés](docs/navigation.md),
avec un petit noyau unifié, des sous-projets Gradle et une première tranche
verticale qualifiée. [Backlog global](remaining.md).

## Tâche courante — T08 : premier consommateur Ground du kernel partagé

### Contexte et périmètre

[Géométrie, A* et ressources](docs/kernel.md) sont réalisés dans leurs périmètres
de valeurs/graphes. Aucun builder Ground/Volume ni mouvement physique n'est encore
livré. Le premier consommateur concret doit construire une topologie au sol
depuis des triangles et exercer A* dessus. Les plateformes, sauts/dash et le vol
restent les deux parcours finaux demandés ; ne pas les remplacer par les graphes
de test T07 ou qualifier une exécution physique à partir de seule connectivité.

### Décisions de réalisation

- **D01 — Recast local, sélectionné et traçable.** Examiner la version amont
  correspondant au corpus Recast retenu, puis sélectionner le code de génération
  utile après revue des licences, symboles et allocateurs. Intégration locale
  épinglée, sans téléchargement au build/runtime, sans second solveur Detour
  concurrençant A*. Les sources reprises restent identifiables par leur provenance.
  Réutiliser les matériaux existants quand pertinents, pas l'ancien moteur.
  Sources : S21/S03/S18 ; provenance/licence : S26/S27/S28.
- **D02 — Géométrie partagée et précision explicite.** Entrées en triangles
  doubles empruntés pendant le build, repère/origine/bornes déclarés. Toute
  conversion vers les calculs locaux du builder doit respecter son contrat de
  précision ; ne pas caster des coordonnées absolues éloignées en float.
  Pas de convention verticale Studio imposée implicitement à l'hôte.
  Sources : S41/S42/S43 ; représentation Ground : S21.
- **D03 — Paramètres et ressources publics.** Exposer les réglages réellement
  consommés : discrétisation, corps/dégagement, pente/hauteur de marche et limites
  de construction. Aucun défaut copié de l'ancien Engine ou d'une scène.
  La construction produit un candidat possédé ou un refus typé, sans modifier
  le monde publié. Examiner les allocations et le travail internes avant de
  promettre un plafond ; pas de hooks globaux cachant l'autorité d'un build.
  Réutiliser les mécanismes T07 et extraire seulement ce qui devient partagé.
  Sources : S18/S07/S03 ; mécanisme standard S45.
- **D04 — Un adaptateur de topologie vers A*.** Le mesh Ground porte supports,
  connexions et révision ; son adaptateur fournit le contrat SearchSpace et garde
  ses identités valides. Réutiliser SearchRegistry/WorkBudget/résultats ; aucun
  algorithme de recherche dans Studio, le builder ou les bindings.
  La qualité reste relative à la topologie et aux mouvements modélisés.
  Sources : S21/S02/S03, recherche S07/S36/S40.
- **D05 — Tranche de build réellement utile.** Qualifier génération, inspection
  de la topologie et recherche sur des surfaces connectées ; les plateformes
  séparées resteront déconnectées tant qu'aucun modèle de saut n'est intégré.
  Conserver ce refus, sans liens de réussite écrits pour une scène. Livrer un
  propriétaire de tuile composable, sans annoncer déjà le streaming global ou
  une navigation multi-tuile complète. Ces capacités restent au backlog.
  Sources : S12/S03/S18 ; génération/mouvements S02.

Les sources sont dans [le catalogue](docs/research/refoundation_sources.md).
Ces décisions appliquent l'accord T05 ; aucune nouvelle approbation du même
socle n'est nécessaire. Le projet final garde les deux domaines et le multi-agent.

### Adaptation du backend après lecture des sources

La révision Recast v1.6.0 est `6dc1667f580357e8a2154c28b7867bea7e8ad3a7`.
Ses allocations n'ont pas de userdata et son contexte ne porte que log/timers.
Retenir les sept sources nécessaires à la génération poly ; exclure Detour,
layers, detail mesh et les implémentations de hooks globaux d'allocation/assertion.
Namespaces et sorties restent privés au kernel, avec notice d'altération et
empreintes amont/adaptées. La vérification des blobs précède la reprise.

Un scope de thread privé lie l'appel natif au budget/ressource reçus explicitement
par le propriétaire du build ; il ne sélectionne ni comportement ni état publié.
Pas de `rcAllocSetCustom`, de fallback malloc ou d'allocator partagé entre builds.
Les blocs gardent leur propriétaire pour libérer correctement après le scope.
Les appels imbriqués sont refusés ; deux threads gardent des contextes distincts.
Alternative : propager un nouveau paramètre dans toutes les API et conteneurs
Recast, un fork plus invasif. Ce pont est limité au backend privé, pas un service
global de navigation. Fondements : S21/S18/S03 ; contrat mémoire S45, durée de
stockage de thread S46 ; API amont relue S47.

Les conditions de boucle des `.cpp` adaptées consomment des crédits ; destruction
et libération restent inconditionnelles, hors crédit de calcul. Les allocations
facturent aussi leurs octets demandés. Un propriétaire de blocs récupère les
allocations brutes laissées par un abort ; ne pas lancer d'exception depuis les
destructeurs upstream. Les helpers inline et coûts de bibliothèque ne sont pas
des cycles CPU comptés. Qualifier épuisement au milieu du build et cleanup avant
de prétendre disposer d'une construction Ground bornée. S18/S07/S03/S45.

L'injection d'échec à chaque allocation a révélé un contour compté avant que
ses pointeurs de nettoyage soient initialisés. La reprise initialise l'entrée
avant d'incrémenter son compteur publié, sans changer la géométrie. Conserver le
premier crash et sa trace UBSan ; valider la correction avec la même injection,
puis ASan/UBSan. Aucun quota ni test n'est affaibli pour admettre ce cas.

### Prochaine action

La sélection privée et son propriétaire mémoire sont validés et poussés dans
leur périmètre (onze tests ciblés sur deux OS, cinq catégories ASan/UBSan).
Le déplacement sous les sources Ground est validé, commité et poussé.
La façade triangle → topologie Ground → A* est réalisée, avec repère/précision,
configuration et révision explicites, cinq catégories sur trois corpus et leurs
éditions. Les [preuves courantes](docs/evidence/ground-topology.zip) comprennent
sept tests Ground, cinq régressions A* et package sur les deux OS, les cas
instrumentés et une flamme réelle. Cette unité est documentée dans `docs/kernel.md`.
Les deux plafonds de contour sont corrigés et les constantes restantes classées.
Les [preuves](docs/evidence/ground-contours.zip) couvrent treize tests ciblés par
OS, douze cas ASan/UBSan et les captures inchangées. T08 est terminé dans son
périmètre documenté. Commiter/pousser cette correction, puis remplacer ce contexte
par la tranche native des mouvements hôtes marche/saut/dash ; l'objectif global
reste actif et conserve les deux parcours Studio, Volume et le multi-agent.
Ne pas commencer un framework ou copier l'ensemble du dépôt amont par commodité.

### Correction des parcours de contour

Les deux fonctions de parcours ont un contrat privé partagé et sont testées
directement, sans copie d'algorithme. La fermeture reste l'état orienté initial
(span, direction). Pour S spans et quatre directions, une boucle valide comporte
au plus 4S états orientés ; dépasser cette borne structurelle signale une topologie
incohérente. Garder O(1) de mémoire de garde et les crédits publics déjà présents
dans chaque condition de boucle. Alternative : une table d'états visités O(S),
inutile pour ce contrat déterministe. Refuser aussi les retours précoces sur arête
manquante ; le candidat et les sorties de travail restent non publiés après refus.
Fondements : Recast S21, parcours finis/cycles S48/S49 et preuve locale du modèle ;
ownership/refus S18/S07/S03. La borne 4S n'est pas une nouvelle capacité utilisateur.

Le rouge conservé montre 20 001 sommets pour 24 006 attendus, et 40 000 crédits
sur le parcours de régions. Qualifier rectangle long, axes échangés, cycle ne
revenant pas au départ, arête incohérente et épuisement après l'ancien plafond.
La croissance réussie d'un tableau de contours est une information de progression,
pas une géométrie incomplète. Garder les autres warnings/errors refusants, sans
allowlist de texte dans le consommateur ; injecter chaque échec d'allocation sur
ce chemin de croissance. Les réserves initiales sont des capacités de conteneur
sous quota ; les passes intermédiaires watershed définissent la stratégie retenue,
et la phase finale converge sous crédits sans plafond d'itérations caché.

### Façade Ground à réaliser dans cette tâche

Le builder reçoit triangles doubles empruntés, origine et axe vertical déclarés,
bounds locaux, réglages complets et quotas temporaires/retenus distincts. Le
premier repère accepte les six axes cardinaux, par permutation et signes sans
normalisation implicite ; les repères arbitraires resteront non exposés jusqu'à
qualification. Refuser la conversion float si son erreur dépasse la limite
publique ; distinguer cette erreur de la discrétisation voxel/contour.
Le candidat est immuable et possède sommets, coins/voisins, centres et provenance,
sans garder les entrées ou les temporaires Recast. Un contrat GroundBuilder
substituable possède la construction ; le backend Recast est son implémentation.
La ressource amont survit au candidat, le budget seulement à l'appel de build.
Les octets dynamiques retenus sont plafonnés séparément du contrôle fixe, mesuré.
Ground est le second propriétaire consommant une identité/révision de source.
Extraire cette simple valeur sous `support/source_revision.h` (SourceRevision),
sans faire dépendre `world` de `planning`. Aucun nouvel allocateur, bus ou version
globale ; les propriétaires conservent leur portée sémantique. L'API de recherche
réutilise cette valeur et ses cinq régressions directes sont rejouées. S18/S21/S03.
Les sommets/centres restent en double dans le repère local du mesh ; ajouter
l'origine aux valeurs retenues pourrait écraser des petits décalages au loin.
Le passage vers le monde/rendu est explicite ; aucune information perdue dans
les coordonnées doubles d'entrée n'est recréée (S41/S42/S43).

La revue et les régressions ont montré des erreurs Recast loguées sans retour
false (connexions de couches perdues), ainsi que des carrés entiers débordables.
Le contexte propriétaire refuse les diagnostics d'erreur/avertissement ; contrôler
les plages numériques et les normales float avant l'algorithme. Ce sont des
limites de représentation documentées, pas des réglages de scène ou de nouveaux
budgets. Conserver le rouge puis le vert ; inspecter aussi la portée ASan/UBSan.

L'adaptateur SearchSpace emprunte ce candidat et un but polygonal, sans recherche
ou géométrie copiée. Coût métrique entre centres, borne heuristique nulle
explicite, connexions uniquement issues du mesh : ceci teste la connectivité,
pas une marche physique. La révision composite du problème reste fournie par
son propriétaire (mesh/but/modèles/coûts) selon le contrat commun. Une nouvelle
géométrie produit un nouveau candidat ; aucune mutation du mesh emprunté.
Alternatives écartées : garder les temporaires/budget dans chaque résultat,
exposer les pointeurs Recast, cacher des coordonnées absolues float ou ajouter
Detour. Application D02–D05 ; fondements S21/S18/S03, précision S41/S42/S43,
recherche S07/S36/S40. Aucun nouveau contrat de mouvement physique n'est déduit.

L'utilisateur demande l'intégration du code repris dans les sources, sans dossier
vendor kernel. `src/world/ground/recast` appartient au propriétaire Ground ; le
manifeste/licence et les avis d'altération restent conservés. L'outil suit ce
propriétaire sous `tools/ground`. Le déplacement ne change pas les octets des
algorithmes : vérifier les empreintes et requalifier le graphe de build.

### Cinq catégories ciblées

1. Génération : sol connecté, obstacle, plateformes disjointes, géométrie vide ou
   invalide ; topologie issue des entrées et refus explicites.
2. Paramètres : corps/dégagement/pente/marche/discrétisation, valeurs refusées,
   variations pertinentes des mêmes géométries, sans exceptions de fixtures.
3. Précision/révisions : transformations, grandes translations via repère local,
   entrée modifiée, propriété du mesh après libération des données de build.
4. Consommation : A* commun sur la topologie, directions aller/retour et cas
   Recast externe pertinent ; aucun saut inventé pour relier des supports séparés.
5. Ressources/intégration : refus mémoire/travail, durée de vie, absence d'IO,
   package et régressions directes affectées, profilage opté sur cas significatif.

La fin de T08 n'est pas la fin des parcours Studio : modèles marche/saut/dash,
Volume/SVO, suivi/smoothing, édition/rendu et observation hôte restent nécessaires.
Les seuils mesurables de livraison et les bindings restent à qualifier.
