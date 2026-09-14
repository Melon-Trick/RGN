# REG-002 — Contrôles des catalogues, 14 septembre 2026

Le [refus précédent](../ground-estimates-20260914/README.md) comparait deux
exécutables d'évitement identiques. Sur `bounded-wall-pressure-64`, les temps
de référence allaient de 47,294 à 162,569 ms ; leurs seules médianes ne
permettaient pas de caractériser cette variabilité. Ce refus reste archivé,
sans reclassification rétrospective ni changement de seuil.

## Changement

Le catalogue réutilise maintenant l'ordonnancement et le calcul de verdict du
moteur général. Chaque candidat est encadré par deux exécutions de la même
référence. Les rôles de référence alternent ; huit triplets et une chauffe
produisent **26 exécutions par catalogue, 52 pour les deux catalogues**.

Les comparaisons s'appliquent aux temps internes de chaque scénario, avec les
seuils existants de 10 % / 5 ms. Un contrôle instable produit `inconclusive` et
un code de sortie non nul, même pour un candidat plus rapide. Un candidat trop
lent reste refusé lorsque les contrôles sont stables. Les fonctions, paramètres,
empreintes déterministes et métriques restent vérifiés sur les trois rôles.

Les chauffes, mesures brutes, dispersions, empreintes des exécutables et
informations d'environnement sont retenues. Les refus de temps sont collectés
sur tous les catalogues, sans relance ; les erreurs de processus ou de résultat
interrompent toujours l'exécution. Aucun changement du C++ natif, des scènes,
des baselines ni du nombre de requêtes.

## Régressions du framework

Les tests pilotent le vrai point d'entrée Python avec les métriques natives
archivées et des chronomètres injectés. L'ancien runner accepte à tort les
contrôles instables et les modifications du résultat de contrôle, puisqu'il
n'exécute aucun contrôle. [Échecs avant correction](red.log.gz).

Les **36 tests du framework passent sous Windows et WSL**, y compris les
contrats CMake réels et les anciennes mutations. Les nouveaux cas couvrent
le bruit avec candidat plus rapide, un ralentissement malgré des binaires
identiques, une corruption fonctionnelle du contrôle, l'ordre/compte exact
des exécutions et la conservation des catalogues après un refus de temps.
[Windows](windows-tests.log.gz) · [WSL](wsl-tests.log.gz).

## Exécutions natives

Les **20 scénarios des deux catalogues passent**, avec **52 exécutions** selon
le protocole fixé avant lancement. Les contrôles de stabilité et les métriques
fonctionnelles sont conformes sur tous les scénarios. Pour le témoin
`bounded-wall-pressure-64`, les médianes sont **49,013748 / 49,473777 /
50,945669 ms** (référence / candidat / contrôle), avec une limite candidat de
54,013748 ms. Les pics restent dans les données ; cette série ne constitue
ni un gain de performance ni une preuve de disparition du bruit.
[Rapport natif complet](catalogs.json.gz).

![Temps internes du scénario et contrôle de référence](bounded-wall-pressure.png)

La **campagne globale reste refusée** : 87 tests fonctionnels passent sur
chaque version, mais un des 21 contrats de benchmark échoue, `ground-streaming`,
à **343,478 ms pour 320 ms**. Son exécutable conserve exactement le SHA-256 du
lot précédent (`96b9e15bdcdbf79eb6fdc5507c03408318e21764e97eda5340a9b788abba2759`).
La campagne s'arrête donc avant les 21 comparaisons contrôlées et les extensions.
Le catalogue ci-dessus a été exécuté séparément pour valider la modification
de son protocole ; il ne remplace pas cet arrêt et ne rend pas la campagne verte.
[Campagne refusée](regression.json.gz) · [Contrats](benchmark-contracts.xml.gz) ·
[Tests référence](functional-reference.xml.gz) · [Tests candidat](functional-candidate.xml.gz).

## Rejeu

La campagne emploie le profil `native-all`, la référence `cd3844e1` et le C++
candidat `175b6ae9`, avec le diff du runner identifié dans
[validation.json](validation.json). WSL Ubuntu ARM64, GCC 13.3, Release.
Tous les builds et tests terminent avant le chronométrage.

```sh
build/visual-venv/bin/python tools/test/run_native_regression.py \
  --policy tools/test/regression/profiles/native-all.json \
  --reference-build build/stream001-projection-reference-build \
  --candidate-build build/Linux/native-performance \
  --output /tmp/reg002-catalog-controls-full --jobs 2
```

Copier les rapports terminés vers le workspace dans la même session WSL.
Le protocole ne mesure pas directement l'ordonnancement du système ou la fréquence
CPU : **la cause système du bruit n'est pas établie**. Une campagne conforme
ne certifie pas la stabilité de toutes les machines. REG-002 reste ouverte ;
le contrôle interne du streaming reste une comparaison par paires.
