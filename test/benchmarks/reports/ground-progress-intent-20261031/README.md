# Observation des plafonds Ground depuis une même source

31 octobre2026 — ARCH-001/KIN-001 ; parent `3ed7384c`.
Le diagnostic est maintenant explicite, réutilisable et séparé du parcours.
Il distingue les limites du candidat Native, du connecteur géométrique et de
l’échéance, sans appliquer ses témoins ni changer un algorithme de navigation.
Le bilan physique reste **13 allers/48, neuf allers-retours/48 par OS**.

## Composition et refus

`ground_journey_cli.h` possède les arguments, fichiers et formats ; l’ancien
parser est déplacé, pas dupliqué. `AttemptJourney` garde suivi, préparation,
admission physique et acquittements. `ground_journey_observation.h` possède la
seule observation après plafond : intention Native sous checkpoint, arêtes du
chemin et connecteurs, puis une tentative fermée sur les ressources du caller.

La nouvelle entrée `--ground-progress-journey` prend les six mêmes paramètres
que `--ground-terminal-journey`. Les deux anciennes entrées restent disponibles.
L’observation est absente par défaut ; elle n’est ni un nouveau mode SDK, ni un
writer de navigation en production. Exécution explicite :

```text
rgn.lab-physics-branch --ground-progress-journey <sortie-explicite> 0 8 1 64 8
```

Au plafond, Native prépare un candidat sous son checkpoint existant, avec le
même rollout, source, temps, limites, support et anticipation désactivée que le
consommateur. Le checkpoint extérieur restaure cette préparation non appliquée.
La grille prépare ensuite730 échantillons sur cette même capture : contrôle tenu
puis9×9×9 valeurs des trois axes du servo linéaire. Elle ne remplace pas le fitter.
Chaque témoin admissible passe les dérivées natives et le support balayé. Le
résultat est un fait calculé, jamais une Admission ou une ExecutionAuthority.

Aucun `apply`/`World::step` dans l’observateur. Le read-set fermé est revalidé,
le World réel comparé et le snapshot de progression contrôlé après préparation.
Aucune libération ne rembourse le ledger parent. Refus mémoire/travail/horloge,
exceptions originales du stream et son état d’échec sans exceptions sont
propagés ; pas de retry ou de nouvelle permission. Les coordonnées contrefactuelles
interrogent la géométrie ; aucune projection du corps n’est exécutée.

Pour N points/G valeurs de grille : O(N+G³) orchestration propre/O(1) valeurs
locales. Le fit Native conserve son coût borné E ; suivi, oracles, capture,
restarts, solveur, sorties, allocations et reclamation gardent leurs coûts.
Avec les réglages de cette fixture :730 intégrations de grille par plafond,
916 intégrations Native sur les huit plafonds, soit13 544 opérations parent
supplémentaires par OS. Ce coût est demandé explicitement, compté et borné par
le même quota ; aucun gain CPU/RSS ou relèvement de défaut revendiqué.

## Validation ciblée

Un seul CTest par OS, `rgn.lab-physics-branch`, via `tools/test/development.py`,
chemins déclarés et arbres configurés existants. Quinze fixtures, trois échelles
et cinq catégories : observation réussie, writer en échec avec/sans exceptions,
crédits nuls, mémoire refusée, horloge invalide. Elles vérifient sortie typée,
absence de mouvement, suivi restauré et mémoire rendue. Les anciens stdout sont
identiques après retrait du seul nouveau bloc de contrats.

Dix revues strictes/cognitives passent sur cinq unités ; format LLVM22 propre.
Les cohortes initiales de sonde, erreurs de compilation d’instrumentation et
revues intermédiaires sont retenues comme essais, sans qualification actuelle.
Une sonde Linux a été explicitement arrêtée après le même échec de compilation
Windows ; aucune réussite Linux n’en est déduite. Seules `same-source-*`,
`preserved-final-*`, `observed-final-*` et les revues finales font foi ici.

Les48 CSV **et mesures** historiques sont identiques au parent, par OS. Les48
CSV du diagnostic sont aussi identiques ; seul le coût de sonde s’ajoute aux
huit plafonds. La préparation Native et la grille ne font progresser aucun corps.
Aucun autre contrat, Java/Studio, campagne globale ou profil de performance lancé.

## Constats sur les huit plafonds, identiques en catégories sur les deux OS

| Groupe | Cas | Constat depuis la même capture |
| --- | --- | --- |
| Candidat borné dominé |4,5,7,8 retour,9 | Un témoin dynamique/support améliore l’erreur de vitesse du candidat Native |
| Aucun meilleur témoin sur cette grille |6,10 | Cible presque confondue avec la pose, faibles résidus physiques |
| Endpoint seulement à l’échéance |11 retour | Native prépare le freinage, mais aucun pas physique supplémentaire n’est autorisé |

Sept moniteurs sont effectivement `stalled`, depuis environ14 à27 secondes.
Les arêtes source restent admises ; le connecteur depuis la pose actuelle vers
la continuation est refusé. Pour les sept cas avec un point suivant, changer
seulement Z ne rend pas ce connecteur admissible, tandis que le contre-exemple
avec XY du coin l’est. Cela isole une sensibilité au raccord horizontal, sans
prouver qu’un arrondi ou une tolérance du provider serait incorrect.

Les différences Windows/Linux des cas8/10 restent conservées ; ne pas présenter
leurs valeurs flottantes comme une identité entre OS. `witnesses.json` garde les
poses cibles, statuts, coûts, nombres d’échantillons et dépenses réels.

![Candidats et témoins isolés](witnesses.png)

Violet : erreur quadratique du candidat Native préparé ; orange : meilleur
échantillon de grille admissible. Axes logarithmiques identiques. C’est une
comparaison de réponses prévues, pas de temps CPU, d’arrivée ou de performance.
Le dernier cas montre aussi que la grille peut être beaucoup moins bonne que
Native : elle n’est pas une stratégie à appliquer. Figure inspectée.

## Référence externe et prochaine correction

Detour entretient explicitement son corridor après la locomotion et contraint
sa position de navigation à la surface :
[PathCorridor v1.6.0](https://github.com/recastnavigation/recastnavigation/blob/v1.6.0/DetourCrowd/Source/DetourPathCorridor.cpp#L397-L432).
Crowd recopie ensuite cette position contrainte dans sa simulation :
[Crowd v1.6.0](https://github.com/recastnavigation/recastnavigation/blob/v1.6.0/DetourCrowd/Source/DetourCrowd.cpp#L1316-L1326).
C’est une référence de séparation des responsabilités. **Inférence pour RGN** :
un corps externe observé doit conserver son autorité physique ; une correction
de corridor doit devenir un candidat certifié depuis sa pose, sans recopier
un clamp de position dans le World réel. Aucun code externe intégré dans ce lot.

Prochaine action : régression minimale du coin retenu avec perturbations de pose,
puis continuation géométrique certifiée sous les bornes existantes. Une extension
bornée de la direction entrante est une hypothèse à vérifier, pas une solution
livrée ; préserver l’ordre du chemin, transitions de domaine et oracles, sans
hausser le quota ni ajouter d’epsilon de collision. Isoler ensuite les seuils
d’activation des contrôles physiques derrière le contrat de préparation partagé.
Le fitter reste une recherche bornée : un échantillon manqué ne prouve aucune
infaisabilité, et une étape valide ne prouve aucun progrès universel.

Contacts/parking SDK, perturbations, dense et ports restent ouverts. ARCH-001,
KIN-001 et PLAN-001 ne sont pas clos ;128/222,11 tickets actifs. Les anciennes
qualifications Callgrind gardent leurs périmètres datés ; Jolt/perf inconclusif.

## Stockage

Scratch possédé vérifié sous32 MiB à l’archivage, sans copie de SDK/build/binaire. Les CSV déjà
conservés sont remplacés par des références après vérification intégrale contre
leurs archives. Sources/commandes/résultats des essais sont archivés par contenu,
puis seul ce scratch est retiré. Arbres configurés et références utiles gardés.
Voir `archive.json`, `storage.json` et les scripts retenus. L’absence finale du
scratch Linux ne prouve pas une rétention historique complète de `/tmp` ; les
wrappers ont copié les phases terminées avant sortie.

Stockage clos :713 fichiers/14 639 947 octets Windows vérifiés puis retirés ; archive157 480 octets.119 CSV dupliqués/24 283 470 octets remplacés par leurs références vérifiées. Scratch Linux final absent, zéro fichier à vérifier, sans affirmation de rétention historique complète.
