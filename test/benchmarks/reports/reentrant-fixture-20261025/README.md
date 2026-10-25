# Observateurs réentrants liés par référence

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `dc084f98`.
Une fixture, six diagnostics : trois dépendances directes et trois avis sur
les membres spéciaux de `OwnedCapture`, `Handler` et `CopyingFactory`.

Les trois types restent liés à un `Probe&`. Leur affectation est implicitement
supprimée ; leur construction depuis une rvalue reste possible par copie.
`OwnedCapture` conserve aussi son interface d'agrégat. La copie de la fabrique
et les destructions des deux observateurs déclenchent volontairement une
réentrée dans le registre. Ajouter un déplacement à la fabrique contournerait
sa copie observée. Les corps exécutables sont donc conservés exactement ;
chaque type porte la justification et une annotation locale du seul checker
de membres spéciaux. Aucune règle globale ni contrat de production ne change.

| Catégorie | Validation conservée |
| --- | --- |
| Contrats des observateurs | GCC et Clang, avant/après : trois types copiables et constructibles depuis rvalue, six affectations interdites, capture agrégée ; deux destructions de capture, deux de handler et deux copies de fabrique observées avec réentrée réussie. |
| Analyse stricte | Une recette passe toutes les règles Clang 22 racine. Retirer les trois annotations restitue exactement les trois diagnostics de membres spéciaux, sans autre erreur. Les six diagnostics originaux sont retenus. |
| Anciens consommateurs | Neuf cas par OS avant/après : 36 passages. Duplication/retrait action, transition et provider, batch, copie et libération gardent leurs sorties complètes et assertions. Les deux objets compilés sont identiques. |
| Mémoire | Neuf cas de la fixture instrumentée ASan/UBSan passent ; SDK lié non instrumenté. Les consommateurs complets `copy` et `release` passent Memcheck : dix allocations/libérations chacun, zéro erreur et aucun bloc vivant. Leur exécutable est figé par hash avant/après. |
| Frontières et stockage | Quatre bibliothèques SDK/C, 193 headers publics et trois fichiers de configuration inchangés. Preuves compactées ; retrait vérifié des copies terminées et sondes, sans nouvel arbre SDK. |

Les sondes testent les propriétés de ces providers privés de fixture, sur les
compilateurs/hôtes indiqués. Elles ne qualifient pas toute réentrance de chaque
extension hôte, ni un parcours physique global. Aucun nouvel événement,
propriétaire, mode, réglage, budget ou ABI n'est ajouté ; aucune amélioration
CPU/mémoire du moteur n'est revendiquée. FFM/publication reste dans son
périmètre daté, sans rejeu sur des bibliothèques de production identiques.

Le ZIP vérifié contient **102 fichiers**, **2 114 968 octets décompressés**,
pour **189 471 octets**. **4 079 741 octets Windows** et **4 438 972 octets
Linux logiques** sont retirés après comparaison, dont quatre scratchs `/tmp`
et cinq sondes reconstructibles. Les builds actuels restent réutilisés ;
aucune contraction du VHD WSL n'est déduite de ces retraits.

```text
python test/benchmarks/reports/reentrant-fixture-20261025/verify.py
python test/benchmarks/reports/reentrant-fixture-20261025/verify.py --check-source --check-build
```

**36/39 fixtures** de la base datée sont couvertes ; **trois restent ouvertes**.
La déclaration externe du test de géométrie de réservation reste à partager
entre ses deux unités ; ne pas rendre sa définition statique pour supprimer
le diagnostic. Préparation des vecteurs et observation de lease déplacée
restent aussi à qualifier. LINT-002 conserve ses autres portées et onze sources
non configurées. Suivi global inchangé : **120 validés / 102 ouverts**, onze
tickets actifs, sans nouveau scan global propre déduit.

[Preuves](evidence.zip) · [Qualification et reçus](qualification.json) ·
[Inventaire daté](../native-static-inventory-20261025/README.md).
