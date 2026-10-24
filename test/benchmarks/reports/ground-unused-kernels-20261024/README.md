# Retrait des kernels Ground privés sans consommateur

Qualification ciblée du **24 octobre 2026**, référence complète `d2030cbff1ef7fbab2d5d4f45381b899a661929b`.
**ARCH-001 / LINT-002 restent ouverts.** Ce lot retire du code inutile ; il ne résout
aucun des neuf grands refus Ground et ne change aucun mode, budget ou défaut.

## Périmètre et contrat

La découverte des symboles, déclarations, CMake, CI, outils, documentation et tests
ne trouve aucun consommateur des anciens marquages boîte/cylindre/polygone,
offset, filtre médian et pipeline `HeightfieldLayerSet`. Les seules occurrences
actives étaient leurs déclarations/définitions et leur propre cycle de vie.
Les en-têtes concernés sont privés, absents de l’installation SDK publique.
Les rapports historiques et clones/builds de validation ne constituent pas des
consommateurs de production ; ils sont conservés. La commande et ses exclusions
sont dans `discovery.json`, ses 61 lignes dans `discovery.log`.

Deux anciennes unités sont supprimées. Le sélecteur d’érosion vivant est déplacé
vers `ground_builder_erosion.cpp` ; son corps, son kernel partagé et sa notice
zlib restent conservés. Le reste de `ground_builder.cpp` est identique après
retrait du cycle de vie sans consommateur. **1 285 lignes physiques nettes retirées**
sur les quatre sources/en-têtes privés remplacés, commentaires compris.
La partition publique `layers` est une autre opération : elle appelle toujours
`BuildLayerRegions` derrière son contrat de partition, sans changement.
Le simulateur optionnel `native/tools` et sa CI soak restent en place.

Les cinq contrats s’appliquent aux propriétaires existants : intention figée et
configuration partagée ; préparation de candidats privés ; certification et
admission du provider inchangées ; aucune modification de l’autorité d’exécution.
Aucun nouveau chemin concurrent, mode ou service global n’est créé. L’érosion
reste le calcul pur partagé sous son contrat statique de représentation.
Les cinq noms de timers exclusivement inutilisés sont retirés, avec ancres
numériques pour conserver les identifiants survivants et la capacité du contexte.
Les littéraux de ces ancres sont des identités diagnostiques, pas des réglages métier.

## Cinq catégories de validation

| Catégorie | Preuve retenue | Résultat borné |
| --- | --- | --- |
| Découverte et sources | Recherche des consommateurs, snapshots avant/après, corps d’érosion et licence, reste du lifecycle, CMake et garde de taille | Aucun symbole retiré restant dans les sources vivantes ; partition publique conservée ; une exception de taille obsolète retirée |
| Contrats et représentations | Sondes avant/après Windows/Linux ; en-têtes publics et schéma ; symboles définis des archives SDK complètes | 24 identifiants/capacité de timers et dix tailles privées identiques par OS ; aucun delta public/schéma ; exactement 12 symboles privés retirés, aucun ajouté |
| Consommateurs natifs | `tools/test/development.py`, arbres configurés Windows/Linux, 15 contrats par OS | Érosion/configuration/propriété/partitions, régions dungeon/nav_test/undulating, contours, publication/refus, streaming/actions et build Studio passent ; gardes de configuration conservés |
| Ports et outil optionnel | C/Java, Gradle `check nativeTest build verifyPublication` dans un seul graphe par OS, cinq contrats de ports ; build puis smoke du simulateur | FFM/publication locale passent ; simulateur 1/3/16 agents, 5/7/12 pas, seed42 : trois passages par OS ; ce n’est pas le soak CI 1000/500 |
| Revue et mémoire | Deux unités Clang strictes, format du fichier neuf entier ; Memcheck érosion et configuration contre le SDK complet | Zéro diagnostic sur les deux unités ; 9 704 + 2 854 allocations/libérations, zéro erreur/fuite ; aucun allocateur/ownership neuf |

Les six reçus `development` conservent les commandes, sorties et listes de tests.
Le retour optionnel répète `ground` : il n’ajoute pas un 21e contrat distinct.
Aucune régression utile n’est supprimée. Aucun dossier/package nouvellement vide
n’est laissé par ce retrait ; le sous-package de build reste actif.

## Empreinte mesurée et limites

| Archive Release | Avant (octets) | Après (octets) | Sections `.text*` retirées |
| --- | ---: | ---: | ---: |
| Windows GCC13 | 19 927 528 | 19 906 286 | 12 592 octets |
| Linux GCC13 | 20 069 998 | 20 044 414 | 12 609 octets |

Ces tailles décrivent les archives et la somme des sections de code de leurs
membres, pas la mémoire d’un processus ni la taille d’un exécutable final.
**Aucun gain CPU, allocation ou navigation n’est revendiqué.** La relocation
change naturellement fichier/ligne des assertions du sélecteur ; pas de promesse
d’identité binaire globale. Il n’y a ni nouvel algorithme ni changement de coût
asymptotique : les commentaires de complexité du kernel restent en place.
Les contrats de corpus locaux sont rejoués ; la campagne complète de 208 paires,
les 21 benchmarks et les visuels du [lot de configuration](../ground-build-configuration-20261024/README.md)
restent des preuves datées de ce lot précédent, sans prétendre les avoir rejoués ici.
Pas de nouveau flamegraph ni qualification GUI/soak générale sur ce retrait.

Sept candidats de duplication dont une occurrence appartenait au fichier
supprimé sont retirés du registre ; les autres entrées, leurs décisions/rationales
et la date d’origine restent strictement identiques. Ce rapprochement ne remplace
pas un nouveau scan global. Les tests Python de l’outil ont refusé de démarrer
sur les deux interpréteurs faute de `tree_sitter` ; sorties conservées, aucun
passage revendiqué. Les invariants JSON de ce changement sont vérifiés séparément.
Les anciens constats des corps supprimés disparaissent avec ces corps, sans
masquer de diagnostics des algorithmes actifs ni recalculer le relevé global.

Restent à auditer : conversions adaptées, capacités compactes (spans24 bits,
coordonnées16 bits), unités d’échantillonnage et autres constats C++/parité.
`remaining` reste à **120 cases cochées / 102 ouvertes**, avec **11 tickets actifs**.

## Vérification des preuves

`evidence.zip` contient commandes, logs, snapshots et sondes ; les binaires de
référence ne sont pas embarqués. `qualification.json` donne leurs hashes, le
manifeste SHA-256 de chaque pièce et les limites de qualification.

```powershell
python test/benchmarks/reports/ground-unused-kernels-20261024/verify.py
python test/benchmarks/reports/ground-unused-kernels-20261024/verify.py --check-source
```

La seconde commande vérifie aussi les neuf sources/configurations vivantes
figées pour ce lot. Elle peut légitimement refuser après un correctif futur ; la
première vérifie la qualification historique retenue sans lire le checkout.
