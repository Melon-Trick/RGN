# Allocateurs de fixture et cause des échecs Ground

Lot LINT-002/ARCH-001 du 25 octobre 2026, référence `1a6d3a32`.
Deux fixtures, dix diagnostics : huit appels C malloc/free dans les allocateurs
de test et deux handlers vides de `std::bad_alloc`.

Les huit sites restent des providers de stockage : callback C de Query, puis
replacement scalar new et ses deux delete appariés dans deux exécutables isolés.
Le stockage brut et sa libération C sont leur contrat ; les remplacer par un
conteneur propriétaire changerait l'injection et le propriétaire testé.
Les annotations locales ne désactivent que `cppcoreguidelines-no-malloc` sur ces
appels, avec justification. Aucun hook de faute n'est ajouté à la production.

Les handlers ne consomment plus `std::bad_alloc` en l'absence d'injection
constatée dans la tentative. Le drapeau partagé ne permet pas d'attribuer
universellement toute panne système survenant après une injection antérieure ;
le contrat reste celui de ces sweeps isolés. Les seuils, ordres, acteurs,
rollback, ancienne route/génération et reprise explicitement demandée restent
vérifiés par les anciennes assertions, sans retry ajouté au produit.

| Catégorie | Validation conservée |
| --- | --- |
| Contrats et sources | Changements exacts relus ; huit providers C appariés, deux handlers gardés. Dix diagnostics originaux archivés, corps d'allocation et seuils conservés. |
| Analyse stricte | Deux recettes passent toutes les règles Clang racine ; retirer les huit annotations fait revenir exactement cinq puis trois diagnostics malloc/free. |
| Anciens consommateurs | Deux contrats avant et après, Windows et Linux : huit passages. Les graphes manuels/automatiques, publication coarse/refinement, lancement et ownership initial restent exercés. |
| Mémoire et contrôles | Deux fixtures instrumentées ASan/UBSan, SDK restant non instrumenté. Deux consommateurs complets sous Memcheck : 286 375 allocations/libérations, zéro erreur et zéro bloc vivant. La configuration préserve le hook new ; un contrôle confirme encore la détection d'une écriture invalide. Une bad_alloc forcée sans injection échappe bien au handler ; core dump désactivé pour cette sonde attendue. |
| Frontières | Quatre bibliothèques SDK/C identiques, 193 headers publics et trois fichiers de configuration inchangés. Les deux objets de publication changent parce que leurs handlers sont renforcés ; aucune identité de ces objets n'est annoncée. |

La première passe Memcheck interceptait le replacement new de la fixture et
court-circuitait donc son injection. Elle échoue et reste conservée, sans être
comptée comme passage. L'option documentée
[`--soname-synonyms=somalloc=nouserintercepts`](https://valgrind.org/docs/manual/manual-core.html#opt.soname-synonyms)
laisse les providers de l'exécutable s'exécuter tout en conservant le suivi libc.
Le contrôle de provider passe alors ; le contrôle d'écriture invalide conserve
le code d'erreur 99. Aucune erreur mémoire n'est filtrée ou supprimée.
Les deux derniers Memcheck sont liés aux hashes d'exécutables stables mesurés
avant/après, une fois tous les builds terminés.

Le premier run corrigé observe 286 373 allocations ; la passe finale liée aux
hashes en observe 286 375 (deux allocations/quatre octets supplémentaires,
entièrement libérés). Les cinq compteurs fonctionnels du sweep sont identiques
entre ces deux passes Memcheck ; ils restent aussi identiques avant/après le
changement pour chacun des deux OS en exécution native. Les runs sous outil
ne sont pas supposés reproduire le total d'allocations du run natif.
Aucun gain CPU/mémoire ni invariant de nombre total d'allocations n'est déduit
de ces runs à threads. Le vérificateur exige les valeurs exactes des deux logs
finaux : 285 680 et 695, avec égalité allocations/libérations et zéro erreur.
La préparation avait supposé le total du premier run ; cette erreur de lecture
est conservée dans le script initial. Une proposition de test `>0` a été refusée
par le contrôle automatique et n'est pas appliquée : les contrôles exacts restent.

`evidence.zip` contient 89 fichiers, 2 126 968 octets décodés et **203 320 octets
compressés** : sources, commandes, seuils, erreurs initiales, logs/JUnit,
probes et contrôles. L'archive est produite et relue par le propriétaire
`tools/editor/campaign/evidence.py`. Les SDK configurés sont réutilisés,
sans copie du SDK ni arbre de sources par tentative.
Après vérification, les reçus compressés confirment le retrait de 4 070 428 octets
Windows et 6 616 865 octets Linux de copies/sondes terminées. Les bibliothèques
courantes restent en place ; aucun gain alloué NTFS ou contraction du VHD n'est déduit.

```sh
python test/benchmarks/reports/allocation-fixtures-20261025/verify.py --check-source --check-build
```

Ce lot ne modifie aucun algorithme, réglage ou ABI de production. Il ne constitue
pas une qualification mémoire/Studio/GPU globale. FFM/publication reste celui
du [lot précédent](../enum-contracts-20261025/README.md), les bibliothèques étant
identiques. **Huit fixtures de la base restent à qualifier** et les autres portées
globales restent ouvertes. Remaining : **120 cochées / 102 ouvertes**, 11 tickets actifs.
