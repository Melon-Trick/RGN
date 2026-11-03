# Progression de formation consommée par Studio

ARCH-001/KIN-001, 3 novembre 2026 ; parent `17a1aceb6`.

Le seul test `rgn.editor-moving-formations` qualifie maintenant quinze cas
supplémentaires, cinq catégories de trois variantes : Volume aller/retour et
Ground aller. Deux acteurs passent par les vrais codecs de scène, la préparation
native, l'admission du Runner et son audit corporel natif sur le plan importé.
Les quatre parcours historiques Ground/Volume aller/retour restent dans ce même
exécutable. Aucun changement de comportement de production n'est livré ici.

| Catégorie | Résultat par OS | Frontière vérifiée |
| --- | --- | --- |
| Correction initiale d'un float représentable | 3 rejeux, 419 frames chacun | Correction native non vide, poses exactes de la timeline et arrivée au repos |
| Correction initiale ordinaire | 3 rejeux, 566 frames chacun | Même consommation native, sans raccourci dans le consommateur |
| Guide mal formé | 3 refus | Codec refusant avant création du Runner |
| Guide absent | 3 refus | Monde construit, navigation refusée ; aucune timeline publiée |
| Workspace de publication non supporté | 3 refus | Rebuild refusé avant publication de formation |

Les deux derniers refus gardent zéro temps/pas/frame, aucune piste, aucune pose
modifiée par un `step` refusé et aucune reprise implicite. Le booléen de rebuild
signifie que le monde est construit : il ne constitue pas un succès de navigation.
Les six succès comparent chaque position d'acteur au point natif correspondant,
contrôlent l'achèvement du rapport et le repos vitesse/accélération.

La fenêtre temporelle de Studio reste dérivée de `Runner::timeStep` et de
`reservationRecovery` ; ce corpus n'est pas le CSV des ports C/Java. Les frames
sont des publications cinématiques Studio avec audit natif, pas des Updates d'un
moteur physique externe ni une preuve de contacts denses généraux.

## Contre-épreuve et provenance

Le producteur scalaire et son garde consommateur historiques, authentifiés par
le rapport [du contrat initial](../formation-progress-contract-20261103/README.md),
sont remplacés ensemble uniquement pendant le contrôle rouge. Les trois
corrections tiny refusent alors sur chaque OS avec `noPath/dynamics`, un pas
natif, aucune piste ni frame d'acteur. Les corrections ordinaires terminent en
561 frames sur cette tranche historique, contre566 sur le code courant : cette
différence de timeline est conservée et n'est pas masquée dans une comparaison.

Les deux sources de production sont ensuite restaurées octet pour octet et
réellement recompilées dans les arbres configurés. Les logs finaux et hashes
d'entrées attestent cette reconstruction ; elles n'ont aucun diff dans ce commit.
Les quinze enregistrements finaux sont identiques entre Windows et Linux.

Les essais initiaux conservés montrent une politique temporaire invalide
(sélection vide), puis deux erreurs d'attendu de fixture : le guide mal formé
est refusé par le codec, et un guide absent peut laisser le monde construit.
Les tests sont corrigés pour respecter ces contrats, sans assouplir leurs portes.
Un premier adaptateur d'environnement a été remplacé par l'argument CLI existant
et un chemin de sortie CMake possédé ; aucune suppression de diagnostic de revue.

## Validation ciblée

Un seul CTest par phase et OS, sélectionné par `tools/test/development.py` et
la politique temporaire archivée `policy.json` : cible
`rgn.editor-moving-formation-tests`, test `rgn.editor-moving-formations`.
Les commandes exactes, logs fermés, sources et identités de bibliothèques sont
dans l'archive. Aucun autre contrat natif, campagne Java, GUI ou benchmark lancé.
Les deux revues finales stricte/cognitive du seul C++ modifié passent ; le
formatter vérifie ce même input. CMake compile et relance le test sur les deux OS.

La comparaison référence/final conserve exactement les quatre CSV historiques et
les douze JSON historiques hors seize chemins de métriques CPU explicitement
énumérés dans `verify.py`. Ni route, travail natif, pose, réglage ni refus exclu.

![Résultats Studio par OS](capture.png)

Chaque ligne donne le nombre de cas et les frames d'un rejeu. Les refus sont les
résultats attendus de leurs portes ; ils ne représentent pas un fallback réussi.

## Organisation, stockage et limite d'architecture

La fixture reste dans son propriétaire Studio existant, sans nouvelle stratégie,
API ou fichier de production. `RGN_EDITOR_MOVING_FORMATION_TEST_OUTPUT` conserve
le chemin historique par défaut. Le cache Linux pointe de manière stable sur
`/tmp/rgn-studio-direct-rgn/moving-formation-tests` ; CMake/Ninja/compilateur sont
réutilisés. La régénération montée dure environ neuf minutes, sans nouvelle copie
de SDK ; ce temps n'est pas une mesure de performance du moteur.

`evidence.tar.xz` garde les sources, commandes, échecs, sorties, scripts et revues ;
`archive.json` authentifie chaque entrée. Les46 sorties de fixture par OS sont
retirées seulement après vérification de leur contenu contre leurs archives.
Les fichiers inconnus, arbres configurés et références restent intacts. Le scratch
possédé est plafonné à16 MiB, archivé/vérifié puis retiré ; détails dans
`storage.json`. La figure a été inspectée après raccourcissement de ses libellés.

Constat de revue restant sous ARCH-001/KIN-001 :
`Runner::stepMovingFormation` écrit les acteurs dans sa propre boucle, ignore le
retour du setter solveur et peut allouer une trace après écriture de pose.
`actors/runtime/motion_publication` possède déjà la préparation/synchronisation
et application commune sans exception. Il faut raccorder la formation à ce
propriétaire puis injecter les refus de solveur/allocation. Ce constat n'est pas
encore une défaillance reproduite et ce lot ne qualifie pas l'atomicité sur échec.

```powershell
python -B -X utf8 test/benchmarks/reports/studio-formation-progress-20261103/verify.py
```

Compteur128/222 et11 tickets inchangés ; ARCH-001/KIN-001/PLAN-001 restent ouverts.
