# Préparer plusieurs familles avant une seule admission

1er novembre 2026, ARCH-001/KIN-001, parent `afdc4e62f`.
L'[essai précédent](../terminal-linear-trial-20261101/README.md) prouvait qu'une
rampe peut fournir une continuation complète là où la commande constante
refuse, mais son remplacement global perdait quatre anciens succès par OS.
Ce correctif compose explicitement les deux familles au stade Candidate.

|48 situations physiques | Référence constante | Préparation ordonnée | Anciens succès perdus |
| --- | ---: | ---: | ---: |
| Windows |24 allers-retours |25 |0 |
| Linux |22 allers-retours |24 |0 |

Les deux OS passent de29 à30 allers. Natural8 termine maintenant ses deux
jambes sur les deux OS, en721 updates réels et237 691 crédits cumulés.
Natural4 Linux termine en717 updates et233 490 crédits. Tous les24/22 anciens
allers-retours conservent exactement commandes, CSV et mesures, dont travail
et octets déclarés ; ancien stdout exact après retrait des nouveaux faits de
famille. Chaque préfixe jusqu'à la première capture terminale reste exact.

Les gains de la rampe seule ne s'additionnent pas à ceux de cette composition :
l'état réellement atteint sur la première jambe détermine la source du retour.
Aucune projection ou arrivée supposée n'est utilisée pour obtenir un meilleur
total. Natural9 reste refusé ; sa seconde famille produit un refus terminal,
qui ne devient ni une admission ni une preuve d'infaisabilité générale.
Les autres situations incomplètes restent conservées dans la matrice.

## Propriétaires et contrats

`AttemptJourney` reste le point de composition privé. Il fournit un tuple
ordonné **constante puis rampe**, avec les mêmes paramètres explicites aux
deux familles. Aucun identifiant de fixture, coordonnées ou ordre d'agent
n'entre dans le choix. Une autre composition fournit son propre tuple ; les
préparateurs et l'exécuteur ne connaissent pas les algorithmes des familles.

`prepareFirstCertifiedGroundTerminal` valide d'abord toutes les entrées et
leur grille commune, puis réutilise `prepareGroundTerminal` pour chaque famille
nécessaire, sur **la même capture et le même ledger**. Il s'arrête au premier
certificat complet accepté. Si toutes refusent, il conserve le premier
candidat et sa cause, avec le compte cumulé des évaluations. Les autres refus
restent accessibles par événements. Le backend, ses dérivées et son support
conservent leurs portes ; aucun noyau de recherche dupliqué.

`GroundTerminalFamilyAssessment` rapporte après chaque évaluation complète
l'index dans le tuple, les évaluations locales/cumulées et le certificat
possédé, avec son premier reçu refusé éventuel. Livraison synchrone ordonnée,
avant sélection ou passage à la famille suivante. L'observer peut copier le
fait ; il ne reçoit aucune autorité de mutation, réentrance ou application.
Une erreur backend, quota, fabrique, lecture de commande ou observer arrête
immédiatement la préparation, avec son type et son travail déjà consommé.
Aucun faux événement d'évaluation complète après une exception précoce.

`PhysicsSequenceChoice` possède la seule séquence retenue par valeur. Son
contrat est en lecture seule ; il ne fournit pas les méthodes de recherche.
La construction par **index** distingue aussi deux alternatives de même type
avec des réglages différents. La famille et les événements survivent à leur
tuple et au préparateur ; aucun World ou buffer de commandes emprunté retenu.
Les séquences constante et linéaire réutilisent coefficients, validation,
contrôle et opérations de valeur partagés.

`GroundTerminalExecution` reste inchangé : revalidation de toute la
continuation restante, permission/source contrôlées par l'application réelle,
un seul reçu physique acquitté par pas. Une exécution refusée n'est jamais
relancée par cette composition. La préparation d'un autre candidat précède
strictement sa construction/admission, sans renouvellement de droits ou crédits.
Les tests réutilisent le loop hôte commun, sans second chemin d'application.

Ce raccord est privé au Lab, sans mode SDK, Engine parallèle, transport C,
algorithme Java ou contrôle Studio nouveau. La qualification de ces ports,
des perturbations et du dense reste ouverte ; les propriétés de contact ne
sont pas supposées interchangeables avec les autres domaines.

## Bornes et ressources

Les deux horizons du CLI restent8 approches et64 repos, avec2048 ticks par
jambe et81 920 000 opérations cumulées par épisode. Aucun défaut, sweeps,
rayon, tolérance, poids ou limite vitesse/accélération/jerk n'est relevé.
Libérer une branche n'efface pas son travail. La seconde famille coûte des
évaluations supplémentaires seulement si le premier certificat refuse ; les
anciens succès ne dépensent aucun crédit backend de plus.

Pour F familles, N commandes communes et E_i évaluations : orchestration de
replay O(ΣE_i×N), plus les coûts des noyaux existants et de leurs fournisseurs.
Le tuple possède ΣV_i octets de valeurs ; le résultat possède une seule
alternative O(max V_i), avec bookkeeping de sélection et certificats fixes.
Callbacks, validation/construction des valeurs, backend, allocations,
libération et diagnostics gardent leurs propres coûts. Les implémentations
actuelles et le sélecteur n'allouent pas de buffer d'horizon ni de heap propre.
La revalidation de l'exécution conserve sa borne existante O(N²).

Sur les deux builds : séquence constante152 octets, choix160, événement440.
Ce sont des tailles de valeurs, pas une borne de pile, RSS, Jolt ou mémoire
globale. Les octets déclarés du backend restent identiques dans chaque OS.
Aucune optimisation ni amélioration CPU annoncée. Le profil Callgrind du lot
précédent reste inconclusif à cause d'une instruction Jolt non reconnue ;
aucun résultat partiel n'est recyclé comme profil de ce nouveau préparateur.

## Cinq catégories vérifiées

| Catégorie | Vérification retenue |
| --- | --- |
| Premier certificat | Même contrôle, chaque commande et coût backend que le préparateur simple ; la fabrique suivante, volontairement en erreur, n'est jamais appelée |
| Famille suivante | Deux alternatives de même type, refus puis certificat complet ; faits ordonnés et comptes exacts, même source sans application |
| Tous refusés | Première cause possédée, somme exacte des évaluations/crédits ; construction et appels répétés de l'exécuteur ne créent aucune application |
| Erreurs et quota | Grille différente/entrée invalide avant travail ; exceptions originales de fabrique, commande et observer ; ledger explicite épuisé sans second essai |
| Durée de vie/application | Six variantes sur trois échelles/deux sens ; choix exécuté après destruction du tuple/tentative,432 vrais updates acquittés au repos dans le but |

Les neuf variantes algébriques de rampe sont conservées : approches1/2/8,
trois échelles, endpoints/enveloppe, contrôle remplacé, ownership et entrées
invalides. Le certificat physique reste indispensable après ces calculs.

Validation finale : seul CTest `rgn.lab-physics-branch` sur chaque OS, rebuild
réel du TU et sources identifiées. Son ancien stdout reste exact après retrait
du nouveau bloc et des faits de familles. Quatorze revues strictes/cognitives
et format de sept headers passent, sans relaxation de seuil. Les résultats des
trois headers inchangés sont réutilisés seulement après égalité de leur hash.
Les includes directs manquants, dont `restingSource` pour le contrat autonome,
sont corrigés avant ces validations finales.

Un premier test neuf visait trop loin pour sa séquence constante de référence :
.3×échelle dépassait sa portée sous le saut initial borné par le jerk. Sa cible
est corrigée à.24×échelle, encore hors rayon. Aucun réglage physique n'est
affaibli ; la référence doit désormais fournir un vrai certificat complet.
Ce précontrôle rouge est conservé et ne sert pas de preuve du correctif produit.
La preuve rouge/verte fonctionnelle est natural8, refusé chez le parent et
réellement arrivé dans la matrice finale.

Deux seuls CTests finaux, plus trois cohortes préparatoires du même contrat
(une rouge, deux vertes). Windows :48 CLI préparatoires puis48 finaux, tous
leurs résultats/CSV/stdout identiques entre ces deux phases. Linux :48 CLI
finaux ;144 invocations CLI au total. Les premières cohortes ne sont pas des
qualifications supplémentaires de composants. Aucun rejeu Java, Studio,
Recast ou benchmark global déclenché par ce changement privé.

## Preuves et limites

[Windows](observations-windows.png) · [Linux](observations-linux.png).
Les lignes montrent les seuls allers-retours complets, depuis les CSV et
applications terminales réellement acquittées, chaque frame vérifiée.
Couleurs : échelle ; avance et vitesse divisées par cette échelle. Les barres
comparent toutes les48 issues constante/composé. Images inspectées.
Les noms de scènes appartiennent uniquement à cette preuve, pas aux choix
du préparateur.

`qualification.json` contient sources, tests, revues, comptes, événements et
identités des exécutables. `evidence.tar.xz`/`archive.json` retiennent et vérifient
commandes, sources, refus originaux, logs, CSV compactés et références.
Les sources de référence viennent des archives déjà vérifiées, sans copie de
SDK/worktree/exécutable. Scratch prévu16MiB par owner ; dérivés de rendu retirés
après vérification, puis scratch exact après archivage. Voir `storage.json` ;
l'absence finale de `/tmp` ne prouve pas sa rétention historique.

Suite : distinguer les refus restants par capture, dérivées, support et
propriétés terminales sous l'horizon fourni ; ne pas ajouter une famille par
fixture ou confondre budget disponible et continuation faisable. ARCH-001 et
KIN-001 restent ouverts, compteur128/222 et11 tickets inchangés. Ce lot ne
qualifie pas toute la physique ni toutes les situations futures.
