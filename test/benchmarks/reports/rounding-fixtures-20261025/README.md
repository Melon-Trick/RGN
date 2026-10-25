# Propriété des gardes d'arrondi de fixture

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `91f0fb39`.
Trois fixtures de la base conservée, neuf diagnostics : contrats de copie
manquants, imports directs et déclaration d'une entrée de test entre unités.
Un quatrième consommateur est revu avec leur header privé partagé.

Les trois gardes restent liés à leur portée de pile, sans copie ni déplacement.
`FloatingEnvironment` restaure l'environnement complet et `errno` ;
`RoundingScope` et `RoundingRestore` ne restaurent que le mode d'arrondi.
Ces garanties différentes ne sont pas fusionnées. Constructeurs, destructeurs,
calculs, seeds, assertions, tableaux et nombres de variantes restent inchangés.

Le diagnostic de liaison sur `spatialPressureContracts` ne justifie pas de le
rendre `static` : `cbs_occupancy_tests.cpp` l'appelle depuis une autre unité.
Sa déclaration appartient maintenant à
`native/tests/include/spatial_pressure_contract_tests.h`, incluse par les deux
propriétaires ; la déclaration recopiée du consommateur est retirée.
Le contrat précise appel synchrone, environnement supporté, restauration du
mode sur retour/dépilement et absence de publication de navigation.
Il ne promet aucune restauration des flags pour le garde d'arrondi seul.

| Catégorie | Validation |
| --- | --- |
| Propriété et déclaration | Trois gardes explicitement non copiables/non déplaçables ; corps numériques et destructeurs conservés ; liaison externe et appel inter-unités maintenus. Neuf diagnostics initiaux archivés. |
| Analyse stricte | Les quatre sources passent Clang-tidy 22 avec toutes les règles racine, sans nouvelle suppression. |
| Contrats historiques | Trois contrats natifs avant puis après, sous Windows et Linux : 12 passages, aucun refus ignoré, aucun test désactivé. Quatre modes d'arrondi, corps binaires, exceptions et callbacks des anciennes fixtures conservés. |
| Identités et frontières | Huit objets de test identiques octet par octet entre les builds frais avant/après ; quatre bibliothèques SDK/C identiques, 193 headers publics et trois fichiers de configuration inchangés. |

Les sorties numériques conservées incluent 3 344 variantes de flux ordonné
avec arrêts/exceptions, 200 112 comparaisons de gap/flags, 800 432 pas voisins,
150 000 modèles de segments, 18 régressions conjointes, 35 937 contacts/identités
et douze extrêmes. Les commandes et sorties brutes figurent dans l'archive.
Ce n'est pas une nouvelle qualification globale du solveur, du CPU ou de la
mémoire. FFM/publication n'est pas rejoué pour ces bibliothèques inchangées ;
la [qualification précédente](../fixture-dependencies-20261025/README.md) reste datée.

`evidence.zip` est publié puis relu par le propriétaire partagé
`tools/editor/campaign/evidence.py`. `qualification.json` conserve chaque hash,
source avant/après, recette, sélection, diagnostic et rapport JUnit.
Aucune copie de SDK/source tree ou archive binaire de référence n'est créée.
Les arbres configurés sont réutilisés et les copies de rapports terminés
sont retirées après vérification, avec reçu.
Les 62 fichiers de preuve occupent 183 820 octets compressés pour
2 093 734 octets décodés. La régénération CMake Linux sur le checkout Windows
monté a rendu le build après changement long : 668,85 s, puis 0,38 s pour
ses tests. Le même processus a été attendu, sans relance ni nouveau SDK ;
aucun gain de configuration n'est revendiqué par ce lot.
Les reçus compressés confirment ensuite le retrait de 3 996 894 octets Windows
et 921 893 octets Linux de copies terminées. Les SDK courants restent en place ;
ces octets logiques ne mesurent ni allocation NTFS ni contraction du VHD.

```sh
python test/benchmarks/reports/rounding-fixtures-20261025/verify.py --check-source --check-build
```

Il reste **13 fixtures de la base** et les portées globales déjà ouvertes :
sources non configurées, plateformes/headers système, analyse Java/Studio.
Aucun nouveau scan global propre, ticket ni case supplémentaire clos.
Remaining reste à **120 cochées / 102 ouvertes**, 11 tickets actifs.
