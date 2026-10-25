# Reprises incrémentales et stockage

Sous ARCH-001/REG-002, le 25 octobre 2026, le runner de développement utilise
les exécutables `CMAKE_COMMAND` et `CMAKE_CTEST_COMMAND` du build existant.
Il conserve leur chemin exact, refuse un outil/une entrée manquante avant build
et respecte chaque remplacement explicite. Aucun fallback PATH implicite,
nettoyage ou retry automatique après échec n'est ajouté.

Le diagnostic conservé du [lot Lab](../lab-validation-20261025/README.md)
attribuait une reconstruction de 575 tâches au changement d'installation CMake
et d'alias du compilateur. Le runner sélectionnait encore ses outils depuis le
PATH. Le correctif évite ce choix implicite ; il ne promet pas qu'un changement
réel de source, d'options ou d'outillage ne reconstruira jamais le SDK.

Cinq catégories de régression couvrent les chemins/alias du cache, les overrides
indépendants, les outils/entrées absents, l'arrêt sur échec de compilation et la
reprise manuelle après échec de test. Les tests courants reproduisent sept
assertions rouges avec le runner original, puis les treize tests ciblés passent.
La suite outils passe sous Windows : **209 passages/4 skips sur 213 tests** ;
sous Linux : **210 passages/3 skips sur 213**. Les skips restent explicites.

Une véritable fixture CMake/Ninja sans compilateur rejoue un refus CTest, puis
une reprise manuelle sur chaque OS : même commande incrémentale, même hash et
même date de l'artefact et du cache, un contrat final passant, zéro copie SDK.
Les commandes, sources et sorties sont dans `evidence.zip`. La première suite
Windows avait quinze refus liés à Ninja absent du PATH des fixtures ; son log
reste conservé. Le rejeu expose le Ninja déjà installé, sans recréer d'outillage.
Un premier lancement ciblé refusé par le répertoire temporaire sandbox reste
également conservé ; les validations suivantes utilisent le scratch du checkout.

Les comparaisons de benchmarks terminées sont retirées après vérification :
**19 507 008 octets Windows** (20 ELF de référence copiés) et **19 594 025 octets
Linux** (90 fichiers du scratch fermé). Recettes de lien, hashes, résultats et
logs sont archivés dans `benchmark-metadata.zip` et relus avant retrait.
Les SDK courants, le SDK de référence et les exécutables Lab nécessaires au
correctif de navigation encore ouvert restent conservés. La mesure benchmark
est seulement une justification de rétention, sans nouvelle qualification de
navigation dans ce lot. Le faux 21e lancement avec argument CMake singulier est
exclu ; la commande enregistrée `--link-publication` a été rejouée correctement.

Le relevé avant ce retrait donne **21,485 Go logiques dans build**, liens non
suivis. Les octets Linux ne sont pas présentés comme un gain d'espace Windows
ou une contraction du VHD. Les archives présentes totalisent environ 130 ko.
Les miroirs de ce retour outils sont également retirés après comparaison avec
les archives : 446 606 octets Windows et 30 244 octets Linux supplémentaires.

```text
python test/benchmarks/reports/storage-build-toolchain-20261025/verify.py
python test/benchmarks/reports/storage-build-toolchain-20261025/verify.py --check-source
```

Le premier contrôle reste historique ; le second compare aussi les quatre
sources/outils documentés, en tolérant uniquement la conversion CRLF/LF de Git
pour ces textes. Les hashes des archives, binaires et fichiers retirés restent
exacts. Ce lot ne qualifie pas le comportement C++/Java/Studio,
tous les wrappers de campagne ni les writers persistants du produit.
ARCH-001 et REG-002 restent ouverts.
