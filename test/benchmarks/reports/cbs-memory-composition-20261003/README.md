# ARCH-001 / PLAN-001 — composition mémoire CBS

`CbsSearchMemory` possède la composition RAII stable : ledger local,
propriétaire partagé, ressources d’admission puis mesure du pic. L’ordre de
destruction est inverse ; conteneurs de recherche et leases de sortie restent
vivants jusqu’au contrôle final et meurent avant ce propriétaire non copiable
et non mobile. Configuration et compatibilité des budgets sont validées par
l’orchestration avant construction. Le choix appelant/exécution/configuration,
les charges, refus et interdiction de reclaim sous verrou sont conservés.

Le mécanisme générique `PeakBudgetMemoryResource` appartient au **framework**
et implémente `std::pmr::memory_resource`. Il emprunte upstream, ledger et
compteur, mesure après allocation admise avant libération du stockage ancien,
conserve le pic après deallocation et ne mesure pas une allocation refusée.
Il ne possède aucun algorithme, registre d’allocations ou callback de domaine.
La composition CBS sélectionne ces mécanismes ; les consommateurs reçoivent
le port PMR et les ledgers nécessaires à leurs leases.

Préparation **14 → 11**, composition **3**, moteur commun **22**. Revue des
contrats, dépendances, durée de vie, verrou, callbacks, charges et publication,
étendue aux consommateurs du framework, domaines CBS, sortie, Engine,
C/Java et Studio. **A11 est intégré dans ce périmètre de préparation** ;
ARCH-001, son audit transversal et PLAN-001 restent ouverts.

## Cinq catégories — Linux x86_64 Clang 22 Release

1. **Framework 1/1 et CBS ciblé 10/10**, rejoués avec les sources finales.
   Croissance 16 → 64 octets, pic **80** pendant chevauchement ; refus de
   croissance conservant stockage/capacité/charge/pic, échec upstream,
   alignement 256, identité PMR et libération exacte. Quatre compositions
   sans/avec budget appelant/configuration/exécution, scratch et payload de
   sortie simultanés, refus local/partagé sans reclaim, propriétaire partagé
   retenu et annulation avec leases encore actifs. Trois unités clang-tidy
   strict propres ; conventions Java/RGN/IDE/diff vérifiées.
2. **CBS/Recast : 17/17**, contrats finis, mondes édités, deux sens et
   catalogues jusqu’à 128 participants, sous les anciens budgets.
3. **Coordination : 35/35**, Java FFM/Spotless/Javadoc et publication locale
   dans le même graphe Gradle. Aucun mode public ni ABI supplémentaire.
4. **Quatre catalogues Studio archivés**, tous réexécutés : **12/12** dans
   chaque sens ; deux refus à **24** et **1 000 000** contrôles, zéro arrivée.
   Catalogues, codes, compteurs, ressources et sécurité sont exactement égaux
   aux receipts Linux historiques. Les six tests de cartes du lot précédent
   ne sont pas présentés comme une nouvelle campagne de ce lot.
5. **Comparatif contrôlé : passed**, 41 métriques exactes sur 26 logs, huit
   alternances après warmup, contrôles référence bidirectionnels et seuils
   historiques **10 % / 5 ms** inchangés. Processus
   **1 315,89 → 1 306,83 ms** ; natif avec lancement
   **1 262,80 → 1 253,76 ms**, MAD **129,51 / 82,83 ms**.
   Mesure exécutée seule après rendu ; variabilité élevée, aucune accélération
   générale revendiquée. Le verdict du garde existant est conforme.

Les diagnostics initiaux sont conservés : destructeurs explicitement defaultés
pour les types non copiables, puis lecture des leases dans le test d’annulation.
Objet CBS, binaires catalogue/framework et bibliothèque C/Java sont identiques
avant/après déclaration des destructeurs. La dernière modification ne touche
que la fixture ; les dix tests sont rejoués, et les quatre identités finales
de production/framework sont vérifiées. Les campagnes 17/35 et Java couvrent
ainsi les mêmes binaires ; aucune compilation Java supplémentaire.

Référence **1e62934c**, source/objet/binaires conservés avant édition et
38 entrées modifiées identiques dans la copie WSL. Checkout de validation
c738208c, six sources finales LF hashées, producteurs, configuration et
rapports archivés. Le [rejeu global 400/400](../historical-replay-20261003/README.md)
sur b89937cf précède ces extractions ; aucune qualification globale actuelle.

Prochaine action : mesurer les postes du million de contrôles des deux cas
Volume à 24, puis renforcer les bornes/sélection à objectif et quotas constants.
Les refus ne prouvent pas l’impossibilité physique. Ground, GPU, autres limites
de PLAN-001 et écarts anciens Windows ARM64 restent ouverts.

![Trajectoires natives et refus après composition mémoire](catalog-replay.png)

Image inspectée, échelles communes. Rond : départ ; étoile : dernier point.
Vert : arrivé ; orange : attente ; rouge : échec ; gris : terrain d’origine.
L’immobilité sûre après refus ne constitue pas une progression.

`evidence.zip` : **160 entrées**, **4 166 115 octets**,
SHA-256 `bfa0fc55bc27a913c04a8628d52c064ed4baea7e4520ca60d8ce8133a90f25b7`.
CRC, tailles, hashes et contenu relus ; périmètre borné.
