# Cinq consommateurs du SDK installé qualifiés

Lot LINT-002/ARCH-001 du 25 octobre 2026, source `bd168402`. Les cinq sources
hors de la base principale appartenant aux deux projets CMake de consommateurs
passent : **cinq recettes strictes Linux, zéro diagnostic**, et **quatre parcours
fonctionnels par OS**, sous Windows et Linux. Trois sources sont C++, deux sont C.
Aucun code de production, fixture, règle d'analyse, défaut, budget ou ABI n'est
modifié. Les six sources optionnelles Lab/benchmark restent à qualifier.

Les projets réels sont `native/tests/cmake/sdk_consumer` et
`native/tests/consumer`. Ils résolvent `find_package(RGN CONFIG REQUIRED)` depuis
le package installé ; le mode d'intégration par `RGN_NATIVE_SOURCE_DIR` n'est
pas utilisé. Leurs dix recettes, cinq par OS, n'importent que l'include public
installé, sans racine `native/include` ou `native/internal` de développement.
Les règles d'installation sont activées dans les deux caches locaux existants,
sans changer leur défaut dans les sources. Aucun nouvel arbre source SDK ni
nouvelle compilation du moteur : seules les cinq unités consommatrices par OS
sont compilées et liées aux bibliothèques courantes déjà qualifiées.

| Catégorie | Preuve conservée |
| --- | --- |
| Package public | 193 headers installés par OS, identiques aux sources ; exports CMake, notices et empreintes de chaque fichier installé conservés. |
| Consommateurs C++ | Deux tests CTest par OS : Engine/actions et headers World restreints ; aucun test ignoré ou désactivé. |
| C et plugin | Deux exécutions directes par OS : requête de l'ABI C courante et parcours C++ chargeant réellement le module plugin C. Le plugin n'est pas compté comme un cinquième parcours indépendant. |
| Analyse stricte | Les cinq recettes Linux réelles passent avec Clang22 et la configuration racine inchangée, sans override des erreurs. Journaux et base de compilation conservés. |
| Identité et réutilisation | Quatre bibliothèques SDK/C et cinq sources inchangées ; seconde demande de build de chaque projet : `ninja: no work to do`, cinq objets et cinq produits consommateurs identiques par OS. Les trois probes de compilateur Windows sont également conservées dans le relevé. |

Le périmètre statique reste celui des sources consommatrices Linux. Les includes
des cibles CMake importées gardent leur classification système et la règle
`SystemHeaders: false` n'est pas modifiée : ce lot ne qualifie pas l'intérieur
de tous les headers installés. L'[inventaire précédent](../native-static-refresh-20261025/README.md)
reste daté : 814 sources/843 recettes. Ses empreintes de sources sont revérifiées,
sans nouvelle campagne globale. Windows statique, headers système, Studio/Java,
Vulkan complet et les six sources optionnelles restent ouverts. Aucun résultat
global de navigation, architecture, mémoire ou performance n'est déduit.

La configuration Linux existante prend 744,77 s au mur avant l'installation ;
le journal CMake distingue 536,4 s de configuration et 15,5 s de génération.
Ce coût sur le checkout partagé ne mesure pas le temps CPU du moteur.
Le même processus est suivi jusqu'à terminaison ; aucune relance concurrente.

Les packages réutilisables occupent **38 050 289 octets réguliers Windows** et
**33 829 479 Linux**, chacun à un chemin fixe `installed-sdk` sous son build
courant. Les deux alias symboliques de bibliothèque Linux sont exclus de ces
sommes. Les deux petits builds consommateurs par hôte restent réutilisables.
L'archive vérifiée contient 54 fichiers, 246 119 octets décompressés pour
70 647 octets. Les miroirs fermés sont retirés après comparaison intégrale :
441 935 octets Windows et 98 752 octets Linux logiques. Aucun retrait des builds
courants, références ou sources ; aucune réduction NTFS/VHD revendiquée.

Le premier retrait Linux s'arrête avant suppression : le nettoyage parallèle
du miroir Windows a retiré la métadonnée qu'il voulait lire. Le producteur
initial reste dans l'archive. La [reprise](retirement-recovery.py) lit directement
la métadonnée de cette archive vérifiée et termine le retrait, sans reconstruction
de SDK ou de logs ; refus initial et résolution figurent dans la qualification.

```text
python test/benchmarks/reports/sdk-consumer-qualification-20261025/verify.py
python test/benchmarks/reports/sdk-consumer-qualification-20261025/verify.py --check-source --check-build
```

Le second mode exige les sources et fichiers réguliers des builds/installations
de ce lot. Les commandes CMake, compilateurs, chemins et producteurs exacts sont
dans l'archive. Une reprise réutilise ces mêmes builds ; ne pas créer une copie
du SDK par tentative. [Cycle de vie du stockage](../../../../docs/storage_lifecycle.md).
LINT-002/ARCH-001 restent ouverts ; **120 validés / 102 ouverts**, onze tickets
actifs, aucun clos par ce lot. Prochaine action : les six sources Lab/benchmark
avec leurs vrais propriétaires CMake.

[Qualification](qualification.json) · [Preuves](evidence.zip) ·
[Retraits Windows](retirement-windows.json) · [Retrait Linux](retirement-linux.json).
