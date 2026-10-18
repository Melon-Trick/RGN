# Ground : détours sous la politique native conservée

Correction du 18 octobre 2026, après le diagnostic des
[routes fixes et alternatives refusées](../ground-reserved-flows-20261018/README.md).
Le maillage peut contenir un obstacle de politique à l'intérieur d'un seul
polygone : sa recherche de corridor n'a alors aucun sommet représentant le détour.
Le filtre refusait correctement le segment reconstruit ; CBS ne recevait que
les routes de base. Le correctif porte sur la génération spatiale avant CBS.

## Contrats et architecture

La capacité interne optionnelle `QueryWaypointProposals` fournit deux points
intermédiaires ordonnés. Elle ne modifie pas l'ABI publique des callbacks.
`ReservationSpatialExclusion` propose les huit côtés orientés de son rectangle,
dans son unité propriétaire. Les points sont placés au flottant immédiatement
extérieur à l'exclusion fermée ; aucune distance, marge ou tolérance métier
n'est ajoutée. La couverture est finie et incomplète, dans le monde fixe.

Ground conserve la recherche A*/Dijkstra choisie et réutilise ses requêtes
natives non récursives. Le service commun `planWaypointRoute` compose leurs
trois segments avec `PathComposer`, puis retient le coût natif configuré minimal
parmi les propositions réussies, avec ordre stable à égalité. Chaque segment
reste soumis à la politique d'origine, aux coûts et au contrôle d'exécution.
Les joints projetés doivent coïncider exactement ; aucun raccord artificiel.
Ce minimum fini n'est pas une preuve d'optimalité spatiale globale.

Les expansions réelles du noyau sont débitées d'un quota commun à la recherche
initiale et aux propositions. Le compteur public historique `expandedNodes`
Ground continue à décrire son corridor : sa clarification reste sous REG-002.
Les plafonds de points et cellules portent sur le chemin composé ; les cellules
capturées plusieurs fois restent comptées plusieurs fois. Les intermédiaires,
le candidat courant et le meilleur candidat retenu sont admis pendant leur
chevauchement. La construction du résultat ordinaire par le provider et les
métadonnées d'allocateur restent hors du contrat de ce scratch supplémentaire ;
aucun plafond RSS n'est annoncé.

Une publication de maillage est retenue pendant chaque requête. Un remplacement
synchrone par un callback ou une récupération mémoire donne `staleVolume`,
sans mélanger sources, settings et géométrie. Ce contrôle n'autorise pas des
reconstructions concurrentes non synchronisées. Annulation, délai, exception,
refus mémoire et épuisement de travail ne publient aucun préfixe, même si une
proposition précédente était réalisable. Une politique opaque sans cette
capacité conserve son comportement de refus existant.

Pour K propositions, P records de chemin et G records géométriques par
proposition, la composition est O(K*(P+G)) en temps, hors les trois recherches
natives par proposition et leurs callbacks/allocations ; le scratch retenu est
O(P+G), meilleur candidat inclus. La proposition rectangulaire et la rétention
d'une publication coûtent O(1) hors libération de leurs propriétaires.
Les commentaires se trouvent aux implémentations. Aucun gain CPU n'est revendiqué.
Les fonctions nouvelles de composition ont une complexité cognitive maximale
de 14 ; les fonctions Ground existantes restent visibles dans les relevés,
sans qualification globale ARCH-001.

## Régressions et consommateurs Windows/Linux

La régression originale échoue avant le correctif avec
`custom policy rejected reconstructed path`, puis passe après. La fixture
permanente couvre 48 variantes : trois échelles, deux translations, deux axes,
deux sens et A*/Dijkstra. Elle contrôle aussi le filtre retenu, une exception
pendant le raffinement, l'annulation, le délai, l'admission mémoire, les cellules
composées, le quota de recherche réellement cumulé et le remplacement de source
entre segments. Le contexte peut ensuite être réutilisé avec une politique fraîche.

Cinq contrats ciblés et cinq contrôles Studio passent, puis une union de
79 contrats passe sur Windows x64 et Linux x64 Release : recherche, réservations/CBS,
corpus Recast et mutations, suivi physique et consommateurs Studio.
Gradle FFM et publication Maven locale passent dans le même lot sur chaque plateforme.
La revue stricte Clang 22 passe sur cinq unités contrôlées.
Ces résultats ciblés ne constituent pas une campagne globale Studio ou ARCH-001.

## Flux réels sous les plafonds conservés

Les 18 scènes catalogue du diagnostic antérieur sont reprises sans modifier
leurs octets : deux placements, trois poses, populations 8/16/64. Les scènes
conservent notamment quatre routes par acteur, 65 536 points, un million de
contrôles, 4 096 nœuds et les mêmes plafonds mémoire et physiques.

| Population et placement | Trois poses par plateforme | Résultat par plateforme |
| --- | --- | --- |
| 8, grille | 32 routes préparées par scène | 24/24 arrivées |
| 8, périmètre | 32 routes préparées par scène | 24/24 arrivées |
| 16, périmètre | 64 routes préparées par scène | 48/48 arrivées |
| 16, grille | 64 routes préparées par scène | Refus à 1 000 000 de contrôles |
| 64, grille | 80 / 83 / 87 routes préparées | Refus de budget pendant la préparation |
| 64, périmètre | Placement refusé | Aucun trajet collectif admis |

Les neuf exécutions admises par plateforme terminent les 96 arrivées, dans leurs places
attribuées. Les audits indépendants des corps balayés et de la dynamique passent ;
le jeu minimal mesuré est supérieur à 0,100 m. L'auditeur natif retenu reconstruit
les réservations initiales et vérifie les 82 296 pas d'acteurs contre leurs tubes
sur chaque plateforme, soit 192 arrivées et 164 592 contrôles dans les deux campagnes.
L'horaire initial reste applicable pendant ces exécutions ; aucune reprise
dynamique ne remplace le certificat observé. Les anciens refus ne sont pas
annoncés résolus par ces résultats.

![Routes prévues et positions exécutées](certified-detours.png)

À gauche : routes prévues de la référence Linux, admission refusée. À droite :
positions réellement exécutées sous Windows. Rond : départ ; étoile et cercle :
place attribuée et sa tolérance. Même échelle métrique sur tous les axes.

Les 27 rapports par plateforme ont aussi été comparés hors familles CPU déclarées.
Seize sont exactement identiques. Les autres présentent seulement des coordonnées
près de zéro (écart absolu maximal 6,34 × 10⁻²¹ m) ou quatre octets sur trois
compteurs `search_bytes`. Les verdicts, arrivées et audits restent qualifiés
indépendamment sur chaque plateforme ; aucune identité binaire interplateforme
n'est annoncée. Les différences exactes sont conservées, sans tolérance ajoutée.

## Benchmarks et quatre profils

Les 21 benchmarks historiques sont reliés à une archive native figée, comparée
à la référence du [lot de cycle de vie](../controller-lifecycle-build-20261018/README.md).
Dix exécutables identiques conservent leurs preuves datées par SHA-256 ; onze
modifiés repassent leurs contrats absolus et comparaisons contrôlées avec le
framework `tools/test/regression`, charges, métriques et seuils inchangés.
Les 21 contrôles sont validés dans ce périmètre ; aucun gain CPU n'est revendiqué.
Les anciens refus de streaming et différences de plateformes restent dans leurs
rapports historiques, sans être effacés par cette campagne.

Quatre captures du processus complet utilisent GCC13 Release, `cpu-clock:u`
à 499 Hz, DWARF 64 Kio et le renderer FlameGraph épinglé. Chaque capture conserve
tous les faits natifs hors les familles CPU déclarées de son exécution ordinaire ;
aucune perte signalée ni symbole inconnu. Les compteurs matériels sont disponibles,
mais ces flammes sont des attributions de CPU, pas des comparaisons de vitesse.

| Capture | CPU échantillonné | Composition de propositions, part inclusive |
| --- | ---: | ---: |
| [Périmètre 16, préparation](catalog-perimeter16.svg) | 823,65 ms | 0,73 % |
| [Périmètre 16, préparation et exécution](execution-perimeter16.svg) | 1 120,24 ms | 0,54 % |
| [Grille 16, refus de recherche](catalog-grid16-refused.svg) | 791,58 ms | 1,27 % |
| [Grille 64, refus de préparation](catalog-grid64-refused.svg) | 1 006,01 ms | 1,20 % |

Les largeurs des flammes représentent le CPU échantillonné, les lignes les appels
imbriqués ; une part inclusive ne s'additionne pas à celle de ses enfants.
Les SVG permettent le zoom ; leurs PNG ont été inspectés. Ces captures incluent
le démarrage et le terrain. `buildMotionSchedule` et `MovementController` dominent
les prévisions observées ; la prochaine investigation concerne leur réutilisation,
les quotas de préparation et la recherche à seize, sans raccourcir les garanties
physiques ni tronquer silencieusement le catalogue.

## Preuves, reproduction et limites

`validation.tar.xz` contient la régression rouge sémantique, les sources actuelles
modifiées et leurs identités, les recettes de compilation/validation, les 36 scènes
et leurs rapports, les audits de tubes, la revue stricte, les benchmarks et les
quatre captures rendues. `manifest.json` vérifie taille et SHA-256 de chaque membre,
après réouverture de l'archive. `qualification.json` précise ses identités et limites.
Les binaires figés et les `perf.data` restent locaux, avec leurs SHA-256 ; ils ne
sont pas embarqués. Les recettes supposent les arbres/objets et références indiqués
dans leurs commandes, plutôt qu'un SDK autonome fourni par cette archive.

Les producteurs principaux sont `run_catalogues.py` (Windows/Linux),
`audit_tubes.py`, `profile_detours.py`, `link_waypoint_benchmarks.py`,
`waypoint_benchmark.py` et `retain_waypoints.py`. Le retour de développement passe
par `development.py` et l'union conservée `qualification-policy.json`. Les rapports
WSL sont produits sous `/tmp`, puis copiés après la fin des processus.

Trois grilles à seize et les six cas à 64 restent refusés sur chaque plateforme.
Les capsules lentes, corps mixtes/inclinés, physique hôte, autres domaines,
plateformes, sanitaires et GUI interactive ne reçoivent pas de qualification
globale par ce lot. Ground, PLAN-001 et ARCH-001 restent partiels ; `remaining`
conserve 108 cases cochées et 104 ouvertes. Les huit grands optimums CBS exacts
restent hors des critères de clôture acceptés du mode borné.
