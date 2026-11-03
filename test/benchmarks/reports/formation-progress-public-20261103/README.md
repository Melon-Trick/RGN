# Progression de formation — corpus public C/Java

Qualification du 3 novembre 2026, parent `b89487c52`, ARCH-001/KIN-001.
Les opérations publiques existantes sont testées ; aucun mode, API/ABI,
paramètre, défaut ou algorithme de production n'est ajouté/modifié.

## Corpus et contrats exercés

`modules/rgn-java/src/test/resources/formation-progress.csv` possède trente
entrées binary32 figées. C et Java lisent les mêmes observations, frames et
endpoints attendus, sans reconstruire la géométrie des slots. Chaque cas porte
deux membres, un rayon positif, les limites physiques et un budget explicites.
Les variantes couvrent trois échelles, trois axes, les deux sens, une translation
et l'inversion des identités dans l'ordre des membres. Ce n'est pas un produit
cartésien de toutes ces dimensions.

| Catégorie | Cas par port/OS | Résultat attendu |
| --- | --- | --- |
| Petite correction initiale | 6 | Programme complet, endpoints exacts et repos final. |
| Correction ordinaire | 6 | Même contrat, sans arrêt artificiel ou perte de membre. |
| Budget de pas épuisé | 6 | `budgetExceeded/interrupted`, un pas consommé, aucun candidat partiel. |
| Terrain refusé | 6 | `noPath/terrain`, zéro pas, aucun candidat partiel. |
| Départ déjà en mouvement | 6 | `invalidRequest/unsupportedCapability`, zéro pas, sans arrêt implicite. |

Sur les douze succès, les programmes sont rejoués après fermeture de l'oracle
d'entrée. Tous les membres renvoyés correspondent exactement à leurs points
natifs ; la terminaison conserve vitesse et accélération nulles. Java compare
aussi le snapshot retenu à la copie indépendante initiale. C vérifie la rétention
du contexte et sa libération après destruction du dernier programme.

**Les compteurs `updates` des logs comptent des propositions `stepAt`/`step`,
pas des applications dans une physique hôte.** Le test fournit les observations
suivantes depuis ces propositions ; il ne mesure ni contacts ni réponse Jolt.
L'oracle est libre ou explicitement refusant, pas une carte Recast/Studio.

## Contre-épreuve et provenance

Le propriétaire scalaire et son garde consommateur antérieurs au correctif sont extraits
de la [référence conservée](../formation-progress-contract-20261103/README.md).
Cette contre-épreuve remplace temporairement ces deux sources dans le checkout
courant ; elle ne représente pas un SDK historique entier. Aucun arbre ou SDK
supplémentaire n'est construit. `backend-paired.json` authentifie les sources actuelles et historiques.

Sur C **et** Java, Windows **et** Linux, les six petites corrections retrouvent
`noPath/dynamics`, un pas consommé ; les24 autres cas conservent leurs résultats.
Le propriétaire et le garde courants sont ensuite restaurés octet pour octet,
puis réellement recompilés avant les validations finales. Les hashes des bibliothèques utilisées
par C et Java sont identiques dans chaque phase/OS. Aucun ancien timestamp ou
passage sans travail n'est utilisé comme preuve de restauration.

Un premier contrôle ne remplaçait que le producteur ; avec le consommateur
refactoré il consommait huit tentatives de retiming bornées. Ce diagnostic est
conservé, mais la qualification finale utilise aussi le garde consommateur
historique et retrouve le refus immédiat.

La première compilation de fixture avait une accolade manquante dans deux
initialisations `std::array`. Après correction, le garde C refusait légitimement
un contexte non nul sans `retain/release`. La fixture respecte désormais ce
contrat avec un compteur de rétention ; le garde n'est pas assoupli. Ces essais
et les refus de stockage TEMP/accès au cache Gradle sont conservés.

## Validation ciblée

Par OS : **deux seuls CTests**, `moving-formation-api` et
`moving-formation-progress-api`, puis le seul main Gradle
`fr.vriege.rgn.JavaMovingFormationTest`. Ce main conserve les anciennes formations
Java/Engine, le budget, l'annulation, les réservations atomiques et les exceptions
de callback. Le contrat C historique garde exactement sa sortie d'origine.
Trente cas par port/OS donnent **douze programmes rejoués et18 refus typés**.

```powershell
python tools/test/development.py --build build/Windows/editor --scope moving-formation-api --path modules/rgn-engine/tests/moving_formation_progress_api_tests.cpp
$formationLibrary = (Resolve-Path -LiteralPath build/Windows/editor/native/librgn_c.dll).Path
.\gradlew.bat :rgn-java:nativeTest -PnativeTestMain=fr.vriege.rgn.JavaMovingFormationTest -Prgn.java.buildDir=build/Windows/editor/java-development/build --project-cache-dir build/Windows/editor/java-development/project-cache "-Drgn.native.library=$formationLibrary"
```

Le scope sélectionne uniquement ses deux CTests ; Java se lance séparément par son main, sans seconde compilation par le runner autonome.
Les22 tests du seul `test_development_scopes.py` passent par OS. Le C++ passe
strict/cognitif ; Spotless qualifie exactement deux inputs Java et le garde des
qualifications vérifie ces deux mêmes fichiers. `-Xlint:all -Werror` reste actif.

![Résultats natifs transportés par les deux ports](capture.png)

Chaque paire de valeurs signifie C/Java sur un OS. Les refus sont les résultats
attendus du contrat, pas des cas déclarés résolus par un fallback. Aucun benchmark,
profil, campagne Studio, corpus Recast ou suite native/Java complète n'est lancé.

## Stockage et suite

Les arbres/outils CMake et les sorties Gradle de chaque OS sont réutilisés.
La régénération Linux initiale dure environ556 secondes et aboutit à l'erreur
de fixture conservée ; les étapes suivantes reprennent ce même arbre. Ce temps
de build n'est pas une mesure de performance du moteur.

`evidence.tar.xz` conserve sources, commandes/logs, bibliothèques par leurs hashes,
refus, revues, métriques et scripts. `archive.json` authentifie chaque fichier ;
`storage.json` décrit le retrait vérifié du seul scratch, plafond16 MiB. Le seul
daemon Gradle Windows créé par ce lot, identifié puis constaté inactif, est arrêté
pour libérer son diagnostic JVM régénérable. Les autres daemons/caches restent.

```powershell
python -X utf8 test/benchmarks/reports/formation-progress-public-20261103/verify.py
```

Suite concrète : qualifier le consommateur Studio de formation et ses corrections
initiales/refus, avec ses propriétaires de publication. Le port collectif
Service/Lab physique reste privé ; cette preuve ne qualifie ni son exposition,
ni des contacts/corps arbitraires, ni les autres compositions du SDK.
ARCH-001/KIN-001/PLAN-001 restent ouverts ; aucune case globale close par ce lot.
