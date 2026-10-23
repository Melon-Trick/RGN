# Catalogue : préparer toute la cohorte avant ses alternatives

Correction PLAN-001/ARCH-001 du 23 octobre 2026, référence `8e1c01e7`.
Le préparateur membre par membre pouvait consommer le grant commun avec les
alternatives du premier membre, alors que les routes obligatoires du groupe
complet tenaient dans ce même grant. Le noyau partagé prépare maintenant toutes
les bases, puis visite les alternatives par ordinal géométrique. Aucun nom de
scène, ordre particulier, coordonnée ou nombre de membres n'entre dans la décision.

Le maximum de routes est une borne supérieure, pas une promesse d'acquérir toutes
les alternatives. Seul un épuisement **prouvé du quota logique de points**, après
les bases, termine normalement l'acquisition avec `pointLimited`. Travail,
allocation, source, annulation, échéance et refus étrangers restent terminaux.
CBS certifie la séparation et la qualité du **catalogue fini réellement fourni** ;
aucune garantie ne couvre les alternatives omises ou tous les chemins possibles.

## Propriétaires et composition

| Contrat | Propriétaire conservé |
| --- | --- |
| Intent | Requêtes/observations/configurations existantes Engine et document Studio |
| Candidate | `ReservationCatalogPreparation` existants, routes/prévisions privées ; noyau `reservation/catalog/acquisition.h` derrière `CatalogAcquisitionDriver` |
| Certificate | Prévision native, provenance, géométrie et certificat CBS existants ; cause de limite empruntée pour un appel |
| Admission | Publication CBS commune et revalidation de la table, sans publication d'un préfixe |
| ExecutionAuthority | Installation du candidat sélectionné après succès ; autorité antérieure conservée sur refus |

Le noyau n'appelle ni Engine, ni Studio, ni CBS. Les adaptateurs réels réutilisent
les mêmes transitions et indexent leurs propriétaires stables ; aucune copie
d'algorithme Java ou deuxième Engine. L'ancien `member_preparation.h` et ses
références actives sont retirés. Ses régressions utiles restent dans les tests.
Les messages de refus demeurent diagnostics ; aucune comparaison de texte ne
transforme une cause inconnue en refus optionnel. Les buffers de prévision gardent
leur taille/alignement antérieurs, contrôlés par assertions de compilation.

## Cinq catégories de qualification

| Catégorie | Contrôles retenus |
| --- | --- |
| Acquisition substituable | Deux adaptateurs ; N=1..7, R=1..5 ; mapping des propriétaires, skips/holds, routes obligatoires, quota optionnel, sorties invalides, débordement, annulation/échéance et exceptions avec reçu conservé |
| Prévision et transaction | Trois échelles ; épuisement de pas distinct des points ; faux compteurs d'un producteur étranger, stale/cancel avant/après callback, échec PMR ; six cohortes Engine et refus sans changement d'autorité |
| Ports et schémas | C++/C/Java, ABI1.139 ; préfixe C104 et tailles112/120/124/128/136, tail empoisonné, groupe de trois champs indivisible ; FFM/publication Windows/Linux ; trois clés issues du catalogue Studio commun, 514 noms/14 formats, baseline164 inchangé |
| Parcours et consommateurs | 12 scènes Ground/Volume × échelles/sens/ordre par OS : 12 refus du SDK figé deviennent 36 arrivées sous le même grant ; 24 audits indépendants par OS et neuf contrôles d'oracle ; 35 replays historiques par OS, dont les huit catalogues bornés à24/192 arrivées ; 131 rapports de formations par OS |
| Architecture, ressources et non-régression | 18 étapes Clang finales propres, cognition des trois méthodes20/23/24 ; Memcheck de trois programmes sans erreur/fuite ; corpus Recast édité/deux sens et contrats historiques ; benchmarks/profil décrits ci-dessous |

Scopes : 61 contrats Windows passent ; Linux58/60 lors de la campagne concurrente,
avec deux timeouts conservés. Le rejeu final Linux de21 contrats, en série et sous
leurs délais originaux, inclut ces deux contrôles et passe. Vingt contrats natifs
et FFM/publication passent aussi sur chaque plateforme ; Windows Gradle interrompu
initialement est repris explicitement. Une formation finale par OS puis5/4 contrôles
finaux Windows/Linux couvrent les derniers détails de revue. Desktop Windows
reconstruit et commandes GUI de cohorte testées, sans session GUI interactive.
Ces nombres désignent des scopes, pas le total global de tests du projet.

Les35 replays Windows précèdent le dernier remplacement équivalent du retour
`optional` et les commentaires de complexité ; leurs différences brutes et leur
revue restent distinctes. Les12 nouveaux replays, les5 contrôles Studio/forecast
Windows et les35 replays Linux portent sur le code final. Aucun passage global
après le dernier détail de style n'est annoncé.

## Écarts historiques effectivement observés

Les sélections, coûts CBS, mouvements et arrivées des parcours déjà admis sont
conservés. La comparaison stricte initiale est rouge : nouveaux reçus, pics de
préparation et trois refus plus tardifs. Les rapports bruts restent conservés,
avec une revue séparée de ces écarts ; aucune règle de benchmark n'est relâchée.
Trois catalogues à64 atteignent désormais CBS et refusent un conflit, au lieu
d'épuiser la préparation optionnelle. Leur groupe reste refusé : le membre portant
le diagnostic et le témoin natif changent, sans mouvement ni publication partielle.
Les neuf grands refus locaux Ground restent ouverts et distincts de ces catalogues.

L'indexation ajoute O(NR) indices et O(N) états/valeurs de requêtes. Les captures
d'occupation retenues entre tours coûtent O(N² + somme(S_i)) de payload natif,
S_i étant la capacité de stamps capturée par membre. Leurs leases restent admis ;
aucune libération ne rembourse du travail. Le kernel lui-même n'alloue pas :
O(NR) temps d'orchestration, O(1) stockage local ; requêtes, callbacks, prévisions,
allocations et destruction conservent leurs coûts. Aucun gain asymptotique annoncé.

Les deux membres historiques mesurent +944 octets : 64 d'indices,32 d'états,
640 de valeurs de requêtes et208 d'une capture conservée. Le probe du ledger
observe208→416→208→0 avec deux captures, sur les deux plateformes. Les autres
pics varient aussi avec l'ordre des allocations temporaires ; tous les écarts
et plafonds réels sont retenus, sans assimilation au RSS ou à un gain mémoire.
Le nouveau stockage peut refuser un plafond utilisateur trop serré ; aucun défaut
ou seuil n'a été relevé pour l'admettre.

## Benchmarks et profil

Les21 clients protégés sont recompilés pour les SDK complets, avec leurs
headers correspondants, sans substitution d'objets. Dix-neuf binaires sont
identiques. Les deux autres (`navigation-engine`, `avoidance`) passent les huit
triplets et contrôles du protocole existant, sans régression fonctionnelle ou de
ressources. Aucun workload, baseline ou seuil n'est changé.

Le premier passage absolu valide20/21 entrées : `ground-streaming` mesure
434,570/463,636 ms sur les deux binaires identiques et dépasse le seuil320 ms.
Le protocole isolé supplémentaire conserve huit triplets et leurs contrôles
passants, puis les gardes d'origine passent à299,134/304,924 ms. Le rapport initial
reste rouge, distinct de ce retour ciblé : aucune qualification temporelle globale
ou gain CPU à partir de cette variabilité. REG-002 conserve le constat.

Le profil natif répète les contrats Engine complets, pas une paire avant/après de
la même charge. Le SDK réparé accomplit davantage de préparation : cette campagne
ne revendique aucun gain CPU global. Les traces/perf/flamegraph, unités et limites
de résolution sont conservées. Capture finale99 Hz, pile65528 octets, tampon4 Mio compatible avec le plafond du
système :703 échantillons livrés, aucune perte, trois piles non résolues.
Les poids du flamegraph sont des nanosecondes de `cpu-clock`, pas un nombre
d'échantillons ;7 101 010 030ns pondérées au total. Le premier profil partiel
(3656 échantillons,5perdus,1202avec une pile non résolue) et le refus du tampon
32 Mio sont retenus ; aucune limite système n'a été changée. Les piles non résolues
du profil final empêchent de prétendre à une attribution intégrale.

## Preuves et limites

`qualification.json` résume les cinq catégories ; `evidence.zip` contient sources
avant/après normalisées LF, manifests, commandes, reçus CTest/Gradle, refus initiaux,
rapports natifs, audits et mesures. `verify.py` vérifie l'intégrité et les contrats
retenus sans compiler. Il ne remplace pas les campagnes natives.

L'ancien snapshot de rapports copié pendant le remplacement des sorties Windows
est explicitement exclu des comparaisons ; utiliser les runners immuables et les
formations retenues du lot précédent. Le premier oracle de sphères rejetait la
fixture capsule : ses refus sont gardés, puis un oracle conservateur par boules
englobantes, avec neuf contrôles, est utilisé sans changer scènes ou seuils.
Cet oracle certifie les enveloppes sur les pas linéaires enregistrés, pas un moteur
physique hôte externe. La figure `journey.png`, produite par le renderer existant,
montre les horaires et positions réellement exportés ; son repère « recalage »
à0 correspond à l'admission initiale comptée par le diagnostic existant.

C++ et Java sont reconstruits avec leurs nouveaux contrats ; la compatibilité
du préfixe **C** est testée. Le nouveau binding Java exige ABI1.139. Aucune garantie
de compatibilité binaire d'un ancien client C++ non recompilé n'est ajoutée.
Le borné CBS reste livré, les huit optimums exacts restent refusés/hors critères
de clôture, PLAN-001/ARCH-001 restent partiels. Aucune nouvelle case remaining
cochée par ce lot :120 cochées/102 ouvertes,11 tickets actifs.
