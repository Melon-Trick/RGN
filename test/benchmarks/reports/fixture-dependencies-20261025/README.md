# Dépendances directes des fixtures natives

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `787abee9`.
Les 23 fixtures dont les diagnostics de la base `c42ccf5b` portent uniquement
sur les imports sont qualifiées : **47 diagnostics**, 27 imports propriétaires
ajoutés et 13 imports inutilisés retirés. Aucun corps, assertion, seed,
paramètre, scénario, callback ou contrat de copie/déplacement n'est modifié.
Les fichiers avant changement correspondent à la base conservée après
normalisation explicite CRLF/LF ; leurs octets d'origine restent archivés.

| Catégorie | Preuve conservée |
| --- | --- |
| Contrats des fixtures | Les 23 paires avant/après conservent toutes les lignes hors directives d'import. Les 47 diagnostics originaux sont reliés à leurs journaux bruts. Les propriétaires des types/constants sont importés directement, sans nouvel umbrella ou service. |
| Analyse stricte | Les 23 recettes configurées passent Clang-tidy 22, avec la politique racine complète, avertissements fatals et aucune suppression ajoutée. |
| Consommateurs | 39 contrats CTest par OS, puis Gradle `check`, `nativeTest` et publication vérifiée par OS, dans les arbres configurés conservés. Les tests de réentrance, rollback/allocation, C ABI, suivi, trajectoires, topologie et masques restent actifs. |
| Frontières de production | Les deux archives natives et les bibliothèques C conservées gardent leurs hashes ; 193 headers publics et trois fichiers de configuration inchangés. La DLL Windows est comparée à son instantané qualifié du lot précédent, explicitement identifié. |

La sélection locale de validation est dérivée des 23 propriétaires CMake et
de leurs 31 contrats inscrits, puis composée avec `bindings` par
`tools/test/development.py` : **39 contrats distincts**. Elle ne change pas
le catalogue public/permanent du runner. Un binaire de test peut changer par
ses imports ou positions de source ; aucune identité de tous les tests n'est
revendiquée. Aucun algorithme ou code SDK ne change : pas de nouveau benchmark,
profil CPU, image ou campagne mémoire globale annoncé par ce lot.

Les erreurs de préparation sont conservées séparément des succès : compilation
Windows initiale sans le PATH MinGW nécessaire ; préfixe de test local ajouté
deux fois ; refus du sandbox sur le verrou Gradle. Le préflight Linux utilisant
la politique au préfixe erroné est arrêté avant compilation, puis remplacé par
le lanceur déjà éprouvé qui utilise Git hôte et exclut l'édition utilisateur
du contrôle whitespace. Les refus ne sont pas comptés comme passages.
Les validations finales utilisent les mêmes sources figées et les mêmes builds.

`qualification.json` relie tous les membres de `evidence.zip` à leurs hashes :
sources avant/après, règles/sélections, commandes, journaux originaux/stricts,
rapports CTest/JUnit et Gradle, ainsi que les scripts de préparation.
L'archive est produite et relue par le propriétaire partagé
`tools/editor/campaign/evidence.py`. Les duplications de rapports terminés sont
retirées après vérification, avec reçu ; aucun nouveau SDK, clone de sources
ou archive binaire de référence n'est créé. Les arbres CMake et caches Gradle
courants sont réutilisés après les refus.
Les 146 fichiers de preuve, soit 3 262 782 octets décodés, occupent
423 732 octets dans le ZIP vérifié. Les reçus `retirement-*.json.xz`
confirment le retrait de **5 796 911 octets Windows** et **576 660 octets Linux**
de copies terminées. Aucun gain alloué NTFS ni contraction du VHD n'est déduit.

```sh
python test/benchmarks/reports/fixture-dependencies-20261025/verify.py --check-source --check-build
```

Le vérificateur refait les contrôles d'import/corps, relit les journaux et les
78 cas JUnit, vérifie les tâches FFM/publication et les frontières de production.
Il n'extrait aucun SDK. Les résultats restent limités à ce lot : **16 fixtures
de la base restent à qualifier**, notamment entrées enum inconnues, seeds
déterministes, allocations injectées et observateurs de cycle de vie.
Les 11 sources non configurées, autres plateformes/headers, Java/Studio statiques
et dettes globales restent ouverts ; ce n'est pas un nouvel inventaire global.
Remaining reste à **120 cochées / 102 ouvertes**, avec 11 tickets actifs.
