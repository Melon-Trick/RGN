# Repère de route visible avant ajustement — 31 octobre 2026

ARCH-001/KIN-001, parent `106d2779`, mêmes builds/outils configurés Windows/Linux.
Le diagnostic distingue deux refus d’intention sans aucun appel au fitter des
25 autres refus natifs d’actionnement. Le waypoint suivant est visible depuis
l’observation réelle, alors que sa projection et les échantillons dyadiques sont
masqués. Les traiter tous comme des échecs du solveur était incorrect.

## Correctif et contrats

Le propriétaire discret fournit un waypoint exact non consommé depuis le même
espace que son raccord existant. L’arc reste strictement dans la fenêtre initiale,
et la distance3D est bornée par le look-ahead utilisateur. Le noyau partagé
`visibleSteeringTarget` propose ce repère seulement dans l’avant-dernière requête.
Les bissections précédentes restent prioritaires ; la dernière requête est toujours
réservée à l’origine exacte. Un paramètre d’arc déjà échantillonné ne supprime pas
cette dernière requête. Un rejet ponctuel ne prouve pas que tout l’intervalle
jusqu’au preview est invisible : un sommet non échantillonné peut rester valide.

Avec R raffinements, le plafond reste R+1 requêtes de corde entière ; R=0/1 garde
l’ordre original. Le point conserve rayon, oracle et source d’origine. Aucun
budget, défaut, poids, seuil métier, mode public ou fichier de production ajouté.
Le booléen privé devenu redondant de `pathRejoin` est retiré ; les chemins encore
utilisés de bissections, courbe et coin retenu restent partagés.
Préparation/sélection additionnelles O(1) en temps et pile, sans allocation propre
ou état retenu ; coûts de l’oracle, callbacks, backend et réclamation exclus.
L’ensemble reste O(R) requêtes, pas d’amélioration asymptotique ou CPU annoncée.

Revue SOLID : le follower possède observation/curseur et propositions ; le contrat
statique de sampler et `TrajectoryConstraint` gardent l’échangeabilité. La valeur
`SteeringRefinement` ne porte ni monde ni autorité. Intent/Candidate restent dans
leurs propriétaires existants ; le certificat de corde vérifie seulement cette
corde sous ses hypothèses. Admission et publication restent transactionnelles
chez contrôleur/plan ; l’hôte conserve ExecutionAuthority et son acquittement
physique. Une proposition n’avance aucun corps ni waypoint ; seule une nouvelle
observation consomme le préfixe. Exceptions et crédits gardent leurs contrats.
Aucun port Java/C ou comportement de transport n’est ajouté.

Référence primaire consultée : [Detour v1.6.0, coins et visibilité du corridor](https://github.com/recastnavigation/recastnavigation/blob/v1.6.0/DetourCrowd/Source/DetourPathCorridor.cpp).
Ses opérations de coins et de visibilité sont distinctes ; cette comparaison ne
certifie pas notre corde3D, dynamique ou source. Aucun code ou réglage copié.

## Régressions indépendantes et revue

Le contre-exemple analytique utilise le complément de sphères : la distance au
point le plus proche certifie toute la corde, sans oracle à identité de fixture.
Les deux jambes originales restent libres. Le connecteur projeté et les points
intermédiaires sont bloqués, mais la corde vers le waypoint exact est libre.
Rotations sur trois axes, signe, trois échelles, translations et doublons varient.

| Catégorie finale par OS | Variantes |
| --- | ---: |
| Visibilité et préfixe, succès intermédiaire prioritaire | 216 |
| Budget insuffisant et origine à arc coïncident | 216 |
| Waypoint réellement bloqué | 144 |
| Waypoint hors fenêtre utilisateur | 144 |
| Exception originale de l’oracle | 144 |

Les864 variantes passent, ainsi que les anciens contrats. Contre-exemple rouge
sur les deux OS avant production ; régressions d’ordre et d’arc aussi reproduites
avant leur correction. Les paramètres exacts des six premières bissections R=8
et leur ordre sont contrôlés ; un succès plus tôt ne peut être préempté.

Sept seuls CTests directs par OS via `development.py` : visibilité, contrôleur,
Volume, trajectoire Ground, mouvement piloté, API pilotée et branche Lab. Les six
stdout historiques sont exacts ; la visibilité ne change que la nouvelle ligne
résumant ces variantes. Quatre unités finales passent strict et cognitif, huit
revues au seuil inchangé ; source595 lignes, helpers235 et fixture227.
Aucune campagne Java, Studio ou Native complète déduite de ces passages ciblés.

La première proposition trop prioritaire passe les unités mais perd trois
anciens allers-retours : rejetée, sources/CSV/erreurs conservés. La régression
ajoutée protège maintenant l’ordre antérieur. Les campagnes externes des variantes
incomplètes ont été explicitement interrompues après identification des enfants
possédés ; leurs résultats restent annulés/inconclusifs, jamais des passes.
Seules les phases `qualified` et `external-qualified` qualifient le code final.

## Observations physiques

Même matrice48 situations par OS et2048 updates maximum par jambe :

| Mesure par OS | Parent | Final |
| --- | ---: | ---: |
| Allers observés | 19/48 | 20/48 |
| Allers-retours observés | 14/48 | 16/48 |
| Anciennes réussites perdues | — | 0 |
| Plafonds de pas | 0 | 0 |
| CSV exacts face au parent du même OS | — | 46/48 |

Seuls `barrier-linear-7/10` changent :1873 updates pour le premier,3644 Windows/
3641 Linux pour le second, deux arrivées observées au repos et jambes sous2048.
Les14 anciens allers-retours gardent leur CSV exact. Aucun repère géométrique,
contrôle témoin ou état prédit n’est appliqué à la place d’un update réel.

![Parcours observés et mêmes 48 situations](journeys.png)

Figure inspectée depuis les CSV natifs et les acquittements terminaux : couleurs
par échelle, axes communs en frames réelles ; avance/vitesse normalisées par
l’échelle. Barres : aller-retour, aller seul, aucun aller. Les16 parcours complets
sont joints sans trou temporel ; vitesse finale réelle nulle vérifiée pour chacun.

Restent32 parcours incomplets :25 refus d’actionnement, six de support et un
certificat terminal refusé. Les25 ont tous appelé le fitter, aucun de leurs
échantillons natifs n’étant admissible. La grille finie trouve cependant12 témoins
soutenus sur Windows/11 sur Linux. Les13/14 autres n’en ont pas dans la grille,
ce qui ne prouve aucune impossibilité. Tous les témoins restent diagnostiques.

## Recast, coût et stockage

Deux seuls contrats Recast Windows et trois Linux passent : mêmes mondes épinglés,
snapshots édités et deux sens ; arrivées ancrées/refus bruts historiques conservés.
Comparaison historique à `corner-aperture-20261031`, avec vérification non vide
des2/3 sorties : Walk et Links Linux exacts. Deux lignes de coût Dungeon évoluent
sur chaque OS :127,125→127,469 (+0,27 %, +11 pas) et128,344→127,719 (−0,49 %,
−20 pas). Tous les autres champs sont exacts ; les gardes d’admission, limites
et arrivée restent actifs. L’ancien timeout Links Windows600 s reste REG-002,
sans nouveau rejeu ni qualification globale. Les hashes des six fixtures sont
conservés ; aucune relaxation des seuils ou suppression d’ancien test.

Callgrind des seuls anciens contrats de visibilité :8 094 622→8 236 099 Ir
(+1,75 %), stdout identique. Aucun gain CPU annoncé ; les temps concurrents ne
constituent pas une comparaison CPU contrôlée. Travail total de campagne, avec
diagnostics opt-in et nouvelles portions réelles :8 405 250→8 978 828 Windows,
8 414 406→8 986 943 Linux. Ces totaux n’isolent pas le coût de recherche SDK.

Scratch limité32 Mio, arbres/cache/outils réutilisés après chaque échec, sans
copie SDK/worktree. Le premier nouveau header de test déclenche une régénération
CMake Linux ; son build583 s reste une observation de campagne, pas un gate CPU.
Toutes les phases terminées sont recopiées avant sortie. Au dernier contrôle,
le scratch Linux était déjà absent : zéro fichier vérifié alors ; aucune rétention
historique de `/tmp` n’en est déduite. Seules les preuves terminées présentes dans
l’archive qualifient ce lot. Chaque fichier et alias sont vérifiés avant retrait
du seul scratch Windows. Aucun writer, profil ou cache persistant ajouté au SDK.

Suite : reproduire dans le noyau d’ajustement les refus natifs avec témoin soutenu,
puis distinguer ceux sans témoin fini et traiter support/certificat terminal.
Les deux refus d’intention sont résolus dans ce consommateur privé ; aucune
progression universelle, autre corps, contact public, mutation ou dense qualifié.
ARCH-001/KIN-001/PLAN-001 restent ouverts ; compteur128/222 inchangé.
