# CBS : effets des caches et partitions

9 octobre 2026, référence `6f30e5762ef524bd262c63d0e7ff93fb178cc25d`.
GCC 13 Release Windows, Volume, Ground/avoidance activés, Vulkan désactivé.
Observation privée ; aucun changement du moteur, des caps, des modes ou de l’ABI.
Les trois refus EES restent des refus, même lorsque le contrôle d’observation passe.

## Quatre catégories vérifiées

1. Huit cas indépendants : services/phases imbriqués, restauration sur exception,
   cache relatif réel avec miss/hit/éviction/enrichissement et partitions lues
   sans consulter la géométrie. GCC strict et Clang 22 ASan/UBSan passent.
2. Cinq replays physiques : quatre retours EES et le retour standard borné.
   Les 50 métriques catalogue, caps, sources, phases et chaque expansion sont
   exactement identiques au [profil précédent](../cbs-ees-phase-profile-20261009/README.md).
   Les matrices de services se réconcilient avec chaque charge native acceptée.
3. Les 28 contre-exemples du [pruning rejeté](../cbs-dominated-selection-rejected-20261009/README.md)
   et un témoin inchangé reproduisent exactement leurs 870 valeurs catalogue
   avant/après. Les chemins de partitions, coûts, bornes, admissions et pics sont
   conservés ; les phases attribuent directement la hausse du travail aux caches.
4. Isolation : seul l’objet `navigation_cbs_reservations.cpp.obj` diffère parmi
   les 384 objets de la sonde Studio. L’archive et le runner de production gardent
   leurs empreintes. La figure est produite depuis les sorties natives et inspectée.

## Cause des hausses après pruning

Les consultations supprimées ne sont pas de simples inspections. Elles résolvent
des témoins et remplissent le cache relatif, parfois ses bandes positives et le
cache de premier contact. Les consultations ultérieures des bornes deviennent
alors des misses au lieu de hits. Cela déplace du travail et ajoute des accès.

Exemple original : essai 9, une route, ordre inversé, facteur 1,25.
La sélection économise **32** contrôles ; les bornes en dépensent **34** de plus.
Deux hits relatifs deviennent deux misses et deux résolutions de premier contact.
Résultat : **245 → 247**, mêmes partitions et résultat physique.
Avec deux routes, essai 92, ordre inversé : sélection **−13**, bornes **+27**,
soit **+14**, même parcours ; un bit enrichi auparavant n’est plus disponible.
Les 28 hausses sont reproduites, pas transformées en passes de performance.

## Parcours et services des grands retours

« Route » signifie qu’au moins une route de la paire choisie n’est pas fixée.
« Temps » signifie que les deux routes de cette paire sont fixées ; les autres
agents peuvent encore avoir plusieurs routes. Le but est exclu de ces nombres.
La dernière expansion interrompue reste comptée dans son type de partition.

| Retour | Statut | Route / temps | Géométrie après miss | Enrichissement |
| --- | --- | --- | ---: | ---: |
| EES standard | quota, 0 arrivé | 87 / 136 | 346988 | 160856 |
| EES gabarits | 24 arrivés | 29 / 9 | 161580 | 60044 |
| EES ordre | quota, 0 arrivé | 82 / 127 | 349996 | 167417 |
| EES repère | quota, 0 arrivé | 68 / 145 | 349005 | 157724 |
| Borné standard | 24 arrivés | 57 / 41 | 368709 | 117993 |

Les trois refus EES dépensent environ 35% du million en géométrie après miss
et 16–17% en enrichissement. Le borné arrivant dépense davantage en géométrie
absolue que le standard EES refusé. Ces mesures ne justifient donc pas d’attribuer
tout le blocage à la géométrie ou au nombre de fichiers. Elles montrent aussi
un parcours EES plus long, notamment dans les partitions temporelles.

![Travail exclusif des caches par phase](cache-work.png)

## Contrats et suite

Les porteurs de caches restent propriétaires de leurs résultats et de leur PMR.
`CbsPairConflictOracle` certifie l’existence d’un contact ; il ne promet pas une
inspection pure. `ReservationContactEnrichment` ne peut publier que des bits
positifs certifiés. Les sondes observent les appels existants sans rejouer un
oracle et sans modifier le cache, ses clés, son remplacement ou ses capacités.
Les événements sont comptés avant l’admission du travail ; un dernier hit peut
être interrompu au quota. Seules les charges acceptées entrent dans les matrices.

Prochaine unité : vérifier si des enrichissements construisent leurs curseurs
géométriques alors que leurs voisins connus empêchent toute nouvelle sonde.
Ce cas peut être décidé par les bits déjà certifiés, en conservant les résultats
et l’échauffement utiles. Ensuite comparer le guidage des partitions EES avec
les définitions [EECBS §§2–4](https://jiaoyangli.me/files/2021-AAAI-1.pdf).

Limites : pas de gain CPU ou de mémoire processus mesuré. Les allocations
diagnostiques sont hors PMR ; leur taille ne qualifie pas la mémoire produit.
Les matrices couvrent les deux caches instrumentés, pas tout le runtime.
Borné 10/10 et EES 7/10 restent les qualifications finies précédentes ; aucun
nouveau rejeu de tous les grands catalogues, de l’exact ou de GUI interactive.
PLAN-001 et ARCH-001 restent ouverts.

## Preuves et reproduction

`receipt.json`, `measurements.json` et les logs bruts conservent les cinq replays.
`counterexample-receipt.json`, `counterexamples.json` et `counterexamples/`
conservent les 29 paires avant/après. Le corpus complet antérieur et ses refus
restent dans leurs rapports, sans duplication de 3456 lignes ici.

Les producteurs privés sont conservés avec les snapshots `.txt`. Restaurer les
producteurs de ce rapport et du profil de phases sous
`build/cbs-refinement-ablation-20261009`, puis préparer/construire la sonde,
valider l’observateur, rejouer les scènes historiques avec `replay_probe.py`
et exécuter les deux auditeurs. Le producteur des contre-exemples lit les
28 clés du refus antérieur ; ce filtrage concerne uniquement la reproduction
de test et n’apparaît dans aucun comportement de production.
L’essai de pruning est activé seulement dans le binaire privé par
`RGN_CBS_DIAGNOSTIC_PRUNE` ; il reste rejeté et absent de production.
