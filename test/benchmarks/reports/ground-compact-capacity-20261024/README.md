# Capacités et sécurité mémoire du Ground empilé

Qualification ciblée du **24 octobre 2026**, référence complète
`432fb82651b139d76e6fcbcb3d0154519aaa9b50`. **ARCH-001 / LINT-002 / PLAN-001 restent
ouverts** ; aucun des neuf grands refus Ground ni optimum exact CBS n’est clos ici.

## Trois défauts reproduits

- Le compacteur écrit le nombre de spans actifs d’une colonne dans huit bits sans
  contrôler la valeur : la référence accepte256→0 et257→1. Le nombre de spans du
  champ ne décrit alors plus ce que les cellules permettent réellement de parcourir.
- Un lien vers un index voisin supérieur à62 n’est pas encodable (63 signifie
  « non connecté »), mais la référence retourne encore un succès. Le client public
  demande64 ou65 étages et obtient un maillage publié de63 polygones ; le contrôle
  à63 étages reste admis. Le problème est reproduit Windows/Linux.
- Le workspace commun monotone/layers réserve `max(width,height)` sweeps, alors
  qu’une ligne peut créer davantage de segments avec des surfaces empilées. Le
  client public de63 étages reproduit des écritures hors limites dans le SDK complet
  figé sous Memcheck. Le premier test de frontière du candidat révèle aussi une
  corruption de heap Windows ; l’ancien kernel de régions est alors encore inchangé.
  Les échecs et le rejeu indépendant contre la référence sont conservés.

## Propriétaires et correction

`ground_builder_compact_capacity.h` porte le contrat de préparation des valeurs :
préfixes actifs24 bits, compteurs8 bits, dimensions et tailles d’allocation vérifiés
avant mutation/allocation. Il remplace le comptage non contrôlé ; l’ancien point
privé `GetHeightFieldSpanCount`, sans autre consommateur, est retiré après découverte.
La dernière colonne peut finir au-delà de l’index maximal si son début et son
compteur sont représentables. Les colonnes sans span marchable ont un index/compte
nul, y compris lorsque leur liste brute n’est pas nulle : aucun préfixe inutilisé
n’invente un refus. Pas de cap global ajouté sur les cellules ou le nombre total
sans considérer les champs effectivement encodés.

`ground_builder_compact.cpp` possède le kernel existant extrait du propriétaire de
cycle de vie. Il conserve calculs, ordre et identité des spans actifs, et retourne
un statut privé typé. Un lien sélectionné non encodable refuse le candidat avant
admission. Une colonne isolée de255 spans reste représentable ; une colonne à64 spans
n’est pas refusée sur son seul nombre. Le provider distingue `invalidInput` de
`allocationFailure` et conserve sa publication antérieure lors du refus.
Le retour privé exige la recompilation de ses consommateurs ; les sondes de
référence utilisent leurs déclarations privées figées, les comparaisons SDK des
clients publics uniquement. Aucune substitution d’objet entre deux SDK privés.

Les deux partitions balayées partagent le workspace existant dans
`ground_builder_regions.cpp`. Sa réservation initiale est conservée ; les entrées
croissent géométriquement selon les IDs réellement rencontrés. Réservations
vérifiées avant `resize`, valeurs initialisées avant copie, contrôle des IDs
locaux/globaux avant le bit de bordure et des comptes d’échantillons avant leur
limite. Un refus ne publie pas les IDs partiels dans les spans. Le noyau réutilise
le conteneur/allocateur adapté ; aucune seconde implémentation de partition.

Les cinq contrats restent chez leurs propriétaires : intention/configuration
figées par le provider, candidat privé dans le builder, propriétés de stockage
vérifiées avant les phases suivantes, admission existante après construction
complète. Aucune autorité d’exécution, mode ou boucle de récupération n’est ajouté.
Les refus n’introduisent ni retry ni fallback. En-têtes publics, ABI 1.139, schéma,
défauts et baseline 164 inchangés ; la notice du kernel adapté déplacé est conservée.

## Cinq catégories de validation

| Catégorie | Périmètre retenu | Résultat |
| --- | --- | --- |
| Reproductions avant/après | Compteurs255/256/257, voisins63/64/255, client public63/64/65 étages ; heap du SDK figé | Pertes silencieuses et écriture hors limites reproduites avant ; refus typés ou résultats exacts après |
| Contrat de stockage | Comptes denses/clairsemés, préfixe24 bits, fin de dernière colonne, colonnes vides/void-only, voisins connectés/isolés | Frontières représentables conservées ; refus de compteur/index/lien non encodable, sans cap de couches arbitraire |
| Mémoire et admission | Trois échecs d’allocation de compaction ; premier agrandissement de sweeps refusé ; dépassements d’IDs locaux/globaux ; parcours publics | Allocation/refus propagés et aucun ID partiel publié ; neuf combinaisons partition/échelle avec27 refus, anciens maillages/routes conservés,63eétage navigable |
| Ports, représentations et revue | 16 contrats natifs et5 ports par OS, Gradle/FFM/publication locale ;27 refus Java par OS ; sondes Windows/Linux et sept unités strictes | 42exécutions CTest ciblées passent ;24 IDs/capacité de timers et dix tailles privées inchangés ; revue stricte propre ; trois implémentations+fixture instrumentées ASan/UBSan/float-cast et SDK complet Memcheck propres |
| Consommateurs historiques | Dungeon/nav_test/undulating, mondes édités et deux directions, Windows/Linux ;21 benchmarks Linux protégés | 208 paires de captures identiques hors quatre temps et correspondance bijective des identités de sources ;18 binaires identiques, trois comparatifs passent leurs contrôles originaux |

Les contrôles publics comptent neuf combinaisons de trois partitions/trois
échelles : un contrôle initial, une construction à63 étages et27 refus au total par
OS. Ils ne qualifient pas toutes les topologies ni de nouvelles capacités physiques.
Java/FFM rejoue les27 refus et conserve son handle témoin ; ce n’est pas une nouvelle
API de remplacement Java. Les anciens tests de régions et de partitions sont
conservés, adaptés uniquement au statut privé typé.

## Temps, ressources et limites

Pour c cellules/s spans bruts, la préparation remplace le comptage par une passe
O(c+s), auxiliaire O(1), sans allocation/rétention ni callback. Elle n’agrandit aucun
champ persistant. Pour une capacité initiale k et au plus r entrées nécessaires,
le workspace de sweeps copie/alloue O(k+r) éléments par appel, garde O(max(k,r))
scratch et peut détenir ancien+nouveau bloc durant croissance. Les callbacks
allocation/libération et constructions d’éléments sont exclus de ces coûts ; le
scratch est libéré au retour. Les commentaires détaillés sont aux implémentations.
Ce lot corrige des bornes et de la corruption, sans gain CPU revendiqué.

Durées médianes de **processus complets**, huit paires et contrôles de référence,
Release GCC 13 Linux x86_64 ; règles originales10%/5 ms et métriques inchangées :

| Benchmark modifié | Référence | Candidat | Verdict relatif |
| --- | ---: | ---: | --- |
| Ground navigation | 229,895 ms | 236,096 ms | Passe |
| Ground streaming | 410,195 ms | 412,003 ms | Passe |
| Ground scenarios | 16,715 ms | 17,877 ms | Passe |

Le premier gate complet échoue aux deux plafonds absolus de streaming :
382,704/410,818 ms pour32 requêtes, plafond320 ms. Il reste **échoué** dans les preuves.
Ses comparaisons relatives passent ; les mesures montrent une variabilité, sans
cause temporelle établie. Un rejeu ciblé des mêmes binaires passe le contrat
inchangé, puis une nouvelle campagne complète valide les21 entrées, contrôles de
référence compris. `selected-benchmark-report.json` distingue les trois rapports ;
aucun seuil n’est relevé, aucun ancien échec renommé en passage. Ces mesures ne
promettent pas un temps réel sous toute charge machine.

Les contrôles mémoire instrumentent les trois implémentations modifiées et leur
fixture ; le reste du SDK est non instrumenté. Memcheck couvre le SDK complet.
Le premier relevé signale21408 erreurs/11 contextes, puis zéro après correction ;
ces compteurs décrivent ces processus précis, pas un scan global de mémoire.
Les refus des identités régionales concernent le noyau balayé partagé ; les autres
algorithmes, champs compacts et coordonnées de maillage16 bits restent à auditer.
Les autres usages `resize`/`assign`/`push_back` du conteneur adapté restent à
auditer : les réservations vérifiées du workspace ne qualifient pas ces appels.
Le constructeur Java rejette encore une longueur d’arête nulle acceptée par le
natif : constat distinct reproduit pendant la préparation de la fixture FFM,
conservé sous ARCH-001. La fixture finale choisit une valeur admise par ce contrat
Java existant ; aucune parité totale de tous les réglages n’est annoncée.

Pas de scan global C++/Java/Studio/duplication, campagne GUI interactive, macOS,
MSVC, 32 bits ou soak général déduit de ce lot. Les huit optimums exacts CBS restent
hors critères de livraison acceptés. `remaining` reste à **120 cases cochées /
102 ouvertes**, avec **11 tickets actifs**.

## Visuels et reproduction

Figures issues des captures natives Dungeon phase0/query13, même échelle et légende :
orange = trajet monolithique, bleu = streaming, gris = maillage ; cercle = départ,
étoile = destination. Les temps des figures sont des mesures isolées du corpus,
distinctes du comparatif contrôlé ci-dessus. Le trajet monolithique29,59m/101 points
et le trajet streaming29,64m/103 points sont conservés avant/après.

![Référence native](reference.png)

![Candidat natif](candidate.png)

Les scripts, commandes, manifests, logs et captures sont dans `evidence.zip` ; les
archives SDK/binaires sont identifiées par hash mais ne sont pas embarquées.
Les reçus intermédiaires et échecs sont exclus de la qualification finale et restent
explicitement séparés. Vérifier le rapport retenu, puis éventuellement le checkout :

```powershell
python test/benchmarks/reports/ground-compact-capacity-20261024/verify.py
python test/benchmarks/reports/ground-compact-capacity-20261024/verify.py --check-source
```

La seconde commande peut légitimement refuser après une modification future des
sources ; la première vérifie la qualification historique sans lire le checkout.
