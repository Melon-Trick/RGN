# Contacts continus depuis les primitives — 18 octobre 2026

Les réservations, le MAPF et les feuilles de contact CBS partagent maintenant le
prédicat temporel du framework. Les tangences perdues lors du découpage sont
corrigées ; les deux rayons restent distincts jusqu'au calcul certifié. La corde
stationnaire réutilise ce calcul en conservant sa politique de toucher autorisé.
Aucune compaction de prévisions n'est encore livrée par ce lot.

## Défauts établis et contrat

Le [diagnostic initial](../forecast-storage-contact-20261018/README.md) conserve
120 000 tangences : 16 906 contacts manqués avec points bruts, 17 321 avec points
affines retirés et 12 011 désaccords entre ces découpages. Le rejeu corrigé donne
zéro contact manqué et zéro désaccord sur ces mêmes entrées.

Une seconde régression a été trouvée avant intégration des consommateurs : deux
rayons 1 et 2⁻⁶⁰, centres fixes 1 et −k×2⁻⁶⁰, k=0/1/2. Le calcul réel donne
intérieur/tangence/séparation. La référence `6e0473ff` refuse aussi la séparation ;
un essai intermédiaire avec rayon déjà additionné perd la tangence. Le calcul
final conserve les trois résultats corrects. Les sorties des trois versions et
le rouge/vert de l'ABI C sont archivés. Le MAPF public C++ lié aux deux archives
natives figées reproduit séparément le refus erroné de la référence puis le
succès à k=2 ; un contrat permanent de l'ABI C retient ces trois états.

`LinearRadiusSum` est un contrat de valeur mathématique privé : deux primitives
finies non négatives. Le prédicat calcule le signe du minimum continu depuis les
positions, temps et deux rayons primitifs, sans interpolation arrondie prise pour
une construction exacte. Le filtre d'intervalles ne décide que des signes
certifiés ; l'évaluation dyadique complète traite les ambiguïtés. Avec les deux
termes, la borne du graphe devient 983 040 < 2²⁰ monômes, degré maximal 12 ;
les capacités prouvées de 22/789 mots restent suffisantes. Filtre O(1), exact
O(B²) en temps et O(B) en pile, aucune allocation de requête ni état retenu.
Les preuves du [lot scalaire isolé](../timed-separation-kernel-20261018/README.md)
restent datées de ce seul périmètre ; les nouvelles preuves sont ici.

Les adaptateurs conservent leurs unités, ownership, charges, annulation et
politiques de frontière. Les réservations fermées refusent la tangence ; la
corde stationnaire l'autorise. Le temps retourné par la quadratique historique
reste une approximation du premier contact, après certification de son
existence ; ce lot ne promet pas une racine algébrique exacte. La réserve
technique et le rayon effectif de la corde stationnaire restent ceux de son
contrat antérieur. Les marges CBS sont toujours incorporées au rayon individuel
en float avant élargissement ; aucune nouvelle sémantique de marge n'est imposée.

L'index utilise une borne extérieure de la somme uniquement pour ses rejets
larges. Les propositions de témoin utilisent une approximation sans autorité de
rejet ; certification et parcours complet conservent les deux termes.
Le cache conserve son mot de rayon de 64 bits : somme scalaire certifiée exacte,
ou deux valeurs binary32 non négatives triées avec un tag distinct. Les autres
paires binary64 passent directement par l'oracle complet. Identité O(1), aucune
croissance de capacité : layouts Clang22 avant/après de Key/Entry/conteneur
**72/96/32 octets**. Les collisions de hash ne remplacent pas l'égalité complète.

Le framework reste indépendant des mondes et algorithmes. Les ports statiques
de paires et sondes transportent le contrat de valeur ; aucun algorithme Java,
nouveau mode, changement ABI, défaut numérique ou budget n'est ajouté. La revue
transversale conserve sous ARCH-001 les consommateurs non migrés, notamment
`motion/control/formation/motion_validation.h` et leurs calculs flottants ; ce
lot ne certifie pas toute la physique du projet.

## Cinq catégories de qualification

| Catégorie | Preuves actuelles et portée |
| --- | --- |
| Oracle et géométrie | 10 787 cas comparés aux fractions rationnelles Python : exact = filtré = oracle, zéro écart ; inclut 2 000 paires de rayons, motifs binary64, minima intérieurs/extrémités, sommes dépassant le maximum fini et invalides. Rejeu des 120 000 tangences sans écart |
| Environnement et rétention | GCC13 normal/fast-math, quatre arrondis, FTZ/DAZ disponibles, zéro appel new/new[], ASan+UBSan et Memcheck passent ; les certificats flottants peuvent décliner sous environnement incompatible. Cache : layouts inchangés, 192 clés de petits rayons, permutation, absence d'alias scalaire et contournement complet pour paires non représentables |
| API et consommateurs | 105 tests ciblés Windows et 105 Linux, puis suite Gradle FFM et publication locale passent ; 18 contacts égaux + 324 variantes de rayons mixtes dans chaque fixture C11 et Java. Un test MAPF public enrichi après ces campagnes est rejoué seul sur chaque plateforme. Desktop Windows compilé, Linux headless ; aucune session GUI interactive ni suite globale de tous les CTest annoncée |
| Replays physiques | Par plateforme : 18 scènes Ground, neuf admises / 96 arrivées, audits indépendants et 82 296 contrôles natifs des tubes. Les 27 rapports hors champs CPU sont identiques à la référence `6e0473ff`. Huit catalogues CBS bornés / 192 arrivées par plateforme, configuration consommée et pic de recherche ≤64 Mio vérifiés |
| Performances et profils | 21 entrées de benchmarks : 19 exécutables identiques par SHA-256 conservent les preuves datées de la référence, deux modifiés passent les contrats absolus et comparatifs contrôlés. Quatre préparations Studio réelles passent leurs contrôles internes et de durée du processus. Quatre captures perf/FlameGraph, faits hors CPU conservés, aucun symbole inconnu ni perte signalée |

Les trois grilles Ground à seize refusent toujours au million de contrôles ;
les six cas à 64 refusent toujours à la préparation ou au placement. Le mode CBS
borné conserve ses paramètres de fixtures acceptés : facteur 1,25, recherche
1 s coopérative et 64 Mio. Aucune hausse de défaut/plafond, aucun succès ajouté
par affaiblissement des collisions. Les huit grands optimums exacts restent
hors critères de clôture selon la [décision de livraison](../../../../docs/cbs_delivery_scope.md) ;
ce lot ne les déclare pas résolus.

## Coût mesuré et suites

Mesures Linux GCC13 Release, affinité CPU unique, huit tours
référence/candidat/contrôle et warmups, mêmes scènes et plafonds. Le garde commun
est inchangé ; les contrôles symétriques de référence et la durée du processus
passent. Médianes du temps natif de préparation, en ms :

| Catalogue original | Référence | Candidat |
| --- | ---: | ---: |
| 8 grille | 368,04 | 373,34 |
| 16 périmètre | 741,99 | 771,21 |
| 16 grille refusée | 749,79 | 782,40 |
| 64 grille refusée | 943,35 | 972,27 |

Ce correctif numérique ne constitue pas une accélération : coût médian de
préparation +1,4 à +4,3 % dans ces cas, sous les gardes conservés.
Les deux benchmarks modifiés donnent navigation-engine 36,16→35,65 ms et
avoidance 65,82→66,84 ms, sans verdict de gain. Les 19 identités restantes sont
vérifiées après reliaison de leurs drivers inchangés à l'archive de référence,
puis à l'archive candidate ; les preuves antérieures ne sont pas présentées
comme 19 nouvelles exécutions.

Les quatre profils 499 Hz, DWARF64K portent sur préparation/exécution du
périmètre à seize, préparation de la grille à seize et préparation refusée à
64. Le prédicat temporel représente respectivement 1,67 %, 3,42 %, 2,26 % et
0 % des poids CPU inclusifs échantillonnés. Aucun échantillon de calcul exact
n'est observé ici ; cela ne prouve pas qu'il n'est jamais appelé. La génération
des prévisions domine les flammes. Attribution échantillonnée, pas mesure
comparative du temps d'une fonction ni qualification temps réel.

![Exécution native de seize agents](ground-execution.png)

La bande montre l'horaire attribué, la ligne le mouvement observé, le rond le
départ et l'étoile l'arrivée ; les largeurs des bandes sont illustratives.
Les 16 arrivées sont observées en 903 pas / 15,05 s simulées. « Recalage » à
t=0 désigne ici l'allocation initiale du catalogue, pas un retargeting dynamique.

Prochaine action : stockage exact des points de prévision sous contrat commun,
sans modifier les observations/annulations à chaque pas, les ancres d'arrivée,
l'API de sortie brute ni les admissions mémoire. Le potentiel privé −35 à −60 %
reste une estimation de scan, pas un gain livré. Puis préparation et refus
Ground à seize/64. PLAN-001/ARCH-001 restent partiels, 108 cases cochées et
104 ouvertes ; aucune clôture par ajout artificiel de cases.

## Preuves conservées

`qualification.json` résume les campagnes réelles. `validation.tar.xz` contient
sources, scripts, entrées, commandes, rapports, logs, matrices et flammes SVG/PNG ;
`manifest.json` en donne tailles et SHA-256, vérifiés après réouverture. Les
exécutables, archives natives et `perf.data` restent locaux avec identités
conservées. Les producteurs WSL écrivent dans `/tmp` puis copient les résultats
terminés. Les replays natifs et les frames de pile de l'oracle sont retenus.

Les essais refusés restent visibles : garde GCC double-promotion corrigée,
test fast-math trop exigeant sur un certificat optionnel corrigé, et premier
build Linux interrompu volontairement après découverte du contre-exemple de
rayons mixtes. Les anciens diagnostics `IndexedAdjacency` de l'unité
stationnaire sont reproduits avec les headers de référence et restent ouverts
sous ARCH-001/LINT-002 ; aucun verdict global de lint propre.
