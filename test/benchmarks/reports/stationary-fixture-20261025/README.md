# Entrées stationnaires et état garanti d'une réservation déplacée

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `7dd18787`.
La dernière fixture de la base datée et ses **deux diagnostics** sont qualifiés.
**39/39 fixtures** et les 26 sources de production de cette base sont désormais
couvertes par leurs lots ciblés ; cela ne remplace pas un nouvel inventaire global.

Le vecteur d'obstacles réserve sa taille déjà connue avant admission du graphe.
Sa construction reste O(n) en temps amorti et stockage retenu, O(1) auxiliaire
hors vecteur/allocateur ; les coûts d'allocation/réclamation et ceux des appels
ultérieurs sont exclus. La réservation retire des croissances/copies sans gain
asymptotique. Les valeurs, rayons et ordres restent identiques.

L'observation `source.sourceStorage.bytes() == 0` après déplacement est conservée.
Le constructeur de déplacement natif de `Reservation` remet ce compteur à zéro
par `std::exchange`; le déplacement par défaut de `OwnedStationaryGroundPath`
utilise ce contrat. L'annotation locale ne concerne que cette observation,
sans autoriser la lecture des autres champs déplacés ni supprimer l'assertion.
Les deux headers du contrat sont conservés dans l'archive ; aucun fichier de
production, défaut, budget, API/ABI ou règle globale ne change.

| Catégorie | Validation conservée |
| --- | --- |
| Contrats et sources | Seul le `reserve` change du code exécutable de fixture ; assertions, données, poses, oracles et limites identiques. L'annotation documente le getter de lease explicitement garanti, sans retirer l'observation. |
| Analyse stricte | Une recette réelle passe toutes les règles Clang 22 racine. Retirer réservation et annotation restitue exactement les deux diagnostics originaux ; filtre et règles inchangés. |
| Anciens consommateurs | Un contrat avant/après par OS : quatre passages. Sorties identiques :288 cordes directes,18 cols,288 routes/288 refus d'extrémités,72 passages étroits,216 détours, puis contrôles d'ownership/refus. Aucun refus arrondi n'est converti en succès. |
| Valeurs et mémoire | GCC/Clang :192 fragments de préparation extraits des sources, tous les champs de corps identiques bit à bit,480→192 allocations des seuls vecteurs d'entrée par compilateur. Les trois stratégies de routage restent couvertes par les576 cas natifs d'extrémité ; la préparation est indépendante du choix de stratégie. Quatre variantes de lease par compilateur sous UBSan vérifient construction, affectation, remplacement et libération sans double remboursement. Fixture ASan/UBSan passante, SDK lié non instrumenté ; consommateur complet Memcheck :56 603 allocations/libérations,zéro erreur/bloc vivant,exécutable figé par hash. |
| Frontières et stockage | Quatre bibliothèques SDK/C,193 headers publics et trois fichiers de configuration identiques. Deux objets de fixture changent ; aucune identité de ces objets ni baisse du heap du moteur n'est revendiquée. Preuves compactées et copies terminées retirées. |

Deux essais de harnais restent conservés et exclus des passages : le premier
plaçait le header copié hors du filtre natif et n'observait que l'avis de move ;
le second retrouvait les deux avis mais rejetait un avertissement de retour
causé par le renommage d'un `main` inutilisé. Le contrôle final conserve le
périmètre `native/tests` dans son scratch et inclut le préfixe source avant
`main`, avec le chemin du header réel. GCC/Clang compilent les sondes finales
sans avertissement. Le binaire du deuxième essai n'a pas été exécuté ; son
identité et ses entrées sont conservées, ses copies reconstructibles retirées.
Le vrai point d'entrée natif et ses assertions restent inchangés.

Le gain mesuré porte uniquement sur la préparation de fixture ; aucune
amélioration CPU/RSS/navigation ni qualification universelle de la physique
hôte n'est déduite. FFM/publication et campagnes Studio/Recast inchangées ne
sont pas rejouées sur le même SDK. Les neuf grands refus Ground restent ouverts.

L'archive vérifiée contient **109 fichiers**, **2 328 309 octets décompressés**,
pour **265 094 octets**. Retraits vérifiés : **4 439 023 octets Windows** et
**4 732 164 octets Linux logiques**, dont six scratchs `/tmp` et six exécutables
de sondes connus. Builds et SDK actuels conservés, aucune nouvelle copie SDK
ni contraction du VHD WSL revendiquée.

```text
python test/benchmarks/reports/stationary-fixture-20261025/verify.py
python test/benchmarks/reports/stationary-fixture-20261025/verify.py --check-source --check-build
```

Prochaine action : actualiser le véritable inventaire configuré, puis qualifier
les onze consommateurs SDK/Lab/benchmark hors base principale avec leurs
propriétaires CMake. Windows, headers système, Vulkan complet et portées
Studio/Java restent distincts. LINT-002/ARCH-001 restent ouverts ; **120 validés /
102 ouverts**, onze tickets actifs, aucune case globale close par ce lot.

[Preuves](evidence.zip) · [Qualification et reçus](qualification.json) ·
[Inventaire daté](../native-static-inventory-20261025/README.md).
