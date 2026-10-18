# Reprise collective : contre-exemples et frontière des réservations

Étude finie du 18 octobre 2026, sur `7bcee6ed` et le noyau livré par `7ab416df`.
Aucune relance privée n’est intégrée. Aucun défaut, budget, rayon ou contrôle
n’est assoupli. `remaining` reste à 108 cases cochées / 104 ouvertes.

Le freinage corrigé reste livré dans son [périmètre antérieur](../ground-occupation-recovery-20261018/README.md).
La nouvelle preuve distingue trois obligations : suivre un plan individuellement,
progresser collectivement et admettre un tube de réservation. Les deux premières
ne prouvent pas la troisième. Cette étude ne qualifie ni tout Ground ni un gain CPU.

## 1. Capturer les publications sans changer les faits natifs

Deux traces du prototype à occupations croissantes reproduisent exactement ses
rapports sans instrumentation, hors les six familles de durées CPU déjà exclues
par `replay_current.facts` : construction, phases, stages Ground, audit, dernier
pas et requêtes par acteur. Positions, contrôleurs rapportés, alertes et résultats
restent comparés. Le journal lit les vrais points du plan installé ; le champ
`route` du rapport conserve la requête initiale et ne décrit pas ce remplacement.

| Flux / lissage | Livré : terminaux observés | Relance privée | Réussites individuelles perdues |
| --- | ---: | ---: | --- |
| Inversé / mode 1 | 44/64 | 40/64 | 22, 23, 29, 36, 55 |
| Rotation / mode 1 | 44/64 | 42/64 | 9, 23, 44, 56 |

Observation commune : 3 600 pas, soit 60 s simulées. Aucun gain d’un autre acteur
ne compense une perte : le garde commun `compare_reports` vérifie configuration,
cohorte complète, horloge et les deux observables par participant.
Les verdicts natifs `failed` et les premières alertes restent conservés.

Le moniteur peut déclarer `stalled` alors que le corps bouge encore : au deuxième
essai, quatre acteurs se déplacent dans chacun des deux cas. L’inversé recommence
au pas 1 646, publie au pas 1 650 ; la rotation commence à 2 382 et publie à 2 385.
Le compteur d’essais appartient à chaque propriétaire : le journal commun inclut
aussi le remplacement terminal, qu’il ne faut pas confondre avec un réarmement.

## 2. Refuser les corrections locales qui perdent des réussites

Deux variantes privées sélectionnent seulement les participants naturellement au
repos lors des publications suivantes ; elles laissent les pairs mobiles suivre
leur contrôleur. Les mêmes crédits cumulatifs sont conservés.

La première réutilise à tort `restPending` à la fois pour la sélection et le cycle
de vie : le garde existant refuse la publication périmée. Ce refus est conservé,
pas supprimé pour obtenir un passage. L’inversé finit aussi par épuiser son crédit.
La seconde sépare les deux captures dans une mémoire diagnostique privée et garde
le contrôle de cycle de vie. Elle publie réellement mais reste régressive :

| Cas | Livré | Sélection au repos, cycle de vie distinct | Pertes |
| --- | ---: | ---: | --- |
| Inversé / mode 1 | 44 | 37 | 22, 23, 29, 36, 52, 53, 55 |
| Rotation / mode 1 | 44 | 50 | aucune |
| Rotation / mode 9 | 40 | 45 | aucune |
| Trois contrôles déjà à 64 | 64 chacun | 64 chacun | faits natifs identiques |

Les gains locaux ne rendent donc pas cette politique livrable. Les six cas de
chacune des deux variantes sont retenus ; les allocations de la table de crédits
et du vecteur de capture de cycle de vie ne constituent pas une admission mémoire produit.

![Comparaison individuelle des observations](reverse-losses.png)

Rouge : participants perdant une réussite ; gris : autres traces natives.
Rond : terminal observé ; croix : non terminal. Même échelle et même horizon.
La figure représente des positions, pas des rayons ni une certification de collision.

## 3. Vérifier les contrôleurs seuls avec le noyau physique existant

Après sauvegarde du rapport natif, un instantané de chaque contrôleur restant
est exécuté seul, avec son terrain et les occupations immobiles retenues, par
`update` et le même `motion_detail::applyCommand` que les prévisions natives.
Aucun plan de ce diagnostic n’est installé dans la simulation.

Les 29 contrôleurs de chaque cas arrivent au repos : **58/58**, sans commande
invalide. Maxima observés : 457 et 512 pas, sous le plafond configuré de 8 192.
Ce résultat commence après le premier pas collectif suivant la publication.
Les préfixes sauvegardés, de 1 651 et 2 386 pas, gardent exactement les positions
du prototype complet. Il ne s’agit pas d’une preuve d’exécution collective.

## 4. Composer les prévisions avec le catalogue CBS natif

Un autre instantané capture les contrôleurs juste après publication, avant le
premier pas collectif. Après sauvegarde du rapport, `buildMotionSchedule` produit
les 58 prévisions sous le plafond configuré de 16 384 pas ; elles réussissent toutes.
Le diagnostic active explicitement les départs différés, puis appelle
`previewCbsReservationCatalog`, sans bibliothèque ni solveur recopié.
La simulation originale conserve ses réservations désactivées.

Configuration mesurée : marge de suivi 0,0500000007 m par corps ; pas de départ
0,0166666675 s, 100 retards possibles ; même pas physique. La fenêtre commune
de maintien est dérivée des plafonds existants : 275,733348 s. Les corps déjà garés
sont immobiles sur cette fenêtre, et les prévisions gardent leurs extrémités jusqu’à
sa fin. Le catalogue utilise le même ledger de préparation, avec plafond CBS réduit
à ses 3 MiB, sans hausse de limite. Les copies et entrées diagnostiques empruntées
ne sont pas toutes admises : aucun résultat de mémoire produit/RSS n’en découle.

| Cas | Routes individuelles | Routes en conflit avec les tubes des corps garés | Conflit de tube au départ | Résultat catalogue |
| --- | ---: | ---: | --- | --- |
| Inversé / mode 1 | 29/29 | 12/29 | aucun | `noPath` |
| Rotation / mode 1 | 29/29 | 23/29 | acteur 59 | `noPath` |

Les vérifications natives parallèles aux seuls rayons physiques n’ont aucun conflit
pour ces 58 routes. Elles servent à classifier le refus ; elles ne remplacent pas
les marges configurées dans l’appel CBS. Celui-ci compte 11 519 / 11 873 unités
de travail dans `metrics.expansions`, pas autant de nœuds de haut niveau.
Les tables gardent leurs 70 points avant/après chaque preview. Les deux premières
exécutions et les deux répétitions avec témoins unaires sont conservées.

Dans la rotation, les positions natives au moment de la publication donnent
0,6004921 m entre l’acteur 59 et le corps garé 11. Leurs rayons physiques valent
chacun 0,300000012 m ; les tubes demandent environ 0,700000025 m au total.
Le témoin natif signale ce conflit à t=0. Attendre ne peut séparer deux positions
de départ identiques tant que le corps garé reste fixe. Les autres témoins portent
sur des portions de route traversant une marge occupée en permanence sur la fenêtre.
Le refus concerne ce catalogue fini, ces marges et ces poses ; il ne prouve pas
l’impossibilité de toute autre préparation spatiale ou coordination antérieure.

## 5. Consommateurs, architecture et prochaine action

Le feedback `tools/test/development.py --scope crowd-outcomes` passe sur Windows :
quatre CTests, compilation des deux cibles du scope. Le nouveau rendu réutilise le
garde commun, montre les deux comparaisons, et refuse une comparaison de préfixe
à horizon différent sans produire d’image. Les deux images finales sont inspectées.
Le premier lancement Windows sans matplotlib est conservé comme refus d’environnement ;
le rendu est ensuite exécuté avec Python Linux et ses dépendances existantes.
Pas de nouvelle campagne générale, Java, GUI, performance ou parité native Windows
pour ces prototypes Linux ; les qualifications livrées gardent leur date et leur portée.

La guidance stationnaire résout l’accès aux occupations fixes, pas l’ordonnancement
des pairs. Sa permission ne vaut pas permission de réservation ; son contrat livré
reste à un seul essai. La préparation, les marges, les réservations et la publication
doivent être composées par leurs propriétaires existants, avec captures de génération,
repos exact, quotas cumulatifs et ownership admis. Ne pas activer les réservations
silencieusement ni réduire la marge pour certifier les anciennes poses.

Prochaine expérience : vérifier les tubes configurés dès le placement initial,
avant les occupations serrées, puis préparer des corridors compatibles et qualifier
les départs et l’exécution collective. Un refus initial doit rester explicite ; le
réarmement local, même limité aux acteurs au repos, reste exclu par les régressions.
Cette obligation reste ouverte sous PLAN-001/ARCH-001, avec les autres limites Ground.

[RHCR, source primaire](https://ojs.aaai.org/index.php/AAAI/article/view/17344)
coordonne des fenêtres MAPF répétées ; ses simulations d’entrepôts ne constituent
pas une garantie pour nos corps continus. [PIBT, source primaire](https://www.ijcai.org/Proceedings/2019/76)
prouve sa progression sous une hypothèse de cycles du graphe, non garantie sur nos
passages. Ces travaux motivent la coordination temporelle ; aucune implémentation
n’est importée et aucune garantie de convergence n’est transposée au Ground courant.

## Preuves et rejeu

`qualification.json` donne les comptes et limites ; `validation.tar.xz` contient
20 exécutions natives diagnostiques, rapports complets, scènes, journaux, variantes
C++ privées, recettes, identités, références de cohorte, rendu et feedback.
`validation.sha256` et le manifeste interne vérifient tous les fichiers retenus.
Les binaires/archives compilés ne sont pas embarqués ; leurs hashes et recettes le sont.
L’archive précédente garde les essais privés sans instrumentation utilisés comme
références. Les sources de production du noyau précédent sont vérifiées inchangées.

Sur le checkout préparé, SDK Linux GCC13 déjà configuré au commit indiqué :
`build/ground-occupation-divergence-20261018/build_trace.py`, puis `run_trace.py` ;
les paires `build_natural[2].py` / `run_natural[2].py`, `build_isolate.py` /
`run_isolate.py`, `build_coordinated[2].py` / `run_coordinated[2].py` reproduisent
les variantes. Elles utilisent les entrées conservées sous `build/` et les objets
SDK, pas une installation autonome. Les rapports actifs sont écrits sous `/tmp`
puis copiés une fois terminés. `run_visuals.py` et `retain_report.py` conservent
les vérifications et les preuves. Ne pas fusionner les objets privés au produit.
