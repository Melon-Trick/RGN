# Préparation des entrées du contrat de stockage de connectivité

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `2d35a897`.
Une fixture et **onze diagnostics** de l'inventaire daté sont qualifiés :
neuf dépendances directes et deux préparations de vecteurs sans réservation.

[La préparation privée `fixtureNodes`](../../../../native/tests/connectivity_storage_tests.cpp)
remplace les deux boucles de construction identiques. Elle réserve la taille
déjà fournie par chaque jeu de données, puis conserve IDs, bornes et ordre.
Les entrées appartiennent à l'appelant, avant admission du graphe : elles ne
sont pas ajoutées au ledger publié ni au refus de budget testé. Les oracles de
lignes, portails, variantes, publications et lecteurs restent inchangés.

La complexité documentée à l'implémentation reste **O(n)** en temps amorti et
stockage retenu, **O(1)** auxiliaire hors vecteur/allocateur ; allocation et
réclamation sont exclues de ces bornes. La réservation retire les croissances
et copies de capacité, sans amélioration asymptotique. Sous les bibliothèques
standard Linux GCC/Clang mesurées, les **16 modèles d'entrée** demandent chacun
**59→13 allocations** au total. Ce résultat porte sur les seuls vecteurs de
fixture ; aucun gain d'allocation, de RSS ou de CPU du moteur n'est déduit.

| Catégorie | Validation conservée |
| --- | --- |
| Contrats et valeurs | Préparation commune des 15 entrées count/scale et du cas sparse à128 ; IDs, bornes et ordre concordants. Corps de capture, oracle de lignes, publication/ownership et main conservés ; mêmes seuils/refus. |
| Analyse stricte | Une recette passe toutes les règles Clang 22 racine, sans suppression ajoutée. Retirer `reserve` restitue le diagnostic de croissance sur l'unique boucle partagée. Les onze diagnostics originaux restent archivés. |
| Anciens consommateurs | Un contrat avant/après sur chaque OS : quatre passages, 45 variantes de graphe par run, routes dans les deux sens, publication invalide, refus d'admission et dernière libération vérifiés. Sorties complètes identiques. |
| Mesures et mémoire | Deux sondes GCC/Clang : mêmes 16 entrées et mesures59→13. Fixture instrumentée ASan/UBSan passante, SDK lié non instrumenté. Consommateur complet sous Memcheck :6 566 allocations/libérations, zéro erreur et aucun bloc vivant ; exécutable figé par hash. |
| Frontières et stockage | Quatre bibliothèques SDK/C,193 headers publics et trois fichiers de configuration identiques. Les deux objets de fixture changent comme attendu ; aucune identité de ces objets n'est revendiquée. Preuves compactées et copies terminées retirées. |

Les premières sondes incluaient la fixture en renommant son `main` inutilisé :
elles produisaient un avertissement de retour implicite, propre au harnais.
Le contrôle final inclut uniquement le préfixe avant `main`, sans changer les
helpers. GCC/Clang compilent alors sans avertissement et les mesures restent
identiques octet par octet. Sources, anciens logs et métadonnées sont conservés.
Le vrai `main` des contrats natifs reste inchangé ; son retour implicite est
valide pour un point d'entrée C++.

Ce lot ne modifie aucune implémentation de production, API/ABI, stratégie,
événement, budget ou défaut. FFM/publication et campagnes Studio/Recast ne
sont pas rejoués sur un SDK identique ; aucun nouveau passage global déduit.

Le ZIP vérifié contient **86 fichiers**, **2 075 462 octets décompressés**,
pour **186 308 octets**. Retraits vérifiés : **3 994 863 octets Windows** et
**2 243 952 octets Linux logiques**, dont quatre scratchs `/tmp` et cinq sondes
reconstructibles. Builds actuels conservés, aucune copie SDK ni contraction du
VHD WSL revendiquée.

```text
python test/benchmarks/reports/connectivity-fixture-20261025/verify.py
python test/benchmarks/reports/connectivity-fixture-20261025/verify.py --check-source --check-build
```

**38/39 fixtures** de la base datée sont couvertes ; la fixture stationnaire
reste à qualifier. Les onze sources hors base principale et les autres portées
restent ouvertes, sans nouveau scan global propre. Suivi : **120 validés /
102 ouverts**, onze tickets actifs, aucun ticket ni case globale clos par ce lot.

[Preuves](evidence.zip) · [Qualification et reçus](qualification.json) ·
[Inventaire daté](../native-static-inventory-20261025/README.md).
