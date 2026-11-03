# Publication commune des formations Studio

ARCH-001/KIN-001, parent `f67f13b7c`, 3 novembre2026.

La formation consomme le même propriétaire de publication que les mouvements
ordinaires. La proposition native reste un candidat ; `proposedMotion` transporte
ses observations sans avancer un second contrôleur. `commitActorFrame` admet
toutes les traces, vérifie toutes les synchronisations et applique les observations
ensemble. `FramePublication` prépare les chaînes et états terminaux avant ce
commit, puis les échange sans allocation ni callback. Le curseur et le temps
avancent après cette publication. Aucune transaction physique externe déduite.

L'ancienne boucle écrivait les poses et ignorait les refus du setter solveur,
puis pouvait allouer une trace après ces écritures. Elle est supprimée. Le
contrôle géométrique est décomposé sans changer terrain, voisins, ordre ou calcul ;
les deux helpers restent dans leur propriétaire Studio. Le helper terminal
existant est compilé par `rgn_editor_actor_motion`, sans deuxième implémentation
dans la bibliothèque de simulation. API/ABI Engine et choix utilisateur inchangés.
Le workspace de formation positif reste explicitement non supporté : ce lot
n'ajoute aucune capacité ni ne relève un défaut.

## Régression causale

Quinze balayages par OS : cinq publications (première, deuxième, quatrième,
huitième et terminale) sur Volume aller/retour et Ground aller. Chaque balayage
visite tous les appels scalar `new` du pas jusqu'à un succès sans injection,
avec une limite de fixture de128 ; chaque balayage doit rencontrer ce succès avant la limite.
Chaque refus conserve le groupe complet avant ou après publication ; une frame
partielle est interdite. Une session refusée ne réessaie pas implicitement.

Le contrôle rouge antérieur produit24 publications partielles par OS : deux
allocations des traces sur chacun des douze points de croissance. Le candidat
produit zéro frame partielle sur les quinze balayages,96 refus avant publication
et15 publications complètes sous injection par OS. Les111 injections finales
sont entièrement visitées ; les15 publications complètes sont suivies d'un refus
pendant l'observation de rapport/timeline, après le commit de la frame.

La portée est l'observation corporelle, sa trace et ses métadonnées terminales.
Les allocations de rapport/timeline après le commit ont leur propre frontière :
un refus du pas après cette frontière ne promet pas d'annuler la frame appliquée.
Les tests comparent le groupe complet et vérifient l'absence de reprise ; ils
ne prétendent pas que chaque retour `false` du Runner implique zéro publication.
L'injecteur ne couvre que les allocations scalaires C++ du thread appelant,
sans certifier toutes les allocations alignées ou des bibliothèques externes.

Quinze compositions du propriétaire terminal par OS, cinq catégories : succès
sans allocation après le dernier callback, refus et exception solveur, allocation
de trace et allocation des métadonnées refusées. Trois échelles/ordre varié,
trois acteurs avec propositions cinématiques et modèle. Tous les callbacks lisent
les anciennes observations et métadonnées ; rollback solveur explicitement exclu.

## Consommateurs directs et refus conservé

Référence/rouge : quatre seuls CTests. Candidat/final : ces quatre plus les deux
checkpoints asynchrones destination/stopping. Cinq des six CTests passent par OS :
`editor-actor-frame`, `editor-actor-motion`, `editor-frame-recording`,
`editor-moving-formations` et `editor-intent-step`. Le JUnit global reste refusé
pour `editor-intent-step-stopping` ; aucun seuil ni sélection n'est assoupli.
Les quinze cas Studio précédents restent dans le test de formation, avec les
quatre parcours historiques. Quatre CSV exacts et39 JSON gardent tous les champs
hors seize chemins CPU et trois faits explicites du workspace partagé : présence,
staging et compte de frames commitées. Deux acteurs retiennent592 octets de staging
sur chaque OS ; chaînes terminales, traces et overhead allocateur ont leur propre
comptabilité. Le staging et les chaînes sont réutilisés, sans promesse RSS globale.

Le rejeu stopping échoue dans sa référence synchrone, sur les patrouilles éditées,
au pas471 : agent1, `first_failure.code=invalid_command`, à7,85 secondes. Le seul
test stopping est rejoué avec les trois sources de production antérieures exactes
pour isoler ce refus du raccord de publication. Les deux OS confirment exactement ce refus sur les sources antérieures puis
sur les sources finales restaurées/recompilées. Le diagnostic compact est
identique hors CPU ; les faits de workspace du refus sont également identiques.
Ce résultat ne devient pas un passage et les seuils restent inchangés.

La revue finale et le formatter portent sur six seuls inputs C++.
Les six revues strictes et cinq revues cognitives passent. La complexité35 de `prepareMovingFormation`, déjà présente sur
la source rouge, reste suivie sous ARCH-001/LINT-002 ; son corps reste identique.
Le contrôle géométrique extrait garde le travail asymptotique existant ; aucun
gain CPU n'est annoncé. Les premiers diagnostics de revue/format sont conservés.

## Stockage

Scratch borné à16 MiB ; aucune copie de SDK/binaire. Les sorties des tests
asynchrones représentent environ179,4 Mo par OS dans les répertoires réutilisés,
mesurées après le premier candidat ; aucun exemplaire complet n'est copié par
tentative. Les assertions par frame, sources et logs sont retenus, ainsi que les
identités des gros rapports et le diagnostic compact du refus original.
Le plafond de sortie de composant est256 MiB, distinct du scratch d'évidence.

`RGN_EDITOR_FRAME_TEST_OUTPUT` garde les chemins historiques par défaut ; Linux
utilise un seul propriétaire stable `/tmp/rgn-studio-direct-rgn`. Les sorties
complètes de fixtures, connues et authentifiées, sont retirées après vérification.
Fichiers inconnus, arbres configurés et références restent intacts.
Les détails du retrait exact sont dans `storage.json`. `evidence.tar.xz` et son
index conservent sources, commandes, contrôles rouges, refus original compact,
revues et sorties de formation. Les gros rapports asynchrones sont représentés
par leurs hashes et les assertions frame par frame de leur test ; ils ne sont
pas copiés dans chaque phase. Les outils CMake/Ninja/compilateur restent identiques.
Après mesure des ressources, la compilation finale Linux utilise deux tâches ;
Windows conserve une tâche. Aucun budget de navigation n'est modifié.

![Injections scalaires et résultats de publication par OS](capture.png)

« No commit » signifie observations avant le pas ; « Post commit » signifie frame
complète appliquée puis erreur du rapport/timeline. La dernière colonne compare
les frames partielles rouges/finales. Ces compteurs ne mesurent pas une performance
CPU ni des Updates d'un moteur physique externe.

```powershell
python -B -X utf8 test/benchmarks/reports/studio-formation-publication-20261103/verify.py
```

Suite : décomposer la préparation Studio cognitive35 avant les correctifs
fonctionnels, puis diagnostiquer le refus stopping sous son contrat natif. Ne pas
convertir ce refus en succès ni le supprimer des régressions.

ARCH-001/KIN-001/PLAN-001 restent ouverts. Ce lot ne qualifie pas tout Studio,
la progression stopping générale, les contacts physiques denses ni le SDK entier.
