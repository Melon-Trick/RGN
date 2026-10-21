# Certificat collectif stationnaire sans copie de trajectoires

Lot PLAN-001 / ARCH-001 du 21 octobre 2026, parent `e095ece0`.
Qualification ciblée du certificat privé. Les neuf grands
refus Ground restent ouverts. Le composant reste privé et ne publie aucun
mouvement Studio.

Le producteur conditionnel possède maintenant un certificat natif réutilisable,
`StationaryContinuousCertificate`, derrière son port existant. Il emprunte les
prévisions immuables, ajoute logiquement les attentes initiales et les occupations
finales jusqu'au même horizon, puis vérifie aussi tous les corps fixes. Le balayage
est partagé avec `NavigationReservations` ; la règle de collision n'est pas copiée.

## Contrats et architecture

`StationaryCohortReadSet` porte la vérification des générations et permissions du
propriétaire, séparément de la géométrie. Toutes les entrées empruntées restent
stables et vivantes ; les contrôles agrégés sont figés avant callbacks. Le
certificat revérifie source et interruption, n'acquiert aucun propriétaire de callback et ne
modifie ni candidats, ni observations, ni table de réservations.

Le début absolu, la marge et le plafond de contrôles sont explicites. Les prévisions
doivent partir du centre physique observé, finir exactement au repos et garder des
points finis strictement ordonnés. Aucun écrêtage d'horloge, réduction de marge ou
repli implicite. Les compteurs restent cumulatifs entre certificats et ordres,
même après refus. Une interruption du balayage ne prouve jamais la séparation.

Pour N occupations et P points logiques étendus au total, le parcours demande
O(N×P) sondes, chacune avec O(1+F) contrôle pour F signaux. La validation est
linéaire dans les entrées. Mémoire auxiliaire et retenue propre : O(1), sans copie
des points ni table/index dynamique. Les prédicats exacts gardent leur travail et
leur pile bornée propres ; propriétaires préexistants, callbacks du vérificateur
de source et réclamation restent distincts. Aucun gain CPU n'est revendiqué.
Les hypothèses et coûts sont commentés dans l'implémentation et le balayage partagé.

## Cinq catégories de validation

| Catégorie | Périmètre et état |
| --- | --- |
| Géométrie et horloges | 48 croisements et 48 occupations futures conditionnelles ; comparaison à une table témoin dont attentes/holds sont matérialisés indépendamment. Corps fixes, tangence fermée, centres décalés, début absolu positif et refus d'un début qui écrêterait une prévision |
| Ressources et contrôles | Quota exact puis refus cumulatif sans remboursement ; refus des allocations scalaires sur succès et au quota, ledger dynamique entièrement occupé ; source périmée, annulation/deadline, exceptions et entrées invalides |
| Noyau partagé | 4 096 balayages comparés à l'oracle cartésien de toutes les paires de segments 3D ; témoin minimum et interruption sans faux certificat |
| Consommateurs | 78 contrats Windows et FFM/publication, puis trois contrôles finaux après correction des durées de vie des fixtures ; 78 contrats Linux et FFM/publication passent sur la fixture finale. Recast édité aller/retour et anciens consommateurs CBS/réservations/MAPF/Studio dans la sélection |
| Architecture et SDK | Quatre unités Clang/tidy avec complexités relevées ; cas réel sur le SDK complet ci-dessous. Memcheck sans erreur/fuite sur les deux exécutables ; 21 benchmarks passent et neuf comparaisons historiques sont identiques hors CPU |

Les fixtures ne changent jamais un read-set pendant la vie de son emprunteur.
Les configurations indépendantes ont des certificats distincts ; le test de
crédits cumulatifs conserve explicitement le même propriétaire entre appels.
L'oracle historique de table est partagé entre les deux exécutables de test dans
un header de fixture ; leurs contrats existants sont conservés.

## Cas réel et limites de mémoire

Le SDK complet reprend trois membres au repos et 61 corps garés. Les prévisions
sont exactement égales à celles du lot précédent : 369/340/319 commandes,
1 028 nouveaux crédits physiques et 5 293/8 192 au total. Le certificat consomme
67 938 contrôles sous le grant diagnostique explicite de 100 000 ; cette valeur
de fixture n'est pas un nouveau défaut produit.

Le diagnostic d'hôte cinématique exact à marge zéro explicite réussit. La demande
à marge 0,05 conserve son refus initial, sans nouvelle prévision ni certificat.
Les tubes sont déjà superposés dans cet état capturé ; aucune marge n'est réduite
pour livrer une récupération. Cela ne prouve pas l'impossibilité du scénario
depuis une décision antérieure.

Le ledger observe 60 844 octets de candidats retenus puis revient à zéro. Le
certificat natif n'ajoute aucun stockage dynamique, mais cette mesure n'est pas
un pic global ni une borne RSS. Le précontrôle initial indépendant du diagnostic
utilise encore sa table hors admission des candidats ; entrées préexistantes et
callbacks du vérificateur de source restent séparés. Aucun budget transversal
ou pipeline complet de publication n'est qualifié par cette mesure.

![Prévisions natives et refus conservé](continuous-certificate.png)

Projection XY aux mêmes axes : gris, corps garés ; couleurs, membres préparés ;
cercles, occupations ; lignes, prévisions ; étoiles, fins prévues. Aucun mouvement
Studio n'est publié.

## Consommateurs, coût et preuves conservées

Les 21 clients protégés sont recompilés et reliés aux SDK complets avec les mêmes
options. Vingt binaires restent identiques ; `navigation-engine` change et passe
ses dix métriques, plafonds absolus et comparatifs d'origine. Médianes : référence
33,274 ms, candidat 33,097 ms, contrôle 33,200 ms ; contrôles stables. Ces écarts
ne constituent pas un gain CPU robuste.

Les neuf replays stricts gardent tous leurs faits hors temps CPU, sans exception
supplémentaire pour les ressources : quatre navigations réussies, deux entrées de
reprise refusées par le CLI et trois grands replays toujours en échec avec
61/23/25 états terminaux. Ces états ne sont pas tous des arrivées. Aucune nouvelle
navigation n'est déclarée réussie par cette comparaison.

Memcheck libère les 10 048 allocations de l'exécutable du certificat et les
1 364 de la publication de groupe, zéro erreur/fuite. Cela couvre les exécutables
complets, notamment leurs oracles de test, et non des allocations du seul certificat.
La revue ciblée mesure certificat 24, validation de prévision 14, vue logique 7,
balayage partagé 11 et vérification de table 16 ; fixture transformée 28→21.
Elle ne constitue pas une certification d'architecture globale.

Le profil CPU porte sur 32 campagnes natives indépendantes, incluant la préparation
physique, le certificat, la table témoin et l'oracle cartésien : 1 049 échantillons
à 499 Hz, zéro perte/pile inconnue et stdout ordinaire/profilé identiques. Parts
inclusives qui se recouvrent : préparation physique 53,48 %, certificat 6,48 %,
balayage 4,48 %. Le filtre arithmétique est la première feuille, 18,59 %, dans ce
corpus comprenant l'oracle exhaustif ; aucune extrapolation aux foules Studio.
[Flamme retenue](flamegraph.svg).

Les premières revues refusées pour conversions implicites et inclusions directes
sont conservées, ainsi que le feedback Linux volontairement arrêté avant ces
corrections. Ils ne deviennent pas des passages. La régénération Linux suivante
termine en 893 s ; les 78 contrats/FFM/publication finaux passent ensuite.

## Suite du chantier

Le propriétaire public doit ensuite posséder la capture entière et le grant
C++/C/Java/Studio, puis composer la publication atomique et l'exécution réservée.
La récupération devra intervenir assez tôt pour éviter l'état dense capturé.
PLAN-001/ARCH-001 restent partiels et aucune case supplémentaire n'est cochée.

Les sorties brutes, politiques protégées, entrées et sources figées sont dans
`evidence.zip` ; leurs empreintes figurent dans `qualification.json`. Vérification :
`python -X utf8 test/benchmarks/reports/stationary-continuous-certificate-20261021/verify.py`.
Ajouter `--current` contrôle aussi les sources et exécutables locaux du lot.
La boucle courte est `tools/test/development.py --scope stationary-cohort-preparation
--publication`, ou sa variante `-headless` ; la qualification élargie est la
sélection unifiée de ce scope et de `coordination`, conservée dans les politiques
et recettes archivées. Elle ne qualifie pas une session GUI interactive.
