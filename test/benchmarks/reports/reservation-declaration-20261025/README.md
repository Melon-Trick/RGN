# Déclaration partagée des tests de géométrie de réservation

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `b2baecb2`.
Une entrée de l'inventaire daté et ses **cinq diagnostics** sont qualifiés.

`reservationWaitGeometryTests` est défini dans une unité et appelé par
`reservation_execution_tests.cpp`, tous deux liés par la cible CMake existante
`rgn.reservation-execution`. Son linkage externe est nécessaire. La déclaration
manuscrite du consommateur rejoint un header privé de tests, inclus aussi par
la définition ; sa signature et son nom restent inchangés. Le header décrit
l'appel synchrone, les plans/contrôleurs privés et l'échec par exception.
Les trois headers propriétaires directs de profil, géométrie et chemin sont
ajoutés à la définition. Aucun corps de test, assertion ou règle globale ne change.

| Catégorie | Validation conservée |
| --- | --- |
| Contrat et consommateurs | Déclaration unique partagée entre les deux unités découvertes ; CMake garde la même composition. Aucun service de production, événement, propriétaire de mouvement ou API publique supplémentaire. |
| Analyse stricte | Deux recettes passent toutes les règles Clang 22 racine. Retirer le header de la définition restitue exactement le diagnostic de linkage interne ; aucune suppression ajoutée. Les cinq diagnostics originaux restent archivés. |
| Rejeu historique | Un contrat avant/après par OS : quatre passages. Chaque run conserve 72 variantes de géométrie, 153 pas de planning physique et 153 pas de vol réservé. Les 153 lignes CSV par OS sont identiques avant/après hors seule colonne `update_us`, conservée dans les preuves sans verdict CPU. |
| Frontière de compilation | GCC et Clang compilent le header isolé inclus deux fois et vérifient la signature `void(*)()`. Transformer la définition en `static` est refusé par chacun : la déclaration partagée impose le contrat inter-unités. |
| Identités et stockage | Quatre objets de test et quatre bibliothèques SDK/C identiques ; 193 headers publics et trois fichiers de configuration inchangés. Preuves compactées et doublons terminés retirés, builds existants réutilisés. |

L'ajout du header déclenche une régénération CMake : build Windows 37,24 s,
Linux 641,94 s, dont configuration 428,4 s et génération 11,2 s sous Linux.
Les tests eux-mêmes passent en 0,88/0,94 s. Les deux arbres configurés sont
réutilisés sans copie du SDK ni relance du build en cours. Ces durées décrivent
le feedback de développement, sans prétendre mesurer une performance de navigation.
L'amélioration des E/S de régénération sur le checkout Windows/WSL n'est pas
livrée par cette extraction de déclaration.

Aucun nouveau passage ASan, Memcheck, Java FFM ou campagne Studio globale n'est
déduit : les corps et binaires concernés sont identiques. Ce lot ne ferme pas
les contrats de mouvement ou de coordination globaux.

Le ZIP vérifié contient **78 fichiers**, **2 164 758 octets décompressés**,
pour **208 159 octets**. Les retraits vérifiés couvrent **4 157 200 octets
Windows** et **945 169 octets Linux logiques**, dont quatre scratchs `/tmp`.
SDK, sources courantes et builds restent conservés ; aucune contraction du VHD
WSL n'est déduite. Le contrôle IDE confirme la seule racine Git principale.

```text
python test/benchmarks/reports/reservation-declaration-20261025/verify.py
python test/benchmarks/reports/reservation-declaration-20261025/verify.py --check-source --check-build
```

**37/39 fixtures** de la base datée sont couvertes par leurs lots ; **deux restent
ouvertes** : préparation des vecteurs de connectivité, puis fixture stationnaire
et observation de lease déplacée. Les onze sources hors base principale restent
des consommateurs SDK séparés et Lab/benchmark optionnels, avec des propriétaires
CMake identifiés ; leur absence du scan ne prouve pas du code mort. Elles et
les autres portées restent à qualifier, sans nouveau scan global propre déduit.
Suivi global : **120 validés / 102 ouverts**, onze tickets actifs.

[Preuves](evidence.zip) · [Qualification et reçus](qualification.json) ·
[Inventaire daté](../native-static-inventory-20261025/README.md).
