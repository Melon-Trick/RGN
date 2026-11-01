# Une rampe seule ne remplace pas la famille constante

1er novembre 2026, ARCH-001/KIN-001, parent `8adc45e02`.
L'essai utilise le [contrat de séquence possédée](../terminal-sequence-contract-20261101/README.md)
pour interpoler la requête d'approche vers la requête de repos. Il conserve
les8 pas d'approche,64 pas de repos, sweeps, intervalle, limites physiques,
2048 ticks par jambe et81 920 000 crédits cumulés de l'épisode.
Aucune nouvelle valeur de défaut ni dépendance livrée.

| Matrice de48 cas | Constante restaurée | Rampe seule | Nouveaux succès | Anciens succès perdus |
| --- | ---: | ---: | ---: | ---: |
| Windows | 24 allers-retours | 24 | 4 | 4 |
| Linux | 22 allers-retours | 24 | 6 | 4 |

Les deux familles atteignent29 allers sur chaque OS. La rampe gagne
flat-linear-3, barrier-linear-5, barrier-spline-1 et barrier-natural-8 sur les
deux OS ; Linux gagne aussi barrier-natural-0 et barrier-natural-4. Elle perd
barrier-linear-10, barrier-spline-10, barrier-natural-7 et barrier-natural-11
sur **chaque** OS. Le seul total masquerait donc quatre régressions par OS.
Les noms désignent uniquement des fixtures dans ce rapport ; aucune sélection
de production par identité, échelle ou ordre n'est ajoutée.

**Décision : ne pas intégrer ce remplacement global.** Les deux sources
suivies sont restaurées octet pour octet ; les deux nouveaux headers
expérimentaux restent seulement dans l'archive. Les arbres configurés sont
recompilés avec ces sources restaurées. Les48 CSV, stdout et mesures par OS
correspondent entièrement aux références historiques vérifiées, y compris
leurs refus. Aucun chemin expérimental concurrent ne reste dans les sources.

## Ce que démontre l'essai

Pour natural8, la même capture qui refusait la famille constante à l'aller
tick299 admet une séquence complète dans cette famille : l'aller-retour
se termine en731 updates réels sur les deux OS. Natural9 reste refusé au
tick297. Natural4 Linux termine maintenant ses deux jambes en713 updates.
Ces résultats apportent des témoins d'arrivée complets pour certaines
captures, sans prouver la complétude générale de la recherche.

Chaque proposition utilise la même branche fermée, la même évaluation
native/support et les mêmes propriétés terminales. L'exécution revalide la
continuation restante avant chaque application unique, puis consomme le
reçu physique réel. Une interpolation de requêtes ne constitue pas en soi
une garantie de jerk, contact, support ou repos ; ces portes ne sont pas
affaiblies. Les préfixes jusqu'à la première capture terminale sont exacts
sur les48 situations et chaque OS.

L'approche linéaire est une valeur possédée derrière le contrat existant,
dans son propre fichier, sans recopier préparation, certification ou
exécution. Pour A commandes d'approche, la commande i utilise
i/(A−1), avec les endpoints exacts ; A=1 conserve la commande initiale.
Les commandes de repos restent distinctes. Les valeurs A, durée et repos
restent explicitement choisies par la fixture. Pour D composantes du contrôle,
mapping/copies coûtent O(D), interpolation O(1), stockage propre O(D), sans
allocation ni World emprunté. Le coût de replay physique, callbacks,
allocations du backend et libération est exclu de ces bornes de valeur.
Aucun gain CPU ou mémoire générale n'est annoncé.

Suite : composer un ordre explicite de familles au stade **Candidate**, sur
la même capture et le même ledger, en arrêtant la préparation au premier
certificat complet. Cela doit préserver tous les anciens succès et exposer
les évaluations/refus comme faits typés. Aucune seconde tentative d'une
ExecutionAuthority refusée, permission renouvelée ou remise à zéro des
crédits n'est autorisée. Cette composition n'est **pas** intégrée par ce lot.

## Validation ciblée, cinq catégories

| Catégorie | Preuve |
| --- | --- |
| Forme et endpoints | Neuf variantes, trois échelles et approches1/2/8 ; count/intervalle explicites, endpoints et enveloppe des composantes |
| Ownership et entrées invalides | Valeurs indépendantes après mutation des entrées, contrôle substitué ; zéro count, intervalle nul et débordement refusés |
| Certification et application | Seul contrat `rgn.lab-physics-branch` par OS avec l'essai ; diagnostics hors lignes Ground exacts après retrait du nouveau résumé, différences physiques conservées |
| Parcours complets |48 configurations par OS, trois échelles, quatre familles de géométrie/lissage ; gains ET pertes conservés, préfixes exacts |
| Restauration et provenance | Même seul CTest après restauration, rebuild réel de `physics_branch_tests.cpp`, puis48 CSV/stdout/mesures exacts par OS |

Quatre cohortes du même CTest au total, deux par OS ; aucun nouveau passage
Java, Studio, Recast ou benchmark global. Les neuf variantes algébriques ont
cinq catégories ; elles ne prétendent pas certifier la physique d'une rampe
arbitraire. Huit revues finales strictes/cognitives passent sur les quatre
headers expérimentaux ; l'include constant devenu inutilisé est corrigé
avant la revue finale de composition. La première revue rouge est conservée.
Le format des quatre headers est vérifié avant restauration.

Chaque matrice expérimentale réutilise les cinq premiers CLI dont l'image
exécutable est identique et exécute43 nouveaux cas. Une préparation de script
en échec avait aussi relancé ces seuls cinq cas : `matrix-trial-*` est un
précontrôle **exclu**, distinct des vraies matrices `matrix48-trial-*`.
Avec48 rejeux après restauration :101 invocations CLI ordinaires par OS,
202 au total, pour48 situations distinctes par phase et OS. Ce nombre ne
compte ni les tests internes du CTest ni le profil incomplet ci-dessous.

## Profil inconclusif

Une seule tentative Callgrind du vrai parcours flat-linear-0 Linux s'arrête
avec SIGILL dans le traitement des contacts Jolt : Valgrind3.22.0 ne reconnaît
pas l'instruction rencontrée. Les instructions collectées avant cet arrêt
ne couvrent pas le parcours et ne servent à aucune comparaison de performance.
Le diagnostic, l'image identifiée et le profil partiel compacté sont conservés.
Le binaire perf adapté au noyau WSL n'étant pas installé, aucune flamegraph
CPU valide de ce parcours n'est annoncée. Pas de reconstruction d'un SDK
sans AVX ou changement de toolchain pour contourner ce diagnostic.

## Lecture et rétention

[Windows](observations-windows.png) · [Linux](observations-linux.png).
Les deux premières vues montrent uniquement les allers-retours réellement
terminés par la rampe : observations CSV de suivi jointes aux applications
terminales acquittées, avec chaque frame vérifiée de0 au dernier update.
Les couleurs indiquent l'échelle ; avance et vitesse sont divisées par cette
échelle, axes communs au sein de chaque vue. La barre compare les48 issues
constante/rampe, pas uniquement les succès tracés. Elle ne montre pas l'identité
des quatre régressions : leur liste ci-dessus reste nécessaire.
Le renderer existant de `tools/visualization` est réutilisé ; seules ses
étiquettes sont adaptées explicitement pour cet essai. Images inspectées.

`qualification.json` retient décision, résultats et provenance ;
`archive.json` vérifie chaque entrée de `evidence.tar.xz`, dont sources/patch
temporaires, commandes, logs, CSV compactés et références vérifiées.
Scratch prévu16MiB par owner Windows/Linux, arbres CMake réutilisés, aucun
SDK/worktree/exécutable copié. Retrait exact après vérification dans
`storage.json` ; l'absence finale de `/tmp` ne prouve pas sa rétention historique.

ARCH-001/KIN-001 restent ouverts. Aucun ticket ou point composite clos,
compteur128/222 et11 tickets inchangés.
