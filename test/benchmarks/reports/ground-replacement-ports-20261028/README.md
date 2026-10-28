# Publication Ground monolithique : parité C et Java

ARCH-001 / KIN-001 / REG-002, base `103b86d4`, 28 octobre 2026.
Windows et Linux : six contrats C/ABI et le main Java sélectionné passent.
Le port ABI 1.140 expose l’opération C++
existante ; aucune implémentation du maillage ou de l'invalidation n'est ajoutée.

## Propriétaires et compatibilité

`engine_replace_ground` est ajouté après le préfixe 1.139 complet. Sur les deux
ABI 64 bits ciblées, l'ancien préfixe fait 4 632 octets ; l'entrée est à 4 632
et la table complète à 4 640. Les layouts avant/après sont conservés. Le canari
C demande l'ancien préfixe et vérifie les octets au-delà, puis appelle la nouvelle
entrée complète. Ancien consommateur, layout 1.7 et catalogue d'exports restent
sélectionnés. Le catalogue ajoute exactement un symbole ; aucun export retiré.

Le wrapper C et les méthodes Java partagent chacun les conversions de création
et de remplacement. Les codecs et les allocations confinées gardent leur rôle ;
Engine possède seul la préparation, la publication et la notification du monde.
L'intention/configuration est transmise ; le candidat reste le provider natif
privé, le certificat conserve la source, et l'admission reste atomique dans Engine.
L'autorité physique n'est ni transférée ni renouvelée par le transport.

Java expose l'opération avancée et la façade de configuration, avec refus d'un
objet de région appartenant à un autre Engine. Le binding exige ABI 1.140 avant
de lier cette entrée ; les anciens clients C gardent leurs préfixes. Les triangles
sont consommés synchroniquement ; la conversion reste O(T) en temps et mémoire
temporaire, sans qualification du budget mémoire transversal de PUB-001.

## Cinq catégories directes

Chaque port varie trois échelles, deux translations et deux orientations :
12 variantes par catégorie, soit 60 validations par port/OS.

1. Remplacer réellement deux triangles par quatre, puis revenir à deux ; handle stable.
2. Quota de triangles insuffisant : refus typé et ancien provider exploitable.
3. Bornes logiques modifiées : refus sans publication.
4. Région Ground stream : refus de capacité monolithique sans changer son type.
5. Handle retiré/périmé, plus appartenance étrangère vérifiée en Java.

C contrôle les octets de sortie sur refus, y compris le padding via des canaris
observés par `unsigned char`. Il utilise la fonction exportée et la table de
fonctions. Java utilise ses façades publiques et le codec natif ; aucun test
n'accède à une implémentation C++ privée. Les 120 résultats historiques de saut
par port/OS restent sélectionnés comme consommateurs directs de la création partagée.

![Catégories vérifiées à travers les ports publics](metrics.png)

Les colonnes comptent les variantes passantes après les assertions natives ou
FFM. Les refus attendus sont des passages du contrat, sans chemin publié.

## Validation et limites

Windows et Linux : six contrats C/ABI et le seul main Java sélectionné passent, y compris
le layout Java complet. Le test nouveau échoue à compiler contre le header 1.139
pour le prototype et l'entrée manquants. Le premier essai de compilation sans
le PATH MinGW requis et le refus de cache Gradle du sandbox sont conservés.
La relance utilise les mêmes builds/caches, avec leurs outils existants.

Le premier contrôle d'exports refuse le symbole ajouté au binaire mais absent
du catalogue ; le catalogue est corrigé sans modifier le garde. Le canari est
exprimé par octets bornés, sans dépendance aux API Annex K optionnelles. La
réexportation publique des identités C est explicite. Cinq revues strictes passent.
Deux constats cognitifs hérités restent refusés à l'identique de leur base :
`rgn_navigation_engine_build_ground_lod` 33 et sonde de layout `main` 29, seuil 25.
Aucune règle ni plafond relevé. Compilation du transport sans Ground passante ;
le runtime Ground désactivé n'est pas qualifié par cette vérification de syntaxe.

Memcheck du seul nouveau consommateur C : 18 986 allocations/libérations,
zéro erreur ni octet restant, sans suppression. Les archives `librgn_native.a`
complètes restent identiques par OS ; aucune modification des algorithmes natifs
et aucune qualification CPU globale déduite. Le répertoire de compilation est
réutilisé ; la régénération explique l'essentiel des 733,40 s du build Linux.

```sh
python tools/test/development.py --scope ground-replacement-ports --build build/Windows/editor --jobs 2 --path native/src/ffi/engine/native_api_engine_regions.cpp --path native/src/ffi/abi/native_api_dispatch.cpp --path native/include/rgn/native_api.h --path native/abi/native_api_1.exports --path native/tests/c_api_ground_replacement_tests.c --path native/tests/java_abi_layout.cpp --path native/tests/CMakeLists.txt --path tools/test/development.json
python test/benchmarks/reports/ground-replacement-ports-20261028/verify.py --check-source
```

Les appels Gradle retenus utilisent uniquement `nativeTest` avec
`-PnativeTestMain=fr.vriege.rgn.JavaGroundReplacementTest`, la bibliothèque et
la sonde de l'OS ; sorties/cache sous le build de l'OS. Le main appelle le
contrat de layout et le parcours historique direct, jamais la suite globale.
La régression est aussi enregistrée dans le bloc Ground de la suite permanente ;
seul le main ciblé est rejoué après ce raccordement.
Rapports WSL copiés après fermeture des writers, dans le même appel WSL.

Ce lot ferme l'absence de la primitive de remplacement dans C/Java. Il ne qualifie
pas encore leurs matrices composées de 144 publications et 240 notifications
terminales par adaptateur. Les porter au lot suivant, puis poursuivre mutations
physiques, autres corps/modèles et Studio. 127/222 cases cochées, 95 ouvertes,
11 tickets actifs ; aucune clôture composite ou qualification universelle.
