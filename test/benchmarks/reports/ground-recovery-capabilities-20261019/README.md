# Preparation des arrivees : capacites, refus et pic admis

19 octobre 2026 — PLAN-001 / KIN-001 / ARCH-001 / PUB-001.
Reference livree `9904cedf`. Le correctif integre ne change que le pic de
preparation rapporte apres une admission partielle ; aucun algorithme, ABI,
reglage, plafond ou verdict de navigation ne change.

## Correctif et regression

`ArrivalPlacementTransaction::retainPreparedRoute` reservait successivement
route, chemin du controleur et cible, puis mettait a jour son audit seulement
apres les trois admissions. Une admission ulterieure refusee masquait donc
la charge deja retenue pour ce trajet. Le compteur est maintenant actualise
apres chaque croissance reussie, avant toute sortie possible.

La regression maintenue dans `tools/editor/tests/arrival_storage.py` echoue sur
le rapporteur Windows de reference. Au quota d'un octet sous le pic complet,
les deux chemins du dernier acteur sont admis, puis sa cible Vec3 est refusee :
le pic doit etre exactement le pic complet moins 12 octets de fixture.
Quatre variantes (8/16/32 acteurs, pose et ordre) passent par plateforme.
Ce controle concerne le payload retenu par ce ledger, pas le RSS ni toute la
memoire de requete. Trois composants fixes : temps et pile O(1), aucun nouvel
ownership, allocation ou callback ; les couts des chemins restent inchanges.

## Cinq categories de preuves

| Categorie | Resultat et limite |
| --- | --- |
| Regression et consommateurs | Rouge Windows sur reference ; cinq contrats `arrival-storage` Windows et cinq Linux, quatre variantes natives de stockage par plateforme, non-publication et quotas conserves. Un pas physique par variante, pas une qualification d'arrivee collective. |
| Compatibilite des rapports | 18 replays Linux : tous les faits natifs hors CPU identiques sauf deux pics de preparation, de 2 063 952 a 2 080 736 octets. Les refus avant mouvement et les configurations restent identiques. Archive native identique par SHA-256 a la reference. |
| Capacites et temporalite | Neuf grands flux locaux : six premieres alertes avant toute arrivee, trois apres 18–23 arrivees ; aucune exhaustion du quota local, reservations et permissions de recuperation desactivees. Les pointeurs sources aliasent les captures privees ; le port de terrain ne promet pas de recherche de route. Cela ne prouve pas une cause unique du deadlock. |
| Geometrie | Fixture GCC13/Clang22 contre la meme archive native : 162 variantes, 7 776 propositions, 203 472 paires du temoin verifiees. Groupes 32/64, trois echelles, trois orientations/translation, trois ordres, trois options. Les 324 refus individuels de la grille a 64 coexistent avec un temoin compact contenu et separe ; aucune faisabilite terrain ou progression n'en decoule. |
| Ownership et revue | Deux observateurs prives conservent tous les faits hors CPU sur trois contre-flux. Essai de retention partagee avec le framework existant, proprietaires et vecteur admis : aucune cohorte complete admise au plafond inchange. Clang22 strict et clang-tidy22 passent pour l'unite modifiee ; image inspectee. |

Les campagnes native/Java/FFM, benchmarks et flammes du
[lot precedent](../ground-rollout-input-20261019/README.md) sont des preuves
datees, non reannoncees comme de nouvelles executions. Aucun changement de
navigation ou de performance du noyau dans ce lot ; aucune nouvelle campagne
CPU, session GUI interactive ou qualification de parite C/Java n'est revendiquee.

## Ce que les essais distinguent

Les 18 activations explicites placement seul / placement avec guidance sont
refusees avant tout mouvement : douze refus geometriques (six scenes dans les
deux modes), six refus de preparation memoire (trois contre-flux dans les deux
modes). La guidance n'est jamais executee. L'auditeur physique signale des
observations manquantes : ce n'est ni une preuve de collision ni un audit sur.
Ces variantes changent des permissions : les comparer aux arrivants du mode
initial n'est pas un garde de progression a configuration egale.

Le champ natif `prepared_routes` compte les **tentatives** avant admission,
pas les records tous retenus. La trace precedente observe 62/62/61 tentatives,
dont 61/61/60 records complets. Dans ces records, au moins 21 472/21 472/21 120
octets de snapshots identiques sont comptes dans chacun des deux chemins.
L'essai exact deduplique ces snapshots via `RetainedMemoryBudget::retainShared`
et admet aussi registre et aliases. Il atteint 62/62/62 tentatives, mais reste
refuse : il n'est pas integre. Les deux grands tableaux points/corridor restent
des allocations distinctes, toutes de taille egale a leur capacite ; les ignorer
ou appeler `shrink_to_fit` ne resout pas leur cout. Sur la premiere route aller,
chaque chemin contient 122 points de 80 octets et 122 samples de 48 octets.

La **fixture minimisee** (corps de rayon 0,2 m) donne une grille 8x8 a pas 1,
qui requiert sqrt(3.5^2+3.5^2)+0.25 > 5 aux quatre coins.
Le temoin utilise un reseau entier compact a pas exact 65/64, volontairement
plus large que la somme des rayons/marges/precisions promus en double :
sqrt(20)*65/64+0.25 < 5. Aucun epsilon n'autorise un chevauchement.
Ce temoin de fixture n'est pas un nouveau mode livre ni un solveur complet.

Clarification du 19 octobre : les neuf grands flux consommes utilisent en realite
un rayon de 0,3 m, une hauteur de 0,6 m et une tolerance de waypoint de 0,25 m.
Le temoin a rayon 0,2 m prouve une limite generale de la grille, **pas la faisabilite
des six scenes a but commun de 64 acteurs**. Au pas de 1,2 m derive de leurs
parametres, le temoin ci-dessus ne certifie plus la contenance. Ni cette observation
ni les refus finis ne prouvent une impossibilite de packing ou de navigation.
L'archive d'origine et son SHA restent conserves ; cette precision corrige
l'interpretation du perimetre, sans modifier ses mesures.

![Sous-regions natives et temoin](arrival-capacity.png)

Axes identiques ; pointilles : region demandee ; disques bleus : sous-regions.
La vue native montre les 60 propositions effectivement retournees, sans dessiner
les quatre propositions refusees. Le temoin montre 64 sous-regions ; les paires
sont verifiees en 3D, independamment du rendu XY. Les disques representent la
precision d'arrivee, pas le corps physique.

## Architecture et suite

Le correctif de compteur reste dans le proprietaire Studio de la transaction ;
les regles de geometrie, de route, d'admission et de publication restent dans
leurs contrats existants. Le prototype reutilise le ledger partage, sans registre
concurrent invente ; il demeure une preuve privee, pas du code mort de production.
La restauration generale des captures, deja regressive, reste exclue.

Prochaine action : qualifier l'ownership des observations de route Studio,
en commencant par les samples de corridor dupliques et leurs consommateurs,
sans confondre route brute et plan d'execution. Verifier leur equivalence et les consommateurs avant
tout partage ; conserver plafonds, exceptions, publication atomique et donnees
de rapport. Ces admissions initiales ne remplacent pas le futur contrat de
guidance/dependances pour les membres encore mobiles.

Les neuf grands verdicts locaux `failed`, la progression universelle, les corps
mixtes/inclines, les consommateurs C/Java dedies, la physique hote et l'admission
memoire transversale restent ouverts. CBS borne conserve son perimetre accepte ;
les huit grands optimums exacts ne conditionnent pas sa cloture. Aucune case
supplementaire de `remaining.md` n'est cochee par ce diagnostic.

[Qualification](qualification.json), [manifest](manifest.json),
[rapports, observations, fixture et recettes](evidence.tar.xz).
Les recettes privees conservent leurs commandes et identites de reference ;
les chemins absolus designent l'hote de mesure. Les executables et archives
natives ne sont pas inclus. Les reconstruire sur les sources indiquees avant
un rejeu ; le garde d'identite du relink refuse toute substitution implicite.
